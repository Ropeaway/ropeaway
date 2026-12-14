// GPL-3.0, see ../../../../NOTICE. PLAYER: NATIVE 3DS inside the window: Zakuro's console (zakuro-core, MIT) running a
// game 3dsrecomp built, behind the C API in ../../native3ds_bridge.h. The host loads this library, runs the game a
// frame at a time on its own thread, reads both screens and the sound, feeds in the buttons, circle pad and stylus,
// and reads the game's memory for the companion. Zakuro's own window, menus, settings and library stay out of it.
//
// Every call catches a panic: one that escapes into C is undefined, so a panic marks the console broken instead, and
// every call after that does nothing (rw_n3ds_frame says RW_N3DS_BROKEN, rw_n3ds_error why).

use std::collections::VecDeque;
use std::ffi::{c_char, c_void, CStr};
use std::io::Write;
use std::panic::{catch_unwind, AssertUnwindSafe};
use std::path::PathBuf;
use std::sync::Mutex;

use zakuro_common::Screen;
use zakuro_core::services::hid::{InputState, PadState};
use zakuro_core::{loader, Config, FrameOutcome, System};

/// the API's version: the host refuses a library whose number isn't the one it was built for
pub const API: u32 = 1;

/// rw_n3ds_create's flags
const GPU: u32 = 1;

/// rw_n3ds_frame's answers
const FRAME: i32 = 0;
const EXITED: i32 = 1;
const FAULTED: i32 = 2;
const BROKEN: i32 = 3;

/// sound kept for the host at most, a second and a bit: a host that stops taking it loses the oldest
const AUDIO_KEPT: usize = 40_000;

pub struct Console {
    system: System,
    /// each screen's picture as rw_n3ds_screen last read it, RGBA, kept until the next read
    screens: [(Vec<u8>, u32, u32); 2],
    audio: VecDeque<[i16; 2]>,
    /// the last state rw_n3ds_save_state made, kept until the next
    state: Vec<u8>,
    broken: bool,
    /// why the game stopped, or the panic, for rw_n3ds_error (a C string)
    error: Vec<u8>,
}

impl Console {
    fn fail(&mut self, why: &str) {
        self.broken = true;
        self.set_error(why);
    }
    fn set_error(&mut self, why: &str) {
        self.error = why.bytes().filter(|&b| b != 0).collect();
        self.error.push(0);
    }
}

// ---- the log: Zakuro's log lines go to the file rw_n3ds_create names, for the player's DATA/native3ds/zakuro.log ----

static LOG_FILE: Mutex<Option<std::fs::File>> = Mutex::new(None);

struct FileLog;
impl log::Log for FileLog {
    fn enabled(&self, metadata: &log::Metadata) -> bool {
        metadata.level() <= log::Level::Info
    }
    fn log(&self, record: &log::Record) {
        if !self.enabled(record.metadata()) {
            return;
        }
        if let Ok(mut file) = LOG_FILE.lock() {
            if let Some(file) = file.as_mut() {
                let _ = writeln!(file, "[{} {}] {}", record.level(), record.target(), record.args());
            }
        }
    }
    fn flush(&self) {
        if let Ok(mut file) = LOG_FILE.lock() {
            if let Some(file) = file.as_mut() {
                let _ = file.flush();
            }
        }
    }
}
static LOGGER: FileLog = FileLog;

fn open_log(path: Option<PathBuf>) {
    // installed once a process; each game then swaps the file it writes to
    if log::set_logger(&LOGGER).is_ok() {
        log::set_max_level(log::LevelFilter::Info);
    }
    if let Ok(mut file) = LOG_FILE.lock() {
        *file = path.and_then(|path| std::fs::File::create(path).ok());
    }
}

// ---- helpers ----

unsafe fn path(s: *const c_char) -> Option<PathBuf> {
    if s.is_null() {
        return None;
    }
    let s = unsafe { CStr::from_ptr(s) }.to_str().ok()?;
    (!s.is_empty()).then(|| PathBuf::from(s))
}

/// copies MESSAGE into the caller's buffer, cut to fit and ended with a 0
unsafe fn tell(out: *mut c_char, size: usize, message: &str) {
    if out.is_null() || size == 0 {
        return;
    }
    let bytes = message.as_bytes();
    let n = bytes.len().min(size - 1);
    unsafe {
        std::ptr::copy_nonoverlapping(bytes.as_ptr(), out.cast::<u8>(), n);
        *out.add(n) = 0;
    }
}

fn panic_text(payload: &(dyn std::any::Any + Send)) -> String {
    if let Some(s) = payload.downcast_ref::<&str>() {
        (*s).to_owned()
    } else if let Some(s) = payload.downcast_ref::<String>() {
        s.clone()
    } else {
        "a panic".to_owned()
    }
}

/// runs F on the console unless it's broken, a panic breaking it; DEAD is the answer either way
fn with<T>(console: *mut Console, dead: T, f: impl FnOnce(&mut Console) -> T) -> T {
    let Some(console) = (unsafe { console.as_mut() }) else { return dead };
    if console.broken {
        return dead;
    }
    match catch_unwind(AssertUnwindSafe(|| f(&mut *console))) {
        Ok(value) => value,
        Err(payload) => {
            let why = format!("Zakuro stopped: {}", panic_text(&*payload));
            log::error!("{why}");
            console.fail(&why);
            dead
        }
    }
}

/// every page of LEN bytes at ADDR mapped: Zakuro reads an unmapped one as zeros and notes a fault
fn mapped(system: &System, addr: u32, len: u32) -> bool {
    let Some(end) = addr.checked_add(len) else { return false };
    let mut page = addr & !0xFFF;
    while page < end {
        if system.memory.mapping_at(page).is_none() {
            return false;
        }
        match page.checked_add(0x1000) {
            Some(next) => page = next,
            None => break,
        }
    }
    true
}

// ---- the API ----

/// the API's version (API above)
#[no_mangle]
pub extern "C" fn rw_n3ds_api() -> u32 {
    API
}

/// the console's sound rate, samples a second (about 32728)
#[no_mangle]
pub extern "C" fn rw_n3ds_audio_rate() -> f64 {
    zakuro_core::AUDIO_SAMPLE_RATE
}

/// Starts the game in ROM (a decrypted .3ds / .cci / .cxi) on the code 3dsrecomp built into LIBRARY, with its saves
/// and Zakuro's other files in DATA (DATA/user/savedata/<title id>/ is the game's save) and Zakuro's log in LOG ("" for
/// none). FLAGS: GPU draws the 3D on the host's GPU through Vulkan (software where it can't), SCALE times the 3DS's
/// own resolution there. NULL with the reason in ERROR when it can't start.
///
/// # Safety
/// The strings are 0-ended UTF-8 or NULL; ERROR has room for ERROR_SIZE bytes or is NULL.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_create(
    rom: *const c_char,
    library: *const c_char,
    data: *const c_char,
    log_path: *const c_char,
    flags: u32,
    scale: u32,
    error: *mut c_char,
    error_size: usize,
) -> *mut Console {
    let (rom, library, data, log_path) = unsafe { (path(rom), path(library), path(data), path(log_path)) };
    let started = catch_unwind(AssertUnwindSafe(|| -> Result<Console, String> {
        let rom = rom.ok_or("no game given")?;
        let library = library.ok_or("no built game given")?;
        if !library.is_file() {
            return Err(format!("the built game isn't there ({})", library.display()));
        }
        open_log(log_path);
        let config = Config {
            recompiled: Some(library),
            find_recompiled: false,
            data_dir: data,
            hardware_renderer: flags & GPU != 0,
            resolution: scale.clamp(1, 10),
            username: "Player".into(),
            ..Config::default()
        };
        let system = loader::load(&rom, config).map_err(|error| format!("couldn't open {}: {error}", rom.display()))?;
        if system.recompiled.is_none() {
            // the game would crawl in Zakuro's interpreter: the host offers to build it again instead
            return Err("the built game didn't load (built by another Zakuro?): build it again".to_owned());
        }
        log::info!("native 3DS: {} on {}", rom.display(), if system.gpu.draws_on_gpu() { "the GPU" } else { "the CPU" });
        Ok(Console {
            system,
            screens: Default::default(),
            audio: VecDeque::new(),
            state: Vec::new(),
            broken: false,
            error: vec![0],
        })
    }));
    match started {
        Ok(Ok(console)) => Box::into_raw(Box::new(console)),
        Ok(Err(why)) => {
            log::error!("{why}");
            unsafe { tell(error, error_size, &why) };
            std::ptr::null_mut()
        }
        Err(payload) => {
            let why = format!("Zakuro stopped: {}", panic_text(&*payload));
            log::error!("{why}");
            unsafe { tell(error, error_size, &why) };
            std::ptr::null_mut()
        }
    }
}

/// Ends the game and frees the console. Its save is already on disk: Zakuro writes a save as the game does.
///
/// # Safety
/// CONSOLE is rw_n3ds_create's, or NULL; never used again after.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_destroy(console: *mut Console) {
    if console.is_null() {
        return;
    }
    // a console a panic left half way still has to go; a second panic in its drop is kept from crossing into C
    let _ = catch_unwind(AssertUnwindSafe(|| drop(unsafe { Box::from_raw(console) })));
    log::logger().flush();
    if let Ok(mut file) = LOG_FILE.lock() {
        *file = None;
    }
}

/// Runs the game one frame (1/59.83 s of the console's time, as fast as it goes: the host keeps the pace).
/// RW_N3DS_FRAME, RW_N3DS_EXITED (the game quit), RW_N3DS_FAULTED (it stopped on a fault, rw_n3ds_error says what) or
/// RW_N3DS_BROKEN (Zakuro itself stopped).
///
/// # Safety
/// CONSOLE is rw_n3ds_create's.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_frame(console: *mut Console) -> i32 {
    with(console, BROKEN, |c| {
        let outcome = c.system.run_frame();
        let sound = c.system.take_audio();
        c.audio.extend(sound);
        if c.audio.len() > AUDIO_KEPT {
            let extra = c.audio.len() - AUDIO_KEPT;
            c.audio.drain(..extra);
        }
        match outcome {
            FrameOutcome::Completed => FRAME,
            FrameOutcome::Exited => EXITED,
            FrameOutcome::Faulted => {
                let errors = c.system.fatal_errors.join("; ");
                c.set_error(&format!("The game stopped on a fault. {errors}"));
                FAULTED
            }
        }
    })
}

/// A screen's picture now, RGBA, top row first: SCREEN 0 the top screen (400x240 times the scale), 1 the touch screen
/// (320x240 times it). Good until the next call for that screen; NULL on a broken console.
///
/// # Safety
/// CONSOLE is rw_n3ds_create's; W and H are NULL or point at a u32.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_screen(console: *mut Console, screen: i32, w: *mut u32, h: *mut u32) -> *const u8 {
    let picture = with(console, None, |c| {
        let (which, index) = if screen == 0 { (Screen::Top, 0) } else { (Screen::Bottom, 1) };
        let (pixels, width, height) = c.system.read_screen_scaled(which);
        let kept = &mut c.screens[index];
        kept.0.clear();
        kept.0.extend_from_slice(&pixels);
        // a picture that isn't whole (no screen set up yet) is a black one of the right size
        kept.0.resize((width * height * 4) as usize, 0);
        kept.1 = width;
        kept.2 = height;
        Some((kept.0.as_ptr(), width, height))
    });
    let (pixels, width, height) = picture.unwrap_or((std::ptr::null(), 0, 0));
    unsafe {
        if !w.is_null() {
            *w = width;
        }
        if !h.is_null() {
            *h = height;
        }
    }
    pixels
}

/// What the player does, from the next frame on: BUTTONS the 3DS's own HID bits (A 1<<0, B 1<<1, SELECT 1<<2, START
/// 1<<3, RIGHT 1<<4, LEFT 1<<5, UP 1<<6, DOWN 1<<7, R 1<<8, L 1<<9, X 1<<10, Y 1<<11, ZL 1<<14, ZR 1<<15), the circle
/// pad -1..1 each way (up positive), and the stylus on the touch screen in its own pixels (0..319, 0..239) while
/// TOUCHING.
///
/// # Safety
/// CONSOLE is rw_n3ds_create's.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_input(
    console: *mut Console,
    buttons: u32,
    circle_x: f32,
    circle_y: f32,
    touching: i32,
    touch_x: u32,
    touch_y: u32,
) {
    with(console, (), |c| {
        let finite = |v: f32| if v.is_finite() { v.clamp(-1.0, 1.0) } else { 0.0 };
        c.system.set_input(InputState {
            buttons: PadState::from_bits_truncate(buttons & 0xCFFF),
            circle_x: finite(circle_x),
            circle_y: finite(circle_y),
            touch: (touching != 0).then(|| (touch_x.min(319) as u16, touch_y.min(239) as u16)),
            ..InputState::default()
        });
    })
}

/// Copies LEN bytes of the game's memory at ADDR (an address as the game sees it) into OUT: LEN, or 0 when any of it
/// isn't mapped (OUT then left as it was).
///
/// # Safety
/// CONSOLE is rw_n3ds_create's; OUT has room for LEN bytes.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_read(console: *mut Console, addr: u32, out: *mut c_void, len: u32) -> u32 {
    if out.is_null() || len == 0 {
        return 0;
    }
    with(console, 0, |c| {
        if !mapped(&c.system, addr, len) {
            return 0;
        }
        let out = unsafe { std::slice::from_raw_parts_mut(out.cast::<u8>(), len as usize) };
        c.system.memory.read_bytes(addr, out);
        len
    })
}

/// Writes LEN bytes from DATA into the game's memory at ADDR: LEN, or 0 when any of it isn't mapped (nothing
/// written then).
///
/// # Safety
/// CONSOLE is rw_n3ds_create's; DATA holds LEN bytes.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_write(console: *mut Console, addr: u32, data: *const c_void, len: u32) -> u32 {
    if data.is_null() || len == 0 {
        return 0;
    }
    with(console, 0, |c| {
        if !mapped(&c.system, addr, len) {
            return 0;
        }
        let data = unsafe { std::slice::from_raw_parts(data.cast::<u8>(), len as usize) };
        c.system.memory.write_bytes(addr, data);
        len
    })
}

/// A state of the running game (Zakuro's own format, never the save): its bytes, their count in *LEN, good until the
/// next call; NULL with the reason in rw_n3ds_error when it can't be made now.
///
/// # Safety
/// CONSOLE is rw_n3ds_create's; LEN points at a usize.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_save_state(console: *mut Console, len: *mut usize) -> *const u8 {
    let made = with(console, None, |c| match c.system.save_state() {
        Ok(bytes) => {
            c.state = bytes;
            c.set_error("");
            Some((c.state.as_ptr(), c.state.len()))
        }
        Err(why) => {
            c.set_error(&why);
            None
        }
    });
    let (bytes, n) = made.unwrap_or((std::ptr::null(), 0));
    if !len.is_null() {
        unsafe { *len = n };
    }
    bytes
}

/// Puts the game back as a state rw_n3ds_save_state made had it: 1, or 0 with the reason in rw_n3ds_error (the game
/// then runs on as it was).
///
/// # Safety
/// CONSOLE is rw_n3ds_create's; DATA holds LEN bytes.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_load_state(console: *mut Console, data: *const u8, len: usize) -> i32 {
    if data.is_null() {
        return 0;
    }
    with(console, 0, |c| {
        let bytes = unsafe { std::slice::from_raw_parts(data, len) };
        match c.system.load_state(bytes) {
            Ok(()) => {
                c.set_error("");
                1
            }
            Err(why) => {
                c.set_error(&why);
                0
            }
        }
    })
}

/// The game's sound since the last call, stereo pairs at rw_n3ds_audio_rate: up to FRAMES of them into OUT (left,
/// right, left, ...), the number copied. What doesn't fit waits for the next call.
///
/// # Safety
/// CONSOLE is rw_n3ds_create's; OUT has room for FRAMES * 2 samples.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_audio(console: *mut Console, out: *mut i16, frames: u32) -> u32 {
    if out.is_null() {
        return 0;
    }
    with(console, 0, |c| {
        let n = (frames as usize).min(c.audio.len());
        let out = unsafe { std::slice::from_raw_parts_mut(out, n * 2) };
        for (i, [left, right]) in c.audio.drain(..n).enumerate() {
            out[i * 2] = left;
            out[i * 2 + 1] = right;
        }
        n as u32
    })
}

/// Saves now. Zakuro writes the game's save to DATA as the game writes it, so nothing waits: 1 while the console
/// runs, 0 when it's broken (the save on disk is whatever the game last wrote).
///
/// # Safety
/// CONSOLE is rw_n3ds_create's.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_flush(console: *mut Console) -> i32 {
    log::logger().flush();
    with(console, 0, |_| 1)
}

/// The game's title id (0 on a broken console).
///
/// # Safety
/// CONSOLE is rw_n3ds_create's.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_title(console: *mut Console) -> u64 {
    with(console, 0, |c| c.system.title.as_ref().map_or(0, |title| title.program_id()))
}

/// 1 when the 3D is drawn on the host's GPU, 0 in software.
///
/// # Safety
/// CONSOLE is rw_n3ds_create's.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_gpu(console: *mut Console) -> i32 {
    with(console, 0, |c| c.system.gpu.draws_on_gpu() as i32)
}

/// Why the game or Zakuro stopped, "" while it runs. Good until the next call on CONSOLE.
///
/// # Safety
/// CONSOLE is rw_n3ds_create's.
#[no_mangle]
pub unsafe extern "C" fn rw_n3ds_error(console: *mut Console) -> *const c_char {
    match unsafe { console.as_ref() } {
        Some(c) => c.error.as_ptr().cast(),
        None => c"".as_ptr(),
    }
}

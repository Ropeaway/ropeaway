// GPL-3.0, see ../../../NOTICE. SHADER > PRESET on the desktop host (linux/slang.h): a RetroArch .slangp preset run by
// librashader's OpenGL runtime (MPL-2.0 or GPL-3.0) on a GL 3.3 context the host makes current, from one texture
// into another. A thin C face so the host stays C / C++; nothing here owns a window or a context.
use librashader::presets::ShaderFeatures;
use librashader::runtime::gl::{FilterChain, FilterChainOptions, GLImage};
use librashader::runtime::{Size, Viewport};
use std::ffi::{c_char, c_void, CStr};
use std::num::NonZeroU32;
use std::sync::Arc;

pub struct PdSlang {
    chain: FilterChain,
}

type GetProc = unsafe extern "C" fn(*const c_char) -> *mut c_void;

fn say(err: *mut c_char, len: usize, text: &str) {
    if err.is_null() || len == 0 {
        return;
    }
    let bytes = text.as_bytes();
    let n = bytes.len().min(len - 1);
    unsafe {
        std::ptr::copy_nonoverlapping(bytes.as_ptr(), err as *mut u8, n);
        *err.add(n) = 0;
    }
}

/// Loads PATH (a .slangp) and compiles it for the current context. NULL with the reason in ERR when it can't.
#[no_mangle]
pub unsafe extern "C" fn pd_slang_new(path: *const c_char, get_proc: GetProc, err: *mut c_char, err_len: usize) -> *mut PdSlang {
    if path.is_null() {
        say(err, err_len, "no preset");
        return std::ptr::null_mut();
    }
    let path = match unsafe { CStr::from_ptr(path) }.to_str() {
        Ok(p) => p.to_owned(),
        Err(_) => {
            say(err, err_len, "the preset's path isn't UTF-8");
            return std::ptr::null_mut();
        }
    };
    let result = std::panic::catch_unwind(|| {
        let gl = unsafe { glow::Context::from_loader_function_cstr(|name| get_proc(name.as_ptr()) as *const c_void) };
        let options = FilterChainOptions { glsl_version: 330, use_dsa: false, force_no_mipmaps: false, disable_cache: true };
        unsafe {
            FilterChain::load_from_path(
                &path,
                ShaderFeatures::ORIGINAL_ASPECT_UNIFORMS | ShaderFeatures::FRAMETIME_UNIFORMS,
                Arc::new(gl),
                Some(&options),
            )
        }
    });
    match result {
        Ok(Ok(chain)) => Box::into_raw(Box::new(PdSlang { chain })),
        Ok(Err(e)) => {
            say(err, err_len, &e.to_string());
            std::ptr::null_mut()
        }
        Err(_) => {
            say(err, err_len, "the shader compiler stopped");
            std::ptr::null_mut()
        }
    }
}

/// One frame: IN_TEX (in_w x in_h, RGBA8) through the preset into OUT_TEX (out_w x out_h, RGBA8). FRAME counts up.
#[no_mangle]
pub unsafe extern "C" fn pd_slang_frame(s: *mut PdSlang, in_tex: u32, in_w: u32, in_h: u32, out_tex: u32, out_w: u32,
                                        out_h: u32, frame: u64) -> bool {
    let Some(s) = (unsafe { s.as_mut() }) else { return false };
    let (Some(input), Some(output)) = (NonZeroU32::new(in_tex), NonZeroU32::new(out_tex)) else { return false };
    let input = GLImage {
        handle: Some(glow::NativeTexture(input)),
        format: glow::RGBA8,
        size: Size::new(in_w, in_h),
    };
    let output = GLImage {
        handle: Some(glow::NativeTexture(output)),
        format: glow::RGBA8,
        size: Size::new(out_w, out_h),
    };
    let viewport = Viewport { x: 0.0, y: 0.0, mvp: None, output: &output, size: Size::new(out_w, out_h) };
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| unsafe {
        s.chain.frame(&input, &viewport, frame as usize, None).is_ok()
    }))
    .unwrap_or(false)
}

#[no_mangle]
pub unsafe extern "C" fn pd_slang_free(s: *mut PdSlang) {
    if !s.is_null() {
        drop(unsafe { Box::from_raw(s) });
    }
}

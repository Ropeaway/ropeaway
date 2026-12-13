// GPL-3.0. See n3ds_core.h. Azahar's own Android front end and PokeDaisy's (pk_n3ds_jni.cpp) are the models; the
// differences are the windows (an SDL OpenGL context of ours instead of Android surfaces) and the thread (everything,
// reads and states included, runs on the caller's thread between two frames, so there are no request queues).
#include "n3ds_core.h"

#include <SDL.h>
#include <glad/glad.h>

#include <algorithm>
#include <chrono>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common/file_util.h"
#include "common/logging/backend.h"
#include "common/logging/filter.h"
#include "common/settings.h"
#include "core/core.h"
#include "core/frontend/applets/default_applets.h"
#include "core/frontend/emu_window.h"
#include "core/frontend/input.h"
#include "core/hle/kernel/process.h"
#include "core/hle/service/service.h"
#include "core/loader/loader.h"
#include "core/memory.h"
#include "core/perf_stats.h"
#include "video_core/gpu.h"
#include "video_core/renderer_base.h"
#include "video_core/renderer_software/renderer_software.h"

namespace n3ds {
namespace {

// ---- Input: our own devices, read by the HID service every frame ----------------------------------------------------

std::atomic<uint32_t> buttonBits{0};
std::atomic<float> stickX{0}, stickY{0};

class PkButton final : public Input::ButtonDevice {
 public:
  explicit PkButton(int bit) : bit(bit) {}
  bool GetStatus() const override { return (buttonBits.load(std::memory_order_relaxed) >> bit) & 1; }

 private:
  int bit;
};
class PkButtonFactory final : public Input::Factory<Input::ButtonDevice> {
 public:
  std::unique_ptr<Input::ButtonDevice> Create(const Common::ParamPackage& params) override {
    return std::make_unique<PkButton>(params.Get("code", 0));
  }
};
class PkStick final : public Input::AnalogDevice {
 public:
  std::tuple<float, float> GetStatus() const override {
    return {stickX.load(std::memory_order_relaxed), stickY.load(std::memory_order_relaxed)};
  }
};
class PkStickFactory final : public Input::Factory<Input::AnalogDevice> {
 public:
  std::unique_ptr<Input::AnalogDevice> Create(const Common::ParamPackage&) override { return std::make_unique<PkStick>(); }
};

// ---- OpenGL: one hidden SDL window, the game's context and a shared one to read the pictures back on ----------------

struct Gl {
  SDL_Window* window = nullptr;
  SDL_GLContext game = nullptr;     // Azahar's: it draws here (its OpenGLState caches what's bound)
  SDL_GLContext present = nullptr;  // ours, shared: the screens are copied into our framebuffers and read back here
  ~Gl() { reset(); }
  void reset() {
    if (present) SDL_GL_DeleteContext(present);
    if (game) SDL_GL_DeleteContext(game);
    if (window) SDL_DestroyWindow(window);
    window = nullptr, game = present = nullptr;
  }
};

class SharedContext final : public Frontend::GraphicsContext {
 public:
  SharedContext(SDL_Window* w, SDL_GLContext c) : window(w), context(c) {}
  void MakeCurrent() override { SDL_GL_MakeCurrent(window, context); }
  void DoneCurrent() override { SDL_GL_MakeCurrent(window, nullptr); }

 private:
  SDL_Window* window;
  SDL_GLContext context;
};

// One screen's window: [secondary] the touch screen alone, else the top one (SeparateWindows' layout). Its size is the
// screen's at the resolution; nothing is ever shown in it, the renderer's frames go to its mailbox.
class PkWindow final : public Frontend::EmuWindow {
 public:
  PkWindow(Gl* gl, bool secondary, int w, int h) : EmuWindow(secondary), gl(gl) {
    window_info.type = Frontend::WindowSystemType::Headless;
    // The disk shader cache loads on the game's context, as Azahar's libretro core has it. Otherwise it builds on one
    // shared context per CPU thread, and a context that failed (null, or a failed compile, whose log line then reads
    // past an empty vector) aborted the boot now and then.
    strict_context_required = true;
    UpdateCurrentFramebufferLayout(unsigned(w), unsigned(h), false);
  }
  void PollEvents() override { ++frames; }
  void MakeCurrent() override {
    if (gl) SDL_GL_MakeCurrent(gl->window, gl->game);
  }
  void DoneCurrent() override {
    if (gl) SDL_GL_MakeCurrent(gl->window, nullptr);
  }
  std::unique_ptr<Frontend::GraphicsContext> CreateSharedContext() const override {
    if (!gl) return nullptr;
    // Azahar's worker contexts (async shader building): one more context sharing the game's lists.
    SDL_GLContext before = SDL_GL_GetCurrentContext();
    SDL_GL_MakeCurrent(gl->window, gl->game);
    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
    SDL_GLContext c = SDL_GL_CreateContext(gl->window);
    SDL_GL_MakeCurrent(gl->window, before);
    return c ? std::make_unique<SharedContext>(gl->window, c) : nullptr;
  }
  uint64_t frames = 0;

 private:
  Gl* gl;
};

// Our framebuffer for one screen in the present context: the mailbox's frame is blitted into it, then read back.
struct Target {
  GLuint fbo = 0, texture = 0;
  int w = 0, h = 0;
  void make(int width, int height) {
    w = width, h = height;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, w, h);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }
  void drop() {
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (texture) glDeleteTextures(1, &texture);
    fbo = texture = 0;
  }
};

bool initialized = false;

void init_once(const std::filesystem::path& user) {
  if (initialized) return;
  std::string dir = utf8(user);
  if (dir.empty() || (dir.back() != '/' && dir.back() != '\\')) dir += '/';
  FileUtil::SetUserPath(dir);  // first: Azahar sets its paths once
  Common::Log::Initialize();  // its thread runs only while a game does (AzaharCore::boot / shutdown)
  Common::Log::Filter filter;
  filter.ParseFilterString("*:Warning");
  Common::Log::SetGlobalFilter(filter);
  Settings::values.use_cpu_jit = true;
  Settings::values.is_new_3ds = true;  // more CPU for the game: X / Y run on both
  Settings::values.use_disk_shader_cache = true;
  Settings::values.async_shader_compilation = true;
  Settings::values.use_gles = false;
  Settings::values.use_vsync = false;  // the host paces its own present
  Settings::values.frame_limit = 100;
  for (int i = 0; i < Settings::NativeButton::NumButtons; i++)
    Settings::values.current_input_profile.buttons[i] = "engine:pk,code:" + std::to_string(i);
  Settings::values.current_input_profile.analogs[Settings::NativeAnalog::CirclePad] = "engine:pk";
  Settings::values.current_input_profile.touch_device = "engine:emu_window";
  // Every system module emulated: no console files needed.
  for (const auto& module : Service::service_module_map) Settings::values.lle_modules[module.name] = false;
  Input::RegisterFactory<Input::ButtonDevice>("pk", std::make_shared<PkButtonFactory>());
  Input::RegisterFactory<Input::AnalogDevice>("pk", std::make_shared<PkStickFactory>());
  initialized = true;
}

class AzaharCore final : public Core {
 public:
  explicit AzaharCore(const Options& o) : options(o) {
    options.resolution = std::clamp(options.resolution, 1, 10);
    init_once(options.userDir);
  }
  ~AzaharCore() override { shutdown(); }

  bool boot(const std::string& path, std::string& err) override {
    auto& system = ::Core::System::GetInstance();
    if (system.IsPoweredOn()) {
      err = "A 3DS game is already running";
      return false;
    }
    // The log's thread lives as long as the game. Stopped from an atexit handler instead, it threw std::system_error
    // (EINVAL) on Windows: the libstdc++ atomic-wait state that jthread::request_stop notifies was already torn down.
    if (!logging) Common::Log::Start(), logging = true;
    const bool gl = options.renderer == Renderer::OpenGL && makeGl(err);
    if (options.renderer == Renderer::OpenGL && !gl) return false;
    const int res = gl ? options.resolution : 1;
    Settings::values.graphics_api = gl ? Settings::GraphicsAPI::OpenGL : Settings::GraphicsAPI::Software;
    Settings::values.resolution_factor = u32(res);
    Settings::values.layout_option = Settings::LayoutOption::SeparateWindows;
    Settings::values.swap_screen = false;
    Settings::values.upright_screen = false;
    top = std::make_unique<PkWindow>(gl ? &glState : nullptr, false, TOP_W * res, TOP_H * res);
    bottom = std::make_unique<PkWindow>(gl ? &glState : nullptr, true, BOTTOM_W * res, BOTTOM_H * res);
    if (gl) top->MakeCurrent();
    // The SD card for this game: set before every boot, as the card's archive reads it when the game loads.
    {
      std::string sd = utf8(options.sdmcDir.empty() ? options.userDir / "sdmc" : options.sdmcDir);
      if (sd.empty() || (sd.back() != '/' && sd.back() != '\\')) sd += '/';
      FileUtil::UpdateUserPath(FileUtil::UserPath::SDMCDir, sd);
    }
    FileUtil::SetCurrentRomPath(path);
    Frontend::RegisterDefaultApplets(system);
    system.ApplySettings();
    const auto status = system.Load(*top, path, bottom.get());
    if (status != ::Core::System::ResultStatus::Success) {
      err = loadError(status, system.GetStatusDetails());
      top.reset(), bottom.reset();
      return false;
    }
    system.GetAppLoader().ReadProgramId(programId);
    system.GPU().ApplyPerProgramSettings(programId);
    std::atomic_bool stopLoading{false};
    system.GPU().Renderer().Rasterizer()->LoadDefaultDiskResources(stopLoading, nullptr);
    system.RegisterCoreLoopThreadId();
    if (gl) {
      SDL_GL_MakeCurrent(glState.window, glState.present);
      targets[0].make(TOP_W * res, TOP_H * res);
      // Azahar keeps every SeparateWindows window at least 400x240 (GetMinimumSizeFromLayout): the touch screen's
      // window is laid out 400 wide with the screen centred. Read the whole frame back and cut the screen out of it.
      const auto& bl = bottom->GetFramebufferLayout();
      targets[1].make(int(bl.width), int(bl.height));
      bottomCut[0] = int(bl.bottom_screen.left), bottomCut[1] = int(bl.bottom_screen.top);
      top->MakeCurrent();
    }
    for (int i = 0; i < 2; i++) {
      const int w = (i ? BOTTOM_W : TOP_W) * res, h = (i ? BOTTOM_H : TOP_H) * res;
      pixels[i].assign(size_t(w) * h, 0xFF000000u);
      sizes[i][0] = w, sizes[i][1] = h;
    }
    if (std::getenv("POCKET_N3DS_LAYOUTDBG")) {
      for (auto* w : {top.get(), bottom.get()}) {
        const auto& l = w->GetFramebufferLayout();
        std::fprintf(stderr, "3DS layoutdbg: %ux%u top %u,%u-%u,%u bot %u,%u-%u,%u\n", l.width, l.height, l.top_screen.left,
                     l.top_screen.top, l.top_screen.right, l.top_screen.bottom, l.bottom_screen.left, l.bottom_screen.top,
                     l.bottom_screen.right, l.bottom_screen.bottom);
      }
    }
    resolution = res;
    usesGl = gl;
    running = true;
    std::fprintf(stderr, "3DS: running %016llx on %s\n", (unsigned long long)programId, rendererName());
    return true;
  }

  bool runFrame(std::string& err) override {
    if (!running) return false;
    auto& system = ::Core::System::GetInstance();
    if (usesGl) top->MakeCurrent();
    const uint64_t before = top->frames;
    // A frame is many RunLoop slices; stop at the frame's end (the renderer's EndFrame polls the window). Bounded by
    // time, not slices: a slice cap returned early on busy frames, and each early return cost the host a present (a
    // vsync wait) without a new picture.
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
    while (top->frames == before && std::chrono::steady_clock::now() < until) {
      const auto r = system.RunLoop();
      if (r == ::Core::System::ResultStatus::Success) continue;
      running = false;
      if (r != ::Core::System::ResultStatus::ShutdownRequested) err = "The 3DS game stopped: " + system.GetStatusDetails();
      return false;
    }
    if (top->frames != before) readBack();
    return true;
  }

  const uint32_t* frame(int screen, int& w, int& h) const override {
    screen = std::clamp(screen, 0, 1);
    w = sizes[screen][0], h = sizes[screen][1];
    return pixels[screen].data();
  }

  void setButtons(uint32_t bits) override { buttonBits = bits; }
  void setStick(float x, float y) override { stickX = std::clamp(x, -1.f, 1.f), stickY = std::clamp(y, -1.f, 1.f); }
  void setTouch(int x, int y, bool down) override {
    if (!bottom) return;
    const auto& bl = bottom->GetFramebufferLayout();  // the touch screen's place in its (400-wide) window
    const unsigned ux = unsigned(std::clamp(x, 0, BOTTOM_W - 1) * resolution) + bl.bottom_screen.left;
    const unsigned uy = unsigned(std::clamp(y, 0, BOTTOM_H - 1) * resolution) + bl.bottom_screen.top;
    if (down && !touching) bottom->TouchPressed(ux, uy);
    else if (down) bottom->TouchMoved(ux, uy);
    else if (touching) bottom->TouchReleased();
    touching = down;
  }
  void setSpeed(int percent) override { Settings::values.frame_limit = double(std::max(percent, 0)); }
  void setVolume(float v) override { Settings::values.volume = std::clamp(v, 0.f, 1.f); }

  bool saveState(std::vector<uint8_t>& out, std::string& err) override {
    auto& system = ::Core::System::GetInstance();
    if (!running) return err = "No 3DS game is running", false;
    // A state can't hold the game's async work (a file read on a worker thread): wait for the next frame.
    if (system.KernelRunning() && system.Kernel().AreAsyncOperationsPending())
      return err = "The game is busy; try again", false;
    try {
      out = system.SaveStateBuffer();
    } catch (const std::exception& e) {
      return err = e.what(), false;
    }
    return !out.empty() || (err = "Empty state", false);
  }
  bool loadState(const std::vector<uint8_t>& data, std::string& err) override {
    auto& system = ::Core::System::GetInstance();
    if (!running) return err = "No 3DS game is running", false;
    if (system.KernelRunning() && system.Kernel().AreAsyncOperationsPending())
      return err = "The game is busy; try again", false;
    try {
      if (!system.LoadStateBuffer(data)) return err = "The state doesn't fit this game or build", false;
    } catch (const std::exception& e) {
      return err = e.what(), false;
    }
    return true;
  }

  bool read(uint32_t addr, void* out, uint32_t size) override {
    auto& system = ::Core::System::GetInstance();
    auto process = running ? system.Kernel().GetCurrentProcess() : nullptr;
    if (!process || !size || !system.Memory().IsValidVirtualAddress(*process, addr) ||
        !system.Memory().IsValidVirtualAddress(*process, addr + size - 1))
      return false;
    system.Memory().ReadBlock(*process, addr, out, size);
    return true;
  }
  bool write(uint32_t addr, const void* data, uint32_t size) override {
    auto& system = ::Core::System::GetInstance();
    auto process = running ? system.Kernel().GetCurrentProcess() : nullptr;
    if (!process || !size || !system.Memory().IsValidVirtualAddress(*process, addr) ||
        !system.Memory().IsValidVirtualAddress(*process, addr + size - 1))
      return false;
    system.Memory().WriteBlock(*process, addr, data, size);
    return true;
  }
  uint64_t titleId() const override { return programId; }
  uint64_t frames() const override { return top ? top->frames : 0; }
  double gameFps() const override {
    auto& system = ::Core::System::GetInstance();
    // GetLastStats only repeats what the last reset measured, and nothing else resets: measure since the last call.
    return system.IsPoweredOn() ? system.GetAndResetPerfStats().game_fps : 0;
  }
  const char* rendererName() const override { return usesGl ? "OpenGL" : "software"; }

 private:
  bool makeGl(std::string& err) {
    if (glState.window) return true;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
    SDL_GLContext hostContext = SDL_GL_GetCurrentContext();
    SDL_Window* hostWindow = SDL_GL_GetCurrentWindow();
    glState.window = SDL_CreateWindow("PokeDaisy 3DS", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 64, 64,
                                      SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (glState.window) glState.game = SDL_GL_CreateContext(glState.window);
    if (glState.game) {
      SDL_GL_MakeCurrent(glState.window, glState.game);
      SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
      glState.present = SDL_GL_CreateContext(glState.window);
      SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
      SDL_GL_MakeCurrent(glState.window, glState.game);
    }
    // The context profile asked for stays for the host's own renderer otherwise.
    SDL_GL_ResetAttributes();
    const bool loaded = glState.game && glState.present && gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress) &&
                        GLAD_GL_VERSION_4_3;
    if (!loaded) {
      err = std::string("3DS games need OpenGL 4.3 (") + SDL_GetError() + ")";
      glState.reset();
    }
    if (hostWindow) SDL_GL_MakeCurrent(hostWindow, hostContext);
    return loaded;
  }

  // The screens of the frame just made, into pixels[]: OpenGL through the renderer's mailboxes in the present context;
  // the software renderer from its screen buffers (column-major RGBA, turned).
  void readBack() {
    auto& system = ::Core::System::GetInstance();
    if (usesGl) {
      SDL_GL_MakeCurrent(glState.window, glState.present);
      for (int i = 0; i < 2; i++) {
        Target& t = targets[i];
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, t.fbo);
        glViewport(0, 0, t.w, t.h);
        system.GPU().Renderer().TryPresent(0, i == 1);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, t.fbo);
        scratch.resize(size_t(t.w) * t.h);
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        glReadPixels(0, 0, t.w, t.h, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, scratch.data());
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        // OpenGL's rows start at the bottom; the screen's own rectangle out of its window's frame.
        const int w = sizes[i][0], h = sizes[i][1], ox = i ? bottomCut[0] : 0, oy = i ? bottomCut[1] : 0;
        for (int y = 0; y < h && y + oy < t.h; y++)
          for (int x = 0; x < w && x + ox < t.w; x++)
            pixels[i][size_t(y) * w + x] = scratch[size_t(t.h - 1 - (y + oy)) * t.w + x + ox] | 0xFF000000u;
      }
      top->MakeCurrent();
      return;
    }
    const auto& renderer = static_cast<const SwRenderer::RendererSoftware&>(system.GPU().Renderer());
    for (int i = 0; i < 2; i++) {
      const auto& info = renderer.Screen(i ? VideoCore::ScreenId::Bottom : VideoCore::ScreenId::TopLeft);
      const int w = sizes[i][0], h = sizes[i][1];
      if (info.pixels.size() < size_t(w) * h * 4 || int(info.height) != w || int(info.width) != h) continue;
      // Stored portrait, column-major: the landscape pixel (x, y) is the stored (y, x).
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
          const uint8_t* s = info.pixels.data() + (size_t(x) * info.width + y) * 4;
          pixels[i][size_t(y) * w + x] = 0xFF000000u | uint32_t(s[0]) << 16 | uint32_t(s[1]) << 8 | s[2];
        }
    }
  }

  void shutdown() {
    auto& system = ::Core::System::GetInstance();
    const bool trace = std::getenv("POCKET_N3DS_TRACE") != nullptr;
    if (system.IsPoweredOn()) {
      if (usesGl) top->MakeCurrent();
      if (trace) std::fprintf(stderr, "3DS: shutting down\n");
      system.Shutdown();
      if (trace) std::fprintf(stderr, "3DS: shut down\n");
    }
    running = false;
    if (usesGl && glState.present) {
      SDL_GL_MakeCurrent(glState.window, glState.present);
      targets[0].drop(), targets[1].drop();
    }
    top.reset(), bottom.reset();
    if (glState.window) SDL_GL_MakeCurrent(glState.window, nullptr);
    if (trace) std::fprintf(stderr, "3DS: windows closed\n");
    if (logging) Common::Log::Stop(), logging = false;
  }

  static std::string loadError(::Core::System::ResultStatus s, const std::string& details) {
    using R = ::Core::System::ResultStatus;
    switch (s) {
      case R::ErrorGetLoader: return "Not a 3DS game Ropeaway can read";
      case R::ErrorLoader_ErrorEncrypted:
        return "This 3DS game is encrypted. Ropeaway plays decrypted dumps only and never uses console keys.";
      case R::ErrorLoader_ErrorInvalidFormat: return "The 3DS game file is damaged or not a game";
      case R::ErrorSystemFiles: return "This 3DS game needs system files Ropeaway doesn't have";
      default: return "The 3DS game couldn't start (" + std::to_string(int(s)) + ") " + details;
    }
  }

  Options options;
  Gl glState;
  std::unique_ptr<PkWindow> top, bottom;
  int bottomCut[2] = {0, 0};
  Target targets[2];
  std::vector<uint32_t> pixels[2], scratch;
  int sizes[2][2] = {};
  int resolution = 1;
  bool usesGl = false, running = false, touching = false, logging = false;
  u64 programId = 0;
};

}  // namespace

std::unique_ptr<Core> create_core(const Options& options) { return std::make_unique<AzaharCore>(options); }

int probe(const std::string& path, uint64_t& titleId, std::string& title) {
  std::unique_ptr<Loader::AppLoader> loader = Loader::GetLoader(path);
  if (!loader) return -1;
  u64 id = 0;
  const auto status = loader->ReadProgramId(id);
  if (status == Loader::ResultStatus::Success) {
    titleId = id;
    loader->ReadTitle(title);
  }
  return int(status);
}

}  // namespace n3ds

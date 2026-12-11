// GPL-3.0. DsCore over melonDS (third_party/melonds, pinned to 1.1 with the app's patch), set up the way the Android
// app's DS core (app/src/main/cpp/nds/pk_nds.cpp) does: FreeBIOS and generated firmware, direct boot, the software
// renderer on the emulation thread, the JIT without fast memory, melonDS's Platform layer from pk_nds_platform.cpp.
// DS RESOLUTION swaps in melonDS's own OpenGL renderer and compositor (desktop OpenGL 3.2 core, in a hidden SDL window
// of its own, so the host's renderer, whatever its backend, shares nothing with it) and reads the composed screens back.
#include "ds_core.h"
#include "pk_nds_platform.h"
#include "pk_nds_wide.h"

#include <Args.h>
#include <GPU.h>
#include <GPU3D_OpenGL.h>
#include <GPU3D_Soft.h>
#include <NDS.h>
#include <NDSCart.h>
#include <RTC.h>
#include <SPU.h>
#include <SPI_Firmware.h>
#include <Savestate.h>

#include <SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>

using namespace melonDS;

namespace {
constexpr double SAMPLE_RATE = 48000.0;

void onLog(int level, const char* message) {
  // Debug and info are melonDS's chatter; warnings and errors go to the host's log.
  if (level >= (int) Platform::LogLevel::Warn) std::fprintf(stderr, "melonDS: %s", message);
}

// DS RESOLUTION's OpenGL: a hidden window's 3.2 core context, current only while melonDS runs a frame or swaps its
// renderer, the host's context (if any) made current again after.
struct GlContext {
  SDL_Window* window = nullptr;
  SDL_GLContext context = nullptr;
  SDL_Window* prevWindow = nullptr;
  SDL_GLContext prevContext = nullptr;
  int supported = -1;  // -1 not tried, 0 no, 1 yes
  GLuint readFb = 0;

  bool start() {
    if (supported >= 0) return supported == 1;
    supported = 0;
    if (!SDL_WasInit(SDL_INIT_VIDEO)) return false;
    // The attributes are global: put the host's back once the window and context are made.
    int major = 0, minor = 0, profile = 0, flags = 0;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &major);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &minor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_FLAGS, &flags);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    remember();
    window = SDL_CreateWindow("melonDS OpenGL", 0, 0, 16, 16, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (window) context = SDL_GL_CreateContext(window);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, flags);
    if (!context || SDL_GL_MakeCurrent(window, context) != 0 || !gladLoadGLLoader((GLADloadproc) SDL_GL_GetProcAddress) ||
        !glGenFramebuffers || !glReadPixels) {
      std::fprintf(stderr, "DS RESOLUTION: no OpenGL 3.2 here (%s)\n", SDL_GetError());
      end();
      return false;
    }
    glGenFramebuffers(1, &readFb);
    restore();
    supported = 1;
    return true;
  }
  void remember() {
    prevWindow = SDL_GL_GetCurrentWindow();
    prevContext = SDL_GL_GetCurrentContext();
  }
  void current() {
    remember();
    if (context) SDL_GL_MakeCurrent(window, context);
  }
  void restore() {
    if (prevContext && prevContext != context) SDL_GL_MakeCurrent(prevWindow, prevContext);
    else if (context) SDL_GL_MakeCurrent(window, nullptr);
    prevWindow = nullptr;
    prevContext = nullptr;
  }
  void end() {
    if (context) {
      current();
      if (readFb) glDeleteFramebuffers(1, &readFb);
      readFb = 0;
      SDL_GL_MakeCurrent(window, nullptr);
      SDL_GL_DeleteContext(context);
      context = nullptr;
      if (prevContext) SDL_GL_MakeCurrent(prevWindow, prevContext);
    }
    if (window) SDL_DestroyWindow(window);
    window = nullptr;
  }
};

struct MelonCore final : DsCore {
  PkNdsHost host{};
  std::unique_ptr<NDS> nds;
  // The save memory as the game last wrote it, kept by WriteNDSSave: what the frontend flushes.
  std::vector<uint8_t> save;
  bool dirty = false;
  uint32_t writes = 0;
  std::vector<uint32_t> screens[2] = {std::vector<uint32_t>(256 * 192), std::vector<uint32_t>(256 * 192)};
  // DS RESOLUTION: the scale asked for and the one in effect (1: the software renderer), the screens at it.
  GlContext gl;
  int askedScale = 1, scale = 1;
  std::vector<uint32_t> hi[2], readback;

  MelonCore() {
    host.onSave = [](PkNdsHost* h, const uint8_t* data, uint32_t len, uint32_t, uint32_t) {
      auto* self = static_cast<MelonCore*>(h->user);
      self->save.assign(data, data + len);
      self->dirty = true;
      self->writes++;
    };
    // 1 = External: our own Stop() on the way out, not worth a line.
    host.onStop = [](PkNdsHost*, int reason) { if (reason != 1) std::fprintf(stderr, "melonDS stopped (%d)\n", reason); };
    host.user = this;
    pkNdsSetLog(onLog);
  }
  bool wide = false, wideOverworld = false, wideBattle = false, wideDrawn = false;
  ~MelonCore() override {
    if (wide) pk_nds_wide_set(nullptr, false);
    // The OpenGL renderer frees its textures and programs as it goes: in its own context.
    if (scale > 1) gl.current();
    if (nds) nds->Stop();
    nds.reset();
    if (scale > 1) gl.restore();
    gl.end();
  }
  const char* name() const override { return "melonDS"; }
  bool cheatsSupported() const override { return true; }
  void setCheats(const std::vector<std::vector<uint32_t>>& codes) override {
    if (!nds) return;
    // melonDS's AREngine runs its enabled codes on the ARM7's VBlank; the list is replaced whole.
    std::vector<ARCode> list;
    for (const auto& words : codes) {
      ARCode code{};
      code.Parent = nullptr;
      code.Enabled = true;
      code.Code.assign(words.begin(), words.end());
      list.push_back(std::move(code));
    }
    nds->AREngine.Cheats = std::move(list);
  }

  void setClock() {
    time_t now = std::time(nullptr);
    struct tm t{};
#ifdef _WIN32
    localtime_s(&t, &now);
#else
    localtime_r(&now, &t);
#endif
    nds->RTC.SetDateTime(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  }

  int language = -1;
  void setLanguage(int lang) override { language = lang; }

  bool boot(const std::string&, const std::vector<uint8_t>& rom, std::string& err) override {
    NDSArgs args;
    args.OutputSampleRate = SAMPLE_RATE;
#ifdef JIT_ENABLED
    // Fast memory catches faults with a signal handler; without it the JIT needs nothing from the host.
    args.JIT = JITArgs{32, true, true, false};
#endif
    nds = std::make_unique<NDS>(std::move(args), &host);
    nds->Reset();
    auto copy = std::make_unique<u8[]>(rom.size());
    std::memcpy(copy.get(), rom.data(), rom.size());
    auto cart = NDSCart::ParseROM(std::move(copy), (u32) rom.size(), &host, NDSCart::NDSCartArgs{});
    if (!cart) { err = "not a DS ROM melonDS can run"; return false; }
    nds->SetNDSCart(std::move(cart));
    nds->Reset();
    // The console's language in both copies of the firmware's user settings, before SetupDirectBoot copies them to RAM:
    // Europe's Mystery Dungeon carts read the chip itself (upstream PokeDaisy 1.7.1's pk_nds_firmware_language).
    if (language >= 0 && language <= 5)
      for (auto& user : nds->GetFirmware().GetUserData()) {
        user.Settings = (u16) ((user.Settings & ~7u) | (unsigned) language);
        user.UpdateChecksum();
      }
    nds->SetupDirectBoot("rom.nds");
    static_cast<SoftRenderer&>(nds->GPU.GetRenderer3D()).SetThreaded(false, nds->GPU);
    setClock();
    nds->Start();
    if (const u8* mem = nds->GetNDSSave()) save.assign(mem, mem + nds->GetNDSSaveLength());
    dirty = false;
    return true;
  }

  uint32_t read32(uint32_t a) override {
    if (a < 0x02000000 || a > 0x023ffffc) return 0;
    uint32_t v;
    std::memcpy(&v, nds->MainRAM + (a & nds->MainRAMMask & ~3u), 4);
    return v;
  }
  void write32(uint32_t a, uint32_t v) override {
    if (a >= 0x02000000 && a <= 0x023ffffc) std::memcpy(nds->MainRAM + (a & nds->MainRAMMask & ~3u), &v, 4);
  }
  const uint8_t* mainRam() const override { return nds->MainRAM; }
  size_t mainRamSize() const override { return (size_t) nds->MainRAMMask + 1; }
  const uint8_t* dtcm() const override { return nds->ARM9.DTCM; }
  void setButtons(uint32_t held) override { nds->SetKeyMask(~held & 0xFFF); }
  void setTouch(int x, int y, bool down) override {
    if (down) nds->TouchScreen((u16) std::clamp(x, 0, 255), (u16) std::clamp(y, 0, 191));
    else nds->ReleaseScreen();
  }
  // The software renderer (on this thread, as at boot) or melonDS's OpenGL one at [want].
  int applyScale() {
    if (!nds) return scale;
    const int want = wide ? 1 : askedScale;  // EXPAND's margins are drawn from the software renderer's frame
    if (want == scale) return scale;
    if (want > 1 && !gl.start()) return scale;
    gl.current();
    if (want > 1 && scale > 1) {
      static_cast<GLRenderer&>(nds->GPU.GetRenderer3D()).SetRenderSettings(false, want);
    } else if (want > 1) {
      auto renderer = GLRenderer::New();
      if (!renderer) {
        std::fprintf(stderr, "DS RESOLUTION: melonDS's OpenGL renderer didn't start\n");
        gl.restore();
        return scale;
      }
      renderer->SetRenderSettings(false, want);
      nds->GPU.SetRenderer3D(std::move(renderer));
    } else {
      nds->GPU.SetRenderer3D(std::make_unique<SoftRenderer>());
      static_cast<SoftRenderer&>(nds->GPU.GetRenderer3D()).SetThreaded(false, nds->GPU);
    }
    gl.restore();
    scale = want;
    for (auto& h : hi) h.assign(size_t(256 * scale) * (192 * scale), 0xFF000000u);
    return scale;
  }
  int setResolution(int s) override {
    askedScale = std::clamp(s, 1, 8);
    return applyScale();
  }
  int resolutionSupported() const override { return gl.supported; }
  const uint32_t* framebufferHi(int s, int* w, int* h) override {
    if (scale < 2) return nullptr;
    if (w) *w = 256 * scale;
    if (h) *h = 192 * scale;
    return hi[s ? 1 : 0].data();
  }
  // The compositor's picture (both screens, 2 rows a scale between them) read back: the screens at the scale, and at
  // 1x the middle texel of each DS pixel (the 2D is drawn whole pixels, so it reads as the software renderer's).
  void readScreens(int fb) {
    const int w = 256 * scale, h = 192 * scale, full = (384 + 2) * scale;
    readback.resize(size_t(w) * full);
    nds->GPU.GetRenderer3D().BindOutputTexture(fb);
    GLint tex = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl.readFb);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, (GLuint) tex, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    // The compositor keeps melonDS's xRGB words' byte order (blue first): read as RGBA, they come out ARGB.
    glReadPixels(0, 0, w, full, GL_RGBA, GL_UNSIGNED_BYTE, readback.data());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    // Row 0 of the read is the texture's row 0: the top screen's first line (the compositor draws it there).
    for (int s = 0; s < 2; s++) {
      const uint32_t* src = readback.data() + size_t(s) * (192 + 2) * scale * w;
      uint32_t* out = hi[s].data();
      for (size_t i = 0, n = size_t(w) * h; i < n; i++) out[i] = src[i] | 0xFF000000u;
      const int mid = scale / 2;
      for (int y = 0; y < 192; y++) {
        const uint32_t* row = out + size_t(y * scale + mid) * w + mid;
        uint32_t* low = screens[s].data() + y * 256;
        for (int x = 0; x < 256; x++) low[x] = row[x * scale];
      }
    }
  }
  void runFrame() override {
    if (scale > 1) {
      gl.current();
      nds->RunFrame();
      readScreens(nds->GPU.FrontBuffer);
      gl.restore();
      return;
    }
    nds->RunFrame();
    int fb = nds->GPU.FrontBuffer;
    for (int s = 0; s < 2; s++) {
      const u32* src = nds->GPU.Framebuffer[fb][s].get();
      if (!src) continue;
      // melonDS draws xRGB; SDL's ARGB8888 wants the alpha set.
      for (int i = 0; i < 256 * 192; i++) screens[s][i] = src[i] | 0xFF000000u;
    }
    // EXPAND: the wide frame from this frame's top screen and the slices drawn after the last one, then the next's.
    if (wide) wideDrawn = pk_nds_wide_frame(nds.get(), nds->GPU.Framebuffer[fb][0].get(), true, wideOverworld, true, wideBattle);
  }
  bool wideAvailable() const override { return true; }
  void wideEnable(bool on) override {
    if (wide == on) return;
    wide = on;
    wideDrawn = false;
    applyScale();  // EXPAND: back to the software renderer while it's on, the asked scale again after
    pk_nds_wide_set(nds.get(), on);
  }
  void wideState(bool overworld, bool battle) override { wideOverworld = overworld; wideBattle = battle; }
  void wideWindow(int x, int y, int w, int h) override { pk_nds_wide_need(-x, x + w - 256, -y, y + h - 192); }
  bool wideView(uint32_t* out, int x, int y, int w, int h) override {
    if (!wide || !wideDrawn) return false;
    pk_nds_wide_view(out, x, y, w, h);
    // 0xAABBGGRR (the app's upload format) to the host's ARGB.
    for (size_t i = 0, n = size_t(w) * h; i < n; i++) {
      uint32_t p = out[i];
      out[i] = 0xFF000000u | ((p & 0xFF) << 16) | (p & 0xFF00) | ((p >> 16) & 0xFF);
    }
    return true;
  }
  bool topFadedOut() const override {
    u32 mb = nds->GPU.GPU2D_A.MasterBrightness;
    return ((mb >> 14) == 1 || (mb >> 14) == 2) && (mb & 0x1F) >= 16;
  }
  const uint32_t* framebuffer(int screen) override { return screens[screen ? 1 : 0].data(); }
  size_t takeAudio(int16_t* out, size_t maxFrames) override {
    return (size_t) std::max(0, nds->SPU.ReadOutput(out, (int) maxFrames));
  }
  double audioRate() const override { return SAMPLE_RATE; }

  std::vector<uint8_t> battery() const override { return save; }
  bool loadBattery(const std::vector<uint8_t>& data) override {
    // Only a save of this cart's size: a smaller or bigger file would be cut or padded and then written back over.
    if (data.empty() || data.size() != nds->GetNDSSaveLength()) return false;
    nds->SetNDSSave(data.data(), (u32) data.size());
    save = data;
    dirty = false;
    return true;
  }
  void restoreBattery(const std::vector<uint8_t>& data, bool wasDirty) override {
    // Straight into the cart's memory: SetNDSSave would count as the game writing it.
    if (u8* mem = nds->GetNDSSave())
      std::memcpy(mem, data.data(), std::min<size_t>(data.size(), nds->GetNDSSaveLength()));
    save = data;
    dirty = wasDirty;
  }
  bool batteryDirty() const override { return dirty; }
  void clearBatteryDirty() override { dirty = false; }
  uint32_t batteryWrites() const override { return writes; }

  bool saveState(std::vector<uint8_t>& out, std::string& err) override {
    Savestate st;
    if (scale > 1) gl.current();  // the OpenGL renderer may touch its textures in a state
    const bool ok = nds->DoSavestate(&st) && !st.Error;
    if (scale > 1) gl.restore();
    if (!ok) { err = "melonDS couldn't take a state"; return false; }
    st.Finish();
    auto* p = static_cast<const uint8_t*>(st.Buffer());
    out.assign(p, p + st.Length());
    return true;
  }
  bool loadState(const std::vector<uint8_t>& data, bool keepBattery, std::string& err) override {
    if (data.size() < 16) { err = "truncated state"; return false; }
    std::vector<uint8_t> before = save;
    bool wasDirty = dirty;
    std::vector<uint8_t> copy = data;
    Savestate st(copy.data(), (u32) copy.size(), false);
    if (st.Error) { err = "not a melonDS state for this cart"; return false; }
    if (scale > 1) gl.current();
    const bool ok = nds->DoSavestate(&st) && !st.Error;
    if (scale > 1) gl.restore();
    if (!ok) { err = "not a melonDS state for this cart"; return false; }
    // The state's clock is the moment it was taken: the DS keeps the real time, as at boot.
    setClock();
    if (keepBattery) restoreBattery(before, wasDirty);
    return true;
  }
  uint64_t frameCount() const override { return nds->NumFrames; }
  const char* stateTag() const override { return ".melonds"; }
  bool saveBesideRom() const override { return true; }
};
}

std::unique_ptr<DsCore> ds_core_create() { return std::make_unique<MelonCore>(); }

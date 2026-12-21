// GPL-3.0. DsCore over melonDS (third_party/melonds, pinned to 1.1 with the app's patch), set up the way the Android
// app's DS core (app/src/main/cpp/nds/pk_nds.cpp) does: FreeBIOS and generated firmware, direct boot, the software
// renderer on the emulation thread, the JIT without fast memory, melonDS's Platform layer from pk_nds_platform.cpp.
// DS RESOLUTION swaps in melonDS's own OpenGL renderer (desktop OpenGL 3.2 core, in a hidden SDL window of its own, so
// the host's renderer, whatever its backend, shares nothing with it) and the app's compositor (pk_nds_gl_shaders.h,
// as pk_nds_gl.cpp runs it on Android), and reads the composed screens back. With EXPAND the renderer draws the
// margins and the screen as one picture (pk_nds_wide.cpp's GPU mode) and the compositor puts the window shown together
// at the scale.
#include "ds_core.h"
#include "pk_nds_gl_shaders.h"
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
// EXPAND's window at most this many texels (pk_nds_gl.cpp's OUT_BUDGET): a far zoom-out is put together at a lower scale.
constexpr long long OUT_BUDGET = 256LL * 8 * 192 * 8 * 3 / 2;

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

// The app's compositor (pk_nds_gl_shaders.h) on desktop OpenGL: the frame's 2D lines (melonDS's accelerated layout)
// and its 3D put together, with EXPAND's margins, into a texture of our own and read back.
struct Compositor {
  GLuint prog = 0, vao = 0, vbo = 0, screenTex = 0, planTex = 0;
  int planW = 0, planH = 0;
  GLint uWin = -1, uFlip = -1, u3DView = -1, u3DScale = -1, uPlanRect = -1, uBoth = -1, uBackdrop = -1, uBlend = -1, uFx = -1;
  struct Target { GLuint fb = 0, tex = 0; int w = 0, h = 0; } both, window;

  static GLuint compile(GLenum type, const char* body) {
    GLuint s = glCreateShader(type);
    const char* src[2] = {"#version 150\n", body};
    glShaderSource(s, 2, src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      char log[1024];
      glGetShaderInfoLog(s, sizeof log, nullptr, log);
      std::fprintf(stderr, "DS RESOLUTION: compositor shader: %s\n", log);
      glDeleteShader(s);
      return 0;
    }
    return s;
  }
  static void texture(GLuint& t) {
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  }
  bool start() {
    if (prog) return true;
    GLuint vs = compile(GL_VERTEX_SHADER, PK_NDS_GL_VS), fs = compile(GL_FRAGMENT_SHADER, PK_NDS_GL_FS);
    if (!vs || !fs) {
      if (vs) glDeleteShader(vs);
      if (fs) glDeleteShader(fs);
      return false;
    }
    prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glBindAttribLocation(prog, 0, "aPos");
    glBindFragDataLocation(prog, 0, "oColor");
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
      char log[1024];
      glGetProgramInfoLog(prog, sizeof log, nullptr, log);
      std::fprintf(stderr, "DS RESOLUTION: compositor link: %s\n", log);
      glDeleteProgram(prog);
      prog = 0;
      return false;
    }
    glUseProgram(prog);
    glUniform1i(glGetUniformLocation(prog, "uScreen"), 0);
    glUniform1i(glGetUniformLocation(prog, "u3D"), 1);
    glUniform1i(glGetUniformLocation(prog, "uPlan"), 2);
    uWin = glGetUniformLocation(prog, "uWin");
    uFlip = glGetUniformLocation(prog, "uFlip");
    u3DView = glGetUniformLocation(prog, "u3DView");
    u3DScale = glGetUniformLocation(prog, "u3DScale");
    uPlanRect = glGetUniformLocation(prog, "uPlanRect");
    uBoth = glGetUniformLocation(prog, "uBoth");
    uBackdrop = glGetUniformLocation(prog, "uBackdrop");
    uBlend = glGetUniformLocation(prog, "uBlend");
    uFx = glGetUniformLocation(prog, "uFx");
    glUseProgram(0);
    const float quad[] = {-1, -1, 1, -1, -1, 1, 1, 1};
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    glBindVertexArray(0);
    texture(screenTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8UI, 256 * 3 + 1, 192 * 2, 0, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, nullptr);
    texture(planTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    planW = planH = 1;
    return true;
  }
  void end() {
    if (prog) glDeleteProgram(prog);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (vbo) glDeleteBuffers(1, &vbo);
    GLuint tex[] = {screenTex, planTex, both.tex, window.tex};
    glDeleteTextures(4, tex);
    GLuint fbs[] = {both.fb, window.fb};
    glDeleteFramebuffers(2, fbs);
    *this = Compositor();
  }
  static void bindTarget(Target& t, int w, int h) {
    if (!t.fb) {
      glGenFramebuffers(1, &t.fb);
      texture(t.tex);
    }
    if (t.w != w || t.h != h) {
      glBindTexture(GL_TEXTURE_2D, t.tex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
      glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
      t.w = w;
      t.h = h;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    glViewport(0, 0, w, h);
  }
  // The frame's inputs: its 2D lines (both screens), its 3D (the colour texture [color], holding [view]), EXPAND's plan
  // over [x, y, w, h] (DS pixels round the screen) when there is one.
  void inputs(const GPU& gpu, GLRenderer& r, int color, const GLRenderer::View& view, bool margins, int x, int y, int w,
              int h) {
    int fb = gpu.FrontBuffer;
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glColorMaski(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(prog);
    glBindVertexArray(vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, screenTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256 * 3 + 1, 192, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, gpu.Framebuffer[fb][0].get());
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 192, 256 * 3 + 1, 192, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, gpu.Framebuffer[fb][1].get());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, r.GetColorTexture(color));
    glUniform4i(u3DView, view.OffX, view.OffY, view.ViewW, view.ViewH);
    glUniform1i(u3DScale, view.Scale);
    PkNdsWidePlan plan;
    if (margins) pk_nds_wide_plan(&plan);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, planTex);
    int px0 = std::max(plan.x0, x), py0 = std::max(plan.y0, y), px1 = std::min(plan.x1, x + w), py1 = std::min(plan.y1, y + h);
    if (plan.valid && px1 > px0 && py1 > py0) {
      int pw = px1 - px0, ph = py1 - py0;
      if (pw > planW || ph > planH) {
        planW = std::max(pw, planW);
        planH = std::max(ph, planH);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, planW, planH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
      }
      glPixelStorei(GL_UNPACK_ROW_LENGTH, plan.stride);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, plan.px + (ptrdiff_t) py0 * plan.stride + px0);
      glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
      glUniform4i(uPlanRect, px0, py0, pw, ph);
      glUniform3i(uBackdrop, (GLint) (plan.backdrop & 0x3F), (GLint) ((plan.backdrop >> 8) & 0x3F),
                  (GLint) ((plan.backdrop >> 16) & 0x3F));
      glUniform4i(uBlend, (GLint) plan.blendCnt, (GLint) plan.eva, (GLint) plan.evb, (GLint) plan.brightness);
      glUniform2i(uFx, (GLint) plan.fx, (GLint) plan.fxTargets);
    } else {
      glUniform4i(uPlanRect, 0, 0, 0, 0);
    }
  }
  // [x, y, w, h] (DS pixels; both: the two screens stacked, rows 0 to 383) into [t] at [scale] texels a pixel, read
  // back into [out] as the host's ARGB, the window's top row first.
  void compose(Target& t, float x, float y, int w, int h, int scale, bool bothScreens, std::vector<uint32_t>& out) {
    const int ow = w * scale, oh = h * scale;
    bindTarget(t, ow, oh);
    glUniform4f(uWin, x, y, (float) w, (float) h);
    glUniform1i(uFlip, 0);
    glUniform1i(uBoth, bothScreens ? 1 : 0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    out.resize(size_t(ow) * oh);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, ow, oh, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
    // R, G, B, A bytes: 0xAABBGGRR words, to 0xAARRGGBB.
    for (uint32_t& p : out) p = 0xFF000000u | ((p & 0xFF) << 16) | (p & 0xFF00) | ((p >> 16) & 0xFF);
  }
  void done() {
    glBindVertexArray(0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glActiveTexture(GL_TEXTURE0);
    glUseProgram(0);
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
  // The compositor, and what melonDS's renderer drew for the frame shown (BlitHook, at its VBlank).
  Compositor comp;
  GLRenderer* glr = nullptr;
  int shownColor = 0;
  GLRenderer::View shownView{};
  // EXPAND at the scale: the window the host shows (wideWindow), the last one put together, at its scale.
  int winX = 0, winY = 0, winW = 0, winH = 0;
  std::vector<uint32_t> wideHi;
  int wideHiX = 0, wideHiY = 0, wideHiW = 0, wideHiH = 0, wideHiScale = 0;
  static void onBlit(const GPU&, GLRenderer& r, void* user) {
    auto* self = static_cast<MelonCore*>(user);
    self->shownColor = r.GetCurrentColor();
    self->shownView = r.GetView(self->shownColor);
  }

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
    if (scale > 1) {
      comp.end();
      gl.restore();
    }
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
  // The software renderer (on this thread, as at boot) or melonDS's OpenGL one at [want], with EXPAND's list (drawn
  // while EXPAND is on) and our compositor at its VBlank, as the app's GPU mode.
  int applyScale() {
    if (!nds) return scale;
    const int want = askedScale;
    if (want == scale) return scale;
    if (want > 1 && !gl.start()) return scale;
    gl.current();
    GLint maxTexture = 4096;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexture);
    if (want > 1 && scale > 1) {
      glr->SetRenderSettings(false, want);
    } else if (want > 1) {
      auto renderer = comp.start() ? GLRenderer::New() : nullptr;
      if (!renderer) {
        std::fprintf(stderr, "DS RESOLUTION: melonDS's OpenGL renderer didn't start\n");
        comp.end();
        gl.restore();
        return scale;
      }
      renderer->SetRenderSettings(false, want);
      renderer->BlitHook = onBlit;
      renderer->BlitHookUser = this;
      renderer->Wide = pk_nds_wide_gpu_list();
      glr = renderer.get();
      nds->GPU.SetRenderer3D(std::move(renderer));
    } else {
      nds->GPU.SetRenderer3D(std::make_unique<SoftRenderer>());
      static_cast<SoftRenderer&>(nds->GPU.GetRenderer3D()).SetThreaded(false, nds->GPU);
      glr = nullptr;
      comp.end();
    }
    pk_nds_wide_gpu(want > 1, want, maxTexture);
    shownColor = 0;
    shownView = GLRenderer::View();
    wideHiScale = 0;
    wideDrawn = false;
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
  // The frame put together by the compositor: both screens at the scale (and at 1x the middle texel of each DS pixel:
  // the 2D is drawn whole pixels, so it reads as the software renderer's), and with EXPAND on the window shown, margins
  // and all, at the scale (less where it would be too big).
  void composeFrame() {
    comp.inputs(nds->GPU, *glr, shownColor, shownView, wide, winX, winY, winW, winH);
    comp.compose(comp.both, 0, 0, 256, 384, scale, true, readback);
    const int w = 256 * scale, h = 192 * scale;
    for (int s = 0; s < 2; s++) {
      const uint32_t* src = readback.data() + size_t(s) * h * w;
      std::copy(src, src + size_t(w) * h, hi[s].begin());
      const int mid = scale / 2;
      for (int y = 0; y < 192; y++) {
        const uint32_t* row = hi[s].data() + size_t(y * scale + mid) * w + mid;
        uint32_t* low = screens[s].data() + y * 256;
        for (int x = 0; x < 256; x++) low[x] = row[x * scale];
      }
    }
    wideHiScale = 0;
    if (wide && wideDrawn && (wideOverworld || wideBattle) && winW > 0 && winH > 0) {
      int s = scale;
      while (s > 1 && ((long long) winW * winH * s * s > OUT_BUDGET || std::max(winW, winH) * s > 8192)) s--;
      comp.compose(comp.window, (float) winX, (float) winY, winW, winH, s, false, wideHi);
      wideHiX = winX, wideHiY = winY, wideHiW = winW, wideHiH = winH, wideHiScale = s;
    }
    comp.done();
  }
  void runFrame() override {
    if (scale > 1) {
      gl.current();
      nds->RunFrame();
      // EXPAND: the margins' plan from the last frame's top screen as shown, and the list for the next frame.
      if (wide) {
        pk_nds_wide_gpu_want(wideOverworld || wideBattle);
        wideDrawn = pk_nds_wide_frame(nds.get(), screens[0].data(), true, wideOverworld, true, wideBattle);
      }
      composeFrame();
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
    wideHiScale = 0;
    pk_nds_wide_set(nds.get(), on);
  }
  void wideState(bool overworld, bool battle) override { wideOverworld = overworld; wideBattle = battle; }
  void wideWindow(int x, int y, int w, int h) override {
    winX = x, winY = y, winW = w, winH = h;
    pk_nds_wide_need(-x, x + w - 256, -y, y + h - 192);
  }
  const uint32_t* wideViewHi(int* x, int* y, int* w, int* h, int* s) override {
    if (!wide || scale < 2 || wideHiScale < 1) return nullptr;
    *x = wideHiX, *y = wideHiY, *w = wideHiW, *h = wideHiH, *s = wideHiScale;
    return wideHi.data();
  }
  bool wideView(uint32_t* out, int x, int y, int w, int h) override {
    // At a scale the margins are the compositor's (wideViewHi): the slices aren't drawn.
    if (!wide || !wideDrawn || scale > 1) return false;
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

// GPL-3.0, see ../NOTICE. SHADER > PRESET: see slang.h.
#include "slang.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#ifdef POCKET_SLANG
#include <SDL_opengl.h>

extern "C" {
struct PdSlang;
PdSlang *pd_slang_new(const char *path, void *(*getProc)(const char *), char *err, size_t errLen);
bool pd_slang_frame(PdSlang *s, unsigned inTex, unsigned inW, unsigned inH, unsigned outTex, unsigned outW,
                    unsigned outH, uint64_t frame);
void pd_slang_free(PdSlang *s);
}

namespace {
// The few GL calls made here, from the hidden context (no link to the system's GL library).
struct Gl {
  void(APIENTRY *GenTextures)(GLsizei, GLuint *);
  void(APIENTRY *DeleteTextures)(GLsizei, const GLuint *);
  void(APIENTRY *BindTexture)(GLenum, GLuint);
  void(APIENTRY *TexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
  void(APIENTRY *TexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
  void(APIENTRY *TexParameteri)(GLenum, GLenum, GLint);
  void(APIENTRY *PixelStorei)(GLenum, GLint);
  void(APIENTRY *GetTexImage)(GLenum, GLint, GLenum, GLenum, void *);
  const GLubyte *(APIENTRY *GetString)(GLenum);
} gl;

SDL_Window *win;
SDL_GLContext ctx;
bool tried, ready;
std::string want, failed, error, reported;
std::vector<uint32_t> up, down;

// One picture's own chain, GL textures and SDL texture: a DS or 3DS game draws two screens a frame, often at two
// sizes, and a preset keeps history (previous frames, feedback passes) per picture. Keyed by the caller's key and
// renderer, like shader.cpp's slots.
struct Slot {
  const void *key = nullptr;
  SDL_Renderer *r = nullptr;
  PdSlang *chain = nullptr;
  std::string loaded;
  GLuint tex[2] = {0, 0};
  int inW = 0, inH = 0, outW = 0, outH = 0;
  uint64_t frames = 0;
  SDL_Texture *out = nullptr;
  int texW = 0, texH = 0;
  unsigned used = 0;
};
Slot slots[4];
unsigned tick;

void *proc(const char *name) { return SDL_GL_GetProcAddress(name); }

template <typename F> bool load(F &f, const char *name) {
  f = reinterpret_cast<F>(SDL_GL_GetProcAddress(name));
  return f != nullptr;
}

// The hidden window and its OpenGL 3.3 core context, once; the caller's context is current again afterwards.
bool start() {
  if (tried)
    return ready;
  tried = true;
  SDL_Window *wasWin = SDL_GL_GetCurrentWindow();
  SDL_GLContext wasCtx = SDL_GL_GetCurrentContext();
  int major = 0, minor = 0, profile = 0;
  SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &major);
  SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &minor);
  SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  win = SDL_CreateWindow("PokeDaisy shaders", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 16, 16,
                         SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN | SDL_WINDOW_SKIP_TASKBAR);
  if (win)
    ctx = SDL_GL_CreateContext(win);
  // The attributes as they were: SDL's own OpenGL renderer reads them when it makes its context.
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);
  if (!ctx) {
    std::fprintf(stderr, "pokedaisy: no OpenGL 3.3 for SHADER > PRESET: %s\n", SDL_GetError());
    if (win)
      SDL_DestroyWindow(win);
    win = nullptr;
    error = "This computer has no OpenGL 3.3 for presets";
    return false;
  }
  ready = load(gl.GenTextures, "glGenTextures") && load(gl.DeleteTextures, "glDeleteTextures") &&
          load(gl.BindTexture, "glBindTexture") && load(gl.TexImage2D, "glTexImage2D") &&
          load(gl.TexSubImage2D, "glTexSubImage2D") && load(gl.TexParameteri, "glTexParameteri") &&
          load(gl.PixelStorei, "glPixelStorei") && load(gl.GetTexImage, "glGetTexImage") &&
          load(gl.GetString, "glGetString");
  // A context that isn't really 3.3 (Windows' software GL 1.1 without a driver): no shaders to load.
  bool modern = false;
  if (ready) {
    const char *version = reinterpret_cast<const char *>(gl.GetString(GL_VERSION));
    int vMajor = 0, vMinor = 0;
    modern = version && std::sscanf(version, "%d.%d", &vMajor, &vMinor) == 2 &&
             (vMajor > 3 || (vMajor == 3 && vMinor >= 3)) && SDL_GL_GetProcAddress("glCreateShader");
    if (!modern)
      std::fprintf(stderr, "pokedaisy: OpenGL %s is too old for SHADER > PRESET\n", version ? version : "(none)");
  }
  if (wasCtx)
    SDL_GL_MakeCurrent(wasWin, wasCtx);
  if (!ready)
    error = "This computer's OpenGL is missing calls presets need";
  else if (!modern) {
    error = "This computer has no OpenGL 3.3 for presets";
    ready = false;
  }
  return ready;
}

// Makes the hidden context current for one draw, and the caller's again when it goes.
struct Current {
  SDL_Window *wasWin = SDL_GL_GetCurrentWindow();
  SDL_GLContext wasCtx = SDL_GL_GetCurrentContext();
  bool ok = SDL_GL_MakeCurrent(win, ctx) == 0;
  ~Current() {
    if (wasCtx)
      SDL_GL_MakeCurrent(wasWin, wasCtx);
  }
};

void size(GLuint t, int w, int h) {
  gl.BindTexture(GL_TEXTURE_2D, t);
  gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_BGRA, GL_UNSIGNED_BYTE, nullptr);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0); // one level: complete without mipmaps
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}
// Lets a slot go: its chain and GL textures on our context (made current by the caller), its SDL texture.
void drop(Slot &s) {
  if (s.chain)
    pd_slang_free(s.chain);
  if (s.tex[0])
    gl.DeleteTextures(2, s.tex);
  if (s.out)
    SDL_DestroyTexture(s.out);
  s = Slot();
}

Slot &slotFor(SDL_Renderer *r, const void *key) {
  Slot *best = &slots[0];
  for (auto &s : slots) {
    if (s.key == key && s.r == r)
      return s;
    if (s.used < best->used)
      best = &s;
  }
  drop(*best);
  best->key = key;
  best->r = r;
  return *best;
}
} // namespace

extern "C" {
bool pocket_slang_built(void) { return true; }

void pocket_slang_use(const char *path) {
  std::string pick = path ? path : "";
  if (pick != want)
    failed.clear(); // another pick: a preset that failed gets another try once it's picked again
  want = pick;
}

bool pocket_slang_draw(SDL_Renderer *r, const void *key, const uint32_t *px, int pitch, int w, int h,
                       const SDL_Rect *dst) {
  if (want.empty() || want == failed || !r || !px || w <= 0 || h <= 0 || !dst || dst->w <= 0 || dst->h <= 0)
    return false;
  if (!start())
    return false;
  // The output at the size it's shown, up to 4K's pixels (past that SDL scales it the rest of the way).
  int ow = dst->w, oh = dst->h;
  const double most = 3840.0 * 2160.0;
  if (double(ow) * oh > most) {
    double k = std::sqrt(most / (double(ow) * oh));
    ow = std::max(1, int(ow * k));
    oh = std::max(1, int(oh * k));
  }
  Slot *slot;
  {
    Current on;
    if (!on.ok)
      return false;
    Slot &s = slotFor(r, key);
    slot = &s;
    s.used = ++tick;
    if (s.loaded != want) { // a new pick: compile it (once; a preset that fails stays failed until another is picked)
      if (s.chain)
        pd_slang_free(s.chain);
      char why[512] = "";
      s.chain = pd_slang_new(want.c_str(), proc, why, sizeof why);
      s.loaded = want;
      s.frames = 0;
      if (!s.chain) {
        failed = want;
        std::fprintf(stderr, "pokedaisy: preset %s: %s\n", want.c_str(), why);
        char name[48];
        pocket_slang_name(want.c_str(), name, sizeof name);
        error = std::string("Couldn't load the preset ") + name + " (the log says why)";
        return false;
      }
    }
    if (!s.tex[0])
      gl.GenTextures(2, s.tex);
    if (w != s.inW || h != s.inH) {
      size(s.tex[0], w, h);
      s.inW = w, s.inH = h;
    }
    if (ow != s.outW || oh != s.outH) {
      size(s.tex[1], ow, oh);
      s.outW = ow, s.outH = oh;
    }
    up.resize(size_t(w) * h);
    for (int y = 0; y < h; y++) {
      const uint32_t *row = px + size_t(y) * pitch;
      uint32_t *out = up.data() + size_t(y) * w;
      for (int x = 0; x < w; x++)
        out[x] = row[x] | 0xFF000000u; // opaque: a preset may read alpha
    }
    gl.BindTexture(GL_TEXTURE_2D, s.tex[0]);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, up.data());
    if (!pd_slang_frame(s.chain, s.tex[0], unsigned(w), unsigned(h), s.tex[1], unsigned(ow), unsigned(oh), s.frames++))
      return false;
    down.resize(size_t(ow) * oh);
    gl.BindTexture(GL_TEXTURE_2D, s.tex[1]);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl.GetTexImage(GL_TEXTURE_2D, 0, GL_BGRA, GL_UNSIGNED_BYTE, down.data());
  }
  Slot &s = *slot;
  if (!s.out || s.texW != ow || s.texH != oh) {
    if (s.out)
      SDL_DestroyTexture(s.out);
    s.out = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, ow, oh);
    s.texW = ow, s.texH = oh;
    if (!s.out)
      return false;
    SDL_SetTextureScaleMode(s.out, SDL_ScaleModeLinear);
  }
  if (SDL_UpdateTexture(s.out, nullptr, down.data(), ow * 4) < 0)
    return false;
  return SDL_RenderCopy(r, s.out, nullptr, dst) == 0;
}

const char *pocket_slang_error(void) {
  if (error.empty() || error == reported)
    return "";
  reported = error;
  return reported.c_str();
}

void pocket_slang_free(void) {
  // The renderer is going away: every slot with it (their chains and GL textures on our context too).
  if (!ready) {
    for (auto &s : slots) {
      if (s.out)
        SDL_DestroyTexture(s.out);
      s = Slot();
    }
    return;
  }
  Current on;
  for (auto &s : slots)
    if (on.ok)
      drop(s);
    else {
      if (s.out)
        SDL_DestroyTexture(s.out);
      s.out = nullptr, s.key = nullptr, s.r = nullptr, s.used = 0;
    }
}
}
#else
extern "C" {
bool pocket_slang_built(void) { return false; }
void pocket_slang_use(const char *) {}
bool pocket_slang_draw(SDL_Renderer *, const void *, const uint32_t *, int, int, int, const SDL_Rect *) { return false; }
const char *pocket_slang_error(void) { return ""; }
void pocket_slang_free(void) {}
}
#endif

extern "C" void pocket_slang_name(const char *path, char *out, size_t size) {
  if (!out || !size)
    return;
  out[0] = 0;
  if (!path || !*path)
    return;
  const char *base = path;
  for (const char *p = path; *p; p++)
    if (*p == '/' || *p == '\\')
      base = p + 1;
  std::string name = base;
  if (name.size() > 7 && name.compare(name.size() - 7, 7, ".slangp") == 0)
    name.resize(name.size() - 7);
  for (auto &ch : name)
    ch = ch == '_' ? ' ' : char(std::toupper(static_cast<unsigned char>(ch)));
  std::snprintf(out, size, "%s", name.c_str());
}

// GPL-3.0. The SDL host's 3DS games (POCKET_AZAHAR): one cart from the game list played on Azahar (n3ds_core.h), its two
// screens placed in the window, the keyboard, pads and mouse as the 3DS's buttons, circle pad and stylus. The first
// step of the Android app's 3DS wing on the desktop: the DS frontend's layouts, states, fast-forward, the companion and
// the field camera come next.
#include "n3ds_cart.h"
#include "n3ds_core.h"

#include <SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

extern "C" {
#include "pd_png.h"
}

namespace fs = std::filesystem;

// The host's hooks (main.c), as the DS frontend has them: its controller bookkeeping, its own keys (FULLSCREEN: F11,
// Alt+Enter, L3 + R3; true = taken), its present (screenshot, DISPLAY ORIENTATION) and a window point (0..1) turned
// back into drawing pixels; BUTTON LAYOUT XBOX (the bottom face button is A).
extern "C" {
void (*pd_n3ds_device_event)(const SDL_Event*) = nullptr;
bool (*pd_n3ds_host_event)(const SDL_Event*) = nullptr;
void (*pd_n3ds_present)(void) = nullptr;
void (*pd_n3ds_point)(float, float, float*, float*) = nullptr;
int pd_n3ds_xbox_layout = 0;
}

namespace {

uint32_t keyboard_bit(SDL_Keycode k) {
  switch (k) {
    case SDLK_z: return n3ds::BTN_A;
    case SDLK_x: return n3ds::BTN_B;
    case SDLK_s: return n3ds::BTN_X;
    case SDLK_a: return n3ds::BTN_Y;
    case SDLK_q: return n3ds::BTN_L;
    case SDLK_e: return n3ds::BTN_R;
    case SDLK_1: return n3ds::BTN_ZL;
    case SDLK_3: return n3ds::BTN_ZR;
    case SDLK_RETURN: return n3ds::BTN_START;
    case SDLK_BACKSPACE: return n3ds::BTN_SELECT;
    case SDLK_UP: return n3ds::BTN_UP;
    case SDLK_DOWN: return n3ds::BTN_DOWN;
    case SDLK_LEFT: return n3ds::BTN_LEFT;
    case SDLK_RIGHT: return n3ds::BTN_RIGHT;
    default: return 0;
  }
}
// SDL reports pads by position: the right face button is A on a Nintendo layout, the bottom one with XBOX.
uint32_t pad_bit(int b) {
  if (pd_n3ds_xbox_layout) switch (b) {
      case SDL_CONTROLLER_BUTTON_A: return n3ds::BTN_A;
      case SDL_CONTROLLER_BUTTON_B: return n3ds::BTN_B;
      case SDL_CONTROLLER_BUTTON_X: return n3ds::BTN_Y;
      case SDL_CONTROLLER_BUTTON_Y: return n3ds::BTN_X;
      default: break;
    }
  switch (b) {
    case SDL_CONTROLLER_BUTTON_B: return n3ds::BTN_A;
    case SDL_CONTROLLER_BUTTON_A: return n3ds::BTN_B;
    case SDL_CONTROLLER_BUTTON_Y: return n3ds::BTN_X;
    case SDL_CONTROLLER_BUTTON_X: return n3ds::BTN_Y;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return n3ds::BTN_L;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return n3ds::BTN_R;
    case SDL_CONTROLLER_BUTTON_START: return n3ds::BTN_START;
    case SDL_CONTROLLER_BUTTON_BACK: return n3ds::BTN_SELECT;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return n3ds::BTN_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return n3ds::BTN_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return n3ds::BTN_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return n3ds::BTN_RIGHT;
    default: return 0;
  }
}

struct Box {
  float x = 0, y = 0, w = 0, h = 0;
  bool contains(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};
// Both screens as large as the window allows: the touch screen under the top one, or beside it when that's larger
// (a wide window). Each keeps its shape; the pair is centred.
struct Placement {
  Box top, bottom;
};
Placement place(int w, int h) {
  const float stacked = std::min(float(w) / n3ds::TOP_W, float(h) / (n3ds::TOP_H + n3ds::BOTTOM_H));
  const float side = std::min(float(w) / (n3ds::TOP_W + n3ds::BOTTOM_W), float(h) / n3ds::TOP_H);
  Placement p;
  if (stacked >= side) {
    const float s = stacked, x0 = (w - n3ds::TOP_W * s) / 2, y0 = (h - (n3ds::TOP_H + n3ds::BOTTOM_H) * s) / 2;
    p.top = {x0, y0, n3ds::TOP_W * s, n3ds::TOP_H * s};
    p.bottom = {x0 + (n3ds::TOP_W - n3ds::BOTTOM_W) * s / 2, y0 + n3ds::TOP_H * s, n3ds::BOTTOM_W * s, n3ds::BOTTOM_H * s};
  } else {
    const float s = side, x0 = (w - (n3ds::TOP_W + n3ds::BOTTOM_W) * s) / 2, y0 = (h - n3ds::TOP_H * s) / 2;
    p.top = {x0, y0, n3ds::TOP_W * s, n3ds::TOP_H * s};
    p.bottom = {x0 + n3ds::TOP_W * s, y0, n3ds::BOTTOM_W * s, n3ds::BOTTOM_H * s};
  }
  return p;
}

std::string stamp_now() {
  const std::time_t t = std::time(nullptr);
  char s[32];
  std::strftime(s, sizeof s, "%Y%m%d-%H%M%S", std::localtime(&t));
  return s;
}

struct Texture {
  SDL_Texture* p = nullptr;
  int w = 0, h = 0;
  ~Texture() {
    if (p) SDL_DestroyTexture(p);
  }
  bool fit(SDL_Renderer* r, int width, int height) {
    if (p && w == width && h == height) return true;
    if (p) SDL_DestroyTexture(p);
    p = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    w = width, h = height;
    return p != nullptr;
  }
};

// POCKET_N3DS_KEYS=FRAME:MASK:FRAMES,... and POCKET_N3DS_TAPS=FRAME:X:Y:FRAMES,... (touch-screen pixels): headless input.
struct Press {
  int at, n;
  uint32_t mask;
  int x, y;
};
std::vector<Press> script(const char* env, bool taps) {
  std::vector<Press> out;
  const char* s = std::getenv(env);
  while (s && *s) {
    Press p{};
    int used = 0;
    const int got = taps ? std::sscanf(s, "%d:%d:%d:%d%n", &p.at, &p.x, &p.y, &p.n, &used)
                         : std::sscanf(s, "%d:%u:%d%n", &p.at, &p.mask, &p.n, &used);
    if (got != (taps ? 4 : 3)) break;
    out.push_back(p);
    s += used;
    if (*s == ',') s++;
  }
  return out;
}

}  // namespace

// The host's .3ds / .cci games: 0 after a normal close, 1 when the game couldn't start (the reason printed).
extern "C" int pd_n3ds_run(const char* rom, const char* root, int limit, const char* shot, SDL_Renderer* renderer,
                           bool (*keepRunning)()) {
  const fs::path romPath = fs::u8path(rom), data = fs::u8path(root);
  const n3ds::Header header = n3ds::header_of(romPath);
  const bool any = std::getenv("POCKET_N3DS_ANY") != nullptr;  // tests: homebrew and a bare test program
  if (!header.cart && !any) {
    std::fprintf(stderr, "3DS: not a 3DS cart image: %s\n", rom);
    return 1;
  }
  if (header.cart && !header.decrypted) {
    std::fprintf(stderr, "3DS: ENCRYPTED 3DS GAME (%016llx): PokeDaisy plays decrypted dumps only\n",
                 (unsigned long long)header.titleId);
    return 1;
  }
  if (!n3ds::supported_title(header.titleId) && !any) {
    std::fprintf(stderr, "3DS: %016llx isn't a game PokeDaisy plays yet\n", (unsigned long long)header.titleId);
    return 1;
  }
  const fs::path user = data / "n3ds", backups = user / "backups";
  std::error_code ec;
  fs::create_directories(user, ec);
  std::string err;
  if (header.cart && !n3ds::prepare_save(user, backups, header.titleId, err, stamp_now())) {
    std::fprintf(stderr, "3DS: %s\n", err.c_str());
    return 1;
  }
  std::fprintf(stderr, "3DS save: %s\n", n3ds::utf8(n3ds::save_folder(user, header.titleId)).c_str());

  n3ds::Options options;
  options.userDir = user;
  const char* wanted = std::getenv("POCKET_N3DS_RENDERER");
  options.renderer = wanted && !std::strcmp(wanted, "software") ? n3ds::Renderer::Software : n3ds::Renderer::OpenGL;
  if (const char* res = std::getenv("POCKET_N3DS_RESOLUTION")) options.resolution = std::atoi(res);
  auto core = n3ds::create_core(options);
  bool booted = core->boot(n3ds::utf8(romPath), err);
  // No OpenGL 4.3 (a remote desktop, an old driver): the software renderer, slower but anywhere.
  if (!booted && options.renderer == n3ds::Renderer::OpenGL && err.rfind("3DS games need OpenGL", 0) == 0) {
    std::fprintf(stderr, "3DS: %s; trying the software renderer\n", err.c_str());
    options.renderer = n3ds::Renderer::Software;
    core.reset();
    core = n3ds::create_core(options);
    err.clear();
    booted = core->boot(n3ds::utf8(romPath), err);
  }
  if (!booted) {
    std::fprintf(stderr, "3DS: %s\n", err.c_str());
    return 1;
  }
  std::fprintf(stderr, "3DS: %s (%016llx) on %s\n", n3ds::title_of(header.titleId) ? n3ds::title_of(header.titleId) : "homebrew",
               (unsigned long long)header.titleId, core->rendererName());

  Texture tex[2];
  const auto keys = script("POCKET_N3DS_KEYS", false), taps = script("POCKET_N3DS_TAPS", true);
  uint32_t held = 0, padHeld = 0;
  float leftX = 0, leftY = 0;
  bool mouseDown = false, done = false;
  int frame = 0;
  Placement lastPlace{};
  int outW = 0, outH = 0;
  auto lastFps = std::chrono::steady_clock::now();

  while (!done && (!keepRunning || keepRunning())) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (pd_n3ds_host_event && pd_n3ds_host_event(&e)) continue;
      switch (e.type) {
        case SDL_QUIT: done = true; break;
        case SDL_KEYDOWN:
          if (e.key.keysym.sym == SDLK_ESCAPE) done = true;  // back to the game list (the host's menu comes later)
          held |= keyboard_bit(e.key.keysym.sym);
          break;
        case SDL_KEYUP: held &= ~keyboard_bit(e.key.keysym.sym); break;
        case SDL_CONTROLLERDEVICEADDED:
        case SDL_CONTROLLERDEVICEREMOVED:
          if (pd_n3ds_device_event) pd_n3ds_device_event(&e);
          break;
        case SDL_CONTROLLERBUTTONDOWN:
          if (e.cbutton.button == SDL_CONTROLLER_BUTTON_GUIDE) done = true;
          padHeld |= pad_bit(e.cbutton.button);
          break;
        case SDL_CONTROLLERBUTTONUP: padHeld &= ~pad_bit(e.cbutton.button); break;
        case SDL_CONTROLLERAXISMOTION: {
          const float v = e.caxis.value / 32767.f;
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) leftX = v;
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) leftY = -v;
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT)
            padHeld = v > 0.5f ? padHeld | n3ds::BTN_ZL : padHeld & ~n3ds::BTN_ZL;
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)
            padHeld = v > 0.5f ? padHeld | n3ds::BTN_ZR : padHeld & ~n3ds::BTN_ZR;
          break;
        }
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
        case SDL_MOUSEMOTION: {
          if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) mouseDown = true;
          if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT) {
            mouseDown = false;
            core->setTouch(0, 0, false);
            break;
          }
          if (!mouseDown) break;
          int wx = e.type == SDL_MOUSEMOTION ? e.motion.x : e.button.x, wy = e.type == SDL_MOUSEMOTION ? e.motion.y : e.button.y;
          // Window points to the renderer's pixels (the host's hook also knows a turned screen).
          int ww = 1, wh = 1, ow = 1, oh = 1;
          SDL_GetWindowSize(SDL_RenderGetWindow(renderer), &ww, &wh);
          SDL_GetRendererOutputSize(renderer, &ow, &oh);
          const float nx = ww > 0 ? float(wx) / ww : 0, ny = wh > 0 ? float(wy) / wh : 0;
          float px = nx * ow, py = ny * oh;
          if (pd_n3ds_point) pd_n3ds_point(nx, ny, &px, &py);
          const Box& b = lastPlace.bottom;
          if (b.contains(px, py))
            core->setTouch(int((px - b.x) * n3ds::BOTTOM_W / b.w), int((py - b.y) * n3ds::BOTTOM_H / b.h), true);
          else if (e.type == SDL_MOUSEBUTTONDOWN)
            mouseDown = false;
          break;
        }
        default: break;
      }
    }
    uint32_t scripted = 0;
    for (const auto& p : keys)
      if (frame >= p.at && frame < p.at + p.n) scripted |= p.mask;
    bool tapping = false;
    for (const auto& p : taps)
      if (frame >= p.at && frame < p.at + p.n) core->setTouch(p.x, p.y, tapping = true);
    if (!tapping && !mouseDown && !taps.empty()) core->setTouch(0, 0, false);
    core->setButtons(held | padHeld | scripted);
    const float dead = 0.15f;
    core->setStick(std::fabs(leftX) > dead ? leftX : 0, std::fabs(leftY) > dead ? leftY : 0);

    if (!core->runFrame(err)) {
      if (!err.empty()) std::fprintf(stderr, "3DS: %s\n", err.c_str());
      break;
    }
    frame++;

    // Drawn in the renderer's own pixels, as the DS link loop does; the mouse comes back through pd_n3ds_point.
    SDL_RenderSetLogicalSize(renderer, 0, 0);
    SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
    SDL_GetRendererOutputSize(renderer, &outW, &outH);
    lastPlace = place(outW, outH);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    for (int i = 0; i < 2; i++) {
      int w = 0, h = 0;
      const uint32_t* px = core->frame(i, w, h);
      if (!tex[i].fit(renderer, w, h)) continue;
      SDL_UpdateTexture(tex[i].p, nullptr, px, w * 4);
      const Box& b = i ? lastPlace.bottom : lastPlace.top;
      const SDL_Rect dst{int(std::lround(b.x)), int(std::lround(b.y)), int(std::lround(b.w)), int(std::lround(b.h))};
      SDL_RenderCopy(renderer, tex[i].p, nullptr, &dst);
    }
    if (pd_n3ds_present) pd_n3ds_present();
    else SDL_RenderPresent(renderer);

    if (std::chrono::steady_clock::now() - lastFps > std::chrono::seconds(5)) {
      lastFps = std::chrono::steady_clock::now();
      std::fprintf(stderr, "3DS: frame %llu, %.1f fps\n", (unsigned long long)core->frames(), core->gameFps());
    }
    if (limit > 0 && frame >= limit) {
      if (shot && *shot) {
        // Both screens as the 3DS shows them, the touch screen centred under the top one.
        int tw = 0, th = 0, bw = 0, bh = 0;
        const uint32_t* t = core->frame(0, tw, th);
        const uint32_t* b = core->frame(1, bw, bh);
        std::vector<uint32_t> out(size_t(tw) * (th + bh), 0xFF000000u);
        for (int y = 0; y < th; y++) std::memcpy(&out[size_t(y) * tw], t + size_t(y) * tw, size_t(tw) * 4);
        const int dx = (tw - bw) / 2;
        for (int y = 0; y < bh; y++) std::memcpy(&out[size_t(th + y) * tw + dx], b + size_t(y) * bw, size_t(bw) * 4);
        if (!pd_png_write(shot, tw, th + bh, out.data())) std::fprintf(stderr, "3DS: can't write %s\n", shot);
      }
      break;
    }
  }
  std::fprintf(stderr, "3DS: closed after %d frames\n", frame);
  core.reset();
  if (std::getenv("POCKET_N3DS_TRACE")) std::fprintf(stderr, "3DS: back to the host\n");
  return 0;
}

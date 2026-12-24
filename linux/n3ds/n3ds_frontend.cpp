// GPL-3.0. The SDL host's 3DS games (POCKET_AZAHAR): one cart from the game list played on Azahar (n3ds_core.h), its two
// screens placed in the window by 3DS LAYOUT (n3ds_layout.h), the keyboard, pads and mouse as the 3DS's buttons, circle
// pad and stylus, the right stick as a stylus too (docked.h), states, fast-forward and the HOTKEYS, and the SHADER /
// COLORS look (this game's own when it keeps one), and the companion (n3ds_companion.h). The field camera comes next.
#include "n3ds_cart.h"
#include "n3ds_companion.h"
#include "n3ds_core.h"
#include "n3ds_layout.h"
#include "n3ds_strip.h"
#include "n3ds_usum.h"
#include "n3ds_usum_look.h"
#include "n3ds_usum_page.h"
#include "n3ds_usum_xmenu.h"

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
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#include "../docked.h"
#include "../game_look.h"
#include "../shader.h"
#include "../slang.h"

extern "C" {
#include "pd_canvas.h"
#include "pd_layout_pick.h"
#include "pd_png.h"
#include "pd_tr.h"
#include "pd_ui.h"
#include "../autosave.h"
#include "../autosave_card.h"
#include "../game_name.h"
#include "../quick_menu.h"
#include "n3ds_shiny.h"
#include "../ra.h"
}
#include <sys/stat.h>

namespace fs = std::filesystem;

// The host's hooks (main.c), as the DS frontend has them: its controller bookkeeping, its own keys (FULLSCREEN and the
// HOTKEYS; true = taken), the HOTKEYS' actions since the last frame (bits of main.c's HOTKEY_ACTIONS), its present
// (screenshot, DISPLAY ORIENTATION), a window point (0..1) turned back into drawing pixels, BUTTON LAYOUT XBOX (the
// bottom face button is A), DOCKED (NULL = a handheld), FF SPEED (percent, 0 = MAX) and SHADER / COLORS / PRESET.
extern "C" {
void (*pd_n3ds_device_event)(const SDL_Event*) = nullptr;
bool (*pd_n3ds_host_event)(const SDL_Event*) = nullptr;
unsigned (*pd_n3ds_host_actions)(void) = nullptr;
void (*pd_n3ds_present)(void) = nullptr;
void (*pd_n3ds_point)(float, float, float*, float*) = nullptr;
bool (*pd_n3ds_docked)(void) = nullptr;
// 3DS LAYOUT that follows AUTO: the host's AUTO pick (an n3ds::L_*, the same ids) for this game on this window or TV,
// asked once a frame so it follows a rotation, a resize, another display or a controller; known: the companion knows
// the game. NULL: BOTH SCREENS, ONE SCREEN on a TV.
int (*pd_n3ds_auto_layout)(bool known) = nullptr;
int pd_n3ds_xbox_layout = 0;
int pd_n3ds_wing_room = DS_WING_ROOM_AUTO;  // WING ROOM (the host's SCREEN setting): TOUCH IN WING's top screen size
int pd_n3ds_ff_speed = 300;
// A note from the host to show once (FF FASTER / SLOWER's new speed).
const char* pd_n3ds_host_note = nullptr;
bool pd_n3ds_autosave = true;  // AUTOSAVE (the host's GAMEPLAY setting)
int pd_n3ds_resume = 1;        // RESUME GAMES (the host's APP setting): 0 OFF, 1 ASK, 2 INSTANT
int pd_n3ds_shiny_odds = 0;    // SHINY ODDS (the host's GAMEPLAY setting): 1 in this many, 0 the game's own
int pd_n3ds_shader = 0, pd_n3ds_colors = 0;
char pd_n3ds_preset[200] = "";
// PLAYER: NATIVE 3DS inside the window (main.c's native3ds_play): with a bridge set, the game runs on Zakuro's
// console as the native code it was built into (LIBRARY), with Zakuro's folder (DATA, the save handed over by the
// host) and its log, instead of on Azahar.
const struct native3ds_bridge* pd_n3ds_native_bridge = nullptr;
char pd_n3ds_native_library[1100] = "", pd_n3ds_native_data[1100] = "", pd_n3ds_native_log[1100] = "";
}

namespace {

// The HOTKEYS' actions this loop knows (main.c's HOTKEY_ACTIONS, by number).
enum : unsigned {
  ACT_COMPANION = 1u << 2, ACT_FF = 1u << 3, ACT_SAVE = 1u << 4, ACT_LOAD = 1u << 5, ACT_LAYOUT_NEXT = 1u << 8, ACT_LAYOUT_BACK = 1u << 9,
  ACT_SWAP = 1u << 10, ACT_ZOOM_IN = 1u << 11, ACT_ZOOM_OUT = 1u << 12, ACT_MUTE = 1u << 22,
};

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

std::string stamp_now() {
  const std::time_t t = std::time(nullptr);
  char s[32];
  std::strftime(s, sizeof s, "%Y%m%d-%H%M%S", std::localtime(&t));
  return s;
}

// Written whole or not at all: a .tmp, flushed to the disk, moved over the file in one step (on Windows too).
bool atomic_file(const fs::path& path, const uint8_t* data, size_t size) {
  fs::path temp = path;
  temp += ".tmp";
#ifdef _WIN32
  FILE* f = _wfopen(temp.c_str(), L"wb");
#else
  FILE* f = std::fopen(temp.c_str(), "wb");
#endif
  if (!f) return false;
  bool ok = std::fwrite(data, 1, size, f) == size;
#ifdef _WIN32
  if (std::fflush(f) || _commit(_fileno(f))) ok = false;
#else
  if (std::fflush(f) || fsync(fileno(f))) ok = false;
#endif
  if (std::fclose(f)) ok = false;
  std::error_code ec;
  if (ok) {
    fs::rename(temp, path, ec);
    if (!ec) return true;
  }
  fs::remove(temp, ec);
  return false;
}

// DATA/n3ds-settings.ini: 3DS LAYOUT, handheld and DOCKED (the TV's own pick, docked.h). L_AUTO: no pick by hand, so
// the host's AUTO table (auto_layout.h) picks.
constexpr int L_AUTO = -1;
struct Prefs {
  int layout = L_AUTO, dockedLayout = L_AUTO;
  int touchGrow = n3ds::GROW_OVER;  // TOUCH GROWS
  int buttonLook = n3ds::usum::LOOK_DEFAULT;  // BATTLE BUTTON LOOK (Sun, Moon, Ultra Sun, Ultra Moon)
  int resolution = 1;               // 3DS RESOLUTION: 1 (ORIGINAL) to 10 times the 3DS's pixels, OpenGL only
};
Prefs load_prefs(const fs::path& path) {
  Prefs p;
  std::ifstream f(path);
  bool moved = false;
  for (std::string line; std::getline(f, line);) {
    int v = -2;
    if (std::sscanf(line.c_str(), "layout=%d", &v) == 1 && v >= L_AUTO && v < n3ds::L_COUNT) p.layout = v;
    else if (std::sscanf(line.c_str(), "dockedlayout=%d", &v) == 1 && v >= L_AUTO && v < n3ds::L_COUNT) p.dockedLayout = v;
    else if (std::sscanf(line.c_str(), "touchgrow=%d", &v) == 1 && v >= 0 && v < n3ds::GROW_COUNT) p.touchGrow = v;
    else if (std::sscanf(line.c_str(), "buttonlook=%d", &v) == 1 && v >= 0 && v < n3ds::usum::LOOK_COUNT) p.buttonLook = v;
    else if (std::sscanf(line.c_str(), "resolution=%d", &v) == 1 && v >= 1 && v <= 10) p.resolution = v;
    else if (std::sscanf(line.c_str(), "automoved=%d", &v) == 1 && v == 1) moved = true;
  }
  // Once, when AUTO came: the old defaults (BOTH SCREENS, and ONE SCREEN on a TV) follow AUTO; any other pick stays.
  if (!moved) {
    if (p.layout == n3ds::L_BOTH) p.layout = L_AUTO;
    if (p.dockedLayout == n3ds::L_ONE) p.dockedLayout = L_AUTO;
  }
  return p;
}
bool save_prefs(const fs::path& path, const Prefs& p) {
  const std::string text = "# 3DS preferences\nlayout=" + std::to_string(p.layout) +
                           "\ndockedlayout=" + std::to_string(p.dockedLayout) +
                           "\ntouchgrow=" + std::to_string(p.touchGrow) +
                           "\nbuttonlook=" + std::to_string(p.buttonLook) +
                           "\nresolution=" + std::to_string(p.resolution) + "\nautomoved=1\n";
  return atomic_file(path, reinterpret_cast<const uint8_t*>(text.data()), text.size());
}

// One of FullDex's Ultra Sun / Ultra Moon pieces (n3ds_usum.h): its outline cut out of the touch screen's texture,
// over a soft shadow and a dark rim (and a light one inside it), gold round the game's choice, purple when on.
static void draw_usum_piece(SDL_Renderer* r, SDL_Texture* t, const n3ds::usum::Piece& c) {
  float b[4];
  n3ds::usum::poly_box(c.poly, b);
  const int n = c.poly.n;
  if (n < 3) return;
  float cx = 0, cy = 0;
  for (int i = 0; i < n; i++) cx += c.poly.p[i][0] / n, cy += c.poly.p[i][1] / n;
  auto fill = [&](float grow, float dx, float dy, SDL_Color col, bool art) {
    SDL_Vertex v[10];
    for (int i = 0; i < n; i++) {
      float x = std::clamp(c.poly.p[i][0], 0.f, float(n3ds::LAYOUT_TOUCH_W));
      float y = std::clamp(c.poly.p[i][1], 0.f, float(n3ds::LAYOUT_TOUCH_H));
      const float ox = x - cx, oy = y - cy, l = std::sqrt(ox * ox + oy * oy);
      const float gx = l > 0 ? ox / l * grow : 0, gy = l > 0 ? oy / l * grow : 0;
      v[i].position = {c.x + (x - b[0]) * c.k + gx + dx, c.y + (y - b[1]) * c.k + gy + dy};
      v[i].color = col;
      v[i].tex_coord = {x / n3ds::LAYOUT_TOUCH_W, y / n3ds::LAYOUT_TOUCH_H};
    }
    int idx[24], m = 0;
    for (int i = 1; i + 1 < n; i++) idx[m++] = 0, idx[m++] = i, idx[m++] = i + 1;
    SDL_RenderGeometry(r, art ? t : nullptr, v, n, idx, m);
  };
  const Uint8 a = Uint8(255 * c.alpha);
  const float k = c.k;
  fill(2 * k, 2 * k, 3 * k, {0, 0, 0, Uint8(110 * c.alpha)}, false);
  if (c.on) fill(6 * k, 0, 0, {220, 64, 255, a}, false);
  else if (c.lit) fill(5 * k, 0, 0, {255, 214, 82, a}, false);
  if (c.frame & n3ds::usum::F_DARK) fill(((c.frame & n3ds::usum::F_LIGHT) ? 3.0f : 2.0f) * k, 0, 0, {13, 18, 38, a}, false);
  if (c.frame & n3ds::usum::F_LIGHT) fill(1.3f * k, 0, 0, {242, 250, 255, a}, false);
  fill(0, 0, 0, {255, 255, 255, a}, true);
}
// The touch screen's picture alone inside a piece's outline: its rim is the look's (n3ds_usum_look.h).
static void draw_usum_art(SDL_Renderer* r, SDL_Texture* t, const n3ds::usum::Piece& c) {
  float b[4];
  n3ds::usum::poly_box(c.poly, b);
  SDL_Vertex v[10];
  int idx[24], m = 0;
  for (int i = 0; i < c.poly.n; i++) {
    const float x = std::clamp(c.poly.p[i][0], b[0], b[2]), y = std::clamp(c.poly.p[i][1], b[1], b[3]);
    v[i].position = {c.x + (x - b[0]) * c.k, c.y + (y - b[1]) * c.k};
    v[i].color = {255, 255, 255, Uint8(255 * c.alpha)};
    v[i].tex_coord = {x / n3ds::LAYOUT_TOUCH_W, y / n3ds::LAYOUT_TOUCH_H};
    if (i > 1) idx[m++] = 0, idx[m++] = i - 1, idx[m++] = i;
  }
  SDL_RenderGeometry(r, t, v, c.poly.n, idx, m);
}

// Ultra Sun / Ultra Moon's X menu on ONE SCREEN (n3ds_usum_xmenu.h): each option cut out of the touch screen (art: the
// pills and labels alone; mask: the same in white, for the shadow and the cursor's ring; raw: the touch screen as read)
// over a soft shadow, gold round the game's cursor; back and SAVE as framed panels; L and R as keys, dimmed with no page
// that way, a green dot on the one going to news.
static void draw_xmenu(SDL_Renderer* r, SDL_Texture* art, SDL_Texture* mask, SDL_Texture* raw, const n3ds::usum::XLayout& l,
                       float u) {
  using namespace n3ds::usum;
  int tw = 0, th = 0;
  SDL_QueryTexture(art, nullptr, nullptr, &tw, &th);
  const float sx = float(tw) / n3ds::LAYOUT_TOUCH_W, sy = float(th) / n3ds::LAYOUT_TOUCH_H;
  auto src = [&](float x, float y, float w, float h) {
    return SDL_Rect{int(x * sx), int(y * sy), int(w * sx), int(h * sy)};
  };
  auto box = [&](float x, float y, float w, float h) { return SDL_FRect{x, y, w, h}; };
  auto disc = [&](float cx, float cy, float rad, SDL_Color c) {
    SDL_Vertex v[25];
    int idx[72], m = 0;
    v[0] = {{cx, cy}, c, {0, 0}};
    for (int i = 0; i < 24; i++) {
      const float a = float(i) * 6.2831853f / 24;
      v[i + 1] = {{cx + rad * std::cos(a), cy + rad * std::sin(a)}, c, {0, 0}};
      idx[m++] = 0, idx[m++] = i + 1, idx[m++] = (i + 1) % 24 + 1;
    }
    SDL_RenderGeometry(r, nullptr, v, 25, idx, m);
  };
  SDL_SetTextureBlendMode(art, SDL_BLENDMODE_BLEND);
  SDL_SetTextureBlendMode(mask, SDL_BLENDMODE_BLEND);
  for (const XPiece& p : l.pieces) {
    if (p.part != XP_OPTION) continue;
    const SDL_Rect s = src(p.sx, p.sy, p.sw, p.sh);
    const float k = p.w / p.sw;
    SDL_SetTextureColorMod(mask, 0, 0, 0);
    SDL_SetTextureAlphaMod(mask, 95);
    const SDL_FRect shadow = box(p.x + 3 * u, p.y + 4 * u, p.w, p.h);
    SDL_RenderCopyF(r, mask, &s, &shadow);
    if (p.lit) {  // the game's cursor: the pill a size larger in gold under it
      const int row = p.option / 2;
      const XRows rows = xm_rows(l.sm);
      const float py0 = float(rows[row][0]), ph = float(rows[row][1]) - py0, g = 5 * u;
      const SDL_Rect ps = src(p.sx, py0, p.sw, ph);
      const SDL_FRect pd = box(p.x - g, p.y + (py0 - p.sy) * k - g, p.w + 2 * g, ph * k + 2 * g);
      SDL_SetTextureColorMod(mask, 13, 18, 38);
      SDL_SetTextureAlphaMod(mask, 255);
      const SDL_FRect po = box(pd.x - 2 * u, pd.y - 2 * u, pd.w + 4 * u, pd.h + 4 * u);
      SDL_RenderCopyF(r, mask, &ps, &po);
      SDL_SetTextureColorMod(mask, 255, 214, 82);
      SDL_RenderCopyF(r, mask, &ps, &pd);
    }
    const SDL_FRect d = box(p.x, p.y, p.w, p.h);
    SDL_RenderCopyF(r, art, &s, &d);
  }
  for (const XPiece& p : l.pieces) {
    if (p.part == XP_BACK || p.part == XP_SAVE) {
      // a framed panel of the game's own picture, as the battle's back button
      n3ds::usum::Piece c;
      c.poly = n3ds::usum::poly({{p.sx, p.sy}, {p.sx + p.sw, p.sy}, {p.sx + p.sw, p.sy + p.sh}, {p.sx, p.sy + p.sh}});
      c.x = p.x, c.y = p.y, c.k = p.w / p.sw, c.frame = n3ds::usum::F_DARK | n3ds::usum::F_LIGHT;
      draw_usum_piece(r, raw, c);
    } else if (p.part == XP_KEY_L || p.part == XP_KEY_R) {
      // a key: a grey edge, a light cap, its letter
      const Uint8 a = p.dim ? 90 : 255;
      SDL_SetRenderDrawColor(r, 0, 0, 0, Uint8(a * 3 / 10));
      const SDL_FRect sh = box(p.x + 2 * u, p.y + 3 * u, p.w, p.h);
      SDL_RenderFillRectF(r, &sh);
      SDL_SetRenderDrawColor(r, 104, 106, 108, a);
      const SDL_FRect edge = box(p.x, p.y, p.w, p.h);
      SDL_RenderFillRectF(r, &edge);
      SDL_SetRenderDrawColor(r, 213, 217, 220, a);
      const SDL_FRect cap = box(p.x + 3 * u, p.y + 3 * u, p.w - 6 * u, p.h - 9 * u);
      SDL_RenderFillRectF(r, &cap);
      const char* letter = p.part == XP_KEY_L ? "L" : "R";
      const int lw = pd_text_width(letter) + 2, lh = 16;
      std::vector<uint32_t> px(size_t(lw) * lh, 0);
      pd_canvas c;
      pd_canvas_init(&c, lw, lh, px.data());
      pd_text(&c, 1, 1, letter, 0x282A2F, PD_NO_SHADOW);
      int x0 = lw, y0 = lh, x1 = 0, y1 = 0;  // the letter's own pixels
      for (int y = 0; y < lh; y++)
        for (int x = 0; x < lw; x++)
          if (uint32_t& q = px[size_t(y) * lw + x]; q & 0xFFFFFF)
            q |= 0xFF000000u, x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x + 1), y1 = std::max(y1, y + 1);
      if (x1 > x0 && y1 > y0)
        if (SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, lw, lh)) {
          SDL_UpdateTexture(t, nullptr, px.data(), lw * 4);
          SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
          SDL_SetTextureAlphaMod(t, a);
          const float ks = std::max(1.0f, std::round(cap.h * 0.55f / float(y1 - y0)));
          const SDL_Rect ls{x0, y0, x1 - x0, y1 - y0};
          const SDL_FRect td = box(cap.x + (cap.w - ls.w * ks) / 2, cap.y + (cap.h - ls.h * ks) / 2, ls.w * ks, ls.h * ks);
          SDL_RenderCopyF(r, t, &ls, &td);
          SDL_DestroyTexture(t);
        }
      if (p.news) {  // the green "!" of the page with something new
        disc(p.x + p.w - 3 * u, p.y + 3 * u, 9 * u, {16, 40, 20, 255});
        disc(p.x + p.w - 3 * u, p.y + 3 * u, 7 * u, {60, 200, 70, 255});
      }
    }
  }
}

struct Texture {
  SDL_Texture* p = nullptr;
  int w = 0, h = 0;
  ~Texture() {
    if (p) SDL_DestroyTexture(p);
  }
  bool fit(SDL_Renderer* r, int width, int height, Uint32 format = SDL_PIXELFORMAT_ARGB8888) {
    if (p && w == width && h == height) return true;
    if (p) SDL_DestroyTexture(p);
    p = SDL_CreateTexture(r, format, SDL_TEXTUREACCESS_STREAMING, width, height);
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
// POCKET_N3DS_ACTIONS=FRAME:ACTION,... (HOTKEY_ACTIONS numbers, as the host's hotkeys send them) and
// POCKET_N3DS_STICK=FRAME:X:Y:FRAMES,... (the right stick, -1..1): headless hotkeys and controller stylus.
std::vector<std::pair<int, int>> action_script() {
  std::vector<std::pair<int, int>> out;
  const char* s = std::getenv("POCKET_N3DS_ACTIONS");
  int at = 0, a = 0, used = 0;
  while (s && std::sscanf(s, "%d:%d%n", &at, &a, &used) == 2) {
    out.push_back({at, a});
    s += used;
    if (*s != ',') break;
    s++;
  }
  return out;
}
struct Stick {
  int at, n;
  float x, y;
};
std::vector<Stick> stick_script() {
  std::vector<Stick> out;
  const char* s = std::getenv("POCKET_N3DS_STICK");
  Stick st{};
  int used = 0;
  while (s && std::sscanf(s, "%d:%f:%f:%d%n", &st.at, &st.x, &st.y, &st.n, &used) == 4) {
    out.push_back(st);
    s += used;
    if (*s != ',') break;
    s++;
  }
  return out;
}

// The controller stylus's pointer: a white ring in a black one, filled red while R3 presses (the DS frontend's).
void draw_stylus(SDL_Renderer* r, int cx, int cy, int radius, bool down) {
  auto ring = [&](int rad, int width, uint32_t rgb) {
    SDL_SetRenderDrawColor(r, uint8_t(rgb >> 16), uint8_t(rgb >> 8), uint8_t(rgb), 255);
    const int in = std::max(0, rad - width);
    for (int dy = -rad; dy <= rad; dy++)
      for (int dx = -rad; dx <= rad; dx++) {
        const int d = dx * dx + dy * dy;
        if (d <= rad * rad && (in == 0 || d > in * in)) SDL_RenderDrawPoint(r, cx + dx, cy + dy);
      }
  };
  const int w = std::max(2, radius / 4);
  ring(radius + w, w, 0);
  ring(radius, w, 0xffffff);
  if (down) {
    ring(radius - w, w, 0);
    ring(radius - 2 * w, radius, 0xe8403c);
  }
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
    std::fprintf(stderr, "3DS: ENCRYPTED 3DS GAME (%016llx): Ropeaway plays decrypted dumps only\n",
                 (unsigned long long)header.titleId);
    return 1;
  }
  if (!n3ds::supported_title(header.titleId) && !any) {
    std::fprintf(stderr, "3DS: %016llx isn't a game Ropeaway plays yet\n", (unsigned long long)header.titleId);
    return 1;
  }
  const fs::path user = data / "n3ds", backups = user / "backups";
  std::error_code ec;
  const bool native = pd_n3ds_native_bridge != nullptr;
  std::string err;
  if (native) {
    // Zakuro's own save, handed over by the host before (native3ds_save_in) and taken back after
    std::fprintf(stderr, "3DS save: %s (native)\n", pd_n3ds_native_data);
  } else {
    fs::create_directories(user, ec);
    if (header.cart && !n3ds::prepare_save(user, backups, header.titleId, err, stamp_now())) {
      std::fprintf(stderr, "3DS: %s\n", err.c_str());
      return 1;
    }
    std::fprintf(stderr, "3DS save: %s\n", n3ds::utf8(n3ds::save_folder(user, header.titleId)).c_str());
  }

  n3ds::Options options;
  options.userDir = user;
  const char* wanted = std::getenv("POCKET_N3DS_RENDERER");
  options.renderer = wanted && !std::strcmp(wanted, "software") ? n3ds::Renderer::Software : n3ds::Renderer::OpenGL;
  options.resolution = load_prefs(data / "n3ds-settings.ini").resolution;  // SETTINGS > 3DS > 3DS RESOLUTION
  if (const char* res = std::getenv("POCKET_N3DS_RESOLUTION")) options.resolution = std::atoi(res);
  std::unique_ptr<n3ds::Core> core;
  if (native) {
    n3ds::NativeOptions no;
    no.bridge = pd_n3ds_native_bridge;
    no.library = pd_n3ds_native_library, no.data = pd_n3ds_native_data, no.log = pd_n3ds_native_log;
    no.gpu = options.renderer == n3ds::Renderer::OpenGL;  // POCKET_N3DS_RENDERER=software: Zakuro's software one
    no.resolution = options.resolution;
    core = n3ds::create_native_core(no);
  } else {
    core = n3ds::create_core(options);
  }
  bool booted = core->boot(n3ds::utf8(romPath), err);
  // No OpenGL 4.3 (a remote desktop, an old driver): the software renderer, slower but anywhere.
  if (!booted && !native && options.renderer == n3ds::Renderer::OpenGL && err.rfind("3DS games need OpenGL", 0) == 0) {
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

  // 3DS LAYOUT (DATA/n3ds-settings.ini), DOCKED's own pick while docked.
  const fs::path config = data / "n3ds-settings.ini";
  Prefs prefs = load_prefs(config);
  if (const char* v = std::getenv("POCKET_N3DS_LAYOUT")) prefs.layout = prefs.dockedLayout = std::clamp(std::atoi(v), 0, n3ds::L_COUNT - 1);
  if (const char* v = std::getenv("POCKET_N3DS_BUTTONS")) prefs.buttonLook = std::clamp(std::atoi(v), 0, n3ds::usum::LOOK_COUNT - 1);
  bool docked = pd_n3ds_docked && pd_n3ds_docked();
  // A 3DS LAYOUT that follows AUTO: lay points at autoLay, AUTO's pick, asked again each frame; a step by hand makes it
  // the player's pick.
  const bool known = n3ds::title_of(header.titleId) != nullptr;
  int* lay = nullptr;
  int autoLay = n3ds::L_BOTH;
  auto layPick = [&]() -> int& { return docked ? prefs.dockedLayout : prefs.layout; };
  auto pointLay = [&] {
    if (layPick() == L_AUTO) {
      const int a = pd_n3ds_auto_layout ? pd_n3ds_auto_layout(known) : -1;
      autoLay = a >= 0 && a < n3ds::L_COUNT ? a : docked ? n3ds::L_ONE : n3ds::L_BOTH;
      lay = &autoLay;
    } else
      lay = &layPick();
  };
  pointLay();
  std::fprintf(stderr, "3DS DOCKED %s, layout %s%s\n", docked ? "on" : "off", lay == &autoLay ? "AUTO: " : "",
               n3ds::layout_name(*lay));

  // SHADER / COLORS: this game's own look (DATA/game-looks, as GBA and DS games keep theirs), else the usual one.
  const std::string filename = n3ds::utf8(romPath.filename());
  char lookPath[1100];
  game_look_path(lookPath, sizeof lookPath, root, filename.c_str());
  game_look look{pd_n3ds_shader, pd_n3ds_colors, 0, 1, 100, {0}};
  std::snprintf(look.preset, sizeof look.preset, "%s", pd_n3ds_preset);
  game_look_load(lookPath, &look);
  const std::string preset = look.shader == POCKET_SHADER_PRESET && look.preset[0]
                                 ? n3ds::utf8(data / "shaders" / fs::u8path(look.preset)) : std::string();
  pocket_slang_use(preset.c_str());
  pocket_shader_set(look.shader, look.colors, true);

  // States: DATA/states/<cart file>.ss, one slot. A state holds the running game, never the save (that's the
  // emulated SD card's, under DATA/n3ds).
  // NATIVE 3DS keeps its own (Zakuro's states aren't Azahar's): <cart file>.native.ss.
  const fs::path statePath = data / "states" / fs::u8path(filename + (native ? ".native.ss" : ".ss"));

  // Azahar's frame limiter paces the game to real time; the renderer's vsync on top of it waited out another refresh
  // after each frame and ran games at a third of their speed. Off while a 3DS game runs, back as it was after.
  SDL_RendererInfo rendererInfo{};
  const bool hadVsync = SDL_GetRendererInfo(renderer, &rendererInfo) == 0 && (rendererInfo.flags & SDL_RENDERER_PRESENTVSYNC);
  if (hadVsync) SDL_RenderSetVSync(renderer, 0);

  // The companion (PARTY, BAG) for the games it reads; the game stands still while it shows.
  // On NATIVE 3DS too: it reads through Core::read, which there is the bridge's (the game's own memory, the X tables
  // as on Azahar; a page that isn't mapped is a failed read, never zeros).
  auto companion = header.cart ? n3ds::create_companion(header.titleId, romPath, root) : nullptr;
  bool showCompanion = false;
  uint32_t companionHeld = 0;

  // AUTOSAVE (../autosave.h): a state kept after each big moment the companion can see (a new area, a new Pokemon in
  // the party, ten minutes of play), with its picture and summary, and the save's own summary as the game last wrote it
  // (.saved.ini). When the autosave is further on than the save (closed without saving in the game), the card asks
  // first: RESTORE AUTOSAVE or PLAY FROM SAVE. A state never holds the save (that's the emulated SD card's), so restoring
  // never writes it. Azahar's games with a companion only (NATIVE 3DS keeps its own states).
  // Tests: POCKET_N3DS_ANY's bare program keeps POCKET_AUTOSAVE_NOW's one too (no companion: an empty summary).
  const bool autosaveGame = !native && ((header.cart && companion != nullptr) || (any && std::getenv("POCKET_AUTOSAVE_NOW")));
  const fs::path autosaveState = data / "states" / fs::u8path(filename + ".autosave.ss");
  const std::string autosaveInfo = n3ds::utf8(data / "states" / fs::u8path(filename + ".autosave.ini")),
                    autosaveSaved = n3ds::utf8(data / "states" / fs::u8path(filename + ".saved.ini"));
  const fs::path saveDir = header.cart ? n3ds::save_folder(user, header.titleId) : fs::path();
  // The save's date: its newest file's (the game writes its files there as it saves), 0 when there's none yet.
  auto saveTime = [&]() -> long long {
    long long newest = 0;
    std::error_code e2;
    if (saveDir.empty() || !fs::is_directory(saveDir, e2)) return 0;
    for (auto it = fs::recursive_directory_iterator(saveDir, e2); !e2 && it != fs::recursive_directory_iterator(); it.increment(e2)) {
      struct stat st;
      if (it->is_regular_file(e2) && !stat(n3ds::utf8(it->path()).c_str(), &st) && (long long)st.st_mtime > newest)
        newest = (long long)st.st_mtime;
    }
    return newest;
  };
  autosave_info autosaveMine, autosaveSave;
  autosave_info_init(&autosaveMine), autosave_info_init(&autosaveSave);
  autosave_watch autosaveWatch{};
  bool autosaveAsk = false;
  int autosaveSel = 0;
  uint32_t autosaveHeld = 0, eatHeld = 0;
  std::vector<uint32_t> autosaveThumb;
  long long lastSaveTime = saveTime();
  unsigned autosaveSaves = 0;
  int savedInfoDue = -1;
  bool savedInfoSeen = false, stateLoaded = false;
  // The frame a battle last showed on the touch screen, and the frame the zone last changed (a door's fade follows).
  int battleAt = -100000, zoneAt = -100000, zoneSeen = -1;
  bool wasBattle = false;
  const char* autosaveNow = std::getenv("POCKET_AUTOSAVE_NOW");  // tests: <frame>[,KIND] keeps one then
  auto autosaveFrom = [&](const n3ds::Companion::Facts& f) {
    autosave_info a;
    autosave_info_init(&a);
    a.sum.when = (long long)std::time(nullptr);
    if (!f.valid) return a;
    a.sum.party = int(f.party.size()), a.sum.topLevel = f.topLevel;
    a.partyCount = std::min<int>(AUTOSAVE_PARTY, int(f.party.size()));
    for (int i = 0; i < a.partyCount; i++) std::snprintf(a.party[i], sizeof a.party[i], "%s", f.party[size_t(i)].c_str());
    std::snprintf(a.sum.trainer, sizeof a.sum.trainer, "%s", f.trainer.c_str());
    std::string place = f.place;
    for (auto& ch : place) ch = char(std::toupper((unsigned char)ch));
    std::snprintf(a.sum.place, sizeof a.sum.place, "%s", place.c_str());
    return a;
  };
  if (autosaveGame && autosave_on(pd_n3ds_autosave, ra_hardcore(), false) && autosave_info_read(autosaveInfo.c_str(), &autosaveMine)) {
    if (!autosave_info_read(autosaveSaved.c_str(), &autosaveSave) || std::llabs(autosaveSave.saveTime - lastSaveTime) > 2)
      autosave_info_init(&autosaveSave);  // the save changed since (or was never seen): only its date is known
    autosaveSave.sum.when = lastSaveTime;
    autosaveAsk = autosave_ask(&autosaveMine, fs::exists(autosaveState, ec), lastSaveTime, 0, &autosaveSave);
    if (autosaveAsk) {
      std::ifstream f(fs::path(autosaveState).concat(".thumb"), std::ios::binary);
      const std::vector<char> pic{std::istreambuf_iterator<char>(f), {}};
      if (pic.size() == sizeof(uint32_t) * PD_STATE_THUMB_W * PD_STATE_THUMB_H) {
        autosaveThumb.resize(size_t(PD_STATE_THUMB_W) * PD_STATE_THUMB_H);
        std::memcpy(autosaveThumb.data(), pic.data(), pic.size());
      }
      std::fprintf(stderr, "autosave: further on than the save, asking\n");
    }
  }

  // RESUME GAMES (the GBA games' setting, an idea FullDex has too): leaving the game keeps where it was as a state,
  // DATA/states/<cart file>.resume.ss (the name the GBA games' own has, so SAVE BACKUPS, SAVE SLOTS, SYNC FOLDER and
  // the save editor set it aside as they do theirs). The next start asks CONTINUE or START FROM SAVE (ASK), or loads it
  // before the game is seen (INSTANT). It holds the running game, never the save, so it never writes the save; a save
  // newer than it (played elsewhere, a slot, a restore) wins and the game starts from that. AUTOSAVE's question, when
  // its state is the newer place, comes instead. Azahar only: NATIVE 3DS keeps no states of Azahar's.
  // Tests: POCKET_N3DS_RESUME=0/1/2 sets the mode (and lets a headless run keep one at its last frame).
  const char* resumeEnv = std::getenv("POCKET_N3DS_RESUME");
  const int resumeMode = native ? 0 : resumeEnv ? std::clamp(std::atoi(resumeEnv), 0, 2) : std::clamp(pd_n3ds_resume, 0, 2);
  const fs::path resumePath = data / "states" / fs::u8path(filename + ".resume.ss");
  bool resumeAsk = false;
  int resumeSel = 0, resumeAt = -1;  // resumeAt: the frame INSTANT's load is tried from
  uint32_t resumeHeld = 0;
  if (resumeMode && fs::file_size(resumePath, ec) > 0 && !ec) {
    struct stat rs;
    const long long resumeTime = stat(n3ds::utf8(resumePath).c_str(), &rs) ? 0 : (long long)rs.st_mtime;
    if (lastSaveTime > resumeTime + 10)  // as the GBA games': ten seconds for a save written as the game closed
      std::fprintf(stderr, "3DS resume skipped: the save is newer\n");
    else if (autosaveAsk && (autosaveAsk = autosave_ask(&autosaveMine, true, lastSaveTime, resumeTime, &autosaveSave)))
      std::fprintf(stderr, "3DS resume skipped: the autosave is further on\n");
    else if (resumeMode == 2)
      resumeAt = 1;
    else
      resumeAsk = true, std::fprintf(stderr, "3DS resume: asking\n");
  } else if (!resumeMode && !native && fs::exists(resumePath, ec)) {
    // RESUME GAMES off: a place kept before isn't offered later, after the save has moved on without it.
    fs::remove(resumePath, ec);
  }

  Texture tex[2], toastTex, stripTex, cardTex, cutTex, lookTex[2];
  // ONE SCREEN's battle strip (n3ds_strip.h): the touch screen's battle buttons along the top screen's foot while a
  // battle menu waits. Shown after two frames that match, gone after four that don't (a message plays).
  const n3ds::StripGame* stripGame = header.cart ? n3ds::strip_game(header.titleId) : nullptr;
  int stripScreen = -1, stripHits = 0, stripMisses = 0, stripTapX = 0, stripTapY = 0;
  // stripOpened: a strip button opened a touch-screen page (BAG, POKEMON), so the touch screen floats in until the
  // battle menu is back. stripPx: the touch screen as it last matched, drawn while the strip lingers (no flicker).
  bool stripOpened = false, stripLeft = false;  // stripLeft: the menu went away since the press
  std::vector<uint32_t> stripPx;
  int stripW = 0, stripH = 0;
  long long stripTapUntil = -1;
  n3ds::StripLayout stripLay;
  // Ultra Sun / Ultra Moon take FullDex's battle buttons instead of the strip (n3ds_usum.h): the scene is read from
  // the touch screen each frame and kept a moment when it drops out (the game flashes between screens).
  // Sun / Moon have the same screens with other art (smGame).
  const bool smGame = header.cart && n3ds::usum::is_sm(header.titleId);
  const bool usumGame = smGame || (header.cart && n3ds::usum::is_usum(header.titleId));
  n3ds::usum::Scene usumScene;
  n3ds::usum::Settle usumSettle;  // the commands drawn once they have stopped sliding in
  // The picked look (n3ds_usum_look.h): its layout, and its drawing under and over the touch screen's pieces, painted
  // again only when lookKey (the scene, the window, the moves' texts) changes. lookMisses: frames the moves couldn't be
  // read (they slide in and out), kept as they were for a moment, then shown as GAME ART.
  n3ds::usum::LookLayout usumLay, lookHeld;
  n3ds::usum::Picture lookPic[2];
  uint64_t lookKey = 0;
  int lookMisses = 0;
  long long usumKnown = -1000;
  // Their touch-screen pages (n3ds_usum_page.h): ONE SCREEN and WINGS show the touch screen instead of the top one
  // while a page is up (after three frames that show one; back after twenty that don't, or at once when a battle's
  // menu is back). SWAP SCREENS during a page shows the top screen again, until the page closes.
  bool pageSwap = false;
  int pageHits = 0;
  long long pageSeen = -1000;
  // Their X menu (n3ds_usum_xmenu.h): drawn anew at the right of the top screen while it's up, kept a moment when it
  // drops out (its pages slide). xmArt: its pills and labels cut out, from the last read where all six came clean;
  // xmPx: the touch screen then. xmOpened: an option was picked, so its page (on the touch screen) floats in until the
  // menu is back.
  n3ds::usum::XMenu xmenu;
  n3ds::usum::XLayout xmenuLay;
  long long xmKnown = -1000;
  std::vector<uint32_t> xmArt, xmMask, xmPx;
  int xmW = 0, xmH = 0, xmMisses = 0;
  bool xmOpened = false, xmLeft = false;
  Texture xmArtTex, xmMaskTex, xmPxTex;
  const auto keys = script("POCKET_N3DS_KEYS", false), taps = script("POCKET_N3DS_TAPS", true);
  const auto actions = action_script();
  const auto sticks = stick_script();
  const bool headless = limit > 0;
  uint32_t held = 0, padHeld = 0;
  float leftX = 0, leftY = 0, rightX = 0, rightY = 0;
  bool mouseDown = false, done = false;
  bool swapped = false, touchByHand = false, fastForward = false, muted = false;
  n3ds::TouchPeek peek;  // L2 / Tab held: the touch screen in only while held
  bool peekPress = false, peekRelease = false;
  // TOUCH IN WING: a tap on the touch screen in its wing grows it over the game (that tap doesn't reach the game); a
  // tap outside it, or B, puts it back (neither reaches the game either).
  bool wingGrown = false, eatB = false, lastWanted = false;
  bool r3Down = false, r3Edge = false, r3Stylus = false;
  pocket_stylus stylus{};
  uint32_t stylusTick = SDL_GetTicks();
  bool coreFailed = false;  // the core stopped with an error: no RESUME GAMES place from it
  int stateWant = 0, stateTries = 0;  // 1 save, 2 load, 3 AUTOSAVE's restore, 4 RESUME GAMES' place: tried after each frame until the game isn't busy
  std::string toast;
  uint32_t toastUntil = 0;
  auto showToast = [&](const std::string& text) {
    toast = text;
    toastUntil = SDL_GetTicks() + 1500;
    std::fprintf(stderr, "3DS: %s\n", text.c_str());
  };
  // GUIDE / ESCAPE: the companion closes; else a second press within two seconds leaves the game (one press alone
  // used to, with no question).
  uint32_t leaveUntil = 0;
  auto leavePress = [&]() {
    if (showCompanion) showCompanion = false;
    else if (leaveUntil && SDL_GetTicks() < leaveUntil) done = true;
    else leaveUntil = SDL_GetTicks() + 2000, showToast("PRESS AGAIN TO LEAVE THE GAME");
  };
  auto stepLayout = [&](int step) {
    layPick() = n3ds::layout_step(*lay, step);  // the player's pick from now on
    lay = &layPick();
    if (!save_prefs(config, prefs)) std::fprintf(stderr, "3DS: can't write %s\n", n3ds::utf8(config).c_str());
    showToast(n3ds::layout_name(*lay));
  };
  // native code in a headless run: as fast as it goes (and so silent)
  auto setSpeed = [&]() { core->setSpeed(native && headless ? 0 : fastForward ? pd_n3ds_ff_speed : 100); };
  if (native) setSpeed();
  int frame = 0;
  long shinyAt = -2;  // SHINY ODDS: the count load's address, -2 not looked for yet, -1 none
  uint8_t shinyShipped[4] = {};
  n3ds::Placement lastPlace{};
  int wingReadAt = -1;  // the frame the wings' party was last read
  int outW = 0, outH = 0;
  auto lastFps = std::chrono::steady_clock::now();

  while (!done && (!keepRunning || keepRunning())) {
    unsigned act = 0;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (pd_n3ds_host_event && pd_n3ds_host_event(&e)) continue;
      switch (e.type) {
        case SDL_QUIT: done = true; break;
        case SDL_KEYDOWN: {
          const SDL_Keycode k = e.key.keysym.sym;
          if (k == SDLK_ESCAPE && !e.key.repeat) leavePress();
          if (!e.key.repeat) {
            const bool select = (held & n3ds::BTN_SELECT) != 0;
            // TAB / SPACE: the touch screen in or out / SWAP SCREENS (L2 / R2's); with SELECT (BACKSPACE), the layout
            // back / next. V: R3's tap, the next layout. The rest are the host's HOTKEYS, as in a GBA or DS game
            // (SPACE FF TOGGLE, K COMPANION, C SWAP SCREENS, F1 / F2 SAVE / LOAD STATE).
            if (k == SDLK_TAB) act |= select ? ACT_LAYOUT_BACK : 1u << 30, peekPress = !select;
            if (k == SDLK_SPACE) act |= select ? ACT_LAYOUT_NEXT : ACT_SWAP;
            if (k == SDLK_v) act |= ACT_LAYOUT_NEXT;
          }
          held |= keyboard_bit(k);
          break;
        }
        case SDL_KEYUP:
          if (e.key.keysym.sym == SDLK_TAB) peekRelease = true;
          held &= ~keyboard_bit(e.key.keysym.sym);
          break;
        case SDL_CONTROLLERDEVICEADDED:
        case SDL_CONTROLLERDEVICEREMOVED:
          if (pd_n3ds_device_event) pd_n3ds_device_event(&e);
          break;
        case SDL_CONTROLLERBUTTONDOWN:
          if (e.cbutton.button == SDL_CONTROLLER_BUTTON_GUIDE) leavePress();
          if (e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) r3Down = r3Edge = true;
          padHeld |= pad_bit(e.cbutton.button);
          break;
        case SDL_CONTROLLERBUTTONUP:
          if (e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) {
            r3Down = false;
            // R3 let go: the stylus's press ends, or (a tap, no stylus showing) the next layout; SELECT + R3 swaps.
            if (r3Stylus) r3Stylus = false;
            else act |= ((held | padHeld) & n3ds::BTN_SELECT) ? ACT_SWAP : ACT_LAYOUT_NEXT;
          }
          padHeld &= ~pad_bit(e.cbutton.button);
          break;
        case SDL_CONTROLLERAXISMOTION: {
          const float v = e.caxis.value / 32767.f;
          static bool trigger[2];
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) leftX = v;
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) leftY = -v;
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_RIGHTX) rightX = v;
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_RIGHTY) rightY = v;
          // L2 / R2 on USUAL USE (HOTKEYS): the touch screen in or out / SWAP SCREENS, as a DS game's.
          if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
            const int i = e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
            const bool down = v > 0.5f;
            if (down && !trigger[i]) act |= ((held | padHeld) & n3ds::BTN_SELECT) ? (i ? ACT_LAYOUT_NEXT : ACT_LAYOUT_BACK)
                                                                             : (i ? ACT_SWAP : 1u << 30);
            if (!i && down && !trigger[i]) peekPress = !((held | padHeld) & n3ds::BTN_SELECT);
            if (!i && !down && trigger[i]) peekRelease = true;
            trigger[i] = down;
          }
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
          // ONE SCREEN's side panel: a press brings the touch screen in over the game (L2 or B takes it away).
          if (e.type == SDL_MOUSEBUTTONDOWN && lastPlace.side.contains(int(px), int(py))) {
            touchByHand = true, mouseDown = false;
            break;
          }
          if (e.type == SDL_MOUSEBUTTONDOWN && lastPlace.used == n3ds::L_WING && !swapped) {
            const bool on = lastPlace.touch.contains(int(px), int(py));
            if (!lastWanted && on) {
              wingGrown = true, mouseDown = false;
              break;
            }
            if (lastWanted && !on) {
              wingGrown = touchByHand = false, mouseDown = false;
              break;
            }
          }
          int tx = 0, ty = 0;
          // A press on the battle strip taps that button on the touch screen for a few frames.
          bool opens = false;
          if (e.type == SDL_MOUSEBUTTONDOWN && n3ds::usum::tap_xmenu(xmenuLay, int(px), int(py), tx, ty, &opens)) {
            // an option or SAVE opens a page on the touch screen; back and the page keys don't
            stripTapX = tx, stripTapY = ty, stripTapUntil = frame + 6, mouseDown = false;
            if (opens) xmOpened = touchByHand = true, xmLeft = false, xmMisses = 0;
            break;
          }
          if (e.type == SDL_MOUSEBUTTONDOWN && (n3ds::usum::tap_look(usumLay, int(px), int(py), tx, ty, &opens) ||
                                                 n3ds::strip_tap(stripGame, stripLay, int(px), int(py), tx, ty, &opens))) {
            stripTapX = tx, stripTapY = ty, stripTapUntil = frame + 6, mouseDown = false;
            if (opens) stripOpened = touchByHand = true, stripLeft = false;
            break;
          }
          // A press starts on the touch screen; a drag keeps to its edge when it leaves.
          if (n3ds::touch_at(lastPlace.touch, int(px), int(py), e.type != SDL_MOUSEBUTTONDOWN, tx, ty))
            core->setTouch(tx, ty, true);
          else if (e.type == SDL_MOUSEBUTTONDOWN)
            mouseDown = false;
          break;
        }
        default: break;
      }
    }

    // DOCKED changed (a TV plugged in or out): its own layout.
    if (const bool now = pd_n3ds_docked && pd_n3ds_docked(); now != docked) {
      docked = now;
      pointLay();
      showToast(std::string(docked ? "DOCKED: " : "HANDHELD: ") + (lay == &autoLay ? "AUTO: " : "") + n3ds::layout_name(*lay));
    } else if (lay == &autoLay)
      pointLay();  // AUTO again: a rotation, a resize, another display or a controller

    for (const auto& a : actions)
      if (a.first == frame) act |= a.second >= 0 && a.second < 31 ? 1u << a.second : 0;
    act |= pd_n3ds_host_actions ? pd_n3ds_host_actions() : 0u;
    if (pd_n3ds_host_note) {
      showToast(pd_n3ds_host_note);
      pd_n3ds_host_note = nullptr;
      setSpeed();  // FF FASTER / SLOWER: the new pace now, if fast-forward is on
    }
    // AUTOSAVE's question takes every button until it's answered; the game goes on under it with nothing pressed.
    if (autosaveAsk) {
      uint32_t now = held | padHeld;
      for (const auto& p : keys)
        if (frame >= p.at && frame < p.at + p.n) now |= p.mask;
      const uint32_t pressed = now & ~autosaveHeld;
      autosaveHeld = now;
      act = 0;
      if (pressed & (n3ds::BTN_UP | n3ds::BTN_DOWN | n3ds::BTN_LEFT | n3ds::BTN_RIGHT)) autosaveSel ^= 1;
      const int pick = (pressed & n3ds::BTN_A) ? autosaveSel : (pressed & n3ds::BTN_B) ? 1 : -1;
      if (pick == 0) {
        autosaveAsk = false;
        stateWant = 3, stateTries = 0;  // loaded between two frames, as LOAD STATE is
      } else if (pick == 1) {
        autosaveAsk = false;
        autosaveMine.declined = true;  // not asked again for this one (the next one kept asks afresh)
        if (!autosave_info_write(autosaveInfo.c_str(), &autosaveMine)) std::fprintf(stderr, "autosave: couldn't note the answer\n");
        std::fprintf(stderr, "autosave: playing from the save\n");
      }
      if (!autosaveAsk) eatHeld = now;  // the answer's button stays out of the game until it's let go
    }
    // RESUME GAMES' question (ASK), the same way: CONTINUE loads the place, START FROM SAVE (or B) plays on.
    if (resumeAsk) {
      uint32_t now = held | padHeld;
      for (const auto& p : keys)
        if (frame >= p.at && frame < p.at + p.n) now |= p.mask;
      const uint32_t pressed = now & ~resumeHeld;
      resumeHeld = now;
      act = 0;
      if (pressed & (n3ds::BTN_UP | n3ds::BTN_DOWN | n3ds::BTN_LEFT | n3ds::BTN_RIGHT)) resumeSel ^= 1;
      const int pick = (pressed & n3ds::BTN_A) ? resumeSel : (pressed & n3ds::BTN_B) ? 1 : -1;
      if (pick == 0) resumeAsk = false, stateWant = 4, stateTries = 0;
      else if (pick == 1) resumeAsk = false, std::fprintf(stderr, "3DS resume: starting from the save\n");
      if (!resumeAsk) eatHeld = now;
    }
    if (resumeAt >= 0 && frame >= resumeAt && !stateWant) resumeAt = -1, stateWant = 4, stateTries = 0;  // INSTANT
    if (act & (1u << 30)) {  // the touch screen in or out (ONE SCREEN and PICTURE IN PICTURE float it in)
      // L2 / Tab themselves (peekPress) can peek: held, the touch screen goes again on letting go.
      touchByHand = peekPress ? peek.press(frame, touchByHand) : !touchByHand;
      showToast(touchByHand ? "TOUCH SCREEN IN" : "TOUCH SCREEN OUT");
    }
    if (peekRelease && peek.at >= 0) {
      const bool in = peek.release(frame, touchByHand);
      if (in != touchByHand) touchByHand = in, showToast("TOUCH SCREEN OUT");
    }
    peekPress = peekRelease = false;
    if (act & (ACT_LAYOUT_NEXT | ACT_LAYOUT_BACK)) stepLayout(act & ACT_LAYOUT_NEXT ? 1 : -1);
    // ZOOM IN / OUT wait for the 3DS field camera; the layout steps are SELECT + L2 / R2's.
    if (act & ACT_SWAP) {
      swapped = !swapped;
      // Ultra Sun / Ultra Moon's pages show the touch screen alone and SWAP SCREENS adds the top one beside it; X / Y's
      // and Omega Ruby / Alpha Sapphire's show both and SWAP SCREENS leaves the touch screen alone.
      if (pageSwap && !usumGame) showToast(swapped ? "TOUCH SCREEN ONLY" : "BOTH SCREENS");
      else showToast(pageSwap && swapped ? "BOTH SCREENS" : swapped != pageSwap ? "SCREENS SWAPPED" : "SCREENS AS USUAL");
    }
    if (act & ACT_FF) {
      fastForward = !fastForward;
      setSpeed();
      showToast(fastForward ? "FAST FORWARD ON" : "FAST FORWARD OFF");
    }
    if (act & ACT_MUTE) {
      muted = !muted;
      core->setVolume(muted ? 0.f : 1.f);
      showToast(muted ? "MUTED" : "SOUND ON");
    }
    if (act & (ACT_SAVE | ACT_LOAD)) {
      stateWant = act & ACT_SAVE ? 1 : 2;
      stateTries = 0;
    }
    if (act & ACT_COMPANION) {
      if (!companion) showToast("NO COMPANION FOR THIS GAME YET");
      else if ((showCompanion = !showCompanion)) {
        companion->open([&](uint32_t addr, void* out, uint32_t size) { return core->read(addr, out, size); });
        companionHeld = held | padHeld;  // a button held as it opens isn't a press in it
      }
    }

    // The companion: its own input and picture; the game waits (no frame runs) until it closes.
    if (showCompanion && companion) {
      uint32_t now = held | padHeld;
      for (const auto& p : keys)
        if (frame >= p.at && frame < p.at + p.n) now |= p.mask;
      const uint32_t pressed = now & ~companionHeld;
      companionHeld = now;
      if (pressed && companion->control(pressed)) showCompanion = false;
      SDL_RenderSetLogicalSize(renderer, 0, 0);
      SDL_GetRendererOutputSize(renderer, &outW, &outH);
      companion->draw(renderer, outW, outH);
      frame++;
      const char* shotPath = std::getenv("POCKET_N3DS_WINDOW_SHOT");
      if (limit > 0 && frame >= limit && shotPath && *shotPath) {
        std::vector<uint32_t> px(size_t(outW) * outH);
        if (!SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, px.data(), outW * 4)) {
          for (auto& p : px) p |= 0xFF000000u;
          if (!pd_png_write(shotPath, outW, outH, px.data())) std::fprintf(stderr, "3DS: can't write %s\n", shotPath);
        }
      }
      if (pd_n3ds_present) pd_n3ds_present();
      else SDL_RenderPresent(renderer);
      if (limit > 0 && frame >= limit) break;
      SDL_Delay(headless ? 0 : 16);
      continue;
    }

    // The controller stylus: the right stick moves a pointer over the touch screen (a headless run counts 16 ms a
    // frame); R3 presses it while it shows.
    {
      const uint32_t nowMs = SDL_GetTicks(), dt = headless ? 16 : nowMs - stylusTick;
      stylusTick = nowMs;
      float sx = rightX, sy = rightY;
      for (const Stick& st : sticks)
        if (frame >= st.at && frame < st.at + st.n) sx = st.x, sy = st.y;
      pocket_stylus_move(&stylus, sx, sy, dt, n3ds::LAYOUT_TOUCH_W, n3ds::LAYOUT_TOUCH_H, nowMs);
      // Only R3's press itself, on a pointer already showing: R3 held while the pointer appears stays the layout's.
      if (r3Edge && pocket_stylus_press(&stylus, true, nowMs)) r3Stylus = true;
      r3Edge = false;
      if (!r3Down && stylus.down) pocket_stylus_press(&stylus, false, nowMs);
    }
    const bool stylusShown = pocket_stylus_shown(&stylus, SDL_GetTicks());

    uint32_t scripted = 0;
    for (const auto& p : keys)
      if (frame >= p.at && frame < p.at + p.n) scripted |= p.mask;
    bool tapping = false;
    for (const auto& p : taps)
      if (frame >= p.at && frame < p.at + p.n) core->setTouch(p.x, p.y, tapping = true);
    if (stylus.down) core->setTouch(int(stylus.x + 0.5f), int(stylus.y + 0.5f), tapping = true);
    if (frame < stripTapUntil) core->setTouch(stripTapX, stripTapY, tapping = true);
    static bool stylusWasDown = false;
    if (!tapping && !mouseDown && (!taps.empty() || stylusWasDown || frame == stripTapUntil)) core->setTouch(0, 0, false);
    stylusWasDown = stylus.down;
    // B puts a grown TOUCH IN WING touch screen back, kept from the game until it's let go.
    {
      static uint32_t lastButtons = 0;
      const uint32_t now = held | padHeld | scripted, pressed = now & ~lastButtons;
      lastButtons = now;
      if (wingGrown && (pressed & n3ds::BTN_B)) wingGrown = touchByHand = false, eatB = true;
      if (!(now & n3ds::BTN_B)) eatB = false;
      if (wingGrown && lastPlace.used != n3ds::L_WING) wingGrown = false;  // the layout changed under it
      // A (the option under the cursor) or Y (SAVE) in the X menu on ONE SCREEN: its page floats in, as a press does.
      if (xmenuLay.shown() && (pressed & (n3ds::BTN_A | n3ds::BTN_Y)) && !xmOpened)
        xmOpened = touchByHand = true, xmLeft = false, xmMisses = 0;
    }
    eatHeld &= held | padHeld | scripted;
    core->setButtons(autosaveAsk || resumeAsk || resumeAt >= 0 ? 0u : (held | padHeld | scripted) & ~(eatB ? n3ds::BTN_B : 0u) & ~eatHeld);
    if (autosaveAsk || resumeAsk) core->setTouch(0, 0, false);
    const float dead = 0.15f;
    core->setStick(std::fabs(leftX) > dead ? leftX : 0, std::fabs(leftY) > dead ? leftY : 0);

    if (!core->runFrame(err)) {
      if (!err.empty()) std::fprintf(stderr, "3DS: %s\n", err.c_str());
      coreFailed = true;
      break;
    }
    frame++;

    // POCKET_N3DS_DUMP=FRAME:START:END:FILE,... (hex addresses): the game's memory from START to END written to FILE
    // after that frame, unmapped pages as zeros, for finding a game's addresses (Android's n3ds_dump, headless). Point
    // it at a scratch folder: a dump holds the save's data.
    if (const char* d = std::getenv("POCKET_N3DS_DUMP")) {
      for (const char* s = d; s && *s;) {
        int at = 0, used = 0;
        unsigned start = 0, end = 0;
        char path[512] = {0};
        if (std::sscanf(s, "%d:%x:%x:%511[^,]%n", &at, &start, &end, path, &used) != 4) break;
        if (at == frame && end > start) {
          std::vector<uint8_t> buf(end - start, 0);
          for (unsigned a = start; a < end; a += 0x1000) {
            const unsigned n = std::min(0x1000u, end - a);
            if (!core->read(a, &buf[a - start], n)) std::memset(&buf[a - start], 0, n);
          }
          std::FILE* f = std::fopen(path, "wb");
          const bool ok = f && std::fwrite(buf.data(), 1, buf.size(), f) == buf.size();
          if (f) std::fclose(f);
          std::fprintf(stderr, "3DS: dump %08x-%08x at frame %d %s %s\n", start, end, frame, ok ? "to" : "FAILED", path);
        }
        s += used;
        if (*s == ',') s++;
      }
    }

    // SAVE / LOAD STATE, between two frames; the game busy with a file read waits a frame (two seconds at most).
    if (stateWant) {
      std::string why;
      bool ok = false;
      if (stateWant == 1) {
        std::vector<uint8_t> buf;
        if (core->saveState(buf, why)) {
          fs::create_directories(statePath.parent_path(), ec);
          ok = atomic_file(statePath, buf.data(), buf.size());
          if (!ok) why = "can't write " + n3ds::utf8(statePath);
        }
      } else {
        std::ifstream f(stateWant == 3 ? autosaveState : stateWant == 4 ? resumePath : statePath, std::ios::binary);
        const std::vector<uint8_t> buf{std::istreambuf_iterator<char>(f), {}};
        if (buf.empty()) why = "no state yet";
        else ok = core->loadState(buf, why);
        if (ok) setSpeed(), stateLoaded = true;
      }
      const bool busy = !ok && why.rfind("The game is busy", 0) == 0;
      if (ok || !busy || ++stateTries > 120) {
        if (!ok) std::fprintf(stderr, "3DS state: %s\n", why.c_str());
        if (stateWant == 3) {  // AUTOSAVE's RESTORE AUTOSAVE
          if (ok) autosaveWatch = autosave_watch{};
          showToast(pd_tr(ok ? "AUTOSAVE RESTORED. SAVE IN THE GAME TO KEEP IT" : "COULDN'T RESTORE THE AUTOSAVE. PLAYING FROM YOUR SAVE"));
          std::fprintf(stderr, "autosave: %s\n", ok ? "restored" : "restore failed");
        } else if (stateWant == 4) {  // RESUME GAMES' place
          showToast(pd_tr(ok ? "RESUMED WHERE YOU LEFT OFF" : "COULDN'T RESUME. PLAYING FROM YOUR SAVE"));
          std::fprintf(stderr, "3DS resume: %s\n", ok ? "loaded" : "load failed");
        } else
          showToast(stateWant == 1 ? (ok ? "STATE SAVED" : "COULDN'T SAVE THE STATE")
                                   : (ok ? "STATE LOADED" : why == "no state yet" ? "NO STATE YET" : "COULDN'T LOAD THE STATE"));
        stateWant = 0;
      }
    }

    // SHINY ODDS (n3ds_shiny.h): the personality loop's count load, looked for once the game's code is up (two
    // seconds in), then set once a second to what the pick wants (a state loaded brings the game's own back).
    if (frame >= 120 && frame % 60 == 0 && shinyAt != -1) {
      if (shinyAt == -2) {
        shinyAt = -1;
        constexpr uint32_t CHUNK = 0x10000, MOST = 0x2000000, OVERLAP = sizeof n3ds::shiny::LOOP + 4;
        std::vector<uint8_t> buf(CHUNK + OVERLAP);
        for (uint32_t at = 0; at < MOST && shinyAt == -1; at += CHUNK) {
          const uint32_t n = at + CHUNK + OVERLAP <= MOST ? CHUNK + OVERLAP : CHUNK;
          if (!core->read(n3ds::shiny::CODE_BASE + at, buf.data(), n)) break;
          const long i = n3ds::shiny::find_load(buf.data(), n);
          if (i >= 0) shinyAt = long(n3ds::shiny::CODE_BASE + at) + i;
        }
        if (shinyAt >= 0 && core->read(uint32_t(shinyAt), shinyShipped, 4) && n3ds::shiny::fixed_rolls(shinyShipped) != -2)
          std::fprintf(stderr, "[n3ds] shiny odds: the roll count at 0x%08lx (%d as shipped)\n", shinyAt,
                       n3ds::shiny::fixed_rolls(shinyShipped));
        else {
          shinyAt = -1;
          std::fprintf(stderr, "[n3ds] shiny odds: no roll count found, the game's own odds stay\n");
        }
      }
      uint8_t want[4], now[4];
      if (shinyAt >= 0) {
        n3ds::shiny::wanted(shinyShipped, n3ds::shiny::rolls_for(pd_n3ds_shiny_odds), want);
        if (core->read(uint32_t(shinyAt), now, 4) && std::memcmp(now, want, 4) &&
            n3ds::shiny::fixed_rolls(now) != -2 && core->patchCode(uint32_t(shinyAt), want, 4))
          std::fprintf(stderr, "[n3ds] shiny odds: %s\n", n3ds::shiny::fixed_rolls(want) == n3ds::shiny::fixed_rolls(shinyShipped)
                                                                ? "the game's own count again"
                                                                : ("1 in " + std::to_string(pd_n3ds_shiny_odds)).c_str());
      }
    }

    // AUTOSAVE: once a second, what the companion reads (../autosave.h); a state kept once the moment has settled. A
    // battle the touch screen shows (the strip's or Ultra Sun / Ultra Moon's buttons, in the last ten seconds) waits,
    // in every layout, and so does a new zone's first two seconds (the door's fade).
    if (autosaveGame && !autosaveAsk && !resumeAsk && resumeAt < 0 && !stateWant && frame % 60 == 0 && autosave_on(pd_n3ds_autosave, ra_hardcore(), false)) {
      const uint32_t nowMs = headless ? uint32_t(frame) * 16u : SDL_GetTicks();
      const n3ds::Companion::Facts f = companion ? companion->facts([&](uint32_t addr, void* out, uint32_t size) { return core->read(addr, out, size); })
                                                 : n3ds::Companion::Facts{};
      const long long savedAt = saveTime();
      if (savedAt != lastSaveTime) lastSaveTime = savedAt, autosaveSaves++, savedInfoDue = frame + 60;  // the game saved
      // The touch screen read here too: the drawing below only looks at it on ONE SCREEN and WINGS.
      if (stripGame || usumGame) {
        int w = 0, h = 0;
        const uint32_t* px = core->frame(1, w, h);
        if (px && (usumGame ? n3ds::usum::read_scene(n3ds::usum::frame_of(px, w, h), smGame).battle()
                            : n3ds::strip_battle(stripGame, n3ds::strip_detect(stripGame, px, w, h))))
          battleAt = frame;
      }
      const bool battle = frame - battleAt < 600 || (usumGame && frame - usumKnown < 600) ||
                          (stripHits > 0 && n3ds::strip_battle(stripGame, stripScreen));
      // The game's own memory read with a party in it: on the title screen it reads, but empty.
      const bool read = f.valid && !f.party.empty();
      if (read && f.zone != zoneSeen) {
        if (zoneSeen >= 0) zoneAt = frame;
        zoneSeen = f.zone;
      }
      const bool onField = read && !battle && !showCompanion && frame - zoneAt >= 120;
      if (battle != wasBattle && std::getenv("POCKET_N3DS_TRACE")) std::fprintf(stderr, "autosave: battle %s\n", battle ? "on" : "off");
      wasBattle = battle;
      if (onField && !savedInfoSeen && !stateLoaded) {
        // Started from the save and playing now: what the save holds, unless that's already noted.
        savedInfoSeen = true;
        autosave_info had;
        if (!autosave_info_read(autosaveSaved.c_str(), &had) || std::llabs(had.saveTime - savedAt) > 2) savedInfoDue = frame;
      }
      if (onField && savedInfoDue >= 0 && frame >= savedInfoDue && savedAt) {
        savedInfoDue = -1;
        autosave_info a = autosaveFrom(f);
        a.saveTime = savedAt;
        if (!autosave_info_write(autosaveSaved.c_str(), &a)) std::fprintf(stderr, "autosave: couldn't note the save\n");
      }
      bool alive = false;
      for (size_t i = 0; i < f.species.size(); i++)
        if (f.species[i] > 0) alive = true;
      std::string place = f.place;
      for (auto& ch : place) ch = char(std::toupper((unsigned char)ch));
      std::string newest;
      if (!f.party.empty() && f.species.back() > 0) newest = f.party.back().substr(0, f.party.back().find('\t'));
      autosave_seen seen{};
      seen.now = nowMs, seen.valid = f.valid && !f.party.empty(), seen.field = onField, seen.battle = battle;
      seen.partyAlive = alive, seen.badges = -1;
      // A new Pokemon in the party (caught, hatched, traded): the party's count is what the companion can see.
      seen.caught = f.valid ? int(f.party.size()) : -1;
      seen.mapsec = f.valid ? f.zone : -1, seen.place = place.c_str(), seen.newest = newest.c_str();
      seen.saves = autosaveSaves;
      char arg[48] = "";
      autosave_kind kind = autosave_check(&autosaveWatch, &seen, arg, sizeof arg);
      // Headless checks (POCKET_AUTOSAVE_NOW=<frame>[,KIND]): one kept then, as after a new area.
      if (autosaveNow && frame >= std::atoi(autosaveNow) && frame < std::atoi(autosaveNow) + 60) {
        const char* k = std::strchr(autosaveNow, ',');
        kind = k ? autosave_kind_of(k + 1) : AUTOSAVE_AREA;
        if (kind == AUTOSAVE_AREA) std::snprintf(arg, sizeof arg, "%s", place.c_str());
      }
      if (kind != AUTOSAVE_NONE) {
        std::vector<uint8_t> buf;
        std::string why;
        fs::create_directories(autosaveState.parent_path(), ec);
        if (core->saveState(buf, why) && atomic_file(autosaveState, buf.data(), buf.size())) {
          // Its picture: the top screen, as the GBA states' (PD_STATE_THUMB_W x H, 0x00RRGGBB).
          int w = 0, h = 0;
          const uint32_t* px = core->frame(0, w, h);
          std::vector<uint32_t> pic(size_t(PD_STATE_THUMB_W) * PD_STATE_THUMB_H, 0);
          if (px && w > 0 && h > 0)
            for (int y = 0; y < PD_STATE_THUMB_H; y++)
              for (int x = 0; x < PD_STATE_THUMB_W; x++)
                pic[size_t(y) * PD_STATE_THUMB_W + x] = px[size_t(y * h / PD_STATE_THUMB_H) * w + x * w / PD_STATE_THUMB_W] & 0xFFFFFFu;
          atomic_file(fs::path(autosaveState).concat(".thumb"), reinterpret_cast<const uint8_t*>(pic.data()), pic.size() * 4);
          autosave_info a = autosaveFrom(f);
          a.kind = kind;
          std::snprintf(a.arg, sizeof a.arg, "%s", arg);
          a.saveTime = savedAt;
          if (autosave_info_write(autosaveInfo.c_str(), &a)) {
            showToast(pd_tr("AUTOSAVED"));
            std::fprintf(stderr, "autosave: kept (%s)\n", autosave_kind_key(kind));
          }
        } else
          std::fprintf(stderr, "autosave: couldn't keep one: %s\n", why.c_str());
        autosave_kept(&autosaveWatch, nowMs);
      }
    }

    // Drawn in the renderer's own pixels, as the DS link loop does; the mouse comes back through pd_n3ds_point.
    SDL_RenderSetLogicalSize(renderer, 0, 0);
    SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
    SDL_GetRendererOutputSize(renderer, &outW, &outH);
    lastWanted = touchByHand || stylusShown || wingGrown;
    // The touch-screen pages swap in on ONE SCREEN and WINGS (from the last frame's touch screen): Ultra Sun / Ultra
    // Moon's alone (their top screen shows a backdrop), X / Y's and Omega Ruby / Alpha Sapphire's beside the top
    // screen (it shows the item's or the Pokemon's text), as FullDex lays them out.
    const bool pageGame = usumGame || (stripGame && stripGame->pages != n3ds::PAGES_NONE);
    if (pageGame && (*lay == n3ds::L_ONE || *lay == n3ds::L_WINGS) && (pageSwap || !swapped)) {
      int w = 0, h = 0;
      const uint32_t* px = core->frame(1, w, h);
      bool battle = false, page = false;
      if (usumGame) {
        const n3ds::usum::Frame f = n3ds::usum::frame_of(px, w, h);
        battle = n3ds::usum::read_scene(f, smGame).battle();
        page = !battle && n3ds::usum::read_page(f, smGame) != n3ds::usum::PG_NONE;
      } else {
        battle = n3ds::strip_battle(stripGame, n3ds::strip_detect(stripGame, px, w, h));
        page = !battle && n3ds::strip_page(stripGame, px, w, h);
      }
      if (page) {
        pageSeen = frame;
        if (!pageSwap && ++pageHits >= 3) {
          pageSwap = true;
          // The swap shows the page a battle button or an X menu option opened: their float isn't wanted under it,
          // or it would still cover the X menu or the battle once the page closes.
          if (stripOpened || xmOpened) stripOpened = xmOpened = touchByHand = false;
        }
      } else if (!pageSwap || battle || frame - pageSeen >= 20) {
        if (pageSwap) swapped = false;  // a SWAP SCREENS during the page ends with it
        pageSwap = false, pageHits = 0;
      }
    } else if (pageSwap) {
      pageSwap = false, pageHits = 0, swapped = false;
    }
    // Both screens side by side, as large as they fit (the summary's stats beside its moves, the bag's description
    // beside its list), until the page closes: X / Y's and ORAS's pages as they come, Ultra Sun / Ultra Moon's after
    // a SWAP SCREENS. SWAP SCREENS during an X / Y or ORAS page shows the touch screen alone.
    const bool combined = pageSwap && (usumGame ? swapped : !swapped);
    lastPlace = combined ? n3ds::place(n3ds::L_SIDE, outW, outH, false, false)
                         : n3ds::place(*lay, outW, outH, swapped != (pageSwap && usumGame), lastWanted, prefs.touchGrow,
                                       pd_n3ds_wing_room);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    // The wing layouts' panels (the companion's party and trainer), read again about once a second, under the screens
    // and under a floating touch screen's dim.
    if (companion && (lastPlace.panel[0].shown() || lastPlace.panel[1].shown())) {
      if (frame - wingReadAt >= 60 || wingReadAt < 0) {
        companion->refresh([&](uint32_t addr, void* out, uint32_t size) { return core->read(addr, out, size); });
        wingReadAt = frame;
      }
      for (int i = 0; i < 2; i++) {
        const DsBox& b = lastPlace.panel[i];
        if (b.shown()) companion->drawWing(renderer, SDL_Rect{b.x, b.y, b.w, b.h}, i, outH);
      }
    }
    // The large screen first, then the small one (framed when it sits inside the large one's picture, over a dim
    // when it floats).
    const bool touchFirst = swapped && (lastPlace.used == n3ds::L_PIP || lastPlace.used == n3ds::L_LARGE);
    for (int n = 0; n < 2; n++) {
      const int i = touchFirst ? 1 - n : n;
      const DsBox& b = i ? lastPlace.touch : lastPlace.top;
      if (!b.shown()) continue;
      if (i == 1 && lastPlace.touchFloats) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
        SDL_RenderFillRect(renderer, nullptr);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
      }
      if (n == 1 && (lastPlace.inset || lastPlace.touchFloats)) {
        const int f = std::max(2, b.w / 160);
        const SDL_Rect frameRect{b.x - f, b.y - f, b.w + 2 * f, b.h + 2 * f};
        SDL_SetRenderDrawColor(renderer, 240, 240, 240, 255);
        SDL_RenderFillRect(renderer, &frameRect);
      }
      int w = 0, h = 0;
      const uint32_t* px = core->frame(i, w, h);
      const SDL_Rect dst{b.x, b.y, b.w, b.h};
      if (pocket_shader_active() && pocket_shader_draw(renderer, px, w, w, h, true, &dst)) continue;
      if (!tex[i].fit(renderer, w, h)) continue;
      SDL_UpdateTexture(tex[i].p, nullptr, px, w * 4);
      SDL_RenderCopy(renderer, tex[i].p, nullptr, &dst);
    }
    // ONE SCREEN's side panel: the touch screen, live, small beside the game, framed as PICTURE IN PICTURE's.
    if (lastPlace.side.shown()) {
      const auto& b = lastPlace.side;
      const int f = std::max(2, b.w / 160);
      const SDL_Rect frameRect{b.x - f, b.y - f, b.w + 2 * f, b.h + 2 * f};
      SDL_SetRenderDrawColor(renderer, 240, 240, 240, 255);
      SDL_RenderFillRect(renderer, &frameRect);
      int w = 0, h = 0;
      const uint32_t* px = core->frame(1, w, h);
      const SDL_Rect dst{b.x, b.y, b.w, b.h};
      if (tex[1].fit(renderer, w, h)) {
        SDL_UpdateTexture(tex[1].p, nullptr, px, w * 4);
        SDL_RenderCopy(renderer, tex[1].p, nullptr, &dst);
      }
    }
    // The battle strip: only over a top screen shown alone (ONE SCREEN, WINGS) while the touch screen is hidden, or
    // floating in for a page a strip button opened (back to the strip once the battle menu returns).
    stripLay = {};
    usumLay = {};
    const bool oneUp = lastPlace.used == n3ds::L_ONE || lastPlace.used == n3ds::L_WINGS;
    xmenuLay = {};
    if (usumGame && oneUp && lastPlace.top.shown() && (!lastPlace.touch.shown() || stripOpened || xmOpened)) {
      int w = 0, h = 0;
      const uint32_t* px = core->frame(1, w, h);
      n3ds::usum::Scene s = n3ds::usum::read_scene(n3ds::usum::frame_of(px, w, h), smGame);
      // The X menu (never in a battle): its art kept from the last read where all six options came out clean.
      n3ds::usum::XMenu m = s.battle() ? n3ds::usum::XMenu{} : n3ds::usum::read_xmenu(n3ds::usum::frame_of(px, w, h), smGame);
      if (m.up) {
        std::vector<uint32_t> art;
        n3ds::usum::xmenu_art(px, w, h, m, art);
        bool clean = true;
        for (int i = 0; i < 6; i++) clean = clean && m.pill[i] && m.label[i];
        if (clean) {
          xmMask.resize(art.size());
          for (size_t i = 0; i < art.size(); i++) xmMask[i] = (art[i] & 0xFF000000u) | 0xFFFFFFu;
          xmArt.swap(art), xmPx.assign(px, px + size_t(w) * h), xmW = w, xmH = h;
        }
        if (m.sel < 0 && xmenu.up) m.sel = xmenu.sel;  // the cursor sliding: keep its last place
        xmenu = m, xmKnown = frame, xmMisses = 0;
        if (xmOpened && xmLeft) xmOpened = touchByHand = false;  // back from the page
      } else if (xmOpened) {
        if (++xmMisses >= 30) xmLeft = true;  // the page is up
        if (frame - xmKnown >= 4) xmenu = {};
      } else if (frame - xmKnown >= 10) {
        xmenu = {};
      }
      if (xmenu.up && !lastPlace.touch.shown() && !xmArt.empty()) {
        xmenuLay = n3ds::usum::place_xmenu(xmenu, lastPlace.top);
        if (xmArtTex.fit(renderer, xmW, xmH) && xmMaskTex.fit(renderer, xmW, xmH) && xmPxTex.fit(renderer, xmW, xmH)) {
          SDL_UpdateTexture(xmArtTex.p, nullptr, xmArt.data(), xmW * 4);
          SDL_UpdateTexture(xmMaskTex.p, nullptr, xmMask.data(), xmW * 4);
          SDL_UpdateTexture(xmPxTex.p, nullptr, xmPx.data(), xmW * 4);
          SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
          draw_xmenu(renderer, xmArtTex.p, xmMaskTex.p, xmPxTex.p, xmenuLay, float(lastPlace.top.h) / 720.0f);
          SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
      }
      if (s.sel < 0 && s.state == usumScene.state) s.sel = usumScene.sel;  // the arrow bobs: keep its last place
      if (s.battle()) {
        usumScene = s, usumKnown = frame, stripMisses = 0;
        stripPx.assign(px, px + size_t(w) * h), stripW = w, stripH = h;
        if (stripOpened && stripLeft) stripOpened = touchByHand = false;
      } else if (stripOpened) {
        if (++stripMisses >= 30) stripLeft = true;  // the page is up (see the strip's note below)
        if (frame - usumKnown >= 4) usumScene = {};
      } else if (frame - usumKnown >= 10) {
        usumScene = {};
      }
      const n3ds::usum::Scene settled = usumSettle.feed(usumScene, long(frame * 1000 / 60));  // the game's own time
      if (usumScene.battle() && !settled.battle()) {
        usumLay.state = usumScene.state;  // the commands sliding in: nothing to show yet
      } else if (usumScene.battle() && !lastPlace.touch.shown() && !stripPx.empty()) {
        namespace us = n3ds::usum;
        const us::Frame f = us::frame_of(stripPx.data(), stripW, stripH);
        lookMisses = us::readable(f, settled) ? 0 : lookMisses + 1;
        if (!lookMisses || lookMisses >= 8) {
          const int look = lookMisses ? int(us::LOOK_ART) : prefs.buttonLook;
          usumLay = lookHeld = us::place_look(settled, lastPlace.top, look);
          const uint64_t key = us::look_key(f, settled, lastPlace.top, look);
          if (key != lookKey) {
            lookKey = key;
            us::BarColors bars[4];
            bool effect[4] = {};
            for (int b = 0; b < 4 && !usumLay.plates.empty() && settled.state == us::S_MOVES; b++)
              bars[b] = us::bar_colors(f, b), effect[b] = us::has_effect(f, b);
            const us::Drawing d = us::draw_look(usumLay, bars, effect);
            lookPic[0] = us::paint_look(d.under, lastPlace.top), lookPic[1] = us::paint_look(d.over, lastPlace.top);
            for (const us::Lift& t : d.lifts) us::paste_lift(lookPic[0], f, t);
            for (int i = 0; i < 2; i++)
              if (!lookPic[i].px.empty() && lookTex[i].fit(renderer, lookPic[i].w, lookPic[i].h))
                SDL_UpdateTexture(lookTex[i].p, nullptr, lookPic[i].px.data(), lookPic[i].w * 4);
          }
        } else if (lookHeld.state == settled.state) {
          usumLay = lookHeld;
        } else {
          usumLay.state = settled.state;  // sliding in: nothing to show yet
        }
      } else {
        lookHeld = {}, lookMisses = 0;
      }
      if (!usumLay.empty() && !stripPx.empty() && stripTex.fit(renderer, stripW, stripH)) {
        SDL_UpdateTexture(stripTex.p, nullptr, stripPx.data(), stripW * 4);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        auto layer = [&](int i) {
          const n3ds::usum::Picture& p = lookPic[i];
          if (p.px.empty() || !lookTex[i].p) return;
          SDL_SetTextureBlendMode(lookTex[i].p, SDL_BLENDMODE_BLEND);
          const SDL_Rect to{p.x, p.y, p.w, p.h};
          SDL_RenderCopy(renderer, lookTex[i].p, nullptr, &to);
        };
        layer(0);
        for (const n3ds::usum::Piece& c : usumLay.art) draw_usum_art(renderer, stripTex.p, c);
        layer(1);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
      }
    } else if (usumGame) {
      if (stripOpened || xmOpened) touchByHand = false;  // their float ends with them
      usumScene = {}, stripOpened = false;
      xmenu = {}, xmOpened = false;
    } else if (stripGame && oneUp && lastPlace.top.shown() && (!lastPlace.touch.shown() || stripOpened)) {
      int w = 0, h = 0;
      const uint32_t* px = core->frame(1, w, h);
      const int s = n3ds::strip_detect(stripGame, px, w, h);
      if (s >= 0) {
        stripMisses = 0, stripScreen = ++stripHits >= 2 ? s : stripScreen;
        if (stripScreen == s) {
          stripPx.assign(px, px + size_t(w) * h), stripW = w, stripH = h;
          if (stripOpened && stripLeft) stripOpened = touchByHand = false;
        }
      } else if (stripOpened) {
        // The page is up once the menu has been gone half a second (the game flashes the pressed button for a few
        // frames, then shows the menu again for about twenty before the page draws): the next battle menu after
        // that puts the touch screen away.
        if (++stripMisses >= 30) stripLeft = true;
        if (stripMisses >= 4) stripScreen = -1, stripHits = 0;
      } else if (++stripMisses >= 4) {
        stripScreen = -1, stripHits = 0;
      }
      if (stripScreen >= 0 && !lastPlace.touch.shown())
        stripLay = n3ds::strip_place(stripGame, stripScreen, lastPlace.top, outW);
      if (stripLay.shown() && !stripPx.empty() && stripTex.fit(renderer, stripW, stripH)) {
        SDL_UpdateTexture(stripTex.p, nullptr, stripPx.data(), stripW * 4);
        const n3ds::StripScreen& sc = stripGame->screens[stripScreen];
        const int sx = stripW / n3ds::LAYOUT_TOUCH_W, sy = stripH / n3ds::LAYOUT_TOUCH_H;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        // Cut to shape: each button along its own edge over a soft shadow, all of them where the touch screen has them
        // (a cluster) or each in its place in the strip.
        std::vector<unsigned char> mask;
        bool cutDrawn = false;
        if (sc.shapeCount && n3ds::strip_mask(sc, stripPx.data(), stripW, stripH, mask) && cutTex.fit(renderer, stripW, stripH)) {
          std::vector<uint32_t> cut(stripPx.size());
          for (int y = 0; y < stripH; y++)
            for (int x = 0; x < stripW; x++) {
              const size_t i = size_t(y) * stripW + x;
              cut[i] = (stripPx[i] & 0xFFFFFFu) | uint32_t(mask[size_t(y / sy) * n3ds::LAYOUT_TOUCH_W + x / sx]) << 24;
            }
          SDL_UpdateTexture(cutTex.p, nullptr, cut.data(), stripW * 4);
          SDL_SetTextureBlendMode(cutTex.p, SDL_BLENDMODE_BLEND);
          const int off = std::max(2, stripLay.band.h / 50);
          auto draw = [&](const SDL_Rect& src, const DsBox& b) {
            const SDL_Rect shadow{b.x + off, b.y + 3 * off / 2, b.w, b.h}, dst{b.x, b.y, b.w, b.h};
            SDL_SetTextureColorMod(cutTex.p, 0, 0, 0);
            SDL_SetTextureAlphaMod(cutTex.p, 110);
            SDL_RenderCopy(renderer, cutTex.p, &src, &shadow);
            SDL_SetTextureColorMod(cutTex.p, 255, 255, 255);
            SDL_SetTextureAlphaMod(cutTex.p, 255);
            SDL_RenderCopy(renderer, cutTex.p, &src, &dst);
          };
          if (sc.cluster) {
            const int y0 = n3ds::strip_cluster_top(sc);
            draw({0, y0 * sy, stripW, (n3ds::LAYOUT_TOUCH_H - y0) * sy}, stripLay.band);
          } else {
            for (int i = 0; i < sc.count; i++) {
              const n3ds::StripPiece& pc = sc.pieces[i];
              draw({pc.x * sx, pc.y * sy, pc.w * sx, pc.h * sy}, stripLay.placed[size_t(i)]);
            }
          }
          cutDrawn = true;
        }
        for (int i = 0; i < sc.count && !cutDrawn; i++) {
          const DsBox& b = stripLay.placed[size_t(i)];
          const int f = std::max(2, b.h / 28);
          const SDL_Rect back{b.x - f, b.y - f, b.w + 2 * f, b.h + 2 * f};
          SDL_SetRenderDrawColor(renderer, 20, 20, 28, 215);
          SDL_RenderFillRect(renderer, &back);
          const n3ds::StripPiece& pc = sc.pieces[i];
          const SDL_Rect src{pc.x * sx, pc.y * sy, pc.w * sx, pc.h * sy}, dst{b.x, b.y, b.w, b.h};
          SDL_RenderCopy(renderer, stripTex.p, &src, &dst);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
      }
    } else {
      stripScreen = -1, stripHits = stripMisses = 0;
      stripOpened = false;
    }
    if (stylusShown && lastPlace.touch.shown()) {
      int cx = 0, cy = 0;
      n3ds::touch_to_window(lastPlace.touch, int(stylus.x + 0.5f), int(stylus.y + 0.5f), cx, cy);
      draw_stylus(renderer, cx, cy, std::max(5, lastPlace.touch.w / 40), stylus.down);
    }
    // A toast (the layout's name, FAST FORWARD ON, STATE SAVED...): the app's text, whole pixels, top centre.
    if (!toast.empty() && int(toastUntil - SDL_GetTicks()) > 0) {
      const int tw = pd_text_width(toast.c_str()) + 20, th = 22;
      std::vector<uint32_t> px(size_t(tw) * th, 0x202838);
      pd_canvas c;
      pd_canvas_init(&c, tw, th, px.data());
      pd_text(&c, 10, 5, toast.c_str(), 0xf8f8f8, 0x000000);
      if (toastTex.fit(renderer, tw, th, SDL_PIXELFORMAT_RGB888)) {
        SDL_UpdateTexture(toastTex.p, nullptr, px.data(), tw * 4);
        const int s = std::max(1, std::min(outW / 4 / tw, outH / 12 / th));
        const SDL_Rect dst{(outW - tw * s) / 2, std::max(4, outH / 40), tw * s, th * s};
        SDL_RenderCopy(renderer, toastTex.p, nullptr, &dst);
      }
    }
    // AUTOSAVE's question over the dimmed game: the save and the autosave side by side, at the companion's scale.
    if (autosaveAsk) {
      SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
      SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0x88);
      SDL_RenderFillRect(renderer, nullptr);
      SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
      const int sc = std::max(1, std::min(outW / 480, outH / 300));
      const int cw = std::clamp(outW / sc, 341, 1024), ch = std::clamp(outH / sc, 256, 768);
      std::vector<uint32_t> px(size_t(cw) * ch);
      pd_canvas c;
      pd_canvas_init(&c, cw, ch, px.data());
      autosave_card k{};
      k.save = &autosaveSave, k.autosave = &autosaveMine, k.thumb = autosaveThumb.empty() ? nullptr : autosaveThumb.data();
      game_display_name(filename.c_str(), true, k.game, sizeof k.game);
      k.now = std::time(nullptr), k.selected = autosaveSel;
      autosave_card_draw(&c, &k);
      quick_finish(&c);
      if (cardTex.fit(renderer, cw, ch, SDL_PIXELFORMAT_ARGB8888)) {
        SDL_SetTextureBlendMode(cardTex.p, SDL_BLENDMODE_BLEND);
        SDL_UpdateTexture(cardTex.p, nullptr, px.data(), cw * 4);
        const SDL_Rect dst{(outW - cw * sc) / 2, (outH - ch * sc) / 2, cw * sc, ch * sc};
        SDL_RenderCopy(renderer, cardTex.p, nullptr, &dst);
      }
    }
    // RESUME GAMES' question over the dimmed game, in the companion's OPTION window, at its scale, in the middle.
    if (resumeAsk) {
      SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
      SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0xB0);
      SDL_RenderFillRect(renderer, nullptr);
      SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
      const int sc = std::max(1, std::min(outW / 480, outH / 300));
      const int cw = std::min(outW / sc, 300), ch = std::min(outH / sc, 100);  // a small window, centred
      std::vector<uint32_t> px(size_t(cw) * ch, QUICK_CLEAR);
      pd_canvas c;
      pd_canvas_init(&c, cw, ch, px.data());
      const char* const choices[2] = {pd_tr("CONTINUE"), pd_tr("START FROM SAVE")};
      pd_ui_choices_view(&c, pd_tr("CONTINUE WHERE YOU LEFT OFF?"), choices, 2, resumeSel);
      // The view dims what's under its window (pd_dim, 230): the clear around it comes out as this, clear again.
      const uint32_t dimmedClear = ((0xFFu * 25 / 255) << 16) | (0xFFu * 25 / 255);
      for (auto& p : px)
        if (p == dimmedClear) p = QUICK_CLEAR;
      quick_finish(&c);
      if (cardTex.fit(renderer, cw, ch, SDL_PIXELFORMAT_ARGB8888)) {
        SDL_SetTextureBlendMode(cardTex.p, SDL_BLENDMODE_BLEND);
        SDL_UpdateTexture(cardTex.p, nullptr, px.data(), cw * 4);
        const SDL_Rect dst{(outW - cw * sc) / 2, (outH - ch * sc) / 2, cw * sc, ch * sc};
        SDL_RenderCopy(renderer, cardTex.p, nullptr, &dst);
      }
    }
    // POCKET_N3DS_WINDOW_SHOT: the window as drawn, at the last frame (headless checks of the layouts).
    const char* windowShot = std::getenv("POCKET_N3DS_WINDOW_SHOT");
    if (limit > 0 && frame >= limit && windowShot && *windowShot) {
      std::vector<uint32_t> px(size_t(outW) * outH);
      if (!SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, px.data(), outW * 4)) {
        for (auto& p : px) p |= 0xFF000000u;
        if (!pd_png_write(windowShot, outW, outH, px.data())) std::fprintf(stderr, "3DS: can't write %s\n", windowShot);
      }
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
  // RESUME GAMES: where the game was left, for next time. Not while its question was still up (the place kept is the
  // one asked about), not after the core failed, and a headless run only when a test asks (POCKET_N3DS_RESUME). The
  // game busy with a file read gets a few more frames (two seconds at most), as SAVE STATE waits.
  if (resumeMode && !resumeAsk && !coreFailed && (!headless || resumeEnv)) {
    core->setButtons(0);
    core->setTouch(0, 0, false);
    std::vector<uint8_t> buf;
    std::string why;
    bool ok = false;
    for (int tries = 0; tries <= 120; tries++) {
      buf.clear(), why.clear();
      if ((ok = core->saveState(buf, why))) break;
      if (why.rfind("The game is busy", 0) != 0 || !core->runFrame(why)) break;
    }
    fs::create_directories(resumePath.parent_path(), ec);
    if (ok && atomic_file(resumePath, buf.data(), buf.size()))
      std::fprintf(stderr, "3DS resume: kept at frame %d\n", frame);
    else
      std::fprintf(stderr, "3DS resume: not kept: %s\n", why.empty() ? "can't write it" : why.c_str());
  }
  if (hadVsync) SDL_RenderSetVSync(renderer, 1);
  pocket_shader_free();
  core.reset();
  if (std::getenv("POCKET_N3DS_TRACE")) std::fprintf(stderr, "3DS: back to the host\n");
  return 0;
}

// SAVE SLOTS (save_slots.h): the cart's save folder under DATA/n3ds and its format file, which a slot keeps whole.
extern "C" bool pd_n3ds_save_paths(const char* rom, const char* root, char* folder, size_t folderSize, char* format,
                                   size_t formatSize) {
  const n3ds::Header header = n3ds::header_of(fs::u8path(rom));
  if (!header.cart) return false;
  const fs::path user = fs::u8path(root) / "n3ds";
  std::snprintf(folder, folderSize, "%s", n3ds::utf8(n3ds::save_folder(user, header.titleId)).c_str());
  std::snprintf(format, formatSize, "%s", n3ds::utf8(n3ds::save_metadata(user, header.titleId)).c_str());
  return true;
}

// 3DS LAYOUT's drawings for the host's Settings picker (pd_layout_pick.h): each layout placed by place() on a 16:9
// screen, ONE SCREEN and WINGS with the touch screen floated in over the dimmed game, as they show when it's asked for.
extern "C" const pd_layout_option* pd_n3ds_layouts(int* count) {
  static pd_layout_option options[n3ds::L_COUNT];
  static bool made = false;
  *count = n3ds::L_COUNT;
  if (made) return options;
  made = true;
  const int ow = 1280, oh = 720;
  const auto box = [&](const DsBox& b, int part) {
    pd_layout_box r;
    r.x = short(b.x * 1000 / ow), r.y = short(b.y * 1000 / oh), r.w = short(b.w * 1000 / ow), r.h = short(b.h * 1000 / oh);
    r.part = (unsigned char)part;
    return r;
  };
  for (int l = 0; l < n3ds::L_COUNT; l++) {
    const n3ds::Placement p = n3ds::place(l, ow, oh, false, l == n3ds::L_ONE || l == n3ds::L_WINGS);
    pd_layout_option& o = options[l];
    o.name = n3ds::layout_name(l);
    o.original = l != n3ds::L_WING && l != n3ds::L_WINGS;  // the wing layouts are this build's
    o.boxCount = 0;
    for (const DsBox& panel : p.panel)
      if (panel.shown()) o.box[o.boxCount++] = box(panel, PD_PART_PANEL);
    if (p.top.shown()) o.box[o.boxCount++] = box(p.top, p.touchFloats ? PD_PART_DIM : PD_PART_GAME);
    if (p.touch.shown()) o.box[o.boxCount++] = box(p.touch, PD_PART_TOUCH);
  }
  return options;
}
// The pick in DATA/n3ds-settings.ini; docked: DOCKED's own (docked.h), else the handheld one. -1: it follows AUTO.
extern "C" int pd_n3ds_layout_load(const char* root, bool docked) {
  const Prefs p = load_prefs(fs::u8path(root) / "n3ds-settings.ini");
  return docked ? p.dockedLayout : p.layout;
}
extern "C" bool pd_n3ds_layout_save(const char* root, int layout, bool docked) {
  const fs::path path = fs::u8path(root) / "n3ds-settings.ini";
  Prefs p = load_prefs(path);
  (docked ? p.dockedLayout : p.layout) = std::clamp(layout, L_AUTO, n3ds::L_COUNT - 1);
  return save_prefs(path, p);
}
// 3DS RESOLUTION (Settings > 3DS): the 3D at 1 (ORIGINAL) to 10 times the 3DS's pixels, from the next 3DS game.
extern "C" int pd_n3ds_resolution_load(const char* root) {
  return load_prefs(fs::u8path(root) / "n3ds-settings.ini").resolution;
}
extern "C" bool pd_n3ds_resolution_save(const char* root, int scale) {
  const fs::path path = fs::u8path(root) / "n3ds-settings.ini";
  Prefs p = load_prefs(path);
  p.resolution = std::clamp(scale, 1, 10);
  return save_prefs(path, p);
}
// TOUCH GROWS (Settings): how TOUCH IN WING's touch screen grows, 0 OVER THE GAME, 1 BESIDE THE GAME.
extern "C" int pd_n3ds_touch_grow_load(const char* root) {
  return load_prefs(fs::u8path(root) / "n3ds-settings.ini").touchGrow;
}
// BATTLE BUTTON LOOK (Settings): how Sun, Moon, Ultra Sun and Ultra Moon's battle buttons are drawn on ONE SCREEN.
extern "C" const char* pd_n3ds_button_look_name(int look) { return n3ds::usum::look_name(look); }
extern "C" int pd_n3ds_button_look_load(const char* root) {
  return load_prefs(fs::u8path(root) / "n3ds-settings.ini").buttonLook;
}
extern "C" bool pd_n3ds_button_look_save(const char* root, int look) {
  const fs::path path = fs::u8path(root) / "n3ds-settings.ini";
  Prefs p = load_prefs(path);
  p.buttonLook = (look % n3ds::usum::LOOK_COUNT + n3ds::usum::LOOK_COUNT) % n3ds::usum::LOOK_COUNT;
  return save_prefs(path, p);
}
extern "C" bool pd_n3ds_touch_grow_save(const char* root, int grow) {
  const fs::path path = fs::u8path(root) / "n3ds-settings.ini";
  Prefs p = load_prefs(path);
  p.touchGrow = std::clamp(grow, 0, n3ds::GROW_COUNT - 1);
  return save_prefs(path, p);
}

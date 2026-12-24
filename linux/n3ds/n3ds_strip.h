// GPL-3.0. ONE SCREEN's battle strip for 3DS games, as DS ONE SCREEN has it (dsperate/touch_pieces.h,
// ds_pieces_strip): while the touch screen waits on a battle menu, its buttons are cut out of it and laid along the
// foot of the top screen, so the menu never covers the foe. Pure (no SDL), so test_strip.cpp checks it on every
// window shape.
//
// A screen is recognised by a few touch-screen pixels (colour dots measured on the owner's own frames), never by
// game memory. Each piece is a button's rectangle on the 320 x 240 touch screen: its art is cut from there, and a
// tap on it presses the button's middle.
#pragma once
#include "n3ds_layout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace n3ds {

struct StripPiece {
  short x, y, w, h;  // on the touch screen (art and tap target)
  signed char row;   // rows in the strip, top down
  short tapX = -1, tapY = -1;  // where a tap goes when not the middle (FIGHT's burst)
  bool opensTouch = false;     // the game's answer is a touch-screen page (BAG, POKEMON): it floats in
};
// A button's outline on the touch screen, which strip_mask keeps the inside of: an ellipse, a box with round corners
// (round > 0), or a polygon (poly, whose cx.. are unused).
struct StripShape {
  short cx, cy, rx, ry;
  short round = 0;
  const short (*poly)[2] = nullptr;
  int n = 0;
  // A little larger than the button: the light background joined to its outside goes too.
  bool loose = false;
};
struct StripDot {
  short x, y;
  uint32_t rgb;
};
struct StripScreen {
  const char* name;
  const StripPiece* pieces;
  int count;
  const StripDot* dots;
  int dotCount;
  // A field menu (the X menu), not a battle: its pieces go in one column at the top screen's right edge, top down in
  // row order, each at the same scale (FullDex's "Menus: Laid out"), and the game isn't in a battle while it's up.
  bool menu = false;
  // A battle menu cut to shape (the owner's pick, 2026-12-23): each button cut along its own edge (strip_mask)
  // instead of as a box.
  const StripShape* shapes = nullptr;
  int shapeCount = 0;
  // Its buttons stay where the touch screen has them, in one cluster at the top screen's bottom right (not in rows).
  bool cluster = false;
};
// How a game's touch-screen pages (the party, the bag, the Pokedex...) are told apart: by the bar along the touch
// screen's foot, light grey in X / Y, dark teal in Omega Ruby / Alpha Sapphire (strip_page).
enum StripPages { PAGES_NONE, PAGES_GREY_BAR, PAGES_TEAL_BAR };
struct StripGame {
  const StripScreen* screens;
  int count;
  int pages = PAGES_NONE;
};

// ---- Omega Ruby / Alpha Sapphire (measured on Alpha Sapphire, 2026-12-13) ----
namespace strip_oras {
// The command menu: FIGHT's red burst, BAG, RUN and POKEMON, in one row.
inline constexpr StripPiece COMMAND[] = {
    {56, 24, 208, 156, 0, 160, 100},
    {0, 184, 90, 56, 0, -1, -1, true},
    {116, 202, 88, 38, 0},
    {234, 180, 86, 60, 0, -1, -1, true},
};
// FIGHT's burst, a little larger than it is, on plain grey; BAG's case, RUN's tab and POKEMON's disc along their dark
// rims, since the coloured bricks and the black bar behind them don't tell themselves apart from the buttons.
inline constexpr short BAG[][2] = {{0, 188},  {10, 190}, {13, 181}, {17, 178}, {58, 186}, {63, 190},
                                   {62, 201}, {86, 206}, {91, 210}, {93, 215}, {89, 240}, {0, 240}};
inline constexpr short RUN[][2] = {{113, 214}, {115, 209}, {124, 201}, {183, 201}, {186, 203}, {192, 214},
                                   {205, 219}, {207, 223}, {207, 233}, {205, 240}, {153, 240}, {118, 229}};
inline constexpr StripShape COMMAND_SHAPES[] = {
    {160, 104, 112, 82, 0, nullptr, 0, true}, {0, 0, 0, 0, 0, BAG, 12}, {0, 0, 0, 0, 0, RUN, 12}, {289, 234, 56, 57}};
// On the buttons alone: the background behind them can change (X / Y's BATTLE BG option does).
inline constexpr StripDot COMMAND_DOTS[] = {{314, 210, 0x81D483}, {24, 212, 0xEEC460}, {206, 144, 0xF03500},
                                           {90, 116, 0xED0000},  {138, 216, 0x59B5E6}};
// Picking a move: two moves and MEGA EVOLUTION above, two moves and the back arrow below (Mega on or off).
inline constexpr StripPiece MOVES[] = {
    {0, 44, 155, 54, 0},   {165, 44, 155, 54, 0},  {100, 162, 120, 78, 0},
    {0, 104, 155, 54, 1},  {165, 104, 155, 54, 1}, {258, 198, 62, 42, 1},
};
inline constexpr short MOVE_1[][2] = {{0, 45}, {83, 45}, {88, 48}, {148, 48}, {155, 98}, {50, 98}, {45, 95}, {0, 95}};
inline constexpr short MOVE_2[][2] = {{320, 45}, {239, 45}, {234, 48}, {172, 48}, {165, 98}, {270, 98}, {275, 95}, {320, 95}};
inline constexpr short MOVE_3[][2] = {{0, 105}, {83, 105}, {88, 108}, {148, 108}, {155, 158}, {50, 158}, {45, 155}, {0, 155}};
inline constexpr short MOVE_4[][2] = {{320, 105}, {239, 105}, {234, 108}, {172, 108}, {165, 158}, {270, 158}, {275, 155}, {320, 155}};
inline constexpr short BACK[][2] = {{258, 240}, {258, 214}, {264, 214}, {264, 206}, {272, 206}, {272, 200}, {320, 200}, {320, 240}};
inline constexpr StripShape MOVES_SHAPES[] = {{0, 0, 0, 0, 0, MOVE_1, 8}, {0, 0, 0, 0, 0, MOVE_2, 8}, {160, 226, 59, 59},
                                              {0, 0, 0, 0, 0, MOVE_3, 8}, {0, 0, 0, 0, 0, MOVE_4, 8}, {0, 0, 0, 0, 0, BACK, 8}};
inline constexpr StripDot MOVES_DOTS[] = {{156, 26, 0x9D9494}, {12, 228, 0xBBA652}, {310, 192, 0x3AB65B},
                                         {208, 104, 0xE90A02}, {238, 234, 0x54A976}, {156, 142, 0xF8600D},
                                         {80, 212, 0xA98754},  {92, 44, 0xBEB3B3}};
inline constexpr StripDot MEGA_DOTS[] = {{46, 22, 0x676767},  {314, 194, 0x286C3A}, {4, 234, 0x8F8530},
                                        {266, 22, 0x6A6A6A}, {156, 124, 0x900D09}, {64, 164, 0x636863},
                                        {4, 100, 0x8E8E8E},  {240, 232, 0x2C7242}};
// The X menu (measured on Alpha Sapphire, 2026-12-23): as X / Y's, two columns of three and the close button, on a
// pale grey with dark grey bands above and below.
inline constexpr StripPiece XMENU[] = {
    {4, 40, 152, 40, 0},   {164, 40, 152, 40, 1},  {4, 100, 152, 40, 2}, {164, 100, 152, 40, 3},
    {4, 160, 152, 40, 4},  {164, 160, 152, 40, 5}, {286, 214, 34, 26, 6, 303, 226},
};
inline constexpr StripDot XMENU_DOTS[] = {{80, 88, 0xECECF0},   {240, 88, 0xEBECF2},  {80, 148, 0xDCDCE7},
                                         {240, 148, 0xDCDCE7},  {160, 120, 0xE3E3EE}, {160, 180, 0xD5D4E8},
                                         {303, 226, 0xEBF2FF},  {160, 10, 0x5C5C5C}};
inline constexpr StripScreen SCREENS[] = {
    {"COMMAND", COMMAND, 4, COMMAND_DOTS, 5, false, COMMAND_SHAPES, 4, true},
    {"MOVES", MOVES, 6, MOVES_DOTS, 8, false, MOVES_SHAPES, 6},
    {"MOVES", MOVES, 6, MEGA_DOTS, 8, false, MOVES_SHAPES, 6},
    {"X MENU", XMENU, 7, XMENU_DOTS, 8, true},
};
inline constexpr StripGame GAME = {SCREENS, 4, PAGES_TEAL_BAR};
}  // namespace strip_oras

// ---- X / Y (measured on X, 2026-12-13) ----
namespace strip_xy {
// The command menu: FIGHT's red oval, BAG, RUN and POKEMON, in one row.
inline constexpr StripPiece COMMAND[] = {
    {48, 30, 224, 140, 0, 160, 100},
    {0, 178, 88, 62, 0, 42, 212, true},
    {112, 190, 96, 50, 0, 160, 218},
    {232, 178, 88, 62, 0, 278, 212, true},
};
// FIGHT's oval and the three discs below it, along their dark rims: the background behind them is light grey in one
// BATTLE BG option and dark in another (CARBON), so neither the cut nor the dots look at it.
inline constexpr StripShape COMMAND_SHAPES[] = {{160, 104, 113, 69}, {28, 228, 60, 49}, {160, 239, 48, 48}, {292, 228, 60, 49}};
inline constexpr StripDot COMMAND_DOTS[] = {{234, 232, 0x2DAC28}, {212, 58, 0xF54645}, {112, 150, 0xFA3F2E},
                                           {264, 118, 0xC33025}, {84, 234, 0xF2A605}, {160, 204, 0x1FCCEF},
                                           {118, 54, 0xF84A49}};
// Picking a move: two moves above, two moves and the back arrow below. (No MEGA EVOLUTION yet: not measured.)
inline constexpr StripPiece MOVES[] = {
    {0, 42, 157, 56, 0},  {162, 42, 158, 56, 0},
    {0, 102, 157, 56, 1}, {162, 102, 158, 56, 1}, {255, 195, 65, 45, 1, 290, 218},
};
// The moves run off the touch screen's sides, round at their inner ends; back is a disc.
inline constexpr StripShape MOVES_SHAPES[] = {{48, 70, 109, 28, 28}, {271, 70, 109, 28, 28}, {48, 130, 109, 28, 28},
                                              {271, 130, 109, 28, 28}, {300, 240, 45, 45}};
inline constexpr StripDot MOVES_DOTS[] = {{160, 78, 0xBF7070},  {4, 234, 0xC09960},  {314, 188, 0x769676},
                                         {182, 232, 0x698EB2}, {92, 160, 0x877777}, {216, 164, 0x847575},
                                         {256, 218, 0x79AB7D}, {100, 234, 0x67716E}};
// The X menu (measured on X, 2026-12-23; Y's has another colour round it, so only its grey and the close button's
// white are looked at): POKEMON, POKEDEX, BAG, the trainer, SAVE and OPTIONS in two columns of three, the close
// button at the bottom right. Each pill is cut with the game's red cursor round it, so the column shows the cursor.
inline constexpr StripPiece XMENU[] = {
    {2, 40, 156, 40, 0},   {162, 40, 156, 40, 1},  {2, 100, 156, 40, 2}, {162, 100, 156, 40, 3},
    {2, 160, 156, 40, 4},  {162, 160, 156, 40, 5}, {284, 214, 36, 26, 6, 297, 225},
};
inline constexpr StripDot XMENU_DOTS[] = {{80, 88, 0xCFCCC4},   {240, 88, 0xD1CBC4},  {80, 148, 0xCCC6BF},
                                         {240, 148, 0xCCC6BF},  {160, 120, 0xD2CACF}, {160, 60, 0xD4D1C6},
                                         {160, 180, 0xCDCDC4},  {297, 225, 0xEBF7FF}};
inline constexpr StripScreen SCREENS[] = {
    {"COMMAND", COMMAND, 4, COMMAND_DOTS, 7, false, COMMAND_SHAPES, 4, true},
    {"MOVES", MOVES, 5, MOVES_DOTS, 8, false, MOVES_SHAPES, 5},
    {"X MENU", XMENU, 7, XMENU_DOTS, 8, true},
};
inline constexpr StripGame GAME = {SCREENS, 3, PAGES_GREY_BAR};
}  // namespace strip_xy

// The strip's game by the cart's title id (low 32 bits); nullptr where none is mapped yet.
inline const StripGame* strip_game(uint64_t titleId) {
  switch (uint32_t(titleId)) {
    case 0x0011C400:  // Omega Ruby
    case 0x0011C500:  // Alpha Sapphire
    case 0x0FF5C400:  // Rising Ruby (built on Omega Ruby)
    case 0x0FF5C500:  // Sinking Sapphire (built on Alpha Sapphire)
      return &strip_oras::GAME;
    case 0x00055D00:  // X
    case 0x00055E00:  // Y
    case 0x0E4C3100:  // X Legacy
    case 0x0E4C3200:  // Y Legacy
      return &strip_xy::GAME;
    default: return nullptr;
  }
}

constexpr int STRIP_TOLERANCE = 24;  // per channel
// The touch screen (ARGB, w x h, the screen's own 320 x 240 or a whole multiple) against each screen's dots: the
// first screen whose every dot matches, or -1.
inline int strip_detect(const StripGame* game, const uint32_t* px, int w, int h) {
  if (!game || !px || w < LAYOUT_TOUCH_W || h < LAYOUT_TOUCH_H) return -1;
  const int sx = w / LAYOUT_TOUCH_W, sy = h / LAYOUT_TOUCH_H;
  for (int s = 0; s < game->count; s++) {
    const StripScreen& sc = game->screens[s];
    bool all = sc.dotCount > 0;
    for (int i = 0; all && i < sc.dotCount; i++) {
      const StripDot& d = sc.dots[i];
      const uint32_t p = px[size_t(d.y * sy) * w + size_t(d.x * sx)];
      for (int c = 0; c < 24 && all; c += 8)
        if (std::abs(int(p >> c & 255) - int(d.rgb >> c & 255)) > STRIP_TOLERANCE) all = false;
    }
    if (all) return s;
  }
  return -1;
}

// Screen s is one of the game's battle menus (not its X menu).
inline bool strip_battle(const StripGame* game, int s) { return game && s >= 0 && s < game->count && !game->screens[s].menu; }

// A touch-screen page (the party, the bag, the summary, the Pokedex, the map, the trainer card, the save question),
// by the bar along its foot at twelve points across it. X / Y: light grey, lit or dimmed under a question ("Do what
// with..."), on three or more points, the last of them at its right end; a true grey (the CONTINUE screen's floor and
// the title's art, dimmed as it fades, are warm ones). Omega Ruby / Alpha Sapphire: dark teal on
// three or more, or, under a question, a pale grey-green on four or more. The field's own touch screen (PSS, Amie,
// Super Training, AreaNav, DexNav, PlayNav), the X menu and every battle screen have neither (checked on the
// touch-screen catalogue's 42 X and 29 Alpha Sapphire screens).
constexpr int STRIP_GREY = 5;  // a page's grey: its channels no further apart
inline bool strip_page(const StripGame* game, const uint32_t* px, int w, int h) {
  if (!game || game->pages == PAGES_NONE || !px || w < LAYOUT_TOUCH_W || h < LAYOUT_TOUCH_H) return false;
  const int sx = w / LAYOUT_TOUCH_W, sy = h / LAYOUT_TOUCH_H, y = 238;
  static constexpr int XS[] = {4, 30, 60, 90, 120, 150, 180, 210, 240, 270, 300, 316};
  auto at = [&](int x, int& r, int& g, int& b) {
    const uint32_t p = px[size_t(y * sy) * w + size_t(x * sx)];
    r = int(p >> 16 & 255), g = int(p >> 8 & 255), b = int(p & 255);
  };
  int r, g, b;
  if (game->pages == PAGES_TEAL_BAR) {
    int teal = 0, pale = 0;
    for (int x : XS) {
      at(x, r, g, b);
      teal += r >= 0x10 && r <= 0x30 && g >= 0x3C && g <= 0x5A && b >= 0x30 && b <= 0x50 && g - r >= 24;
      pale += r >= 150 && r <= 185 && g - r >= 5 && g - r <= 25 && b - r >= 0 && b - r <= 20;
    }
    return teal >= 3 || pale >= 4;
  }
  auto grey = [&](int x, int lo, int hi) {
    at(x, r, g, b);
    return r >= lo && r <= hi && std::abs(r - g) <= STRIP_GREY && std::abs(r - b) <= STRIP_GREY;
  };
  const bool lit = grey(316, 180, 245), dim = !lit && grey(316, 70, 95);
  if (!lit && !dim) return false;
  int n = 0;
  for (int x : XS) n += grey(x, lit ? 150 : 60, lit ? 245 : 100);
  return n >= 3;
}

// A cut-to-shape menu's cluster: its share of the top screen's width, and of its height at most.
constexpr float STRIP_CLUSTER_W = 0.30f, STRIP_CLUSTER_H = 0.45f;

// The touch-screen rows a cut-to-shape screen shows: from its highest button to the foot.
inline int strip_cluster_top(const StripScreen& sc) {
  int y0 = LAYOUT_TOUCH_H;
  for (int i = 0; i < sc.count; i++) y0 = std::min(y0, int(sc.pieces[i].y));
  return y0;
}

// A touch-screen pixel's middle inside a button's outline.
inline bool strip_inside(const StripShape& e, int px, int py) {
  const double x = px + 0.5, y = py + 0.5;
  if (e.poly) {
    bool in = false;
    for (int i = 0, j = e.n - 1; i < e.n; j = i++) {
      const double xi = e.poly[i][0], yi = e.poly[i][1], xj = e.poly[j][0], yj = e.poly[j][1];
      if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in;
    }
    return in;
  }
  if (e.round > 0) {
    const double dx = std::abs(x - e.cx) - (e.rx - e.round), dy = std::abs(y - e.cy) - (e.ry - e.round);
    if (dx <= 0 || dy <= 0) return dx <= e.round && dy <= e.round;
    return dx * dx + dy * dy <= double(e.round) * e.round;
  }
  const double dx = (x - e.cx) / e.rx, dy = (y - e.cy) / e.ry;
  return dx * dx + dy * dy <= 1;
}

// The cut for a cut-to-shape screen, at the touch screen's own 320 x 240 (alpha by pixel, 0 or 255): inside one of its
// shapes and, where one is loose, not the background: every light, grey-white pixel that joins up with the outside
// of the shapes. The buttons' dark rims stop it, so the spikes of ORAS's FIGHT come out clean.
inline bool strip_mask(const StripScreen& sc, const uint32_t* px, int w, int h, std::vector<unsigned char>& out) {
  constexpr int W = LAYOUT_TOUCH_W, H = LAYOUT_TOUCH_H;
  out.assign(size_t(W) * H, 0);
  if (!sc.shapeCount || !px || w < W || h < H) return false;
  const int sx = w / W, sy = h / H;
  std::vector<unsigned char> in(size_t(W) * H, 0), bg(size_t(W) * H, 0), seen(size_t(W) * H, 0);
  std::vector<int> q;
  bool loose = false;
  for (int k = 0; k < sc.shapeCount; k++) loose |= sc.shapes[k].loose;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      const size_t i = size_t(y) * W + x;
      bool exact = false;  // in a button's own outline: kept whatever its colour
      for (int k = 0; k < sc.shapeCount && !exact; k++)
        if (strip_inside(sc.shapes[k], x, y)) exact = !sc.shapes[k].loose, in[i] = exact ? 2 : 1;
      if (exact || !loose) continue;
      const uint32_t p = px[size_t(y * sy) * w + size_t(x * sx)];
      const int r = int(p >> 16 & 255), g = int(p >> 8 & 255), b = int(p & 255);
      const int mx = std::max({r, g, b}), mn = std::min({r, g, b});
      bg[i] = mx - mn <= 60 && (299 * r + 587 * g + 114 * b) / 1000 >= 90;
      if (!in[i] && bg[i]) seen[i] = 1, q.push_back(int(i));
    }
  auto spread = [&](unsigned char as, const std::vector<unsigned char>& through) {
    for (size_t n = 0; n < q.size(); n++) {
      const int x = q[n] % W, y = q[n] / W;
      static constexpr int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      for (auto& d : D) {
        const int xx = x + d[0], yy = y + d[1];
        if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
        const size_t k = size_t(yy) * W + xx;
        if (seen[k] || !through[k]) continue;
        seen[k] = as, q.push_back(int(k));
      }
    }
  };
  spread(1, bg);
  // What joins up with a loose button's middle is the button; stray specks of the background round it aren't.
  q.clear();
  for (int k = 0; k < sc.shapeCount; k++) {
    const size_t i = size_t(sc.shapes[k].cy) * W + sc.shapes[k].cx;
    if (sc.shapes[k].loose && !seen[i]) seen[i] = 2, q.push_back(int(i));
  }
  spread(2, in);
  for (size_t i = 0; i < out.size(); i++) out[i] = in[i] == 2 || (in[i] && seen[i] == 2) ? 255 : 0;
  return true;
}

// A menu's column: its share of the top screen's height at most, and of its width.
constexpr float STRIP_MENU_H = 0.85f, STRIP_MENU_W = 0.34f;

// The band's share of the top screen's height at most, its margins and the gap between pieces (top-screen pixels),
// and the share of the top screen's width on its left that the strip keeps clear: the player's HP box.
constexpr int STRIP_MAX_H = 64, STRIP_MARGIN = 4, STRIP_GAP = 4;
constexpr float STRIP_CLEAR_LEFT = 0.34f;

struct StripLayout {
  int screen = -1;
  DsBox band;                     // the strip's area (empty: no strip)
  std::vector<DsBox> placed;      // by piece, in window pixels
  bool shown() const { return screen >= 0 && band.shown(); }
};

// The strip for screen s of game over a top screen at top in an ow wide window: every piece the same height (its
// shape kept), each row centred in the room between the player's HP box and the top screen's right edge, rows
// stacked up from the top screen's foot.
inline StripLayout strip_place(const StripGame* game, int s, const DsBox& top, int ow) {
  StripLayout out;
  if (!game || s < 0 || s >= game->count || !top.shown() || ow <= 0) return out;
  const StripScreen& sc = game->screens[s];
  const double u = double(top.h) / LAYOUT_TOP_H;
  auto px = [&](int n) { return std::max(1, int(std::lround(n * u))); };
  const int margin = px(STRIP_MARGIN), gap = px(STRIP_GAP), maxH = px(STRIP_MAX_H);
  if (sc.menu) {
    // One column at the right edge, centred on the top screen's height: every piece at one scale, centred in it.
    int rows = 0, sumH = 0, maxW = 0;
    for (int i = 0; i < sc.count; i++) rows = std::max(rows, sc.pieces[i].row + 1);
    std::vector<int> rowH(size_t(rows), 0), rowW(size_t(rows), 0);
    for (int i = 0; i < sc.count; i++) {
      const StripPiece& p = sc.pieces[i];
      rowH[size_t(p.row)] = std::max(rowH[size_t(p.row)], int(p.h)), rowW[size_t(p.row)] += p.w;
    }
    for (int r = 0; r < rows; r++) sumH += rowH[size_t(r)], maxW = std::max(maxW, rowW[size_t(r)]);
    if (rows <= 0 || sumH <= 0 || maxW <= 0) return out;
    const int right = std::min(ow, top.x + top.w) - margin;
    const double k = std::min((top.h * STRIP_MENU_H - (rows - 1) * gap) / sumH, top.w * STRIP_MENU_W / maxW);
    if (k * rowH[0] < 12) return out;
    int colW = 0, colH = (rows - 1) * gap;
    for (int r = 0; r < rows; r++) colW = std::max(colW, int(std::lround(rowW[size_t(r)] * k))), colH += int(std::lround(rowH[size_t(r)] * k));
    out.band = {right - colW, top.y + (top.h - colH) / 2, colW, colH};
    out.screen = s;
    out.placed.resize(size_t(sc.count));
    int y = out.band.y;
    for (int r = 0; r < rows; r++) {
      const int rw = int(std::lround(rowW[size_t(r)] * k));
      int x = out.band.x + (colW - rw) / 2;
      for (int i = 0; i < sc.count; i++) {
        if (sc.pieces[i].row != r) continue;
        const int w = int(std::lround(sc.pieces[i].w * k)), h = int(std::lround(sc.pieces[i].h * k));
        out.placed[size_t(i)] = {x, y, w, h};
        x += w;
      }
      y += int(std::lround(rowH[size_t(r)] * k)) + gap;
    }
    return out;
  }
  if (sc.cluster) {
    // One cluster at the bottom right, the buttons where the touch screen has them, at one scale.
    const int y0 = strip_cluster_top(sc), rh = LAYOUT_TOUCH_H - y0;
    const double k = std::min(top.w * STRIP_CLUSTER_W / LAYOUT_TOUCH_W, top.h * STRIP_CLUSTER_H / rh);
    const int cw = int(std::lround(LAYOUT_TOUCH_W * k)), ch = int(std::lround(rh * k));
    if (ch < 24 || rh <= 0) return out;
    const int edge = px(8), right = std::min(ow, top.x + top.w) - edge;
    out.band = {right - cw, top.y + top.h - edge - ch, cw, ch};
    out.screen = s;
    out.placed.resize(size_t(sc.count));
    for (int i = 0; i < sc.count; i++) {
      const StripPiece& p = sc.pieces[i];
      const int x0 = int(std::lround(p.x * k)), y = int(std::lround((p.y - y0) * k));
      out.placed[size_t(i)] = {out.band.x + x0, out.band.y + y, int(std::lround((p.x + p.w) * k)) - x0,
                               int(std::lround((p.y + p.h - y0) * k)) - y};
    }
    return out;
  }
  const int left = top.x + int(top.w * STRIP_CLEAR_LEFT), right = std::min(ow, top.x + top.w);
  const int room = right - left - 2 * margin;
  int rows = 0;
  for (int i = 0; i < sc.count; i++) rows = std::max(rows, sc.pieces[i].row + 1);
  if (rows <= 0 || room <= 0) return out;
  // The height every row can take: the widest row fits the room, and all rows fit maxH.
  double h = double(maxH - 2 * margin - (rows - 1) * gap) / rows;
  for (int r = 0; r < rows; r++) {
    double perH = 0;
    int n = 0;
    for (int i = 0; i < sc.count; i++)
      if (sc.pieces[i].row == r) perH += double(sc.pieces[i].w) / sc.pieces[i].h, n++;
    if (n > 0) h = std::min(h, double(room - (n - 1) * gap) / perH);
  }
  const int ih = int(h);
  if (ih < 12) return out;
  const int bandH = rows * ih + (rows - 1) * gap + 2 * margin;
  const int foot = top.y + top.h;
  out.band = {left, foot - bandH, right - left, bandH};
  out.screen = s;
  out.placed.resize(size_t(sc.count));
  for (int r = 0; r < rows; r++) {
    int total = 0, n = 0;
    for (int i = 0; i < sc.count; i++)
      if (sc.pieces[i].row == r) total += int(std::lround(double(sc.pieces[i].w) / sc.pieces[i].h * ih)), n++;
    total += std::max(0, n - 1) * gap;
    int x = left + margin + (room - total) / 2;
    const int y = out.band.y + margin + r * (ih + gap);
    for (int i = 0; i < sc.count; i++) {
      if (sc.pieces[i].row != r) continue;
      const int w = int(std::lround(double(sc.pieces[i].w) / sc.pieces[i].h * ih));
      out.placed[size_t(i)] = {x, y, w, ih};
      x += w + gap;
    }
  }
  return out;
}

// A window point on the strip: the touch-screen point to press (the piece's middle, or its own tap point).
// opens: the piece's answer is a touch-screen page (strip_tap's caller floats the touch screen in).
inline bool strip_tap(const StripGame* game, const StripLayout& l, int px, int py, int& tx, int& ty,
                      bool* opens = nullptr) {
  if (!game || !l.shown()) return false;
  const StripScreen& sc = game->screens[l.screen];
  for (int i = 0; i < sc.count && size_t(i) < l.placed.size(); i++) {
    if (!l.placed[size_t(i)].contains(px, py)) continue;
    const StripPiece& p = sc.pieces[i];
    tx = p.tapX >= 0 ? p.tapX : p.x + p.w / 2;
    ty = p.tapY >= 0 ? p.tapY : p.y + p.h / 2;
    if (opens) *opens = p.opensTouch;
    return true;
  }
  return false;
}

}  // namespace n3ds

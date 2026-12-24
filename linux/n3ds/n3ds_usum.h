// GPL-3.0. ONE SCREEN's battle buttons for Ultra Sun and Ultra Moon, ported from FullDex's Ultra Sun / Ultra Moon
// add-on (tools/pc/usum-addon/usumfix.c, github.com/mamesj/fulldex, GPL-3.0, by mamesj): see docs/CREDITS.md.
//
// FullDex reads a copy of the touch screen each frame, tells the battle's screens apart by a few of its pixels
// (read_scene), and redraws the buttons as pieces cut out of it along their own outlines, at the bottom right of the
// top screen: FIGHT beside POKEMON over BAG, RUN under them (the back button on a second Pokemon's turn), the quick
// ball by RUN, the weather tab above, the arena's info buttons in a column on the left; the moves stacked at the
// bottom right with the Z-Power / Mega Evolution button beside them; the four target plates in a 2 x 2 grid; the
// yes/no bars; a move's details on their own. A press on a piece presses the same spot on the touch screen.
//
// The detection points, colour tests and outlines below are FullDex's, as measured on the English game; the layout
// follows its "pieces of the bottom screen" look (lay_commands_old and friends). Its own drawn panels, lettering and
// X menu are not ported yet. Pure (no SDL), so test_usum.cpp checks it.
#pragma once
#include "n3ds_layout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace n3ds {
namespace usum {

inline bool is_usum(uint64_t titleId) {
  const uint32_t lo = uint32_t(titleId);
  return lo == 0x001B5000 || lo == 0x001B5100 || lo == 0x0FF5B100;  // Ultra Sun, Ultra Moon, Prismatic Moon (on Ultra Moon)
}
// Sun and Moon: the same battle screens in the same places with other art, and an X menu of their own. Measured on the
// English Sun; the readers take sm for them.
inline bool is_sm(uint64_t titleId) {
  const uint32_t lo = uint32_t(titleId);
  return lo == 0x00164800 || lo == 0x00175E00;
}

// ---- the touch screen, as read: 320 x 240 or a whole multiple, ARGB (0x00RRGGBB)
struct Frame {
  const uint32_t* px = nullptr;
  int w = 0, h = 0, sx = 1, sy = 1;
  bool ok() const { return px && w >= LAYOUT_TOUCH_W && h >= LAYOUT_TOUCH_H; }
  void at(int x, int y, int& r, int& g, int& b) const {
    const uint32_t p = px[size_t(y * sy) * w + size_t(x * sx)];
    r = int(p >> 16 & 255), g = int(p >> 8 & 255), b = int(p & 255);
  }
};
inline Frame frame_of(const uint32_t* px, int w, int h) {
  Frame f;
  f.px = px, f.w = w, f.h = h;
  if (f.ok()) f.sx = w / LAYOUT_TOUCH_W, f.sy = h / LAYOUT_TOUCH_H;
  return f;
}

struct Pt {
  short x, y;
  unsigned char r, g, b;
};
// (usumfix.c PT_*)
inline constexpr Pt PT_ARENA[] = {{37, 1, 8, 109, 149},    {33, 9, 49, 193, 221},  {25, 2, 34, 190, 222},
                                  {38, 13, 16, 157, 197},  {286, 9, 49, 193, 221}, {280, 0, 8, 106, 149},
                                  {293, 3, 65, 205, 230},  {281, 23, 126, 219, 255}};
inline constexpr Pt PT_ARENA_DIM[] = {{38, 0, 2, 31, 44},   {4, 10, 29, 46, 75}, {12, 2, 32, 45, 72},
                                      {12, 10, 30, 47, 71}, {289, 3, 2, 33, 44}, {280, 3, 2, 32, 46},
                                      {296, 3, 63, 75, 75}, {317, 20, 75, 74, 75}};
// Sun's own, at the same points.
inline constexpr Pt PT_ARENA_SM[] = {{37, 1, 111, 145, 163},  {33, 9, 41, 166, 255},   {25, 2, 41, 199, 214},
                                     {38, 13, 109, 144, 163}, {286, 9, 148, 189, 251}, {280, 0, 180, 227, 252},
                                     {293, 3, 150, 189, 252}, {281, 23, 170, 224, 252}};
inline constexpr Pt PT_ARENA_DIM_SM[] = {{38, 0, 2, 31, 44},   {4, 10, 29, 46, 75},  {12, 2, 32, 45, 72},
                                         {12, 10, 30, 47, 71}, {289, 3, 44, 56, 74}, {280, 3, 44, 56, 74},
                                         {296, 3, 63, 75, 75}, {317, 20, 75, 74, 75}};
inline constexpr Pt PT_WAIT[] = {{59, 0, 160, 168, 250},   {53, 1, 163, 154, 253},   {275, 1, 158, 158, 255},
                                 {260, 2, 173, 189, 255},  {56, 238, 134, 150, 241}, {50, 238, 124, 132, 239},
                                 {277, 239, 123, 164, 247}, {268, 239, 140, 165, 255}, {131, 135, 222, 246, 197},
                                 {186, 101, 231, 239, 222}};
inline constexpr Pt PT_RUN[] = {{128, 221, 79, 236, 236}, {194, 212, 72, 236, 236}, {133, 221, 71, 233, 236},
                                {125, 224, 71, 232, 230}, {137, 223, 71, 232, 230}, {121, 222, 79, 236, 229},
                                {198, 213, 79, 242, 229}, {130, 225, 71, 229, 230}};
inline constexpr Pt PT_BACK[] = {{11, 222, 255, 255, 255}, {4, 221, 107, 190, 255},  {17, 222, 189, 227, 255},
                                 {23, 222, 107, 190, 255}, {32, 221, 254, 247, 240}, {35, 230, 255, 255, 255},
                                 {15, 231, 231, 247, 255}, {0, 231, 74, 182, 255}};
inline constexpr Pt PT_ICIRC[] = {{159, 77, 34, 153, 255}, {147, 82, 85, 187, 255}, {153, 82, 85, 187, 255},
                                  {161, 83, 85, 187, 255}};
inline constexpr Pt PT_HEX[4][5] = {
    {{68, 42, 255, 255, 255}, {74, 42, 255, 255, 255}, {106, 43, 255, 255, 255}, {46, 42, 255, 255, 255}, {84, 43, 255, 255, 255}},
    {{233, 42, 255, 255, 255}, {239, 42, 255, 255, 255}, {252, 43, 255, 255, 255}, {218, 43, 255, 255, 255}, {246, 42, 255, 255, 255}},
    {{84, 128, 25, 127, 93}, {124, 128, 25, 127, 93}, {118, 128, 25, 127, 93}, {76, 128, 25, 127, 93}, {99, 128, 25, 127, 93}},
    {{274, 130, 13, 115, 81}, {268, 130, 13, 115, 81}, {209, 130, 15, 117, 83}, {186, 130, 15, 117, 83}, {180, 130, 15, 114, 81}}};
inline constexpr Pt PT_YESNO[] = {{230, 98, 0, 76, 164},   {257, 98, 0, 76, 164},   {302, 82, 0, 255, 162},
                                  {212, 98, 0, 76, 164},   {218, 98, 0, 76, 164},   {74, 165, 120, 232, 255},
                                  {182, 165, 120, 232, 255}, {165, 165, 120, 232, 255}, {80, 165, 120, 232, 255},
                                  {148, 165, 120, 232, 255}};
// A move's details: white on its labels (usum_masks.h MI_PT, MZ_PT for a Z-move's).
inline constexpr short MI_PT[16][2] = {{210, 65}, {185, 64}, {189, 65}, {209, 69}, {199, 91},  {192, 90},
                                       {180, 88}, {197, 87}, {221, 105}, {170, 102}, {197, 107}, {206, 107},
                                       {23, 88},  {28, 88},  {26, 83},  {21, 82}};
inline constexpr short MZ_PT[16][2] = {{35, 73},  {31, 73},  {27, 73},  {37, 75},  {24, 75},  {43, 78},
                                       {51, 68},  {54, 71},  {192, 69}, {165, 69}, {160, 70}, {186, 68},
                                       {232, 171}, {236, 171}, {240, 171}, {244, 171}};
// FIGHT's lettering: points on its dark plate and on its light letters (usum_masks.h MASKS[M_FIGHT]).
inline constexpr short FIGHT_PLATE[10][2] = {{267, 114}, {277, 116}, {267, 117}, {255, 118}, {296, 118},
                                             {276, 119}, {260, 120}, {283, 121}, {282, 123}, {265, 127}};
inline constexpr short FIGHT_FILL[10][2] = {{286, 113}, {304, 114}, {282, 115}, {309, 116}, {250, 119},
                                            {249, 121}, {248, 122}, {281, 123}, {284, 126}, {296, 129}};

inline float pts_frac(const Frame& f, const Pt* p, int n, int dx, int dy, int tol) {
  int ok = 0;
  for (int i = 0; i < n; i++) {
    const int x = p[i].x + dx, y = p[i].y + dy;
    if (x < 0 || y < 0 || x >= LAYOUT_TOUCH_W || y >= LAYOUT_TOUCH_H) continue;
    int r, g, b;
    f.at(x, y, r, g, b);
    if (std::abs(r - p[i].r) <= tol && std::abs(g - p[i].g) <= tol && std::abs(b - p[i].b) <= tol) ok++;
  }
  return n ? float(ok) / n : 0;
}
enum Kind { C_FIGHT, C_FIGHT2, C_GOLD, C_BAG, C_BRIGHT, C_RED, C_RUN, C_TABBLUE, C_PURPLE, C_ORANGE, C_ORANGE2, C_BAG_SM };
inline bool px_is(int kind, int R, int G, int B) {
  switch (kind) {
    case C_FIGHT: return R > 150 && G < R - 60;
    case C_FIGHT2: return R > 150 && G < R - 40;
    case C_GOLD: return R > 200 && G > 160 && B < 120;
    // Ultra Sun and Ultra Moon's BAG, orange; with the cursor on it, it pulses up to a pale yellow (green and blue
    // both rise). Green stays well above blue, which no white, teal or green in that place has.
    case C_BAG: return R > 220 && G > 120 && B < 160 && G > B + 60;
    case C_BAG_SM: return R > 150 && G > 120 && B < 90 && R >= G - 10;  // olive yellow
    case C_ORANGE: return R > 230 && G > 120 && G < 190 && B < 90;
    case C_ORANGE2: return R > 220 && G > 60 && G < 160 && B < 100;
    case C_BRIGHT: return R + G + B > 450;
    case C_RED: return R > 190 && G < 90 && B < 90;
    case C_RUN: return B > 180 && R < 130 && B > G;
    case C_TABBLUE: return B > 150 && R < 60 && G < 150;
    case C_PURPLE: return R > 110 && B > 140 && G < 100 && R > G + 40;
  }
  return false;
}
inline float region_frac(const Frame& f, int x0, int y0, int x1, int y1, int kind) {
  int n = 0, ok = 0;
  for (int y = y0; y < y1; y += 2)
    for (int x = x0; x < x1; x += 2) {
      int r, g, b;
      f.at(x, y, r, g, b);
      n++, ok += px_is(kind, r, g, b);
    }
  return n ? float(ok) / n : 0;
}
inline bool red_in(const Frame& f, int x0, int y0, int x1, int y1) {
  int n = 0;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++)
      if (x >= 0 && y >= 0 && x < LAYOUT_TOUCH_W && y < LAYOUT_TOUCH_H) {
        int r, g, b;
        f.at(x, y, r, g, b);
        n += px_is(C_RED, r, g, b);
      }
  return n >= 8;
}

// ---- outlines on the touch screen (usumfix.c POLY_*)
struct Poly {
  int n = 0;
  float p[10][2] = {};
};
inline Poly poly(std::initializer_list<std::pair<float, float>> pts) {
  Poly q;
  for (auto& v : pts)
    if (q.n < 10) q.p[q.n][0] = v.first, q.p[q.n][1] = v.second, q.n++;
  return q;
}
inline const Poly POLY_MON = poly({{-1, 84}, {68, 84}, {81, 120}, {68, 156}, {-1, 156}});
inline const Poly POLY_FIGHT = poly({{321, 84}, {251, 84}, {239, 120}, {251, 156}, {321, 156}});
inline const Poly POLY_RUN = poly({{85, 241}, {105, 197}, {215, 197}, {235, 241}});
inline const Poly POLY_MON_W = poly({{-1, 62}, {56, 62}, {66, 72}, {77, 114}, {-1, 114}});
inline const Poly POLY_BAG_W = poly({{-1, 128}, {79, 128}, {71, 166}, {59, 179}, {-1, 212}});
inline const Poly POLY_FIGHT_T = poly({{321, 60}, {263, 60}, {256, 66}, {242, 120}, {256, 172}, {278, 190}, {321, 190}});
// Sun and Moon's: the three plates and RUN a little larger, with rounder ends.
inline const Poly POLY_MON_SM = poly({{-1, 38}, {62, 38}, {71, 42}, {79, 64}, {79, 74}, {73, 102}, {67, 114}, {58, 118}, {-1, 118}});
inline const Poly POLY_BAG_SM = poly({{-1, 122}, {62, 122}, {71, 126}, {79, 148}, {79, 158}, {73, 186}, {71, 194}, {62, 201}, {-1, 201}});
inline const Poly POLY_FIGHT_SM = poly({{321, 34}, {270, 34}, {262, 37}, {258, 43}, {242, 104}, {242, 133}, {257, 190}, {262, 197}, {270, 201}, {321, 201}});
inline const Poly POLY_RUN_SM = poly({{80, 241}, {88, 203}, {96, 193}, {224, 193}, {232, 203}, {240, 241}});
// The quick ball's corner, with its Y badge standing out at the foot right.
inline const Poly POLY_BALL = poly({{-1, -1}, {36, -1}, {37, 14}, {41, 19}, {41, 27}, {36, 32}, {28, 32}, {24, 30}, {-1, 30}});
inline const Poly POLY_WEATHER = poly({{121, -1}, {199, -1}, {196, 21}, {185, 33}, {135, 33}, {124, 21}});
inline const Poly POLY_BIG = poly({{-1, 16}, {80, 50}, {126, 120}, {80, 190}, {-1, 212}});
inline const Poly POLY_BACK = poly({{-1, 211.5f}, {35.5f, 211.5f}, {35.5f, 241}, {-1, 241}});
// A Z-move's gold bar, over its own move's.
inline Poly poly_zbar(int b) {
  const float T = 23.0f + 50 * b;
  return poly({{53, T}, {321, T}, {321, T + 53}, {68, T + 53}, {53, T + 31}});
}
inline const Poly POLY_YES = poly({{8, 73}, {306, 73}, {306, 104}, {8, 104}});
inline const Poly POLY_NO = poly({{10, 139}, {304, 139}, {304, 169}, {10, 169}});
// A move's details: the wavy panel's whole height (usum_masks.h MI_TOP / MI_BOT, their outer ends).
inline const Poly POLY_MOVEINFO = poly({{-1, 36}, {321, 36}, {321, 205}, {-1, 205}});
// A move's bar. The effectiveness tab at its foot right hangs 4 below it, over the next bar's top: each bar takes
// its own tab and leaves the one above it behind.
inline Poly poly_bar(int b) {
  const float T = 22.0f + 50 * b, U = b ? T + 4 : T;
  return poly({{144, T}, {234, T}, {238, U}, {321, U}, {321, T + 54}, {238, T + 54}, {234, T + 50}, {161, T + 50},
               {145, T + 28}});
}
inline Poly poly_hex(int i) {
  const float x0 = (i & 1) ? 165.0f : 12.0f, y0 = i < 2 ? 42.0f : 126.0f;
  return poly({{x0, y0 + 36}, {x0 + 16, y0}, {x0 + 126, y0}, {x0 + 142, y0 + 36}, {x0 + 126, y0 + 72}, {x0 + 16, y0 + 72}});
}
// Its bounds, kept inside the touch screen.
inline void poly_box(const Poly& p, float* b) {
  b[0] = b[1] = 1e9f, b[2] = b[3] = -1e9f;
  for (int i = 0; i < p.n; i++) {
    b[0] = std::min(b[0], p.p[i][0]), b[1] = std::min(b[1], p.p[i][1]);
    b[2] = std::max(b[2], p.p[i][0]), b[3] = std::max(b[3], p.p[i][1]);
  }
  b[0] = std::max(b[0], 0.f), b[1] = std::max(b[1], 0.f);
  b[2] = std::min(b[2], float(LAYOUT_TOUCH_W)), b[3] = std::min(b[3], float(LAYOUT_TOUCH_H));
}
// Inside it, or within g of its edge.
inline bool poly_has(const Poly& p, float x, float y, float g) {
  bool in = false;
  for (int i = 0, j = p.n - 1; i < p.n; j = i++) {
    const float xi = p.p[i][0], yi = p.p[i][1], xj = p.p[j][0], yj = p.p[j][1];
    if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in;
  }
  if (in || g <= 0) return in;
  for (int i = 0, j = p.n - 1; i < p.n; j = i++) {
    const float ax = p.p[j][0], ay = p.p[j][1], bx = p.p[i][0], by = p.p[i][1];
    const float dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy;
    float t = l > 0 ? ((x - ax) * dx + (y - ay) * dy) / l : 0;
    t = std::clamp(t, 0.f, 1.f);
    const float ex = ax + t * dx - x, ey = ay + t * dy - y;
    if (ex * ex + ey * ey <= g * g) return true;
  }
  return false;
}

// ---- the scene (usumfix.c read_scene)
enum State { S_NONE, S_IDLE, S_CMD, S_MOVES, S_ZMOVE, S_TARGETS, S_YESNO, S_MOVEINFO };
inline const char* state_name(int s) {
  static const char* n[] = {"none", "between turns", "commands", "moves", "Z-move", "targets", "yes/no", "move info"};
  return s >= 0 && s <= S_MOVEINFO ? n[s] : "?";
}
// The arena's info buttons: the foes' and ours, left and right as in a double battle.
inline constexpr float INFO_AT[4][2] = {{130.5f, 52.5f}, {182.5f, 60.5f}, {98.5f, 122.5f}, {150.5f, 130.5f}};
// One with the Pokemon beside it.
inline Poly info_chip(int i) {
  const float cx = INFO_AT[i][0], cy = INFO_AT[i][1];
  return poly({{cx - 9, cy - 3}, {cx - 3, cy - 9}, {cx + 36, cy - 9}, {cx + 40, cy - 5}, {cx + 40, cy + 36}, {cx - 9, cy + 36}});
}
struct Scene {
  int state = S_NONE;
  bool sm = false;  // Sun / Moon's art
  bool bag = false, ball = false, weather = false, run = false, back = false;
  bool info[4] = {};
  bool bars[4] = {};
  bool gold[4] = {};  // Z-moves: the bars that turned gold, the rest darkened behind them
  bool big = false, bigOn = false;
  int sel = -1;  // the game's cursor: move 0-3 or 4 the big button; target 0-3; command 0 FIGHT, 1 POKEMON, 2 BAG, 3 RUN
  bool zinfo = false;
  bool battle() const { return state != S_NONE; }
};
// The message box across the top (dark brown, its lighter rim above): the save question and the other pages'
// questions, never a battle's screens.
inline bool message_box(const Frame& f) {
  static constexpr short BOX[8][2] = {{60, 10}, {150, 10}, {250, 10}, {60, 30}, {150, 30}, {250, 30}, {100, 3}, {200, 3}};
  int box = 0;
  for (int i = 0; i < 8; i++) {
    int r, g, b;
    f.at(BOX[i][0], BOX[i][1], r, g, b);
    const int R = i < 6 ? 51 : 163, G = i < 6 ? 43 : 139, B = i < 6 ? 36 : 106;
    box += std::abs(r - R) <= 20 && std::abs(g - G) <= 20 && std::abs(b - B) <= 20;
  }
  return box >= 7;
}
inline Scene read_scene(const Frame& f, bool sm = false) {
  Scene s;
  s.sm = sm;
  if (!f.ok() || message_box(f)) return s;  // (Sun's save question has a move's details' white points)
  auto white = [&](const short (*pts)[2], int n) {
    int ok = 0;
    for (int i = 0; i < n; i++) {
      int r, g, b;
      f.at(pts[i][0], pts[i][1], r, g, b);
      ok += r >= 200 && g >= 200 && b >= 200;
    }
    return ok;
  };
  if (white(MI_PT, 16) * 8 >= 16 * 7) return s.state = S_MOVEINFO, s;
  if (white(MZ_PT, 16) * 16 >= 16 * 15) return s.state = S_MOVEINFO, s.zinfo = true, s;
  const int N = 8;
  const float lit = pts_frac(f, sm ? PT_ARENA_SM : PT_ARENA, N, 0, 0, 36);
  const float dim = pts_frac(f, sm ? PT_ARENA_DIM_SM : PT_ARENA_DIM, N, 0, 0, 36);
  const float back = pts_frac(f, PT_BACK, N, 0, 0, 36);
  if (dim >= 0.75f && back >= 0.75f) {
    int nb = 0, hexes = 0;
    for (int b = 0; b < 4; b++) nb += s.bars[b] = pts_frac(f, PT_ICIRC, 4, 0, 50 * (b - 1), 36) >= 0.75f;
    for (int i = 0; i < 4; i++) hexes += pts_frac(f, PT_HEX[i], 5, 0, 0, 36) >= 0.6f;
    // The gold bar of each move that has a Z-move, in that move's place, and the arrow at its left end.
    auto zmoves = [&] {
      int gold = 0;
      for (int b = 0; b < 4; b++) {
        s.gold[b] = !s.bars[b] && region_frac(f, 100, 32 + 50 * b, 300, 64 + 50 * b, C_GOLD) > 0.5f;
        if (!s.gold[b]) continue;
        gold++;
        if (s.sel < 0 || red_in(f, 46, 36 + 50 * b, 72, 60 + 50 * b)) s.sel = b;
      }
      return gold > 0;
    };
    // The Z-move's gold bar first: behind it the plates' edges can read as targets (seen on Ultra Moon).
    if (zmoves()) {
      s.state = S_ZMOVE;
      for (bool& b : s.bars) b = true;
    } else if (hexes && !nb) {
      s.state = S_TARGETS;
      // The arrow left of a target's tip: its red outside the plates (inside, the foes' own red would count).
      int best = 0;
      for (int i = 0; i < 4; i++) {
        const float tx = (i & 1) ? 165.0f : 13.0f, ty = i < 2 ? 78.5f : 162.5f;
        int n = 0;
        for (int y = int(ty) - 14; y <= int(ty) + 14; y++)
          for (int x = int(tx) - 14; x <= int(tx) + 10; x++) {
            if (x < 0 || y < 0 || x >= LAYOUT_TOUCH_W || y >= LAYOUT_TOUCH_H) continue;
            int r, g, b;
            f.at(x, y, r, g, b);
            if (!px_is(C_RED, r, g, b)) continue;
            bool in = false;
            for (int j = 0; j < 4 && !in; j++) in = poly_has(poly_hex(j), x + 0.5f, y + 0.5f, 0.5f);
            if (!in) n++;
          }
        if (n > best) best = n, s.sel = i;
      }
    } else if (s.bars[0]) {
      s.state = S_MOVES;
      s.big = region_frac(f, 10, 60, 90, 170, C_BRIGHT) > 0.3f;
      s.bigOn = s.big && region_frac(f, 84, 20, 140, 60, C_PURPLE) + region_frac(f, 126, 60, 142, 180, C_PURPLE) +
                                 region_frac(f, 84, 180, 140, 215, C_PURPLE) > 0.12f;
      for (int b = 0; b < 4; b++)
        if (s.bars[b] && red_in(f, 142, 38 + 50 * b, 160, 56 + 50 * b)) s.sel = b;
      if (s.big && red_in(f, 8, 92, 30, 112)) s.sel = 4;
    }
  } else if (dim >= 0.75f) {
    if (pts_frac(f, PT_YESNO, 10, 0, 0, 36) >= 0.8f) {
      s.state = S_YESNO;
    } else {
      // The commands, darkened on the way in or out: FIGHT's lettering still lighter than its plate.
      float d = 0, l = 0;
      for (int i = 0; i < 10; i++) {
        int r, g, b;
        f.at(FIGHT_PLATE[i][0], FIGHT_PLATE[i][1], r, g, b);
        d += (0.299f * r + 0.587f * g + 0.114f * b) / 255;
        f.at(FIGHT_FILL[i][0], FIGHT_FILL[i][1], r, g, b);
        l += (0.299f * r + 0.587f * g + 0.114f * b) / 255;
      }
      if (l / 10 - d / 10 >= 0.12f) s.state = S_CMD;
    }
  } else if (pts_frac(f, PT_WAIT, 10, 0, 0, 30) >= 0.8f) {
    s.state = S_IDLE;
  } else if (lit >= 0.75f) {
    s.state = region_frac(f, 262, 36, 316, 76, C_FIGHT) >= 0.2f && region_frac(f, 262, 160, 316, 200, C_FIGHT2) >= 0.2f
                  ? S_CMD
                  : S_IDLE;
  }
  if (s.state == S_CMD) {
    // The red arrow, at each command's inner end (none while the touch screen is used).
    static constexpr short ARROW[4][4] = {{228, 95, 243, 135}, {55, 45, 86, 115}, {55, 128, 86, 195}, {145, 185, 175, 210}};
    int best = 12;
    for (int i = 0; i < 4; i++) {
      int n = 0;
      for (int y = ARROW[i][1]; y < ARROW[i][3]; y++)
        for (int x = ARROW[i][0]; x < ARROW[i][2]; x++) {
          int r, g, b;
          f.at(x, y, r, g, b);
          n += px_is(C_RED, r, g, b);
        }
      if (n >= best) best = n + 1, s.sel = i;
    }
    s.bag = region_frac(f, 5, 135, 55, 175, sm ? C_BAG_SM : C_BAG) >= 0.5f;
    // Ultra Sun and Ultra Moon draw no arrow: the command under the cursor pulses brighter. Each command's colour in a
    // patch of it, and how far its brightening channels stand above the colour it has without the cursor.
    if (s.sel < 0 && !sm && s.bag) {
      static constexpr short PATCH[4][4] = {{262, 130, 316, 160}, {5, 92, 55, 120}, {5, 135, 55, 175}, {110, 222, 200, 238}};
      static constexpr float REST[4] = {68, 130, 200, 131};  // FIGHT: green + blue; the others: green
      float most = 6;  // the pulse's faintest is 12 or more above rest; resting, each is within 1
      for (int i = 0; i < 4; i++) {
        long G = 0, B = 0, n = 0;
        for (int y = PATCH[i][1]; y < PATCH[i][3]; y++)
          for (int x = PATCH[i][0]; x < PATCH[i][2]; x++) {
            int r, g, b;
            f.at(x, y, r, g, b);
            G += g, B += b, n++;
          }
        const float up = (i == 0 ? float(G + B) : float(G)) / n - REST[i];
        if (up >= most) most = up, s.sel = i;
      }
    }
    s.ball = region_frac(f, 27, 19, 38, 30, C_ORANGE) >= 0.3f;
    s.weather = region_frac(f, 128, 8, 191, 18, C_TABBLUE) >= 0.5f;
    s.run = pts_frac(f, PT_RUN, 8, 0, 0, 36) >= 0.5f;
    s.back = pts_frac(f, PT_BACK, 8, 0, 0, 36) >= 0.75f;
    for (int i = 0; i < 4; i++) {
      const int cx = int(INFO_AT[i][0]), cy = int(INFO_AT[i][1]);
      int r, g, b;
      f.at(cx, cy, r, g, b);
      s.info[i] = region_frac(f, cx - 7, cy - 7, cx + 8, cy + 8, C_ORANGE2) >= 0.3f && r > 200 && g > 200 && b > 200;
    }
  }
  return s;
}

// ---- the layout (usumfix.c lay_*): pieces placed over the top screen, in window pixels
enum Frame_ { F_NONE = 0, F_DARK = 1, F_LIGHT = 2 };
struct Piece {
  Poly poly;
  float x = 0, y = 0, k = 1;  // where the poly's bounds' top left lands, and its scale
  int frame = F_NONE;
  bool hit = false, lit = false, on = false, opensTouch = false;
  float alpha = 1, fx = -1, fy = -1;  // fx >= 0: a press always lands there
  float w() const { float b[4]; poly_box(poly, b); return (b[2] - b[0]) * k; }
  float h() const { float b[4]; poly_box(poly, b); return (b[3] - b[1]) * k; }
};
struct Layout {
  int state = S_NONE;
  std::vector<Piece> pieces;
  bool shown() const { return state != S_NONE; }  // a battle screen: the touch screen stays put away
};

struct Placer {
  Layout& out;
  float lw, lh;  // the top screen's size (pieces are placed from its top left, then moved)
  Piece* add(const Poly& p, float x, float y, float k, int frame, bool hit) {
    Piece c;
    c.poly = p, c.x = x, c.y = y, c.k = k, c.frame = frame, c.hit = hit;
    out.pieces.push_back(c);
    return &out.pieces.back();
  }
  static void size(const Poly& p, float k, float& w, float& h) {
    float b[4];
    poly_box(p, b);
    w = (b[2] - b[0]) * k, h = (b[3] - b[1]) * k;
  }
  // A piece that keeps its place beside another, as on the touch screen.
  Piece* with(const Poly& p, size_t by, int frame, bool hit) {
    const Piece o = out.pieces[by];
    float a[4], b[4];
    poly_box(o.poly, a), poly_box(p, b);
    return add(p, o.x + (b[0] - a[0]) * o.k, o.y + (b[1] - a[1]) * o.k, o.k, frame, hit);
  }
  static const Poly& run_poly(const Scene& s) { return s.sm ? POLY_RUN_SM : POLY_RUN; }
  void bottom_row(const Scene& s, float k, float mid, float bottom, float wr, float hr) {
    if (s.run || !s.back) {
      add(run_poly(s), mid - wr / 2, bottom - hr, k, F_DARK | F_LIGHT, true);
    } else {  // a second Pokemon's turn: back in RUN's place
      const float kb = 1.35f * k;
      float wk, hk;
      size(POLY_BACK, kb, wk, hk);
      Piece* b = add(POLY_BACK, mid - wk / 2, bottom - hk, kb, F_DARK | F_LIGHT, true);
      b->fx = 13.5f, b->fy = 224.5f;
    }
  }
  void weather(const Scene& s, float k, float mid, float top) {
    if (!s.weather) return;
    const float kw = 0.8f * k;
    float ww, hw;
    size(POLY_WEATHER, kw, ww, hw);
    add(POLY_WEATHER, mid - ww / 2, top - hw, kw, F_DARK | F_LIGHT, true)->opensTouch = true;
  }
  void info(const Scene& s, float k, float right, float bottom) {
    const float gap = 4 * k;
    float y = bottom;
    for (int i = 3; i >= 0; i--) {
      if (!s.info[i]) continue;
      const float cx = INFO_AT[i][0], cy = INFO_AT[i][1];
      const Poly chip = info_chip(i);
      float w, h;
      size(chip, k, w, h);
      Piece* c = add(chip, right - w, y - h, k, F_DARK | F_LIGHT, true);
      c->fx = cx, c->fy = cy, c->opensTouch = true;
      y -= h + gap;
      if (i == 2 && (s.info[0] || s.info[1])) y -= 2 * gap;
    }
  }
  void commands(const Scene& s, float u) {
    const float right = lw - 22 * u, bottom = lh - 16 * u;
    float wr, hr;
    if (!s.bag) {  // the Battle Tree: POKEMON and FIGHT side by side, RUN (or back) under them
      const float k = 1.5f * u, gap = 6 * k;
      float wm, hm, wf, hf;
      size(POLY_MON, k, wm, hm), size(POLY_FIGHT, k, wf, hf), size(run_poly(s), k, wr, hr);
      const float rowy = bottom - hr - gap - hf, mid = right - wf - gap / 2;
      add(POLY_MON, right - wf - gap - wm, rowy, k, F_DARK | F_LIGHT, true)->opensTouch = true;
      add(POLY_FIGHT, right - wf, rowy, k, F_DARK | F_LIGHT, true);
      bottom_row(s, k, mid, bottom, wr, hr);
      weather(s, k, mid, rowy - gap);
      info(s, 0.9f * u, right - wf - gap - wm - 2 * gap, bottom);
      return;
    }
    // With BAG: POKEMON over BAG as in the game, FIGHT beside them, RUN (or back) under, the quick ball by RUN.
    const Poly &mon = s.sm ? POLY_MON_SM : POLY_MON_W, &bag = s.sm ? POLY_BAG_SM : POLY_BAG_W;
    const Poly& fight = s.sm ? POLY_FIGHT_SM : POLY_FIGHT_T;
    const float k = 1.3f * u, gap = 5 * k;
    float wm, hm, wb, hb, wf, hf;
    size(mon, k, wm, hm), size(bag, k, wb, hb), size(fight, k, wf, hf), size(run_poly(s), k, wr, hr);
    const float lh2 = hm + gap + hb, colh = std::max(lh2, hf), top = bottom - hr - gap - colh;
    const float lwid = std::max(wm, wb), lx = right - wf - gap - lwid;
    add(mon, lx, top + (colh - lh2) / 2, k, F_DARK | F_LIGHT, true)->opensTouch = true;
    add(bag, lx, top + (colh - lh2) / 2 + hm + gap, k, F_DARK | F_LIGHT, true)->opensTouch = true;
    add(fight, right - wf, top + (colh - hf) / 2, k, F_DARK | F_LIGHT, true);
    const float mid = (lx + right) / 2;
    bottom_row(s, k, mid, bottom, wr, hr);
    float left = lx;
    if (s.ball) {
      const float kb = 1.2f * k;
      float wl, hl;
      size(POLY_BALL, kb, wl, hl);
      add(POLY_BALL, mid - wr / 2 - gap * 2 - wl, bottom - hl, kb, F_DARK | F_LIGHT, true)->opensTouch = true;  // its picker
      left = std::min(left, mid - wr / 2 - gap * 2 - wl);
    }
    weather(s, k, mid, top - gap);
    info(s, 0.9f * u, left - 2 * gap, bottom);
  }
  // A clean back button (the game's own, bottom left of the touch screen).
  void back_button(float x, float bottom, float u) {
    const float kb = 60 * u / 36.5f;
    float w, h;
    size(POLY_BACK, kb, w, h);
    Piece* b = add(POLY_BACK, x - w, bottom - h, kb, F_DARK | F_LIGHT, true);
    b->fx = 13.5f, b->fy = 224.5f;
  }
  void moves(const Scene& s, float u) {
    // Apart by more than the gold ring round the choice, and in from the picture's edges by more than ring and shadow.
    const float k = 1.25f * u, gap = 7 * k, bottom = lh - 20 * u, right = lw - 10 * u;
    float wbar, hbar;
    size(poly_bar(0), k, wbar, hbar);
    int n = 0;
    for (bool b : s.bars) n += b;
    const float top = bottom - n * hbar - (n - 1) * gap, stackLeft = right - wbar;
    float y = top, leftEdge = stackLeft;
    for (int b = 0; b < 4; b++) {
      if (!s.bars[b]) continue;
      const bool zb = s.state == S_ZMOVE;
      if (zb && s.gold[b]) {  // a Z-move in its own move's place
        const Poly gold = poly_zbar(b);
        float wz, hz;
        size(gold, k, wz, hz);
        add(gold, right - wz, y + k, k, F_DARK, true)->lit = s.sel == b;
        leftEdge = right - wz;
        y += hbar + gap;
        continue;
      }
      Piece* c = add(poly_bar(b), stackLeft, y, k, F_DARK, !zb);
      c->lit = s.sel == b;
      if (zb) c->alpha = 0.55f;
      y += hbar + gap;
    }
    if (s.big && s.state == S_MOVES) {  // Z-Power / Mega Evolution / Ultra Burst, a column beside the moves
      float wg, hg;
      size(POLY_BIG, 1, wg, hg);
      const float kg = std::min((bottom - top) / hg, 108 * u / wg);
      size(POLY_BIG, kg, wg, hg);
      Piece* g = add(POLY_BIG, stackLeft - 12 * u - wg, bottom - hg, kg, F_DARK | F_LIGHT, true);
      g->fx = 50, g->fy = 110, g->lit = s.sel == 4 && !s.bigOn, g->on = s.bigOn;
      leftEdge = g->x;
    }
    back_button(leftEdge - 12 * u, bottom, u);
  }
  void targets(const Scene& s, float u) {
    const float k = 1.1f * u, gx = 10 * u, gy = 8 * u, right = lw - 20 * u, bottom = lh - 16 * u;
    float wh, hh;
    size(poly_hex(0), k, wh, hh);
    const float gl = right - 2 * wh - gx, gt = bottom - 2 * hh - gy;
    for (int i = 0; i < 4; i++) add(poly_hex(i), gl + (i & 1) * (wh + gx), gt + (i >> 1) * (hh + gy), k, F_DARK, true)->lit = s.sel == i;
    back_button(gl - 14 * u, bottom, u);
  }
  void moveinfo(float u) {
    const float k = 1.25f * u;
    float w, h;
    size(POLY_MOVEINFO, k, w, h);
    const float x0 = lw - w, y0 = lh - 14 * u - h;
    add(POLY_MOVEINFO, x0, y0, k, F_DARK, false);
    back_button(x0 - 14 * u, lh - 14 * u, u);
  }
  void yesno(float u) {  // above the message box, at the right, like a choice box
    const float k = 1.0f * u, gap = 8 * u, right = lw - 22 * u, bottom = lh - 142 * u;
    float wy, hy, wn, hn;
    size(POLY_YES, k, wy, hy), size(POLY_NO, k, wn, hn);
    add(POLY_NO, right - wn, bottom - hn, k, F_NONE, true);
    add(POLY_YES, right - wy, bottom - hn - gap - hy, k, F_NONE, true);
  }
};

// The pieces for scene s over a top screen at top (window pixels); scale multiplies FullDex's sizes (1 = its own).
inline Layout place(const Scene& s, const DsBox& top, float scale = 1) {
  Layout out;
  out.state = s.state;
  if (!top.shown() || s.state == S_NONE) return out;
  Placer p{out, float(top.w), float(top.h)};
  const float u = float(top.h) / 720.0f * scale;
  switch (s.state) {
    case S_CMD: p.commands(s, u); break;
    case S_MOVES:
    case S_ZMOVE: p.moves(s, u); break;
    case S_TARGETS: p.targets(s, u); break;
    case S_YESNO: p.yesno(u); break;
    case S_MOVEINFO: p.moveinfo(u); break;
    default: break;  // between turns: nothing on screen
  }
  for (Piece& c : out.pieces) c.x += top.x, c.y += top.y;
  return out;
}

// A window point on a piece: the touch-screen point to press. opens: its answer is a touch-screen page.
inline bool tap(const Layout& l, int px, int py, int& tx, int& ty, bool* opens = nullptr) {
  for (size_t i = l.pieces.size(); i-- > 0;) {
    const Piece& c = l.pieces[i];
    if (!c.hit) continue;
    float b[4];
    poly_box(c.poly, b);
    const float sx = b[0] + (px - c.x) / c.k, sy = b[1] + (py - c.y) / c.k;
    if (!poly_has(c.poly, sx, sy, (c.frame ? 2.5f : 1.0f))) continue;
    tx = int(c.fx >= 0 ? c.fx : std::clamp(sx, 0.f, float(LAYOUT_TOUCH_W - 1)));
    ty = int(c.fy >= 0 ? c.fy : std::clamp(sy, 0.f, float(LAYOUT_TOUCH_H - 1)));
    if (opens) *opens = c.opensTouch;
    return true;
  }
  return false;
}

}  // namespace usum
}  // namespace n3ds

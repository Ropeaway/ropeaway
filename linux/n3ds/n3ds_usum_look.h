// GPL-3.0. ONE SCREEN's battle button looks for Sun, Moon, Ultra Sun and Ultra Moon (BATTLE BUTTON LOOK, in SETTINGS >
// BY CONSOLE > 3DS), over what n3ds_usum.h reads from the touch screen:
//   GAME ART  its pieces cut out of the touch screen, a third larger, with a thick rounded rim
//   REDRAWN   the four commands and the moves drawn anew: slanted plates in the game's colours, FIGHT the largest, the
//             moves stacked, each move's name, type, PP and effect lifted from the touch screen
//   LOW ROW   the same plates along the bottom: the commands in one row, the moves two by two
// What the redrawn looks don't draw (targets, yes / no, a move's details, the Z-move, the big Z-Power / Mega button, the
// quick ball, the weather and the info buttons) they show as GAME ART does, so a hack's own words stay.
//
// A look is a list of shapes (outlines, flattened) under and over those pieces, and the texts to lift. The Android app
// builds the same list (N3dsUsumLook.kt) and draws it with its Canvas; here paint_look draws it into a picture, with
// smooth edges, once per change. Pure (no SDL), so test_usum_look.cpp checks it. Sizes are in a 1600 x 960 top screen.
#pragma once
#include "n3ds_usum.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace n3ds {
namespace usum {

enum LookKind { LOOK_ART, LOOK_REDRAWN, LOOK_ROW, LOOK_COUNT };
inline constexpr int LOOK_DEFAULT = LOOK_REDRAWN;
inline const char* look_name(int l) {
  static const char* n[] = {"GAME ART", "REDRAWN", "LOW ROW"};
  return n[l >= 0 && l < LOOK_COUNT ? l : LOOK_DEFAULT];
}

// ---- the drawings' tables: icons round (0, 0), about 70 across (even-odd), and the labels' letters as pen strokes, a
// capital 1 high; loops apart by "|"
inline constexpr char ICON_FIGHT[] =
    "0,-34 5.41,-27.49 8.47,-21.62 10.02,-16.26 10.92,-11.33 11.98,-6.71 14.06,-2.3 18,2 20.11,-0.66 21.42,-3.4 "
    "22.09,-6.03 22.31,-8.38 22.26,-10.27 22.09,-11.54 22,-12 27.81,-1.04 30.06,9.28 29.08,18.59 25.24,26.51 "
    "18.88,32.64 10.35,36.59 0,38 -10.24,36.6 -18.53,32.68 -24.61,26.66 -28.24,18.97 -29.18,10.01 -27.18,0.22 "
    "-22,-10 -20.92,-6.19 -19.49,-3.25 -17.85,-1.08 -16.15,0.43 -14.51,1.37 -13.08,1.86 -12,2 -13.01,-4.61 "
    "-12.77,-10.73 -11.48,-16.37 -9.34,-21.51 -6.58,-26.16 -3.39,-30.33 0,-34";
inline constexpr char ICON_MON[] =
    "-32,0 -31.61,-5.01 -30.43,-9.89 -28.51,-14.53 -25.89,-18.81 -22.63,-22.63 -18.81,-25.89 -14.53,-28.51 "
    "-9.89,-30.43 -5.01,-31.61 0,-32 5.01,-31.61 9.89,-30.43 14.53,-28.51 18.81,-25.89 22.63,-22.63 25.89,-18.81 "
    "28.51,-14.53 30.43,-9.89 31.61,-5.01 32,0 13,0 12.36,-4.02 10.52,-7.64 7.64,-10.52 4.02,-12.36 0,-13 "
    "-4.02,-12.36 -7.64,-10.52 -10.52,-7.64 -12.36,-4.02 -13,0 | 32,7.07 30.81,12.01 28.87,16.71 26.21,21.04 "
    "22.91,24.91 19.04,28.21 14.71,30.87 10.01,32.81 5.07,34 0,34.4 -5.07,34 -10.01,32.81 -14.71,30.87 "
    "-19.04,28.21 -22.91,24.91 -26.21,21.04 -28.87,16.71 -30.81,12.01 -32,7.07 -11,7 -10.97,7.11 -9.1,9.98 "
    "-6.5,12.21 -3.39,13.62 0,14.1 3.39,13.62 6.5,12.21 9.1,9.98 10.97,7.11 11,7 | 7,1 6.36,3.92 4.57,6.31 "
    "1.94,7.73 -1.04,7.92 -3.83,6.86 -5.93,4.72 -6.94,1.91 -6.69,-1.06 -5.22,-3.66 -2.8,-5.42 0.13,-6 3.04,-5.31 "
    "5.39,-3.47 6.76,-0.81";
inline constexpr char ICON_BAG[] =
    "23,-16 25.68,-15.47 27.95,-13.95 29.47,-11.68 30,-9 30,25 29.47,27.68 27.95,29.95 25.68,31.47 23,32 -23,32 "
    "-25.68,31.47 -27.95,29.95 -29.47,27.68 -30,25 -30,-9 -29.47,-11.68 -27.95,-13.95 -25.68,-15.47 -23,-16 | "
    "-14,-15 -14,-22 -13.52,-25.62 -12.12,-29 -9.9,-31.9 -7,-34.12 -3.62,-35.52 0,-36 3.62,-35.52 7,-34.12 "
    "9.9,-31.9 12.12,-29 13.52,-25.62 14,-22 14,-15 7,-15 7,-21 6.47,-23.68 4.95,-25.95 2.68,-27.47 0,-28 "
    "-2.68,-27.47 -4.95,-25.95 -6.47,-23.68 -7,-21 -7,-15 | -18,4 -18,11 18,11 18,4";
inline constexpr char ICON_RUN[] =
    "-30,-22 -2,0 -30,22 -30,9 -18,0 -30,-9 | 0,-22 28,0 0,22 0,9 12,0 0,-9";
inline constexpr char ICON_BACK[] =
    "-14,-12 3,-12 7.14,-11.45 11,-9.86 14.31,-7.31 16.86,-4 18.45,-0.14 19,4 18.45,8.14 16.86,12 14.31,15.31 "
    "11,17.86 7.14,19.45 3,20 -8,20 | -4,-24 -16,-12 -4,0";
struct Glyph {
  char ch;
  float w;
  const char* lines;
};
inline constexpr Glyph GLYPHS[] = {
    {'F', 0.55f, "0,1 0,0 0.55,0 | 0,0.48 0.45,0.48"},
    {'I', 0.0f, "0,0 0,1"},
    {'G', 0.64f, "0.62,0.18 0.5,0.04 0.34,0 0.14,0.08 0.02,0.3 0,0.5 0.02,0.7 0.14,0.92 0.34,1 0.52,0.95 "
     "0.64,0.82 0.64,0.55 0.38,0.55"},
    {'H', 0.6f, "0,0 0,1 | 0.6,0 0.6,1 | 0,0.5 0.6,0.5"},
    {'T', 0.64f, "0,0 0.64,0 | 0.32,0 0.32,1"},
    {'B', 0.6f, "0,0.47 0,0 0.34,0 0.5,0.07 0.54,0.24 0.48,0.4 0.34,0.47 0,0.47 | 0.34,0.47 0.54,0.55 0.6,0.74 "
     "0.53,0.92 0.36,1 0,1 0,0.47"},
    {'A', 0.64f, "0,1 0.32,0 0.64,1 | 0.13,0.66 0.51,0.66"},
    {'R', 0.6f, "0,1 0,0 0.36,0 0.53,0.08 0.58,0.27 0.52,0.46 0.36,0.54 0,0.54 | 0.32,0.54 0.6,1"},
    {'U', 0.6f, "0,0 0,0.66 0.06,0.87 0.2,0.99 0.3,1 0.4,0.99 0.54,0.87 0.6,0.66 0.6,0"},
    {'N', 0.6f, "0,1 0,0 0.6,1 0.6,0"},
    {'P', 0.58f, "0,1 0,0 0.36,0 0.53,0.08 0.58,0.27 0.52,0.46 0.36,0.54 0,0.54"},
    {'O', 0.7f, "0.7,0.5 0.67,0.69 0.6,0.85 0.48,0.96 0.35,1 0.22,0.96 0.1,0.85 0.03,0.69 0,0.5 0.03,0.31 "
     "0.1,0.15 0.22,0.04 0.35,0 0.48,0.04 0.6,0.15 0.67,0.31 0.7,0.5"},
    {'K', 0.62f, "0,0 0,1 | 0.58,0 0,0.56 | 0.2,0.38 0.62,1"},
    {'E', 0.52f, "0.52,0 0,0 0,1 0.52,1 | 0,0.48 0.44,0.48"},
    {'M', 0.76f, "0,1 0,0 0.38,0.62 0.76,0 0.76,1"},
};

struct Pnt {
  float x, y;
};
using Loop = std::vector<Pnt>;
inline std::vector<Loop> loops_of(const char* s) {
  std::vector<Loop> out(1);
  while (*s) {
    if (*s == '|') {
      out.emplace_back(), s++;
    } else if (*s == ' ') {
      s++;
    } else {
      char* e = nullptr;
      const float x = std::strtof(s, &e);
      if (e == s || *e != ',') break;
      s = e + 1;
      const float y = std::strtof(s, &e);
      if (e == s) break;
      s = e;
      out.back().push_back({x, y});
    }
  }
  return out;
}

// ---- where everything goes
enum PlateKind { P_FIGHT, P_MON, P_BAG, P_RUN, P_BACK, P_MOVE };
struct Plate {
  int kind = P_FIGHT, bar = 0;
  float x = 0, y = 0, w = 0, h = 0, s = 0;  // s: how far the top's left end leans in
  float z = 0;                              // the label's size
  bool row = false;                         // its icon beside the label, not over it
  bool lit = false, opensTouch = false;
  int tx = 0, ty = 0;  // where a press on it lands
};
struct LookLayout {
  int state = S_NONE;
  bool sm = false;
  float u = 1;                 // window pixels per 1600 x 960 unit
  std::vector<Piece> art;      // the game's own pieces, with GAME ART's rim
  std::vector<Plate> plates;   // the drawn buttons (window pixels)
  bool shown() const { return state != S_NONE; }
  bool empty() const { return art.empty() && plates.empty(); }
};

// GAME ART: today's pieces a third larger, growing up and left from their own bottom right corner, that corner kept
// where the thicker rim still fits.
inline std::vector<Piece> bigger(std::vector<Piece> in, const DsBox& top, float by) {
  if (in.empty()) return in;
  const float u = top.h / 960.0f;
  float x1 = 0, y1 = 0;
  for (const Piece& c : in) x1 = std::max(x1, c.x + c.w()), y1 = std::max(y1, c.y + c.h());
  const float X = std::min(x1, top.x + top.w - 20 * u), Y = std::min(y1, top.y + top.h - 24 * u);
  for (Piece& c : in) c.x = X - (x1 - c.x) * by, c.y = Y - (y1 - c.y) * by, c.k *= by;
  return in;
}

inline LookLayout place_look(const Scene& s, const DsBox& top, int look) {
  LookLayout out;
  const Layout now = place(s, top);
  out.state = now.state, out.sm = s.sm;
  if (!top.shown() || now.pieces.empty()) return out;
  const float u = out.u = top.h / 960.0f;
  const bool row = look == LOOK_ROW;
  if (look == LOOK_ART || (s.state != S_CMD && s.state != S_MOVES)) {
    out.art = bigger(now.pieces, top, 1.33f);
    return out;
  }
  auto plate = [&](int kind, float x, float y, float w, float h, float lean, float z, bool side, int tx, int ty) {
    Plate p;
    p.kind = kind, p.x = top.x + x * u, p.y = top.y + y * u, p.w = w * u, p.h = h * u, p.s = lean * u, p.z = z * u;
    p.row = side, p.tx = tx, p.ty = ty, p.opensTouch = kind == P_MON || kind == P_BAG;
    out.plates.push_back(p);
    return &out.plates.back();
  };
  // A piece of the game's own, its bottom right corner at x, y.
  auto art = [&](const Poly& poly, float k, float x, float y) {
    Piece c;
    c.poly = poly, c.k = k * u, c.frame = F_DARK | F_LIGHT, c.hit = true;
    c.x = top.x + x * u - c.w(), c.y = top.y + y * u - c.h();
    out.art.push_back(c);
    return &out.art.back();
  };
  if (s.state == S_CMD) {
    const bool back = s.back && !s.run;  // a second Pokemon's turn: back in RUN's place
    float left, over, mid;
    if (row) {
      plate(P_FIGHT, 752, 836, 220, 86, 20, 42, true, 290, 120)->lit = s.sel == 0;
      plate(P_MON, 988, 836, 234, 86, 20, 27, true, 30, 95)->lit = s.sel == 1;
      if (s.bag) plate(P_BAG, 1238, 836, 160, 86, 20, 30, true, 30, 150)->lit = s.sel == 2;
      plate(back ? P_BACK : P_RUN, 1414, 836, 164, 86, 20, 28, true, back ? 13 : 160, back ? 224 : 222)->lit = !back && s.sel == 3;
      left = 730, over = 812, mid = 1165;
    } else {
      plate(P_MON, 1106, s.bag ? 640.0f : 688.0f, 210, 132, 26, 31, false, 30, 95)->lit = s.sel == 1;
      if (s.bag) plate(P_BAG, 1080, 790, 210, 132, 26, 38, false, 30, 150)->lit = s.sel == 2;
      plate(P_FIGHT, 1336, 640, 236, 180, 34, 58, false, 290, 120)->lit = s.sel == 0;
      plate(back ? P_BACK : P_RUN, 1310, 838, 262, 84, 16, 40, true, back ? 13 : 160, back ? 224 : 222)->lit = !back && s.sel == 3;
      left = 1056, over = 614, mid = 1330;
    }
    if (s.ball) {
      Piece* b = art(POLY_BALL, 2.2f, left, 922);
      b->opensTouch = true, b->fx = 13, b->fy = 13;
      left -= 2.2f * 42 + 24;
    }
    if (s.weather) art(POLY_WEATHER, 1.6f, mid + 62, over)->opensTouch = true;
    // The info buttons in a column, the foes' over ours, as n3ds_usum.h lays them.
    float y = 922;
    for (int i = 3; i >= 0; i--) {
      if (!s.info[i]) continue;
      Piece* c = art(info_chip(i), 1.5f, left, y);
      c->fx = INFO_AT[i][0], c->fy = INFO_AT[i][1], c->opensTouch = true;
      y -= 1.5f * 45 + 22;
      if (i == 2 && (s.info[0] || s.info[1])) y -= 14;
    }
    return out;
  }
  // The moves, from the bottom up; the back button and the big button at their left.
  int n = 0;
  for (bool b : s.bars) n += b;
  int at = 0;
  for (int b = 0; b < 4; b++) {
    if (!s.bars[b]) continue;
    Plate* p = row ? plate(P_MOVE, 700 + 446.0f * (at & 1), (n > 2 ? 730 : 832) + 102.0f * (at >> 1), 430, 84, 22, 0, false, 250, 40 + 50 * b)
                   : plate(P_MOVE, 1032, 520 + 106.0f * (at + 4 - n), 540, 90, 23.6f, 0, false, 250, 40 + 50 * b);
    p->bar = b, p->lit = s.sel == b, at++;
  }
  const float z = row ? 72 : 76, bx = row ? 610 : 930, by = row ? 844 : 852;
  float backY = by;
  if (s.big) {
    Piece* g = row ? art(POLY_BIG, 0.72f, 686, 820) : art(POLY_BIG, 1.25f, 1008, 922);
    g->fx = 50, g->fy = 110, g->lit = s.sel == 4 && !s.bigOn, g->on = s.bigOn;
    if (!row) backY = 922 - 1.25f * 196 - 20 - z;
  }
  plate(P_BACK, s.big && !row ? 876 : bx, backY, z, z, 0, 0, false, 13, 224);
  return out;
}

// A plate's outline: rounded corners, the left side leaning.
inline Loop plate_loop(const Plate& p, float u) {
  Loop out;
  const float r = 14 * u, x = p.x, y = p.y, w = p.w, h = p.h, s = p.s, e = s > 0 ? 4 * u : 0;
  auto curve = [&](Pnt a, Pnt c, Pnt b) {
    for (int i = 0; i <= 6; i++) {
      const float t = i / 6.0f, v = 1 - t;
      out.push_back({v * v * a.x + 2 * t * v * c.x + t * t * b.x, v * v * a.y + 2 * t * v * c.y + t * t * b.y});
    }
  };
  curve({x + s - e, y + r}, {x + s, y}, {x + s + r, y});
  curve({x + w - r, y}, {x + w, y}, {x + w, y + r});
  curve({x + w, y + h - r}, {x + w, y + h}, {x + w - r, y + h});
  curve({x + r, y + h}, {x, y + h}, {x + e, y + h - r});
  return out;
}
inline bool loop_has(const Loop& l, float x, float y) {
  bool in = false;
  for (size_t i = 0, j = l.size() - 1; i < l.size(); j = i++)
    if ((l[i].y > y) != (l[j].y > y) && x < (l[j].x - l[i].x) * (y - l[i].y) / (l[j].y - l[i].y) + l[i].x) in = !in;
  return in;
}
inline bool tap_look(const LookLayout& l, int px, int py, int& tx, int& ty, bool* opens = nullptr) {
  for (const Plate& p : l.plates) {
    if (!loop_has(plate_loop(p, l.u), px + 0.5f, py + 0.5f)) continue;
    tx = p.tx, ty = p.ty;
    if (opens) *opens = p.opensTouch;
    return true;
  }
  Layout a;
  a.state = l.state, a.pieces = l.art;
  return tap(a, px, py, tx, ty, opens);
}

// ---- the shapes
struct Shape {
  std::vector<Loop> loops;
  float pen = 0;                  // a stroke this wide with round ends and corners; 0: filled (even-odd)
  bool closed = true;             // a stroke's loops close
  uint32_t c0 = 0, c1 = 0;        // ARGB, from c0 at g0 to c1 at g1
  Pnt g0{0, 0}, g1{0, 0};
  int clip = -1;                  // drawn only inside that shape's fill (an earlier one in the same list)
};
// A text or a picture lifted from the touch screen (its x, y, w, h there) to d in the window.
enum LiftKind { LIFT_NAME, LIFT_PP, LIFT_EFFECT, LIFT_CHIP };
struct Lift {
  int kind = LIFT_NAME, bar = 0;
  float x = 0, y = 0, w = 0, h = 0;
  float dx = 0, dy = 0, dw = 0, dh = 0;
};
struct Drawing {
  std::vector<Shape> under, over;  // under and over the pieces of the touch screen
  std::vector<Lift> lifts;         // over all
};
// Each move's colours on the touch screen: its bar's light top and dark foot.
struct BarColors {
  uint32_t top = 0xFF5A6478, foot = 0xFF232838;
};
inline uint32_t mean_of(const Frame& f, int x0, int y0, int x1, int y1) {
  long R = 0, G = 0, B = 0, n = 0;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) {
      int r, g, b;
      f.at(x, y, r, g, b);
      R += r, G += g, B += b, n++;
    }
  return 0xFF000000u | uint32_t(R / n) << 16 | uint32_t(G / n) << 8 | uint32_t(B / n);
}
// Which way a move's text runs: light letters on a darker bar (Ultra Sun and Ultra Moon, and every game's PP), or dark
// letters on a light bar (Sun and Moon's names). Told in the box where every name, or the PP, begins: the letters are
// the few pixels far darker or far brighter than the box's middle brightness (its median, which is the bar's), while
// the bar's own shading stays near it. Sun's PP has white digits with a thin black edge: the edge never reaches far
// below a bar that is already dark there.
struct Polarity {
  bool dark = false;  // dark letters
  float bar = 255;    // the bar there, the letters left out: its brightest channel, on average
};
inline Polarity polarity(const Frame& f, int kind, int bar) {
  Polarity p;
  if (kind != LIFT_NAME && kind != LIFT_PP) return p;
  const bool name = kind == LIFT_NAME;
  const int x0 = name ? 166 : 206, x1 = name ? 220 : 276, y0 = (name ? 32 : 51) + 50 * bar, y1 = (name ? 44 : 64) + 50 * bar;
  std::vector<float> lum, top;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) {
      int r, g, b;
      f.at(x, y, r, g, b);
      lum.push_back(0.299f * r + 0.587f * g + 0.114f * b), top.push_back(float(std::max({r, g, b})));
    }
  std::vector<float> sorted = lum;
  std::sort(sorted.begin(), sorted.end());
  const float mid = sorted[sorted.size() / 2];
  int below = 0, above = 0, n = 0;
  float sum = 0;
  for (size_t i = 0; i < lum.size(); i++) {
    below += lum[i] < mid - 60, above += lum[i] > mid + 60;
    if (lum[i] >= mid - 60) sum += top[i], n++;
  }
  p.dark = below > above;
  if (n) p.bar = sum / n;
  return p;
}
inline uint32_t darker(uint32_t c, float k) {
  return (c & 0xFF000000u) | uint32_t((c >> 16 & 255) * k) << 16 | uint32_t((c >> 8 & 255) * k) << 8 | uint32_t((c & 255) * k);
}
inline BarColors bar_colors(const Frame& f, int bar) {
  BarColors c{mean_of(f, 304, 27 + 50 * bar, 318, 31 + 50 * bar), mean_of(f, 304, 51 + 50 * bar, 318, 57 + 50 * bar)};
  // A light bar with dark letters (Sun and Moon): darkened, so its letters, drawn white, read as well as on the others.
  if (polarity(f, LIFT_NAME, bar).dark) c.top = darker(c.top, 0.5f), c.foot = darker(c.foot, 0.6f);
  return c;
}
// How much a pixel is one of the text's letters, 0 .. 255, whichever way the text runs.
inline float ink(int kind, const Frame& f, int bar, int x, int y, const Polarity& p = {}) {
  int r, g, b;
  f.at(x, y, r, g, b);
  if (kind == LIFT_EFFECT) {  // inside the tab alone: white or coloured words on black
    const float cx = std::clamp(x + 0.5f, 247.0f, 314.0f) - x - 0.5f, cy = 70.2f + 50 * bar - y - 0.5f;
    return cx * cx + cy * cy > 5.6f * 5.6f ? 0 : float(std::max({r, g, b}));
  }
  const float ix = x + 0.5f - 154.7f, iy = y + 0.5f - 32 - 50 * bar;
  if (kind == LIFT_NAME && ix * ix + iy * iy < 10.6f * 10.6f) return 0;  // the "i" beside it
  if (!p.dark) return float(std::min({r, g, b}));
  // Dark letters: how far below the bar they are, the bar itself 0 and near black 255.
  return std::clamp(255 * (p.bar - float(std::max({r, g, b}))) / std::max(p.bar - 20, 40.0f), 0.0f, 255.0f);
}
// Every move's name reads as letters on its bar, either way: enough of them, and not a lit screen.
inline bool readable(const Frame& f, const Scene& s) {
  if (s.state != S_MOVES) return true;
  if (!f.ok()) return false;
  for (int bar = 0; bar < 4; bar++) {
    if (!s.bars[bar]) continue;
    const Polarity p = polarity(f, LIFT_NAME, bar);
    int n = 0;
    for (int y = 29 + 50 * bar; y < 49 + 50 * bar; y++)
      for (int x = 164; x < 300; x++) n += ink(LIFT_NAME, f, bar, x, y, p) > 180;
    if (n < 12 || n > 1100) return false;
  }
  return true;
}
inline bool has_effect(const Frame& f, int bar) {
  int n = 0;
  for (int y = 64 + 50 * bar; y < 77 + 50 * bar; y++)
    for (int x = 242; x < 320; x++) n += ink(LIFT_EFFECT, f, bar, x, y) > 150;
  return n >= 12;
}

// The commands, shown once they have settled. As they slide in (after B, or as a turn starts) BAG, the quick ball,
// RUN and the rest come in a few frames apart, and drawing every half-read frame makes the buttons jump. Fed each
// reading of the touch screen with its time in ms, it gives the scene to draw: a new set of commands once the same set
// has been read for WAIT ms (for BARE ms while it has neither RUN nor back, which every finished command screen has);
// until then the last settled commands, or nothing (S_NONE) when coming from another screen. The cursor alone moving is
// never held back, and every other screen passes straight through.
struct Settle {
  static constexpr long WAIT = 50, BARE = 400;
  Scene shown, seen;
  long since = 0;
  static bool same(const Scene& a, const Scene& b) {
    bool eq = a.state == b.state && a.sm == b.sm && a.bag == b.bag && a.ball == b.ball && a.weather == b.weather &&
              a.run == b.run && a.back == b.back;
    for (int i = 0; i < 4; i++) eq = eq && a.info[i] == b.info[i];
    return eq;
  }
  Scene feed(const Scene& s, long ms) {
    if (s.state != S_CMD) return seen = shown = s;
    if (!same(seen, s)) since = ms;
    seen = s;
    if (same(shown, s) || ms - since >= (s.run || s.back ? WAIT : BARE)) return shown = s;
    return shown.state == S_CMD ? shown : Scene{};
  }
};

// Changes when a look has to be painted again: the scene, where it goes, and the moves' texts and colours.
inline uint64_t look_key(const Frame& f, const Scene& s, const DsBox& top, int look) {
  uint64_t h = 1469598103934665603ull;
  auto mix = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
  for (int v : {look, s.state, int(s.sm), s.sel, int(s.bag), int(s.ball), int(s.weather), int(s.run), int(s.back), int(s.big),
                int(s.bigOn), top.x, top.y, top.w, top.h})
    mix(uint32_t(v));
  for (int i = 0; i < 4; i++) mix(uint32_t(s.info[i]) | uint32_t(s.bars[i]) << 1 | uint32_t(s.gold[i]) << 2);
  if (look != LOOK_ART && s.state == S_MOVES && f.ok())
    for (int y = 24; y < 230; y++)
      for (int x = 159; x < LAYOUT_TOUCH_W; x++) mix(f.px[size_t(y * f.sy) * f.w + size_t(x * f.sx)] & 0xFFFFFF);
  return h ? h : 1;
}

inline Drawing draw_look(const LookLayout& l, const BarColors* bars, const bool* effect) {
  Drawing d;
  const float u = l.u;
  auto add = [](std::vector<Shape>& to, std::vector<Loop> loops, float pen, uint32_t c, int clip = -1) {
    Shape s;
    s.loops = std::move(loops), s.pen = pen, s.c0 = s.c1 = c, s.clip = clip;
    to.push_back(std::move(s));
    return &to.back();
  };
  auto moved = [](std::vector<Loop> in, float k, float dx, float dy) {
    for (Loop& a : in)
      for (Pnt& p : a) p.x = p.x * k + dx, p.y = p.y * k + dy;
    return in;
  };
  constexpr uint32_t DARK = 0xFF10142A, GOLD = 0xFFFFD23A, WHITE = 0xFFFFFFFF;
  // GAME ART's rim round each piece: a shadow, a dark edge and a light one, rounded at every corner. The light one is
  // drawn again thin over the art, so the art's own edge is smooth.
  for (const Piece& c : l.art) {
    Loop o;
    float b[4];
    poly_box(c.poly, b);
    for (int i = 0; i < c.poly.n; i++)
      o.push_back({c.x + (std::clamp(c.poly.p[i][0], b[0], b[2]) - b[0]) * c.k, c.y + (std::clamp(c.poly.p[i][1], b[1], b[3]) - b[1]) * c.k});
    const uint32_t rim = c.on ? 0xFFDC40FF : c.lit ? GOLD : 0xFFF2FAFF;
    const float wide = c.on || c.lit ? 15 : 11;
    add(d.under, moved({o}, 1, 5 * u, 8 * u), 14 * u, 0x66000000);
    add(d.under, {o}, (wide + 9) * u, 0xFF0D1226);
    add(d.under, {o}, wide * u, rim);
    add(d.over, {o}, 2.5f * u, rim);
  }
  static const std::vector<Loop> icons[] = {loops_of(ICON_FIGHT), loops_of(ICON_MON), loops_of(ICON_BAG), loops_of(ICON_RUN), loops_of(ICON_BACK)};
  static constexpr const char* words[] = {"FIGHT", "POKEMON", "BAG", "RUN", ""};
  static constexpr uint32_t tints[][2] = {{0xFFFF4FC3, 0xFFF0304A}, {0xFF4ED35F, 0xFF0B7F45}, {0xFFFFC53A, 0xFFEE7A10},
                                          {0xFF35A2FF, 0xFF1546C8}, {0xFF7CC8FF, 0xFF2F7FE0}};
  for (const Plate& p : l.plates) {
    const Loop o = plate_loop(p, u);
    const bool move = p.kind == P_MOVE;
    add(d.under, moved({o}, 1, 4 * u, 9 * u), 0, 0x6B000000);
    add(d.under, {o}, 15 * u, DARK);
    Shape* body = add(d.under, {o}, 0, 0);
    body->c0 = move ? bars[p.bar].top : tints[p.kind][0], body->c1 = move ? bars[p.bar].foot : tints[p.kind][1];
    body->g0 = {p.x, p.y}, body->g1 = {p.x + p.w * 0.04f, p.y + p.h};
    const int clip = int(d.under.size()) - 1;
    // the light across its top
    Loop g{{p.x, p.y}, {p.x + p.w, p.y}};
    for (int i = 0; i <= 10; i++) {
      const float t = i / 10.0f, v = 1 - t;
      g.push_back({p.x + p.w * v, p.y + p.h * (v * v * 0.40f + 2 * t * v * 0.58f + t * t * 0.38f)});
    }
    add(d.under, {g}, 0, move ? 0x24FFFFFF : 0x2CFFFFFF, clip);
    if (move) {
      const float k = p.h / 84, q = p.w < 500 * u ? 0.8f : 1.0f, x = p.x + p.s, y = p.y;
      const int by = 50 * p.bar;
      if (effect[p.bar]) {  // the effect's dark tab
        const float r = 14.5f * k, tx = p.x + p.w - (10 + 150 * q) * k + r, ty = y + 47 * k + r;
        Shape* t = add(d.under, {{{tx, ty}, {tx + 150 * k * q - 2 * r, ty}}}, 2 * r, 0xB80C0A14);
        t->closed = false;
        d.lifts.push_back({LIFT_EFFECT, p.bar, 242, 64.0f + by, 77, 12, p.x + p.w - (10 + 152 * q) * k, y + (49 + (1 - q) * 12) * k, 154 * k * q, 24 * k * q});
      }
      d.lifts.push_back({LIFT_NAME, p.bar, 164, 29.0f + by, 136, 20, x + 12 * k, y - 2 * k, 340 * k, 50 * k});
      d.lifts.push_back({LIFT_PP, p.bar, 206, 49.0f + by, 70, 17, x + 118 * k, y + (43 + (1 - q) * 16) * k, 136.5f * k * q, 33.15f * k * q});
      d.lifts.push_back({LIFT_CHIP, p.bar, 159, 49.0f + by, 48, 18, x + 12 * k, y + 44 * k, 96 * k, 36 * k});
    } else {
      const bool back = p.kind == P_BACK;
      const float cx = p.x + p.w / 2 + p.s / 2;
      const float ix = back ? cx : p.row ? p.x + p.s + p.h * 0.42f : cx, iy = back || p.row ? p.y + p.h / 2 : p.y + p.h * 0.34f;
      const float ik = back ? p.h / 84 : p.row ? p.h / 105 : p.h / 118;
      Shape* i = add(d.under, moved(icons[p.kind], ik, ix, iy), back ? 9 * ik : 0, back ? WHITE : 0xEDFFFFFF, clip);
      if (back) i->closed = false;
    }
    add(d.under, {o}, (p.lit ? 9 : 6) * u, p.lit ? GOLD : WHITE);
    if (move || p.kind == P_BACK) continue;
    // the label: pen strokes, leaning, white on a dark edge
    const float cap = p.z * 0.70f, pen = 0.25f, step = pen + 0.13f;
    float w = -step;
    for (const char* c = words[p.kind]; *c; c++)
      for (const Glyph& gl : GLYPHS)
        if (gl.ch == *c) w += gl.w + step;
    const float mid = p.row ? (p.x + p.s + p.h * 0.42f + p.h * 0.34f + p.x + p.w) / 2 : p.x + p.w / 2 + p.s * 0.3f;
    const float base = p.row ? p.y + p.h / 2 + cap / 2 : p.y + p.h - 17 * u - cap * 0.125f;
    float at = mid - (w + 0.2f) * cap / 2;
    std::vector<Loop> lines;
    for (const char* c = words[p.kind]; *c; c++)
      for (const Glyph& gl : GLYPHS)
        if (gl.ch == *c) {
          for (Loop a : loops_of(gl.lines)) {
            for (Pnt& q : a) q = {at + (q.x + (1 - q.y) * 0.2f) * cap, base - (1 - q.y) * cap};
            lines.push_back(std::move(a));
          }
          at += (gl.w + step) * cap;
        }
    add(d.under, lines, pen * cap + p.z * 0.17f, 0xFF1A1430)->closed = false;
    add(d.under, lines, pen * cap, WHITE)->closed = false;
  }
  return d;
}

// ---- the picture (the desktop's; Android's Canvas draws the same shapes)
struct Picture {
  int x = 0, y = 0, w = 0, h = 0;  // where it goes in the window
  std::vector<uint32_t> px;        // ARGB, straight alpha
};
namespace look_detail {
struct Mask {
  int w, h;
  std::vector<float> a;
};
inline void fill_mask(Mask& m, const std::vector<Loop>& loops, float ox, float oy) {
  constexpr int SUB = 5;
  std::vector<float> xs;
  for (int y = 0; y < m.h; y++)
    for (int k = 0; k < SUB; k++) {
      const float Y = oy + y + (k + 0.5f) / SUB;
      xs.clear();
      for (const Loop& l : loops)
        for (size_t i = 0, j = l.size() - 1; i < l.size(); j = i++)
          if ((l[i].y > Y) != (l[j].y > Y)) xs.push_back((l[j].x - l[i].x) * (Y - l[i].y) / (l[j].y - l[i].y) + l[i].x - ox);
      std::sort(xs.begin(), xs.end());
      for (size_t i = 0; i + 1 < xs.size(); i += 2) {
        const float a = std::max(xs[i], 0.0f), b = std::min(xs[i + 1], float(m.w));
        if (b <= a) continue;
        const int p = int(a), q = std::min(int(b), m.w - 1);
        float* line = &m.a[size_t(y) * m.w];
        if (p == q) {
          line[p] += (b - a) / SUB;
          continue;
        }
        line[p] += (p + 1 - a) / SUB, line[q] += (b - q) / SUB;
        for (int x = p + 1; x < q; x++) line[x] += 1.0f / SUB;
      }
    }
}
inline void pen_mask(Mask& m, const Shape& s, float ox, float oy) {
  const float r = s.pen / 2;
  for (const Loop& l : s.loops) {
    const size_t n = l.size(), segs = s.closed ? n : n - 1;
    for (size_t i = 0; i < segs; i++) {
      const Pnt a{l[i].x - ox, l[i].y - oy}, b{l[(i + 1) % n].x - ox, l[(i + 1) % n].y - oy};
      const float dx = b.x - a.x, dy = b.y - a.y, q = dx * dx + dy * dy;
      const int x0 = std::max(0, int(std::min(a.x, b.x) - r - 1)), x1 = std::min(m.w - 1, int(std::max(a.x, b.x) + r + 1));
      const int y0 = std::max(0, int(std::min(a.y, b.y) - r - 1)), y1 = std::min(m.h - 1, int(std::max(a.y, b.y) + r + 1));
      for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
          const float px = x + 0.5f - a.x, py = y + 0.5f - a.y;
          const float t = q > 0 ? std::clamp((px * dx + py * dy) / q, 0.f, 1.f) : 0;
          const float ex = px - t * dx, ey = py - t * dy, far = r + 0.5f;
          const float e = ex * ex + ey * ey;
          if (e >= far * far) continue;
          float& v = m.a[size_t(y) * m.w + x];
          v = std::max(v, std::min(1.0f, far - std::sqrt(e)));
        }
    }
  }
}
inline Mask mask_of(const Shape& s, int x, int y, int w, int h) {
  Mask m{w, h, std::vector<float>(size_t(w) * h, 0.f)};
  s.pen > 0 ? pen_mask(m, s, float(x), float(y)) : fill_mask(m, s.loops, float(x), float(y));
  return m;
}
inline void box_of(const std::vector<Shape>& shapes, float* b) {
  for (const Shape& s : shapes)
    for (const Loop& l : s.loops)
      for (const Pnt& p : l) {
        const float r = s.pen / 2 + 1;
        b[0] = std::min(b[0], p.x - r), b[1] = std::min(b[1], p.y - r), b[2] = std::max(b[2], p.x + r), b[3] = std::max(b[3], p.y + r);
      }
}
inline void blend(uint32_t& to, float r, float g, float b, float a) {
  if (a <= 0) return;
  const float ba = (to >> 24) / 255.0f, o = a + ba * (1 - a);
  auto mix = [&](float c, int shift) { return uint32_t((c * a + (to >> shift & 255) * ba * (1 - a)) / o + 0.5f) << shift; };
  to = uint32_t(o * 255 + 0.5f) << 24 | mix(r, 16) | mix(g, 8) | mix(b, 0);
}
}  // namespace look_detail

inline Picture paint_look(const std::vector<Shape>& shapes, const DsBox& top) {
  using namespace look_detail;
  Picture out;
  if (shapes.empty()) return out;
  float b[4] = {1e9f, 1e9f, -1e9f, -1e9f};
  box_of(shapes, b);
  out.x = std::max(int(b[0]), top.x), out.y = std::max(int(b[1]), top.y);
  out.w = std::min(int(b[2]) + 1, top.x + top.w) - out.x, out.h = std::min(int(b[3]) + 1, top.y + top.h) - out.y;
  if (out.w <= 0 || out.h <= 0) return Picture{};
  out.px.assign(size_t(out.w) * out.h, 0);
  for (const Shape& s : shapes) {
    float q[4] = {1e9f, 1e9f, -1e9f, -1e9f};
    box_of({s}, q);
    const int x0 = std::max(int(q[0]), out.x), y0 = std::max(int(q[1]), out.y);
    const int w = std::min(int(q[2]) + 1, out.x + out.w) - x0, h = std::min(int(q[3]) + 1, out.y + out.h) - y0;
    if (w <= 0 || h <= 0) continue;
    const Mask m = mask_of(s, x0, y0, w, h);
    const Mask c = s.clip >= 0 ? mask_of(shapes[size_t(s.clip)], x0, y0, w, h) : Mask{0, 0, {}};
    const float gx = s.g1.x - s.g0.x, gy = s.g1.y - s.g0.y, gq = gx * gx + gy * gy;
    auto ch = [](uint32_t v, int shift) { return float(v >> shift & 255); };
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        float a = m.a[size_t(y) * w + x];
        if (a <= 0) continue;
        if (s.clip >= 0) a *= c.a[size_t(y) * w + x];
        const float t = gq > 0 ? std::clamp(((x0 + x + 0.5f - s.g0.x) * gx + (y0 + y + 0.5f - s.g0.y) * gy) / gq, 0.f, 1.f) : 0;
        auto at = [&](int shift) { return ch(s.c0, shift) * (1 - t) + ch(s.c1, shift) * t; };
        blend(out.px[size_t(y0 - out.y + y) * out.w + size_t(x0 - out.x + x)], at(16), at(8), at(0), std::min(a, 1.0f) * at(24) / 255);
      }
  }
  return out;
}

// One lifted text or type chip at its size in the window (w x h, ARGB, straight alpha): sampled smoothly (Catmull-Rom),
// then the letters cut sharp at that size.
inline std::vector<uint32_t> lift_art(const Frame& f, const Lift& l, int w, int h) {
  std::vector<uint32_t> out(size_t(w) * h, 0);
  const int x0 = int(l.x) - 2, y0 = int(l.y) - 2, W = int(l.w) + 5, H = int(l.h) + 5;
  // the source, once: ink for a text, and its colours
  std::vector<float> src(size_t(W) * H * 4, 0.f);
  const Polarity pol = polarity(f, l.kind, l.bar);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      const int X = std::clamp(x0 + x, 0, LAYOUT_TOUCH_W - 1), Y = std::clamp(y0 + y, 0, LAYOUT_TOUCH_H - 1);
      int r, g, b;
      f.at(X, Y, r, g, b);
      float* p = &src[(size_t(y) * W + x) * 4];
      p[0] = l.kind == LIFT_CHIP ? 0 : ink(l.kind, f, l.bar, X, Y, pol), p[1] = float(r), p[2] = float(g), p[3] = float(b);
    }
  auto weights = [](float t, float* v) {
    v[0] = ((-t + 2) * t - 1) * t / 2, v[1] = ((3 * t - 5) * t * t + 2) / 2, v[2] = ((-3 * t + 4) * t + 1) * t / 2, v[3] = (t - 1) * t * t / 2;
  };
  for (int y = 0; y < h; y++) {
    const float sy = (y + 0.5f) / h * l.h + (l.y - y0) - 0.5f;
    const int iy = int(sy);
    float wy[4];
    weights(sy - iy, wy);
    for (int x = 0; x < w; x++) {
      const float sx = (x + 0.5f) / w * l.w + (l.x - x0) - 0.5f;
      const int ix = int(sx);
      float wx[4], v[4] = {};
      weights(sx - ix, wx);
      for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
          const float* p = &src[(size_t(std::clamp(iy - 1 + j, 0, H - 1)) * W + std::clamp(ix - 1 + i, 0, W - 1)) * 4];
          for (int c = 0; c < 4; c++) v[c] += p[c] * wx[i] * wy[j];
        }
      float a, R = 255, G = 255, B = 255;
      if (l.kind == LIFT_CHIP) {  // the type's own chip, inside its rounded end
        const float hw = w * 0.474f, hh = h * 0.43f, cx = w * 0.495f, cy = h * 0.485f;
        const float qx = std::max(std::fabs(x + 0.5f - cx) - (hw - hh), 0.f), qy = y + 0.5f - cy;
        a = std::clamp(hh - std::sqrt(qx * qx + qy * qy) + 0.5f, 0.f, 1.f), R = v[1], G = v[2], B = v[3];
      } else {
        const float lo = l.kind == LIFT_EFFECT ? 100 : 112, hi = l.kind == LIFT_EFFECT ? 180 : 205;
        a = std::clamp((v[0] - lo) / (hi - lo), 0.f, 1.f), a = a * a * (3 - 2 * a);
        if (l.kind == LIFT_EFFECT) {
          const float mx = std::max({v[1], v[2], v[3], 1.f});
          R = v[1] * 255 / mx, G = v[2] * 255 / mx, B = v[3] * 255 / mx;
        }
      }
      if (a <= 0.003f) continue;
      auto ch = [](float c) { return uint32_t(std::clamp(c, 0.f, 255.f) + 0.5f); };
      out[size_t(y) * w + x] = uint32_t(a * 255 + 0.5f) << 24 | ch(R) << 16 | ch(G) << 8 | ch(B);
    }
  }
  return out;
}
inline void paste_lift(Picture& to, const Frame& f, const Lift& l) {
  const int w = std::max(1, int(l.dw + 0.5f)), h = std::max(1, int(l.dh + 0.5f)), X = int(l.dx + 0.5f) - to.x, Y = int(l.dy + 0.5f) - to.y;
  const std::vector<uint32_t> art = lift_art(f, l, w, h);
  for (int y = std::max(0, -Y); y < h && Y + y < to.h; y++)
    for (int x = std::max(0, -X); x < w && X + x < to.w; x++)
      if (const uint32_t p = art[size_t(y) * w + x])
        look_detail::blend(to.px[size_t(Y + y) * to.w + size_t(X + x)], float(p >> 16 & 255), float(p >> 8 & 255), float(p & 255), (p >> 24) / 255.0f);
}

}  // namespace usum
}  // namespace n3ds

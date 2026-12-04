// GPL-3.0. 3DS LAYOUT for the desktop host's 3DS games: where the top screen (400 x 240) and the touch screen
// (320 x 240) go in the window, in output pixels. The DS layouts' shapes (ds_layout.h, whose boxes and fit it uses) for
// the 3DS's own sizes; the wing layouts come with the 3DS companion. Pure, so test_layout.cpp checks every layout on
// every window shape.
#pragma once
#include <algorithm>

#include "../dsperate/ds_layout.h"

namespace n3ds {

constexpr int LAYOUT_TOP_W = 400, LAYOUT_TOP_H = 240, LAYOUT_TOUCH_W = 320, LAYOUT_TOUCH_H = 240;

// Saved by number in n3ds-settings.ini (layout=N): append new layouts, never renumber.
enum Layout { L_BOTH = 0, L_ONE = 1, L_PIP = 2, L_LARGE = 3, L_STACKED = 4, L_SIDE = 5, L_COUNT = 6 };

inline const char* layout_name(int layout) {
  static const char* const names[] = {"BOTH SCREENS", "ONE SCREEN", "PICTURE IN PICTURE", "LARGE + SMALL", "STACKED",
                                      "SIDE BY SIDE"};
  return names[std::clamp(layout, 0, L_COUNT - 1)];
}

struct Placement {
  DsBox top, touch;         // a box of zero size isn't drawn
  bool touchFloats = false;  // the touch screen sits over the dimmed top screen
  bool inset = false;        // the small screen sits inside the large one's picture (framed)
  int used = L_BOTH;         // the layout drawn, after a fallback
};

namespace detail {
inline DsBox top_fit(int x, int y, int w, int h, bool whole = true) {
  return ds_fit(x, y, w, h, LAYOUT_TOP_W, LAYOUT_TOP_H, whole);
}
inline DsBox touch_fit(int x, int y, int w, int h, bool whole = true) {
  return ds_fit(x, y, w, h, LAYOUT_TOUCH_W, LAYOUT_TOUCH_H, whole);
}
// The touch screen floating over the middle of the window, three quarters of it at most.
inline DsBox floating(int ow, int oh) { return touch_fit(ow / 8, oh / 8, ow - ow / 4, oh - oh / 4, false); }
// STACKED: the top screen over the touch screen, the touch screen centred under it (the 3DS's own shape).
inline void stacked(int ow, int oh, Placement& p) {
  DsBox both = ds_fit(0, 0, ow, oh, LAYOUT_TOP_W, LAYOUT_TOP_H + LAYOUT_TOUCH_H);
  int h = both.h / 2, tw = both.w * LAYOUT_TOUCH_W / LAYOUT_TOP_W;
  p.top = {both.x, both.y, both.w, h};
  p.touch = {both.x + (both.w - tw) / 2, both.y + h, tw, both.h - h};
}
// SIDE BY SIDE: the top screen left of the touch screen, both the same height.
inline void side(int ow, int oh, Placement& p) {
  DsBox both = ds_fit(0, 0, ow, oh, LAYOUT_TOP_W + LAYOUT_TOUCH_W, LAYOUT_TOP_H);
  int tw = both.w * LAYOUT_TOP_W / (LAYOUT_TOP_W + LAYOUT_TOUCH_W);
  p.top = {both.x, both.y, tw, both.h};
  p.touch = {both.x + tw, both.y, both.w - tw, both.h};
}
}  // namespace detail

// layout: the player's pick. swapped: SWAP SCREENS (ONE SCREEN shows the touch screen, PICTURE IN PICTURE and
// LARGE + SMALL make it the large one, the two-screen layouts trade places). touchWanted: the touch screen was asked
// for (by hand, or the controller's stylus is out), which floats it over a ONE SCREEN game.
inline Placement place(int layout, int ow, int oh, bool swapped, bool touchWanted) {
  using namespace detail;
  Placement p;
  p.used = std::clamp(layout, 0, L_COUNT - 1);
  if (ow <= 0 || oh <= 0) return p;
  if (p.used == L_BOTH) {
    // Whichever of STACKED and SIDE BY SIDE shows the screens larger on this window.
    Placement a, b;
    stacked(ow, oh, a);
    side(ow, oh, b);
    p.used = a.top.w >= b.top.w ? L_STACKED : L_SIDE;
  }
  if (p.used == L_SIDE && oh > ow) p.used = L_STACKED;
  switch (p.used) {
    case L_ONE:
      if (swapped) {
        p.touch = touch_fit(0, 0, ow, oh);
      } else {
        p.top = top_fit(0, 0, ow, oh);
        if (touchWanted) p.touch = floating(ow, oh), p.touchFloats = true;
      }
      break;
    case L_PIP: {
      if (touchWanted && !swapped) {
        p.top = top_fit(0, 0, ow, oh);
        p.touch = floating(ow, oh);
        p.touchFloats = true;
        break;
      }
      // The small screen in the large one's bottom right corner, 28% of its width.
      DsBox big = swapped ? touch_fit(0, 0, ow, oh) : top_fit(0, 0, ow, oh);
      int w = std::max(64, big.w * 28 / 100), h = swapped ? w * LAYOUT_TOP_H / LAYOUT_TOP_W : w * 3 / 4,
          m = std::max(4, big.w / 64);
      DsBox small{big.x + big.w - w - m, big.y + big.h - h - m, w, h};
      if (swapped) p.touch = big, p.top = small;
      else p.top = big, p.touch = small;
      p.inset = true;
      break;
    }
    case L_LARGE: {
      // The large screen four fifths of the width, the small one beside it, level with its bottom.
      if (!swapped) {
        DsBox both = ds_fit(0, 0, ow, oh, LAYOUT_TOP_W * 5 / 4, LAYOUT_TOP_H, false);
        int bw = both.w * 4 / 5, sw = both.w - bw, sh = sw * 3 / 4;
        p.top = {both.x, both.y, bw, both.h};
        p.touch = {both.x + bw, both.y + both.h - sh, sw, sh};
      } else {
        // The touch screen large (4:3), the top screen (5:3) a fifth of the width beside it.
        DsBox both = ds_fit(0, 0, ow, oh, LAYOUT_TOUCH_W * 5 / 4, LAYOUT_TOUCH_H, false);
        int bw = both.w * 4 / 5, sw = both.w - bw, sh = sw * LAYOUT_TOP_H / LAYOUT_TOP_W;
        p.touch = {both.x, both.y, bw, both.h};
        p.top = {both.x + bw, both.y + both.h - sh, sw, sh};
      }
      break;
    }
    case L_STACKED:
    case L_SIDE: {
      if (p.used == L_STACKED) stacked(ow, oh, p);
      else side(ow, oh, p);
      if (swapped) {
        // The touch screen where the top one was, each at its own shape in the other's room.
        DsBox topRoom = p.top, touchRoom = p.touch;
        p.touch = touch_fit(topRoom.x, topRoom.y, topRoom.w, topRoom.h, false);
        p.top = top_fit(touchRoom.x, touchRoom.y, touchRoom.w, touchRoom.h, false);
      }
      break;
    }
  }
  return p;
}

// R3's tap (or the HOTKEYS' LAYOUT NEXT / BACK): the next or previous layout.
inline int layout_step(int current, int step) {
  return ((std::clamp(current, 0, L_COUNT - 1) + step) % L_COUNT + L_COUNT) % L_COUNT;
}

// A window point on the touch screen as drawn, in the touch screen's pixels (0..319, 0..239); clamp keeps a drag that
// leaves it on its edge.
inline bool touch_at(const DsBox& touch, int px, int py, bool clamp, int& x, int& y) {
  if (!touch.shown() || (!clamp && !touch.contains(px, py))) return false;
  x = std::clamp((px - touch.x) * LAYOUT_TOUCH_W / touch.w, 0, LAYOUT_TOUCH_W - 1);
  y = std::clamp((py - touch.y) * LAYOUT_TOUCH_H / touch.h, 0, LAYOUT_TOUCH_H - 1);
  return true;
}

// A touch screen point back in the window (the stylus marker).
inline void touch_to_window(const DsBox& touch, int x, int y, int& wx, int& wy) {
  wx = touch.x + x * touch.w / LAYOUT_TOUCH_W;
  wy = touch.y + y * touch.h / LAYOUT_TOUCH_H;
}

}  // namespace n3ds

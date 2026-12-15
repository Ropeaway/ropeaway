// GPL-3.0. 3DS LAYOUT for the desktop host's 3DS games: where the top screen (400 x 240) and the touch screen
// (320 x 240) go in the window, in output pixels. The DS layouts' shapes (ds_layout.h, whose boxes and fit it uses) for
// the 3DS's own sizes, the wing layouts (TOUCH IN WING, WINGS) with the 3DS companion's panels beside the top screen.
// Pure, so test_layout.cpp checks every layout on every window shape.
#pragma once
#include <algorithm>
#include <cstdint>

#include "../dsperate/ds_layout.h"

namespace n3ds {

constexpr int LAYOUT_TOP_W = 400, LAYOUT_TOP_H = 240, LAYOUT_TOUCH_W = 320, LAYOUT_TOUCH_H = 240;

// Saved by number in n3ds-settings.ini (layout=N): append new layouts, never renumber.
enum Layout { L_BOTH = 0, L_ONE = 1, L_PIP = 2, L_LARGE = 3, L_STACKED = 4, L_SIDE = 5, L_WING = 6, L_WINGS = 7, L_COUNT = 8 };

inline const char* layout_name(int layout) {
  static const char* const names[] = {"BOTH SCREENS", "ONE SCREEN", "PICTURE IN PICTURE", "LARGE + SMALL", "STACKED",
                                      "SIDE BY SIDE", "TOUCH IN WING", "WINGS"};
  return names[std::clamp(layout, 0, L_COUNT - 1)];
}

struct Placement {
  DsBox top, touch;         // a box of zero size isn't drawn
  bool touchFloats = false;  // the touch screen sits over the dimmed top screen
  bool inset = false;        // the small screen sits inside the large one's picture (framed)
  int used = L_BOTH;         // the layout drawn, after a fallback
  // The companion's panels in the wings (TOUCH IN WING, WINGS): panel[0] the party, panel[1] the trainer's facts.
  DsBox panel[2];
  // ONE SCREEN's side panel: the touch screen, live and small, in the room right of the top screen (a TV's bars), level
  // with its bottom, when that room takes it at half its size or more (DexNav, AreaNav, the PSS, the Rotom Dex map).
  DsBox side;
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
// The top screen centred with a wing on each side at least `num / den` of its width: the largest whole scale from 3x
// up that leaves them, else (a small window) as large as fits, whatever the scale. Zero size: no room (a wing under
// 96 pixels, or a top screen under its own size).
// The 3DS's top screen is wide (5:3), so on a 16:9 screen the wings take room from its height: WINGS asks a tenth a side
// (4x on 1920 x 1080 and 1920 x 1200, wings of 160), TOUCH IN WING a quarter (3x on those, the touch screen 360 across).
inline DsBox winged_top(int ow, int oh, int num, int den) {
  const auto roomy = [&](int w) { return (ow - w) / 2 * den >= w * num && (ow - w) / 2 >= 96; };
  for (int s = std::min(ow / LAYOUT_TOP_W, oh / LAYOUT_TOP_H); s >= 3; s--) {
    const int w = LAYOUT_TOP_W * s, h = LAYOUT_TOP_H * s;
    if (roomy(w)) return {(ow - w) / 2, (oh - h) / 2, w, h};
  }
  int w = std::min(oh * LAYOUT_TOP_W / LAYOUT_TOP_H, int(int64_t(ow) * den / (den + 2 * num)));
  if (w < LAYOUT_TOP_W || !roomy(w)) return {};
  const int h = w * LAYOUT_TOP_H / LAYOUT_TOP_W;
  return {(ow - w) / 2, (oh - h) / 2, w, h};
}
}  // namespace detail

// layout: the player's pick. swapped: SWAP SCREENS (ONE SCREEN shows the touch screen, PICTURE IN PICTURE and
// LARGE + SMALL make it the large one, the two-screen layouts trade places, WINGS floats the touch screen in).
// touchWanted: the touch screen was asked for (by hand, or the controller's stylus is out), which floats it over a
// ONE SCREEN or WINGS game.
// TOUCH GROWS (n3ds-settings.ini touchgrow=): how TOUCH IN WING's touch screen grows when it's wanted.
enum TouchGrow { GROW_OVER = 0, GROW_BESIDE = 1, GROW_COUNT = 2 };
inline const char* touch_grow_name(int grow) { return grow == GROW_BESIDE ? "BESIDE THE GAME" : "OVER THE GAME"; }

// room: WING ROOM (ds_layout.h's DS_WING_ROOM_*), for TOUCH IN WING only: GAME FIRST gives the top screen WINGS'
// size (wings a tenth of its width, the touch screen small in one until a tap grows it), BALANCED and WINGS FIRST
// wings a quarter (the touch screen readable in its wing), AUTO GAME FIRST when that top screen fills four fifths of
// the height (1920 x 1080 and 1920 x 1200 both), else BALANCED.
inline Placement place(int layout, int ow, int oh, bool swapped, bool touchWanted, int grow = GROW_OVER,
                       int room = DS_WING_ROOM_BALANCED) {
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
  // Fallbacks: TOUCH IN WING without wings a quarter of the top screen's width is PICTURE IN PICTURE, WINGS without
  // wings a tenth is ONE SCREEN.
  DsBox winged;
  if (p.used == L_WING) {
    const DsBox gameFirst = winged_top(ow, oh, 1, 10);
    const bool big = room == DS_WING_ROOM_GAME_FIRST ||
                     (room == DS_WING_ROOM_AUTO && gameFirst.shown() && gameFirst.h * 5 >= oh * 4);
    winged = big && gameFirst.shown() ? gameFirst : winged_top(ow, oh, 1, 4);
    if (!winged.shown()) p.used = L_PIP;
  }
  if (p.used == L_WINGS && !(winged = winged_top(ow, oh, 1, 10)).shown()) p.used = L_ONE;
  if (p.used == L_SIDE && oh > ow) p.used = L_STACKED;
  switch (p.used) {
    case L_WING: {
      // The top screen centred, the touch screen filling the right wing level with its bottom, the party in the left
      // wing and the trainer's facts over the touch screen. SWAP SCREENS: the touch screen in the middle, as large as
      // the top screen's room lets it, and the top screen in the wing. touchWanted (a tap on the touch screen in its
      // wing, L2, the stylus): the touch screen grows over everything, dimmed under it, until a tap outside it.
      const int wing = std::min(winged.x, ow - winged.x - winged.w);
      const DsBox touch = touch_fit(winged.x + winged.w, winged.y, wing, winged.h, false);
      const DsBox inWing{touch.x, winged.y + winged.h - touch.h, touch.w, touch.h};
      if (swapped) {
        p.touch = touch_fit(winged.x, winged.y, winged.w, winged.h, false);
        const DsBox small = top_fit(winged.x + winged.w, 0, wing, oh, false);
        p.top = {small.x, winged.y + winged.h - small.h, small.w, small.h};
      } else {
        p.top = winged;
        p.touch = inWing;
      }
      // The panels: the left wing whole, the right one over the small screen when that leaves a quarter of the height.
      p.panel[0] = {0, 0, winged.x, oh};
      const int under = swapped ? p.top.y : p.touch.y;
      if (under >= oh / 4) p.panel[1] = {winged.x + winged.w, 0, ow - winged.x - winged.w, under};
      if (touchWanted && !swapped && grow == GROW_BESIDE) {
        // BESIDE THE GAME: the top screen a tenth smaller, moved left against a narrower party wing, and the touch
        // screen in all the room right of it, both on the top screen's middle line; nothing dimmed, the facts go.
        const int partyW = std::max(96, ow / 12), topW = winged.w * 9 / 10, topH = topW * LAYOUT_TOP_H / LAYOUT_TOP_W;
        const int mid = winged.y + winged.h / 2;
        const DsBox big = touch_fit(partyW + topW, 0, ow - partyW - topW, oh, false);
        if (big.w > p.touch.w) {
          p.top = {partyW, mid - topH / 2, topW, topH};
          p.touch = {big.x, std::clamp(mid - big.h / 2, 0, oh - big.h), big.w, big.h};
          p.panel[0] = {0, 0, partyW, oh};
          p.panel[1] = {};
          break;
        }
      }
      if (touchWanted && !swapped) p.touch = floating(ow, oh), p.touchFloats = true;
      break;
    }
    case L_WINGS:
      // ONE SCREEN with the companion's panels in both wings; the touch screen floats in over everything when it's
      // wanted (or SWAP SCREENS asks for it).
      p.top = winged;
      p.panel[0] = {0, 0, winged.x, oh};
      p.panel[1] = {winged.x + winged.w, 0, ow - winged.x - winged.w, oh};
      if (touchWanted || swapped) p.touch = floating(ow, oh), p.touchFloats = true;
      break;
    case L_ONE:
      if (swapped) {
        p.touch = touch_fit(0, 0, ow, oh);
      } else {
        p.top = top_fit(0, 0, ow, oh);
        if (touchWanted) {
          p.touch = floating(ow, oh), p.touchFloats = true;
        } else if (const int room = ow - p.top.x - p.top.w; room >= LAYOUT_TOUCH_W / 2) {
          const DsBox s = touch_fit(p.top.x + p.top.w, p.top.y, room, p.top.h, false);
          if (s.w >= LAYOUT_TOUCH_W / 2) p.side = {s.x, p.top.y + p.top.h - s.h, s.w, s.h};
        }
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

// L2 / Tab, the touch screen in or out: a tap toggles it, a hold peeks (in while held, out again on letting go), for
// the screens X / Y and Omega Ruby / Alpha Sapphire keep on the touch screen outside a battle (PlayNav, DexNav, PSS).
struct TouchPeek {
  static constexpr long long HOLD = 20;  // frames held (a third of a second) that make it a peek, not a tap
  long long at = -1;                     // the frame of the press still held, -1 none
  bool wasIn = false;                    // the touch screen was in before that press
  // The press: the touch screen's new state (toggled).
  bool press(long long frame, bool in) {
    at = frame, wasIn = in;
    return !in;
  }
  // The let-go: the touch screen's state after it (out again after a peek that brought it in).
  bool release(long long frame, bool in) {
    const bool peeked = at >= 0 && frame - at >= HOLD && !wasIn && in;
    at = -1;
    return peeked ? false : in;
  }
};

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

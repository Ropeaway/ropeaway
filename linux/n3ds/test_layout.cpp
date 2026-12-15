// GPL-3.0. Every 3DS LAYOUT on every window shape: inside the window, each screen at its own shape (5:3 top, 4:3
// touch), no overlaps but the ones meant, and the touch screen's pixels mapped both ways.
#include "n3ds_layout.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string_view>

using namespace n3ds;

static void inside(const DsBox& b, int ow, int oh, int sw, int sh) {
  if (!b.shown()) return;
  assert(b.x >= 0 && b.y >= 0 && b.x + b.w <= ow && b.y + b.h <= oh);
  assert(std::abs(b.w * sh - b.h * sw) <= 2 * (sw + sh));  // its own shape, give or take rounding
}
static bool overlap(const DsBox& a, const DsBox& b) {
  return a.shown() && b.shown() && a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

int main() {
  const int sizes[][2] = {{1920, 1080}, {1280, 800}, {1024, 768}, {800, 1280}, {640, 480},
                          {2560, 1080}, {1280, 720}, {400, 480},  {3840, 2160}, {1920, 1200}};
  for (auto& s : sizes)
    for (int layout = 0; layout < L_COUNT; layout++)
      for (int swapped = 0; swapped < 2; swapped++)
        for (int want = 0; want < 2; want++)
        for (int grow = 0; grow < GROW_COUNT; grow++)
        for (int room = 0; room < 4; room++) {
          const Placement p = place(layout, s[0], s[1], swapped, want, grow, room);
          const bool beside = p.used == L_WING && want && !swapped && grow == GROW_BESIDE && !p.touchFloats;
          inside(p.top, s[0], s[1], LAYOUT_TOP_W, LAYOUT_TOP_H);
          inside(p.touch, s[0], s[1], LAYOUT_TOUCH_W, LAYOUT_TOUCH_H);
          assert(p.used != L_BOTH);  // BOTH SCREENS is always one of STACKED and SIDE BY SIDE
          assert(p.top.shown() || p.touch.shown());
          if (!p.inset && !p.touchFloats) assert(!overlap(p.top, p.touch));
          if (p.inset) assert(overlap(p.top, p.touch));
          if (p.touchFloats) assert(p.top.shown() && p.touch.shown() && (p.used == L_WINGS ? swapped || want : !swapped && want));
          // The wing layouts: the top screen (or, swapped, the touch screen) centred, the panels in the wings beside
          // it, inside the window and clear of both screens.
          if (p.used == L_WING || p.used == L_WINGS) {
            const DsBox& middle = p.used == L_WING && swapped ? p.touch : p.top;
            if (!beside) assert(std::abs(middle.x * 2 + middle.w - s[0]) <= 1);
            assert(p.panel[0].shown());
            if (p.used == L_WINGS) assert(p.panel[1].shown());
            if (p.used == L_WING) assert(p.top.shown() && p.touch.shown() && p.touchFloats == (want && !swapped && !beside));
            if (beside) assert(!overlap(p.top, p.touch) && p.touch.x >= p.top.x + p.top.w);
            for (const DsBox& panel : p.panel) {
              if (!panel.shown()) continue;
              assert(panel.x >= 0 && panel.y >= 0 && panel.x + panel.w <= s[0] && panel.y + panel.h <= s[1]);
              assert(!overlap(panel, p.top));
              if (!p.touchFloats) assert(!overlap(panel, p.touch));
            }
          } else {
            assert(!p.panel[0].shown() && !p.panel[1].shown());
          }
          if (p.used == L_STACKED || p.used == L_SIDE || p.used == L_LARGE || p.used == L_PIP)
            assert(p.top.shown() && p.touch.shown());
          // ONE SCREEN: one screen unless the touch screen is wanted over the top one.
          if (p.used == L_ONE) assert(swapped ? !p.top.shown() && p.touch.shown() : p.top.shown() && p.touch.shown() == bool(want));
          // SIDE BY SIDE never on a tall window.
          if (s[1] > s[0]) assert(p.used != L_SIDE);
          // The large screen is the one asked for.
          if (p.used == L_LARGE || (p.used == L_PIP && !p.touchFloats))
            assert(swapped ? p.touch.w > p.top.w : p.top.w > p.touch.w);
          // Touch points: every corner of the drawn screen maps inside 320 x 240, and back near where it was.
          if (p.touch.shown()) {
            int x = 0, y = 0, wx = 0, wy = 0;
            assert(touch_at(p.touch, p.touch.x, p.touch.y, false, x, y) && x == 0 && y == 0);
            assert(touch_at(p.touch, p.touch.x + p.touch.w - 1, p.touch.y + p.touch.h - 1, false, x, y));
            // (a screen drawn smaller than its own pixels skips some: the last drawn pixel is within one step of the edge)
            assert(x >= LAYOUT_TOUCH_W - 1 - (LAYOUT_TOUCH_W + p.touch.w - 1) / p.touch.w);
            assert(y >= LAYOUT_TOUCH_H - 1 - (LAYOUT_TOUCH_H + p.touch.h - 1) / p.touch.h);
            assert(!touch_at(p.touch, p.touch.x - 1, p.touch.y, false, x, y));
            assert(touch_at(p.touch, p.touch.x - 50, p.touch.y + p.touch.h + 50, true, x, y) && x == 0 &&
                   y == LAYOUT_TOUCH_H - 1);
            touch_to_window(p.touch, 160, 120, wx, wy);
            assert(touch_at(p.touch, wx, wy, false, x, y) && std::abs(x - 160) <= 1 + LAYOUT_TOUCH_W / p.touch.w &&
                   std::abs(y - 120) <= 1 + LAYOUT_TOUCH_H / p.touch.h);
          }
        }
  // BOTH SCREENS: stacked on a 4:3 or tall window, side by side on an ultrawide one.
  assert(place(L_BOTH, 1024, 768, false, false).used == L_STACKED);
  assert(place(L_BOTH, 800, 1280, false, false).used == L_STACKED);
  assert(place(L_BOTH, 2560, 1080, false, false).used == L_SIDE);
  // Whole scales from 3x up: 4K stacks the screens at 4x (4.5 fits), keeping every pixel the same size.
  const Placement big = place(L_STACKED, 3840, 2160, false, false);
  assert(big.top.w == 1600 && big.top.h == 960 && big.touch.w == 1280);
  // WINGS: 4x between wings of 160 on the OneXPlayer's 1920 x 1200 and on 1920 x 1080; TOUCH IN WING 3x, the touch
  // screen filling the right wing (360 across) level with the top screen's bottom.
  for (const int oh : {1080, 1200}) {
    const Placement wings = place(L_WINGS, 1920, oh, false, false);
    assert(wings.used == L_WINGS && wings.top.w == 1600 && wings.top.x == 160 && wings.panel[1].w == 160);
    const Placement wing = place(L_WING, 1920, oh, false, false);
    assert(wing.used == L_WING && wing.top.w == 1200 && wing.touch.w == 360 && wing.touch.x == 1560);
    assert(wing.touch.y + wing.touch.h == wing.top.y + wing.top.h && wing.panel[1].h == wing.touch.y);
  }
  // TOUCH IN WING with the touch screen wanted: it grows from its wing to the middle, over the dimmed game.
  {
    const Placement grown = place(L_WING, 1920, 1200, false, true);
    assert(grown.touchFloats && grown.touch.w > 360 && std::abs(grown.touch.x * 2 + grown.touch.w - 1920) <= 1);
    assert(grown.top.w == 1200 && grown.panel[0].shown());
  }
  // BESIDE THE GAME on 1920 x 1200: the top screen 1080 across after a party wing of 160, the touch screen 680 x 510
  // beside it, both on one middle line.
  {
    const Placement b = place(L_WING, 1920, 1200, false, true, GROW_BESIDE);
    assert(!b.touchFloats && b.top.x == 160 && b.top.w == 1080 && b.touch.x == 1240 && b.touch.w == 680 && b.touch.h == 510);
    assert(std::abs((b.top.y + b.top.h / 2) - (b.touch.y + b.touch.h / 2)) <= 1 && !b.panel[1].shown());
  }
  // WING ROOM: GAME FIRST (and AUTO on 1920 x 1080 / 1920 x 1200) gives TOUCH IN WING WINGS' 4x top screen, the touch
  // screen 160 across in its wing; BALANCED keeps 3x and 360.
  for (const int oh : {1080, 1200}) {
    for (const int room : {DS_WING_ROOM_GAME_FIRST, DS_WING_ROOM_AUTO}) {
      const Placement g = place(L_WING, 1920, oh, false, false, GROW_OVER, room);
      assert(g.used == L_WING && g.top.w == 1600 && g.top.x == 160 && g.touch.w == 160 && g.touch.x == 1760);
      const Placement grown = place(L_WING, 1920, oh, false, true, GROW_BESIDE, room);
      assert(!grown.touchFloats && grown.touch.w > 160 && !overlap(grown.top, grown.touch));
    }
    assert(place(L_WING, 1920, oh, false, false, GROW_OVER, DS_WING_ROOM_BALANCED).top.w == 1200);
  }
  // AUTO on a 4:3 window: GAME FIRST's top screen would be short of four fifths of the height, so BALANCED.
  assert(place(L_WING, 1024, 768, false, false, GROW_OVER, DS_WING_ROOM_AUTO).top.w ==
         place(L_WING, 1024, 768, false, false, GROW_OVER, DS_WING_ROOM_BALANCED).top.w);
  // No room for wings: a tall window falls back to PICTURE IN PICTURE / ONE SCREEN.
  assert(place(L_WING, 800, 1280, false, false).used == L_PIP);
  assert(place(L_WINGS, 800, 1280, false, false).used == L_ONE);
  assert(std::string_view(layout_name(L_WINGS)) == "WINGS");
  // A window of no size places nothing.
  const Placement none = place(L_BOTH, 0, 0, false, false);
  assert(!none.top.shown() && !none.touch.shown());
  // The layout steps round both ways.
  assert(layout_step(L_COUNT - 1, 1) == 0 && layout_step(0, -1) == L_COUNT - 1 && layout_step(99, 1) == 0);
  assert(std::string_view(layout_name(L_PIP)) == "PICTURE IN PICTURE");
  // ONE SCREEN's side panel: in a TV's bars at half size or more, level with the top screen's bottom; none when the
  // touch screen floats in, when swapped, or with no room beside the top screen.
  {
    const Placement tv = place(L_ONE, 1920, 1080, false, false);
    assert(tv.side.shown() && tv.side.x >= tv.top.x + tv.top.w && tv.side.x + tv.side.w <= 1920);
    assert(tv.side.w >= LAYOUT_TOUCH_W / 2 && std::abs(tv.side.w * 3 - tv.side.h * 4) <= 4);
    assert(tv.side.y + tv.side.h == tv.top.y + tv.top.h && !tv.touch.shown());
    assert(place(L_ONE, 1920, 1200, false, false).side.shown());
    assert(place(L_ONE, 2560, 1080, false, false).side.w > tv.side.w);  // wider bars, a larger panel
    assert(!place(L_ONE, 1920, 1080, false, true).side.shown());
    assert(!place(L_ONE, 1920, 1080, true, false).side.shown());
    assert(!place(L_ONE, 1600, 960, false, false).side.shown());
    assert(!place(L_PIP, 1920, 1080, false, false).side.shown());
  }
  // L2 / Tab: a tap toggles the touch screen, a hold peeks; a hold that put it away leaves it away.
  {
    TouchPeek k;
    bool in = k.press(100, false);
    assert(in && k.release(105, in));  // tap: stays in
    in = k.press(200, in);
    assert(!in && !k.release(203, in));  // tap again: out
    in = k.press(300, false);
    assert(in && !k.release(300 + TouchPeek::HOLD, in));  // held: out again on letting go
    in = k.press(400, true);
    assert(!in && !k.release(400 + 2 * TouchPeek::HOLD, in));  // held while it was in: stays out
    assert(k.release(500, true));  // a let-go with no press leaves it be
  }
  // The page combine (SWAP SCREENS during an Ultra Sun / Ultra Moon page): SIDE BY SIDE on a TV keeps both readable.
  {
    const Placement both = place(L_SIDE, 1920, 1080, false, false);
    assert(both.top.shown() && both.touch.shown() && both.top.y == both.touch.y && both.top.h == both.touch.h);
    assert(both.top.x + both.top.w <= both.touch.x && both.touch.x + both.touch.w <= 1920 && both.top.h >= 600);
  }
  std::puts("n3ds layout: ok");
}

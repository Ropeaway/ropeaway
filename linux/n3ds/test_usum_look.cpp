// GPL-3.0. Checks n3ds_usum_look.h, BATTLE BUTTON LOOK's three looks for Sun .. Ultra Moon: on every window shape each
// look's buttons sit inside the top screen, apart from each other, and press the game's own; its drawing covers them;
// and a move's name is lifted from a drawn touch screen.
#include "n3ds_usum_look.h"

#include <cassert>
#include <cstdio>
#include <vector>

using namespace n3ds;
using namespace n3ds::usum;

namespace {
struct Box {
  float x0, y0, x1, y1;
};
std::vector<Box> boxes(const LookLayout& l) {
  std::vector<Box> out;
  for (const Plate& p : l.plates) out.push_back({p.x, p.y, p.x + p.w, p.y + p.h});
  for (const Piece& p : l.art) out.push_back({p.x, p.y, p.x + p.w(), p.y + p.h()});
  return out;
}

void check(const Scene& s, const char* what) {
  const int sizes[][2] = {{1920, 1200}, {1920, 1080}, {1280, 800}, {1280, 720}, {2560, 1600}, {800, 480}};
  for (int look = 0; look < LOOK_COUNT; look++)
    for (auto& sz : sizes) {
      const double k = std::min(sz[0] / 400.0, sz[1] / 240.0);
      const DsBox top{int((sz[0] - 400 * k) / 2), int((sz[1] - 240 * k) / 2), int(400 * k), int(240 * k)};
      const LookLayout l = place_look(s, top, look);
      assert(l.shown() && !l.empty());
      const float rim = 6 * l.u;
      const std::vector<Box> b = boxes(l);
      for (size_t i = 0; i < b.size(); i++) {
        assert(b[i].x0 - rim >= top.x && b[i].y0 - rim >= top.y && b[i].x1 + rim <= top.x + top.w && b[i].y1 + rim <= top.y + top.h);
        // the drawn plates never touch another button
        for (size_t j = 0; j < i && i < l.plates.size() + l.art.size() && !l.plates.empty(); j++)
          assert(b[i].x0 >= b[j].x1 || b[j].x0 >= b[i].x1 || b[i].y0 >= b[j].y1 || b[j].y0 >= b[i].y1);
      }
      for (const Plate& p : l.plates) {
        int tx = -1, ty = -1;
        bool opens = false;
        assert(tap_look(l, int(p.x + p.w / 2), int(p.y + p.h / 2), tx, ty, &opens));
        assert(tx == p.tx && ty == p.ty && opens == p.opensTouch);
      }
      int tx, ty;
      assert(!tap_look(l, top.x + 2, top.y + 2, tx, ty));
      if (sz[0] != 1280) continue;
      const BarColors bars[4];
      const bool effect[4] = {true, true, false, true};
      const Drawing d = draw_look(l, bars, effect);
      const Picture under = paint_look(d.under, top);
      for (const Plate& p : l.plates) {  // solid in its middle, clear outside
        const uint32_t c = under.px[size_t(int(p.y + p.h / 2) - under.y) * under.w + size_t(int(p.x + p.w / 2) - under.x)];
        assert(c >> 24 == 255);
      }
      for (const Piece& p : l.art) {
        const Loop o{{p.x, p.y}};
        assert(p.x >= under.x && p.y >= under.y && !o.empty());
      }
    }
  const DsBox top{160, 120, 1600, 960};
  for (int look = 0; look < LOOK_COUNT; look++) {
    const LookLayout l = place_look(s, top, look);
    std::printf("%s, %s:", what, look_name(look));
    for (const Box& b : boxes(l)) std::printf(" %.2f,%.2f,%.2f,%.2f", b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0);
    std::puts("");
  }
}
}  // namespace

int main() {
  Scene s;
  s.state = S_CMD, s.bag = s.run = s.ball = s.weather = true, s.info[1] = s.info[2] = true;
  check(s, "commands");
  s.sm = true;
  check(s, "commands (Sun / Moon)");
  s = {};
  s.state = S_CMD, s.back = true;
  for (bool& i : s.info) i = true;
  check(s, "commands (second turn, no BAG)");
  s = {};
  s.state = S_MOVES, s.sel = 1;
  for (bool& b : s.bars) b = true;
  check(s, "moves");
  s.big = true;
  check(s, "moves + Z-Power");
  s.big = false, s.bars[2] = s.bars[3] = false;
  check(s, "two moves");
  s = {};
  s.state = S_ZMOVE, s.gold[1] = true, s.sel = 1;
  for (bool& b : s.bars) b = true;
  check(s, "Z-move");
  s = {};
  s.state = S_TARGETS;
  check(s, "targets");
  s.state = S_YESNO;
  check(s, "yes / no");

  // A move's name: white strokes on a dark bar, without the "i" beside it; its effect in the tab's own colour.
  std::vector<uint32_t> px(320 * 240, 0x20304050 & 0xFFFFFF);
  auto rect = [&](int x0, int y0, int x1, int y1, uint32_t c) {
    for (int y = y0; y < y1; y++)
      for (int x = x0; x < x1; x++) px[size_t(y) * 320 + x] = c;
  };
  rect(145, 22, 164, 43, 0xFFFFFF);  // the "i"
  const Frame f = frame_of(px.data(), 320, 240);
  s = {};
  s.state = S_MOVES, s.bars[0] = true;
  assert(!readable(f, s) && !has_effect(f, 0));
  for (int i = 0; i < 6; i++) rect(170 + 9 * i, 32, 172 + 9 * i, 44, 0xFFFFFF);
  rect(262, 67, 266, 73, 0xFFE040);
  assert(readable(f, s) && has_effect(f, 0));
  const std::vector<uint32_t> name = lift_art(f, {LIFT_NAME, 0, 164, 29, 136, 20, 0, 0, 0, 0}, 680, 100);
  assert(name[size_t(45) * 680 + (171 - 164) * 5] == 0xFFFFFFFF);    // a stroke
  assert(name[size_t(45) * 680 + (175 - 164) * 5 + 2] == 0);         // between two
  const std::vector<uint32_t> effect = lift_art(f, {LIFT_EFFECT, 0, 242, 64, 77, 12, 0, 0, 0, 0}, 385, 60);
  const uint32_t e = effect[size_t(30) * 385 + (264 - 242) * 5];
  assert(e >> 24 == 255 && (e & 255) < 90 && (e >> 16 & 255) == 255);
  // Painted again when a move's text changes, not when the arena behind it does.
  const DsBox top{0, 0, 1600, 960};
  const uint64_t was = look_key(f, s, top, LOOK_REDRAWN);
  rect(20, 100, 40, 120, 0xFF0000);
  assert(look_key(f, s, top, LOOK_REDRAWN) == was);
  rect(230, 34, 232, 44, 0xFFFFFF);
  assert(look_key(f, s, top, LOOK_REDRAWN) != was);

  // Sun and Moon's names: dark letters on a light bar. Read the same, lifted white, and the plate darkened behind them.
  {
    std::vector<uint32_t> lp(320 * 240, 0x203040);
    auto box = [&](int x0, int y0, int x1, int y1, uint32_t c) {
      for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) lp[size_t(y) * 320 + x] = c;
    };
    box(160, 27, 320, 50, 0xC8C8C8);
    const Frame lf = frame_of(lp.data(), 320, 240);
    Scene ls;
    ls.state = S_MOVES, ls.bars[0] = true;
    assert(!polarity(lf, LIFT_NAME, 0).dark && !readable(lf, ls));  // a blank light bar is no name
    for (int i = 0; i < 6; i++) box(170 + 9 * i, 32, 172 + 9 * i, 44, 0x202020);
    assert(polarity(lf, LIFT_NAME, 0).dark && readable(lf, ls));
    const std::vector<uint32_t> ln = lift_art(lf, {LIFT_NAME, 0, 164, 29, 136, 20, 0, 0, 0, 0}, 680, 100);
    assert(ln[size_t(45) * 680 + (171 - 164) * 5] == 0xFFFFFFFF);  // a stroke, white
    assert(ln[size_t(45) * 680 + (175 - 164) * 5 + 2] == 0);       // the bar between two, gone
    assert((bar_colors(lf, 0).top & 0xFF) < 0xC8 * 6 / 10);
    assert(!polarity(f, LIFT_NAME, 0).dark && bar_colors(f, 0).top == mean_of(f, 304, 27, 318, 31));
    // its PP: white digits with a black edge on the bar's darker foot, still light letters
    box(160, 50, 320, 66, 0x505050);
    for (int i = 0; i < 5; i++) box(214 + 10 * i, 53, 220 + 10 * i, 63, 0x000000), box(215 + 10 * i, 54, 219 + 10 * i, 62, 0xFFFFFF);
    assert(!polarity(lf, LIFT_PP, 0).dark && polarity(lf, LIFT_NAME, 0).dark);
  }

  // The commands sliding in: drawn only once their flags have held still, the cursor moving at once.
  {
    Settle st;
    Scene cmd, moves;
    cmd.state = S_CMD, moves.state = S_MOVES, moves.bars[0] = true;
    Scene full = cmd;
    full.bag = full.ball = full.run = true, full.sel = 0;
    assert(st.feed(moves, 0).state == S_MOVES);  // other screens pass straight through
    long t = 100;
    for (; t < 300; t += 16) assert(st.feed(cmd, t).state == S_NONE);  // half drawn: nothing yet
    assert(st.feed(full, t).state == S_NONE);
    assert(st.feed(full, t += 16).state == S_NONE);
    assert(st.feed(full, t += 48).state == S_CMD && st.shown.bag);
    Scene moved = full;
    moved.sel = 2;
    assert(st.feed(moved, t += 16).sel == 2);  // the cursor alone, at once
    Scene bare = full;
    bare.bag = false;
    const Scene held = st.feed(bare, t += 16);  // a flag changes: the last settled commands, until it holds
    assert(held.state == S_CMD && held.bag && held.sel == 2);
    assert(!st.feed(bare, t += 64).bag);
    // half-drawn commands that stay that way are shown after a while
    Settle st2;
    st2.feed(moves, 0);
    assert(st2.feed(cmd, 16).state == S_NONE && st2.feed(cmd, 16 + Settle::BARE).state == S_CMD);
  }
  std::puts("n3ds usum look ok");
}

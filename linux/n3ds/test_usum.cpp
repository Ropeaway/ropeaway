// GPL-3.0. Checks n3ds_usum.h (FullDex's Ultra Sun / Ultra Moon battle buttons) on every window shape: the scene
// reader on drawn frames, and the pieces of every scene inside the top screen, each one pressing the touch screen; then
// n3ds_usum_page.h's touch-screen pages (ONE SCREEN's swap).
#include "n3ds_usum.h"
#include "n3ds_usum_page.h"

#include <cassert>
#include <cstdio>
#include <vector>

using namespace n3ds;
using namespace n3ds::usum;

namespace {
struct Canvas {
  int scale;
  std::vector<uint32_t> px;
  explicit Canvas(int s) : scale(s), px(size_t(LAYOUT_TOUCH_W * s) * LAYOUT_TOUCH_H * s, 0x101010) {}
  int w() const { return LAYOUT_TOUCH_W * scale; }
  int h() const { return LAYOUT_TOUCH_H * scale; }
  void put(int x, int y, int r, int g, int b) {
    for (int dy = 0; dy < scale; dy++)
      for (int dx = 0; dx < scale; dx++) px[size_t(y * scale + dy) * w() + size_t(x * scale + dx)] = uint32_t(r << 16 | g << 8 | b);
  }
  void pts(const Pt* p, int n) {
    for (int i = 0; i < n; i++) put(p[i].x, p[i].y, p[i].r, p[i].g, p[i].b);
  }
  void rect(int x0, int y0, int x1, int y1, int r, int g, int b) {
    for (int y = y0; y < y1; y++)
      for (int x = x0; x < x1; x++) put(x, y, r, g, b);
  }
  Scene read() const { return read_scene(frame_of(px.data(), w(), h())); }
};

void check_layout(const Scene& s, const char* what) {
  const int sizes[][2] = {{1920, 1080}, {1920, 1200}, {1280, 720}, {1280, 800}, {2560, 1600}, {1366, 768}, {800, 480}};
  for (auto& sz : sizes) {
    // ONE SCREEN: the top screen as big as it fits, centred.
    const double k = std::min(sz[0] / 400.0, sz[1] / 240.0);
    const DsBox top{int((sz[0] - 400 * k) / 2), int((sz[1] - 240 * k) / 2), int(400 * k), int(240 * k)};
    const usum::Layout l = place(s, top);
    assert(l.shown());
    for (const Piece& c : l.pieces) {
      // Inside the top screen (a pixel's rounding allowed).
      assert(c.x >= top.x - 1 && c.y >= top.y - 1);
      assert(c.x + c.w() <= top.x + top.w + 1 && c.y + c.h() <= top.y + top.h + 1);
      if (!c.hit) continue;
      // A press in the middle of its outline reaches the touch screen.
      float cx = 0, cy = 0;
      for (int i = 0; i < c.poly.n; i++) cx += c.poly.p[i][0] / c.poly.n, cy += c.poly.p[i][1] / c.poly.n;
      float b[4];
      poly_box(c.poly, b);
      const int wx = int(c.x + (std::clamp(cx, 0.f, 320.f) - b[0]) * c.k), wy = int(c.y + (std::clamp(cy, 0.f, 240.f) - b[1]) * c.k);
      int tx = -1, ty = -1;
      assert(tap(l, wx, wy, tx, ty));
      assert(tx >= 0 && ty >= 0 && tx < LAYOUT_TOUCH_W && ty < LAYOUT_TOUCH_H);
    }
    // Nothing outside the pieces presses anything.
    int tx, ty;
    assert(!tap(l, top.x + 2, top.y + 2, tx, ty));
  }
  std::printf("%s: %zu pieces\n", what, place(s, {0, 0, 1920, 1152}).pieces.size());
}
}  // namespace

int main() {
  assert(is_usum(0x00040000001B5000ull) && is_usum(0x00040000001B5100ull) && !is_usum(0x000400000011C500ull));
  // A blank screen is no battle, at every scale.
  for (int sc = 1; sc <= 3; sc++) assert(!Canvas(sc).read().battle());
  for (int sc = 1; sc <= 3; sc++) {
    // The commands: the lit arena, FIGHT's red, BAG's orange, RUN's tab.
    Canvas c(sc);
    c.pts(PT_ARENA, 8);
    c.rect(262, 36, 316, 76, 230, 40, 40);
    c.rect(262, 160, 316, 200, 230, 40, 40);
    c.rect(5, 135, 55, 175, 240, 170, 40);
    c.pts(PT_RUN, 8);
    Scene s = c.read();
    assert(s.state == S_CMD && s.bag && s.run && !s.back);
    // The moves: the darkened arena, the back button and three moves' "i".
    Canvas m(sc);
    m.pts(PT_ARENA_DIM, 8);
    m.pts(PT_BACK, 8);
    for (int b = 0; b < 3; b++)
      for (const Pt& p : PT_ICIRC) m.put(p.x, p.y + 50 * (b - 1), p.r, p.g, p.b);
    s = m.read();
    assert(s.state == S_MOVES && s.bars[0] && s.bars[2] && !s.bars[3]);
    // The Z-move: its gold bar wins over plate edges that look like targets.
    Canvas z(sc);
    z.pts(PT_ARENA_DIM, 8);
    z.pts(PT_BACK, 8);
    for (int i = 0; i < 4; i++) z.pts(PT_HEX[i], 5);
    z.rect(100, 182, 300, 214, 240, 200, 60);
    assert(z.read().state == S_ZMOVE);
    // A yes/no question.
    Canvas y(sc);
    y.pts(PT_ARENA_DIM, 8);
    y.pts(PT_YESNO, 10);
    assert(y.read().state == S_YESNO);
  }

  Scene s;
  s.state = S_CMD, s.bag = true, s.ball = true, s.run = true, s.weather = true;
  s.info[0] = s.info[2] = true;
  check_layout(s, "commands (wild)");
  s = {};
  s.state = S_CMD, s.back = true, s.info[0] = s.info[1] = s.info[2] = s.info[3] = true;
  check_layout(s, "commands (Battle Tree, second turn)");
  s = {};
  s.state = S_MOVES, s.bars[0] = s.bars[1] = s.bars[2] = s.bars[3] = true, s.big = true, s.sel = 1;
  check_layout(s, "moves + Z-Power");
  s = {};
  s.state = S_ZMOVE;
  for (bool& b : s.bars) b = true;
  check_layout(s, "Z-move");
  s = {};
  s.state = S_TARGETS, s.sel = 2;
  check_layout(s, "targets");
  s = {};
  s.state = S_YESNO;
  check_layout(s, "yes/no");
  s = {};
  s.state = S_MOVEINFO;
  check_layout(s, "move info");
  // Between turns nothing is drawn, but the battle is known.
  s = {};
  s.state = S_IDLE;
  assert(place(s, {0, 0, 1920, 1152}).shown() && place(s, {0, 0, 1920, 1152}).pieces.empty());
  // BAG and POKEMON open a touch-screen page; FIGHT does not.
  s = {};
  s.state = S_CMD, s.bag = true, s.run = true;
  const usum::Layout l = place(s, {0, 0, 1920, 1152});
  int opens = 0, fights = 0;
  for (const Piece& c : l.pieces) opens += c.opensTouch, fights += !c.opensTouch;
  assert(opens == 2 && fights == 2);
  s.ball = true;
  int ballOpens = 0;
  for (const Piece& c : place(s, {0, 0, 1920, 1152}).pieces) ballOpens += c.opensTouch;
  assert(ballOpens == 3);
  // Touch-screen pages: the back button lit, or darkened under a question, or the message box; nothing on a blank
  // screen, a battle's command screen or the X menu (its blue or yellow background, with the back button lit).
  for (int sc = 1; sc <= 3; sc++) {
    const auto page = [](const Canvas& c) { return read_page(frame_of(c.px.data(), c.w(), c.h())); };
    Canvas p(sc);
    p.pts(PT_BACK, 8);
    assert(page(p) == PG_PAGE);
    Canvas q(sc);
    for (const Pt& t : PT_BACK) q.put(t.x, t.y, t.r * 75 / 255, t.g * 75 / 255, t.b * 75 / 255);
    assert(page(q) == PG_QUESTION);
    Canvas m(sc);
    m.rect(0, 5, 320, 40, 51, 43, 36);
    m.rect(0, 0, 320, 5, 163, 139, 106);
    assert(page(m) == PG_MESSAGE);
    assert(page(Canvas(sc)) == PG_NONE);
    Canvas c(sc);
    c.pts(PT_ARENA, 8);
    assert(page(c) == PG_NONE);
    for (int moon = 0; moon < 2; moon++) {
      Canvas x(sc);
      if (moon) x.rect(0, 0, 320, 240, 70, 177, 227);
      else x.rect(0, 0, 320, 240, 250, 200, 60);
      x.pts(PT_BACK, 8);
      assert(x_menu_up(frame_of(x.px.data(), x.w(), x.h())) && page(x) == PG_NONE);
      // the Pokedex's region list: the same blue round the edges, a list down the middle
      x.rect(150, 30, 170, 200, 240, 240, 240);
      assert(!x_menu_up(frame_of(x.px.data(), x.w(), x.h())) && page(x) == PG_PAGE);
    }
  }
  std::puts("n3ds usum ok");
}

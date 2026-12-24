// GPL-3.0. Checks n3ds_usum.h (FullDex's Ultra Sun / Ultra Moon battle buttons) on every window shape: the scene
// reader on drawn frames, and the pieces of every scene inside the top screen, each one pressing the touch screen.
// And n3ds_usum_xmenu.h, their X menu: told apart on a drawn menu in either game's colour, cut out, laid out; then
// n3ds_usum_page.h's touch-screen pages (ONE SCREEN's swap).
#include "n3ds_usum.h"
#include "n3ds_usum_page.h"
#include "n3ds_usum_xmenu.h"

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
  Scene read(bool sm = false) const { return read_scene(frame_of(px.data(), w(), h()), sm); }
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

// An X menu drawn the way the game draws it: the background (Ultra Moon's blue or Ultra Sun's yellow), six pills ringed
// by dark outlines with a label of dark letters under each, the lit page dot, the cursor's arrow by option sel.
Canvas xmenu_canvas(int sc, bool moon, int page, int sel) {
  Canvas c(sc);
  const int br = moon ? 90 : 235, bgc = moon ? 190 : 190, bb = moon ? 235 : 80;
  c.rect(0, 0, 320, 240, br, bgc, bb);
  for (int s = 0; s < 6; s++) {
    const int x0 = XM_COLS[s % 2][0] + 20, x1 = XM_COLS[s % 2][1] - 12, y0 = XM_ROWS[s / 2][0] + 6, y1 = XM_ROWS[s / 2][1] - 6;
    c.rect(x0, y0, x1, y1, 20, 30, 20);              // the outline
    c.rect(x0 + 2, y0 + 2, x1 - 2, y1 - 2, 40, 200, 90);  // the pill
    c.rect(x0 + 40, y0 + 8, x0 + 60, y1 - 8, 250, 250, 250);  // its icon
    for (int k = 0; k < 6; k++) c.rect(x0 + 10 + 12 * k, XM_ROWS[s / 2][2] + 4, x0 + 17 + 12 * k, XM_ROWS[s / 2][3] - 4, 40, 40, 50);
  }
  c.rect(136, 10, 152, 20, page ? 0 : 240, page ? 99 : 250, page ? 108 : 255);
  c.rect(164, 10, 180, 20, page ? 240 : 0, page ? 250 : 99, page ? 255 : 108);
  const int ax = XM_COLS[sel % 2][0] + 14, ay = XM_ROWS[sel / 2][0] + 16;
  c.rect(ax, ay, ax + 12, ay + 12, 255, 120, 120);
  return c;
}

// Sun's: indigo round the edges, teal between the options, grey-rimmed pills with an icon standing out over the top,
// white letters, the dots lower down, a full red cursor.
Canvas xmenu_canvas_sm(int sc, int page, int sel) {
  Canvas c(sc);
  c.rect(0, 0, 320, 240, 84, 101, 241);
  c.rect(0, 34, 320, 208, 7, 178, 204);
  c.rect(300, 34, 320, 208, 133, 244, 236);  // paler at the right
  for (int s = 0; s < 6; s++) {
    const int x0 = s % 2 ? 179 : 33, x1 = s % 2 ? 286 : 143, y0 = XM_ROWS_SM[s / 2][0] + 5, y1 = y0 + 28;
    c.rect(x0, y0, x1, y1, 57, 57, 57);
    c.rect(x0 + 2, y0 + 2, x1 - 2, y1 - 2, 40, 200, 90);
    c.rect(x0 + 40, y0 - 2, x0 + 60, y1 - 4, 250, 250, 250);
    c.rect(x0 + 70, y0 + 8, x0 + 80, y0 + 18, 110, 192, 200);  // teal inside the art stays
    for (int k = 0; k < 6; k++) c.rect(x0 + 10 + 12 * k, XM_ROWS_SM[s / 2][2] + 4, x0 + 17 + 12 * k, XM_ROWS_SM[s / 2][3] - 4, 255, 255, 255);
  }
  c.rect(140, 18, 149, 27, page ? 20 : 255, page ? 24 : 255, page ? 78 : 255);
  c.rect(168, 18, 177, 27, page ? 255 : 20, page ? 255 : 24, page ? 255 : 78);
  c.rect(150, 18, 156, 27, 40, 190, 60);  // the first page's green "!"
  const int ax = XM_COLS[sel % 2][0] + 21, ay = XM_ROWS_SM[sel / 2][0] + 14;
  c.rect(ax, ay, ax + 10, ay + 8, 238, 0, 0);
  return c;
}
}  // namespace

int main() {
  assert(is_usum(0x00040000001B5000ull) && is_usum(0x00040000001B5100ull) && !is_usum(0x000400000011C500ull));
  assert(is_usum(0x000400000FF5B100ull));  // Prismatic Moon
  assert(is_sm(0x0004000000164800ull) && is_sm(0x0004000000175E00ull) && !is_sm(0x00040000001B5000ull));
  // A blank screen is no battle, at every scale.
  for (int sc = 1; sc <= 3; sc++) assert(!Canvas(sc).read().battle());
  for (int sc = 1; sc <= 3; sc++) {
    // The commands: the lit arena, FIGHT's red, BAG's orange, RUN's tab.
    Canvas c(sc);
    c.pts(PT_ARENA, 8);
    // (the colours they have with no cursor on them)
    c.rect(262, 36, 316, 76, 234, 63, 5);
    c.rect(262, 130, 316, 200, 234, 63, 5);
    c.rect(5, 135, 55, 175, 246, 200, 54);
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
    assert(z.read().state == S_ZMOVE && z.read().gold[3] && !z.read().gold[0]);
    // It stands in its own move's place, not always the last one's.
    Canvas z2(sc);
    z2.pts(PT_ARENA_DIM, 8);
    z2.pts(PT_BACK, 8);
    for (int i = 0; i < 4; i++) z2.pts(PT_HEX[i], 5);
    z2.rect(60, 75, 320, 123, 240, 200, 60);
    s = z2.read();
    assert(s.state == S_ZMOVE && s.gold[1] && !s.gold[3] && s.sel == 1);
    // Ultra Sun and Ultra Moon's cursor: the command under it pulses brighter. BAG at its palest is still BAG.
    {
      Canvas u = c;
      u.rect(5, 135, 55, 175, 250, 240, 150);
      s = u.read();
      assert(s.state == S_CMD && s.bag && s.run && s.sel == 2);
      u.rect(5, 135, 55, 175, 246, 200, 54);
      u.rect(262, 130, 316, 160, 240, 110, 30);
      assert(u.read().sel == 0);
      u.rect(262, 130, 316, 160, 234, 63, 5);
      u.rect(110, 222, 200, 238, 70, 160, 220);
      assert(u.read().sel == 3 && u.read().bag);
    }
    // Sun and Moon's: the red arrow at POKEMON's inner end; none, no choice.
    assert(c.read().sel == -1);
    c.rect(64, 63, 78, 75, 238, 0, 0);
    assert(c.read().sel == 1);
    // A yes/no question.
    Canvas y(sc);
    y.pts(PT_ARENA_DIM, 8);
    y.pts(PT_YESNO, 10);
    assert(y.read().state == S_YESNO);
    // Sun / Moon: its own arena and olive BAG, which the Ultra games' reader doesn't take for theirs.
    Canvas sc1(sc);
    sc1.pts(PT_ARENA_SM, 8);
    sc1.rect(262, 36, 316, 76, 230, 40, 40);
    sc1.rect(262, 160, 316, 200, 230, 40, 40);
    sc1.rect(5, 135, 55, 175, 222, 210, 60);
    sc1.pts(PT_RUN, 8);
    s = sc1.read(true);
    assert(s.state == S_CMD && s.sm && s.bag && s.run && !sc1.read().battle());
    Canvas sm1(sc);
    sm1.pts(PT_ARENA_DIM_SM, 8);
    sm1.pts(PT_BACK, 8);
    for (const Pt& p : PT_ICIRC) sm1.put(p.x, p.y - 50, p.r, p.g, p.b);
    s = sm1.read(true);
    assert(s.state == S_MOVES && s.bars[0] && !s.bars[1]);
    // Its save question: white where a Z-move's details are, but the message box is across the top.
    Canvas q(sc);
    q.rect(0, 60, 320, 200, 255, 255, 255);
    assert(q.read(true).state == S_MOVEINFO);
    q.rect(0, 5, 320, 40, 51, 43, 36);
    q.rect(0, 0, 320, 5, 163, 139, 106);
    assert(!q.read(true).battle() && read_page(frame_of(q.px.data(), q.w(), q.h())) == PG_MESSAGE);
  }

  Scene s;
  s.state = S_CMD, s.bag = true, s.ball = true, s.run = true, s.weather = true;
  s.info[0] = s.info[2] = true;
  check_layout(s, "commands (wild)");
  s.sm = true;
  check_layout(s, "commands (Sun / Moon)");
  for (const Piece& c : place(s, {160, 120, 1600, 960}).pieces) std::printf("  %.2f %.2f %.4f\n", c.x, c.y, c.k);
  s = {};
  s.state = S_CMD, s.back = true, s.info[0] = s.info[1] = s.info[2] = s.info[3] = true;
  check_layout(s, "commands (Battle Tree, second turn)");
  s = {};
  s.state = S_MOVES, s.bars[0] = s.bars[1] = s.bars[2] = s.bars[3] = true, s.big = true, s.sel = 1;
  check_layout(s, "moves + Z-Power");
  {  // the bars apart by more than the gold ring (5k), in from the picture's edges by more than ring and shadow
    const DsBox top{160, 120, 1600, 960};
    const usum::Layout ml = place(s, top);
    for (int i = 0; i < 4; i++) {
      float b[4];
      poly_box(ml.pieces[i].poly, b);
      const Piece& c = ml.pieces[i];
      const float r = c.x + (b[2] - b[0]) * c.k, bot = c.y + (b[3] - b[1]) * c.k, ring = 5 * c.k;
      assert(r + ring <= top.x + top.w - 4 && bot + ring + 3 * c.k <= top.y + top.h);
      if (i) {
        const Piece& p = ml.pieces[i - 1];
        float pb[4];
        poly_box(p.poly, pb);
        assert(c.y - 2 * c.k >= p.y + (pb[3] - pb[1]) * p.k + ring - 1);  // one lit, next to a dark rim
      }
      printf("moves piece %d: %.2f %.2f %.4f\n", i, c.x, c.y, c.k);
    }
    for (int i = 4; i < 6; i++) printf("moves piece %d: %.2f %.2f %.4f\n", i, ml.pieces[i].x, ml.pieces[i].y, ml.pieces[i].k);
  }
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
  // The X menu: up in either game's colour at every scale, its page and cursor read, all six cut out cleanly.
  for (int sc = 1; sc <= 3; sc++)
    for (int moon = 0; moon < 2; moon++)
      for (int page = 0; page < 2; page++) {
        Canvas c = xmenu_canvas(sc, moon, page, 3 + page);
        XMenu m = read_xmenu(frame_of(c.px.data(), c.w(), c.h()));
        assert(m.up && m.page == page && m.sel == 3 + page);
        std::vector<uint32_t> art;
        xmenu_art(c.px.data(), c.w(), c.h(), m, art);
        assert(art.size() == c.px.size());
        for (int i = 0; i < 6; i++) assert(m.pill[i] && m.label[i]);
        // the pill's middle kept as drawn, the background gone, a label's letter white
        const int px = (XM_COLS[0][0] + 30) * sc, py = (XM_ROWS[0][0] + 21) * sc;
        assert(art[size_t(py) * c.w() + px] == (0xFF000000u | c.px[size_t(py) * c.w() + px]));
        assert((art[size_t(2 * sc) * c.w() + size_t(2 * sc)] >> 24) == 0);
        const int lx = (XM_COLS[0][0] + 33) * sc, ly = (XM_ROWS[0][2] + 9) * sc;
        assert(art[size_t(ly) * c.w() + lx] == 0xFFFFFFFFu);
      }
  // Sun and Moon's, only for them; its page isn't a page of its own either.
  for (int sc = 1; sc <= 3; sc++)
    for (int page = 0; page < 2; page++) {
      Canvas c = xmenu_canvas_sm(sc, page, page * 4);
      const Frame f = frame_of(c.px.data(), c.w(), c.h());
      XMenu m = read_xmenu(f, true);
      assert(m.up && m.sm && m.page == page && m.sel == page * 4 && m.news == (page == 1));
      assert(!read_xmenu(f).up && !read_xmenu(frame_of(xmenu_canvas(1, true, 0, 0).px.data(), 320, 240), true).up);
      c.pts(PT_BACK, 8);
      assert(read_page(frame_of(c.px.data(), c.w(), c.h()), true) == PG_NONE);
      std::vector<uint32_t> art;
      c.rect(86, 95, 88, 96, 43, 108, 100);
      const int iy = XM_ROWS_SM[1][0] + 5 - 2;  // darker teal joined to an icon's top edge
      c.rect(33 + 44, iy - 1, 33 + 48, iy, 48, 89, 76);
      xmenu_art(c.px.data(), c.w(), c.h(), m, art);
      for (int i = 0; i < 6; i++) assert(m.pill[i] && m.label[i]);
      auto a = [&](int x, int y) { return art[size_t(y * sc) * c.w() + size_t(x * sc)]; };
      assert((a(180, 44) >> 24) == 255 && (a(180 + 45, 42) >> 24) == 255 && (a(179 + 75, 56) >> 24) == 255);
      assert((a(86, 95) >> 24) == 0);  // a speck beside an icon goes
      assert((a(33 + 45, iy - 1) >> 24) == 0 && (a(33 + 47, iy - 1) >> 24) == 0);  // and one on its edge
      assert(a(33 + 45, iy) == 0xFFFAFAFAu);                                       // the icon under it stays
      assert((a(16, 40) >> 24) == 0 && (a(303, 56) >> 24) == 0 && (a(303, 84) >> 24) == 0 && (a(160, 100) >> 24) == 0);
      assert(a(33 + 13, 84) == 0xFFFFFFFFu);
    }
  // Not the menu: a blank screen, a battle, the background without its middle (the Pokedex's region list).
  {
    assert(!read_xmenu(frame_of(Canvas(1).px.data(), 320, 240)).up);
    Canvas c = xmenu_canvas(1, true, 0, 0);
    c.rect(150, 30, 170, 200, 255, 102, 0);
    assert(!read_xmenu(frame_of(c.px.data(), 320, 240)).up);
  }
  // Laid out on every window shape: inside the top screen, every piece pressing the touch screen where it shows.
  for (const bool sm : {false, true}) {
    const XRows rows = xm_rows(sm);
    XMenu m;
    m.sm = sm, m.up = true, m.page = 0, m.sel = 2, m.news = true;
    const int sizes[][2] = {{1920, 1080}, {1920, 1200}, {1280, 720}, {1280, 800}, {2560, 1600}, {1366, 768}, {800, 480}};
    for (auto& sz : sizes) {
      const double k = std::min(sz[0] / 400.0, sz[1] / 240.0);
      const DsBox top{int((sz[0] - 400 * k) / 2), int((sz[1] - 240 * k) / 2), int(400 * k), int(240 * k)};
      const XLayout l = place_xmenu(m, top);
      assert(l.pieces.size() == (sm ? 9u : 10u));  // Sun and Moon: no SAVE bar
      int lit = 0;
      for (const XPiece& p : l.pieces) {
        assert(p.x >= top.x && p.y >= top.y && p.x + p.w <= top.x + top.w && p.y + p.h <= top.y + top.h);
        lit += p.lit;
        int tx = -1, ty = -1;
        bool opens = false;
        const bool hit = tap_xmenu(l, int(p.x + p.w / 2), int(p.y + p.h / 4), tx, ty, &opens);
        if (p.dim) {
          assert(!hit);
          continue;
        }
        assert(hit && tx >= 0 && ty >= 0 && tx < LAYOUT_TOUCH_W && ty < LAYOUT_TOUCH_H);
        assert(opens == (p.part == XP_OPTION || p.part == XP_SAVE));
        if (p.part == XP_OPTION) {
          // on its own pill, never on a label
          assert(tx >= XM_COLS[p.option % 2][0] && tx < XM_COLS[p.option % 2][1]);
          assert(ty >= rows[p.option / 2][0] && ty < rows[p.option / 2][1]);
        }
        if (p.part == XP_KEY_R) assert(p.news && tx == XM_PAGE_TAP[1][0]);
      }
      assert(lit == 1);
      int tx, ty;
      assert(!tap_xmenu(l, top.x + 4, top.y + 4, tx, ty));
    }
    m.up = false;
    assert(!place_xmenu(m, {0, 0, 1920, 1152}).shown());
  }
  std::puts("n3ds usum ok");
}

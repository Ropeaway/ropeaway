// GPL-3.0. ONE SCREEN's 3DS battle strip (n3ds_strip.h): each screen recognised from its own dots and no other's,
// the strip inside the window and the top screen's foot, clear of the player's HP box, every piece its own shape,
// and a tap on each piece lands on that button.
#include "n3ds_strip.h"

#include <cassert>
#include <cstdio>
#include <vector>

using namespace n3ds;

static std::vector<uint32_t> painted(const StripScreen& sc, int scale) {
  std::vector<uint32_t> px(size_t(LAYOUT_TOUCH_W * scale) * LAYOUT_TOUCH_H * scale, 0xFF404040u);
  for (int i = 0; i < sc.dotCount; i++)
    px[size_t(sc.dots[i].y * scale) * LAYOUT_TOUCH_W * scale + size_t(sc.dots[i].x * scale)] = 0xFF000000u | sc.dots[i].rgb;
  return px;
}

static void check_menu(const StripGame* g, int s, const StripLayout& l, const DsBox& top);

static void check(const StripGame* g) {
  for (int scale = 1; scale <= 3; scale++)
    for (int s = 0; s < g->count; s++) {
      const auto px = painted(g->screens[s], scale);
      assert(strip_detect(g, px.data(), LAYOUT_TOUCH_W * scale, LAYOUT_TOUCH_H * scale) == s);
    }
  std::vector<uint32_t> grey(size_t(LAYOUT_TOUCH_W) * LAYOUT_TOUCH_H, 0xFF404040u);
  assert(strip_detect(g, grey.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H) == -1);
  assert(strip_detect(nullptr, grey.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H) == -1);

  const int sizes[][2] = {{1920, 1080}, {1280, 720}, {1920, 1200}, {1280, 800}, {2560, 1600}, {1024, 768}, {800, 480}};
  for (auto& sz : sizes)
    for (int s = 0; s < g->count; s++) {
      const Placement p = place(L_ONE, sz[0], sz[1], false, false);
      const StripLayout l = strip_place(g, s, p.top, sz[0]);
      assert(l.shown());
      const StripScreen& sc = g->screens[s];
      assert(strip_battle(g, s) == !sc.menu);
      if (sc.menu) {
        check_menu(g, s, l, p.top);
        if (sz[0] == 1920 && sz[1] == 1200)
          std::printf("%s at 1920x1200: column %d,%d %dx%d, first piece %dx%d\n", sc.name, l.band.x, l.band.y,
                      l.band.w, l.band.h, l.placed[0].w, l.placed[0].h);
        continue;
      }
      if (sc.cluster) {
        // Cut to shape: one cluster at the bottom right, inside the top screen, clear of the player's HP box.
        assert(l.band.x >= p.top.x + int(p.top.w * STRIP_CLEAR_LEFT) && l.band.x + l.band.w <= p.top.x + p.top.w);
        assert(l.band.y >= p.top.y && l.band.y + l.band.h <= p.top.y + p.top.h);
        assert(l.band.w <= p.top.w * STRIP_CLUSTER_W + 2 && l.band.h <= p.top.h * STRIP_CLUSTER_H + 2);
      } else {
        assert(l.band.x >= p.top.x + int(p.top.w * STRIP_CLEAR_LEFT) && l.band.x + l.band.w <= p.top.x + p.top.w);
        assert(l.band.y + l.band.h == p.top.y + p.top.h && l.band.h <= p.top.h * STRIP_MAX_H / LAYOUT_TOP_H + 2);
      }
      for (int i = 0; i < sc.count; i++) {
        const DsBox& b = l.placed[size_t(i)];
        assert(b.shown() && b.x >= l.band.x && b.x + b.w <= l.band.x + l.band.w && b.y >= l.band.y &&
               b.y + b.h <= l.band.y + l.band.h);
        assert(std::abs(b.w * sc.pieces[i].h - b.h * sc.pieces[i].w) <= sc.pieces[i].w + sc.pieces[i].h);
        for (int j = 0; j < i; j++) {
          const DsBox& o = l.placed[size_t(j)];
          assert(!(b.x < o.x + o.w && o.x < b.x + b.w && b.y < o.y + o.h && o.y < b.y + b.h));
        }
        int tx = -1, ty = -1;
        bool opens = false;
        assert(strip_tap(g, l, b.x + b.w / 2, b.y + b.h / 2, tx, ty, &opens));
        assert(opens == sc.pieces[i].opensTouch);
        const StripPiece& sp = sc.pieces[i];
        assert(tx >= sp.x && tx < sp.x + sp.w && ty >= sp.y && ty < sp.y + sp.h);
      }
      int tx, ty;
      assert(!strip_tap(g, l, 1, 1, tx, ty));
      if (sz[0] == 1920 && sz[1] == 1200)
        std::printf("%s at 1920x1200: band %d,%d %dx%d, piece height %d\n", sc.name, l.band.x, l.band.y, l.band.w,
                    l.band.h, l.placed[0].h);
    }
  assert(!strip_place(g, 0, DsBox{}, 1920).shown());
  // Every battle menu has an outline for each button, inside the button's own piece or running off the touch screen,
  // and holds the piece's middle or its own tap point.
  for (int s = 0; s < g->count; s++) {
    const StripScreen& sc = g->screens[s];
    assert(sc.menu ? !sc.shapeCount : sc.shapeCount == sc.count);
    for (int i = 0; i < sc.shapeCount; i++) {
      const StripPiece& p = sc.pieces[i];
      assert(strip_inside(sc.shapes[i], p.x + p.w / 2, p.y + p.h / 2));
      if (sc.cluster) continue;  // drawn from the whole screen, not piece by piece
      for (int y = 0; y < LAYOUT_TOUCH_H; y++)
        for (int x = 0; x < LAYOUT_TOUCH_W; x++)
          assert(!strip_inside(sc.shapes[i], x, y) || (x >= p.x && x < p.x + p.w && y >= p.y && y < p.y + p.h));
    }
  }
  // Exact outlines: the same cut whatever is behind the buttons, light or dark; the corners go.
  for (int s = 0; s < g->count; s++) {
    const StripScreen& sc = g->screens[s];
    if (!sc.shapeCount || sc.shapes[0].loose) continue;
    std::vector<uint32_t> light(size_t(LAYOUT_TOUCH_W) * LAYOUT_TOUCH_H, 0xFFE9E9E9u), dark(light.size(), 0xFF4C4C4Cu);
    std::vector<unsigned char> a, b;
    assert(strip_mask(sc, light.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H, a));
    assert(strip_mask(sc, dark.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H, b) && a == b);
    const StripPiece& p = sc.pieces[0];
    assert(a[size_t(p.y + p.h / 2) * LAYOUT_TOUCH_W + p.x + p.w / 2] == 255 && a[size_t(p.y) * LAYOUT_TOUCH_W + p.x + p.w - 1] == 0);
  }
  // A loose cut: a button drawn on the light grey background, ringed dark, comes out whole; the grey round it doesn't.
  if (g->screens[0].shapes[0].loose) {
    const StripScreen& sc = g->screens[0];
    assert(sc.shapeCount > 0);
    std::vector<uint32_t> px(size_t(LAYOUT_TOUCH_W) * LAYOUT_TOUCH_H, 0xFFC8C8C8u);
    const StripShape& e = sc.shapes[0];
    for (int y = 0; y < LAYOUT_TOUCH_H; y++)
      for (int x = 0; x < LAYOUT_TOUCH_W; x++) {
        const double dx = (x + 0.5 - e.cx) / (e.rx - 12.0), dy = (y + 0.5 - e.cy) / (e.ry - 12.0), d = dx * dx + dy * dy;
        if (d <= 1) px[size_t(y) * LAYOUT_TOUCH_W + x] = d <= 0.8 ? 0xFFE03020u : 0xFF303030u;
      }
    std::vector<unsigned char> m;
    assert(strip_mask(sc, px.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H, m));
    assert(m[size_t(e.cy) * LAYOUT_TOUCH_W + e.cx] == 255);                            // the button
    assert(m[size_t(e.cy) * LAYOUT_TOUCH_W + (e.cx + e.rx - 4)] == 0);                 // grey inside the outline
    assert(m[size_t(2) * LAYOUT_TOUCH_W + 2] == 0);                                     // outside every shape
    std::vector<uint32_t> big(px.size() * 4);
    for (int y = 0; y < 2 * LAYOUT_TOUCH_H; y++)
      for (int x = 0; x < 2 * LAYOUT_TOUCH_W; x++) big[size_t(y) * 2 * LAYOUT_TOUCH_W + x] = px[size_t(y / 2) * LAYOUT_TOUCH_W + x / 2];
    std::vector<unsigned char> m2;
    assert(strip_mask(sc, big.data(), 2 * LAYOUT_TOUCH_W, 2 * LAYOUT_TOUCH_H, m2) && m2 == m);  // any scale
    // A dark speck of the background, apart from the button, goes with it.
    std::vector<uint32_t> speck = px;
    speck[size_t(e.cy) * LAYOUT_TOUCH_W + e.cx + e.rx - 5] = 0xFF202020u;
    assert(strip_mask(sc, speck.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H, m2) && m2 == m);
    // What was left round BAG, RUN and POKEMON in Alpha Sapphire (2026-12-24): coloured bricks and the black bar.
    std::vector<uint32_t> brick(px.size(), 0xFFE4A998u);
    for (size_t i = size_t(228) * LAYOUT_TOUCH_W; i < brick.size(); i++) brick[i] = 0xFF020404u;
    assert(strip_mask(sc, brick.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H, m));
    for (auto& at : {std::pair{69, 187}, {105, 212}, {192, 204}, {201, 208}, {98, 231}, {125, 237}, {215, 235}})
      assert(!m[size_t(at.second) * LAYOUT_TOUCH_W + at.first]);
    for (int i = 1; i < sc.count; i++) assert(m[size_t(sc.pieces[i].y + sc.pieces[i].h / 2) * LAYOUT_TOUCH_W + sc.pieces[i].x + sc.pieces[i].w / 2]);
  }
  // BAG and POKEMON open touch-screen pages; FIGHT, RUN and the moves don't.
  assert(g->screens[0].pieces[1].opensTouch && g->screens[0].pieces[3].opensTouch && !g->screens[0].pieces[0].opensTouch);
  for (int s = 1; s < g->count; s++)
    for (int i = 0; i < g->screens[s].count; i++) assert(!g->screens[s].pieces[i].opensTouch);
}

// A menu's column: inside the top screen against its right edge, no taller than its share, every piece its own
// shape at one scale, none overlapping, a tap on each landing on its own button.
static void check_menu(const StripGame* g, int s, const StripLayout& l, const DsBox& top) {
  const StripScreen& sc = g->screens[s];
  assert(l.band.x >= top.x && l.band.x + l.band.w <= top.x + top.w && l.band.y >= top.y && l.band.y + l.band.h <= top.y + top.h);
  assert(top.x + top.w - (l.band.x + l.band.w) <= top.h / 20 + 1);
  assert(l.band.h <= top.h * STRIP_MENU_H + 2 && l.band.w <= top.w * STRIP_MENU_W + 2);
  const double k = double(l.placed[0].h) / sc.pieces[0].h;
  for (int i = 0; i < sc.count; i++) {
    const DsBox& b = l.placed[size_t(i)];
    assert(b.shown() && b.x >= l.band.x && b.x + b.w <= l.band.x + l.band.w && b.y >= l.band.y && b.y + b.h <= l.band.y + l.band.h);
    assert(std::abs(b.w - sc.pieces[i].w * k) <= 2 && std::abs(b.h - sc.pieces[i].h * k) <= 2);
    for (int j = 0; j < i; j++) {
      const DsBox& o = l.placed[size_t(j)];
      assert(!(b.x < o.x + o.w && o.x < b.x + b.w && b.y < o.y + o.h && o.y < b.y + b.h));
      if (sc.pieces[j].row < sc.pieces[i].row) assert(o.y < b.y);  // top down in row order
    }
    int tx = -1, ty = -1;
    bool opens = true;
    assert(strip_tap(g, l, b.x + b.w / 2, b.y + b.h / 2, tx, ty, &opens) && !opens);
    const StripPiece& sp = sc.pieces[i];
    assert(tx >= sp.x && tx < sp.x + sp.w && ty >= sp.y && ty < sp.y + sp.h);
  }
}

// X / Y's pages: the grey bar at the touch screen's foot, lit or dimmed, at any scale; not the field's dark foot.
static void check_pages(const StripGame* xy, const StripGame* oras) {
  for (int scale = 1; scale <= 2; scale++) {
    const int w = LAYOUT_TOUCH_W * scale, h = LAYOUT_TOUCH_H * scale;
    for (uint32_t bar : {0xFFC9C9C9u, 0xFFE6E6E8u, 0xFF525254u}) {
      std::vector<uint32_t> px(size_t(w) * h, 0xFF0B1F4Du);
      for (int y = 230 * scale; y < h; y++)
        for (int x = 0; x < w; x++) px[size_t(y) * w + x] = bar;
      assert(strip_page(xy, px.data(), w, h));  // lit, a little lighter, or dimmed under a question
      assert(!strip_page(oras, px.data(), w, h) && !strip_page(nullptr, px.data(), w, h));
    }
    std::vector<uint32_t> field(size_t(w) * h, 0xFF0B1F4Du);
    assert(!strip_page(xy, field.data(), w, h));
    // Grey only at the right end (a button), not along the bar: not a page.
    for (int y = 230 * scale; y < h; y++)
      for (int x = 310 * scale; x < w; x++) field[size_t(y) * w + x] = 0xFFC9C9C9u;
    assert(!strip_page(xy, field.data(), w, h));
  }
  // The bar's twelve points as read on X (2026-12-24): the party and the bag are pages; the CONTINUE screen's warm
  // floor, the title's art and that art dimmed as it fades aren't.
  const struct {
    bool page;
    uint32_t at[12];
  } read[] = {
      {true, {0xD0D0D0, 0x686868, 0x868686, 0x7A7A7A, 0x686868, 0xD0D0D0,
             0xD0D0D0, 0xD0D0D0, 0xD0D0D0, 0xCECECE, 0xA1A1A1, 0xCBCBCB}},
      {true, {0x9F9F77, 0x91916B, 0x7C7C5C, 0x6E6E4F, 0x626247, 0x5F5F40,
             0x8D8D8D, 0xD0D0D0, 0xD0D0D0, 0xCECECE, 0x747474, 0xCBCBCB}},
      {false, {0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1,
             0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1}},
      {false, {0xD2D9CB, 0xD3DCC4, 0xDDE6D1, 0xDFE7D0, 0xECF4D1, 0xD6ECD9,
             0xABBDE2, 0xC8D0C0, 0xC6D0BC, 0xC9CDB7, 0xCCD2C2, 0xD1D6C7}},
      {false, {0x697160, 0x626A58, 0x656B5B, 0x1F1F22, 0x4E4A47, 0x161718,
             0x6A6F6D, 0x6C6B63, 0x5B634B, 0x505A40, 0x505746, 0x5A6151}},
  };
  static constexpr int XS[] = {4, 30, 60, 90, 120, 150, 180, 210, 240, 270, 300, 316};
  for (auto& f : read) {
    std::vector<uint32_t> px(size_t(LAYOUT_TOUCH_W) * LAYOUT_TOUCH_H, 0xFF0B1F4Du);
    for (int i = 0; i < 12; i++) px[size_t(238) * LAYOUT_TOUCH_W + XS[i]] = 0xFF000000u | f.at[i];
    assert(strip_page(xy, px.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H) == f.page);
  }
  // Omega Ruby / Alpha Sapphire's: the dark teal bar, or the pale one under a question; not X / Y's grey, nor the
  // field's grey foot (AreaNav's).
  for (int scale = 1; scale <= 2; scale++) {
    const int w = LAYOUT_TOUCH_W * scale, h = LAYOUT_TOUCH_H * scale;
    auto foot = [&](uint32_t bar) {
      std::vector<uint32_t> px(size_t(w) * h, 0xFF5C5C5Cu);
      for (int y = 230 * scale; y < h; y++)
        for (int x = 0; x < w; x++) px[size_t(y) * w + x] = bar;
      return px;
    };
    for (uint32_t bar : {0xFF224F44u, 0xFFA6B6B3u}) {
      assert(strip_page(oras, foot(bar).data(), w, h));
      assert(!strip_page(xy, foot(bar).data(), w, h));
    }
    for (uint32_t bar : {0xFF5E5E60u, 0xFFC9C9C9u, 0xFF0B1F4Du}) assert(!strip_page(oras, foot(bar).data(), w, h));
  }
  std::vector<uint32_t> grey(size_t(LAYOUT_TOUCH_W) * LAYOUT_TOUCH_H, 0xFFC9C9C9u);
  assert(strip_page(xy, grey.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H));
  assert(!strip_page(xy, grey.data(), LAYOUT_TOUCH_W - 1, LAYOUT_TOUCH_H));
}

int main() {
  const StripGame* oras = strip_game(0x000400000011C500ull);
  assert(oras && strip_game(0x000400000011C400ull) == oras);
  const StripGame* xy = strip_game(0x0004000000055D00ull);
  assert(xy && strip_game(0x0004000000055E00ull) == xy && xy != oras);
  assert(!strip_game(0x00040000001B5100ull));  // Ultra Moon: n3ds_usum.h's
  // The hacks by their own title ids: Rising Ruby / Sinking Sapphire as ORAS, X / Y Legacy as X / Y.
  assert(strip_game(0x000400000FF5C400ull) == oras && strip_game(0x000400000FF5C500ull) == oras);
  assert(strip_game(0x000400000E4C3100ull) == xy && strip_game(0x000400000E4C3200ull) == xy);
  check(oras);
  check(xy);
  check_pages(xy, oras);
  // Each game's screens are its own: X's dots aren't taken for an ORAS screen, nor the other way round.
  for (int s = 0; s < xy->count; s++) {
    const auto px = painted(xy->screens[s], 1);
    assert(strip_detect(oras, px.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H) == -1);
  }
  for (int s = 0; s < oras->count; s++) {
    const auto px = painted(oras->screens[s], 1);
    assert(strip_detect(xy, px.data(), LAYOUT_TOUCH_W, LAYOUT_TOUCH_H) == -1);
  }
  std::puts("n3ds strip ok");
  return 0;
}

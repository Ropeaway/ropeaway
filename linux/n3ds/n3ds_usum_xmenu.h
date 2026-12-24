// GPL-3.0. ONE SCREEN's X menu for Ultra Sun and Ultra Moon, ported from FullDex's Ultra Sun / Ultra Moon add-on
// (tools/pc/usum-addon/usumfix.c, "the X menu", github.com/mamesj/fulldex, GPL-3.0, by mamesj): see docs/CREDITS.md.
//
// The X menu lives on the touch screen only: six options a page (two pages), back and SAVE. FullDex tells it apart by
// its background at the top and bottom, where nothing moves, and draws it anew beside the game: each option's pill and
// icon cut out of the background (a flood from the background that stops at the pills' dark outlines), its label
// white on a dark edge, back and SAVE as clean panels, and L and R keys for the two pages, the other page's green "!"
// on the key that goes there. A press on a piece presses the same spot on the touch screen; the game's own cursor
// (the D-pad, A, B, Y, L and R) works as it always does, so a controller plays it with the menu in sight.
//
// FullDex's background test is Ultra Sun's yellow; Ultra Moon's menu is blue (measured on the English Ultra Moon), so
// either counts. Sun and Moon's (measured on the English Sun) is indigo and teal, with SAVE among its options. Its layout is the program's "Menus: Laid out" one: the options at the right of the top screen.
// Pure (no SDL), so test_usum.cpp checks it.
#pragma once
#include "n3ds_usum.h"
#include "n3ds_usum_page.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace n3ds {
namespace usum {

// (usumfix.c XM_*) The options' bands on the touch screen: each row's pill (y0, y1) and label (y0, y1), each column's x.
inline constexpr int XM_ROWS[3][4] = {{27, 69, 69, 88}, {88, 131, 131, 148}, {148, 191, 191, 206}};
// Sun and Moon's rows (measured on the English Sun); their columns, back and page arrows are the Ultra games', and
// SAVE is one of the six options, not a bar.
inline constexpr int XM_ROWS_SM[3][4] = {{38, 74, 74, 94}, {94, 130, 130, 150}, {150, 186, 186, 207}};
using XRows = const int (*)[4];
inline XRows xm_rows(bool sm) { return sm ? XM_ROWS_SM : XM_ROWS; }
inline constexpr int XM_COLS[2][2] = {{14, 159}, {161, 306}};
// Back and SAVE (x, y, w, h), and where a press on each lands; the page arrows' taps (the second page's left, the
// first page's right).
inline constexpr int XM_BACK[4] = {0, 208, 36, 32}, XM_SAVE[4] = {183, 208, 137, 32};
inline constexpr int XM_BACK_TAP[2] = {13, 224}, XM_SAVE_TAP[2] = {250, 224};
inline constexpr int XM_PAGE_TAP[2][2] = {{15, 15}, {303, 15}};

struct XMenu {
  bool up = false;
  bool sm = false;     // Sun / Moon's menu
  int page = 0;        // the page shown, 0 or 1
  bool news = false;   // the other page has something new (its dot's green "!")
  int sel = -1;        // the option under the game's cursor (0-5, left to right then down), -1 not seen
  bool pill[6] = {}, label[6] = {};  // each option's pill and label cut out cleanly this frame
};

namespace xm_detail {
// A pixel of the touch screen as read (any whole multiple of 320 x 240), in its own pixels.
struct Raw {
  const uint32_t* px;
  int w, h, sx, sy;
  uint32_t at(int x, int y) const { return px[size_t(y) * w + size_t(x)]; }
  static int lum(uint32_t p) { return (299 * int(p >> 16 & 255) + 587 * int(p >> 8 & 255) + 114 * int(p & 255)) / 1000; }
};
}  // namespace xm_detail

// Is the X menu up (x_menu_up, n3ds_usum_page.h)? Then its page, news and cursor.
inline XMenu read_xmenu(const Frame& f, bool sm = false) {
  XMenu m;
  m.sm = sm;
  if (!f.ok() || !x_menu_up(f, sm)) return m;
  m.up = true;
  auto lum = [&](int x, int y) {
    int r, g, b;
    f.at(x, y, r, g, b);
    return 299 * r + 587 * g + 114 * b;
  };
  // The page shown: its dot is lit (white). The other's carries a green "!" at its right when that page has news.
  const int dot = sm ? 22 : 15;
  m.page = lum(144, dot) > lum(172, dot) ? 0 : 1;
  const int oc = m.page ? 144 : 172;
  int green = 0;
  for (int y = dot - 10; y < dot + 8; y++)
    for (int x = oc + 4; x <= oc + 18; x++) {
      int r, g, b;
      f.at(x, y, r, g, b);
      green += g > 120 && r < 90 && b < 120;
    }
  m.news = green >= 6;
  // The cursor: a pale red arrow at the left end of its option's pill (row y0 + 14 to + 30), where the background
  // otherwise shows. Its pinkish-red has red well over both green and blue, as no background or pill end there has.
  // Sun and Moon's is a full red, in a smaller box that keeps clear of most of the pills' own red and orange rings.
  const XRows rows = xm_rows(sm);
  const int in = sm ? 21 : 13, side = sm ? 10 : 16, least = sm ? 25 : 12;
  int best = 0;
  for (int s = 0; s < 6; s++) {
    const int x0 = XM_COLS[s % 2][0] + in, y0 = rows[s / 2][0] + 14;
    int c = 0;
    for (int y = y0; y < y0 + side; y++)
      for (int x = x0; x < x0 + side; x++) {
        int r, g, b;
        f.at(x, y, r, g, b);
        c += r > 200 && r - g > 80 && r - b > 80;
      }
    if (c > best) best = c, m.sel = s;
  }
  if (best < least) m.sel = -1;
  return m;
}

// The menu's art, at the touch screen's own resolution (w x h, straight alpha in the top byte): each option's pill and
// icon as the game draws them, its label white on a dark edge, nothing else (alpha 0). Sets m.pill / m.label.
inline void xmenu_art(const uint32_t* px, int w, int h, XMenu& m, std::vector<uint32_t>& out) {
  out.assign(size_t(w) * h, 0);
  const Frame f = frame_of(px, w, h);
  if (!f.ok()) return;
  const xm_detail::Raw raw{px, w, h, f.sx, f.sy};
  const XRows rows = xm_rows(m.sm);
  std::vector<unsigned char> pass, reach;
  std::vector<int> q;
  std::vector<float> ink;
  for (int s = 0; s < 6; s++) {
    const int c = s % 2, r = s / 2;
    // The pill and its icon (usumfix.c xm_pill): what a flood from the band's bright, coloured top and bottom rows
    // can't reach through bright pixels. Kept when it is a sensible share of the band. Sun and Moon's teal is known by its
    // colour instead (as dark as some pills), and the flood comes in from all four sides.
    {
      const int x0 = XM_COLS[c][0] * f.sx, x1 = XM_COLS[c][1] * f.sx, y0 = rows[r][0] * f.sy, y1 = rows[r][1] * f.sy;
      const int W = x1 - x0, H = y1 - y0;
      pass.assign(size_t(W) * H, 0), reach.assign(size_t(W) * H, 0), q.clear();
      for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
          const uint32_t p = raw.at(x0 + x, y0 + y);
          pass[size_t(y) * W + x] = m.sm ? sm_teal(p >> 16 & 255, p >> 8 & 255, p & 255) : xm_detail::Raw::lum(p) > 110;
        }
      if (m.sm)
        for (int y = 0; y < H; y++)
          for (int x : {0, W - 1})
            if (pass[size_t(y) * W + x] && !reach[size_t(y) * W + x]) reach[size_t(y) * W + x] = 1, q.push_back(y * W + x);
      for (int y : {0, H - 1})
        for (int x = 0; x < W; x++) {
          if (!pass[size_t(y) * W + x] || reach[size_t(y) * W + x]) continue;
          const uint32_t p = raw.at(x0 + x, y0 + y);
          const int R = p >> 16 & 255, G = p >> 8 & 255, B = p & 255;
          const int mx = std::max({R, G, B}), mn = std::min({R, G, B});
          if (mx > 1 && float(mx - mn) / mx > 0.25f) reach[size_t(y) * W + x] = 1, q.push_back(y * W + x);
        }
      for (size_t i = 0; i < q.size(); i++) {
        const int y = q[i] / W, x = q[i] % W;
        static constexpr int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (auto& d : D) {
          const int xx = x + d[0], yy = y + d[1];
          if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
          const size_t k = size_t(yy) * W + xx;
          if (reach[k] || !pass[k]) continue;
          reach[k] = 1, q.push_back(yy * W + xx);
        }
      }
      if (m.sm) {  // Sun's teal, darkened beside an icon: loose specks of a few pixels, not part of the art
        std::vector<unsigned char> seen(reach);
        for (size_t i = 0; i < seen.size(); i++) {
          if (seen[i]) continue;
          q.assign(1, int(i)), seen[i] = 1;
          for (size_t j = 0; j < q.size(); j++) {
            const int y = q[j] / W, x = q[j] % W;
            for (int dy = -1; dy <= 1; dy++)
              for (int dx = -1; dx <= 1; dx++) {
                const int xx = x + dx, yy = y + dy;
                if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
                const size_t k = size_t(yy) * W + xx;
                if (!seen[k]) seen[k] = 1, q.push_back(int(k));
              }
          }
          if (q.size() < size_t(20 * f.sx * f.sy))
            for (int k : q) reach[size_t(k)] = 1;
        }
        // Teal too dark for the flood, but still teal (green and blue well above a red of 30 or more), on an icon's edge:
        // peeled off a pixel at a time, two deep. The icons' own outlines are dark grey or brown, and the pill's own rim
        // has no red.
        for (int round = 0; round < 2 * std::max(f.sx, f.sy); round++) {
          q.clear();
          for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
              const size_t k = size_t(y) * W + x;
              if (reach[k]) continue;
              const bool edge = (x > 0 && reach[k - 1]) || (x + 1 < W && reach[k + 1]) || (y > 0 && reach[k - W]) ||
                                (y + 1 < H && reach[k + W]);
              const uint32_t p = px[size_t(y0 + y) * w + size_t(x0 + x)];
              const int R = p >> 16 & 255, G = p >> 8 & 255, B = p & 255;
              if (edge && R > 30 && G > R + 25 && B > R + 10 && std::max(G, B) < 130) q.push_back(int(k));
            }
          for (int k : q) reach[size_t(k)] = 1;
        }
      }
      int n = 0;
      for (unsigned char v : reach) n += !v;
      m.pill[s] = n > W * H / 30 && n < W * H * 85 / 100;
      if (m.pill[s])
        for (int y = 0; y < H; y++)
          for (int x = 0; x < W; x++)
            if (!reach[size_t(y) * W + x]) out[size_t(y0 + y) * w + x0 + x] = raw.at(x0 + x, y0 + y) | 0xFF000000u;
    }
    // The label (usumfix.c xm_label): its dark letters as coverage, white, over that grown by a pixel and a quarter
    // as a dark edge. Sun and Moon's letters are white already: their red, which the teal lacks.
    {
      const int x0 = XM_COLS[c][0] * f.sx, x1 = XM_COLS[c][1] * f.sx, y0 = rows[r][2] * f.sy, y1 = rows[r][3] * f.sy;
      const int W = x1 - x0, H = y1 - y0;
      ink.assign(size_t(W) * H, 0);
      float total = 0;
      for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
          const uint32_t p = raw.at(x0 + x, y0 + y);
          const float v = m.sm ? std::clamp((float(p >> 16 & 255) - 150.0f) / 90.0f, 0.f, 1.f)
                               : std::clamp((125.0f - xm_detail::Raw::lum(p)) / 65.0f, 0.f, 1.f);
          ink[size_t(y) * W + x] = v, total += v;
        }
      const float scale = float(f.sx * f.sy);
      m.label[s] = total / scale > 15 && total < W * H * 0.6f;
      if (!m.label[s]) continue;
      const int rad = std::max(1, f.sx);
      for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
          float e = 0;
          for (int dy = -rad; dy <= rad; dy++)
            for (int dx = -rad; dx <= rad; dx++) {
              const int xx = x + dx, yy = y + dy;
              if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
              const float d = float(std::abs(dx) + std::abs(dy)) / rad;
              const float wgt = d == 0 ? 1.0f : d <= 1 ? 0.75f : 0.336f;
              e = std::max(e, ink[size_t(yy) * W + xx] * wgt);
            }
          const float a = ink[size_t(y) * W + x];
          // white over the dark edge (13, 18, 38): straight colour and the two alphas together
          const float oa = a + e * (1 - a);
          if (oa <= 0.004f) continue;
          const float k = a / oa;
          const int R = int(255 * k + 13 * (1 - k) + 0.5f), G = int(255 * k + 18 * (1 - k) + 0.5f),
                    B = int(255 * k + 38 * (1 - k) + 0.5f);
          out[size_t(y0 + y) * w + x0 + x] = uint32_t(int(oa * 255 + 0.5f)) << 24 | uint32_t(R) << 16 | uint32_t(G) << 8 | uint32_t(B);
        }
    }
  }
}

// ---- the layout: the six options in their own places, scaled, at the right of the top screen; L and R over them,
// back and SAVE under them (window pixels)
enum XPart { XP_OPTION, XP_BACK, XP_SAVE, XP_KEY_L, XP_KEY_R };
struct XPiece {
  int part = XP_OPTION, option = -1;
  float sx = 0, sy = 0, sw = 0, sh = 0;  // the touch screen's part it shows (options and panels)
  float x = 0, y = 0, w = 0, h = 0;      // where it goes
  int tx = 0, ty = 0;                    // where a press on it lands (options: the point pressed)
  bool lit = false;                      // the game's cursor is on it
  bool dim = false;                      // a key with no page that way
  bool news = false;                     // a key going to the page with news
};
struct XLayout {
  std::vector<XPiece> pieces;
  bool sm = false;
  bool shown() const { return !pieces.empty(); }
};

// The pieces for menu m over a top screen at top; scale multiplies the size (1: FullDex's 1.3 times the touch screen at
// a 720-line top screen, more as it grows).
inline XLayout place_xmenu(const XMenu& m, const DsBox& top, float scale = 1) {
  XLayout out;
  if (!m.up || !top.shown()) return out;
  out.sm = m.sm;
  const XRows rows = xm_rows(m.sm);
  const float u = float(top.h) / 720.0f * scale, k = 1.3f * u * 1.25f;
  const float gx0 = float(XM_COLS[0][0]), gx1 = float(XM_COLS[1][1]), gy0 = float(rows[0][0]), gy1 = float(rows[2][3]);
  const float gw = (gx1 - gx0) * k, gh = (gy1 - gy0) * k;
  const float keyW = 40 * u * 1.25f, keyH = 34 * u * 1.25f, gap = 14 * u, panelH = 32 * k;
  const float total = keyH + gap + gh + gap + panelH;
  const float left = top.x + top.w - 28 * u - gw, y0 = top.y + (top.h - total) / 2 + keyH + gap;
  for (int s = 0; s < 6; s++) {
    XPiece p;
    p.part = XP_OPTION, p.option = s;
    p.sx = float(XM_COLS[s % 2][0]), p.sw = float(XM_COLS[s % 2][1] - XM_COLS[s % 2][0]);
    p.sy = float(rows[s / 2][0]), p.sh = float(rows[s / 2][3] - rows[s / 2][0]);
    p.x = left + (p.sx - gx0) * k, p.y = y0 + (p.sy - gy0) * k, p.w = p.sw * k, p.h = p.sh * k;
    p.tx = int(p.sx + p.sw / 2), p.ty = (rows[s / 2][0] + rows[s / 2][1]) / 2;
    p.lit = m.sel == s;
    out.pieces.push_back(p);
  }
  // L and R side by side over the middle of the six; the one with no page that way dimmed.
  const float mid = left + gw / 2, ky = y0 - gap - keyH;
  for (int i = 0; i < 2; i++) {
    XPiece p;
    p.part = i ? XP_KEY_R : XP_KEY_L;
    p.x = i ? mid + 20 * u : mid - 20 * u - keyW, p.y = ky, p.w = keyW, p.h = keyH;
    p.tx = XM_PAGE_TAP[i][0], p.ty = XM_PAGE_TAP[i][1];
    p.dim = m.page == i;  // page 0 has nothing to its left, page 1 nothing to its right
    p.news = m.news && !p.dim;
    out.pieces.push_back(p);
  }
  // Back at the left, SAVE at the right, under the options.
  const float py = y0 + gh + gap, pk = panelH / 32;
  XPiece b;
  b.part = XP_BACK;
  b.sx = float(XM_BACK[0]), b.sy = float(XM_BACK[1]), b.sw = float(XM_BACK[2]), b.sh = float(XM_BACK[3]);
  b.x = left, b.y = py, b.w = b.sw * pk, b.h = panelH, b.tx = XM_BACK_TAP[0], b.ty = XM_BACK_TAP[1];
  out.pieces.push_back(b);
  if (m.sm) return out;
  XPiece v;
  v.part = XP_SAVE;
  v.sx = float(XM_SAVE[0]), v.sy = float(XM_SAVE[1]), v.sw = float(XM_SAVE[2]), v.sh = float(XM_SAVE[3]);
  v.w = v.sw * pk, v.h = panelH, v.x = left + gw - v.w, v.y = py, v.tx = XM_SAVE_TAP[0], v.ty = XM_SAVE_TAP[1];
  out.pieces.push_back(v);
  return out;
}

// A window point on a piece: the touch-screen point to press. opens: it opens a page on the touch screen (an option,
// SAVE), not back or a page key.
inline bool tap_xmenu(const XLayout& l, int px, int py, int& tx, int& ty, bool* opens = nullptr) {
  for (const XPiece& p : l.pieces) {
    if (px < p.x || py < p.y || px >= p.x + p.w || py >= p.y + p.h) continue;
    if (p.dim) return false;
    if (p.part == XP_OPTION) {
      tx = std::clamp(int(p.sx + (px - p.x) / p.w * p.sw), 0, LAYOUT_TOUCH_W - 1);
      ty = std::clamp(int(p.sy + (py - p.y) / p.h * p.sh), 0, LAYOUT_TOUCH_H - 1);
      // a press on a label presses its pill (the label isn't a button)
      const int r = p.option / 2;
      if (const XRows rows = xm_rows(l.sm); ty >= rows[r][1]) ty = (rows[r][0] + rows[r][1]) / 2;
    } else {
      tx = p.tx, ty = p.ty;
    }
    if (opens) *opens = p.part == XP_OPTION || p.part == XP_SAVE;
    return true;
  }
  return false;
}

}  // namespace usum
}  // namespace n3ds

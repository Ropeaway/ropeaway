/* GPL-3.0, see ../NOTICE. GENERATED COVERS (cover_gen.h). */
#include "cover_gen.h"
#include "http.h"
#include "pocket_os.h"
#include "../third_party/stb/stb_image.h"

#include <math.h>
#include <mgba-util/vfs.h>
#include <mgba/core/config.h>
#include <mgba/core/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zlib.h"

void cover_xbrz(int factor, const uint32_t *in, uint32_t *out, int w, int h); // cover_xbrz.cpp

#define A(p) ((int)((p) >> 24 & 0xFF)) // int: a difference of two channels may be negative
#define R(p) ((int)((p) >> 16 & 0xFF))
#define G(p) ((int)((p) >> 8 & 0xFF))
#define B(p) ((int)((p)&0xFF))
#define ARGB(a, r, g, b) ((uint32_t)(a) << 24 | (uint32_t)(r) << 16 | (uint32_t)(g) << 8 | (uint32_t)(b))

static int clamp255(double v) { return v < 0 ? 0 : v > 255 ? 255 : (int)(v + 0.5); }

/* ---- The title screen ---- */

enum { KEY_A = 1 << 0, KEY_START = 1 << 3 };
enum { BOOT_FRAMES = 3600, START_FROM = 480, START_EVERY = 120, LOOK_EVERY = 30, LOOK_FROM = 120, TITLE_SCORE = 300 };

static bool logo_yellow(uint32_t p) { return R(p) > 200 && G(p) > 160 && B(p) < 110; }

static int logo_patch(const uint32_t *t, int *x0, int *y0, int *x1, int *y1);

/* How much a frame looks like a title: the size of its logo's yellow word (0: none, or a bar, not a word). */
static int title_score(const uint32_t *px) {
  int x0, y0, x1, y1;
  return logo_patch(px, &x0, &y0, &x1, &y1);
}

bool cover_gen_title(const char *romPath, uint32_t *out) {
  struct VFile *vf = VFileOpen(romPath, O_RDONLY);
  struct mCore *c = vf ? mCoreFindVF(vf) : NULL;
  if (!c || !c->init(c)) {
    if (vf)
      vf->close(vf);
    return false;
  }
  mCoreInitConfig(c, NULL);
  unsigned w, h;
  c->desiredVideoDimensions(c, &w, &h);
  uint32_t *video = w == COVER_SCREEN_W && h == COVER_SCREEN_H ? calloc((size_t)w * h, sizeof *video) : NULL;
  if (!video || !c->loadROM(c, vf)) {
    free(video);
    if (!video)
      vf->close(vf);
    mCoreConfigDeinit(&c->config);
    c->deinit(c);
    return false;
  }
  c->setVideoBuffer(c, (void *)video, w);
  c->setAudioBufferSize(c, 2048);
  c->reset(c); // no save: this run never sees the player's
  static uint32_t frame[COVER_SCREEN_W * COVER_SCREEN_H];
  int best = 0, now = 0;
  for (int f = 1; f <= BOOT_FRAMES; f++) {
    // START skips an intro (A a hack's notice), only while no title shows: pressed on the title it would leave it
    bool press = f >= START_FROM && f % START_EVERY == 0 && now <= TITLE_SCORE;
    c->setKeys(c, press ? (f / START_EVERY % 2 ? KEY_A : KEY_START) : 0);
    c->runFrame(c);
    if (f >= LOOK_FROM && f % LOOK_EVERY == 0) {
      for (size_t i = 0; i < (size_t)w * h; i++) { // the core's 0xXXBBGGRR
        uint32_t p = video[i];
        frame[i] = ARGB(0xFF, p & 0xFF, p >> 8 & 0xFF, p >> 16 & 0xFF);
      }
      // the title as it settles: its logo near its fullest, as late as that lasts (a title fades in, its version
      // name and backdrop last)
      int s = now = title_score(frame);
      if (s > 0 && s * 10 >= best * 9) {
        best = s > best ? s : best;
        memcpy(out, frame, (size_t)w * h * sizeof *out);
      }
    }
  }
  free(video);
  mCoreConfigDeinit(&c->config);
  c->deinit(c);
  return best > TITLE_SCORE;
}

/* The logo's word, as its yellow pixel count and box; 0 when no patch is shaped like one. */
static int logo_patch(const uint32_t *t, int *px0, int *py0, int *px1, int *py1) {
  // The logo's word is the biggest patch of logo yellow (its letters joined across their gaps); stars, flames and
  // the like are smaller patches of their own.
  enum { W = COVER_SCREEN_W, H = COVER_SCREEN_H * 2 / 3, GAP = 4 };
  static uint8_t joined[W * H];
  static int patch[W * H], queue[W * H];
  memset(joined, 0, sizeof joined);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if (logo_yellow(t[y * W + x]))
        for (int j = y - GAP < 0 ? 0 : y - GAP; j <= y + GAP && j < H; j++)
          for (int i = x - GAP < 0 ? 0 : x - GAP; i <= x + GAP && i < W; i++)
            joined[j * W + i] = 1;
  memset(patch, 0, sizeof patch);
  int bestCount = 0, x0 = 0, y0 = 0, x1 = -1, y1 = -1;
  for (int start = 0, id = 0; start < W * H; start++) {
    if (!joined[start] || patch[start])
      continue;
    id++;
    int head = 0, tail = 0, count = 0, ax = W, ay = H, zx = -1, zy = -1;
    patch[start] = id, queue[tail++] = start;
    while (head < tail) {
      int k = queue[head++], x = k % W, y = k / W;
      if (logo_yellow(t[k])) {
        count++;
        ax = x < ax ? x : ax, zx = x > zx ? x : zx, ay = y < ay ? y : ay, zy = y > zy ? y : zy;
      }
      static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
      for (int d = 0; d < 4; d++) {
        int nx = x + dx[d], ny = y + dy[d];
        if (nx >= 0 && ny >= 0 && nx < W && ny < H && joined[ny * W + nx] && !patch[ny * W + nx])
          patch[ny * W + nx] = id, queue[tail++] = ny * W + nx;
      }
    }
    if (count > bestCount)
      bestCount = count, x0 = ax, y0 = ay, x1 = zx, y1 = zy;
  }
  // a word of letters at the top, not a star, a row of flames low down or a bar (a bar fills its box, or runs edge to
  // edge; letters leave gaps)
  int area = (x1 - x0 + 1) * (y1 - y0 + 1);
  if (bestCount < 200 || x1 - x0 < 60 || x1 - x0 > W - 12 || y0 > H / 3 || y1 - y0 < 16 || bestCount * 10 > area * 8)
    return 0;
  *px0 = x0, *py0 = y0, *px1 = x1, *py1 = y1;
  return bestCount;
}

bool cover_gen_logo_box(const uint32_t *t, int *bx, int *by, int *bw, int *bh) {
  int x0, y0, x1, y1;
  if (!logo_patch(t, &x0, &y0, &x1, &y1))
    return false;
  // The outline round the letters, and the version's name under them (about the logo's height).
  int lh = y1 - y0 + 1;
  x0 -= 6, x1 += 6, y0 -= 6;
  y1 += lh + 6;
  x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0;
  x1 = x1 >= COVER_SCREEN_W ? COVER_SCREEN_W - 1 : x1;
  y1 = y1 >= COVER_SCREEN_H ? COVER_SCREEN_H - 1 : y1;
  *bx = x0, *by = y0, *bw = x1 - x0 + 1, *bh = y1 - y0 + 1;
  return true;
}

/* ---- The player's picture and the box's Pokemon ---- */

static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static unsigned rd16(const uint8_t *p) { return p[0] | p[1] << 8; }

static bool in_rom(uint32_t ptr, size_t len) { return ptr >= 0x08000000u && ptr - 0x08000000u < len; }

/* LZ77 (the BIOS's 0x10 kind) at ROM offset OFF into OUT (CAP bytes); its size, 0 on bad data. */
static size_t lz77(const uint8_t *rom, size_t len, size_t off, uint8_t *out, size_t cap) {
  if (off + 4 > len || rom[off] != 0x10)
    return 0;
  size_t size = rom[off + 1] | (size_t)rom[off + 2] << 8 | (size_t)rom[off + 3] << 16, n = 0, i = off + 4;
  if (size > cap)
    return 0;
  while (n < size) {
    if (i >= len)
      return 0;
    uint8_t flags = rom[i++];
    for (int b = 0; b < 8 && n < size; b++) {
      if (flags & (0x80 >> b)) {
        if (i + 1 >= len)
          return 0;
        unsigned v = rom[i] << 8 | rom[i + 1];
        i += 2;
        size_t run = (v >> 12) + 3, back = (v & 0xFFF) + 1;
        if (back > n)
          return 0;
        for (size_t k = 0; k < run && n < size; k++, n++)
          out[n] = out[n - back];
      } else {
        if (i >= len)
          return 0;
        out[n++] = rom[i++];
      }
    }
  }
  return size;
}

/* A table of {pointer, u16 a, u16 b} entries numbered 0, 1, 2 ... in a (WHICH = 0: b; 1: a): its length at OFF. */
static int run_at(const uint8_t *rom, size_t len, size_t off, int which, unsigned size) {
  int n = 0;
  while (off + 8 * (size_t)n + 8 <= len) {
    const uint8_t *e = rom + off + 8 * (size_t)n;
    unsigned a = rd16(e + 4), b = rd16(e + 6);
    if (!in_rom(rd32(e), len) || (which ? a : b) != (unsigned)n || (size && !which && a != size && a != size * 2))
      break;
    n++;
  }
  return n;
}

bool cover_gen_player(const uint8_t *rom, size_t len, uint32_t *out) {
  // gTrainerFrontPicTable {pic, 0x800, i}: Emerald's 93 long, FireRed's 148 (the species' tables are 400+).
  size_t pics = 0;
  int n = 0;
  for (size_t off = 0; off + 16 <= len && !pics; off += 4)
    if (rd16(rom + off + 4) == 0x800 && rd16(rom + off + 6) == 0 && in_rom(rd32(rom + off), len)) {
      int k = run_at(rom, len, off, 0, 0x800);
      if (k >= 60 && k < 300)
        pics = off, n = k;
    }
  int player = n == 93 ? 71 : n == 148 ? 135 : -1; // Emerald's BRENDAN, FireRed's RED
  if (!pics || player < 0)
    return false;
  // gTrainerFrontPicPaletteTable {palette, i, 0}, as long, close after it.
  size_t pals = 0;
  for (size_t off = pics + 8 * (size_t)n; off + 16 <= len && off < pics + 8 * (size_t)n + 0x10000 && !pals; off += 4)
    if (rd16(rom + off + 4) == 0 && rd16(rom + off + 6) == 0 && in_rom(rd32(rom + off), len) &&
        run_at(rom, len, off, 1, 0) == n)
      pals = off;
  if (!pals)
    return false;
  static uint8_t tiles[0x1000], colours[0x40];
  if (lz77(rom, len, rd32(rom + pics + 8 * (size_t)player) - 0x08000000u, tiles, sizeof tiles) < 0x800 ||
      lz77(rom, len, rd32(rom + pals + 8 * (size_t)player) - 0x08000000u, colours, sizeof colours) < 32)
    return false;
  uint32_t rgb[16];
  for (int i = 0; i < 16; i++) {
    unsigned c = colours[i * 2] | colours[i * 2 + 1] << 8, r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
    rgb[i] = ARGB(0xFF, r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2);
  }
  int lit = 0;
  for (int y = 0; y < COVER_PIC; y++)
    for (int x = 0; x < COVER_PIC; x++) {
      uint8_t v = tiles[((y / 8) * 8 + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2];
      int c = x & 1 ? v >> 4 : v & 15;
      out[y * COVER_PIC + x] = c ? rgb[c] : 0;
      lit += c != 0;
    }
  return lit > 200;
}

int cover_gen_mascot(const uint8_t *rom, size_t len) {
  if (len < 0xB0)
    return 0;
  static const struct {
    char code[4];
    int national;
  } boxes[] = {{"BPEE", 384}, {"BPRE", 6}, {"BPGE", 3}, {"AXVE", 383}, {"AXPE", 382}};
  for (size_t i = 0; i < sizeof boxes / sizeof *boxes; i++)
    if (!memcmp(rom + 0xAC, boxes[i].code, 3)) // any language's cart
      return boxes[i].national;
  return 25;
}

/* ---- Drawing ---- */

/* SRC (sw x sh) to DST (dw x dh), bilinear (a box average first when it shrinks a lot); alpha kept. */
static void resize(const uint32_t *src, int sw, int sh, uint32_t *dst, int dw, int dh) {
  const uint32_t *s = src;
  uint32_t *tmp = NULL;
  int step = 1;
  while (sw / (step * 2) >= dw && sh / (step * 2) >= dh)
    step *= 2;
  if (step > 1) {
    int tw = sw / step, th = sh / step;
    tmp = malloc((size_t)tw * th * sizeof *tmp);
    if (tmp) {
      for (int y = 0; y < th; y++)
        for (int x = 0; x < tw; x++) {
          unsigned a = 0, r = 0, g = 0, b = 0;
          for (int yy = 0; yy < step; yy++)
            for (int xx = 0; xx < step; xx++) {
              uint32_t p = src[(y * step + yy) * sw + x * step + xx];
              a += A(p), r += R(p) * A(p), g += G(p) * A(p), b += B(p) * A(p);
            }
          tmp[y * tw + x] = a ? ARGB(a / (step * step), r / a, g / a, b / a) : 0;
        }
      s = tmp, sw = tw, sh = th;
    }
  }
  for (int y = 0; y < dh; y++) {
    double fy = (y + 0.5) * sh / dh - 0.5;
    int y0 = (int)floor(fy);
    double ty = fy - y0;
    int ya = y0 < 0 ? 0 : y0 >= sh ? sh - 1 : y0, yb = y0 + 1 >= sh ? sh - 1 : y0 + 1 < 0 ? 0 : y0 + 1;
    for (int x = 0; x < dw; x++) {
      double fx = (x + 0.5) * sw / dw - 0.5;
      int x0 = (int)floor(fx);
      double tx = fx - x0;
      int xa = x0 < 0 ? 0 : x0 >= sw ? sw - 1 : x0, xb = x0 + 1 >= sw ? sw - 1 : x0 + 1 < 0 ? 0 : x0 + 1;
      uint32_t q[4] = {s[ya * sw + xa], s[ya * sw + xb], s[yb * sw + xa], s[yb * sw + xb]};
      double wt[4] = {(1 - tx) * (1 - ty), tx * (1 - ty), (1 - tx) * ty, tx * ty};
      double a = 0, r = 0, g = 0, b = 0;
      for (int k = 0; k < 4; k++) {
        double wa = wt[k] * A(q[k]);
        a += wa, r += wa * R(q[k]), g += wa * G(q[k]), b += wa * B(q[k]);
      }
      dst[y * dw + x] = a > 0 ? ARGB(clamp255(a), clamp255(r / a), clamp255(g / a), clamp255(b / a)) : 0;
    }
  }
  free(tmp);
}

/* Pixel art made large: xBRZ's smooth edges at FACTOR, then to DW x DH. NULL when out of memory. */
static uint32_t *smooth(const uint32_t *src, int sw, int sh, int factor, int dw, int dh) {
  uint32_t *big = malloc((size_t)sw * sh * factor * factor * sizeof *big), *out = malloc((size_t)dw * dh * sizeof *out);
  if (!big || !out) {
    free(big);
    free(out);
    return NULL;
  }
  cover_xbrz(factor, src, big, sw, sh);
  resize(big, sw * factor, sh * factor, out, dw, dh);
  free(big);
  return out;
}

/* A box blur of radius R, three times (about a Gaussian), on each channel. */
static void blur(uint32_t *px, int w, int h, int r) {
  uint32_t *tmp = malloc((size_t)w * h * sizeof *tmp);
  if (!tmp || r < 1) {
    free(tmp);
    return;
  }
  for (int pass = 0; pass < 6; pass++) {
    bool across = pass % 2 == 0;
    const uint32_t *from = across ? px : tmp;
    uint32_t *to = across ? tmp : px;
    int lines = across ? h : w, n = across ? w : h;
    for (int l = 0; l < lines; l++) {
      for (int i = 0; i < n; i++) {
        unsigned s[4] = {0}, c = 0;
        for (int k = -r; k <= r; k++) {
          int j = i + k < 0 ? 0 : i + k >= n ? n - 1 : i + k;
          uint32_t p = across ? from[l * w + j] : from[j * w + l];
          s[0] += A(p), s[1] += R(p), s[2] += G(p), s[3] += B(p), c++;
        }
        to[across ? l * w + i : i * w + l] = ARGB(s[0] / c, s[1] / c, s[2] / c, s[3] / c);
      }
    }
  }
  free(tmp);
}

/* PIX (w x h) over OUT at (x, y), by its alpha times OPACITY. */
static void over(uint32_t *out, const uint32_t *pix, int w, int h, int x, int y, double opacity) {
  for (int j = 0; j < h; j++) {
    int oy = y + j;
    if (oy < 0 || oy >= COVER_H)
      continue;
    for (int i = 0; i < w; i++) {
      int ox = x + i;
      if (ox < 0 || ox >= COVER_W)
        continue;
      uint32_t p = pix[j * w + i];
      double a = A(p) / 255.0 * opacity;
      if (a <= 0)
        continue;
      uint32_t *d = &out[oy * COVER_W + ox];
      *d = ARGB(0xFF, clamp255(R(*d) + (R(p) - (int)R(*d)) * a), clamp255(G(*d) + (G(p) - (int)G(*d)) * a),
                clamp255(B(*d) + (B(p) - (int)B(*d)) * a));
    }
  }
}

/* A soft shadow of PIX's shape (black, blurred) under OUT at (x, y). */
static void shadow(uint32_t *out, const uint32_t *pix, int w, int h, int x, int y, int r, double opacity) {
  int pad = r * 3, sw = w + 2 * pad, sh = h + 2 * pad;
  uint32_t *s = calloc((size_t)sw * sh, sizeof *s);
  if (!s)
    return;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      s[(j + pad) * sw + i + pad] = ARGB(A(pix[j * w + i]), 0, 0, 0);
  blur(s, sw, sh, r);
  over(out, s, sw, sh, x - pad, y - pad, opacity);
  free(s);
}

/* The colour a picture is mostly, of its more colourful half (its own, not its outline's black). */
static uint32_t main_colour(const uint32_t *px, int w, int h) {
  double r = 0, g = 0, b = 0, n = 0;
  for (int i = 0; i < w * h; i += 3) {
    uint32_t p = px[i];
    int mx = R(p) > G(p) ? (R(p) > B(p) ? R(p) : B(p)) : (G(p) > B(p) ? G(p) : B(p));
    int mn = R(p) < G(p) ? (R(p) < B(p) ? R(p) : B(p)) : (G(p) < B(p) ? G(p) : B(p));
    double sat = mx - mn;
    if (A(p) < 200 || sat < 40 || mx < 60)
      continue;
    r += R(p) * sat, g += G(p) * sat, b += B(p) * sat, n += sat;
  }
  return n > 0 ? ARGB(0xFF, clamp255(r / n), clamp255(g / n), clamp255(b / n)) : ARGB(0xFF, 90, 120, 170);
}

static uint32_t lcg(uint32_t *s) { return *s = *s * 1664525u + 1013904223u; }

void cover_gen_compose(const struct cover_parts *p, uint32_t *out) {
  // The Pokemon first: its colour lights the scene.
  uint32_t *mon = NULL;
  int monW = 0, monH = 0;
  if (p->art && p->artW > 0 && p->artH > 0) {
    double k = 540.0 / (p->artW > p->artH ? p->artW : p->artH);
    monW = (int)(p->artW * k), monH = (int)(p->artH * k);
    mon = malloc((size_t)monW * monH * sizeof *mon);
    if (mon)
      resize(p->art, p->artW, p->artH, mon, monW, monH);
  } else if (p->hasSprite) {
    monW = monH = 480;
    mon = smooth(p->sprite, COVER_PIC, COVER_PIC, 6, monW, monH);
  }
  uint32_t tint = mon ? main_colour(mon, monW, monH) : ARGB(0xFF, 90, 120, 170);

  // The scene: the title screen filling the cover, blurred soft, darker toward the foot. None: the Pokemon's colour.
  if (p->hasTitle) {
    int sw = COVER_SCREEN_W * COVER_H / COVER_SCREEN_H; // 1350 wide at the cover's height
    uint32_t small[60 * 40];
    resize(p->title, COVER_SCREEN_W, COVER_SCREEN_H, small, 60, 40); // blurred cheaply: small, then large
    blur(small, 60, 40, 1);
    uint32_t *wide = malloc((size_t)sw * COVER_H * sizeof *wide);
    if (wide) {
      resize(small, 60, 40, wide, sw, COVER_H);
      for (int y = 0; y < COVER_H; y++)
        memcpy(out + y * COVER_W, wide + (size_t)y * sw + (sw - COVER_W) / 2, COVER_W * sizeof *out);
      free(wide);
    }
  } else {
    for (int i = 0; i < COVER_W * COVER_H; i++)
      out[i] = tint;
  }
  for (int y = 0; y < COVER_H; y++) {
    double t = (double)y / COVER_H, dark = 0.72 - 0.5 * (t > 0.45 ? (t - 0.45) / 0.55 : 0);
    for (int x = 0; x < COVER_W; x++) {
      uint32_t *d = &out[y * COVER_W + x];
      double vx = (x - COVER_W / 2.0) / (COVER_W / 2.0), vig = 1 - 0.35 * vx * vx;
      double k = dark * vig;
      // a wash of the Pokemon's colour over it, so every cover sits in its own light
      *d = ARGB(0xFF, clamp255((R(*d) * 0.7 + R(tint) * 0.3) * k), clamp255((G(*d) * 0.7 + G(tint) * 0.3) * k),
                clamp255((B(*d) * 0.7 + B(tint) * 0.3) * k));
    }
  }
  // Light: a glow behind the Pokemon and rays from it.
  const double cx = COVER_W / 2.0, cy = 540;
  for (int y = 0; y < COVER_H; y++)
    for (int x = 0; x < COVER_W; x++) {
      double dx = x - cx, dy = y - cy, d = sqrt(dx * dx + dy * dy), ang = atan2(dy, dx);
      double glow = exp(-(d * d) / (2 * 190.0 * 190.0)) * 0.55;
      double ray = pow(fabs(cos(ang * 7)), 24) * 0.16 * exp(-d / 520.0) * (d > 60);
      double a = glow + ray;
      uint32_t *o = &out[y * COVER_W + x];
      int lr = (R(tint) + 255) / 2, lg = (G(tint) + 255) / 2, lb = (B(tint) + 255) / 2;
      *o = ARGB(0xFF, clamp255(R(*o) + (lr - (int)R(*o)) * a), clamp255(G(*o) + (lg - (int)G(*o)) * a),
                clamp255(B(*o) + (lb - (int)B(*o)) * a));
    }
  // Sparkles: soft points of light, the same for every cover.
  uint32_t seed = 0xC0FFEEu;
  for (int i = 0; i < 70; i++) {
    double sx = lcg(&seed) % COVER_W, sy = 180 + lcg(&seed) % 560, sr = 1.2 + (lcg(&seed) % 100) / 30.0;
    double sa = 0.35 + (lcg(&seed) % 100) / 160.0;
    for (int y = (int)(sy - sr * 3); y <= sy + sr * 3; y++)
      for (int x = (int)(sx - sr * 3); x <= sx + sr * 3; x++) {
        if (x < 0 || y < 0 || x >= COVER_W || y >= COVER_H)
          continue;
        double d2 = (x - sx) * (x - sx) + (y - sy) * (y - sy), a = sa * exp(-d2 / (2 * sr * sr));
        uint32_t *o = &out[y * COVER_W + x];
        *o = ARGB(0xFF, clamp255(R(*o) + (255 - (int)R(*o)) * a), clamp255(G(*o) + (255 - (int)G(*o)) * a),
                  clamp255(B(*o) + (255 - (int)B(*o)) * a));
      }
  }
  // The Pokemon, large in the middle.
  if (mon) {
    int mx = (COVER_W - monW) / 2 + 20, my = 300 + (540 - monH) / 2;
    shadow(out, mon, monW, monH, mx + 14, my + 18, 10, 0.55);
    over(out, mon, monW, monH, mx, my, 1);
    free(mon);
  }
  // The player, at the foot on the left.
  if (p->hasPlayer) {
    const int pw = 300;
    uint32_t *pl = smooth(p->player, COVER_PIC, COVER_PIC, 5, pw, pw);
    if (pl) {
      int px = -10, py = COVER_H - pw - 6;
      shadow(out, pl, pw, pw, px + 8, py + 10, 6, 0.6);
      over(out, pl, pw, pw, px, py, 1);
      free(pl);
    }
  }
  // The logo, cut from the title screen with soft edges (the scene behind it is the same screen, blurred).
  int lx, ly, lw, lh;
  if (p->hasTitle && cover_gen_logo_box(p->title, &lx, &ly, &lw, &lh)) {
    uint32_t *cut = malloc((size_t)lw * lh * sizeof *cut);
    if (cut) {
      for (int y = 0; y < lh; y++)
        memcpy(cut + y * lw, p->title + (ly + y) * COVER_SCREEN_W + lx, lw * sizeof *cut);
      double k = 520.0 / lw;
      if (lh * k > 280)
        k = 280.0 / lh;
      int dw = (int)(lw * k), dh = (int)(lh * k);
      uint32_t *logo = smooth(cut, lw, lh, 4, dw, dh);
      if (logo) {
        int feather = 18;
        for (int y = 0; y < dh; y++)
          for (int x = 0; x < dw; x++) {
            int e = x < dw - 1 - x ? x : dw - 1 - x, f = y < dh - 1 - y ? y : dh - 1 - y;
            e = e < f ? e : f;
            double a = e >= feather ? 1 : (double)e / feather;
            uint32_t *q = &logo[y * dw + x];
            *q = ARGB(clamp255(A(*q) * a * a), R(*q), G(*q), B(*q));
          }
        over(out, logo, dw, dh, (COVER_W - dw) / 2, 22, 1);
        free(logo);
      }
      free(cut);
    }
  }
}

/* ---- PNG ---- */

static void be32(unsigned char *p, unsigned long v) {
  p[0] = (unsigned char)(v >> 24), p[1] = (unsigned char)(v >> 16), p[2] = (unsigned char)(v >> 8);
  p[3] = (unsigned char)v;
}
static unsigned char *chunk(unsigned char *p, const char *type, const unsigned char *data, unsigned long len) {
  be32(p, len);
  memcpy(p + 4, type, 4);
  if (len)
    memcpy(p + 8, data, len);
  be32(p + 8 + len, crc32(0, p + 4, (unsigned)(len + 4)));
  return p + 12 + len;
}

unsigned char *cover_gen_png(const uint32_t *px, int w, int h, size_t *len) {
  size_t stride = (size_t)w * 3 + 1, raw = stride * h;
  unsigned char *rows = malloc(raw), *png = NULL;
  uLongf zlen = compressBound((uLong)raw);
  unsigned char *z = malloc(zlen);
  if (!rows || !z)
    goto done;
  for (int y = 0; y < h; y++) {
    unsigned char *r = rows + stride * y;
    r[0] = 1; // Sub: each byte less the one to its left (smooth pictures pack far smaller)
    for (int x = 0; x < w; x++) {
      uint32_t p = px[(size_t)y * w + x], q = x ? px[(size_t)y * w + x - 1] : 0;
      r[1 + x * 3] = (unsigned char)(R(p) - (x ? R(q) : 0));
      r[2 + x * 3] = (unsigned char)(G(p) - (x ? G(q) : 0));
      r[3 + x * 3] = (unsigned char)(B(p) - (x ? B(q) : 0));
    }
  }
  if (compress2(z, &zlen, rows, (uLong)raw, 9) != Z_OK)
    goto done;
  png = malloc(8 + 25 + 12 + zlen + 12);
  if (!png)
    goto done;
  memcpy(png, "\x89PNG\r\n\x1a\n", 8);
  unsigned char ihdr[13] = {0};
  be32(ihdr, (unsigned long)w), be32(ihdr + 4, (unsigned long)h);
  ihdr[8] = 8, ihdr[9] = 2; // 8 bits, RGB
  unsigned char *q = chunk(png + 8, "IHDR", ihdr, 13);
  q = chunk(q, "IDAT", z, zlen);
  q = chunk(q, "IEND", NULL, 0);
  *len = (size_t)(q - png);
done:
  free(rows);
  free(z);
  return png;
}

/* ---- All of it ---- */

#define ARTWORK_URL "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/other/official-artwork/%d.png"

/* The Pokemon's official artwork as 0xAARRGGBB (malloc'd), from CACHE_DIR or the web (then kept there). */
static uint32_t *artwork(int national, const char *cacheDir, int *w, int *h) {
  char path[1200], url[256];
  snprintf(path, sizeof path, "%s/%d.png", cacheDir, national);
  int n;
  unsigned char *px = stbi_load(path, w, h, &n, 4);
  if (!px) {
    snprintf(url, sizeof url, ARTWORK_URL, national);
    size_t len = 0;
    char *data = http_get(url, NULL, 4 << 20, &len);
    if (data) {
      px = stbi_load_from_memory((const unsigned char *)data, (int)len, w, h, &n, 4);
      if (px) {
        pocket_mkdir(cacheDir);
        FILE *f = fopen(path, "wb");
        if (f) {
          fwrite(data, 1, len, f);
          fclose(f);
        }
      }
      free(data);
    }
  }
  if (!px)
    return NULL;
  uint32_t *out = malloc((size_t)*w * *h * sizeof *out);
  if (out)
    for (size_t i = 0; i < (size_t)*w * *h; i++)
      out[i] = ARGB(px[i * 4 + 3], px[i * 4], px[i * 4 + 1], px[i * 4 + 2]);
  stbi_image_free(px);
  return out;
}

/* The whole ROM (32 MB at most), malloc'd. */
static uint8_t *read_rom(const char *path, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  uint8_t *data = malloc(32u << 20);
  *len = data ? fread(data, 1, 32u << 20, f) : 0;
  fclose(f);
  return data;
}

unsigned char *cover_gen_make(const char *romPath, const char *cacheDir, size_t *len) {
  struct cover_parts *p = calloc(1, sizeof *p);
  if (!p)
    return NULL;
  size_t romLen = 0;
  uint8_t *rom = read_rom(romPath, &romLen);
  unsigned char *png = NULL;
  if (rom && romLen >= 0x200 && rom[0xB2] == 0x96) { // a GBA cart's header (its fixed byte), not an archive
    p->hasTitle = cover_gen_title(romPath, p->title);
    p->hasPlayer = cover_gen_player(rom, romLen, p->player);
    int national = cover_gen_mascot(rom, romLen), w = 0, h = 0;
    uint32_t *art = national ? artwork(national, cacheDir, &w, &h) : NULL;
    p->art = art, p->artW = w, p->artH = h;
    if (art && (p->hasTitle || p->hasPlayer)) { // the game's own part and the Pokemon both (offline: none yet)
      uint32_t *px = malloc((size_t)COVER_W * COVER_H * sizeof *px);
      if (px) {
        cover_gen_compose(p, px);
        png = cover_gen_png(px, COVER_W, COVER_H, len);
        free(px);
      }
    }
    free(art);
  }
  free(rom);
  free(p);
  return png;
}

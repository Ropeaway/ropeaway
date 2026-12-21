/* GPL-3.0, see ../NOTICE. The UI kit (ui_kit.h): the looks, text from the built-in fonts, smooth rounded shapes. */
#include "ui_kit.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_theme.h"
#include "pd_font.h" // the menus' Japanese and Korean letters (pd_font_cjk), which the looks' fonts lack
// Its own static copy of stb_truetype, as my_fonts.c has (only the built-in fonts go through this one).
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb/stb_truetype.h"
#pragma GCC diagnostic pop
#include "ui_fonts.h"                        // made by CMakeLists.txt from fonts/*.ttf

/* ---------- looks ---------- */

bool uk_look_is_new(int t) { return t == APP_THEME_STICKER || t == APP_THEME_HANDHELD || t == APP_THEME_NIGHT; }

void uk_look_for(int theme, bool dark, struct uk_look *o) {
  memset(o, 0, sizeof *o);
  o->theme = theme;
  if (theme == APP_THEME_HANDHELD) {
    // A purple shell, LCD green panels with dark green ink, square-ish corners, a shade inside the buttons.
    o->page = 0x6A6399, o->pageLow = 0x5C5589;
    o->bar = 0x1B2A22, o->onBar = 0xCFE8B0;
    o->panel = 0xCFE8B0;
    o->card = 0xCFE8B0, o->ink = 0x1F3A1C, o->edge = 0x1B2A22;
    o->accent = 0xD8392F, o->onAccent = 0xFFFFFF;
    o->sel = 0x1F3A1C, o->onSel = 0xCFE8B0;
    o->muted = 0x4D6B45, o->shadow = 0x1B2A22;
    o->edgeW = 0.18f, o->radius = 0.35f, o->insetShade = 0.22f;
    o->face = UK_FACE_PIXELIFY;
    o->lcdArt = true;
  } else if (theme == APP_THEME_NIGHT) {
    // Dim, warm, flat: hairline edges, no shadows, an amber focus, art a little darker. Made for a dark room.
    o->page = 0x13110E, o->pageLow = 0x100E0B;
    o->bar = 0x13110E, o->onBar = 0xD6C9B0;
    o->card = 0x1E1A15, o->ink = 0xD6C9B0, o->edge = 0x342C23;
    o->accent = 0xB89462, o->onAccent = 0x13110E;
    o->sel = 0xB89462, o->onSel = 0x13110E;
    o->muted = 0x8F826D, o->shadow = 0x000000;
    o->edgeW = 0.07f, o->radius = 0.9f;
    o->face = UK_FACE_OUTFIT;
    o->barEdge = true, o->dimArt = true;
  } else {
    // STICKER: sage ground, cream cards, thick ink outlines, hard shadows, cap red. DARK MODE: a dark board.
    o->page = dark ? 0x22302A : 0xD6E7CF, o->pageLow = dark ? 0x1B2621 : 0xC9DDC0;
    o->bar = 0x8A83B8, o->onBar = 0xFFFFFF;
    o->card = 0xFFFAF0, o->ink = 0x1B2A22, o->edge = 0x1B2A22;
    o->accent = 0xD8392F, o->onAccent = 0xFFFFFF;
    o->sel = 0xCFE8B0, o->onSel = 0x1B2A22;
    o->muted = dark ? 0xA9B8AE : 0x5D6B62, o->shadow = dark ? 0x0B100D : 0x1B2A22;
    o->edgeW = 0.14f, o->radius = 1.0f, o->shadowX = o->shadowY = 0.22f;
    o->face = UK_FACE_FREDOKA;
    o->barEdge = true;
  }
}

static int scalePct = 100; // MENU SCALE

void uk_set_scale(int percent) { scalePct = percent < 90 ? 90 : percent > 150 ? 150 : percent; }
int uk_scale(void) { return scalePct; }

float uk_em(int ow, int oh) {
  float a = ow / 50.0f, b = oh / 31.0f, e = a < b ? a : b; // the mockups' proportions
  e = e * scalePct / 100;
  return e < 10 ? 10 : e;
}

/* ---------- fonts ---------- */

#define ATLASES 24
static const int EXTRA[] = {0x2026, 0x2018, 0x2019, 0x201C, 0x201D, 0x2013, 0x2014, 0x2022, 0x2190, 0x2191,
                            0x2192, 0x2193, 0x00D7};
#define EXTRAS (int)(sizeof EXTRA / sizeof EXTRA[0])
#define GLYPHS (95 + 96 + EXTRAS)

struct atlas {
  int face, bold, px; // px 0 = unused
  SDL_Texture *tex;
  int size;
  float ascent;
  stbtt_packedchar ch[GLYPHS];
  unsigned use;
};

struct ukit {
  SDL_Renderer *r;
  stbtt_fontinfo info[UK_FACES][2];
  bool ok[UK_FACES][2];
  struct atlas at[ATLASES];
  unsigned clock;
  SDL_Texture *cjk; // pd_font_cjk's letters, 16 px cells CJK_COLS a row, made at first use
};
#define CJK_COLS 32

static const unsigned char *font_bytes(int face, int bold) {
  switch (face) {
  case UK_FACE_PIXELIFY:
    return bold ? UI_FONT_PIXELIFY_SEMIBOLD : UI_FONT_PIXELIFY_REGULAR;
  case UK_FACE_OUTFIT:
    return bold ? UI_FONT_OUTFIT_SEMIBOLD : UI_FONT_OUTFIT_REGULAR;
  default:
    return bold ? UI_FONT_FREDOKA_SEMIBOLD : UI_FONT_FREDOKA_REGULAR;
  }
}

const unsigned char *uk_face_ttf(int face, bool bold, size_t *size) {
  switch (face) {
  case UK_FACE_PIXELIFY:
    *size = bold ? sizeof UI_FONT_PIXELIFY_SEMIBOLD : sizeof UI_FONT_PIXELIFY_REGULAR;
    break;
  case UK_FACE_OUTFIT:
    *size = bold ? sizeof UI_FONT_OUTFIT_SEMIBOLD : sizeof UI_FONT_OUTFIT_REGULAR;
    break;
  default:
    face = UK_FACE_FREDOKA;
    *size = bold ? sizeof UI_FONT_FREDOKA_SEMIBOLD : sizeof UI_FONT_FREDOKA_REGULAR;
  }
  return font_bytes(face, bold);
}

struct ukit *uk_open(SDL_Renderer *r) {
  struct ukit *u = calloc(1, sizeof *u);
  if (!u)
    return NULL;
  u->r = r;
  for (int f = 0; f < UK_FACES; f++)
    for (int b = 0; b < 2; b++) {
      const unsigned char *d = font_bytes(f, b);
      u->ok[f][b] = stbtt_InitFont(&u->info[f][b], d, stbtt_GetFontOffsetForIndex(d, 0)) != 0;
    }
  return u;
}

void uk_close(struct ukit *u) {
  if (!u)
    return;
  for (int i = 0; i < ATLASES; i++)
    if (u->at[i].tex)
      SDL_DestroyTexture(u->at[i].tex);
  if (u->cjk)
    SDL_DestroyTexture(u->cjk);
  free(u);
}

SDL_Renderer *uk_renderer(struct ukit *u) { return u->r; }

static int glyph_index(int cp) {
  if (cp >= 32 && cp < 127)
    return cp - 32;
  if (cp >= 160 && cp < 256)
    return 95 + cp - 160;
  for (int i = 0; i < EXTRAS; i++)
    if (EXTRA[i] == cp)
      return 95 + 96 + i;
  return -1;
}

/* A Japanese or Korean letter of the menus' translations: its place in pd_font_cjk, -1 none. The looks' fonts have no
 * such letters, so these are drawn from the pixel font's own, scaled to the text's size (a 16 px cell at size 16). */
static int cjk_index(int cp) {
  if (cp < 0x3000)
    return -1;
  int lo = 0, hi = pd_font_cjk_count - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if ((int)pd_font_cjk[mid].codepoint == cp)
      return mid;
    if ((int)pd_font_cjk[mid].codepoint < cp)
      lo = mid + 1;
    else
      hi = mid - 1;
  }
  return -1;
}
static SDL_Texture *cjk_texture(struct ukit *u) {
  if (u->cjk || pd_font_cjk_count <= 0)
    return u->cjk;
  int w = CJK_COLS * 16, h = (pd_font_cjk_count + CJK_COLS - 1) / CJK_COLS * PD_FONT_HEIGHT;
  uint32_t *px = calloc((size_t)w * h, 4);
  if (!px)
    return NULL;
  for (int i = 0; i < pd_font_cjk_count; i++) {
    int ox = i % CJK_COLS * 16, oy = i / CJK_COLS * PD_FONT_HEIGHT;
    for (int row = 0; row < PD_FONT_HEIGHT; row++)
      for (int col = 0; col < 16; col++)
        if (pd_font_cjk[i].rows[row] >> col & 1)
          px[(oy + row) * w + ox + col] = 0xFFFFFFFFu;
  }
  u->cjk = SDL_CreateTexture(u->r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
  if (u->cjk) {
    SDL_UpdateTexture(u->cjk, NULL, px, w * 4);
    SDL_SetTextureBlendMode(u->cjk, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(u->cjk, SDL_ScaleModeNearest);
  }
  free(px);
  return u->cjk;
}

static struct atlas *atlas_for(struct ukit *u, int face, bool bold, float pxf) {
  int px = (int)lroundf(pxf);
  if (px < 6)
    px = 6;
  if (px > 160)
    px = 160;
  if (face < 0 || face >= UK_FACES)
    face = UK_FACE_FREDOKA;
  int b = bold ? 1 : 0;
  if (!u->ok[face][b])
    return NULL;
  u->clock++;
  struct atlas *old = &u->at[0];
  for (int i = 0; i < ATLASES; i++) {
    struct atlas *a = &u->at[i];
    if (a->px == px && a->face == face && a->bold == b) {
      a->use = u->clock;
      return a;
    }
    if (a->use < old->use)
      old = a;
  }
  // Make it: every glyph of the ranges packed into one alpha bitmap, turned into a white texture with that alpha.
  struct atlas *a = old;
  if (a->tex)
    SDL_DestroyTexture(a->tex);
  memset(a, 0, sizeof *a);
  bool pixel = face == UK_FACE_PIXELIFY;
  int size = px <= 28 ? 512 : px <= 64 ? 1024 : 2048;
  unsigned char *alpha = calloc((size_t)size * size, 1);
  if (!alpha)
    return NULL;
  stbtt_pack_context pc;
  if (!stbtt_PackBegin(&pc, alpha, size, size, 0, 1, NULL)) {
    free(alpha);
    return NULL;
  }
  stbtt_PackSetOversampling(&pc, 1, 1); // whole pixels: letters placed on them stay evenly spaced
  static int codes[EXTRAS];
  memcpy(codes, EXTRA, sizeof codes);
  stbtt_pack_range rg[3] = {
      {(float)px, 32, NULL, 95, a->ch, 0, 0},
      {(float)px, 160, NULL, 96, a->ch + 95, 0, 0},
      {(float)px, 0, codes, EXTRAS, a->ch + 95 + 96, 0, 0},
  };
  const unsigned char *data = font_bytes(face, b);
  stbtt_PackFontRanges(&pc, data, 0, rg, 3);
  stbtt_PackEnd(&pc);
  uint32_t *rgba = malloc((size_t)size * size * 4);
  if (!rgba) {
    free(alpha);
    return NULL;
  }
  for (int i = 0; i < size * size; i++)
    rgba[i] = (uint32_t)alpha[i] << 24 | 0xFFFFFF;
  free(alpha);
  a->tex = SDL_CreateTexture(u->r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, size, size);
  if (a->tex) {
    SDL_UpdateTexture(a->tex, NULL, rgba, size * 4);
    SDL_SetTextureBlendMode(a->tex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(a->tex, pixel ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
  }
  free(rgba);
  if (!a->tex)
    return NULL;
  int asc, desc, gap;
  stbtt_GetFontVMetrics(&u->info[face][b], &asc, &desc, &gap);
  float scale = stbtt_ScaleForPixelHeight(&u->info[face][b], (float)px);
  a->ascent = asc * scale;
  a->face = face, a->bold = b, a->px = px, a->size = size, a->use = u->clock;
  return a;
}

static int utf8_next(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  int cp = *p, n = 0;
  if (cp < 0x80)
    n = 0;
  else if ((cp & 0xE0) == 0xC0)
    cp &= 0x1F, n = 1;
  else if ((cp & 0xF0) == 0xE0)
    cp &= 0x0F, n = 2;
  else if ((cp & 0xF8) == 0xF0)
    cp &= 0x07, n = 3;
  else {
    (*s)++;
    return '?';
  }
  p++;
  for (int i = 0; i < n; i++, p++) {
    if ((*p & 0xC0) != 0x80) {
      *s = (const char *)p;
      return '?';
    }
    cp = cp << 6 | (*p & 0x3F);
  }
  *s = (const char *)p;
  return cp;
}

static float advance(struct atlas *a, int cp, float k) {
  int g = glyph_index(cp);
  if (g < 0) {
    int j = cjk_index(cp);
    // A whole number of screen pixels a font pixel where it can be: the letters stay crisp.
    return j < 0 ? 0 : pd_font_cjk[j].advance * fmaxf(1, roundf(a->px * k / PD_FONT_HEIGHT));
  }
  return a->ch[g].xadvance * k;
}

static float measure(struct atlas *a, float k, const char *s, const char *end) {
  float w = 0;
  while (*s && (!end || s < end))
    w += advance(a, utf8_next(&s), k);
  return w;
}

float uk_text_width(struct ukit *u, int face, bool bold, float px, const char *s) {
  px = roundf(px); // the atlases are per whole pixel size
  struct atlas *a = atlas_for(u, face, bold, px);
  return a ? measure(a, px / a->px, s, NULL) : 0;
}

struct run {
  SDL_Vertex v[4 * 96];
  int idx[6 * 96], n;
};

static void run_flush(struct ukit *u, struct atlas *a, struct run *q) {
  if (q->n)
    SDL_RenderGeometry(u->r, a->tex, q->v, q->n * 4, q->idx, q->n * 6);
  q->n = 0;
}

static void glyph(struct ukit *u, struct atlas *a, struct run *q, float k, float *pen, float base, SDL_Color c, int cp) {
  int g = glyph_index(cp);
  if (g < 0) {
    int j = cjk_index(cp);
    SDL_Texture *t = j < 0 ? NULL : cjk_texture(u);
    if (!t)
      return;
    run_flush(u, a, q); // the letters before it first, from the atlas
    float sc = fmaxf(1, roundf(a->px * k / PD_FONT_HEIGHT));
    SDL_Rect src = {j % CJK_COLS * 16, j / CJK_COLS * PD_FONT_HEIGHT, 16, PD_FONT_HEIGHT};
    SDL_FRect at = {roundf(*pen), roundf(base - 13 * sc), 16 * sc, PD_FONT_HEIGHT * sc}; // the cell's baseline: row 13
    SDL_SetTextureColorMod(t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t, c.a);
    SDL_RenderCopyF(u->r, t, &src, &at);
    *pen += pd_font_cjk[j].advance * sc;
    return;
  }
  bool pixel = a->face == UK_FACE_PIXELIFY;
  stbtt_packedchar *pc = &a->ch[g];
  float x0 = *pen + pc->xoff * k, y0 = base + pc->yoff * k, x1 = *pen + pc->xoff2 * k, y1 = base + pc->yoff2 * k;
  // On whole pixels (the atlas holds them so): a letter between two would blur, and spacing would wobble.
  float gw = (pc->x1 - pc->x0) * k, gh = (pc->y1 - pc->y0) * k;
  // Whole pixels at both ends too: SDL's software renderer drops some textured shapes with fractional sizes.
  x0 = roundf(x0), y0 = roundf(y0), x1 = roundf(x0 + gw), y1 = roundf(y0 + gh);
  (void)pixel;
  float sz = (float)a->size;
  float s0 = pc->x0 / sz, t0 = pc->y0 / sz, s1 = pc->x1 / sz, t1 = pc->y1 / sz;
  if (pc->x1 > pc->x0) {
    SDL_Vertex *v = q->v + q->n * 4;
    v[0] = (SDL_Vertex){{x0, y0}, c, {s0, t0}};
    v[1] = (SDL_Vertex){{x1, y0}, c, {s1, t0}};
    v[2] = (SDL_Vertex){{x1, y1}, c, {s1, t1}};
    v[3] = (SDL_Vertex){{x0, y1}, c, {s0, t1}};
    int *i = q->idx + q->n * 6, o = q->n * 4;
    i[0] = o, i[1] = o + 1, i[2] = o + 2, i[3] = o, i[4] = o + 2, i[5] = o + 3;
    if (++q->n == 96)
      run_flush(u, a, q);
  }
  *pen += pc->xadvance * k;
}

static bool has_ellipsis(struct atlas *a) {
  int g = glyph_index(0x2026);
  return g >= 0 && a->ch[g].xadvance > 0;
}

static float draw_run(struct ukit *u, struct atlas *a, float k, float x, float y, uint32_t rgb, uint8_t al,
                      const char *s, const char *end, bool ell) {
  static struct run q;
  q.n = 0;
  float pen = x, base = y + a->ascent * k;
  base = roundf(base);
  SDL_Color c = {(Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, al};
  while (*s && (!end || s < end))
    glyph(u, a, &q, k, &pen, base, c, utf8_next(&s));
  if (ell) {
    if (has_ellipsis(a))
      glyph(u, a, &q, k, &pen, base, c, 0x2026);
    else
      for (int i = 0; i < 3; i++)
        glyph(u, a, &q, k, &pen, base, c, '.');
  }
  run_flush(u, a, &q);
  return pen - x;
}

float uk_text_alpha(struct ukit *u, int face, bool bold, float px, float x, float y, uint32_t rgb, uint8_t al,
                    const char *s, float maxw) {
  px = roundf(px); // the atlases are per whole pixel size
  struct atlas *a = atlas_for(u, face, bold, px);
  if (!a || !s)
    return 0;
  float k = px / a->px;
  float w = measure(a, k, s, NULL);
  if (maxw > 0 && w > maxw) {
    float ew = has_ellipsis(a) ? advance(a, 0x2026, k) : 3 * advance(a, '.', k);
    const char *p = s, *fit = s;
    float acc = 0;
    while (*p) {
      const char *q = p;
      float ad = advance(a, utf8_next(&q), k);
      if (acc + ad + ew > maxw)
        break;
      acc += ad;
      p = q;
      fit = p;
    }
    while (fit > s && fit[-1] == ' ')
      fit--;
    return draw_run(u, a, k, x, y, rgb, al, s, fit, true);
  }
  return draw_run(u, a, k, x, y, rgb, al, s, NULL, false);
}

float uk_text(struct ukit *u, int face, bool bold, float px, float x, float y, uint32_t rgb, const char *s, float maxw) {
  return uk_text_alpha(u, face, bold, px, x, y, rgb, 255, s, maxw);
}

int uk_text_wrap(struct ukit *u, int face, bool bold, float px, float x, float y, float w, float lineh, int maxLines,
                 uint32_t rgb, const char *s) {
  px = roundf(px); // the atlases are per whole pixel size
  struct atlas *a = atlas_for(u, face, bold, px);
  if (!a || !s)
    return 0;
  float k = px / a->px;
  int lines = 0;
  while (*s && lines < maxLines) {
    while (*s == ' ')
      s++;
    // The most whole words that fit.
    const char *end = s, *p = s;
    while (*p) {
      const char *q = p;
      while (*q == ' ')
        q++;
      while (*q && *q != ' ')
        q++;
      if (measure(a, k, s, q) > w && end != s)
        break;
      end = q;
      p = q;
      if (measure(a, k, s, end) > w)
        break;
    }
    bool last = lines == maxLines - 1;
    if (last && *end) { // more left: the rest on this line, cut
      char buf[1024];
      snprintf(buf, sizeof buf, "%s", s);
      uk_text(u, face, bold, px, x, y + lines * lineh, rgb, buf, w);
      return lines + 1;
    }
    draw_run(u, a, k, x, y + lines * lineh, rgb, 255, s, end, false);
    lines++;
    s = end;
  }
  return lines;
}

/* ---------- shapes ---------- */

static SDL_Color col(uint32_t rgb, uint8_t a) { return (SDL_Color){(Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, a}; }

/* The outline of a rounded rectangle: N points with their outward normals. */
static int outline(float x, float y, float w, float h, float rad, SDL_FPoint *p, SDL_FPoint *nrm, int max) {
  if (rad > w / 2)
    rad = w / 2;
  if (rad > h / 2)
    rad = h / 2;
  if (rad < 0)
    rad = 0;
  int seg = (int)(rad / 2) + 2;
  if (seg > 14)
    seg = 14;
  if (rad < 0.5f)
    seg = 1;
  const float cx[4] = {x + w - rad, x + w - rad, x + rad, x + rad}, cy[4] = {y + rad, y + h - rad, y + h - rad, y + rad};
  int n = 0;
  for (int c = 0; c < 4; c++) {
    float a0 = (float)(-M_PI / 2 + c * M_PI / 2); // top right first, clockwise on screen
    for (int i = 0; i <= seg && n < max; i++) {
      float t = seg == 1 && rad < 0.5f ? 0.5f : (float)i / seg;
      float an = a0 + t * (float)(M_PI / 2);
      nrm[n] = (SDL_FPoint){cosf(an), sinf(an)};
      p[n] = (SDL_FPoint){cx[c] + rad * nrm[n].x, cy[c] + rad * nrm[n].y};
      if (rad < 0.5f) {
        p[n] = (SDL_FPoint){c == 0 || c == 1 ? x + w : x, c == 1 || c == 2 ? y + h : y};
        n++;
        break;
      }
      n++;
    }
  }
  return n;
}

void uk_rrect(SDL_Renderer *r, float x, float y, float w, float h, float rad, uint32_t rgb, uint8_t a) {
  if (w <= 0 || h <= 0 || !a)
    return;
  SDL_FPoint p[64], nr[64];
  int n = outline(x + 0.5f, y + 0.5f, w - 1, h - 1, rad - 0.5f, p, nr, 64);
  SDL_Vertex v[1 + 64 * 2];
  int idx[64 * 9], k = 0;
  SDL_Color in = col(rgb, a), out = col(rgb, 0);
  v[0] = (SDL_Vertex){{x + w / 2, y + h / 2}, in, {0, 0}};
  for (int i = 0; i < n; i++) {
    v[1 + i] = (SDL_Vertex){p[i], in, {0, 0}};
    v[1 + n + i] = (SDL_Vertex){{p[i].x + nr[i].x, p[i].y + nr[i].y}, out, {0, 0}};
  }
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    idx[k++] = 0, idx[k++] = 1 + i, idx[k++] = 1 + j;
    idx[k++] = 1 + i, idx[k++] = 1 + n + i, idx[k++] = 1 + n + j;
    idx[k++] = 1 + i, idx[k++] = 1 + n + j, idx[k++] = 1 + j;
  }
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  SDL_RenderGeometry(r, NULL, v, 1 + 2 * n, idx, k);
}

void uk_card(SDL_Renderer *r, const struct uk_look *l, float em, float x, float y, float w, float h, float rad,
             uint32_t fill, bool shadow) {
  float ew = l->edgeW * em;
  if (ew < 1)
    ew = 1;
  if (shadow && (l->shadowX || l->shadowY))
    uk_rrect(r, x + l->shadowX * em, y + l->shadowY * em, w, h, rad, l->shadow, 255);
  uk_rrect(r, x, y, w, h, rad, l->edge, 255);
  uk_rrect(r, x + ew, y + ew, w - 2 * ew, h - 2 * ew, rad - ew, fill, 255);
  if (shadow && l->insetShade > 0) // HANDHELD's pressed-in key: a darker strip along the bottom inside
    uk_rrect(r, x + ew, y + h - ew - l->insetShade * em, w - 2 * ew, l->insetShade * em, rad - ew > 0 ? 1 : 0, 0x000000,
             46);
}

void uk_image(SDL_Renderer *r, SDL_Texture *t, float x, float y, float w, float h, float rad, uint8_t light,
              uint32_t tint) {
  // Whole pixels: SDL's software renderer drops a textured fan with a fractional size.
  x = roundf(x), y = roundf(y), w = roundf(w), h = roundf(h);
  if (!t || w <= 0 || h <= 0)
    return;
  int tw, th;
  if (SDL_QueryTexture(t, NULL, NULL, &tw, &th) || tw <= 0 || th <= 0)
    return;
  // Crop to fill: the part of the picture with the box's shape, from the middle.
  float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
  float box = w / h, pic = (float)tw / th;
  if (pic > box)
    u0 = (1 - box / pic) / 2, u1 = 1 - u0;
  else
    v0 = (1 - pic / box) / 2, v1 = 1 - v0;
  SDL_FPoint p[64], nr[64];
  int n = outline(x, y, w, h, rad, p, nr, 64);
  SDL_Vertex v[1 + 64];
  int idx[64 * 3], k = 0;
  uint32_t m = tint ? tint : 0xFFFFFF;
  SDL_Color c = {(Uint8)((m >> 16 & 255) * light / 255), (Uint8)((m >> 8 & 255) * light / 255),
                 (Uint8)((m & 255) * light / 255), 255};
  v[0] = (SDL_Vertex){{x + w / 2, y + h / 2}, c, {(u0 + u1) / 2, (v0 + v1) / 2}};
  for (int i = 0; i < n; i++)
    v[1 + i] = (SDL_Vertex){p[i], c, {u0 + (p[i].x - x) / w * (u1 - u0), v0 + (p[i].y - y) / h * (v1 - v0)}};
  for (int i = 0; i < n; i++)
    idx[k++] = 0, idx[k++] = 1 + i, idx[k++] = 1 + (i + 1) % n;
  SDL_RenderGeometry(r, t, v, 1 + n, idx, k);
}

void uk_rope(SDL_Renderer *r, const struct uk_look *l, float x, float y, float w, float h, float frac) {
  if (frac < 0)
    frac = 0;
  if (frac > 1)
    frac = 1;
  bool lcd = l->theme == APP_THEME_HANDHELD;
  float rad = lcd ? 0 : h / 2, b = h * 0.17f < 1 ? 1 : h * 0.17f;
  uk_rrect(r, x, y, w, h, rad, lcd ? 0x1B2A22 : 0x5C3B1A, 255);
  uk_rrect(r, x + b, y + b, w - 2 * b, h - 2 * b, rad - b, lcd ? 0xA9C98D : 0x3A3020, 255);
  float fw = (w - 2 * b) * frac;
  if (fw < 1)
    return;
  float ih = h - 2 * b;
  uint8_t dim = l->dimArt ? 205 : 255;
  if (lcd) { // HANDHELD: an LCD's dark segments with light gaps between them, so a full bar never reads as an empty one
    float seg = ih * 1.6f, gap = b < 2 ? 1 : b * 0.7f;
    for (float sx = 0; sx < fw - 0.5f; sx += seg)
      uk_rrect(r, x + b + sx + gap, y + b + gap, (sx + seg > fw ? fw - sx : seg) - 2 * gap, ih - 2 * gap, 0, 0x1F3A1C,
               255);
    return;
  }
  // The rope: light tan with darker twists slanting across it.
  uk_rrect(r, x + b, y + b, fw, ih, rad - b, 0xB8864A, dim);
  SDL_Rect clip = {(int)ceilf(x + b + ih / 2), (int)(y + b), (int)(fw - ih), (int)ceilf(ih) + 1};
  if (clip.w <= 0)
    return;
  SDL_Rect was;
  SDL_bool had = SDL_RenderIsClipEnabled(r);
  SDL_RenderGetClipRect(r, &was);
  SDL_RenderSetClipRect(r, &clip);
  float period = ih * 1.6f, slant = ih * 0.6f;
  SDL_Color c = col(0xE8CF98, dim);
  for (float sx = clip.x - slant - period; sx < clip.x + clip.w + period; sx += period) {
    SDL_Vertex v[4] = {{{sx + slant, y + b}, c, {0, 0}},
                       {{sx + slant + period * 0.55f, y + b}, c, {0, 0}},
                       {{sx + period * 0.55f, y + b + ih}, c, {0, 0}},
                       {{sx, y + b + ih}, c, {0, 0}}};
    int idx[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(r, NULL, v, 4, idx, 6);
  }
  if (had)
    SDL_RenderSetClipRect(r, &was);
  else
    SDL_RenderSetClipRect(r, NULL);
}

float uk_button(struct ukit *u, const struct uk_look *l, float em, float x, float y, float h, const char *label,
                uint32_t fill, uint32_t text, bool shadow, bool draw) {
  float px = h * 0.46f;
  float tw = uk_text_width(u, l->face, true, px, label);
  float w = tw + h * 1.1f;
  if (!draw)
    return w;
  float rad = l->theme == APP_THEME_HANDHELD ? 0.3f * em : h / 2;
  uk_card(u->r, l, em, x, y, w, h, rad, fill, shadow);
  uk_text(u, l->face, true, px, x + (w - tw) / 2, y + (h - px * 1.12f) / 2, text, label, 0);
  return w;
}

float uk_tag(struct ukit *u, const struct uk_look *l, float em, float x, float y, const char *label, uint32_t fill,
             uint32_t text) {
  float px = 0.66f * em, h = px * 1.45f;
  float tw = uk_text_width(u, l->face, true, px, label);
  float w = tw + px * 1.1f, ew = 0.1f * em < 1 ? 1 : 0.1f * em;
  float rad = l->theme == APP_THEME_HANDHELD ? 0.15f * em : h / 2;
  uk_rrect(u->r, x, y, w, h, rad, l->edge, 255);
  uk_rrect(u->r, x + ew, y + ew, w - 2 * ew, h - 2 * ew, rad - ew, fill, 255);
  uk_text(u, l->face, true, px, x + (w - tw) / 2, y + (h - px * 1.12f) / 2, text, label, 0);
  return w;
}

/* GPL-3.0, see ../NOTICE. The launch splash (launch_splash.h). */
#include "launch_splash.h"

#include <math.h>

#include "app_theme.h"
#include "../third_party/stb/stb_image.h"
#include "splash_logo.h" // SPLASH_LOGO_PNG: linux/splash-logo.png, made by CMake at configure time

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void splash_colors_for(int appTheme, bool dark, struct splash_colors *out) {
  const struct app_theme *t = app_theme_get(appTheme);
  out->page = t->pal[dark ? 1 : 0].page;
  out->pageLow = t->pal[dark ? 1 : 0].pageLow;
  if (t->id == APP_THEME_NIGHT) { // a dark room: no bright red, no white
    out->red = 0x9A4036;
    out->white = 0xBFB39C;
    out->outline = 0x0D0B09;
    out->logoLight = 200;
  } else {
    out->red = 0xD94B3D;
    out->white = 0xF6F1E6;
    out->outline = 0x1F1A17;
    out->logoLight = 255;
  }
}

static float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static float ease_out(float x) { return 1 - (1 - x) * (1 - x) * (1 - x); }

float splash_ring_at(Uint32 ms) {
  return ease_out(clamp01((float)((int)ms - SPLASH_RING_FROM) / (SPLASH_RING_TO - SPLASH_RING_FROM)));
}

void splash_logo_at(Uint32 ms, float *scale, float *alpha) {
  float p = clamp01((float)((int)ms - SPLASH_LOGO_FROM) / (SPLASH_LOGO_TO - SPLASH_LOGO_FROM));
  *alpha = clamp01(p * 2.5f);
  // 0.7 up past 1.05, then back to 1: a small pop
  *scale = p < 0.6f ? 0.7f + 0.35f * ease_out(p / 0.6f) : 1.05f - 0.05f * ease_out((p - 0.6f) / 0.4f);
}

static SDL_Color color_of(uint32_t rgb, Uint8 a) {
  return (SDL_Color){(Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, a};
}

int splash_arc(float cx, float cy, float r, float thick, float from, float to, uint32_t color, SDL_Vertex *out,
               int max) {
  if (to <= from || thick <= 0 || r <= 0)
    return 0;
  int steps = (int)ceilf((to - from) / (float)(M_PI / 90)); // a step every 2 degrees
  if (steps < 1)
    steps = 1;
  if (steps * 6 > max)
    steps = max / 6;
  SDL_Color col = color_of(color, 255);
  float in = r - thick / 2, outR = r + thick / 2;
  int n = 0;
  for (int i = 0; i < steps; i++) {
    float a0 = from + (to - from) * i / steps, a1 = from + (to - from) * (i + 1) / steps;
    SDL_FPoint p0 = {cx + cosf(a0) * in, cy + sinf(a0) * in}, p1 = {cx + cosf(a0) * outR, cy + sinf(a0) * outR};
    SDL_FPoint p2 = {cx + cosf(a1) * in, cy + sinf(a1) * in}, p3 = {cx + cosf(a1) * outR, cy + sinf(a1) * outR};
    SDL_FPoint tri[6] = {p0, p1, p3, p0, p3, p2};
    for (int k = 0; k < 6; k++)
      out[n++] = (SDL_Vertex){tri[k], col, {0, 0}};
  }
  return n;
}

SDL_Texture *splash_logo(SDL_Renderer *renderer) {
  int w, h, n;
  unsigned char *px = stbi_load_from_memory(SPLASH_LOGO_PNG, (int)sizeof SPLASH_LOGO_PNG, &w, &h, &n, 4);
  if (!px)
    return NULL;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(px, w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32);
  SDL_Texture *t = s ? SDL_CreateTextureFromSurface(renderer, s) : NULL;
  if (s)
    SDL_FreeSurface(s);
  stbi_image_free(px);
  if (t) {
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(t, SDL_ScaleModeBest);
  }
  return t;
}

void splash_draw(SDL_Renderer *renderer, SDL_Texture *logo, int ow, int oh, const struct splash_colors *c, Uint32 ms) {
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  // The page: a fade from its top colour to its bottom one.
  SDL_Color top = color_of(c->page, 255), low = color_of(c->pageLow, 255);
  SDL_Vertex page[6] = {{{0, 0}, top, {0, 0}},          {{(float)ow, 0}, top, {0, 0}},
                        {{(float)ow, (float)oh}, low, {0, 0}}, {{0, 0}, top, {0, 0}},
                        {{(float)ow, (float)oh}, low, {0, 0}}, {{0, (float)oh}, low, {0, 0}}};
  SDL_RenderGeometry(renderer, NULL, page, 6, NULL, 0);
  float side = (float)(ow < oh ? ow : oh);
  float cx = ow / 2.0f, cy = oh / 2.0f, r = side * 0.30f, thick = side * 0.035f, rim = side * 0.008f;
  // The ring: from the left, over the top (red), round the bottom (white); its dark rim under it.
  float sweep = (float)(2 * M_PI) * splash_ring_at(ms), from = (float)M_PI;
  static SDL_Vertex v[6 * 200];
  if (sweep > 0) {
    int n = splash_arc(cx, cy, r, thick + rim * 2, from, from + sweep, c->outline, v, 6 * 200);
    SDL_RenderGeometry(renderer, NULL, v, n, NULL, 0);
    float redTo = from + (sweep < (float)M_PI ? sweep : (float)M_PI);
    n = splash_arc(cx, cy, r, thick, from, redTo, c->red, v, 6 * 200);
    SDL_RenderGeometry(renderer, NULL, v, n, NULL, 0);
    if (sweep > (float)M_PI) {
      n = splash_arc(cx, cy, r, thick, (float)(2 * M_PI), from + sweep, c->white, v, 6 * 200);
      SDL_RenderGeometry(renderer, NULL, v, n, NULL, 0);
    }
  }
  // The logo, popping in over the ring's middle.
  float scale, alpha;
  splash_logo_at(ms, &scale, &alpha);
  if (logo && alpha > 0) {
    float size = r * 2 * 0.98f * scale;
    SDL_FRect dst = {cx - size / 2, cy - size / 2, size, size};
    SDL_SetTextureAlphaMod(logo, (Uint8)(alpha * 255));
    SDL_SetTextureColorMod(logo, c->logoLight, c->logoLight, c->logoLight);
    SDL_RenderCopyF(renderer, logo, NULL, &dst);
  }
}

/* GPL-3.0, see ../NOTICE. UNLIT SCREEN: see unlit.h. */
#include "unlit.h"

#include <math.h>
#include <stdlib.h>

/* ScreenShaders.kt's UNLIT, picked on Emerald's battle and FireRed's START menu. */
#define GAMMA 2.2f
static const float BACKING[3] = {0.82f, 0.84f, 0.77f};
#define SHADOW_X 0.6f
#define SHADOW_Y 0.8f
#define SHADOW_SOFT 0.4f
#define SHADOW_STRENGTH 0.6f

int unlit_scale(int dw, int gw) {
  int k = gw > 0 ? (dw + gw / 2) / gw : 1;
  return k < 1 ? 1 : k > 3 ? 3 : k;
}

/* The weights of a smooth (bilinear, clamped) read at P (in game pixels, centres at i + 0.5) averaged with one at
 * P +- SHADOW_SOFT: up to three source pixels from FIRST. */
static void taps(float p, int *first, float w[4]) {
  w[0] = w[1] = w[2] = w[3] = 0;
  float base = floorf(p - SHADOW_SOFT - 0.5f);
  *first = (int)base;
  for (int s = 0; s < 2; s++) {
    float q = p + (s ? SHADOW_SOFT : -SHADOW_SOFT) - 0.5f;
    float f = floorf(q);
    int i = (int)f - *first;
    float t = q - f;
    if (i >= 0 && i < 3) {
      w[i] += 0.5f * (1 - t);
      w[i + 1] += 0.5f * t;
    }
  }
}
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

bool unlit_mask(const uint32_t *px, int stride, int gw, int gh, int k, uint32_t *out) {
  if (!px || !out || gw <= 0 || gh <= 0 || gw > 4096 || gh > 4096 || k < 1 || k > 8 || stride < gw)
    return false;
  static float lin[256];
  static uint8_t encode[1025]; // mix(1, t, strength)^(1/gamma) * 255 for t in 0..1, 1024 steps
  static bool ready;
  if (!ready) {
    for (int i = 0; i < 256; i++)
      lin[i] = powf(i / 255.0f, GAMMA);
    for (int i = 0; i <= 1024; i++) {
      float m = 1 - SHADOW_STRENGTH + SHADOW_STRENGTH * (i / 1024.0f);
      encode[i] = (uint8_t)lroundf(powf(m, 1 / GAMMA) * 255);
    }
    ready = true;
  }
  const int mw = gw * k, mh = gh * k;
  float *luma = malloc(sizeof *luma * (size_t)gw * gh);
  float *rows = malloc(sizeof *rows * (size_t)mw * gh); // each game row read across at the mask's columns
  if (!luma || !rows) {
    free(luma);
    free(rows);
    return false;
  }
  for (int y = 0; y < gh; y++)
    for (int x = 0; x < gw; x++) {
      uint32_t p = px[(size_t)y * stride + x]; // XBGR: red in the low byte
      luma[(size_t)y * gw + x] = 0.2126f * lin[p & 255] + 0.7152f * lin[p >> 8 & 255] + 0.0722f * lin[p >> 16 & 255];
    }
  // Across: the shadow comes from SHADOW_X game pixels to the left, two reads SHADOW_SOFT either side.
  for (int mx = 0; mx < mw; mx++) {
    int first;
    float w[4];
    taps((mx + 0.5f) / k - SHADOW_X, &first, w);
    int at[4];
    for (int i = 0; i < 4; i++)
      at[i] = clampi(first + i, 0, gw - 1);
    for (int y = 0; y < gh; y++) {
      const float *l = luma + (size_t)y * gw;
      rows[(size_t)y * mw + mx] = w[0] * l[at[0]] + w[1] * l[at[1]] + w[2] * l[at[2]] + w[3] * l[at[3]];
    }
  }
  // Down: from SHADOW_Y game pixels above. The backing's colour times the shadow, in sRGB.
  const uint32_t br = (uint32_t)lroundf(BACKING[0] * 255), bg = (uint32_t)lroundf(BACKING[1] * 255),
                 bb = (uint32_t)lroundf(BACKING[2] * 255);
  for (int my = 0; my < mh; my++) {
    int first;
    float w[4];
    taps((my + 0.5f) / k - SHADOW_Y, &first, w);
    const float *r[4];
    for (int i = 0; i < 4; i++)
      r[i] = rows + (size_t)clampi(first + i, 0, gh - 1) * mw;
    uint32_t *o = out + (size_t)my * mw;
    for (int mx = 0; mx < mw; mx++) {
      float t = w[0] * r[0][mx] + w[1] * r[1][mx] + w[2] * r[2][mx] + w[3] * r[3][mx];
      int i = (int)(t * 1024 + 0.5f);
      uint32_t m = encode[clampi(i, 0, 1024)];
      o[mx] = 0xFF000000u | (br * m / 255) << 16 | (bg * m / 255) << 8 | (bb * m / 255);
    }
  }
  free(luma);
  free(rows);
  return true;
}

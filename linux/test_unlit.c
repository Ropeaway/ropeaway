// UNLIT SCREEN's mask (unlit.h): white turns the backing's grey-green, a dark pixel's shadow falls down and to the
// right of it (the light came in up-left), black stays black, and the scale stays in 1..3. PD_UNLIT_SHOTS=<dir>
// writes a made-up picture before and after.
#include "../3ds/desktop/pd_png.h"
#include "unlit.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 24, H = 16, K = 3 };
static uint32_t pic[W * H], mask[W * K * H * K];

static int red(uint32_t m) { return m >> 16 & 255; }
static uint32_t at(int x, int y) { return mask[y * W * K + x]; }

int main(void) {
  // White, with a black square (8..11, 6..9).
  for (int i = 0; i < W * H; i++)
    pic[i] = 0x00FFFFFF;
  for (int y = 6; y < 10; y++)
    for (int x = 8; x < 12; x++)
      pic[y * W + x] = 0;
  assert(unlit_mask(pic, W, W, H, K, mask));
  // Far from the square: the backing, 0.82 / 0.84 / 0.77 of white.
  uint32_t plain = at(2 * K, 2 * K);
  assert(abs(red(plain) - 209) <= 1 && abs((int)(plain >> 8 & 255) - 214) <= 1 && abs((int)(plain & 255) - 196) <= 1);
  // Just below and right of the square: in its shadow, darker than plain. Just above and left: untouched.
  assert(red(at(12 * K + 1, 10 * K + 1)) < red(plain) - 20);
  assert(red(at(7 * K, 5 * K)) == red(plain));
  // Well inside the square the shadow is full: the darkest the mask goes (0.4 ^ (1 / 2.2) of the backing).
  assert(abs(red(at(10 * K + 1, 8 * K + 1)) - 209 * 66 / 100) <= 3);
  // Scale and bad input.
  assert(unlit_scale(240 * 4, 240) == 3 && unlit_scale(240, 240) == 1 && unlit_scale(100, 240) == 1 && unlit_scale(480, 240) == 2);
  assert(!unlit_mask(NULL, W, W, H, K, mask) && !unlit_mask(pic, W, W, H, 0, mask) && !unlit_mask(pic, W - 1, W, H, K, mask));

  const char *dir = getenv("PD_UNLIT_SHOTS");
  if (dir && *dir) {
    // A made-up scene: sky, a ground stripe, a dark outlined box, text-like dashes; before and after at 3x.
    enum { SW = 120, SH = 80, SK = 3 };
    static uint32_t scene[SW * SH], m[SW * SK * SH * SK], before[SW * SK * SH * SK], after[SW * SK * SH * SK];
    for (int y = 0; y < SH; y++)
      for (int x = 0; x < SW; x++) {
        uint32_t c = y < 40 ? 0x00F0C890 : 0x0060C070; // XBGR: sky blue, grass green
        if (x >= 20 && x < 100 && y >= 50 && y < 74)
          c = (x == 20 || x == 99 || y == 50 || y == 73) ? 0x00303030 : 0x00F8F8F8;
        if (y >= 58 && y < 66 && x >= 28 && x < 90 && (x / 4) % 3 != 2 && (y == 59 || y == 62 || y == 63))
          c = 0x00404040;
        if (x >= 50 && x < 66 && y >= 20 && y < 36)
          c = 0x003050E0;
        scene[y * SW + x] = c;
      }
    assert(unlit_mask(scene, SW, SW, SH, SK, m));
    for (int y = 0; y < SH * SK; y++)
      for (int x = 0; x < SW * SK; x++) {
        uint32_t p = scene[(y / SK) * SW + x / SK];
        uint32_t r = p & 255, g = p >> 8 & 255, b = p >> 16 & 255, q = m[y * SW * SK + x];
        before[y * SW * SK + x] = r << 16 | g << 8 | b;
        after[y * SW * SK + x] = (r * (q >> 16 & 255) / 255) << 16 | (g * (q >> 8 & 255) / 255) << 8 | (b * (q & 255) / 255);
      }
    char path[600];
    snprintf(path, sizeof path, "%s/unlit-before.png", dir);
    pd_png_write(path, SW * SK, SH * SK, before);
    snprintf(path, sizeof path, "%s/unlit-after.png", dir);
    pd_png_write(path, SW * SK, SH * SK, after);
  }
  puts("unlit ok");
  return 0;
}

/* The launch splash (launch_splash.h): its timing, the ring's geometry, its colours per APP THEME, the built-in logo,
 * and a frame drawn by SDL's software renderer. PD_SPLASH_SHOTS=<dir> writes a few frames as PNGs to look at. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

#include "app_theme.h"
#include "launch_splash.h"
#include "../3ds/desktop/pd_png.h"

static bool near(uint32_t a, uint32_t b) { // within 3 a channel (the renderer's blending rounds)
  for (int sh = 0; sh < 24; sh += 8)
    if (abs((int)(a >> sh & 255) - (int)(b >> sh & 255)) > 3)
      return false;
  return true;
}

int main(void) {
  // Timing: nothing at first, the ring whole by SPLASH_RING_TO, the logo in by SPLASH_LOGO_TO, settling on 1.
  assert(splash_ring_at(0) == 0 && splash_ring_at(SPLASH_RING_TO) == 1 && splash_ring_at(SPLASH_MS) == 1);
  for (Uint32 ms = 0; ms < SPLASH_RING_TO; ms += 50)
    assert(splash_ring_at(ms) <= splash_ring_at(ms + 50));
  float scale, alpha;
  splash_logo_at(0, &scale, &alpha);
  assert(alpha == 0);
  splash_logo_at(SPLASH_LOGO_TO, &scale, &alpha);
  assert(alpha == 1 && fabsf(scale - 1) < 0.001f);
  // The arc: every vertex in the band, a whole ring in 2-degree steps.
  static SDL_Vertex v[6 * 200];
  int n = splash_arc(100, 100, 50, 10, 0, (float)(2 * 3.14159265), 0xFF0000, v, 6 * 200);
  assert(n == 6 * 180);
  for (int i = 0; i < n; i++) {
    float d = hypotf(v[i].position.x - 100, v[i].position.y - 100);
    assert(d > 44.9f && d < 55.1f && v[i].color.r == 255 && v[i].color.g == 0);
  }
  assert(splash_arc(0, 0, 50, 10, 1, 1, 0, v, 6 * 200) == 0);
  assert(splash_arc(0, 0, 50, 10, 0, 6, 0, v, 12) == 12); // never past MAX
  // Colours: the theme's page; NIGHT TRAIL's ring dimmer than the others'.
  struct splash_colors c, night;
  splash_colors_for(APP_THEME_STICKER, false, &c);
  assert(c.page == app_theme_get(APP_THEME_STICKER)->pal[0].page && c.red == 0xD94B3D);
  splash_colors_for(APP_THEME_NIGHT, true, &night);
  assert(night.page == 0x13110E && (night.white >> 16) < (c.white >> 16));
  // A frame, drawn by SDL's software renderer onto a surface.
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 360, 32, SDL_PIXELFORMAT_ARGB8888);
  SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
  assert(s && r);
  SDL_Texture *logo = splash_logo(r);
  assert(logo); // the PNG built into the program decodes
  int w, h;
  SDL_QueryTexture(logo, NULL, NULL, &w, &h);
  assert(w == 512 && h == 512);
  const char *shots = getenv("PD_SPLASH_SHOTS");
  static const int THEMES[] = {APP_THEME_STICKER, APP_THEME_HANDHELD, APP_THEME_NIGHT, APP_THEME_CLASSIC};
  for (int t = 0; t < 4; t++)
    for (Uint32 ms = 0; ms <= SPLASH_MS; ms += 400) {
      splash_colors_for(THEMES[t], t == 2, &c);
      splash_draw(r, logo, 640, 360, &c, ms);
      SDL_RenderPresent(r);
      const uint32_t *px = s->pixels;
      // The top left corner is the page; at the end the ring's top (red) and bottom (white) show.
      if (!near(px[0], c.page))
        fprintf(stderr, "corner %06X page %06X\n", px[0] & 0xFFFFFF, c.page);
      assert(near(px[0], c.page));
      if (ms >= SPLASH_RING_TO) { // the ring's band (radius 108 +- 6) just outside the logo's box (half 106)
        assert(near(px[(180 - 111) * 640 + 320], c.red));
        assert(near(px[(180 + 111) * 640 + 320], c.white));
      }
      if (shots) {
        char path[512];
        snprintf(path, sizeof path, "%s/splash-%s-%04u.png", shots, app_theme_name(THEMES[t]), (unsigned)ms);
        static uint32_t rgb[640 * 360];
        for (int i = 0; i < 640 * 360; i++)
          rgb[i] = px[i] & 0xFFFFFF;
        assert(pd_png_write(path, 640, 360, rgb));
      }
    }
  SDL_DestroyTexture(logo);
  SDL_DestroyRenderer(r);
  SDL_FreeSurface(s);
  puts("launch splash ok");
  return 0;
}

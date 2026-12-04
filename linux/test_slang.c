/* GPL-3.0. SHADER > PRESET (slang.h): a preset runs on the picture (one pass and two), the same path twice loads
 * once, a missing preset says why and draws nothing, and the names read well. Needs an OpenGL 3.3 context: without
 * one (a machine with no display) it says SKIP. */
#include "slang.h"
#include <SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t at(SDL_Renderer *r, int x, int y) {
  uint32_t px = 0;
  SDL_Rect one = {x, y, 1, 1};
  assert(SDL_RenderReadPixels(r, &one, SDL_PIXELFORMAT_RGB888, &px, 4) == 0);
  return px & 0xFFFFFF;
}

int main(int argc, char **argv) {
  char name[48];
  pocket_slang_name("handheld/lcd-grid-v2.slangp", name, sizeof name);
  assert(!strcmp(name, "LCD-GRID-V2"));
  pocket_slang_name("C:\\shaders\\crt\\crt_royale.slangp", name, sizeof name);
  assert(!strcmp(name, "CRT ROYALE"));
  pocket_slang_name("", name, sizeof name);
  assert(!*name);
  if (!pocket_slang_built()) {
    puts("SKIP slang: built without POCKET_SLANG");
    return 77;
  }
  const char *dir = argc > 1 ? argv[1] : SLANG_TEST_DATA;
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    printf("SKIP slang: no display (%s)\n", SDL_GetError());
    return 77;
  }
  SDL_Window *w = SDL_CreateWindow("slang test", 0, 0, 64, 64, SDL_WINDOW_HIDDEN);
  SDL_Renderer *r = w ? SDL_CreateRenderer(w, -1, SDL_RENDERER_SOFTWARE) : NULL;
  assert(r);
  // A 4 x 2 picture: black, white, red, blue on top; greys below.
  uint32_t pic[8] = {0x000000, 0xFFFFFF, 0xFF0000, 0x0000FF, 0x404040, 0x808080, 0xC0C0C0, 0x202020};
  SDL_Rect dst = {0, 0, 32, 16};
  char path[512];

  assert(!pocket_slang_draw(r, pic, pic, 4, 4, 2, &dst)); // none picked: the caller draws it
  snprintf(path, sizeof path, "%s/invert.slangp", dir);
  pocket_slang_use(path);
  if (!pocket_slang_draw(r, pic, pic, 4, 4, 2, &dst)) {
    const char *why = pocket_slang_error();
    if (strstr(why, "OpenGL")) {
      printf("SKIP slang: %s\n", why);
      return 77;
    }
    fprintf(stderr, "invert.slangp: %s\n", why);
    return 1;
  }
  assert(at(r, 4, 4) == 0xFFFFFF);  // black turned white
  assert(at(r, 12, 4) == 0x000000); // white turned black
  assert(at(r, 20, 4) == 0x00FFFF); // red turned cyan
  assert(at(r, 28, 12) == 0xDFDFDF);
  assert(!*pocket_slang_error());

  // Two screens a frame (a DS or 3DS game), at two sizes: each keeps its own textures and draws right, every time.
  uint32_t low[8] = {0xFFFFFF, 0x000000, 0x00FF00, 0xFFFF00, 0x404040, 0x808080, 0xC0C0C0, 0x202020};
  SDL_Rect small = {32, 32, 16, 8};
  for (int frame = 0; frame < 3; frame++) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    assert(pocket_slang_draw(r, pic, pic, 4, 4, 2, &dst));
    assert(pocket_slang_draw(r, low, low, 4, 4, 2, &small));
    assert(at(r, 4, 4) == 0xFFFFFF);   // the top screen's black, inverted
    assert(at(r, 34, 34) == 0x000000); // the bottom screen's white, inverted
    assert(at(r, 42, 34) == 0xFF00FF); // its green turned magenta
  }

  snprintf(path, sizeof path, "%s/two-pass.slangp", dir);
  pocket_slang_use(path);
  SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
  SDL_RenderClear(r);
  assert(pocket_slang_draw(r, pic, pic, 4, 4, 2, &dst));
  assert(at(r, 4, 0) == 0xFFFFFF); // inverted, an even row as it is
  uint32_t odd = at(r, 4, 1);      // an odd row at half
  assert((odd & 0xFF) >= 0x7E && (odd & 0xFF) <= 0x81);

  pocket_slang_use("no/such.slangp");
  assert(!pocket_slang_draw(r, pic, pic, 4, 4, 2, &dst));
  assert(*pocket_slang_error()); // said once ...
  assert(!*pocket_slang_error()); // ... not every frame
  assert(!pocket_slang_draw(r, pic, pic, 4, 4, 2, &dst)); // and not tried again every frame

  pocket_slang_free();
  SDL_DestroyRenderer(r);
  SDL_DestroyWindow(w);
  SDL_Quit();
  puts("PASS slang presets");
  return 0;
}

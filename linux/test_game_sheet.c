/* The GAME menu's side sheet (game_sheet.h): moving through it, taps, and a sheet drawn over a stand-in game by SDL's
 * software renderer in each new look at 16:9 and 16:10 sizes. PD_SHEET_SHOTS=<dir> writes them as PNGs. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_theme.h"
#include "game_sheet.h"
#include "../3ds/desktop/pd_png.h"

int main(void) {
  // Moving: the tiles two a row, down into the list, Back to games at its foot.
  assert(game_sheet_move(SHEET_RESUME, 1, 0) == SHEET_PARTY);
  assert(game_sheet_move(SHEET_PARTY, 1, 0) == SHEET_PARTY);
  assert(game_sheet_move(SHEET_RESUME, 0, 1) == SHEET_SAVE);
  assert(game_sheet_move(SHEET_LOAD, 0, -1) == SHEET_PARTY);
  assert(game_sheet_move(SHEET_LOAD, 0, 1) == SHEET_SWITCH);
  assert(game_sheet_move(SHEET_SWITCH, 0, -1) == SHEET_SAVE);
  int sel = SHEET_SWITCH;
  for (int i = 0; i < 10; i++)
    sel = game_sheet_move(sel, 0, 1);
  assert(sel == SHEET_QUIT);
  const char *shots = getenv("PD_SHEET_SHOTS");
  static const int SIZES[][2] = {{1920, 1080}, {1280, 720}, {1920, 1200}, {1280, 800}, {2560, 1600}};
  static const int THEMES[] = {APP_THEME_STICKER, APP_THEME_HANDHELD, APP_THEME_NIGHT};
  for (int z = 0; z < 5; z++) {
    int W = SIZES[z][0], H = SIZES[z][1];
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *r = SDL_CreateSoftwareRenderer(sf);
    struct ukit *u = uk_open(r);
    assert(sf && r && u);
    for (int t = 0; t < 3; t++) {
      struct uk_look l;
      uk_look_for(THEMES[t], false, &l);
      // A stand-in game: green grass, a path, the picture 3:2 in the middle.
      SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
      SDL_RenderClear(r);
      int gh = H, gw = H * 3 / 2;
      SDL_SetRenderDrawColor(r, 88, 168, 72, 255);
      SDL_RenderFillRect(r, &(SDL_Rect){(W - gw) / 2, 0, gw, gh});
      SDL_SetRenderDrawColor(r, 216, 192, 120, 255);
      SDL_RenderFillRect(r, &(SDL_Rect){(W - gw) / 2 + gw / 3, 0, gw / 6, gh});
      struct game_sheet s;
      memset(&s, 0, sizeof s);
      snprintf(s.title, sizeof s.title, "Emerald Extended Cut");
      snprintf(s.where, sizeof s.where, "Route 119");
      snprintf(s.saveSub, sizeof s.saveSub, "Saved 2 min ago");
      snprintf(s.loadSub, sizeof s.loadSub, "From 2 min ago");
      s.fast = true;
      s.selected = t == 1 ? SHEET_QUIT : SHEET_RESUME;
      if (t == 2)
        s.ask = "Overwrite the save state?", s.askSelected = 1;
      game_sheet_draw(u, &l, W, H, &s);
      SDL_RenderPresent(r);
      // Every item is drawn (the list fits) and a tap finds it; the sheet stays on screen.
      int items = 0;
      for (int i = 0; i < s.hitCount; i++) {
        const SDL_FRect *b = &s.hits[i].r;
        assert(b->x >= 0 && b->y >= 0 && b->x + b->w <= W && b->y + b->h <= H);
        items += s.hits[i].kind == 0;
      }
      if (items != SHEET_ITEMS)
        fprintf(stderr, "%dx%d %s: %d items\n", W, H, app_theme_name(THEMES[t]), items);
      assert(items == SHEET_ITEMS);
      int kind;
      assert(game_sheet_hit(&s, s.hits[0].r.x + 3, s.hits[0].r.y + 3, &kind) == SHEET_RESUME && kind == 0);
      if (shots) {
        char path[512];
        snprintf(path, sizeof path, "%s/sheet-%s-%dx%d.png", shots, app_theme_name(THEMES[t]), W, H);
        uint32_t *rgb = malloc((size_t)W * H * 4);
        for (int i = 0; i < W * H; i++)
          rgb[i] = ((uint32_t *)sf->pixels)[i] & 0xFFFFFF;
        assert(pd_png_write(path, W, H, rgb));
        free(rgb);
      }
    }
    uk_close(u);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(sf);
  }
  puts("game sheet ok");
  return 0;
}

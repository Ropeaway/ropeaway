/* FULL SCREEN's battle cards (battle_cards.c) drawn by SDL's software renderer over a stand-in battle picture (no game
 * frames: blocks where a GBA battle keeps its boxes) in each new look at 16:9, 16:10 and the Deck's size.
 * PD_CARDS_SHOTS=<dir> writes them as PNGs to look at. GPL-3.0, see ../NOTICE. */
#include <SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../3ds/desktop/pd_png.h"
#include "app_theme.h"
#include "battle_cards.h"
#include "ui_kit.h"
#include "view_layout.h"

static void fill(SDL_Renderer *r, struct view_rect g, float x, float y, float w, float h, uint32_t c) {
  SDL_SetRenderDrawColor(r, c >> 16, c >> 8 & 255, c & 255, 255);
  SDL_Rect q = {g.x + (int)(x * g.w), g.y + (int)(y * g.h), (int)(w * g.w), (int)(h * g.h)};
  SDL_RenderFillRect(r, &q);
}

/* A stand-in GBA battle: sky, ground, the foe's box top left, the foe top right, yours bottom left, your box right,
 * the text box along the bottom. */
static void stand_in(SDL_Renderer *r, int W, int H, struct view_rect g) {
  SDL_SetRenderDrawColor(r, 0x30, 0x48, 0x30, 255); // EXPAND's field round the picture
  SDL_RenderClear(r);
  fill(r, g, 0, 0, 1, 0.7f, 0xC8E0F0);
  fill(r, g, 0, 0.45f, 1, 0.25f, 0x90C878);
  fill(r, g, 0.04f, 0.06f, 0.42f, 0.2f, 0xF8F8E8);
  fill(r, g, 0.6f, 0.08f, 0.26f, 0.32f, 0xC07040);
  fill(r, g, 0.1f, 0.4f, 0.3f, 0.3f, 0x5070B0);
  fill(r, g, 0.52f, 0.44f, 0.44f, 0.22f, 0xF8F8E8);
  fill(r, g, 0, 0.7f, 1, 0.3f, 0x283850);
  (void)W, (void)H;
}

int main(void) {
  if (SDL_Init(0) < 0)
    return 1;
  struct battle_card_info in = {.foe = "Emberpup", .level = 23, .hp = 17, .maxHp = 52, .kind = {"Fire", ""},
                                .hint = "Catch: fair chance", .moves = 4,
                                .move = {"Water jet", "Quick tackle", "Leaf blade", "Mud splash"},
                                .pct = {200, 100, 50, 200}};
  const char *shots = getenv("PD_CARDS_SHOTS");
  static const int SIZES[][2] = {{1920, 1080}, {1280, 720}, {1920, 1200}, {1280, 800}, {2560, 1600}};
  static const int THEMES[] = {APP_THEME_STICKER, APP_THEME_HANDHELD, APP_THEME_NIGHT};
  for (int z = 0; z < 5; z++) {
    int W = SIZES[z][0], H = SIZES[z][1];
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
    assert(s && r);
    struct ukit *u = uk_open(r);
    assert(u);
    struct view_state st = {W, H, 240, 160, false, true, false, VIEW_WING_ROOM_GAME_FIRST, false, false};
    struct view_layout l;
    view_layout(POCKET_VIEW_FULL_SCREEN, &st, &l);
    assert(l.cards);
    for (int t = 0; t < 3; t++) {
      struct uk_look look;
      uk_look_for(THEMES[t], THEMES[t] == APP_THEME_NIGHT, &look);
      stand_in(r, W, H, l.game);
      battle_cards_draw(u, &look, W, H, l.game, false, &in);
      SDL_RenderPresent(r);
      const uint32_t *px = s->pixels;
      // The cards were drawn: the look's card colour inside each.
      struct battle_cards_place p;
      battle_cards_place(W, H, l.game, false, &p);
      for (int k = 0; k < 2; k++) {
        uint32_t c = px[(int)(p.y[k] + 2 * p.em) * W + (int)(p.x[k] + p.w - 0.4f * p.em)] & 0xFFFFFF;
        if (c != look.card)
          fprintf(stderr, "card %d at %dx%d: %06X, not %06X\n", k, W, H, c, look.card);
        assert(c == look.card);
      }
      if (shots) {
        char path[512];
        snprintf(path, sizeof path, "%s/cards-%s-%dx%d.png", shots, app_theme_name(THEMES[t]), W, H);
        uint32_t *rgb = malloc((size_t)W * H * 4);
        for (int i = 0; i < W * H; i++)
          rgb[i] = px[i] & 0xFFFFFF;
        assert(pd_png_write(path, W, H, rgb));
        free(rgb);
      }
    }
    uk_close(u);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(s);
  }
  puts("battle cards ok");
  return 0;
}

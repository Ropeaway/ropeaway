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
    struct view_state st = {W, H, 240, 160, false, true, false, VIEW_WING_ROOM_GAME_FIRST, false, false,
                            VIEW_OPENS_OVERLAY, false, false, 0};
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
  // DS games (FULL SCREEN over ONE SCREEN): the top screen at ONE SCREEN's whole scale, the battle strip's band along its
  // foot (52 DS pixels). Either both cards sit in the side bars, clear of the game and the band, or the foe's card sits
  // in the band's left end, inside the room battle_cards_band_room keeps; never over the top screen's middle.
  for (int z = 0; z < 5; z++) {
    int W = SIZES[z][0], H = SIZES[z][1];
    float sc = (float)W / 256 < (float)H / 192 ? (float)W / 256 : (float)H / 192;
    if (sc >= 3)
      sc = (float)(int)sc;
    struct view_rect g = {(W - (int)(256 * sc)) / 2, (H - (int)(192 * sc)) / 2, (int)(256 * sc), (int)(192 * sc)};
    int bh = (int)(52 * g.h / 192.f + 0.5f);
    struct view_rect band = {0, g.y + g.h - bh, W, bh};
    struct battle_cards_ds d;
    battle_cards_place_ds(W, H, g, band, &in, &d);
    int keep = battle_cards_band_room(W, H, g, &in);
    assert(d.show[0]);
    if (d.p.side) {
      assert(keep == 0 && d.show[1] && !d.inBand);
      assert(d.p.x[0] + d.p.w <= g.x && d.p.x[1] >= g.x + g.w);
      assert(d.p.y[0] + battle_cards_foe_em(&in, false) * d.p.em <= band.y);
      assert(d.p.y[1] + battle_cards_moves_em(&in) * d.p.em <= band.y);
    } else {
      assert(d.inBand && !d.show[1] && keep > 0);
      assert(d.p.y[0] >= band.y && d.p.y[0] + battle_cards_foe_em(&in, false) * d.p.em <= band.y + band.h);
      assert(d.p.x[0] >= 0 && d.p.x[0] + d.p.w <= keep);
      assert(d.p.x[0] + d.p.w < g.x + g.w / 3); // clear of the middle
    }
    // No band (a battle's message): no card over the game.
    battle_cards_place_ds(W, H, g, (struct view_rect){0, 0, 0, 0}, &in, &d);
    assert(d.p.side ? d.show[0] : !d.show[0]);
    if (shots) {
      SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
      SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
      struct ukit *u = uk_open(r);
      for (int t = 0; t < 3; t++) {
        struct uk_look look;
        uk_look_for(THEMES[t], THEMES[t] == APP_THEME_NIGHT, &look);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        // A stand-in DS battle: sky, ground, the foe's box top left, the foe top right, yours lower left, your box
        // lower right; the strip's band over the text box with a row of plain buttons in what it leaves.
        fill(r, g, 0, 0, 1, 0.75f, 0xC8E0F0);
        fill(r, g, 0, 0.42f, 1, 0.33f, 0x90C878);
        fill(r, g, 0, 0.1f, 0.48f, 0.2f, 0xF8F8E8);
        fill(r, g, 0.6f, 0.06f, 0.28f, 0.36f, 0xC07040);
        fill(r, g, 0.08f, 0.4f, 0.32f, 0.32f, 0x5070B0);
        fill(r, g, 0.52f, 0.5f, 0.48f, 0.2f, 0xF8F8E8);
        SDL_SetRenderDrawColor(r, look.card >> 16, look.card >> 8 & 255, look.card & 255, 255);
        SDL_Rect b = {band.x, band.y, band.w, band.h};
        SDL_RenderFillRect(r, &b);
        int x0 = keep + bh / 6, x1 = W - bh / 6, n = 4, gap = bh / 8, bw = (x1 - x0 - (n - 1) * gap) / n;
        for (int i = 0; i < n; i++) {
          SDL_SetRenderDrawColor(r, i ? 0x50 : 0xD0, i ? 0x80 : 0x50, i ? 0xC0 : 0x40, 255);
          SDL_Rect q = {x0 + i * (bw + gap), band.y + bh / 6, bw, bh - bh / 3};
          SDL_RenderFillRect(r, &q);
          if (i < in.moves)
            battle_cards_move_tag(u, &look, q.h * 0.3f, (float)q.x, (float)q.y, (float)q.w, in.pct[i]);
        }
        battle_cards_draw_ds(u, &look, W, H, g, band, &in);
        SDL_RenderPresent(r);
        char path[512];
        snprintf(path, sizeof path, "%s/ds-cards-%s-%dx%d.png", shots, app_theme_name(THEMES[t]), W, H);
        const uint32_t *px = s->pixels;
        uint32_t *rgb = malloc((size_t)W * H * 4);
        for (int i = 0; i < W * H; i++)
          rgb[i] = px[i] & 0xFFFFFF;
        assert(pd_png_write(path, W, H, rgb));
        free(rgb);
      }
      uk_close(u);
      SDL_DestroyRenderer(r);
      SDL_FreeSurface(s);
    }
  }
  puts("battle cards ok");
  return 0;
}

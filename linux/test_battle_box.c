/* BATTLE BOXES (battle_box.c) drawn by SDL's software renderer over a stand-in GBA battle (no game frames: blocks
 * where a GBA battle keeps its boxes), ORIGINAL and EXPAND's wide picture, at 16:9, 16:10 and the tablet's size:
 * the panel sits inside the game's text box and nowhere else, a press finds its button, fewer moves take the room
 * the missing ones leave, the words match the chart. PD_BOX_SHOTS=<dir> writes them as PNGs to look at.
 * GPL-3.0, see ../NOTICE. */
#include <SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../3ds/desktop/pd_png.h"
#include "app_theme.h"
#include "battle_box.h"
#include "ui_kit.h"

static void fill(SDL_Renderer *r, struct view_rect g, float x, float y, float w, float h, uint32_t c) {
  SDL_SetRenderDrawColor(r, c >> 16, c >> 8 & 255, c & 255, 255);
  SDL_Rect q = {g.x + (int)(x * g.w), g.y + (int)(y * g.h), (int)(w * g.w), (int)(h * g.h)};
  SDL_RenderFillRect(r, &q);
}

static void stand_in(SDL_Renderer *r, struct view_rect pic, struct view_rect g) {
  SDL_SetRenderDrawColor(r, 0x10, 0x10, 0x12, 255);
  SDL_RenderClear(r);
  fill(r, pic, 0, 0, 1, 0.7f, 0xB8E0A0); // EXPAND's rebuilt background reaches the picture's edges
  fill(r, g, 0, 0, 1, 0.7f, 0xC8E8B0);
  fill(r, g, 0.04f, 0.06f, 0.42f, 0.2f, 0xF8F8E8);  // the foe's box
  fill(r, g, 0.6f, 0.08f, 0.26f, 0.32f, 0xC07040);  // the foe
  fill(r, g, 0.1f, 0.4f, 0.3f, 0.3f, 0x5070B0);     // yours
  fill(r, g, 0.52f, 0.44f, 0.44f, 0.22f, 0xF8F8E8); // your box
  fill(r, pic, 0, 0.7f, 1, 0.3f, 0x3E3A4A);
  fill(r, g, 0.01f, 0.71f, 0.98f, 0.28f, 0xFFFFFF); // the text box
}

static void words(void) {
  assert(!strcmp(battle_box_word(200), "Super effective"));
  assert(!strcmp(battle_box_word(400), "Super effective"));
  assert(!strcmp(battle_box_word(100), "Effective"));
  assert(!strcmp(battle_box_word(50), "Not very effective"));
  assert(!strcmp(battle_box_word(25), "Not very effective"));
  assert(!strcmp(battle_box_word(0), "No effect"));
  assert(!strcmp(battle_box_word(-1), ""));
  assert(battle_box_kind_rgb("Electric") == 0xf7d02c);
  assert(battle_box_kind_rgb("FIGHTING") == 0xb0653a);
  assert(battle_box_kind_rgb("normal") == 0xd8d6cc);
  assert(battle_box_kind_rgb("???") == 0 && battle_box_kind_rgb("") == 0);
}

int main(void) {
  words();
  if (SDL_Init(0) < 0)
    return 1;
  struct battle_box_info in = {0};
  in.card = (struct battle_card_info){.foe = "Galefinch", .level = 12, .hp = 9, .maxHp = 31,
                                      .kind = {"Normal", "Flying"}, .hint = "Catch: good chance",
                                      .you = "Voltmouse", .youLevel = 13, .youHp = 28, .youMaxHp = 34};
  static const struct battle_box_move MV[4] = {{"Volt Nip", "Electric", 200, 20, 20, "52-61%"},
                                               {"Quick Swipe", "Normal", 100, 30, 30, "21-25%"},
                                               {"Leaf Cut", "Grass", 50, 25, 25, "11-13%"},
                                               {"Mud Splash", "Ground", 0, 10, 10, ""}};
  const char *shots = getenv("PD_BOX_SHOTS");
  static const int SIZES[][2] = {{2560, 1600}, {1920, 1200}, {1920, 1080}, {1280, 800}};
  for (int z = 0; z < 4; z++)
    for (int wide = 0; wide < 2; wide++)
      for (int menu = BATTLE_BOX_NONE; menu <= BATTLE_BOX_MOVES; menu++)
        for (int n = 1; n <= 4; n += (menu == BATTLE_BOX_MOVES ? 1 : 3)) {
          int W = SIZES[z][0], H = SIZES[z][1];
          // ORIGINAL: the 3:2 picture fit to the screen; EXPAND: the battle as wide as the screen.
          struct view_rect pic;
          int gh = H, gw = H * 3 / 2;
          if (gw > W) {
            gw = W;
            gh = W * 2 / 3;
          }
          pic = wide ? (struct view_rect){0, (H - gh) / 2, W, gh} : (struct view_rect){(W - gw) / 2, (H - gh) / 2, gw, gh};
          struct view_rect core = battle_box_core(pic);
          assert(core.w == gw && core.h == gh && core.x == (W - gw) / 2);
          in.menu = (enum battle_box_menu)menu;
          in.moves = n;
          for (int k = 0; k < 4; k++)
            in.mv[k] = MV[k];
          in.cursor = menu == BATTLE_BOX_NONE ? -1 : 1;
          in.card.trainer = n == 4 && menu == BATTLE_BOX_ACTIONS && wide;
          struct battle_box_place p;
          battle_box_place(core, &in, &p);
          assert(p.tag);
          assert(p.panel == (menu != BATTLE_BOX_NONE));
          if (p.panel) {
            // Inside the game's text box: its bottom 48 of 160 lines, the game's own width.
            assert(p.x >= core.x && p.x + p.w <= core.x + core.w);
            assert(p.y >= core.y + core.h * 112.f / 160.f - 1 && p.y + p.h <= core.y + core.h);
            int seen = 0;
            for (int k = 0; k < p.buttons; k++) {
              if (p.bw[k] <= 0)
                continue;
              seen++;
              assert(p.bx[k] >= p.x && p.bx[k] + p.bw[k] <= p.x + p.w + 0.5f);
              assert(p.by[k] >= p.y && p.by[k] + p.bh[k] <= p.y + p.h + 0.5f);
              assert(battle_box_hit(&p, p.bx[k] + p.bw[k] / 2, p.by[k] + p.bh[k] / 2) == k);
            }
            assert(seen == (menu == BATTLE_BOX_ACTIONS ? 4 : n + 1));
            // The fight above the box is never pressed.
            assert(battle_box_hit(&p, core.x + core.w / 2, core.y + core.h / 2) == -1);
            if (menu == BATTLE_BOX_MOVES && n == 3) // the third move takes the second row whole
              assert(p.bw[2] > p.bw[0] * 1.9f);
          } else
            assert(battle_box_hit(&p, core.x + core.w / 2, core.y + core.h * 0.85f) == -1);
          if (!shots && z > 0)
            continue;
          SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
          SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
          assert(s && r);
          struct ukit *u = uk_open(r);
          assert(u);
          struct uk_look look;
          uk_look_for(APP_THEME_NIGHT, true, &look);
          stand_in(r, pic, core);
          battle_box_draw(u, &look, &p, &in);
          SDL_RenderPresent(r);
          uint32_t *px = s->pixels;
          if (p.panel) { // the panel's own fill shows between its buttons
            uint32_t c = px[(int)(p.y + p.em * 0.2f) * W + (int)(p.x + p.w / 2)] & 0xFFFFFF;
            assert(c == 0x15120f);
          }
          if (shots && (n == 4 || n == 1 || n == 3)) {
            char path[512];
            static const char *const M[] = {"talking", "actions", "moves"};
            snprintf(path, sizeof path, "%s/box-%s-%s-%d-%dx%d.png", shots, M[menu], wide ? "expand" : "original", n, W,
                     H);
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
  // A Game Boy game: its 10:9 picture, the text box its bottom 48 of 144 lines.
  for (int z = 0; z < 4; z++)
    for (int menu = BATTLE_BOX_ACTIONS; menu <= BATTLE_BOX_MOVES; menu++) {
      int W = SIZES[z][0], H = SIZES[z][1], gw = H * 10 / 9;
      struct view_rect core = battle_box_core_gb((struct view_rect){0, 0, W, H});
      assert(core.w == gw && core.h == H && core.x == (W - gw) / 2);
      in.gb = true;
      in.menu = (enum battle_box_menu)menu;
      in.moves = 4;
      in.cursor = 2;
      in.card.trainer = false;
      struct battle_box_place p;
      battle_box_place(core, &in, &p);
      assert(p.panel && p.tag);
      assert(p.y >= core.y + core.h * 96.f / 144.f - 1 && p.y + p.h <= core.y + core.h);
      assert(p.x >= core.x && p.x + p.w <= core.x + core.w);
      assert(p.ty < core.y + core.h * 96.f / 144.f);
      for (int k = 0; k < p.buttons; k++)
        if (p.bw[k] > 0)
          assert(battle_box_hit(&p, p.bx[k] + p.bw[k] / 2, p.by[k] + p.bh[k] / 2) == k);
      if (shots && z == 1) {
        SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
        SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
        struct ukit *u = uk_open(r);
        struct uk_look look;
        uk_look_for(APP_THEME_NIGHT, true, &look);
        stand_in(r, core, core);
        battle_box_draw(u, &look, &p, &in);
        SDL_RenderPresent(r);
        char path[512];
        snprintf(path, sizeof path, "%s/box-gb-%s-%dx%d.png", shots, menu == BATTLE_BOX_ACTIONS ? "actions" : "moves", W, H);
        uint32_t *rgb = malloc((size_t)W * H * 4), *px = s->pixels;
        for (int i = 0; i < W * H; i++)
          rgb[i] = px[i] & 0xFFFFFF;
        assert(pd_png_write(path, W, H, rgb));
        free(rgb);
        uk_close(u);
        SDL_DestroyRenderer(r);
        SDL_FreeSurface(s);
      }
    }
  // A fainted foe's tag goes with its box, in a GBA game and a Game Boy one; HP not read yet (0 of 0) keeps it.
  for (int gb = 0; gb < 2; gb++) {
    struct view_rect core = {0, 0, 1920, 1200};
    struct battle_box_place p;
    struct battle_box_info down = in;
    down.gb = gb;
    down.menu = BATTLE_BOX_NONE;
    battle_box_place(core, &down, &p);
    assert(p.tag);
    down.card.hp = 0;
    battle_box_place(core, &down, &p);
    assert(!p.tag);
    down.card.maxHp = 0;
    battle_box_place(core, &down, &p);
    assert(p.tag);
    down.foeAway = true; // not on screen (yet, or any more)
    battle_box_place(core, &down, &p);
    assert(!p.tag);
  }
  in.gb = false;
  // A DS game's band (ONE SCREEN's strip along the game's foot, the window's width): the panel fills what the foe's
  // card leaves, every button inside it, a touch game's every move with its range.
  for (int z = 0; z < 4; z++)
    for (int menu = BATTLE_BOX_ACTIONS; menu <= BATTLE_BOX_MOVES; menu++) {
      int W = SIZES[z][0], H = SIZES[z][1], bh = H * 52 / 192, keep = W / 6;
      struct view_rect band = {keep, H - bh, W - keep, bh};
      in.menu = (enum battle_box_menu)menu;
      in.moves = 4;
      in.cursor = -1;
      struct battle_box_place p;
      battle_box_place_rect(band, &in, &p);
      assert(p.panel && !p.tag);
      assert(p.x == band.x && p.w == band.w && p.y == band.y && p.h == band.h);
      for (int k = 0; k < p.buttons; k++) {
        if (p.bw[k] <= 0)
          continue;
        assert(p.bx[k] >= band.x && p.bx[k] + p.bw[k] <= band.x + band.w + 0.5f);
        assert(p.by[k] >= band.y && p.by[k] + p.bh[k] <= band.y + band.h + 0.5f);
        assert(battle_box_hit(&p, p.bx[k] + p.bw[k] / 2, p.by[k] + p.bh[k] / 2) == k);
      }
      if (shots && z == 1) {
        SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
        SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
        struct ukit *u = uk_open(r);
        struct uk_look look;
        uk_look_for(APP_THEME_NIGHT, true, &look);
        int gw = (H - bh) * 4 / 3;
        stand_in(r, (struct view_rect){(W - gw) / 2, 0, gw, H - bh}, (struct view_rect){(W - gw) / 2, 0, gw, H - bh});
        battle_box_draw(u, &look, &p, &in);
        SDL_RenderPresent(r);
        char path[512];
        snprintf(path, sizeof path, "%s/box-ds-band-%s-%dx%d.png", shots, menu == BATTLE_BOX_ACTIONS ? "actions" : "moves", W, H);
        uint32_t *rgb = malloc((size_t)W * H * 4), *px = s->pixels;
        for (int i = 0; i < W * H; i++)
          rgb[i] = px[i] & 0xFFFFFF;
        assert(pd_png_write(path, W, H, rgb));
        free(rgb);
        uk_close(u);
        SDL_DestroyRenderer(r);
        SDL_FreeSurface(s);
      }
    }
  puts("battle boxes ok");
  SDL_Quit();
  return 0;
}

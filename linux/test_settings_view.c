/* SETTINGS on the UI kit (settings_view.h): sentence case, the shoulders' group steps, and a page drawn by SDL's
 * software renderer in each new look at 16:9 and 16:10 sizes; LAYOUT's tiles (layout_view.h) in a bare page's card.
 * PD_SETTINGS_SHOTS=<dir> writes them as PNGs. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_theme.h"
#include "settings_view.h"
#include "layout_view.h"
#include "../3ds/desktop/pd_png.h"

static void cased(const char *in, const char *want) {
  char s[128];
  snprintf(s, sizeof s, "%s", in);
  settings_view_case(s, false);
  if (strcmp(s, want))
    fprintf(stderr, "case: %s -> %s, want %s\n", in, s, want);
  assert(!strcmp(s, want));
}

int main(void) {
  cased("APP THEME", "App theme");
  cased("DS LAYOUT ON TV", "DS layout on TV");
  cased("KEEP 5", "Keep 5");
  cased("3DS LAYOUT", "3DS layout");
  cased("GAME BOY ADVANCE", "Game Boy Advance");
  cased("GAME BOY AND COLOR", "Game Boy and Color");
  cased("NEW GAME", "New game");
  cased("SELECT + START", "SELECT + START");
  cased("Already mixed", "Already mixed");
  cased("L2 / LT", "L2 / LT");
  cased("RETROACHIEVEMENTS", "RetroAchievements");
  cased("STEAMGRIDDB KEY", "SteamGridDB key");
  cased("PORTUGU\xC3\x8AS", "Portugu\xC3\xAAs");
  cased("FRAN\xC3\x87" "AIS", "Fran\xC3\xA7" "ais");
  cased("\xC3\x89" "CRAN 2 \xC3\x97 3", "\xC3\x89" "cran 2 \xC3\x97 3");

  static const char *const ITEMS[] = {
      PD_MENU_GROUP "SCREEN",
      PD_MENU_NEW "CUSTOMIZE" PD_MENU_PAGE,
      PD_MENU_NEW "APP THEME\tSTICKER",
      "LIBRARY VIEW\tTHEME'S OWN",
      "DOCKED\tAUTO, HANDHELD",
      "TV SAFE AREA\tOFF",
      "VIEW\tMODERN",
      "MY LOOK" PD_MENU_PAGE,
      "COMPANION VIEW\tWING",
      "DS LAYOUT\tSIDE BY SIDE",
      "DS WING SIDE\tTOUCH RIGHT",
      "TOUCH WINDOW\tOFF",
      "3DS LAYOUT\tSTACKED",
      "DISPLAY OPTIONS" PD_MENU_PAGE,
      "LAYOUT" PD_MENU_PAGE,
      PD_MENU_GROUP "LIBRARY",
      "GAME FOLDERS" PD_MENU_PAGE,
      "PATCH A ROM" PD_MENU_PAGE,
      "SAVE BACKUPS\tKEEP 5",
      "BOX ART DOWNLOAD\tON",
      PD_MENU_GROUP "CONTROLS",
      "GAME BUTTONS" PD_MENU_PAGE,
      "HOTKEYS" PD_MENU_PAGE,
      "RUMBLE\t" PD_MENU_MUTED "N/A",
      PD_MENU_GROUP "SOUND",
      "VOLUME\t80%",
      PD_MENU_GROUP "APP",
      "LANGUAGE\tENGLISH",
      "UPDATES\tCHECK ON START",
      PD_MENU_MUTED "IN A DS GAME L2 / R2 STAY TOUCH SCREEN",
  };
  static const char *const NAV[] = {"GAMES", "SETTINGS"};
  int count = (int)(sizeof ITEMS / sizeof ITEMS[0]);
  struct pd_menu m;
  pd_menu_init(&m, "SETTINGS", ITEMS, count);
  m.nav = NAV, m.navCount = 2, m.navSelected = 1;
  m.selected = 2;
  // The shoulders: a group down lands on its first row, past the first and last group nothing moves.
  assert(settings_view_group_step(&m, 2, 1) == 16);
  assert(settings_view_group_step(&m, 16, 1) == 21);
  assert(settings_view_group_step(&m, 21, -1) == 16);
  assert(settings_view_group_step(&m, 2, -1) == 2);
  assert(settings_view_group_step(&m, 27, 1) == 27);

  const char *shots = getenv("PD_SETTINGS_SHOTS");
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
      m.selected = t == 1 ? 18 : t == 2 ? 13 : 2;
      struct settings_view v;
      memset(&v, 0, sizeof v);
      v.menu = &m;
      v.cased = settings_view_case;
      settings_view_draw(u, &l, W, H, &v);
      SDL_RenderPresent(r);
      // Every group and every row of the picked group can be tapped, inside the window; the picked row is one.
      int groups = 0, rows = 0, picked = 0;
      for (int i = 0; i < v.hitCount; i++) {
        const SDL_FRect *b = &v.hits[i].r;
        assert(b->x >= 0 && b->y >= 0 && b->x + b->w <= W && b->y + b->h <= H);
        groups += v.hits[i].kind == SV_HIT_GROUP;
        rows += v.hits[i].kind == SV_HIT_ROW;
        picked += v.hits[i].kind == SV_HIT_ROW && v.hits[i].a == m.selected;
      }
      if (groups != 5 || !picked)
        fprintf(stderr, "%dx%d %s: %d groups, %d rows, picked %d\n", W, H, app_theme_name(THEMES[t]), groups, rows,
                picked);
      assert(groups == 5 && picked == 1);
      int a;
      for (int i = 0; i < v.hitCount; i++)
        if (v.hits[i].kind == SV_HIT_GROUP) {
          assert(settings_view_hit(&v, v.hits[i].r.x + 2, v.hits[i].r.y + 2, &a) == SV_HIT_GROUP);
          break;
        }
      if (shots) {
        char path[512];
        snprintf(path, sizeof path, "%s/settings-%s-%dx%d.png", shots, app_theme_name(THEMES[t]), W, H);
        uint32_t *rgb = malloc((size_t)W * H * 4);
        for (int i = 0; i < W * H; i++)
          rgb[i] = ((uint32_t *)sf->pixels)[i] & 0xFFFFFF;
        assert(pd_png_write(path, W, H, rgb));
        free(rgb);
      }
      // LAYOUT's picker: a bare page, its card's inside reported, six tiles in it, two rows at least, each tappable.
      static struct pd_layout_option opts[6];
      static const char *const NAMES[] = {"BATTLE WINGS", "WINDOW", "SIDE PANEL", "WINGS", "GLASS DRAWER", "STEP BACK"};
      for (int i = 0; i < 6; i++) {
        opts[i].name = NAMES[i];
        opts[i].boxCount = 2;
        opts[i].box[0] = (struct pd_layout_box){0, 0, 1000, 1000, PD_PART_COMPANION};
        opts[i].box[1] = (struct pd_layout_box){(short)(100 * i), 200, 500, 600, PD_PART_GAME};
      }
      struct pd_menu page;
      pd_menu_init(&page, "COMPANION VIEW", NULL, 0);
      page.hint = "Where the game, the companion and the panels go on the screen.";
      struct settings_view bv;
      memset(&bv, 0, sizeof bv);
      bv.menu = &page;
      bv.cased = settings_view_case;
      bv.bare = true;
      settings_view_draw(u, &l, W, H, &bv);
      assert(bv.body.w > 0 && bv.body.h > 0 && bv.body.x >= 0 && bv.body.y >= 0);
      assert(bv.body.x + bv.body.w <= W && bv.body.y + bv.body.h <= H);
      struct layout_view lv = {.options = opts, .count = 6, .current = 0, .selected = 5, .pressed = -1, .cased = settings_view_case};
      layout_view_draw(u, &l, W, H, bv.body, &lv);
      SDL_RenderPresent(r);
      int drawn = 0;
      for (int i = 0; i < 6; i++)
        if (lv.tiles[i][2] > 0) {
          drawn++;
          assert(lv.tiles[i][0] >= bv.body.x - 1 && lv.tiles[i][1] + lv.tiles[i][3] <= bv.body.y + bv.body.h + 1);
          assert(pd_layout_picker_hit((const int (*)[4])lv.tiles, 6, lv.tiles[i][0] + lv.tiles[i][2] / 2,
                                      lv.tiles[i][1] + lv.tiles[i][3] / 2) == i);
        }
      if (drawn != 6)
        fprintf(stderr, "%dx%d %s: %d of 6 layout tiles shown (%d a row)\n", W, H, app_theme_name(THEMES[t]), drawn, lv.cols);
      assert(drawn == 6 && lv.tiles[5][2] > 0);
      if (shots) {
        char path[512];
        snprintf(path, sizeof path, "%s/layout-%s-%dx%d.png", shots, app_theme_name(THEMES[t]), W, H);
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
  puts("settings view ok");
  return 0;
}

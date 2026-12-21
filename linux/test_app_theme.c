/* APP THEME (app_theme.h): every theme's game list draws, keeps the picked game in view, hands its art to the host
 * inside the canvas, and finds the tile, tab and bar button a tap lands on; the D-pad reaches the bar and comes back;
 * the menus wear the theme's windows. PD_THEME_SHOTS=<dir> writes a PNG of each theme, light and dark, at a few
 * canvas sizes (the art wells stay as their title cards: no box art here). */
#include "app_theme.h"
#include "companion_skin.h"
#include "pd_game.h"
#include "game_grid.h"
#include "../3ds/desktop/pd_png.h"
#include "pd_settings.h"
#include "pd_style.h"
#include "wing_look.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const struct game_grid_item ITEMS[] = {
    {"Mossleaf Quest", "v1.2", 0, true, false, 1, NULL, 0},  {"Ember Trail", "", 0, false, false, 2, NULL, 0},
    {"Tidal Crown", "v3.0.1", 0, true, false, 3, NULL, 0},   {"Pocket Meadow", "", 1, false, false, 1, NULL, 0},
    {"Pixel Grove", "", 2, true, false, 3, NULL, 0},         {"Twin Rivers", "", 3, false, false, 1, NULL, 0},
    {"Starlit Route Deluxe Edition", "v2", 0, true, false, 2, NULL, 0},
    {"Glimmer Cave", "", 0, true, false, 1, NULL, 0},        {"Frostpeak Saga", "", 4, true, false, 3, NULL, 0},
    {"Duskwood", "", 0, false, false, 1, NULL, 0},           {"Coral Bay", "", 0, true, false, 2, NULL, 0},
    {"Ashen Spire", "", 1, true, false, 1, NULL, 0},
};
#define N (int)(sizeof ITEMS / sizeof *ITEMS)
static const char *BAR[] = {"SEARCH", "SORT: A-Z", "SYNC BOX ART", "GAME FOLDERS", "SETTINGS", GAME_GRID_ICON_MOON};
static const int GLYPHS[] = {GAME_GRID_GLYPH_SEARCH, GAME_GRID_GLYPH_SORT, GAME_GRID_GLYPH_SYNC,
                             GAME_GRID_GLYPH_FOLDER, GAME_GRID_GLYPH_GEAR, GAME_GRID_GLYPH_THEME};
static const char *TABS[] = {"ALL 12", "GBA 7", "GBC 2", "GB 1", "NDS 1", "PC 1"};

static void setup(struct game_grid *g, int theme) {
  game_grid_init(g, ITEMS, N);
  g->theme = app_theme_get(theme);
  g->bar = BAR;
  g->barCount = 6;
  g->barGlyphs = GLYPHS;
  g->title = "PokeDaisy";
  g->hint = "A PLAY  X OPTIONS  Y SETTINGS  LB/RB COLLECTION  B QUIT";
  g->tabs = TABS;
  g->tabCount = 6;
  g->tabKeys[0] = "LB";
  g->tabKeys[1] = "RB";
  g->clock = "9:41 PM";
  g->battery = 76;
}

static void check(int theme, bool dark, int w, int h, const char *shots) {
  const int style = app_theme_get(theme)->style; // the layout and drawing it borrows (STICKER: SHOWCASE's)
  struct pd_settings s;
  pd_settings_defaults(&s);
  s.darkMode = dark;
  pd_look_apply(NULL, &s);
  app_theme_menus(theme);
  static uint32_t px[1920 * 1080];
  struct pd_canvas c;
  pd_canvas_init(&c, w, h, px);
  struct game_grid g;
  setup(&g, theme);
  game_grid_draw(&g, &c);
  // A move along: the picked game stays in view and its art goes inside the canvas.
  for (int i = 0; i < 9; i++)
    game_grid_move(&g, style == APP_THEME_RETRO ? 0 : 1, style == APP_THEME_RETRO ? 1 : 0);
  assert(g.selected == 9);
  game_grid_draw(&g, &c);
  bool seen = false;
  for (int i = 0; i < g.artCount; i++) {
    const struct game_grid_art *a = &g.art[i];
    assert(a->index >= 0 && a->index < N && a->w > 0 && a->h > 0);
    assert(a->clipW > 0 && a->clipH > 0 && a->clipX >= 0 && a->clipX + a->clipW <= w);
    if (a->index == g.selected) {
      seen = true;
      int mx = a->x + a->w / 2, my = a->y + a->h / 2;
      assert(mx >= 0 && mx < w && my >= 0 && my < h);
      if (style != APP_THEME_RETRO) // RETRO's art is the preview; its list rows are what a tap picks
        assert(game_grid_tile_at(&g, mx, my) == g.selected);
    }
  }
  assert(seen);
  // A tap on a bar button and on a tab.
  for (int i = 0; i < g.barCount; i++) {
    int b;
    game_grid_touch(&g, g.barX[i] + g.barW[i] / 2, g.barY + g.barH / 2, true, &b);
    game_grid_touch(&g, g.barX[i] + g.barW[i] / 2, g.barY + g.barH / 2, false, &b);
    assert(b == i);
  }
  game_grid_touch(&g, g.tabX[2] + g.tabW[2] / 2, g.tabY + g.tabH / 2, true, &(int){0});
  game_grid_touch(&g, g.tabX[2] + g.tabW[2] / 2, g.tabY + g.tabH / 2, false, &(int){0});
  assert(g.tappedTab == 2);
  // To the bar and back.
  int toBar = style == APP_THEME_CAROUSEL ? 1 : -1;
  for (int i = 0; i < N; i++) // the list and the grid climb a row at a time
    game_grid_move(&g, 0, toBar);
  assert(g.focus == GAME_GRID_BAR);
  game_grid_move(&g, -1, 0);
  assert(g.barSelected == 5);
  game_grid_draw(&g, &c);
  game_grid_move(&g, 0, -toBar);
  assert(g.focus == GAME_GRID_TILES);
  // The wheel scrolls without moving the pick, and stays in range.
  int sel = g.selected;
  game_grid_scroll(&g, 100000);
  game_grid_scroll(&g, -100000);
  assert(g.selected == sel && g.scrollY == 0);
  if (theme != APP_THEME_CLASSIC) // the menus wear the theme's windows
    assert(pd_cur->listFill != pd_themes[0].look[dark].listFill);
  if (shots) {
    char path[512];
    g.follow = true;
    g.selected = 3;
    game_grid_draw(&g, &c);
    snprintf(path, sizeof path, "%s/%s-%s-%dx%d.png", shots, app_theme_name(theme), dark ? "dark" : "light", w, h);
    assert(pd_png_write(path, w, h, px));
  }
}

int main(void) {
  const char *shots = getenv("PD_THEME_SHOTS");
  assert(!strcmp(app_theme_name(APP_THEME_SHOWCASE), "SHOWCASE"));
  assert(app_theme_get(99) == app_theme_get(APP_THEME_CLASSIC));
  assert(!strcmp(app_theme_name(APP_THEME_NIGHT), "NIGHT TRAIL"));
  for (int t = 0; t < APP_THEMES; t++) // every theme borrows one of the first four's drawing
    assert(app_themes[t].id == t && app_themes[t].style >= APP_THEME_CLASSIC && app_themes[t].style <= APP_THEME_RETRO);
  static const int SIZES[][2] = {{640, 360}, {480, 270}, {960, 540}, {512, 384}};
  for (int t = 0; t < APP_THEMES; t++)
    for (int d = 0; d < 2; d++)
      for (int s = 0; s < 4; s++)
        check(t, d, SIZES[s][0], SIZES[s][1], shots);
  // An empty list draws its words.
  struct game_grid g;
  static uint32_t px[640 * 360];
  struct pd_canvas c;
  pd_canvas_init(&c, 640, 360, px);
  for (int t = 0; t < APP_THEMES; t++) {
    setup(&g, t);
    g.count = 0;
    game_grid_draw(&g, &c);
    assert(g.artCount == 0);
    game_grid_move(&g, 0, app_theme_get(t)->style == APP_THEME_CAROUSEL ? 1 : -1);
    assert(g.focus == GAME_GRID_BAR);
  }
  // The companion in the APP THEME's cards (companion_skin.h): only the three new looks have a skin; its frames keep
  // the pixel windows' widths; THE LOOK'S wears it in a game, a picked THEME or the library doesn't.
  assert(!companion_skin(APP_THEME_CLASSIC) && !companion_skin(APP_THEME_RETRO));
  static struct pd_game game; // no cfg: a GBA game's windows, not a Game Boy game's
  for (int t = APP_THEME_STICKER; t <= APP_THEME_NIGHT; t++) {
    const struct pd_skin *sk = companion_skin(t);
    assert(sk && sk == companion_skin(t));
    for (int d = 0; d < 2; d++) {
      const struct pd_look *l = &sk->look[d];
      int tw = 0, lw = 0;
      for (int i = 0; i < l->titleCount; i++)
        tw += l->title[i].width;
      for (int i = 0; i < l->listCount; i++)
        lw += l->list[i].width;
      assert(tw == 3 && lw == 7);
      assert(l->label != l->listFill && l->rowSelected != l->listFill);
    }
    struct pd_settings st;
    pd_settings_defaults(&st);
    st.appTheme = t;
    pd_skin = sk;
    pd_look_apply(&game, &st);
    assert(pd_skinned && pd_modern && pd_cur == &sk->look[0]);
    // The wings on BACKGROUND DARK / BLACK: light text on their near black card in every theme, light or dark.
    for (int d = 0; d < 2; d++) {
      st.darkMode = d;
      pd_look_apply(&game, &st);
      for (int b = POCKET_BACKGROUND_BLACK; b <= POCKET_BACKGROUND_DARK; b++) {
        struct pocket_wing_look wl;
        pocket_wing_look_begin(b, &wl);
        assert(pd_cur->listFill == pocket_backdrop_for(b).card);
        assert(pocket_wing_luma(pd_cur->label) > 0.5f && pocket_wing_luma(pd_cur->titleText) > 0.5f);
        pocket_wing_look_end(&wl);
        assert(pd_cur == &sk->look[d]);
      }
    }
    st.darkMode = false;
    pd_look_apply(&game, &st);
    pd_look_apply(NULL, &st);
    assert(!pd_skinned);
    st.theme = pd_themes[0].id;
    pd_look_apply(&game, &st);
    assert(!pd_skinned && !pd_modern);
  }
  assert(companion_skin(APP_THEME_STICKER)->shadow != PD_NO_SHADOW && companion_skin(APP_THEME_NIGHT)->shadow == PD_NO_SHADOW);
  pd_skin = NULL;
  puts("app theme ok");
  return 0;
}

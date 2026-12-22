/* HOME (home_screen.h) and the UI kit (ui_kit.h): the focus moves, taps find what was drawn, and a sample screen is
 * drawn by SDL's software renderer in each new look. PD_HOME_SHOTS=<dir> writes them as PNGs to look at. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_theme.h"
#include "home_screen.h"
#include "launch_splash.h"
#include "../3ds/desktop/pd_png.h"

static struct home_game GAMES[] = {
    {"Emerald Extended Cut", "GBA", NULL, 0x2F7A55, 0x7FE0A8, {"Hard", "QoL", "New story", "Big dex"}, {1, 2, 3, 4}, false},
    {"Heartfelt Gold", "NDS", NULL, 0xA07A1F, 0xF2D06B, {"QoL", "Vanilla+"}, {2, 2}, false},
    {"Tourmaline", "GBA", NULL, 0x7A2F6A, 0xE08AD0, {"Fakemon", "New story"}, {4, 3}, false},
    {"Mythic Silver", "NDS", NULL, 0x4B5A73, 0xC8D6EA, {"Hard"}, {1}, false},
    {"Saiph", "GBA", NULL, 0x2F4F7A, 0x8AB8E8, {"Mixed", "Open world"}, {4, 3}, false},
    {"Crestfall", "GBA", NULL, 0x6A3A2A, 0xE09A6B, {"Hard"}, {1}, false},
    {"Starlit Isles", "GB", NULL, 0x2A5A6A, 0x8AD8E0, {"Short"}, {0}, false},
    {"Lantern Road", "PC", NULL, 0x5A4A2A, 0xE0C88A, {"Fakemon"}, {4}, false},
};
#define NGAMES (int)(sizeof GAMES / sizeof GAMES[0])

static void sample(struct home_model *m) {
  memset(m, 0, sizeof *m);
  m->games = GAMES, m->gameCount = NGAMES, m->hero = 0;
  snprintf(m->meta, sizeof m->meta, "Keep playing · GBA romhack · v1.2");
  snprintf(m->about, sizeof m->about, "A longer, harder run through a familiar region, with new story scenes, more "
                                      "trainers and modern fixes such as running indoors.");
  snprintf(m->where, sizeof m->where, "Route 119 · 21 h 40 m · 5 of 8 badges");
  m->progress = 0.62f;
  m->slotsShown = true;
  const char *a[3][3] = {{"Slot 1", "Route 119 · 5 badges", "21 h 40 m · today"},
                         {"Slot 2", "Nuzlocke · 2 badges", "6 h 05 m · last week"},
                         {"Slot 3", "Empty", "Start a new game here"}};
  for (int i = 0; i < 3; i++) {
    snprintf(m->slots[i].name, sizeof m->slots[i].name, "%s", a[i][0]);
    snprintf(m->slots[i].line1, sizeof m->slots[i].line1, "%s", a[i][1]);
    snprintf(m->slots[i].line2, sizeof m->slots[i].line2, "%s", a[i][2]);
  }
  m->slots[2].empty = true;
  struct home_shelf *s = &m->shelves[0];
  snprintf(s->title, sizeof s->title, "Keep playing");
  snprintf(s->why, sizeof s->why, "4 in progress");
  for (int i = 0; i < NGAMES; i++)
    s->games[s->count++] = (i + 1) % NGAMES;
  s = &m->shelves[1];
  snprintf(s->title, sizeof s->title, "Game Boy Advance");
  snprintf(s->why, sizeof s->why, "4 games");
  for (int i = 0; i < NGAMES; i++)
    if (!strcmp(GAMES[i].console, "GBA"))
      s->games[s->count++] = i;
  m->shelfCount = 2;
  m->hint = "A Play · X Options · Y Settings · SELECT View";
}

int main(void) {
  // Shown names drop a leading "Pokemon" and nothing else.
  assert(!strcmp(home_short_name("Pokemon - Emerald"), "Emerald"));
  assert(!strcmp(home_short_name("Pok\xc3\xa9mon Gaia"), "Gaia"));
  assert(!strcmp(home_short_name("POKEMON_Radical Red"), "Radical Red"));
  assert(!strcmp(home_short_name("Pokemon"), "Pokemon"));
  assert(!strcmp(home_short_name("Pokemonia Quest"), "Pokemonia Quest"));
  assert(!strcmp(home_short_name("firered-hack"), "firered-hack"));
  struct home_model m;
  sample(&m);
  // Focus: shelves, up into the Play bar, up into the slots, and back.
  assert(m.focus == HOME_FOCUS_SHELF && home_focused_game(&m) == 1);
  assert(home_move(&m, 1, 0) && home_focused_game(&m) == 2);
  assert(!home_move(&m, -1, 0) || m.index == 0);
  assert(home_move(&m, 0, 1) && m.shelf == 1);
  assert(!home_move(&m, 0, 1)); // the last shelf
  assert(home_move(&m, 0, -1) && m.shelf == 0);
  assert(home_move(&m, 0, -1) && m.focus == HOME_FOCUS_BAR && m.bar == HOME_BAR_PLAY);
  assert(home_move(&m, 1, 0) && m.bar == HOME_BAR_EDIT);
  assert(home_move(&m, 0, -1) && m.focus == HOME_FOCUS_SLOTS && m.slot == 0);
  assert(home_move(&m, 1, 0) && m.slot == 1);
  // Up from the slots: the controls (View, Sort, Group, Filter), the open view's switch first; down again.
  assert(home_move(&m, 0, -1) && m.focus == HOME_FOCUS_CONTROLS && m.control == HOME_VIEW_SHELVES);
  assert(home_move(&m, 1, 0) && m.control == 1 && home_move(&m, 1, 0) && home_move(&m, 1, 0) &&
         m.control == HOME_CONTROL_SORT && home_move(&m, 1, 0) && home_move(&m, 1, 0) && !home_move(&m, 1, 0));
  assert(home_move(&m, 0, 1) && m.focus == HOME_FOCUS_SLOTS);
  assert(home_move(&m, 0, 1) && m.focus == HOME_FOCUS_BAR);
  assert(home_move(&m, 0, 1) && m.focus == HOME_FOCUS_SHELF);
  // GRID: steps by columns once drawn; LIST: up / down, right to the Play bar and left back.
  sample(&m);
  m.view = HOME_VIEW_GRID, m.columns = 3, m.pick = 0;
  assert(home_focused_game(&m) == 0);
  assert(home_move(&m, 1, 0) && m.pick == 1 && home_move(&m, 0, 1) && m.pick == 4);
  assert(home_move(&m, 0, 1) && m.pick == 7 && !home_move(&m, 0, 1));
  assert(!home_move(&m, 1, 0) && home_move(&m, 0, -1) && m.pick == 4);
  m.view = HOME_VIEW_LIST, m.pick = 0;
  assert(home_move(&m, 0, -1) && m.focus == HOME_FOCUS_CONTROLS && home_move(&m, 0, 1) && m.focus == HOME_FOCUS_SHELF);
  assert(home_move(&m, 0, 1) && home_focused_game(&m) == 1);
  assert(home_move(&m, 1, 0) && m.focus == HOME_FOCUS_BAR && m.bar == HOME_BAR_PLAY);
  assert(home_move(&m, -1, 0) && m.focus == HOME_FOCUS_SHELF && m.pick == 1);
  // Groups: a header over each, folding one leaves its games out; GRID moves by rows of the group.
  {
    static const int ORDER[] = {1, 2, 4, 6, 0, 3, 5, 7};
    sample(&m);
    m.view = HOME_VIEW_GRID, m.columns = 3, m.order = ORDER, m.orderCount = NGAMES;
    m.sectionCount = 2;
    snprintf(m.sections[0].title, sizeof m.sections[0].title, "Game Boy Advance");
    m.sections[0].first = 0, m.sections[0].count = 4;
    snprintf(m.sections[1].title, sizeof m.sections[1].title, "Other");
    m.sections[1].first = 4, m.sections[1].count = 4;
    int it[HOME_ITEMS];
    assert(home_items(&m, it, HOME_ITEMS) == NGAMES + 2 && it[0] == -1 && it[5] == -2);
    m.pick = 0;
    assert(home_focused_game(&m) == -1 && home_focused_section(&m) == 0);
    assert(home_move(&m, 0, 1) && home_focused_game(&m) == 1); // the header, then its first row
    assert(home_move(&m, 0, 1) && home_focused_game(&m) == 6); // the row of one under it
    assert(home_move(&m, 0, 1) && home_focused_section(&m) == 1 && home_move(&m, 0, 1) && home_focused_game(&m) == 0);
    assert(home_item_of_game(&m, 3) == 7);
    m.sections[0].collapsed = true;
    assert(home_items(&m, it, HOME_ITEMS) == 6 && home_item_of_game(&m, 2) == 0); // folded: its header
  }
  // Looks: the three new ones are new; each has its own face.
  struct uk_look l;
  assert(uk_look_is_new(APP_THEME_STICKER) && !uk_look_is_new(APP_THEME_CLASSIC));
  uk_look_for(APP_THEME_HANDHELD, false, &l);
  assert(l.face == UK_FACE_PIXELIFY && l.panel);
  uk_look_for(APP_THEME_NIGHT, true, &l);
  assert(l.face == UK_FACE_OUTFIT && l.page == 0x13110E && l.dimArt);
  const char *shots = getenv("PD_HOME_SHOTS");
  static const int SIZES[][2] = {{1280, 800}, {1920, 1080}, {1280, 720}, {1920, 1200}, {2560, 1600}};
  static const int THEMES[] = {APP_THEME_STICKER, APP_THEME_HANDHELD, APP_THEME_NIGHT};
  for (int z = 0; z < 5; z++) {
    int W = SIZES[z][0], H = SIZES[z][1];
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
    assert(s && r);
    struct ukit *u = uk_open(r);
    assert(u);
    // Text: the fonts load and measure; a long line is cut to fit.
    assert(uk_text_width(u, UK_FACE_FREDOKA, true, 20, "Ropeaway") > 40);
    assert(uk_text_width(u, UK_FACE_PIXELIFY, false, 20, "Pokémon") > uk_text_width(u, UK_FACE_PIXELIFY, false, 20, "Pok"));
    SDL_Texture *logo = splash_logo(r);
    // Box art for two of the games: a striped picture, 3:4.
    SDL_Surface *pic = SDL_CreateRGBSurfaceWithFormat(0, 90, 120, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; y < 120; y++)
      for (int x = 0; x < 90; x++)
        ((uint32_t *)pic->pixels)[y * 90 + x] = (x + y) / 10 % 2 ? 0xFF3050A0 : 0xFFF0E0C0;
    SDL_Texture *art = SDL_CreateTextureFromSurface(r, pic);
    SDL_FreeSurface(pic);
    GAMES[1].art = GAMES[4].art = art;
    static const char *const TABS[] = {"All 8", "GBA 4", "NDS 2", "GB 1", "RPG 1"};
    static const char *const VIEW_NAME[] = {"", "-grid", "-list", "-list-grouped", "-sheet", "-filter", "-carts"};
    static const int ORDER[] = {1, 2, 4, 6, 0, 3, 5, 7};
    for (int v = 0; v < 7; v++) // 3: LIST grouped, 4: SHELVES with the sheet open, 5: FILTER's tall sheet, 6: CARTRIDGES
    for (int t = 0; t < 3; t++) {
      sample(&m);
      snprintf(m.sortLabel, sizeof m.sortLabel, "Sort: Name, A to Z");
      snprintf(m.sortShort, sizeof m.sortShort, "Sort: Name");
      snprintf(m.groupLabel, sizeof m.groupLabel, "Group: %s", v == 3 ? "Platform" : "None");
      snprintf(m.filterLabel, sizeof m.filterLabel, "Filter");
      m.shelves[0].showAll = m.shelves[1].showAll = 1;
      if (v >= 3) {
        static const char *const SORTS[] = {"Name", "Recently played", "Platform", "Play order", "Difficulty", "Date added"};
        static const char *const GROUPS[] = {"None", "Platform", "Type", "Region", "Status"};
        static const char *const TAGS[] = {"Any", "Original 3", "Romhack 4", "Fan game 1", "Hard 2", "Fakemon 2", "New story 3"};
        m.sheetRowCount = 5;
        m.sheet[0] = (struct home_sheet_row){"Sort by", 6, {0}, {0}};
        m.sheet[1] = (struct home_sheet_row){"Order", 2, {"A to Z", "Z to A"}, {true}};
        m.sheet[2] = (struct home_sheet_row){"Group by", 5, {0}, {0}};
        m.sheet[3] = (struct home_sheet_row){"Only show games tagged", 7, {0}, {0}};
        m.sheet[4] = (struct home_sheet_row){NULL, 1, {"Done"}, {true}};
        for (int i = 0; i < 6; i++)
          m.sheet[0].chips[i] = SORTS[i];
        for (int i = 0; i < 5; i++)
          m.sheet[2].chips[i] = GROUPS[i];
        for (int i = 0; i < 7; i++)
          m.sheet[3].chips[i] = TAGS[i];
        m.sheet[0].on[0] = m.sheet[2].on[1] = m.sheet[3].on[4] = true;
      }
      if (v == 5) { // FILTER: more rows than fit, the focus on the last: it scrolls
        static const char *const WORDS[] = {"Emerald 39", "FireRed 34", "Crystal 4", "HeartGold 4", "Ruby 3",
                                            "Black 2 3",  "Platinum 2", "Yellow 1",  "White 2 1",   "Diamond 1"};
        m.sheetTitle = "Filter";
        m.sheetRowCount = 12;
        for (int i = 0; i < 11; i++) {
          m.sheet[i] = (struct home_sheet_row){"Built on", 10, {0}, {0}};
          for (int c = 0; c < 10; c++)
            m.sheet[i].chips[c] = WORDS[c];
        }
        m.sheet[11] = (struct home_sheet_row){NULL, 2, {"Done", "Clear all"}, {true}};
        m.sheetRow = 11, m.sheetChip = 0;
      }
      if (v == 3) {
        m.order = ORDER, m.orderCount = NGAMES, m.sectionCount = 2;
        snprintf(m.sections[0].title, sizeof m.sections[0].title, "Game Boy Advance");
        m.sections[0].first = 0, m.sections[0].count = 4;
        snprintf(m.sections[1].title, sizeof m.sections[1].title, "Nintendo DS");
        m.sections[1].first = 4, m.sections[1].count = 4;
      }
      if (v == 4)
        m.sheetOpen = true, m.sheetRow = 2, m.sheetChip = 1;
      if (v == 5)
        m.sheetOpen = true;
      m.logo = logo;
      if (t == 1 && !v)
        m.focus = HOME_FOCUS_BAR;
      int view = v == 3 ? HOME_VIEW_LIST : v >= 4 ? HOME_VIEW_SHELVES : v;
      m.carts = v == 6; // SHELF LOOK: CARTRIDGES, one game a 3DS card for its tab
      GAMES[3].console = v == 6 ? "3DS" : "NDS";
      if (v == 6)
        m.focus = HOME_FOCUS_SHELF, m.shelf = 0, m.index = 1;
      m.view = view, m.pick = 2, m.tabs = TABS, m.tabCount = 5; // COLLECTIONS in every view (a row over the shelves)
      if (view)
        m.hero = 2;
      uk_look_for(THEMES[t], false, &l);
      for (int f = 0; f < 6; f++) // a few frames: the scroll settles
        home_draw(u, &l, W, H, &m);
      SDL_RenderPresent(r);
      const uint32_t *px = s->pixels;
      // The page shows in the gap under the bar, and something was drawn to tap.
      assert(m.hitCount > 10);
      const struct home_hit *h = home_hit_at(&m, m.hits[m.hitCount - 1].r.x + 2, m.hits[m.hitCount - 1].r.y + 2);
      int controls = 0, views = 0, chips = 0, sections = 0;
      for (int i = 0; i < m.hitCount; i++)
        controls += m.hits[i].kind == HOME_HIT_CONTROL, views += m.hits[i].kind == HOME_HIT_VIEW,
            chips += m.hits[i].kind == HOME_HIT_CHIP, sections += m.hits[i].kind == HOME_HIT_SECTION;
      assert(views == 3 && controls == 3); // the switch and Sort, Group, Filter, in every view
      if (v == 4) { // the sheet over it all: its chips last
        assert(h && h->kind == HOME_HIT_CHIP && chips == 6 + 2 + 5 + 7 + 1);
      } else if (v == 5) { // scrolled: Done and Clear all drawn last, the first row gone by
        assert(m.sheetScroll > 0 && h && h->kind == HOME_HIT_CHIP && h->a == 11 && h->b == 1);
        for (int i = 0; i < m.hitCount; i++)
          assert(m.hits[i].kind != HOME_HIT_CHIP || m.hits[i].a > 0);
      } else if (v == 3) {
        assert(h && h->kind == HOME_HIT_BAR && sections >= 2);
      } else
        assert(h && (h->kind == (view == HOME_VIEW_LIST ? HOME_HIT_BAR : view ? HOME_HIT_PICK : HOME_HIT_GAME) ||
                     (!view && h->kind == HOME_HIT_SHOWALL)));
      if (v >= 3 && v < 6)
        ;
      else if (view) { // every game drawn (8 fit), and a tab to tap
        int picks = 0, tabs = 0;
        for (int i = 0; i < m.hitCount; i++)
          picks += m.hits[i].kind == HOME_HIT_PICK, tabs += m.hits[i].kind == HOME_HIT_TAB;
        assert(picks == NGAMES && tabs >= 3);
      } else { // SHELVES: the collections too, and covers still drawn under the hero
        int covers = 0, tabs = 0;
        for (int i = 0; i < m.hitCount; i++)
          covers += m.hits[i].kind == HOME_HIT_GAME, tabs += m.hits[i].kind == HOME_HIT_TAB;
        assert(tabs >= 3 && covers >= 3);
      }
      if (l.theme == APP_THEME_STICKER && v < 4) { // between the page's top and bottom colours
        uint32_t c = px[(int)(uk_em(W, H) * 3.2f) * W + 4];
        assert((c >> 8 & 255) >= 0xDD && (c >> 8 & 255) <= 0xE7);
      }
      if (shots) {
        char path[512];
        snprintf(path, sizeof path, "%s/home%s-%s-%dx%d.png", shots, VIEW_NAME[v], app_theme_name(THEMES[t]), W, H);
        uint32_t *rgb = malloc((size_t)W * H * 4);
        for (int i = 0; i < W * H; i++)
          rgb[i] = px[i] & 0xFFFFFF;
        assert(pd_png_write(path, W, H, rgb));
        free(rgb);
      }
    }
    if (logo)
      SDL_DestroyTexture(logo);
    SDL_DestroyTexture(art);
    GAMES[1].art = GAMES[4].art = NULL;
    uk_close(u);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(s);
  }
  puts("home screen ok");
  return 0;
}

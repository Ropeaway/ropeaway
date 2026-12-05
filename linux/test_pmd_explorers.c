/* GPL-3.0, see ../NOTICE. Mystery Dungeon: Explorers of Sky / Time / Darkness on the desktop's DS companion (pd_pmd.h,
 * pd_ui_pmd.c): the carts told by their header, Sky's team in town and on a floor (sorted by team index, foes left out),
 * the floor through its tile pointers, the bag, money and play time, Sky's three boards, Time's European statics, each
 * game's own names, and the tabs drawn from the read. PD_PMD_SHOTS=<dir> writes them as PNGs. */
#include "pd_game.h"
#include "pd_pmd.h"
#include "../3ds/desktop/pd_png.h"
#include "pd_settings.h"
#include "pd_snapshot.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A pretend DS main RAM (0x02000000-0x023FFFFF).
static uint8_t ram[0x400000];
static bool read_mem(void *ctx, uint32_t a, void *out, size_t n) {
  (void)ctx;
  if (a < 0x02000000 || a - 0x02000000 + n > sizeof ram)
    return false;
  memcpy(out, ram + (a - 0x02000000), n);
  return true;
}
static uint8_t *at(uint32_t a) { return ram + (a - 0x02000000); }
static void u16(uint32_t a, int v) { at(a)[0] = (uint8_t)v, at(a)[1] = (uint8_t)(v >> 8); }
static void u32(uint32_t a, uint32_t v) {
  for (int i = 0; i < 4; i++)
    at(a)[i] = (uint8_t)(v >> (8 * i));
}

// Sky's statics (pd_pmd.c's SKY) and where this test puts what they point at.
#define SKY_DUNGEON_PTR 0x02353538
#define SKY_TEAM_PTR 0x020B0A48
#define SKY_BAG_PTR 0x022A3BA8
#define SKY_MONEY 0x022A4BB8
#define SKY_SAVINGS 0x022A4BC4
#define SKY_SECONDS 0x022AB694
#define SKY_TEAM_NAME 0x022AB918
#define SKY_MISSIONS_PTR (0x020B0A60 + 0x18)
#define TABLE 0x02100000
#define BAG 0x02110000
#define MISSIONS 0x02120000
#define DUNGEON 0x02200000
#define TILES 0x02230000
#define ENTITIES 0x02240000

// A struct team_member in the main roster (104 bytes at the table's +0x936C).
static void member(uint32_t table, int rosterOff, int level, int i, int species, const char *name, int move, int item) {
  uint32_t m = table + rosterOff + i * 104;
  at(m)[0] = 1;
  at(m + level)[0] = (uint8_t)(10 + i);
  u16(m + 0x06, 50 + i);
  u16(m + 0x0C, species);
  u16(m + 0x0E, 30);
  u16(m + 0x10, 40);
  u32(m + 0x18, 4321);
  at(m + 0x1C)[0] = 1;
  u16(m + 0x1C + 4, move);
  at(m + 0x1C + 6)[0] = 15;
  if (item) {
    at(m + 0x3E)[0] = 1;
    u16(m + 0x3E + 4, item);
  }
  memcpy(at(m + 0x5E), name, strlen(name));
}

static void mission(uint32_t a, int type, int client, int target, int item, int reward, int rewardItem) {
  at(a)[0] = 1;
  at(a + 1)[0] = (uint8_t)type;
  at(a + 4)[0] = 1; // Beach Cave
  at(a + 5)[0] = 3;
  u16(a + 0x0E, client);
  u16(a + 0x10, target);
  u16(a + 0x14, item);
  at(a + 0x16)[0] = (uint8_t)reward;
  u16(a + 0x18, rewardItem);
}

static void sky_town(void) {
  memset(ram, 0, sizeof ram);
  u32(SKY_TEAM_PTR, TABLE);
  u32(SKY_BAG_PTR, BAG);
  u32(SKY_MISSIONS_PTR, MISSIONS);
  member(TABLE, 0x936C, 0x02, 0, 4, "Ember", 1, 0);
  member(TABLE, 0x936C, 0x02, 1, 7, "", 2, 2);
  // Two items in the bag, a pile of 5 and one; an empty slot between.
  at(BAG)[0] = 1;
  u16(BAG + 2, 5);
  u16(BAG + 4, 1);
  at(BAG + 12)[0] = 1;
  u16(BAG + 12 + 4, 3);
  u32(SKY_MONEY, 1234);
  u32(SKY_SAVINGS, 5678);
  u32(SKY_SECONDS, 3 * 3600 + 4 * 60 + 5);
  memcpy(at(SKY_TEAM_NAME), "Pok\xE9", 4);
  mission(MISSIONS + 0x100, 0, 10, 10, 0, 0, 0);    // the Job List: rescue the client
  mission(MISSIONS, 6, 13, 0, 4, 3, 5);             // the board: find an item, an item + ??
  mission(MISSIONS + 0x200, 9, 16, 0, 8, 1, 0);     // the outlaws: get an item back, money + ??
  mission(MISSIONS + 0x200 + 0x20, 10, 19, 20, 0, 4, 0); // arrest
}

// An entity on the floor at (x, y), its monster info at info.
static void entity(int k, uint32_t e, uint32_t info, int species, int index, bool leader, bool foe, int x, int y) {
  u32(DUNGEON + 0x12B28 + 0x50 + k * 4, e);
  u32(e, 1); // ENTITY_MONSTER
  u16(e + 4, x);
  u16(e + 6, y);
  u32(e + 0xB4, info);
  u16(info + 0x02, species);
  at(info + 0x06)[0] = foe;
  at(info + 0x07)[0] = leader;
  at(info + 0x0A)[0] = (uint8_t)(20 + index);
  u16(info + 0x0C, index);
  u16(info + 0x0E, 77);
  u16(info + 0x10, 25);
  u16(info + 0x12, 30);
  u16(info + 0x16, 5);
  u32(info + 0x20, 999);
  at(info + 0x62)[0] = 1;
  u16(info + 0x62 + 4, 6);
  at(info + 0x124)[0] = 1;
  u16(info + 0x124 + 4, 3);
  at(info + 0x124 + 6)[0] = 9;
  u16(info + 0x146, 80);
  u16(info + 0x14A, 100);
}

static void sky_dungeon(void) {
  sky_town();
  u32(SKY_DUNGEON_PTR, DUNGEON);
  at(DUNGEON + 0x748)[0] = 4; // a dungeon whose stairs go up
  at(DUNGEON + 0x749)[0] = 2;
  // A 3x3 room the team has walked (terrain NORMAL, visited) at (10..12, 5..7), the stairs in its corner, water beside.
  for (int y = 0; y < 32; y++)
    for (int x = 0; x < 56; x++) {
      uint32_t t = TILES + (y * 56 + x) * 0x14;
      u32(DUNGEON + 0xD2E4 + (y * 56 + x) * 4, t);
      bool room = x >= 10 && x <= 12 && y >= 5 && y <= 7, water = x == 13 && y == 6;
      if (room || water) {
        u16(t, (room ? 1 : 2) | (x == 12 && y == 7 ? 0x200 : 0));
        u16(t + 2, 2);
      }
    }
  // Listed partner first, then a foe, then the leader: read back in team order without the foe.
  entity(0, ENTITIES, ENTITIES + 0x1000, 7, 1, false, false, 11, 6);
  entity(1, ENTITIES + 0x200, ENTITIES + 0x2000, 19, 0, false, true, 12, 6);
  entity(2, ENTITIES + 0x400, ENTITIES + 0x3000, 4, 0, true, false, 10, 5);
}

static void test_carts(void) {
  bool eu = true;
  assert(pd_pmd_explorers_cart("C2SE", 0, &eu) == PD_PMD_SKY && !eu);
  assert(pd_pmd_explorers_cart("YFTE", 0, &eu) == PD_PMD_TIME && !eu);
  assert(pd_pmd_explorers_cart("YFYE", 0, &eu) == PD_PMD_DARKNESS && !eu);
  assert(pd_pmd_explorers_cart("YFTP", 0, &eu) == PD_PMD_TIME && eu);
  assert(pd_pmd_explorers_cart("YFYP", 0, &eu) == PD_PMD_DARKNESS && eu);
  assert(pd_pmd_explorers_cart("C2SE", 1, &eu) == PD_PMD_RED && !eu); // another revision: unknown statics
  assert(pd_pmd_explorers_cart("C2SJ", 0, NULL) == PD_PMD_RED);
  assert(pd_pmd_explorers_cart("CPUE", 0, NULL) == PD_PMD_RED);
}

static void test_names(void) {
  // Each game's own lists: Sky and Time / Darkness have far more species and items than Red.
  assert(pd_pmd_sky_names.speciesCount > pd_pmd_red_names.speciesCount);
  assert(pd_pmd_sky_names.itemCount > pd_pmd_td_names.itemCount && pd_pmd_td_names.itemCount > pd_pmd_red_names.itemCount);
  assert(pd_pmd_td_europe_names.species == pd_pmd_td_names.species && pd_pmd_td_europe_names.dungeons != pd_pmd_td_names.dungeons);
  pd_pmd_set_game(PD_PMD_RED, false);
  assert(!*pd_pmd_species(600) && pd_pmd_red_names.speciesCount <= 600);
  pd_pmd_set_game(PD_PMD_SKY, false);
  assert(*pd_pmd_species(600) || *pd_pmd_species(601));
  pd_pmd_set_game(PD_PMD_RED, false);
}

static void test_sky_town(void) {
  static struct pd_pmd_state s;
  memset(ram, 0, sizeof ram);
  assert(!pd_pmd_read_explorers(&s, PD_PMD_SKY, false, read_mem, NULL) && !s.valid); // nothing set up yet
  sky_town();
  assert(!pd_pmd_read_explorers(&s, PD_PMD_RED, false, read_mem, NULL));
  assert(pd_pmd_read_explorers(&s, PD_PMD_SKY, false, read_mem, NULL) && s.valid);
  assert(!pd_pmd_in_dungeon(&s) && s.count == 2 && s.leader == -1);
  assert(s.team[0].species == 4 && s.team[0].level == 10 && s.team[0].iq == 50 && !strcmp(s.team[0].name, "Ember"));
  assert(s.team[0].hp == 30 && s.team[0].maxHp == 40 && s.team[0].exp == 4321 && !s.team[0].hasBelly);
  assert(s.team[0].moves[0] == 1 && s.team[0].pp[0] == 15 && !s.team[0].moves[1] && !s.team[0].held);
  assert(s.team[1].species == 7 && s.team[1].level == 11 && s.team[1].held == 2 && !*s.team[1].name);
  assert(s.itemCount == 2 && s.itemCap == 50 && s.items[0].id == 1 && s.items[0].count == 5);
  assert(s.items[1].id == 3 && s.items[1].count == 1);
  assert(s.money == 1234 && s.savings == 5678 && s.playSeconds == 3 * 3600 + 4 * 60 + 5 && !s.hasRank);
  assert(!strcmp(s.teamName, "Pok\xC3\xA9"));
  assert(s.jobCount == 1 && s.boardCount == 1 && s.hasOutlaws && s.outlawCount == 2);
  assert(s.jobs[0].kind == PD_PMD_RESCUE_CLIENT && s.jobs[0].client == 10 && s.jobs[0].reward == PD_PMD_MONEY);
  assert(s.board[0].kind == PD_PMD_FIND_ITEM && s.board[0].item == 4 && s.board[0].reward == PD_PMD_ITEM_EXTRA &&
         s.board[0].rewardItem == 5 && s.board[0].dungeon == 1 && s.board[0].floor == 3);
  assert(s.outlaws[0].kind == PD_PMD_OUTLAW_ITEM && s.outlaws[0].item == 8 && s.outlaws[0].reward == PD_PMD_MONEY_EXTRA);
  assert(s.outlaws[1].kind == PD_PMD_OUTLAW && s.outlaws[1].target == 20 && s.outlaws[1].reward == PD_PMD_OTHER);

  // In Sky's own words.
  pd_pmd_set_game(PD_PMD_SKY, false);
  char buf[96];
  pd_pmd_job_asks(&s.outlaws[1], buf, sizeof buf);
  assert(!strncmp(buf, "Arrest ", 7) && strlen(buf) > 7);
  pd_pmd_job_asks(&s.outlaws[0], buf, sizeof buf);
  assert(!strncmp(buf, "Get ", 4) && strstr(buf, " back"));
  pd_pmd_job_reward(&s.board[0], buf, sizeof buf);
  assert(strstr(buf, " + ??") && buf[0] != ' ');
  pd_pmd_floor_name(1, 3, buf, sizeof buf);
  assert(!strcmp(buf, "Beach Cave B3F"));
  assert(pd_pmd_move_pp(1) == 10 && *pd_pmd_species(1) && !*pd_pmd_species(5000));
  // Red's names again: its own lists (Sky's item 1000 isn't one of Red's).
  assert(*pd_pmd_item(1000));
  pd_pmd_set_game(PD_PMD_RED, false);
  assert(!*pd_pmd_item(1000));
}

static void test_sky_dungeon(void) {
  static struct pd_pmd_state s;
  sky_dungeon();
  pd_pmd_set_game(PD_PMD_SKY, false);
  assert(pd_pmd_read_explorers(&s, PD_PMD_SKY, false, read_mem, NULL));
  assert(pd_pmd_in_dungeon(&s) && s.dungeon == 4 && s.floor == 2);
  char buf[96];
  pd_pmd_floor_name(s.dungeon, s.floor, buf, sizeof buf);
  assert(strstr(buf, " 2F") && !strstr(buf, "B2F"));
  assert(s.count == 2 && s.team[0].species == 4 && s.team[1].species == 7 && s.leader == 0);
  assert(s.spotX[0] == 10 && s.spotY[0] == 5 && s.spotX[1] == 11 && s.spotY[1] == 6);
  // Names from the roster by team index; HP with its boost; belly; the held item; moves with PP.
  assert(!strcmp(s.team[0].name, "Ember") && !*s.team[1].name);
  assert(s.team[0].hp == 25 && s.team[0].maxHp == 35 && s.team[0].level == 20 && s.team[0].iq == 77);
  assert(s.team[0].hasBelly && s.team[0].belly == 80 && s.team[0].bellyMax == 100 && s.team[0].held == 6);
  assert(s.team[0].moves[0] == 3 && s.team[0].pp[0] == 9 && s.team[0].exp == 999);
  assert(s.hasStairs && s.stairsX == 12 && s.stairsY == 7);
  assert(s.map[5 * 56 + 10] == PD_PMD_FLOOR && s.map[6 * 56 + 13] == PD_PMD_LIQUID && s.map[0] == PD_PMD_UNSEEN);
  pd_pmd_set_game(PD_PMD_RED, false);
}

static void test_time_europe(void) {
  // Time's European statics, Time's struct offsets (the level at +3, the team index a byte at +0x0B); no jobs read.
  static struct pd_pmd_state s;
  memset(ram, 0, sizeof ram);
  u32(0x020A92AC, TABLE);
  u32(0x0229C848, BAG);
  member(TABLE, 0xA3E8, 0x03, 0, 25, "Volt", 4, 0);
  u32(0x0229D820, 42);
  memcpy(at(0x022A6130), "Team", 4);
  assert(pd_pmd_read_explorers(&s, PD_PMD_TIME, true, read_mem, NULL));
  assert(s.count == 1 && s.team[0].species == 25 && s.team[0].level == 10 && !strcmp(s.team[0].name, "Volt"));
  assert(s.money == 42 && !strcmp(s.teamName, "Team") && !s.hasOutlaws && !s.jobCount);
  // The US Time statics don't point anywhere here.
  assert(!pd_pmd_read_explorers(&s, PD_PMD_TIME, false, read_mem, NULL));
  // Europe's own dungeon name (26), else the US cart's.
  char us[96], eu[96];
  pd_pmd_set_game(PD_PMD_TIME, false);
  pd_pmd_floor_name(26, 1, us, sizeof us);
  pd_pmd_set_game(PD_PMD_DARKNESS, true);
  pd_pmd_floor_name(26, 1, eu, sizeof eu);
  assert(*us && *eu && strcmp(us, eu));
  pd_pmd_floor_name(1, 1, us, sizeof us);
  assert(!strcmp(us, "Beach Cave B1F"));
  pd_pmd_set_game(PD_PMD_RED, false);
}

static uint32_t pixels[640 * 480];

static void shot(const struct pd_canvas *c, const char *name) {
  const char *dir = getenv("PD_PMD_SHOTS");
  if (!dir || !*dir)
    return;
  char path[512];
  snprintf(path, sizeof path, "%s/pmd-sky-%s-%dx%d.png", dir, name, c->w, c->h);
  pd_png_write(path, c->w, c->h, c->px);
}

// The DS companion's way (companion_ui.cpp): its own content callback, PMD's tabs through pd_ui_pmd_tab.
static void content(void *ctx, struct pd_ui *ui, struct pd_canvas *c) {
  (void)ctx;
  pd_ui_pmd_tab(ui, c);
}

static void test_tabs(int w, int h) {
  struct pd_game game;
  memset(&game, 0, sizeof game);
  game.kind = PD_GAME_PMD;
  game.title = "Pokémon Mystery Dungeon: Explorers of Sky";
  struct pd_settings st;
  pd_settings_defaults(&st);
  struct pd_ui ui;
  pd_ui_init(&ui, &st);
  ui.availableTabs = 1u << PD_TAB_PARTY | 1u << PD_TAB_MAP | 1u << PD_TAB_BAG | 1u << PD_TAB_MISSIONS;
  ui.content = content;
  struct pd_host_info host = {.batteryPct = -1, .nowMs = 1700000000000LL};
  struct pd_snapshot snap = {.hour = -1};
  static struct pd_pmd_state s;
  sky_town();
  pd_pmd_set_game(PD_PMD_SKY, false);
  assert(pd_pmd_read_explorers(&s, PD_PMD_SKY, false, read_mem, NULL));
  ui.pmd = &s;
  struct pd_canvas c;
  pd_canvas_init(&c, w, h, pixels);
  ui.tab = PD_TAB_PARTY;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  assert(!strcmp(ui_tab_label(PD_TAB_PARTY), "TEAM") && !strcmp(ui_tab_label(PD_TAB_MISSIONS), "JOBS"));
  assert(ui_tab_available(&ui, &game, PD_TAB_MISSIONS) && !ui_tab_available(&ui, &game, PD_TAB_DEX));
  shot(&c, "team");
  ui.tab = PD_TAB_MISSIONS;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  assert(pd_ui_pmd_scroll(&ui) != NULL);
  shot(&c, "jobs");
  ui.tab = PD_TAB_BAG;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "items");
  ui.tab = PD_TAB_MAP;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "town");
  sky_dungeon();
  assert(pd_pmd_read_explorers(&s, PD_PMD_SKY, false, read_mem, NULL));
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "dungeon");
  ui.tab = PD_TAB_PARTY;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "team-floor");
  pd_pmd_set_game(PD_PMD_RED, false);
}

int main(void) {
  test_carts();
  test_names();
  test_sky_town();
  test_sky_dungeon();
  test_time_europe();
  test_tabs(320, 240);
  test_tabs(400, 240);
  puts("pmd explorers: ok");
  return 0;
}

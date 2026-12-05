/* GPL-3.0, see ../NOTICE. Mystery Dungeon: Red Rescue Team (pd_pmd.h, pd_ui_pmd.c): the cart told by its hash, the team
 * read in town and on a floor (US and European globals), the floor map as the team has seen it, the jobs in the game's
 * words, the faces' AT4PX decoder and the archive scan, and the four tabs in the bar in the game's own words.
 * PD_PMD_SHOTS=<dir> writes each tab as a PNG. */
#include "pd_game.h"
#include "pd_new.h"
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

// A pretend EWRAM (0x02000000-0x0203FFFF).
static uint8_t ram[0x40000];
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

#define RECRUITED 0x02010000
#define INVENTORY 0x02020000
#define TEAM_INFO 0x02021000
#define PLAY_TIME 0x02021100
#define MAIL 0x02021200
#define DUNGEON 0x02022000 // its struct runs past 0x13590
#define ENTITIES 0x02036000

// The town team: struct Pokemon at RecruitedMon + 0x8F88, 0x58 bytes each.
static void town_mon(int i, int species, int level, int hp, int iq, const char *name, int move, int item) {
  uint32_t m = RECRUITED + 0x8F88 + i * 0x58;
  u16(m, 1);
  at(m)[3] = (uint8_t)level;
  u16(m + 8, species);
  u16(m + 0x14, iq);
  u16(m + 0x16, hp);
  u32(m + 0x1C, 1234);
  at(m + 0x28)[0] = (uint8_t)item;
  at(m + 0x2C)[0] = 1;
  u16(m + 0x2C + 2, move);
  at(m + 0x2C)[4] = 5;
  memcpy(at(m + 0x4C), name, strlen(name));
}

static void setup(bool europe) {
  memset(ram, 0, sizeof ram);
  uint32_t recruited = europe ? 0x0203D704 : 0x0203B45C, inventory = europe ? 0x0203E4A0 : 0x0203B460;
  uint32_t teamInfo = europe ? 0x0203E4AC : 0x0203B464, playTime = europe ? 0x0203E50C : 0x0203B47C;
  uint32_t mail = europe ? 0x0203E520 : 0x0203B490;
  u32(recruited, RECRUITED);
  u32(inventory, INVENTORY);
  u32(teamInfo, TEAM_INFO);
  u32(playTime, PLAY_TIME);
  u32(mail, MAIL);
  town_mon(0, 4, 5, 20, 1, "Ember", 1, 0); // Charmander, Iron Tail
  town_mon(1, 7, 5, 22, 2, "", 3, 1);      // Squirtle holding a Stick
  // The toolbox: two items, money and savings.
  at(INVENTORY)[0] = 1, at(INVENTORY)[1] = 3, at(INVENTORY)[2] = 1; // 3 Sticks
  at(INVENTORY + 4)[0] = 1, at(INVENTORY + 4)[2] = 2;               // an Iron Thorn
  at(INVENTORY + 8)[0] = 0, at(INVENTORY + 8)[2] = 4;               // an empty slot
  u32(INVENTORY + 0x260, 150);
  u32(INVENTORY + 0x264, 42);
  memcpy(at(TEAM_INFO), "Pok\xE9", 4); // Latin-1: "Poké"
  u32(TEAM_INFO + 0xC, 50);
  u16(PLAY_TIME, 1);
  at(PLAY_TIME)[2] = 2, at(PLAY_TIME)[3] = 3;
  // A job taken (rescue the client, Money + ??) and one on the board (find an item, the item + ??).
  uint8_t *j = at(MAIL + 0xF0);
  j[0] = 1, j[1] = 0, j[4] = 0, j[5] = 3, j[0x11] = 1;
  j[0x0C] = 10; // Caterpie
  j = at(MAIL + 0x50 + 0x14);
  j[0] = 1, j[1] = 3, j[4] = 2, j[5] = 4, j[0x10] = 2, j[0x11] = 3, j[0x12] = 1;
  j[0x0C] = 16;
}

static void dungeon(bool europe) {
  u32(europe ? 0x0203D580 : 0x0203B418, DUNGEON);
  at(DUNGEON + 0x644)[0] = 0, at(DUNGEON + 0x644)[1] = 2; // Tiny Woods B2F
  u16(DUNGEON + 0xE21C, 12);
  u16(DUNGEON + 0xE21C + 2, 6);
  // A room the team walked (5..14 x 3..8), water at one tile, an orb's tile apart.
  for (int y = 3; y <= 8; y++)
    for (int x = 5; x <= 14; x++) {
      uint8_t *t = at(DUNGEON + 0x3A18 + (y * 56 + x) * 0x18);
      t[0] = x == 9 && y == 5 ? 2 : 1;
      t[4] = 2;
    }
  uint8_t *orb = at(DUNGEON + 0x3A18 + (20 * 56 + 30) * 0x18);
  orb[0] = 1, orb[4] = 1;
  // Two members on the floor: entity {type 1, x, y}, info at +0x70.
  for (int i = 0; i < 2; i++) {
    uint32_t e = ENTITIES + i * 0x400, info = e + 0x100;
    u32(DUNGEON + 0x1357C + 4 * i, e);
    u32(e, 1);
    u16(e + 4, 7 + i);
    u16(e + 6, 4);
    u32(e + 0x70, info);
    u16(info + 2, i ? 7 : 4);
    at(info)[7] = i == 0;
    at(info)[9] = 6;
    at(info)[0x0A] = (uint8_t)i;
    u16(info + 0x0C, 3);
    u16(info + 0x0E, i ? 0 : 15);
    u16(info + 0x10, 24);
    at(info + 0x60)[0] = 1, at(info + 0x62)[0] = 2;
    at(info + 0x118)[0] = 1;
    u16(info + 0x118 + 2, 1);
    at(info + 0x118)[4] = 7;
    u16(info + 0x13C, 80);
    u16(info + 0x140, 100);
    memcpy(at(RECRUITED + 0x8DF8 + i * 0x64 + 0x58), i ? "Shell" : "Ember", 5);
  }
}

static void test_known(void) {
  bool eu = true;
  assert(pd_pmd_known("9f4cfc5b5f4859d17169a485462e977c7aac2b89", &eu) && !eu);
  assert(pd_pmd_known("33b2c7518d30a2194444db0342c444d516f45068", &eu) && !eu);
  assert(pd_pmd_known("afee3b060dd5fd4a68afb1b003456aef3a2af073", &eu) && eu);
  assert(pd_pmd_known("77e101d671ac194256c0654288934e7b22010656", &eu) && eu);
  assert(!pd_pmd_known("0000000000000000000000000000000000000000", &eu) && !pd_pmd_known(NULL, NULL));
}

static void test_town(void) {
  struct pd_pmd_state s;
  memset(ram, 0, sizeof ram);
  assert(!pd_pmd_read(&s, false, read_mem, NULL) && !s.valid); // a new boot: nothing points into EWRAM yet
  setup(false);
  assert(pd_pmd_read(&s, false, read_mem, NULL) && s.valid && !pd_pmd_in_dungeon(&s));
  assert(s.count == 2 && s.team[0].species == 4 && s.team[0].level == 5 && s.team[0].hp == 20 && s.team[0].maxHp == 20);
  assert(!strcmp(s.team[0].name, "Ember") && !*s.team[1].name && s.team[1].held == 1 && s.team[1].iq == 2);
  assert(s.team[0].moves[0] == 1 && s.team[0].pp[0] == 5 && !s.team[0].moves[1] && !s.team[0].hasBelly);
  assert(!strcmp(s.teamName, "Pok\xC3\xA9") && s.rankPoints == 50 && s.money == 150 && s.savings == 42);
  assert(s.playSeconds == 3600 + 2 * 60 + 3);
  assert(s.itemCount == 2 && s.items[0].id == 1 && s.items[0].count == 3 && s.items[1].count == 1);
  assert(s.jobCount == 1 && s.boardCount == 1);
  assert(s.jobs[0].kind == PD_PMD_RESCUE_CLIENT && s.jobs[0].client == 10 && s.jobs[0].reward == PD_PMD_MONEY_EXTRA);
  assert(s.board[0].kind == PD_PMD_FIND_ITEM && s.board[0].item == 2 && s.board[0].rewardItem == 1);
  char t[96];
  pd_pmd_job_asks(&s.jobs[0], t, sizeof t);
  assert(!strcmp(t, "Rescue Caterpie"));
  pd_pmd_job_reward(&s.jobs[0], t, sizeof t);
  assert(!strcmp(t, "Money + ??"));
  pd_pmd_job_asks(&s.board[0], t, sizeof t);
  assert(!strcmp(t, "Find Iron Thorn"));
  pd_pmd_job_reward(&s.board[0], t, sizeof t);
  assert(!strcmp(t, "Stick + ??"));
  pd_pmd_floor_name(0, 2, t, sizeof t);
  assert(!strcmp(t, "Tiny Woods B2F"));
  pd_pmd_floor_name(2, 3, t, sizeof t); // Mt. Steel goes up
  assert(!strcmp(t, "Mt. Steel 3F"));
  pd_pmd_floor_name(250, 1, t, sizeof t);
  assert(!*t);
  pd_pmd_play_time(3723, t, sizeof t);
  assert(!strcmp(t, "1:02:03"));
  assert(!strcmp(pd_pmd_species(1), "Bulbasaur") && !*pd_pmd_species(0) && !*pd_pmd_species(99999));
  assert(!strcmp(pd_pmd_move(1), "Iron Tail") && pd_pmd_move_pp(1) == 10 && !pd_pmd_move_pp(-1));
  // The European cart: the same structs at its own globals; read as the US cart, nothing is there.
  setup(true);
  assert(!pd_pmd_read(&s, false, read_mem, NULL));
  assert(pd_pmd_read(&s, true, read_mem, NULL) && s.count == 2 && s.money == 150);
}

static void test_dungeon(void) {
  for (int eu = 0; eu < 2; eu++) {
    setup(eu);
    dungeon(eu);
    struct pd_pmd_state s;
    assert(pd_pmd_read(&s, eu, read_mem, NULL) && pd_pmd_in_dungeon(&s) && s.dungeon == 0 && s.floor == 2);
    assert(s.count == 2 && s.leader == 0 && s.spotX[1] == 8 && s.spotY[1] == 4);
    assert(!strcmp(s.team[0].name, "Ember") && !strcmp(s.team[1].name, "Shell"));
    assert(s.team[0].hp == 15 && s.team[0].maxHp == 24 && s.team[1].hp == 0 && s.team[0].level == 6);
    assert(s.team[0].hasBelly && s.team[0].belly == 80 && s.team[0].bellyMax == 100 && s.team[0].held == 2);
    assert(s.team[0].pp[0] == 7 && s.team[0].iq == 3);
    assert(s.hasStairs && s.stairsX == 12 && s.stairsY == 6);
    assert(s.map[4 * 56 + 5] == PD_PMD_FLOOR && s.map[5 * 56 + 9] == PD_PMD_LIQUID);
    assert(s.map[20 * 56 + 30] == PD_PMD_REVEALED && s.map[0] == PD_PMD_UNSEEN);
  }
}

static void test_decompress(void) {
  // An AT4P block: two literal bytes, a pattern (flag 0's command: the nibble four times), then a copy of 4 bytes from
  // the start.
  uint8_t blk[0x18] = {'A', 'T', '4', 'P', 0, 0x18, 0, 0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 8, 0,
                       0xC0, 0x12, 0x34, 0x05, 0x1F, 0xFC};
  uint8_t out[16];
  int n = pd_pmd_decompress_at(blk, sizeof blk, 0, out, sizeof out);
  static const uint8_t want[8] = {0x12, 0x34, 0x55, 0x55, 0x12, 0x34, 0x55, 0x55};
  assert(n == 8 && !memcmp(out, want, 8));
  assert(pd_pmd_decompress_at(blk, sizeof blk, 0, out, 4) < 0); // too small a buffer
  blk[0] = 'X';
  assert(pd_pmd_decompress_at(blk, sizeof blk, 0, out, sizeof out) < 0);
  // A copy from before the start is a bad block.
  uint8_t bad[0x15] = {'A', 'T', '4', 'P', 0, 0x15, 0, 0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 4, 0, 0x00, 0x1F, 0xFC};
  assert(pd_pmd_decompress_at(bad, sizeof bad, 0, out, sizeof out) < 0);
}

static void w32(uint8_t *rom, size_t o, uint32_t v) {
  for (int i = 0; i < 4; i++)
    rom[o + i] = (uint8_t)(v >> (8 * i));
}

static void test_faces(void) {
  // A small cart with the monster archive: one file, kao025, a SIRO block with a palette and 800 bytes of tiles.
  size_t size = 0x4000;
  uint8_t *rom = calloc(1, size);
  const uint32_t B = 0x08000000;
  memcpy(rom + 0x101, "pksdir0", 8); // an odd offset: the scan reads every byte
  w32(rom, 0x109, 2);
  w32(rom, 0x10D, B + 0x200);
  memcpy(rom + 0x180, "kao025", 7);
  memcpy(rom + 0x190, "other", 6);
  w32(rom, 0x200, B + 0x190);
  w32(rom, 0x204, B + 0x300); // "other": not a face
  w32(rom, 0x208, B + 0x180);
  w32(rom, 0x20C, B + 0x300);
  memcpy(rom + 0x300, "SIRO", 4);
  w32(rom, 0x304, B + 0x320);
  w32(rom, 0x320, B + 0x400); // palette
  w32(rom, 0x324, B + 0x500); // tiles
  rom[0x404] = 0x12, rom[0x405] = 0x34, rom[0x406] = 0x56; // colour 1
  memcpy(rom + 0x500, "AT4PN", 5);
  rom[0x505] = 0x20, rom[0x506] = 0x03; // 800 bytes, not compressed
  rom[0x507] = 0x01;                    // tile 0's first pixel: colour 1; the next: colour 0
  assert(pd_pmd_faces_load(rom, size) == 1);
  const uint32_t *face = pd_pmd_face(25);
  assert(face && face[0] == 0x123456 && face[1] == 0 && !pd_pmd_face(1) && !pd_pmd_face(-3));
  assert(pd_pmd_faces_load(NULL, 0) == 0 && !pd_pmd_face(25));
  // A cart without the archive has none.
  memset(rom + 0x101, 0, 8);
  assert(pd_pmd_faces_load(rom, size) == 0);
  free(rom);
}

static uint32_t pixels[640 * 480];

static int hit_id(const struct pd_ui *ui, int id) {
  for (int i = 0; i < ui->hitCount; i++)
    if (ui->hits[i].id == id)
      return i;
  return -1;
}

static void shot(const struct pd_canvas *c, const char *name) {
  const char *dir = getenv("PD_PMD_SHOTS");
  if (!dir || !*dir)
    return;
  char path[512];
  snprintf(path, sizeof path, "%s/pmd-%s-%dx%d.png", dir, name, c->w, c->h);
  pd_png_write(path, c->w, c->h, c->px);
}

static void test_tabs(int w, int h) {
  struct pd_game game;
  memset(&game, 0, sizeof game);
  game.kind = PD_GAME_PMD;
  game.title = "Pokémon Mystery Dungeon: Red Rescue Team";
  struct pd_settings st;
  pd_settings_defaults(&st);
  struct pd_ui ui;
  pd_ui_init(&ui, &st);
  struct pd_host_info host = {.batteryPct = -1, .nowMs = 1700000000000LL, .fullSettings = true, .hasStates = true};
  struct pd_snapshot snap = {.hour = -1};
  static struct pd_pmd_state s;
  setup(false);
  assert(pd_pmd_read(&s, false, read_mem, NULL));
  struct pd_canvas c;
  pd_canvas_init(&c, w, h, pixels);

  // Without the host's read it's an unsupported game as before; with it, its four tabs in the game's words.
  assert(!ui_pmd_game(&ui, &game));
  ui.pmd = &s;
  assert(ui_pmd_game(&ui, &game));
  ui.tab = PD_TAB_HOME;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  assert(ui.tab == PD_TAB_PARTY); // HOME isn't one of its tabs
  assert(!strcmp(ui_tab_label(PD_TAB_PARTY), "TEAM") && !strcmp(ui_tab_label(PD_TAB_MAP), "DUNGEON"));
  assert(!strcmp(ui_tab_label(PD_TAB_BAG), "ITEMS") && !strcmp(ui_tab_label(PD_TAB_MISSIONS), "JOBS"));
  assert(hit_id(&ui, HIT_TAB + PD_TAB_PARTY) >= 0 && hit_id(&ui, HIT_TAB + PD_TAB_MAP) >= 0);
  assert(hit_id(&ui, HIT_TAB + PD_TAB_BAG) >= 0 && hit_id(&ui, HIT_TAB + PD_TAB_MISSIONS) >= 0);
  assert(hit_id(&ui, HIT_TAB + PD_TAB_DEX) < 0 && hit_id(&ui, HIT_TAB + PD_TAB_HOME) < 0);
  assert(hit_id(&ui, HIT_TAB + PD_TAB_STATES) < 0); // under MORE
  assert(ui_tab_available(&ui, &game, PD_TAB_STATES) && !ui_tab_available(&ui, &game, PD_TAB_GUIDE));
  shot(&c, "team");
  ui.tab = PD_TAB_MAP;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "town");
  ui.tab = PD_TAB_MISSIONS;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "jobs");
  ui.tab = PD_TAB_BAG;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "items");
  // On a floor: the map, the team's HP and belly.
  dungeon(false);
  assert(pd_pmd_read(&s, false, read_mem, NULL));
  ui.tab = PD_TAB_MAP;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "dungeon");
  ui.tab = PD_TAB_PARTY;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
  shot(&c, "team-floor");
  // Nothing read yet: a waiting notice, no crash.
  static struct pd_pmd_state none;
  ui.pmd = &none;
  pd_ui_draw(&ui, &c, &game, &snap, &host);
}

static void test_new_tag(void) {
  assert(PD_NEW_MYSTERY_DUNGEON >= 32 && !strcmp(pd_new_key(PD_NEW_MYSTERY_DUNGEON), "mysterydungeon"));
  long long since[PD_NEW_COUNT] = {0};
  assert(pd_new_tags_at(since, 2000000000LL) >> PD_NEW_MYSTERY_DUNGEON & 1);
}

int main(void) {
  test_known();
  test_town();
  test_dungeon();
  test_decompress();
  test_faces();
  test_tabs(320, 240);
  test_tabs(400, 240);
  test_new_tag();
  puts("pmd: ok");
  return 0;
}

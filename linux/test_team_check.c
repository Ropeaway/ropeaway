/* GUIDE's TEAM CHECK (pd_team_check.h): BEST, RISK, NO ANSWER and LEAD WITH on a made-up three-type chart. With
 * POCKET_TEST_EMERALD=<retail English Emerald> it also draws GUIDE's NEXT BOSS with a party (the bosses' teams are the
 * ROM's), and PD_TC_SHOTS=<dir> writes those screens as PNGs to look at. */
#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_team_check.h"
#include "pd_tables.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "../3ds/desktop/pd_png.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Types: 0 FLAME, 1 WAVE, 2 LEAF (each beats the next round the circle), 3 PLAIN (neutral), 4 GHOST (PLAIN does
 * nothing to it). Species n has the types in SPECIES[n]; move m has MOVES[m]. A changed chart (swap = true) makes
 * WAVE do 1x to FLAME, as a hack might. */
static bool swap;
static const int SPECIES[][2] = { { 255, 255 }, { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 0 }, { 255, 255 } };
struct mv { int type, power, kind; };
static const struct mv MOVES[] = {
  { 255, 0, -1 },                 /* 0 none */
  { 0, 90, PD_MOVE_SPECIAL },     /* 1 a FLAME move */
  { 1, 90, PD_MOVE_SPECIAL },     /* 2 a WAVE move */
  { 2, 90, PD_MOVE_SPECIAL },     /* 3 a LEAF move */
  { 3, 80, PD_MOVE_PHYSICAL },    /* 4 a PLAIN move */
  { 3, 0, PD_MOVE_STATUS },       /* 5 a status move */
  { 3, 1, PD_MOVE_PHYSICAL },     /* 6 fixed damage (power 1) */
  { 255, 120, PD_MOVE_PHYSICAL }, /* 7 an unknown type */
};

static void types(const void* ctx, int sp, int* t1, int* t2) {
  (void) ctx;
  *t1 = SPECIES[sp][0], *t2 = SPECIES[sp][1];
}
static int move_type(const void* ctx, int m) { (void) ctx; return MOVES[m].type; }
static int move_power(const void* ctx, int m) { (void) ctx; return MOVES[m].power; }
static int move_kind(const void* ctx, int m) { (void) ctx; return MOVES[m].kind; }
static int single(int a, int d) {
  if (a == 3 && d == 4) return 0;
  if (a <= 2 && d <= 2) {
    if (swap && a == 1 && d == 0) return 100;
    if ((a + 1) % 3 == d) return 50;  /* FLAME into WAVE, WAVE into LEAF, LEAF into FLAME: weak */
    if ((d + 1) % 3 == a) return 200; /* WAVE into FLAME, LEAF into WAVE, FLAME into LEAF: strong */
    return a == d ? 50 : 100;
  }
  return 100;
}
static int mult(const void* ctx, int a, int d1, int d2) {
  (void) ctx;
  int p = single(a, d1);
  return d2 != d1 && d2 != 255 ? p * single(a, d2) / 100 : p;
}

static struct pd_mon mon(int species, int level, int m0, int m1) {
  struct pd_mon m;
  memset(&m, 0, sizeof m);
  m.species = species, m.level = level, m.hp = m.maxHp = 40;
  m.moves[0] = m0, m.moves[1] = m1;
  return m;
}
static struct pd_team_mon foe(int species, int level, int m0, int m1) {
  struct pd_team_mon t;
  memset(&t, 0, sizeof t);
  t.species = species, t.level = level, t.moves[0] = m0, t.moves[1] = m1;
  return t;
}

static uint32_t pixels[960 * 720];
static uint8_t rom[0x2000000];

static int hit_id(const struct pd_ui* ui, int id) {
  for (int i = 0; i < ui->hitCount; i++)
    if (ui->hits[i].id == id) return i;
  return -1;
}
static void tap(struct pd_ui* ui, int id) {
  int k = hit_id(ui, id);
  assert(k >= 0);
  struct pd_hit h = ui->hits[k];
  pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, true);
  pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, false);
}
static void shot(const struct pd_canvas* c, const char* name) {
  const char* dir = getenv("PD_TC_SHOTS");
  if (!dir || !*dir) return;
  char path[512];
  snprintf(path, sizeof path, "%s/%s.png", dir, name);
  pd_png_write(path, c->w, c->h, c->px);
}

/* Emerald's first gym (a ROCK team): a WATER starter-line member, a FIRE one and a NORMAL one that only knows NORMAL
 * moves. Internal Gen 3 ids: 259 the WATER starter's middle stage, 256 the FIRE's, 287 a NORMAL; moves 55 a WATER
 * move, 52 a FIRE move, 33 a NORMAL move, 45 a status move. */
static void test_guide(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) return;
  size_t len = fread(rom, 1, sizeof rom, f);
  fclose(f);
  struct pd_game g;
  pd_game_detect(&g, rom, len);
  g.rom = rom;
  g.romSize = len;
  pd_game_identify_quiet(&g);
  assert(g.cfg);
  static const int SIZES[][2] = { { 320, 240 }, { 480, 300 }, { 480, 270 }, { 640, 400 }, { 640, 360 } };
  for (int z = 0; z < 5; z++) {
    int w = SIZES[z][0], h = SIZES[z][1];
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .batteryPct = -1, .fullSettings = true, .androidMenus = true,
                                 .newTags = 1ull << PD_NEW_TEAM_CHECK };
    static struct pd_snapshot s;
    memset(&s, 0, sizeof s);
    s.valid = s.posOk = s.flagsOk = true;
    s.hour = -1;
    s.partyCount = 3;
    s.party[0] = (struct pd_mon) { .species = 259, .level = 16, .hp = 40, .maxHp = 40, .moves = { 55, 33 } };
    snprintf(s.party[0].nickname, sizeof s.party[0].nickname, "SPLASHY");
    s.party[1] = (struct pd_mon) { .species = 256, .level = 15, .hp = 38, .maxHp = 38, .moves = { 52, 45 } };
    snprintf(s.party[1].nickname, sizeof s.party[1].nickname, "EMBER");
    s.party[2] = (struct pd_mon) { .species = 287, .level = 12, .hp = 30, .maxHp = 30, .moves = { 33 } };
    snprintf(s.party[2].nickname, sizeof s.party[2].nickname, "LAZY");
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);
    char tag[64];
    ui.tab = PD_TAB_GUIDE;
    pd_ui_draw(&ui, &c, &g, &s, &host);
    if (ui.overlay == PD_OVERLAY_GUIDE_NOTICE) {
      tap(&ui, HIT_NOTICE_OK);
      pd_ui_draw(&ui, &c, &g, &s, &host);
    }
    /* Emerald's pages: HERE, NEXT BOSS, ... */
    int boss = 1;
    tap(&ui, HIT_GUIDE_PAGE + boss);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    snprintf(tag, sizeof tag, "team-check-%dx%d", w, h);
    shot(&c, tag);
    /* Scroll down to TEAM CHECK (the gym's three rows, then LEAD WITH at 3 and one per boss POKéMON), open the
     * first boss POKéMON's row: the hint, then the answer. */
    for (int i = 0; i < 60 && (hit_id(&ui, HIT_GUIDE_ROW + 3) < 0 || hit_id(&ui, HIT_GUIDE_ROW + 6) < 0); i++) {
      ui.guideScroll += 8;
      pd_ui_draw(&ui, &c, &g, &s, &host);
    }
    assert(hit_id(&ui, HIT_GUIDE_ROW + 4) >= 0);
    tap(&ui, HIT_GUIDE_ROW + 4);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    tap(&ui, HIT_GUIDE_ROW + 4);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    assert(ui.guideOpen == 4 && ui.guideLevel == 2);
    snprintf(tag, sizeof tag, "team-check-open-%dx%d", w, h);
    shot(&c, tag);
    /* Only the FIRE member: nothing hits a ROCK team past 1x, so each row says NO ANSWER. */
    s.party[0] = s.party[1];
    s.partyCount = 1;
    pd_ui_draw(&ui, &c, &g, &s, &host);
    snprintf(tag, sizeof tag, "team-check-weak-%dx%d", w, h);
    shot(&c, tag);
  }
}

int main(void) {
  const char* emerald = getenv("POCKET_TEST_EMERALD");
  if (emerald && *emerald) test_guide(emerald);
  const struct pd_tc_lookup l = { NULL, types, move_type, move_power, move_kind, mult };
  struct pd_tc_result r;

  /* Party: a FLAME (FLAME + PLAIN moves), a WAVE (WAVE move), a PLAIN (PLAIN move). Boss: a LEAF, a FLAME, a GHOST. */
  struct pd_mon party[3] = { mon(1, 20, 1, 4), mon(2, 18, 2, 0), mon(4, 22, 4, 0) };
  struct pd_team_mon team[3] = { foe(3, 21, 3, 0), foe(1, 22, 1, 0), foe(5, 24, 4, 0) };
  assert(pd_team_check(&l, party, 3, team, 3, &r) == 3 && r.count == 3);

  /* The LEAF: the FLAME member's own-type FLAME move, 2x. Its LEAF move hits the WAVE member 2x: RISK. */
  assert(r.row[0].best == 0 && r.row[0].bestMove == 1 && r.row[0].bestPct == 200 && !r.row[0].noAnswer);
  assert(r.row[0].risk == 1 && r.row[0].riskMove == 3 && r.row[0].riskPct == 200);
  /* The FLAME: the WAVE member, 2x; its FLAME move is weak into the WAVE and the FLAME and 1x into the PLAIN: no RISK. */
  assert(r.row[1].best == 1 && r.row[1].bestPct == 200 && r.row[1].risk == -1);
  /* The GHOST/FLAME: the WAVE member's 2x on its FLAME side. */
  assert(r.row[2].best == 1 && r.row[2].bestPct == 200 && !r.row[2].noAnswer);
  /* LEAD WITH: the WAVE member lands 2x on two of the three. */
  assert(r.lead == 1 && r.leadHits == 2);

  /* A hack's chart where WAVE does 1x to FLAME: now nothing hits the FLAME past 1x (NO ANSWER) and the GHOST/FLAME
   * neither; the FLAME member leads (2x on the LEAF and the highest total). */
  swap = true;
  assert(pd_team_check(&l, party, 3, team, 3, &r) == 3);
  assert(r.row[1].noAnswer && r.row[1].bestPct == 100);
  assert(r.row[2].noAnswer);
  assert(r.lead == 0 && r.leadHits == 1);
  swap = false;

  /* Eggs and fainted members sit out; with only the PLAIN member left the GHOST takes nothing from it (no BEST at all). */
  party[0].egg = true;
  party[1].hp = 0;
  assert(pd_team_check(&l, party, 3, team, 3, &r) == 3);
  assert(r.row[0].best == 2 && r.row[0].bestPct == 100 && r.row[0].noAnswer);
  assert(r.row[2].best == -1 && r.row[2].noAnswer);
  assert(r.lead == 2 && r.leadHits == 0);
  party[0].egg = false;
  party[1].hp = 40;

  /* Status moves, fixed damage and an unknown move type do nothing; nobody can hurt it: best -1, lead -1. */
  struct pd_mon weak[1] = { mon(4, 10, 5, 6) };
  weak[0].moves[2] = 7;
  assert(pd_team_check(&l, weak, 1, team, 1, &r) == 1);
  assert(r.row[0].best == -1 && r.row[0].noAnswer && r.lead == -1);

  /* A boss POKéMON with unknown types gives no row; a member's read types (hasTypes) win over its species'. */
  struct pd_team_mon odd[2] = { foe(6, 30, 4, 0), foe(3, 30, 3, 0) };
  struct pd_mon plain[1] = { mon(4, 30, 1, 0) }; /* a PLAIN species that knows a FLAME move */
  assert(pd_team_check(&l, plain, 1, odd, 2, &r) == 1 && !r.row[0].known && r.row[1].known);
  int beforeScore = r.row[1].bestPct;
  plain[0].hasTypes = true, plain[0].type1 = plain[0].type2 = 0; /* read as FLAME: same type bonus, same 2x */
  assert(pd_team_check(&l, plain, 1, odd, 2, &r) == 1 && r.row[1].bestPct == beforeScore && r.row[1].bestPct == 200);
  /* Read as WAVE instead: the LEAF's LEAF move now hits it 2x. */
  plain[0].type1 = plain[0].type2 = 1;
  assert(pd_team_check(&l, plain, 1, odd, 2, &r) == 1 && r.row[1].risk == 0 && r.row[1].riskPct == 200);

  /* Ties: two members with the same best go to the higher level. */
  struct pd_mon twins[2] = { mon(1, 15, 1, 0), mon(1, 25, 1, 0) };
  assert(pd_team_check(&l, twins, 2, team, 1, &r) == 1 && r.row[0].best == 1 && r.lead == 1);

  puts("team check ok");
  return 0;
}

// SPDX-License-Identifier: GPL-3.0-or-later
// SHINY ODDS in Gold, Silver and Crystal (shiny_gb.c): the stats the game worked out for real wild foes (the app's
// crystal_battle and gold_battle fixtures' wEnemyMon) come out of shiny_gb_stats, and a foe in made-up RAM is made
// shiny with its gender, level and full HP kept, once, and only where it should be.
#include "shiny_gb.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define MODE 0xD22D
#define ENEMY 0xD206
static uint8_t ram[0x10000];
static int writes;
static bool rd(void *ctx, uint32_t a, uint8_t *out, size_t n) {
  (void)ctx;
  memcpy(out, ram + a, n);
  return true;
}
static bool wr(void *ctx, uint32_t a, const uint8_t *in, size_t n) {
  (void)ctx;
  memcpy(ram + a, in, n);
  writes++;
  return true;
}
static void hex(const char *s, uint8_t *out) {
  for (int i = 0; s[2 * i]; i++) {
    unsigned v;
    sscanf(s + 2 * i, "%2x", &v);
    out[i] = (uint8_t)v;
  }
}
static unsigned be16(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }

// Base stats (HP, Atk, Def, Spd, SpAtk, SpDef) and gender ratio, as pret's pokecrystal data has them.
static const uint8_t PIDGEY[7] = {40, 45, 40, 56, 35, 35, 127}, SENTRET[7] = {35, 46, 34, 20, 35, 45, 127};
static const uint8_t CHIKORITA[7] = {45, 49, 65, 45, 49, 65, 31}; // GENDER_F12_5
static uint8_t rom[0x60000];
#define BASE 0x51424

static int run(struct shiny_gb_roller *r, int odds, int frames) {
  int n = 0;
  for (int i = 0; i < frames; i++)
    n += shiny_gb_tick(r, odds, rd, wr, NULL);
  return n;
}
static void start(const char *monHex, uint8_t type) {
  memset(ram, 0, sizeof ram);
  hex(monHex, ram + ENEMY);
  ram[MODE + 3] = type;
}

int main(void) {
  // The game's own stats: Gold's Lv2 PIDGEY (DVs D2 47) and Crystal's Lv3 SENTRET (6A 98), HP first.
  uint8_t mon[32];
  uint16_t st[6];
  hex("100021000000d2472300000046020000000d000d000700060007000600060002", mon);
  shiny_gb_stats(PIDGEY, mon + 6, mon[13], st);
  for (int i = 0; i < 6; i++)
    assert(st[i] == be16(mon + 18 + 2 * i));
  hex("a100210000006a982300000046030000000f000f000800070006000700080000", mon);
  shiny_gb_stats(SENTRET, mon + 6, mon[13], st);
  for (int i = 0; i < 6; i++)
    assert(st[i] == be16(mon + 18 + 2 * i));

  // The checks: the red GYARADOS's DVs (ATKDEFDV_SHINY, SPDSPCDV_SHINY) are shiny; gender by Attack and Speed DVs.
  assert(shiny_gb_is_shiny((const uint8_t[]){0xEA, 0xAA}) && !shiny_gb_is_shiny((const uint8_t[]){0xDA, 0xAA}));
  assert(shiny_gb_gender((const uint8_t[]){0x1F, 0xF0}, 31) == 0 && shiny_gb_gender((const uint8_t[]){0x20, 0x00}, 31) == 1);
  uint64_t rng = 7;
  uint8_t d[2];
  for (int g = 0; g < 2; g++)
    for (int k = 0; k < 50; k++) {
      uint8_t old[2] = {g ? 0x2A : 0xF3, 0x31};
      assert(shiny_gb_dvs(old, 127, &rng, d) && shiny_gb_is_shiny(d) && shiny_gb_gender(d, 127) == shiny_gb_gender(old, 127));
    }
  assert(!shiny_gb_dvs((const uint8_t[]){0x10, 0x00}, 31, &rng, d)); // a female starter can't be shiny
  assert(shiny_gb_dvs((const uint8_t[]){0x10, 0x00}, 255, &rng, d)); // genderless: any

  // A ROM whose base data is in place; one that isn't is refused.
  struct shiny_gb_target t;
  assert(!shiny_gb_target_make(rom, sizeof rom, BASE, MODE, ENEMY, &t));
  for (int s = 1; s <= SHINY_GB_SPECIES; s++)
    rom[BASE + (s - 1) * 32] = (uint8_t)s;
  memcpy(rom + BASE + 15 * 32 + 1, PIDGEY, 6), rom[BASE + 15 * 32 + 13] = PIDGEY[6];
  memcpy(rom + BASE + 160 * 32 + 1, SENTRET, 6), rom[BASE + 160 * 32 + 13] = SENTRET[6];
  memcpy(rom + BASE + 0 * 32 + 1, CHIKORITA, 6), rom[BASE + 0 * 32 + 13] = CHIKORITA[6];
  assert(shiny_gb_target_make(rom, sizeof rom, BASE, MODE, ENEMY, &t) && t.battleType == MODE + 3);

  struct shiny_gb_roller r;
  const char *SENTRET_MON = "a100210000006a982300000046030000000f000f000800070006000700080000";
  // A wild battle starts (mode 0, then 1): made shiny on its second steady frame, once.
  start(SENTRET_MON, 0);
  shiny_gb_roller_init(&r, &t, 1);
  assert(run(&r, 1, 1) == 0);
  ram[MODE] = 1;
  writes = 0;
  assert(run(&r, 1, 60) == 1 && writes == 2);
  assert(shiny_gb_is_shiny(ram + ENEMY + 6) && shiny_gb_gender(ram + ENEMY + 6, 127) == shiny_gb_gender(mon + 6, 127));
  shiny_gb_stats(SENTRET, ram + ENEMY + 6, 3, st);
  assert(be16(ram + ENEMY + 16) == st[0]);
  for (int i = 0; i < 6; i++)
    assert(be16(ram + ENEMY + 18 + 2 * i) == st[i]);
  assert(!memcmp(ram + ENEMY, mon, 6) && !memcmp(ram + ENEMY + 8, mon + 8, 8) && !memcmp(ram + ENEMY + 30, mon + 30, 2));
  // The next battle is looked at again.
  ram[MODE] = 0;
  run(&r, 1, 1);
  hex(SENTRET_MON, ram + ENEMY);
  ram[MODE] = 1;
  assert(run(&r, 1, 60) == 1);

  // Never: the game's own odds; a roaming beast; a shiny battle; a trainer's; a battle on when the game was loaded;
  // UNOWN; a female starter; a foe already hurt; stats that aren't the game's for its DVs.
  struct { const char *mon; uint8_t type, mode; int odds; bool fresh; } never[] = {
      {SENTRET_MON, 0, 1, 8192, true},
      {SENTRET_MON, 5, 1, 1, true},
      {SENTRET_MON, 7, 1, 1, true},
      {SENTRET_MON, 0, 2, 1, true},
      {SENTRET_MON, 0, 1, 1, false},
      {"c900210000006a982300000046030000000f000f000800070006000700080000", 0, 1, 1, true},
      {"0100210000001098230000004603000000100010000800080008000800090000", 0, 1, 1, true},
      {"a100210000006a982300000046030000000e000f000800070006000700080000", 0, 1, 1, true},
      {"a100210000006a982300000046030000000f000f000900070006000700080000", 0, 1, 1, true},
  };
  for (size_t i = 0; i < sizeof never / sizeof *never; i++) {
    start(never[i].mon, never[i].type);
    shiny_gb_roller_init(&r, &t, 1);
    if (!never[i].fresh)
      ram[MODE] = never[i].mode;
    run(&r, never[i].odds, 1);
    ram[MODE] = never[i].mode;
    writes = 0;
    assert(run(&r, never[i].odds, 60) == 0 && writes == 0);
  }

  // At 1 in 128, about 1 in 128 battles.
  int shiny = 0;
  shiny_gb_roller_init(&r, &t, 99);
  for (int b = 0; b < 12800; b++) {
    start(SENTRET_MON, 0);
    run(&r, 128, 1);
    ram[MODE] = 1;
    shiny += run(&r, 128, 4);
  }
  assert(shiny > 70 && shiny < 130);
  puts("shiny gb ok");
  return 0;
}

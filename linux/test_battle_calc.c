/* BATTLE's damage ranges and catch odds (pd_battle_calc.h), by Gen 3's formulas worked by hand. */
#include "pd_battle_calc.h"
#include "pd_snapshot.h"
#include "pd_tables.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct pd_battle_mon mon(int level, int atk, int def, int spa, int spd, int type) {
  struct pd_battle_mon b;
  memset(&b, 0, sizeof b);
  b.species = 1, b.level = level, b.hp = b.maxHp = 100, b.type1 = b.type2 = type, b.hasBattleStats = true;
  b.stats[0] = atk, b.stats[1] = def, b.stats[2] = 50, b.stats[3] = spa, b.stats[4] = spd;
  return b;
}

int main(void) {
  struct pd_battle_mon a = mon(50, 100, 80, 120, 80, 1), d = mon(50, 80, 100, 80, 90, 2);
  int lo, hi;
  // 100 Atk, 80 power, level 50, 100 Def: 100*80*22/100/50 = 35, +2 = 37; the roll 85..100% = 31..37.
  assert(pd_damage_calc(&a, &d, 80, 3, PD_MOVE_PHYSICAL, 100, &lo, &hi) && lo == 31 && hi == 37);
  // Same type as the attacker: x1.5 (55), then 2x on the target: 110 (93..110).
  assert(pd_damage_calc(&a, &d, 80, 1, PD_MOVE_PHYSICAL, 200, &lo, &hi) && lo == 93 && hi == 110);
  // Special: Sp. Atk 120 against Sp. Def 90: 120*80*22/90/50 = 46, +2 = 48 (40..48).
  assert(pd_damage_calc(&a, &d, 80, 3, PD_MOVE_SPECIAL, 100, &lo, &hi) && lo == 40 && hi == 48);
  // A burn halves the physical side only: 35 / 2 = 17, +2 = 19 (16..19).
  a.status = 0x10;
  assert(pd_damage_calc(&a, &d, 80, 3, PD_MOVE_PHYSICAL, 100, &lo, &hi) && lo == 16 && hi == 19);
  assert(pd_damage_calc(&a, &d, 80, 3, PD_MOVE_SPECIAL, 100, &lo, &hi) && lo == 40 && hi == 48);
  a.status = 0;
  // +2 Attack doubles it, -1 Defense makes it 2/3: 200*80*22/66/50 = 106, +2 = 108.
  a.stages[0] = 2, d.stages[1] = -1;
  assert(pd_damage_calc(&a, &d, 80, 3, PD_MOVE_PHYSICAL, 100, &lo, &hi) && hi == 108 && lo == 91);
  a.stages[0] = d.stages[1] = 0;
  // Immune: nothing. Status moves, fixed damage and unread stats: no range.
  assert(pd_damage_calc(&a, &d, 80, 3, PD_MOVE_PHYSICAL, 0, &lo, &hi) && lo == 0 && hi == 0);
  assert(!pd_damage_calc(&a, &d, 0, 3, PD_MOVE_STATUS, 100, &lo, &hi));
  assert(!pd_damage_calc(&a, &d, 1, 3, PD_MOVE_PHYSICAL, 100, &lo, &hi));
  d.hasBattleStats = false;
  assert(!pd_damage_calc(&a, &d, 80, 3, PD_MOVE_PHYSICAL, 100, &lo, &hi));

  d.hasBattleStats = true;
  // Gen 4 rolls before STAB: base 35, +2 = 37; the rolls 31..37, x1.5 = 46..55, then 2x = 92..110 (Gen 3: 93..110).
  assert(pd_damage_calc_gen(4, &a, &d, 80, 1, PD_MOVE_PHYSICAL, 200, &lo, &hi) && lo == 92 && hi == 110);
  // Gen 5 rounds STAB half down in 4096ths: 31 x 1.5 = 46.5 -> 46, 37 -> 55.5 -> 55; 2x = 92..110.
  assert(pd_damage_calc_gen(5, &a, &d, 80, 1, PD_MOVE_PHYSICAL, 200, &lo, &hi) && lo == 92 && hi == 110);
  // Gen 5 halves a burn last: 37 (31..37) -> 15..18 (Gen 4 halves the base first: 17 + 2 = 19, 16..19).
  a.status = 0x10;
  assert(pd_damage_calc_gen(5, &a, &d, 80, 3, PD_MOVE_PHYSICAL, 100, &lo, &hi) && lo == 15 && hi == 18);
  assert(pd_damage_calc_gen(4, &a, &d, 80, 3, PD_MOVE_PHYSICAL, 100, &lo, &hi) && lo == 16 && hi == 19);
  a.status = 0;
  // Status moves and unknown kinds: no range in any generation.
  assert(!pd_damage_calc_gen(5, &a, &d, 80, 3, -1, 100, &lo, &hi));

  char t[24];
  assert(pd_damage_text(31, 37, 100, 100, t, sizeof t) == 0 && !strcmp(t, "31-37%"));
  assert(pd_damage_text(31, 37, 35, 100, t, sizeof t) == 1 && !strcmp(t, "31-37% KO?"));
  assert(pd_damage_text(31, 37, 20, 100, t, sizeof t) == 2 && !strcmp(t, "31-37% KO"));
  assert(pd_damage_text(150, 180, 100, 100, t, sizeof t) == 2 && !strcmp(t, "100% KO"));

  // Catch: rate 45 at full HP with a x1 ball: odds 15, a shake 32767 of 65536, four of them: 6.2%.
  assert(pd_catch_chance(45, 100, 100, 0, 10) == 62);
  // Rate 255 at full HP: odds 85, shakes of 49931: 33.7%.
  assert(pd_catch_chance(255, 100, 100, 0, 10) == 337);
  // Low HP and a x2 ball push a 255 past 254: a sure catch.
  assert(pd_catch_chance(255, 1, 100, 0, 20) == 1000);
  // Sleep doubles, paralysis x1.5; lower HP helps.
  int plain = pd_catch_chance(45, 50, 100, 0, 10), asleep = pd_catch_chance(45, 50, 100, 0x02, 10),
      para = pd_catch_chance(45, 50, 100, 0x40, 10), low = pd_catch_chance(45, 1, 100, 0, 10);
  assert(plain < para && para < asleep && plain < low);
  assert(pd_catch_chance(45, 100, 100, 0, 15) > pd_catch_chance(45, 100, 100, 0, 10));
  assert(pd_catch_chance(-1, 100, 100, 0, 10) == -1);
  assert(pd_catch_chance(0, 100, 100, 0, 10) == 0);
  puts("battle calc ok");
  return 0;
}

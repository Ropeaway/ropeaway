/* SHINY ODDS in Gold, Silver and Crystal (the Android app's Gen2ShinyOdds.kt does the same): Gen 2 has no personality,
 * a Pokemon is shiny by its DVs (hidden stats): Defense, Speed and Special 10, Attack 2, 3, 6, 7, 10, 11, 14 or 15.
 *
 * The game makes a wild foe in LoadEnemyMon, right after InitEnemyWildmon sets wBattleMode to 1 (pret's pokecrystal /
 * pokegold): it clears wEnemyMon, rolls its DVs, works its stats out from them and fills its HP. The battle's own shiny
 * check (the sparkle as it appears) and its colours come a second later, after the foe slides in. In between, a foe
 * picked at the chosen odds gets shiny DVs, with the Attack DV that keeps its gender (Gender is the Attack and Speed DVs
 * against the species' ratio, so a female of a 1-in-8 species can't be shiny, as in the real game, and is left alone),
 * and its stats and HP worked out again from them the game's way (CalcMonStatC, no stat experience). Its HP DV follows
 * from the other four, as the game has it. A caught one keeps its DVs, so it stays shiny with the setting off.
 *
 * Left alone: the roaming beasts (their DVs are kept apart, in wRoamMon), a battle that is shiny already (the red
 * GYARADOS), UNOWN (its letter is the DVs, and the game rolls again for a letter not unlocked) and trainers' Pokemon.
 * GPL-3.0, see ../NOTICE. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SHINY_GB_SPECIES 251
#define SHINY_GB_MON 32 /* the battle struct: species .. type 2 */

/* Read / write [n] bytes at a Game Boy address (a bus address, or PD_WRAMX(bank, address) for WRAM bank 1-7). */
typedef bool (*shiny_gb_read)(void *ctx, uint32_t addr, uint8_t *out, size_t n);
typedef bool (*shiny_gb_write)(void *ctx, uint32_t addr, const uint8_t *in, size_t n);

struct shiny_gb_target {
  uint32_t battleMode, battleType, enemyMon; /* wBattleMode (wBattleType is 3 bytes on), wEnemyMon */
  uint8_t base[SHINY_GB_SPECIES + 1][7];     /* each species' base HP, Atk, Def, Spd, SpAtk, SpDef, gender ratio */
};

struct shiny_gb_roller {
  struct shiny_gb_target t;
  bool wasOut;   /* wBattleMode was 0 (not a battle) on an earlier frame */
  int window;    /* frames left in which a new wild foe is looked at */
  bool settled;  /* settling holds the foe as last frame */
  uint8_t settling[SHINY_GB_MON];
  uint64_t rng;
};

/* [rom]'s base data table (32-byte entries from [baseData], a file offset), checked: entry i is species i for all 251.
 * [battleMode], [enemyMon]: the cart's own (pd_gb_config). False when the table isn't there. */
bool shiny_gb_target_make(const uint8_t *rom, size_t romSize, uint32_t baseData, uint32_t battleMode, uint32_t enemyMon,
                          struct shiny_gb_target *out);
void shiny_gb_roller_init(struct shiny_gb_roller *r, const struct shiny_gb_target *t, uint64_t seed);
/* One frame: a new wild foe, made shiny at 1 in [odds] (8192 = the game's own, nothing done). 1 = it was. */
int shiny_gb_tick(struct shiny_gb_roller *r, int odds, shiny_gb_read rd, shiny_gb_write wr, void *ctx);

/* The game's checks, on the battle struct's two DV bytes (Atk << 4 | Def, Spd << 4 | Spc). */
bool shiny_gb_is_shiny(const uint8_t dvs[2]);
/* GetGender: 1 male, 0 female, -1 genderless, for a species' [ratio]. */
int shiny_gb_gender(const uint8_t dvs[2], int ratio);
/* Shiny DVs that keep the gender [old] has at [ratio], the Attack DV picked at random; false if there are none. */
bool shiny_gb_dvs(const uint8_t old[2], int ratio, uint64_t *rng, uint8_t out[2]);
/* CalcMonStats without stat experience: max HP, Atk, Def, Spd, SpAtk, SpDef for [base] (HP .. SpDef) at [level]. */
void shiny_gb_stats(const uint8_t base[6], const uint8_t dvs[2], int level, uint16_t out[6]);

/* SHINY ODDS in Gold, Silver and Crystal: see shiny_gb.h. GPL-3.0, see ../NOTICE. */
#include "shiny_gb.h"

#include <string.h>

#define NORMAL 8192
#define BASE_SIZE 32
#define BASE_GENDER 13
#define WILD_BATTLE 1
#define BATTLETYPE_ROAMING 5
#define BATTLETYPE_FORCESHINY 7
#define UNOWN 201
#define GENDER_F0 0
#define GENDER_F100 254
#define GENDER_UNKNOWN 255
/* Frames after the battle starts in which its foe is looked at: LoadEnemyMon runs on the first, the foe slides in for
 * about a second, and only then does the game check it for shininess. */
#define WINDOW 40

/* The battle struct (pokecrystal's battle_struct): species, item, 4 moves, DVs, 4 PP, happiness, level, 2 status
 * bytes, HP, max HP, Atk, Def, Spd, SpAtk, SpDef (big-endian words), 2 types. */
enum { M_SPECIES = 0, M_DVS = 6, M_LEVEL = 13, M_HP = 16, M_MAXHP = 18 };

static uint64_t next(uint64_t *s) {
  *s ^= *s << 13;
  *s ^= *s >> 7;
  *s ^= *s << 17;
  return *s;
}
static double unit(uint64_t *s) { return (double)(next(s) >> 11) / 9007199254740992.0; }

bool shiny_gb_target_make(const uint8_t *rom, size_t romSize, uint32_t baseData, uint32_t battleMode, uint32_t enemyMon,
                          struct shiny_gb_target *out) {
  memset(out, 0, sizeof *out);
  if (!rom || !baseData || !battleMode || !enemyMon || baseData > romSize ||
      romSize - baseData < (size_t)SHINY_GB_SPECIES * BASE_SIZE)
    return false;
  for (int s = 1; s <= SHINY_GB_SPECIES; s++) {
    const uint8_t *e = rom + baseData + (size_t)(s - 1) * BASE_SIZE;
    if (e[0] != s)
      return false; // BASE_DEX_NO: not this cart's table
    memcpy(out->base[s], e + 1, 6);
    out->base[s][6] = e[BASE_GENDER];
  }
  out->battleMode = battleMode;
  out->battleType = battleMode + 3; // wBattleMode, wTempWildMonSpecies, wOtherTrainerClass, wBattleType
  out->enemyMon = enemyMon;
  return true;
}

void shiny_gb_roller_init(struct shiny_gb_roller *r, const struct shiny_gb_target *t, uint64_t seed) {
  memset(r, 0, sizeof *r);
  r->t = *t;
  r->rng = seed ? seed : 0x9E3779B97F4A7C15ull;
}

bool shiny_gb_is_shiny(const uint8_t dvs[2]) {
  // CheckShininess: Defense 10, Speed 10, Special 10, and Attack's bit 1.
  return (dvs[0] & 0x0F) == 10 && dvs[1] == 0xAA && (dvs[0] & 0x20);
}

int shiny_gb_gender(const uint8_t dvs[2], int ratio) {
  if (ratio == GENDER_UNKNOWN)
    return -1;
  if (ratio == GENDER_F0)
    return 1;
  if (ratio == GENDER_F100)
    return 0;
  int b = (dvs[0] & 0xF0) | (dvs[1] >> 4); // Attack DV, Speed DV
  return ratio < b ? 1 : 0;
}

bool shiny_gb_dvs(const uint8_t old[2], int ratio, uint64_t *rng, uint8_t out[2]) {
  static const uint8_t ATTACK[8] = {2, 3, 6, 7, 10, 11, 14, 15};
  int gender = shiny_gb_gender(old, ratio);
  uint8_t fits[8][2];
  int n = 0;
  for (int i = 0; i < 8; i++) {
    uint8_t d[2] = {(uint8_t)(ATTACK[i] << 4 | 10), 0xAA};
    if (shiny_gb_gender(d, ratio) == gender)
      memcpy(fits[n++], d, 2);
  }
  if (!n)
    return false;
  memcpy(out, fits[next(rng) % (uint64_t)n], 2);
  return true;
}

void shiny_gb_stats(const uint8_t base[6], const uint8_t dvs[2], int level, uint16_t out[6]) {
  int atk = dvs[0] >> 4, def = dvs[0] & 15, spd = dvs[1] >> 4, spc = dvs[1] & 15;
  int hp = (atk & 1) << 3 | (def & 1) << 2 | (spd & 1) << 1 | (spc & 1);
  const int dv[6] = {hp, atk, def, spd, spc, spc};
  for (int i = 0; i < 6; i++) {
    int v = (base[i] + dv[i]) * 2 * level / 100 + (i == 0 ? level + 10 : 5);
    out[i] = (uint16_t)(v > 999 ? 999 : v);
  }
}

int shiny_gb_tick(struct shiny_gb_roller *r, int odds, shiny_gb_read rd, shiny_gb_write wr, void *ctx) {
  const struct shiny_gb_target *t = &r->t;
  uint8_t mode = 0;
  if (!rd(ctx, t->battleMode, &mode, 1))
    return 0;
  if (mode != WILD_BATTLE) {
    // Out of a battle: the next wild one gets looked at. A trainer's, or a battle already on when the game was loaded
    // (a state), never.
    r->wasOut = mode == 0;
    r->window = 0;
    r->settled = false;
    return 0;
  }
  if (r->wasOut) {
    r->wasOut = false;
    r->window = WINDOW;
  }
  if (r->window <= 0)
    return 0;
  r->window--;
  uint8_t mon[SHINY_GB_MON];
  if (!rd(ctx, t->enemyMon, mon, sizeof mon) || !mon[M_SPECIES] || !mon[M_LEVEL])
    return 0;
  // Decided on only once the same bytes are there two frames running (a frame can end mid-LoadEnemyMon).
  if (!r->settled || memcmp(mon, r->settling, sizeof mon)) {
    memcpy(r->settling, mon, sizeof mon);
    r->settled = true;
    return 0;
  }
  r->window = 0; // one look per battle
  int species = mon[M_SPECIES], level = mon[M_LEVEL];
  unsigned maxHp = (unsigned)mon[M_MAXHP] << 8 | mon[M_MAXHP + 1], hp = (unsigned)mon[M_HP] << 8 | mon[M_HP + 1];
  uint8_t type = 0;
  if (!rd(ctx, t->battleType, &type, 1) || type == BATTLETYPE_ROAMING || type == BATTLETYPE_FORCESHINY)
    return 0;
  if (species > SHINY_GB_SPECIES || species == UNOWN || hp != maxHp || level > 100 || shiny_gb_is_shiny(mon + M_DVS))
    return 0;
  const uint8_t *base = t->base[species];
  // The game's own stats from its own DVs: anything else means the struct isn't what this expects.
  uint16_t was[6];
  shiny_gb_stats(base, mon + M_DVS, level, was);
  for (int i = 0; i < 6; i++)
    if (was[i] != ((unsigned)mon[M_MAXHP + 2 * i] << 8 | mon[M_MAXHP + 2 * i + 1]))
      return 0;
  double base8 = 8.0 / 65536.0, chance = odds >= NORMAL || odds <= 0 ? 0 : (1.0 / odds - base8) / (1.0 - base8);
  if (chance <= 0 || unit(&r->rng) >= chance)
    return 0;
  uint8_t dvs[2];
  if (!shiny_gb_dvs(mon + M_DVS, base[6], &r->rng, dvs))
    return 0;
  uint16_t now[6];
  shiny_gb_stats(base, dvs, level, now);
  uint8_t out[SHINY_GB_MON];
  memcpy(out, mon, sizeof out);
  out[M_DVS] = dvs[0];
  out[M_DVS + 1] = dvs[1];
  out[M_HP] = (uint8_t)(now[0] >> 8);
  out[M_HP + 1] = (uint8_t)now[0];
  for (int i = 0; i < 6; i++) {
    out[M_MAXHP + 2 * i] = (uint8_t)(now[i] >> 8);
    out[M_MAXHP + 2 * i + 1] = (uint8_t)now[i];
  }
  // Only the bytes from the DVs to SpDef, and only if the foe is still the one read.
  uint8_t again[SHINY_GB_MON];
  if (!rd(ctx, t->enemyMon, again, sizeof again) || memcmp(again, mon, sizeof mon))
    return 0;
  wr(ctx, t->enemyMon + M_DVS, out + M_DVS, 2);
  wr(ctx, t->enemyMon + M_HP, out + M_HP, 14);
  return 1;
}

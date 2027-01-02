/* REPEL, PC anywhere and BIKE (field_items.h): FieldItems.kt's useFieldItem, Pc.kt's openPc and KeyItems.kt's
 * register in C - keep them in step. GPL-3.0. */
#include "field_items.h"

#include "../app/src/main/cpp/pk_call.h"
#include <mgba-util/crc32.h>
#include <mgba/core/core.h>
#include <string.h>

#define GBA_ROM 0x08000000u
#define HEAL_SCRIPT 0x0203FFD8u // where heal_party's script goes (Pc.kt's HEAL_SCRIPT)

const int repel_kinds[REPEL_KINDS][2] = {{86, 100}, {83, 200}, {84, 250}};
// FireRed / LeafGreen's BICYCLE; Ruby / Sapphire / Emerald's MACH and ACRO BIKE (KeyItems.BIKES).
static const int BIKES[] = {360, 259, 272};
static const int RODS[] = {264, 263, 262}; // SUPER, GOOD, OLD ROD: the best first

static const uint8_t *rom_at(const uint8_t *rom, size_t len, uint32_t addr, size_t n) {
  if (addr < GBA_ROM || addr - GBA_ROM > len || len - (addr - GBA_ROM) < n)
    return NULL;
  return rom + (addr - GBA_ROM);
}

static bool crc_is(const uint8_t *rom, size_t len, uint32_t fn, uint32_t crc) {
  const uint8_t *code = rom_at(rom, len, fn & ~1u, 32);
  return code && doCrc32(code, 32) == crc;
}

bool field_items_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len) {
  if (!cfg || !cfg->fieldVarGet || !rom)
    return false;
  const uint32_t fns[5] = {cfg->fieldVarGet, cfg->fieldVarSet, cfg->fieldCheckBag, cfg->fieldRemoveBag,
                           cfg->fieldLocked};
  for (int i = 0; i < 5; i++)
    if (!crc_is(rom, len, fns[i], cfg->fieldCrcs[i]))
      return false;
  return true;
}

bool pc_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len) {
  if (!field_items_supported(cfg, rom, len) || !cfg->pcSetupScript)
    return false;
  const uint8_t *entry = rom_at(rom, len, cfg->pcSpecials + 4u * (uint32_t)cfg->pcSpecial, 4);
  uint32_t fn = entry ? (uint32_t)entry[0] | entry[1] << 8 | entry[2] << 16 | (uint32_t)entry[3] << 24 : 0;
  return fn == cfg->pcFn && crc_is(rom, len, cfg->pcSetupScript, cfg->pcCrcs[0]) &&
         crc_is(rom, len, cfg->pcFn, cfg->pcCrcs[1]);
}

/* HealPlayerParty's first bytes in every agbcc build (Pc.kt's HEAL_CODE). */
static const uint8_t HEAL_CODE[] = {0xf0, 0xb5, 0x57, 0x46, 0x4e, 0x46, 0x45, 0x46, 0xe0, 0xb4, 0x81, 0xb0, 0x00, 0x20,
                                    0x80, 0x46, 0x2a, 0x48, 0x00, 0x78, 0x80, 0x45, 0x49, 0xd2, 0x29, 0x49, 0x8a, 0x46,
                                    0x6e, 0x46, 0x64, 0x20, 0x44, 0x46, 0x44, 0x43, 0x54, 0x44, 0x20, 0x1c};
/* SoulGold's (gcc, 96 byte Pokemon; Pc.kt's HEAL_SOULGOLD): up to its first call, and after it to the next. */
static const uint8_t HEAL_SOULGOLD[] = {0x70, 0xb5, 0x15, 0x4e, 0x33, 0x78, 0x00, 0x2b, 0x09, 0xd0, 0x00, 0x24, 0x13, 0x4d, 0x28, 0x00};
static const uint8_t HEAL_SOULGOLD_2[] = {0x33, 0x78, 0x01, 0x34, 0x60, 0x35, 0xa3, 0x42, 0xf7, 0xd8, 0x00, 0x26, 0x00,
                                          0x25, 0x02, 0xe0, 0x01, 0x35, 0x1e, 0x2d, 0x0f, 0xd0, 0x29, 0x00, 0x30, 0x00};
bool heal_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len) {
  if (!pc_supported(cfg, rom, len))
    return false;
  const uint8_t *entry = rom_at(rom, len, cfg->pcSpecials, 4);
  uint32_t fn = entry ? (uint32_t)entry[0] | entry[1] << 8 | entry[2] << 16 | (uint32_t)entry[3] << 24 : 0;
  if ((fn & 1) == 0 || fn < GBA_ROM)
    return false;
  if (cfg->pcHealSong) // a build whose special 0 was checked by hand; pc_supported says it's this one
    return true;
  const uint8_t *code = rom_at(rom, len, fn & ~1u, sizeof HEAL_CODE);
  if (code && !memcmp(code, HEAL_CODE, sizeof HEAL_CODE))
    return true;
  code = rom_at(rom, len, fn & ~1u, sizeof HEAL_SOULGOLD + 4 + sizeof HEAL_SOULGOLD_2);
  return code && !memcmp(code, HEAL_SOULGOLD, sizeof HEAL_SOULGOLD) &&
         !memcmp(code + sizeof HEAL_SOULGOLD + 4, HEAL_SOULGOLD_2, sizeof HEAL_SOULGOLD_2);
}

bool bike_supported(const struct pd_config *cfg) {
  return cfg && cfg->fieldVarGet && (cfg->moneyOff == 0x290 || cfg->moneyOff == 0x490);
}

static uint32_t save_block1(struct mCore *core, const struct pd_config *cfg) {
  uint32_t sb1 = cfg->staticSaveBlocks ? cfg->saveBlock1Ptr : core->busRead32(core, cfg->saveBlock1Ptr);
  return sb1 >= 0x02000000u && sb1 < 0x02040000u ? sb1 : 0;
}

int repel_steps(struct mCore *core, const struct pd_config *cfg) {
  if (!cfg || !cfg->repelVar || !cfg->varsOff)
    return 0;
  uint32_t sb1 = save_block1(core, cfg);
  return sb1 ? core->busRead16(core, sb1 + cfg->varsOff + 2u * (uint32_t)(cfg->repelVar - 0x4000)) : 0;
}

int bag_count(const struct pd_snapshot *snap, int item) {
  int n = 0;
  if (!snap || !snap->valid || !snap->bagOk)
    return 0;
  for (int p = 0; p < PD_POCKET_COUNT; p++)
    for (int i = 0; i < snap->bag[p].count && i < PD_POCKET_SLOTS; i++)
      if (snap->bag[p].items[i].id == item)
        n += snap->bag[p].items[i].quantity;
  return n;
}

int bag_bike(const struct pd_snapshot *snap) {
  for (size_t i = 0; i < sizeof BIKES / sizeof *BIKES; i++)
    if (bag_count(snap, BIKES[i]) > 0)
      return BIKES[i];
  return 0;
}

int bag_rod(const struct pd_snapshot *snap) {
  for (size_t i = 0; i < sizeof RODS / sizeof *RODS; i++)
    if (bag_count(snap, RODS[i]) > 0)
      return RODS[i];
  return 0;
}

static bool call(struct mCore *core, uint32_t fn, uint32_t a0, uint32_t a1, uint32_t *r0) {
  const uint32_t args[4] = {a0, a1, 0, 0};
  uint32_t got = 0;
  if (!pk_call(core, fn, args, &got))
    return false;
  if (r0)
    *r0 = got;
  return true;
}

bool field_locked(struct mCore *core, const struct pd_config *cfg) {
  uint32_t r = 1;
  return !call(core, cfg->fieldLocked, 0, 0, &r) || r != 0;
}

bool field_locked_at(struct mCore *core, uint32_t fn) {
  uint32_t r = 1;
  return !fn || !call(core, fn, 0, 0, &r) || r != 0;
}

// The checks every one of them makes first: the code, a battle, a menu, the field's controls.
static enum item_result gate(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                             bool busy, bool battle) {
  if (!field_items_supported(cfg, rom, len) || !pk_call_safe(core))
    return ITEM_FAILED;
  if (battle)
    return ITEM_IN_BATTLE;
  if (busy || field_locked(core, cfg))
    return ITEM_NOT_NOW;
  return ITEM_USED;
}

enum item_result repel_use(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                           int item, bool busy, bool battle, int *steps) {
  *steps = 0;
  bool repel = false;
  for (int i = 0; i < 4; i++)
    repel |= cfg->repelItems[i] && cfg->repelItems[i] == item;
  enum item_result r = gate(core, cfg, rom, len, busy, battle);
  if (!repel || r != ITEM_USED)
    return repel ? r : ITEM_FAILED;
  uint32_t v = 0;
  if (!call(core, cfg->fieldVarGet, (uint32_t)cfg->repelVar, 0, &v))
    return ITEM_FAILED;
  if ((v & 0xFFFF) != 0)
    return ITEM_STILL_ACTIVE;
  if (!call(core, cfg->fieldCheckBag, (uint32_t)item, 1, &v))
    return ITEM_FAILED;
  if (v != 1)
    return ITEM_NONE_LEFT;
  // struct Item: name, id, price, holdEffect, then holdEffectParam (a Repel's steps); 30 bytes after the name.
  int param = cfg->itemParamOffset ? cfg->itemParamOffset : cfg->itemNameLen + 5;
  const uint8_t *p = rom_at(rom, len, cfg->gItems + (uint32_t)item * (uint32_t)(cfg->itemNameLen + 30) + (uint32_t)param, 1);
  if (!p || !*p)
    return ITEM_FAILED;
  if (!call(core, cfg->fieldVarSet, (uint32_t)cfg->repelVar, *p, NULL) ||
      !call(core, cfg->fieldRemoveBag, (uint32_t)item, 1, &v) || v != 1)
    return ITEM_FAILED;
  *steps = *p;
  return ITEM_USED;
}

enum item_result pc_open(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len, bool busy,
                         bool battle) {
  if (!pc_supported(cfg, rom, len))
    return ITEM_FAILED;
  enum item_result r = gate(core, cfg, rom, len, busy, battle);
  if (r != ITEM_USED)
    return r;
  // lockall; special N; waitstate; releaseall; end (Gen 3's script opcodes, the same in both engines).
  const uint8_t script[7] = {0x69, 0x25, (uint8_t)cfg->pcSpecial, (uint8_t)(cfg->pcSpecial >> 8), 0x27, 0x6B, 0x02};
  for (int i = 0; i < 7; i++)
    core->busWrite8(core, cfg->pcScript + (uint32_t)i, script[i]);
  for (int i = 0; i < 7; i++)
    if (core->busRead8(core, cfg->pcScript + (uint32_t)i) != script[i])
      return ITEM_FAILED;
  return call(core, cfg->pcSetupScript, cfg->pcScript, 0, NULL) ? ITEM_USED : ITEM_FAILED;
}

enum item_result heal_party(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len, bool busy,
                            bool battle) {
  if (!heal_supported(cfg, rom, len))
    return ITEM_FAILED;
  enum item_result r = gate(core, cfg, rom, len, busy, battle);
  if (r != ITEM_USED)
    return r;
  // The nurse's song (MUS_HEAL): FireRed's, LeafGreen's and Ultra Violet's 256; Emerald's, Ruby's and Sapphire's 368.
  const uint8_t *code = rom_at(rom, len, GBA_ROM + 0xAC, 3);
  const bool kanto = code && (!memcmp(code, "BPR", 3) || !memcmp(code, "BPG", 3) || !memcmp(code, "PUV", 3));
  const unsigned song = cfg->pcHealSong ? (unsigned)cfg->pcHealSong : kanto ? 256 : 368;
  // lockall; special 0 (HealPlayerParty); playfanfare SONG; waitfanfare; releaseall; end. In EWRAM no build's symbols
  // reach, before pc_open's script.
  const uint8_t script[10] = {0x69, 0x25, 0x00, 0x00, 0x31, (uint8_t)song, (uint8_t)(song >> 8), 0x32, 0x6B, 0x02};
  for (uint32_t i = 0; i < sizeof script; i++)
    core->busWrite8(core, HEAL_SCRIPT + i, script[i]);
  for (uint32_t i = 0; i < sizeof script; i++)
    if (core->busRead8(core, HEAL_SCRIPT + i) != script[i])
      return ITEM_FAILED;
  return call(core, cfg->pcSetupScript, HEAL_SCRIPT, 0, NULL) ? ITEM_USED : ITEM_FAILED;
}

enum item_result bike_register(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                               int item, bool busy, bool battle, uint16_t *old) {
  if (!bike_supported(cfg))
    return ITEM_FAILED;
  enum item_result r = gate(core, cfg, rom, len, busy, battle);
  if (r != ITEM_USED)
    return r;
  uint32_t sb1 = save_block1(core, cfg);
  if (!sb1)
    return ITEM_FAILED;
  uint32_t reg = sb1 + cfg->moneyOff + 6;
  *old = core->busRead16(core, reg);
  if (*old > 0x3FF) // not a sane item id: not the register after all
    return ITEM_FAILED;
  core->busWrite16(core, reg, (uint16_t)item);
  return core->busRead16(core, reg) == (uint16_t)item ? ITEM_USED : ITEM_FAILED;
}

void bike_restore(struct mCore *core, const struct pd_config *cfg, int item, uint16_t old) {
  uint32_t sb1 = save_block1(core, cfg);
  if (sb1 && core->busRead16(core, sb1 + cfg->moneyOff + 6) == (uint16_t)item)
    core->busWrite16(core, sb1 + cfg->moneyOff + 6, old);
}

#define MON_SIZE 100u
#define MON_DATA_PERSONALITY 0u
#define MON_DATA_IS_EGG 45u
#define EVO_MODE_TRADE 1u

bool trade_evo_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len) {
  if (!field_items_supported(cfg, rom, len) || !cfg->tradeEvoTarget || !cfg->partyFns)
    return false;
  const uint32_t fns[4] = {cfg->tradeEvoTarget, cfg->tradeEvoScene, cfg->tradeReturnToField, cfg->tradeLockControls};
  for (int i = 0; i < 4; i++)
    if (!crc_is(rom, len, fns[i], cfg->tradeCrcs[i]))
      return false;
  return true;
}

static bool call4(struct mCore *core, uint32_t fn, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t *r0) {
  const uint32_t args[4] = {a0, a1, a2, a3};
  uint32_t got = 0;
  if (!pk_call(core, fn, args, &got))
    return false;
  if (r0)
    *r0 = got;
  return true;
}

bool trade_evo_targets(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                       int target[6], uint32_t personality[6]) {
  for (int i = 0; i < 6; i++)
    target[i] = 0, personality[i] = 0;
  if (!trade_evo_supported(cfg, rom, len) || !pk_call_safe(core))
    return false;
  const struct pd_party_fns *p = cfg->partyFns;
  unsigned count = core->busRead8(core, p->partyCount);
  if (count > 6)
    count = 6;
  for (unsigned slot = 0; slot < count; slot++) {
    uint32_t mon = p->party + slot * MON_SIZE, egg = 1, to = 0;
    if (!call(core, p->getMonData, mon, MON_DATA_IS_EGG + (uint32_t)p->monFieldShift, &egg) || egg)
      continue;
    uint8_t saved[MON_SIZE];
    for (uint32_t i = 0; i < MON_SIZE; i++)
      saved[i] = (uint8_t)core->busRead8(core, mon + i);
    bool ok = call4(core, cfg->tradeEvoTarget, mon, EVO_MODE_TRADE, 0, 0, &to);
    for (uint32_t i = 0; i < MON_SIZE; i++)
      core->busWrite8(core, mon + i, saved[i]);
    if (!ok || !(to & 0xFFFF))
      continue;
    target[slot] = (int)(to & 0xFFFF);
    call(core, p->getMonData, mon, MON_DATA_PERSONALITY, &personality[slot]);
  }
  return true;
}

enum item_result trade_evolve(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                              int slot, uint32_t personality, bool busy, bool battle) {
  if (!trade_evo_supported(cfg, rom, len))
    return ITEM_FAILED;
  enum item_result g = gate(core, cfg, rom, len, busy, battle);
  if (g != ITEM_USED)
    return g;
  const struct pd_party_fns *p = cfg->partyFns;
  unsigned count = core->busRead8(core, p->partyCount);
  if (slot < 0 || slot >= 6 || (unsigned)slot >= count)
    return ITEM_MOVED;
  uint32_t mon = p->party + (uint32_t)slot * MON_SIZE, got = 0, egg = 1, to = 0;
  if (!call(core, p->getMonData, mon, MON_DATA_PERSONALITY, &got) || got != personality)
    return ITEM_MOVED;
  if (!call(core, p->getMonData, mon, MON_DATA_IS_EGG + (uint32_t)p->monFieldShift, &egg) || egg)
    return ITEM_NO_EVOLUTION;
  // The real thing from here: a held-item evolution's item is used up, as in a trade.
  if (!call4(core, cfg->tradeEvoTarget, mon, EVO_MODE_TRADE, 0, 0, &to) || !(to & 0xFFFF))
    return ITEM_NO_EVOLUTION;
  core->busWrite32(core, cfg->tradeAfterEvolution, cfg->tradeReturnToField | 1u);
  call(core, cfg->tradeLockControls, 0, 0, NULL);
  if (!call4(core, cfg->tradeEvoScene, mon, to & 0xFFFF, 0, (uint32_t)slot, NULL))
    return ITEM_FAILED;
  return ITEM_USED;
}

#define MON_DATA_SANITY_IS_BAD_EGG 4u
#define MON_DATA_FRIENDSHIP 32u
// The daycare's step counter in Emerald's SaveBlock1 (pret's global.h: daycare.stepCounter); one below the 255
// TryProduceOrHatchEgg looks for, so the next step reaches it.
#define EMERALD_DAYCARE_STEP_COUNTER 0x314Cu
#define STEP_COUNTER_NEXT_STEP 254u

uint32_t quick_hatch_counter_off(const struct pd_game *game) {
  if (!game || !game->cfg || game->kind != PD_GAME_EMERALD || strncmp(game->code, "BPE", 3) != 0)
    return 0;
  return game->guide == PD_GUIDE_EMERALD || game->guide == PD_GUIDE_EMERALD_KAIZO ? EMERALD_DAYCARE_STEP_COUNTER : 0;
}

bool quick_hatch_supported(const struct pd_game *game, const uint8_t *rom, size_t len) {
  if (!quick_hatch_counter_off(game) || !field_items_supported(game->cfg, rom, len) || !game->cfg->partyFns)
    return false;
  const struct pd_party_fns *p = game->cfg->partyFns;
  // FieldItems.kt's fieldItemCodeMatches: GetMonData and SetMonData are the party table's first two.
  return p->setMonData && p->scratch && crc_is(rom, len, p->getMonData, p->codeCrcs[0]) &&
         crc_is(rom, len, p->setMonData, p->codeCrcs[1]);
}

enum item_result quick_hatch(struct mCore *core, const struct pd_game *game, const uint8_t *rom, size_t len, int slot,
                             uint32_t personality, bool busy, bool battle) {
  if (!quick_hatch_supported(game, rom, len))
    return ITEM_FAILED;
  const struct pd_config *cfg = game->cfg;
  enum item_result g = gate(core, cfg, rom, len, busy, battle);
  if (g != ITEM_USED)
    return g;
  const struct pd_party_fns *p = cfg->partyFns;
  unsigned count = core->busRead8(core, p->partyCount);
  if (slot < 0 || slot >= 6 || (unsigned)slot >= count)
    return ITEM_MOVED;
  const uint32_t isEgg = MON_DATA_IS_EGG + (uint32_t)p->monFieldShift;
  const uint32_t friendship = MON_DATA_FRIENDSHIP + (uint32_t)p->monFieldShift;
  uint32_t mon = p->party + (uint32_t)slot * MON_SIZE, got = 0, v = 0;
  if (!call(core, p->getMonData, mon, MON_DATA_PERSONALITY, &got) || got != personality)
    return ITEM_MOVED;
  if (!call(core, p->getMonData, mon, isEgg, &v) || !v)
    return ITEM_NOT_EGG;
  if (!call(core, p->getMonData, mon, MON_DATA_SANITY_IS_BAD_EGG, &v) || v)
    return ITEM_NOT_EGG;
  // The game hatches the first Egg at 0 cycles in party order: one ahead would hatch instead. Refused before a write.
  for (int i = 0; i < slot; i++) {
    uint32_t ahead = p->party + (uint32_t)i * MON_SIZE;
    if (!call(core, p->getMonData, ahead, isEgg, &v) || !v)
      continue;
    if (!call(core, p->getMonData, ahead, MON_DATA_SANITY_IS_BAD_EGG, &v) || v)
      continue;
    if (call(core, p->getMonData, ahead, friendship, &v) && v == 0)
      return ITEM_EGG_AHEAD;
  }
  uint32_t sb1 = save_block1(core, cfg), counter = sb1 + quick_hatch_counter_off(game);
  if (!sb1 || counter >= 0x02040000u)
    return ITEM_FAILED;
  // The Egg's cycles to 0: SetMonData reads the value through a pointer (a byte for FRIENDSHIP), from scratch RAM.
  uint8_t before[2] = {(uint8_t)core->busRead8(core, p->scratch), (uint8_t)core->busRead8(core, p->scratch + 1)};
  core->busWrite8(core, p->scratch, 0);
  core->busWrite8(core, p->scratch + 1, 0);
  bool set = call4(core, p->setMonData, mon, friendship, p->scratch, 0, NULL);
  core->busWrite8(core, p->scratch, before[0]);
  core->busWrite8(core, p->scratch + 1, before[1]);
  if (!set || !call(core, p->getMonData, mon, friendship, &v) || v != 0)
    return ITEM_FAILED;
  core->busWrite8(core, counter, STEP_COUNTER_NEXT_STEP);
  return core->busRead8(core, counter) == STEP_COUNTER_NEXT_STEP ? ITEM_HATCHING : ITEM_FAILED;
}

const char *item_reason(enum item_result r) {
  switch (r) {
  case ITEM_HATCHING: return "Take one step and it hatches.";
  case ITEM_NOT_EGG: return "This one won't hatch.";
  case ITEM_EGG_AHEAD: return "An Egg higher in your party hatches first. Hatch that one, then this one.";
  case ITEM_NO_EVOLUTION: return "It won't evolve by trading right now.";
  case ITEM_MOVED: return "Your party changed: open the summary again.";
  case ITEM_STILL_ACTIVE: return "The last one is still working.";
  case ITEM_NOT_NOW: return "Not now: close the game's menus and battles first.";
  case ITEM_IN_BATTLE: return "You can't do that during a battle.";
  case ITEM_NONE_LEFT: return "None left in the bag.";
  case ITEM_USED: return NULL;
  default: return "It can't be used here.";
  }
}

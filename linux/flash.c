/* FLASH from the QUICK MENU (flash.h): app/.../companion/data/Flash.kt's useFlash / flashDark over the config's
 * generated FLASH fields - keep the two in step. The party comes from the snapshot (the moves the companion already
 * reads) rather than GetMonData, the field's lock from the host's scene, as FLY's (fly.c). GPL-3.0. */
#include "flash.h"

#include "../app/src/main/cpp/pk_call.h"
#include <mgba-util/crc32.h>
#include <mgba/core/core.h>

#define FLASH_MOVE 148
#define GBA_ROM 0x08000000u

static const uint8_t *rom_at(const uint8_t *rom, size_t len, uint32_t addr, size_t n) {
  if (addr < GBA_ROM || addr - GBA_ROM > len || len - (addr - GBA_ROM) < n)
    return NULL;
  return rom + (addr - GBA_ROM);
}

// The functions the CRCs check, in FlashFns.functions' order: FlagGet, SetUpFieldMove_Flash, the callbacks.
static int functions(const struct pd_config *cfg, uint32_t out[4]) {
  int n = 0;
  out[n++] = cfg->flashFlagGet;
  out[n++] = cfg->flashSetUp;
  for (int i = 0; i < 2 && cfg->flashCallbacks[i]; i++)
    out[n++] = cfg->flashCallbacks[i];
  return n;
}

bool flash_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len) {
  if (!cfg || !cfg->flashFlagGet || !rom)
    return false;
  uint32_t fns[4];
  int n = functions(cfg, fns);
  for (int i = 0; i < n; i++) {
    const uint8_t *code = rom_at(rom, len, fns[i] & ~1u, 32);
    if (!code || doCrc32(code, 32) != cfg->flashCrcs[i])
      return false;
  }
  return true;
}

int flash_flasher(const struct pd_snapshot *snap) {
  if (!snap || !snap->valid)
    return -1;
  for (int i = 0; i < snap->partyCount && i < PD_PARTY_SIZE; i++) {
    const struct pd_mon *m = &snap->party[i];
    if (m->species == 0 || m->species == PD_SPECIES_EGG)
      continue;
    for (int k = 0; k < PD_NUM_MOVES; k++)
      if (m->moves[k] == FLASH_MOVE)
        return i;
  }
  return -1;
}

static bool call(struct mCore *core, uint32_t fn, uint32_t a0, uint32_t *r0) {
  const uint32_t args[4] = {a0, 0, 0, 0};
  uint32_t got = 0;
  if (!pk_call(core, fn, args, &got))
    return false;
  if (r0)
    *r0 = got;
  return true;
}

enum flash_result flash_use(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                            const struct pd_snapshot *snap, bool busy, bool battle) {
  if (!flash_supported(cfg, rom, len))
    return FLASH_FAILED;
  if (battle)
    return FLASH_IN_BATTLE;
  if (busy)
    return FLASH_NOT_NOW;
  if (!pk_call_safe(core))
    return FLASH_FAILED;
  int slot = flash_flasher(snap);
  if (slot < 0)
    return FLASH_NO_FLASHER;
  uint32_t r = 0;
  if (!call(core, cfg->flashFlagGet, (uint32_t)cfg->flashBadgeFlag, &r))
    return FLASH_FAILED;
  if (r != 1)
    return FLASH_NO_BADGE;
  uint32_t oldCb2 = core->busRead32(core, cfg->flashMenuCb), oldPost = core->busRead32(core, cfg->flashPostCb);
  uint8_t oldSlot = (uint8_t)core->busRead8(core, cfg->flashSlot);
  core->busWrite8(core, cfg->flashSlot, (uint8_t)slot);
  uint32_t ok = 0;
  if (!call(core, cfg->flashSetUp, 0, &ok)) {
    core->busWrite8(core, cfg->flashSlot, oldSlot);
    return FLASH_FAILED;
  }
  uint32_t post = core->busRead32(core, cfg->flashPostCb);
  // Nothing of the party menu's stays behind: its callbacks are for a menu that never opened.
  core->busWrite32(core, cfg->flashMenuCb, oldCb2);
  core->busWrite32(core, cfg->flashPostCb, oldPost);
  if (ok != 1) {
    core->busWrite8(core, cfg->flashSlot, oldSlot);
    uint32_t lit = 0;
    return call(core, cfg->flashFlagGet, (uint32_t)cfg->flashLitFlag, &lit) && lit == 1 ? FLASH_ALREADY_LIT
                                                                                         : FLASH_CANT_USE_HERE;
  }
  // The cut-in reads the slot a few frames on (GetCursorSelectionMonId): it stays the flasher's. Only a callback the
  // config names is called, never a pointer the companion doesn't know.
  bool known = false;
  for (int i = 0; i < 2 && cfg->flashCallbacks[i]; i++)
    known |= (post & ~1u) == (cfg->flashCallbacks[i] & ~1u);
  if (!known || !call(core, post, 0, NULL))
    return FLASH_FAILED;
  return FLASH_OK;
}

bool flash_dark_here(struct mCore *core, const struct pd_config *cfg) {
  if (!cfg || !cfg->flashMapHeader)
    return false;
  return core->busRead8(core, cfg->flashMapHeader + (uint32_t)cfg->flashCaveOff) == 1;
}

const char *flash_reason(enum flash_result r) {
  switch (r) {
  case FLASH_NOT_NOW: return "Not now: close the game's menus and battles first.";
  case FLASH_IN_BATTLE: return "You can't do that during a battle.";
  case FLASH_NO_BADGE: return "FLASH needs a new BADGE first.";
  case FLASH_NO_FLASHER: return "No one in your party knows FLASH";
  case FLASH_CANT_USE_HERE: return "It isn't dark here";
  case FLASH_ALREADY_LIT: return "This place is lit already.";
  default: return "It can't be used here.";
  }
}

/* FLASH from the QUICK MENU: the app's Flash.kt (useFlash, flashDark) in C, over the config's FLASH fields (pd_config's
 * flash*, generated from gamedata/'s FLASH_* records) and the game's own functions (pk_call). GPL-3.0, see ../NOTICE. */
#ifndef POCKET_FLASH_H
#define POCKET_FLASH_H
#include "pd_game.h"
#include "pd_snapshot.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct mCore;

/* Flash.kt's FlashResult. */
enum flash_result {
  FLASH_OK,            // the game's FLASH is on its way (the cut-in, then the light)
  FLASH_NOT_NOW,       // the field's controls held (a text box, a menu), or not on the field
  FLASH_IN_BATTLE,
  FLASH_NO_BADGE,
  FLASH_NO_FLASHER,    // nobody in the party knows FLASH
  FLASH_CANT_USE_HERE, // not a dark place: the game's "Can't use that here."
  FLASH_ALREADY_LIT,
  FLASH_FAILED,        // the game's code isn't where the config says, or a call didn't return
};

/* Whether this ROM ([rom], the bytes from 0x08000000) has the config's FLASH functions where it says. */
bool flash_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len);
/* The first party Pokémon (not an egg) that knows FLASH, or -1. */
int flash_flasher(const struct pd_snapshot *snap);
/* FLASH, the party menu's checks in its order and then the field move: the flasher under the party cursor,
 * SetUpFieldMove_Flash, both callbacks put back, the post-menu one it set called now (only one the config names).
 * [busy]: not on the plain field. Between frames, when pk_call_safe says so. */
enum flash_result flash_use(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                            const struct pd_snapshot *snap, bool busy, bool battle);
/* Whether this map is a cave (gMapHeader.cave), from RAM alone: the quick menu dims FLASH elsewhere. */
bool flash_dark_here(struct mCore *core, const struct pd_config *cfg);
/* The words for a result other than FLASH_OK (QuickMenu.kt's flashMessage). */
const char *flash_reason(enum flash_result r);

#endif

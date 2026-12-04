/* SKIP ANIMATIONS: the game's own BATTLE SCENE option (OFF skips the moves' animations), set in the running
 * game's RAM. SaveBlock2's options word at 0x14 holds it (optionsBattleSceneOff, bit 10) in the retail Gen 3 games:
 * Ruby, Sapphire, FireRed, LeafGreen and Emerald. A ROM hack may have moved it, so only those. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_BATTLE_SCENE_H
#define POCKET_BATTLE_SCENE_H
#include <stdbool.h>
#include <stdint.h>

#include "pd_game.h"
#include "pd_snapshot.h"

typedef bool (*battle_scene_write_fn)(void *ctx, uint32_t addr, uint8_t value);

/* The game is one whose options word is known. */
bool battle_scene_fits(const struct pd_game *g);
/* The game's BATTLE SCENE: 1 OFF (animations skipped), 0 ON, -1 when it can't be read or the options don't look
 * like options (a title screen's empty SaveBlock2, a block not set up yet). */
int battle_scene_off(const struct pd_game *g, pd_read_fn read, void *ctx);
/* BATTLE SCENE set OFF (true) or ON; false when it can't be read as above. Only that bit changes. */
bool battle_scene_set(const struct pd_game *g, pd_read_fn read, battle_scene_write_fn write, void *ctx, bool off);
#endif

/* REPEL, PC anywhere and BIKE from the QUICK MENU: the app's FieldItems.kt (useFieldItem), Pc.kt (openPc) and
 * KeyItems.kt (the SELECT register) in C, over the config's generated field-item fields and the game's own
 * functions (pk_call). GPL-3.0, see ../NOTICE. */
#ifndef POCKET_FIELD_ITEMS_H
#define POCKET_FIELD_ITEMS_H
#include "pd_game.h"
#include "pd_snapshot.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct mCore;

enum item_result {
  ITEM_USED,
  ITEM_STILL_ACTIVE, // a Repel is still working
  ITEM_NOT_NOW,      // the field's controls held, a menu, not on the field
  ITEM_IN_BATTLE,
  ITEM_NONE_LEFT,
  ITEM_FAILED,       // the game's code isn't where the config says, or a call didn't return
  ITEM_NO_EVOLUTION, // TRADE EVOLUTIONS: it doesn't evolve by trading now
  ITEM_MOVED,        // ... the party changed under the summary
  ITEM_NOT_EGG,      // QUICK HATCH: it isn't an Egg (or is a Bad Egg)
  ITEM_EGG_AHEAD,    // ... an Egg higher in the party is ready and would hatch instead
  ITEM_HATCHING,     // ... set: it hatches on the next step
};

/* REPEL's kinds, weakest first (QuickMenuSettings.kt's REPEL_KINDS): item id, steps. */
#define REPEL_KINDS 3
extern const int repel_kinds[REPEL_KINDS][2];

/* Whether this ROM ([rom]: its bytes from 0x08000000) has the config's field functions (VarGet ... the field lock). */
bool field_items_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len);
/* ... and the PC's: ScriptContext_SetupScript, gSpecials' entry. */
bool pc_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len);
/* ... and HEAL's: gSpecials' first entry is the game's own HealPlayerParty (the nurse's), by its code. */
bool heal_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len);
/* BIKE: a layout the SELECT register is known in (SaveBlock1.registeredItem = money + 6: FireRed's / Emerald's). */
bool bike_supported(const struct pd_config *cfg);

/* The steps left on the Repel working now (0 = none): VAR_REPEL_STEP_COUNT, read from SaveBlock1's vars. */
int repel_steps(struct mCore *core, const struct pd_config *cfg);
/* How many of [item] the bag holds (the snapshot's). */
int bag_count(const struct pd_snapshot *snap, int item);
/* The first bike the bag holds (FireRed's BICYCLE, Emerald's MACH / ACRO), or 0. */
int bag_bike(const struct pd_snapshot *snap);
/* The best rod the bag holds (SUPER, GOOD, OLD ROD: KeyItems.RODS), or 0. ROD registers it to SELECT as BIKE does. */
int bag_rod(const struct pd_snapshot *snap);

/* Uses the Repel [item] the game's way: VarGet (none still working), CheckBagHasItem, VarSet(steps = its gItems
 * holdEffectParam), RemoveBagItem. [steps] gets its steps. Between frames, when pk_call_safe says so. */
enum item_result repel_use(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                           int item, bool busy, bool battle, int *steps);
/* The game's own PC, as a PC's script opens it: lockall; special ShowPokemonStorageSystemPC; waitstate;
 * releaseall; end - written to the config's script address and run by ScriptContext_SetupScript. */
enum item_result pc_open(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len, bool busy,
                         bool battle);
/* HEAL: the whole party's HP, PP and status as the nurse gives them back, by the game's own routine and with her song:
 * lockall; special HealPlayerParty; playfanfare; waitfanfare; releaseall; end, run as pc_open's. The save isn't
 * touched: the game keeps it at the next in-game save. */
enum item_result heal_party(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len, bool busy,
                            bool battle);
/* BIKE's first step: [item] into the SELECT register; [old] gets the player's own registered item (put back with
 * bike_restore once the game took SELECT). The host then presses SELECT for the game. */
enum item_result bike_register(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                               int item, bool busy, bool battle, uint16_t *old);
void bike_restore(struct mCore *core, const struct pd_config *cfg, int item, uint16_t old);
/* Whether the field's controls are held now (ArePlayerFieldControlsLocked; true if it can't be asked). */
bool field_locked(struct mCore *core, const struct pd_config *cfg);
/* ... by the function's own address (a game whose other field functions aren't mapped: Monomyth's LEVEL UP ALL). */
bool field_locked_at(struct mCore *core, uint32_t fn);
/* TRADE EVOLUTIONS (TradeEvolution.kt): this ROM has the config's evolution functions where they're expected. */
bool trade_evo_supported(const struct pd_config *cfg, const uint8_t *rom, size_t len);
/* What each party slot would become by trade right now (0 = nothing), asked of the game on each slot with its bytes
 * put back after, so a held item isn't spent by asking; [personality] gets each slot's. Between frames only. */
bool trade_evo_targets(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                       int target[6], uint32_t personality[6]);
/* Evolves party slot [slot] as a trade would: the game's checks again, then its own evolution scene, which hands the
 * field back when it ends. */
enum item_result trade_evolve(struct mCore *core, const struct pd_config *cfg, const uint8_t *rom, size_t len,
                              int slot, uint32_t personality, bool busy, bool battle);
/* QUICK HATCH (QuickHatch.kt): where this ROM keeps SaveBlock1's daycare step counter, or 0 where HATCH isn't offered.
 * Retail Emerald in every language and its Kaizo / randomized builds (English's save layout), not the rebuilds whose
 * SaveBlock1 moved (Legacy, Recharged) or Ruby / Sapphire. */
uint32_t quick_hatch_counter_off(const struct pd_game *game);
/* ... and this ROM has the field functions and the party's GetMonData / SetMonData where the config says. */
bool quick_hatch_supported(const struct pd_game *game, const uint8_t *rom, size_t len);
/* Makes party slot [slot] ([personality]), an Egg, hatch on the player's next step, the game's own way: its egg cycles
 * (MON_DATA_FRIENDSHIP) to 0 through SetMonData and the daycare's step counter to 254, so TryProduceOrHatchEgg starts
 * the hatch on the next step. Refused when an Egg ahead of it is already at 0 (that one would hatch instead).
 * ITEM_HATCHING when set. Between frames, on the free field. */
enum item_result quick_hatch(struct mCore *core, const struct pd_game *game, const uint8_t *rom, size_t len, int slot,
                             uint32_t personality, bool busy, bool battle);
/* What happened, in the app's words (ItemsScreen.kt's itemUseMessage). */
const char *item_reason(enum item_result r);

#endif

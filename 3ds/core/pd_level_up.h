// SPDX-License-Identifier: GPL-3.0-or-later
// LEVEL UP ALL (upstream 1.7.0's LevelUpAll.kt and LevelUpAllFlow.kt, in C): every Pokemon the player owns brought up
// to one level, written straight into the running game's party and PC records (nothing reaches the save file until the
// player saves in the game). Monomyth v1.0 / v1.1 only: its storage is vanilla's 14 x 30 x 80 under its own key.
//
// Level evolutions (and level + ATTACK vs DEFENSE) happen silently, with the rename and the Pokedex marks the game's
// own would make; new moves are skipped unless the player asks for each. Eggs, Bad Eggs and Pokemon at or past the
// target are left alone. A party record gets its level byte and stats worked out as CalculateMonStats does; a box
// record keeps only experience, so its level follows from that.
//
// The host reads the roster through pd_lvl_read_roster when the player opens it, and writes with pd_lvl_apply on a
// free field; the companion (pd_ui_level_up.c) walks the player through the pop-ups in between.
#ifndef PD_LEVEL_UP_H
#define PD_LEVEL_UP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pd_game;
struct pd_snapshot;

#define PD_LVL_PARTY 6
#define PD_LVL_BOXES 14
#define PD_LVL_BOX_SLOTS (PD_LVL_BOXES * 30)
#define PD_LVL_SLOTS (PD_LVL_PARTY + PD_LVL_BOX_SLOTS)
#define PD_LVL_LEARN 24  // moves a climb can pass on the way
#define PD_LVL_STAGES 4  // evolutions a climb can take

// Where a build keeps what LEVEL UP ALL reads past its config (the app's LevelUpTables, FIELD_ITEMS_MONOMYTH's lock).
struct pd_lvl_tables {
    uint32_t wildHeaders;             // the build's config says which build it is by this
    uint32_t storagePtr;              // gPokemonStoragePtr: u8 currentBox + padding, then boxes[14][30] of 80 bytes
    uint32_t speciesNames;            // gSpeciesNames: 11 bytes a name
    uint32_t battleMoves;             // gBattleMoves: 16 bytes a move, its base PP at +5
    int everstone;                    // the held item that stops evolutions
    uint32_t fieldLocked, lockedCrc;  // ArePlayerFieldControlsLocked and its first 32 bytes' CRC32
};
// The build's tables, or NULL where LEVEL UP ALL isn't offered (every game but Monomyth v1.0 / v1.1 with its DEX).
const struct pd_lvl_tables* pd_lvl_tables_for(const struct pd_game* g);

typedef bool (*pd_lvl_read_fn)(void* ctx, uint32_t addr, void* out, size_t n);
typedef bool (*pd_lvl_write_fn)(void* ctx, uint32_t addr, const void* in, size_t n);

// One filled party or box slot as it was read (80 bytes for a box record, 100 for a party one).
struct pd_lvl_slot {
    uint32_t addr;
    bool party;
    uint8_t rec[100];
};

// What one record becomes: [species] its last stage at [newLevel], [learnable] the moves it passed on the way and
// doesn't know, [stages] every species it evolves into; [moves] its moves after ASK FOR EACH ([teach] when changed).
struct pd_lvl_plan {
    int slot;
    int oldLevel, newLevel, species, oldSpecies;
    uint16_t learnable[PD_LVL_LEARN];
    int learnCount;
    uint16_t stages[PD_LVL_STAGES];
    int stageCount;
    uint16_t known[4], moves[4];
    bool teach;
};

enum pd_lvl_scope { PD_LVL_ALL, PD_LVL_PARTY_ONLY, PD_LVL_PC_ONLY, PD_LVL_SCOPES };
enum pd_lvl_result { PD_LVL_DONE, PD_LVL_NOT_NOW, PD_LVL_CHANGED, PD_LVL_FAILED };

// The pop-ups, in their order (LevelUpStep).
enum pd_lvl_step {
    PD_LVL_STEP_NONE,
    PD_LVL_STEP_WHO,     // PARTY AND PC / PARTY ONLY / PC ONLY
    PD_LVL_STEP_TARGET,  // HIGHEST / NEXT BOSS / PICK A LEVEL
    PD_LVL_STEP_PICK,    // a level of the player's own
    PD_LVL_STEP_MOVES,   // SKIP THEM ALL / ASK FOR EACH
    PD_LVL_STEP_CONFIRM, // RAISE
    PD_LVL_STEP_ASK,     // a full Pokemon could learn a move: which to forget
    PD_LVL_STEP_WRITE,   // answered: the host writes it (PD_ACTION_LEVEL_UP_APPLY)
    PD_LVL_STEP_NOTICE,  // what happened, or why not now
};

// LEVEL UP ALL's state while its pop-ups are up: the roster as read, the offer, the plans and the answers.
struct pd_lvl_flow {
    int count;
    struct pd_lvl_slot slots[PD_LVL_SLOTS];
    int highest;               // the highest level owned (eggs aside)
    int bossLevel;             // the next unbeaten boss's strongest Pokemon, 0 = every boss beaten
    char bossName[48];
    int lowest[PD_LVL_SCOPES]; // the lowest level each scope holds, 0 = nobody there can climb
    int levelCap;              // LEVEL CAP's level while it's on, else 0
    enum pd_lvl_step step;
    enum pd_lvl_scope scope;
    int level;                 // the target picked
    bool ask;                  // ASK FOR EACH
    int planCount;
    struct pd_lvl_plan plans[PD_LVL_SLOTS];
    int qPlan, qNext;          // ASK's place: the plan and its learnable move
    char notice[128];
};

// Reads the party and every filled box slot into [f] (its offer cleared); false = the storage isn't set up (not on
// the field yet).
bool pd_lvl_read_roster(const struct pd_game* g, const struct pd_lvl_tables* t, pd_lvl_read_fn read, void* ctx,
                        struct pd_lvl_flow* f);
// A record read as a Pokemon that can climb: its species and level; false = an empty slot, an egg, a Bad Egg or an
// unknown growth rate.
bool pd_lvl_climber(const struct pd_game* g, const uint8_t* rec, bool party, int* species, int* level);
// [f]'s targets from its roster: the highest level, each scope's lowest, the next boss ([levelCap]: LEVEL CAP's level
// while it's on, else 0). Opens its first pop-up.
void pd_lvl_offer(const struct pd_game* g, const struct pd_snapshot* s, struct pd_lvl_flow* f, int levelCap);
// The levels the player may pick for [scope]: one past its lowest up to the higher of HIGHEST and NEXT BOSS, and no
// higher than LEVEL CAP's; false = none (it has to be more than one level).
bool pd_lvl_pickable(const struct pd_lvl_flow* f, enum pd_lvl_scope scope, int* from, int* to);
// Plans every Pokemon of [scope] below [target] into f->plans; returns how many.
int pd_lvl_plan_all(const struct pd_game* g, const struct pd_lvl_tables* t, struct pd_lvl_flow* f, int target,
                    enum pd_lvl_scope scope);
// What one record becomes at [target]; false = it stays as it is.
bool pd_lvl_plan_one(const struct pd_game* g, const struct pd_lvl_tables* t, const uint8_t* rec, bool party, int target,
                     struct pd_lvl_plan* out);

// ASK FOR EACH, as the game's own level-up asks: the plans' new moves one at a time; a free move slot takes the move
// without a question, a move whose PP isn't known is left out. Starts the answers (every plan's moves its own).
void pd_lvl_ask_start(struct pd_lvl_flow* f);
// The question to answer now (its plan and move); false = none left.
bool pd_lvl_question(const struct pd_game* g, const struct pd_lvl_tables* t, struct pd_lvl_flow* f, int* plan,
                     int* move);
// The current question's answer: the move slot the new move takes, or -1 to leave it.
void pd_lvl_answer(struct pd_lvl_flow* f, int forgetSlot);
// No to every question left.
void pd_lvl_skip_rest(struct pd_lvl_flow* f);

// [rec] raised as [plan] says into [out] (100 bytes; [rec] untouched); false = it can't be (it changed, or a table is
// missing).
bool pd_lvl_raise(const struct pd_game* g, const struct pd_lvl_tables* t, const uint8_t* rec, bool party,
                  const struct pd_lvl_plan* plan, uint8_t* out);
// The plans written into the game: every record checked against what was read, then all written, and every stage
// marked seen and caught in the Pokedex. All or nothing. On a free field only (the host's check).
enum pd_lvl_result pd_lvl_apply(const struct pd_game* g, const struct pd_lvl_tables* t, const struct pd_lvl_flow* f,
                                pd_lvl_read_fn read, pd_lvl_write_fn write, void* ctx);
// The pop-up's words for a result ([raised] Pokemon on DONE) into f->notice; opens the NOTICE step.
void pd_lvl_notice(struct pd_lvl_flow* f, enum pd_lvl_result r, int raised);

#endif

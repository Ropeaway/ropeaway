// SPDX-License-Identifier: GPL-3.0-or-later
// MISSIONS (upstream 1.7.0's Missions.kt, ThumbEval.kt and RomMissionText.kt, in C): a game's own mission log, read
// from the ROM and the save in RAM. Unbound's Mission Log (16-byte records, states from vars, the start menu's story
// line by running the game's own GetStory on the side), the quest menu of Lazarus and Super Mariomon (five state bits a
// quest in SaveBlock2) and Odyssey's side quests (an unlock flag and a done flag each). Only addresses live here: every
// word the tab shows is read from the player's ROM.
//
// The host reads the log with pd_mis_read every so often (it's cheap) and hands it to the companion (ui->missions).
#ifndef PD_MISSIONS_H
#define PD_MISSIONS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pd_game;

#define PD_MIS_MAX 96     // records a table may have (Unbound's 84)
#define PD_MIS_ITEMS 64   // items a checklist may have
#define PD_MIS_NAME 24

enum pd_mis_layout { PD_MIS_UNBOUND, PD_MIS_QUEST_MENU, PD_MIS_FLAG_QUESTS };
enum pd_mis_state { PD_MIS_ACTIVE, PD_MIS_REWARD, PD_MIS_DONE, PD_MIS_INACTIVE };
enum pd_mis_kind { PD_MIS_TEXT, PD_MIS_STAGES, PD_MIS_STAT, PD_MIS_COUNT, PD_MIS_CHECKLIST, PD_MIS_STORY };

// Where a game keeps its log (upstream's MissionTable, from gamedata/gen3/records/missions*.toml).
struct pd_mis_table {
    int guide;              // enum pd_guide_id ...
    uint32_t wildHeaders;   // ... and the build's config, by this
    enum pd_mis_layout layout;
    uint32_t table;
    int maxCount;
    uint32_t flagsAddr;     // CFRU's expanded flags (flagsFirst ...) and vars (varsFirst ...): fixed EWRAM
    int flagsFirst, flagsCount;
    uint32_t varsAddr;
    int varsFirst, varsCount;
    uint32_t lowFlagsOff, lowVarsOff, gameStatsOff, caughtOff, rivalNameOff; // in SaveBlock1
    uint32_t remainingText, rewardText;
    uint32_t storyFn, varGet, flagGet; // GetStory(u8* mapsec, u16* person, const u8** text) and what it calls
    uint32_t questBitsOff, subBitsOff; // the quest menu's bits, in SaveBlock2
};

// One record of the table, as the ROM has it.
struct pd_mis_record {
    uint32_t name;
    int variable;
    int activeAt, rewardAt, doneAt;
    int mapsec, kind;
    uint32_t data;      // kind TEXT: the description; else the kind's block
    uint32_t place, doneText; // the quest menu's: where it is (a text) and its text once done
    int unlockFlag, doneFlag; // Odyssey's
    int itemFirst, itemCount, stageFirst, stageCount;
};

// A checklist's item (or a quest menu's sub-quest): done once its flag is set, or its Pokemon caught.
struct pd_mis_item {
    uint32_t name, text; // name 0: its Pokemon's name
    int key, icon;
    bool iconIsSpecies, keyIsSpecies;
};

// A started mission as the save has it now.
struct pd_mis_entry {
    int index;
    enum pd_mis_state state;
    uint32_t text;          // the description shown now
    long long number;       // what {FD}02 reads in it; -1 = none
    long long remaining;    // the "Remaining: N" under it; -1 = none
    int itemCount;
    uint64_t itemsDone;     // bit i: item i found
};

struct pd_mis_log {
    const struct pd_mis_table* table; // NULL = nothing read (yet)
    bool hasStory;
    struct pd_mis_entry story;
    uint32_t storyText; // the start menu's line (0 = none) and its map section (-1 = none)
    int storyMapsec;
    int count;
    struct pd_mis_entry missions[PD_MIS_MAX];
    int done;
    char player[PD_MIS_NAME], rival[PD_MIS_NAME]; // what {FD}01 / {FD}06 print
};

// The game's table, or NULL where it has none (or its ROM doesn't hold one there).
const struct pd_mis_table* pd_mis_table_for(const struct pd_game* g);

typedef bool (*pd_mis_read_fn)(void* ctx, uint32_t addr, void* out, size_t n);
// The log the save in RAM makes ([read] gets EWRAM / IWRAM); false (out->table NULL) when it can't be read.
bool pd_mis_read(const struct pd_game* g, pd_mis_read_fn read, void* ctx, struct pd_mis_log* out);

// The table's record [index] and a checklist's items (NULL / 0 when none).
const struct pd_mis_record* pd_mis_record(const struct pd_game* g, int index);
int pd_mis_items(const struct pd_game* g, int index, const struct pd_mis_item** out);

// The ROM's text at [ptr] as one line, its placeholders filled from [log] ({FD}02 = [number] when not NULL); "" when
// there's none or it isn't text (a line the game builds in code).
void pd_mis_text(const struct pd_game* g, uint32_t ptr, const struct pd_mis_log* log, const char* number, char* out,
                 size_t n);
// A mission's name, its description now, the game's "Remaining: N" (false = none), its reward line for [place].
void pd_mis_name(const struct pd_game* g, int index, char* out, size_t n);
void pd_mis_description(const struct pd_game* g, const struct pd_mis_log* log, const struct pd_mis_entry* m, char* out,
                        size_t n);
bool pd_mis_remaining(const struct pd_game* g, const struct pd_mis_log* log, const struct pd_mis_entry* m, char* out,
                      size_t n);
void pd_mis_reward(const struct pd_game* g, const struct pd_mis_log* log, const char* place, char* out, size_t n);
// Where a mission is: the quest menu's place text, else its map section's name; "" = nowhere to say.
void pd_mis_place(const struct pd_game* g, int index, char* out, size_t n);
// A checklist item's name: its own, else its Pokemon's.
void pd_mis_item_name(const struct pd_game* g, const struct pd_mis_item* it, char* out, size_t n);

// The Thumb interpreter on its own (for tests): runs [fn] with [args] until it returns; false if it can't.
// [answer] is asked first at every call into a function: true = answered in *r0.
typedef bool (*pd_thumb_answer_fn)(void* ctx, uint32_t fn, const uint32_t args[4], uint32_t* r0);
struct pd_thumb;
bool pd_thumb_call(const struct pd_game* g, pd_mis_read_fn read, void* ctx, pd_thumb_answer_fn answer, void* actx,
                   uint32_t fn, const uint32_t args[4], uint32_t* r0, uint32_t outAddr, uint8_t* outBytes, size_t outLen);
#define PD_THUMB_SCRATCH 0x0F000000u

#endif

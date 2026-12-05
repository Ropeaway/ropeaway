// SPDX-License-Identifier: GPL-3.0-or-later
// Pokemon Mystery Dungeon: Red Rescue Team (GBA, US "B24E" and Europe "B24P"): what the companion's TEAM, DUNGEON,
// JOBS and ITEMS tabs show, read the way upstream's PmdReader.kt does (pret/pmd-red builds the US cart byte for byte, so
// its structs are the game's; the European cart is the same code with its EWRAM globals moved). The faces are the game's
// own, rebuilt from the player's cart (upstream's PmdArt.kt): nothing bundled.
//
// Explorers of Sky, Time and Darkness (DS: "C2SE", "YFTE", "YFYE", and Time / Darkness's European "YFTP" / "YFYP") fill
// the same state from the DS's main RAM (upstream's PmdExplorersLayout: pmdsky-debug's symbols for Sky, headless dumps
// for Time and Darkness). Their names are their own: pd_pmd_set_game picks which game's the lookups use.
#ifndef PD_PMD_H
#define PD_PMD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pd_snapshot.h"

#define PD_PMD_TEAM 4
#define PD_PMD_MAP_W 56
#define PD_PMD_MAP_H 32
#define PD_PMD_ITEMS 50 // Explorers' bag (Red's toolbox holds 20)
#define PD_PMD_RED_ITEMS 20
#define PD_PMD_JOBS 8
#define PD_PMD_FACE 40 // a portrait's side, in pixels

// A floor tile as the team has seen it (the game's own map shows the same).
enum pd_pmd_tile { PD_PMD_UNSEEN, PD_PMD_FLOOR, PD_PMD_LIQUID, PD_PMD_REVEALED };

// What a job asks (Red's mission types; SPECIAL = the game's own; then the Explorers games' own kinds).
enum pd_pmd_job_kind { PD_PMD_RESCUE_CLIENT, PD_PMD_RESCUE_TARGET, PD_PMD_ESCORT, PD_PMD_FIND_ITEM, PD_PMD_DELIVER_ITEM,
                       PD_PMD_SPECIAL, PD_PMD_EXPLORE, PD_PMD_SEARCH, PD_PMD_OUTLAW, PD_PMD_OUTLAW_ITEM, PD_PMD_CHALLENGE,
                       PD_PMD_TREASURE };
// Which Mystery Dungeon game runs: its names and how it's read.
enum pd_pmd_game { PD_PMD_RED, PD_PMD_SKY, PD_PMD_TIME, PD_PMD_DARKNESS };
// What a job pays, as the game's job list words it.
enum pd_pmd_reward { PD_PMD_MONEY, PD_PMD_MONEY_EXTRA, PD_PMD_ITEM, PD_PMD_ITEM_EXTRA, PD_PMD_FRIEND_AREA, PD_PMD_OTHER };

struct pd_pmd_member {
    int species, level, hp, maxHp, iq, held;
    bool hasBelly; // in a dungeon only
    int belly, bellyMax;
    int moves[4], pp[4];
    uint32_t exp;
    char name[24]; // the nickname as UTF-8 ("" = none)
};

struct pd_pmd_job {
    int kind, client, target, dungeon, floor, item, reward, rewardItem;
};

struct pd_pmd_state {
    bool valid;
    char teamName[24]; // UTF-8
    int rankPoints;
    bool hasRank;      // Red keeps rank points where the companion reads them; Explorers doesn't
    int itemCap;       // the toolbox's (Red: 20) or the bag's (Explorers: 50) room
    int dungeon, floor; // -1 / 0 in town
    int count;
    struct pd_pmd_member team[PD_PMD_TEAM];
    int leader;                         // the team index in front (-1 = none known)
    int spotX[PD_PMD_TEAM], spotY[PD_PMD_TEAM]; // each member's tile on the floor
    bool hasStairs;
    int stairsX, stairsY;
    uint8_t map[PD_PMD_MAP_W * PD_PMD_MAP_H]; // enum pd_pmd_tile, by row
    uint32_t money, savings;
    uint32_t playSeconds;
    int itemCount;
    struct { int id, count; } items[PD_PMD_ITEMS];
    int jobCount, boardCount;
    struct pd_pmd_job jobs[PD_PMD_JOBS], board[PD_PMD_JOBS];
    bool hasOutlaws; // Explorers of Sky's Outlaw Notice Board (Red has none; Time / Darkness's isn't read yet)
    int outlawCount;
    struct pd_pmd_job outlaws[PD_PMD_JOBS];
};

// The four builds the companion reads, by SHA-1: the US and European carts, and the same as mGBA reads them with its
// RTC's registers (zero) at 0xC4-0xC9. europe: the cart is the European one.
bool pd_pmd_known(const char* sha1, bool* europe);

// One read of the running game; false (and valid false) when its globals don't point into EWRAM yet.
bool pd_pmd_read(struct pd_pmd_state* s, bool europe, pd_read_fn read, void* ctx);

// An Explorers cart by its header's game code and revision: PD_PMD_SKY, PD_PMD_TIME or PD_PMD_DARKNESS (europe: a
// European Time / Darkness), or PD_PMD_RED for a cart that isn't one.
enum pd_pmd_game pd_pmd_explorers_cart(const char code[4], int revision, bool* europe);
// One read of a running Explorers game (DS main RAM through read, at 0x02000000 on); false (valid false) while its
// globals point nowhere yet.
bool pd_pmd_read_explorers(struct pd_pmd_state* s, enum pd_pmd_game game, bool europe, pd_read_fn read, void* ctx);
// Whose names pd_pmd_species / item / move / floor_name use (Red's until set).
void pd_pmd_set_game(enum pd_pmd_game game, bool europe);
static inline bool pd_pmd_in_dungeon(const struct pd_pmd_state* s) { return s && s->dungeon >= 0; }

// Names by the game's own ids ("" when unknown); a move's full PP (0 unknown).
const char* pd_pmd_species(int id);
const char* pd_pmd_item(int id);
const char* pd_pmd_move(int id);
int pd_pmd_move_pp(int id);
// "Tiny Woods B2F", or "Mt. Steel 3F" where its stairs go up; "" for a dungeon it doesn't know.
void pd_pmd_floor_name(int dungeon, int floor, char* out, size_t size);
// A job in the game's words: what it asks ("Rescue Caterpie") and what it pays ("Money + ??").
void pd_pmd_job_asks(const struct pd_pmd_job* j, char* out, size_t size);
void pd_pmd_job_reward(const struct pd_pmd_job* j, char* out, size_t size);
// Play time as the game's menu prints it (0:03:53).
void pd_pmd_play_time(uint32_t seconds, char* out, size_t size);

// The faces, rebuilt from the cart once a game loads (rom NULL: forgets them); then a species' plain face, 40x40
// 0xRRGGBB, or NULL where the game has none (73 species have one).
int pd_pmd_faces_load(const uint8_t* rom, size_t size);
const uint32_t* pd_pmd_face(int species);
// pret/pmd-red's DecompressAT (an AT4PX / AT3PX block): bytes written into out (at most cap), -1 on a bad block.
int pd_pmd_decompress_at(const uint8_t* src, size_t size, size_t at, uint8_t* out, size_t cap);

// pd_pmd_gen.c (3ds/tools/gen_pmd.py): one game's names by its own ids, each move's full PP, and the dungeons whose
// stairs go up.
struct pd_pmd_names {
    int speciesCount, itemCount, moveCount, dungeonCount, upCount;
    const char* const* species;
    const char* const* items;
    const char* const* moves;
    const uint8_t* pps;
    const char* const* dungeons;
    const uint8_t* up;
};
extern const struct pd_pmd_names pd_pmd_red_names, pd_pmd_sky_names, pd_pmd_td_names, pd_pmd_td_europe_names;

#endif

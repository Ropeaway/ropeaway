// AUTO: a FireRed or Emerald ROM hack no table knows, read anyway. The scanner finds what PARTY and BAG need in the
// ROM's own code, by byte signatures of the base game's functions (pd_autoscan.c): the party and its count, the bag's
// pockets, SaveBlock2 and its key, gMain, and the species name, move, item, base stats and battle move tables. Anything
// it can't find for certain stays unset, never guessed. pd_autoscan_game.c builds the companion's config from what it
// found; the Android app runs the scan alone (pd_autoscan_cached) and builds its own.
#ifndef PD_AUTOSCAN_H
#define PD_AUTOSCAN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pd_game;
struct pd_config;

enum pd_auto_engine {
    PD_AUTO_NONE,    // not a build of FireRed's or Emerald's code this knows: nothing found
    PD_AUTO_FIRERED, // FireRed's (or LeafGreen's) GetBoxMonData
    PD_AUTO_EMERALD, // Emerald's
};

// The scan's bump: a cached result from another version is scanned again.
#define PD_AUTOSCAN_VERSION 2

struct pd_autoscan {
    int engine;                   // enum pd_auto_engine; NONE = the rest is 0
    // PARTY: gPlayerParty and gPlayerPartyCount, read as retail's struct Pokemon (GetMonData's and GetBoxMonData's code
    // matched retail's, a plaintext box or retail's encryption).
    uint32_t playerParty, playerPartyCount;
    // BAG: gSaveBlock2Ptr and the encryption key's offset in it (GetMoney), gBagPockets (five {slots, capacity}
    // pairs), the pockets' order by engine. 0 = not found (then no bag: its counts need the key).
    uint32_t saveBlock2Ptr;
    int32_t encryptionKeyOff;
    uint32_t bagPockets;
    // The tables: 11-byte species names, 13-byte move names, 44-byte items, 28-byte base stats, 12-byte battle moves;
    // each with how many entries it holds (0 = not found).
    uint32_t speciesNames, moveNames, items, baseStats, battleMoves;
    int speciesCount, moveCount, itemCount;
    // gMain (SetMainCallback2's, its struct Main retail's): in battle or not (inBattle at +0x439), the frame counter.
    // 0 = not found (then neither is read).
    uint32_t gMain;
};

// Scans rom (size bytes, mapped at 0x08000000). False (and *out cleared) when it isn't a build this reads.
bool pd_autoscan_run(const uint8_t* rom, size_t size, struct pd_autoscan* out);

// The cache's text: "key=value" lines, the version first. parse is false on another version or a broken file.
int pd_autoscan_format(const struct pd_autoscan* a, char* out, size_t len);
bool pd_autoscan_parse(const char* text, struct pd_autoscan* out);

// The scan for a ROM with this SHA-1: the result kept in dir for it (another version's is scanned again), else a fresh
// scan, kept there. False when nothing was found, or with no dir.
bool pd_autoscan_cached(const char* dir, const char* sha1, const uint8_t* rom, size_t size, struct pd_autoscan* out);

// Where results are kept, a file per SHA-1 (DATA/auto-companion on the desktop). A host that sets it gets AUTO; NULL (the
// 3DS for now, where a scan on every start would be slow) = none.
extern const char* pd_autoscan_dir;

// The scan for g's ROM: the cached one for its SHA-1, else a fresh scan (then cached). False when nothing was found or
// there's no pd_autoscan_dir.
bool pd_autoscan_for(const struct pd_game* g, struct pd_autoscan* out);

// A config with what a holds (PARTY and BAG only) and its names from the ROM; kept for the run. NULL when a has no party.
const struct pd_config* pd_autoscan_config(const struct pd_game* g, const struct pd_autoscan* a);

#endif

// SHINY ODDS in DS games (Gen 4 and Gen 5): a wild Pokémon turns up shiny at the odds the player picked, as the GBA
// games' (ShinyOdds.kt, linux/shiny_odds.c). The game makes the wild foe into a party of its own (the battle setup's
// foe Party { capacity 6, count, Pokemon[6] }) on the step that starts the encounter, then plays the transition for a
// second or more before the battle copies it. Main RAM is searched for that party every few frames; a new one, made
// out to the player's ID and in RAM only once (the battle's own copy not made yet), gets a personality shiny for the
// player's ID that keeps what the old one decided: nature (% 25), gender and the Gen 4 ability (the low byte), Gen 5's
// ability bit (bit 16), UNOWN's letter and WURMPLE's branch. The four blocks are shuffled again for the new
// personality and both parts encrypted again (the blocks by the unchanged checksum, the party fields by the new
// personality), so the checksum holds. IVs, moves and stats stay as they were.
//
// Portable: the Android app (pk_nds.cpp) and the desktop's DS player (linux/dsperate/frontend.cpp) hand it main RAM.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// SHINY ODDS' choices are the GBA games': 1 in this many (8192 = the game's own odds, nothing changed).
#define PK_NDS_SHINY_NORMAL 8192

/** What the game says about its player and the shiny rule; every field from the companion's own reads. */
typedef struct PkNdsShinyGame {
    int gen;              // 4 or 5 (Gen 5: 220-byte records, the ability in bit 16)
    uint32_t otId;        // the player's TID | SID << 16 (TrainerInfo's / MyStatus's)
    uint32_t partyAddr;   // the save's own Party (the player's six: never touched)
    int shinyBelow;       // the game's shiny rule: (TID ^ SID ^ PID halves) < this (8 in retail); 0 = read it from
                          // the game's code (pk_nds_shiny_rule), 8 if it isn't found
    int maxSpecies;       // the last species a record may hold (493 / 649; a hack's more)
} PkNdsShinyGame;

typedef struct PkNdsShiny {
    uint64_t rng;
    uint32_t frame;
    uint32_t seen[32];    // personalities already decided on (made shiny, or left as they were)
    int seenNext;
    uint32_t waitAddr[2], waitPid[2];   // new foes seen once (a double's two): decided on when one reads the same a scan later
    uint8_t wait[2][236];
    uint32_t ruleAt;      // where the game's shiny compare was found (0: not yet), and its value
    int rule;
    uint32_t ruleTry;     // scans since the last failed search for it
} PkNdsShiny;

void pk_nds_shiny_init(PkNdsShiny* s, uint64_t seed);
// One frame (the search runs every 4th): [ram] is main RAM ([mask] + 1 bytes, 0x02000000 on), [odds] 1 in this many,
// [inBattle] the field read's battle bit (nothing changes in a battle). Returns the foes made shiny.
int pk_nds_shiny_tick(PkNdsShiny* s, uint8_t* ram, uint32_t mask, const PkNdsShinyGame* g, int odds, bool inBattle);

// The game's own shiny threshold, read from its code in main RAM: the Thumb compare after the ID/PID xor
// (58 40 12 0c 48 40 50 40 ?? 28 01 d2 01 20), the same in every Gen 4 and Gen 5 game; retail has 8, some hacks 128.
// Returns the value (and its RAM offset in [at] when given), or 0 if the code isn't there.
int pk_nds_shiny_rule(const uint8_t* ram, uint32_t mask, uint32_t* at);

// The parts, for the tests. The chance a foe not shiny by itself is made shiny (0 when the game's odds are as good).
double pk_nds_shiny_chance(int odds, int shinyBelow);
// A personality shiny for [otId] that decides everything [old] did for [species]; false if none.
bool pk_nds_shiny_personality(uint32_t old, uint32_t otId, int species, int gen, uint64_t* rng, uint32_t* out);
// The record at [rec] ([gen]'s size) given personality [pid]: blocks shuffled and both parts encrypted again; false
// (nothing written) if its checksum doesn't hold or the game has it open (decrypted).
bool pk_nds_shiny_repersonalize(uint8_t* rec, int gen, uint32_t pid);
// The record's species, OT ID and whether it's an egg, decrypted; false if its checksum doesn't hold.
bool pk_nds_shiny_peek(const uint8_t* rec, int* species, uint32_t* otId, bool* egg);

#ifdef __cplusplus
}
#endif

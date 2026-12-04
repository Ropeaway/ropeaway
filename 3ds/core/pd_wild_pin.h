// SPDX-License-Identifier: GPL-3.0-or-later
// WILD PIN (the app's WildPin.kt): a PIN on GUIDE > HERE's GRASS / CAVE, SURFING, ROCK SMASH and rod rows makes the next
// encounter that way on this map the pinned species. The game still makes the Pokémon (its level from the slot's range,
// its own personality and IVs); only which slot it can roll changes. While a pin is in, that method's slot array on the
// map ({u8 minLevel, u8 maxLevel, u16 species} each: 12 land, 5 water, 5 rock smash, 10 fishing) is written over the
// running ROM, every slot the species at the lowest and highest level its own slots of that method have. The rods' 10
// slots all go in, so any rod catches it. The file, the save and gEnemyParty are never touched; the host puts the file's
// bytes back when the pin ends: a wild battle starts, the player is on another map, or UNPIN.
#ifndef PD_WILD_PIN_H
#define PD_WILD_PIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pd_game;
struct pd_snapshot;

enum pd_pin_method { PD_PIN_LAND, PD_PIN_WATER, PD_PIN_ROCK_SMASH, PD_PIN_FISHING, PD_PIN_METHODS };

#define PD_PIN_SLOT_BYTES 4
#define PD_PIN_MAX_SLOTS 12 // the land array, the largest
#define PD_PIN_MAX_SETS 4   // time-of-day tables on the expansion's ROMs

// A method's slot count (12 / 5 / 5 / 10).
int pd_wild_pin_method_slots(int method);
// The method a GUIDE > HERE section's rows pin (pd_wild_method_name's order: grass, surfing, rock smash, the three
// rods), or -1 (HEADBUTT: no PIN).
int pd_wild_pin_method_for_section(int section);

// One map's slot array for a method as the file has it: at `addr` (0x08xxxxxx), `count` slots.
struct pd_pin_slots {
    uint32_t addr;
    int count;
    uint8_t bytes[PD_PIN_MAX_SLOTS * PD_PIN_SLOT_BYTES];
};

// Every distinct slot array for `method` on the snapshot's map, across its time-of-day sets (one on the retail games),
// trailing slots that can't be real left off. Returns how many (0: the map has none). In pd_guide.c, beside HERE's reads.
int pd_wild_pin_slots(const struct pd_game* g, const struct pd_snapshot* s, int method, struct pd_pin_slots* out, int max);

// One block the host writes: `size` bytes at `addr`, where the file's bytes have CRC32 `crc`.
struct pd_pin_block {
    uint32_t addr, crc;
    int size;
    uint8_t data[PD_PIN_MAX_SLOTS * PD_PIN_SLOT_BYTES];
};

struct pd_wild_pin {
    int species, group, num, method;
    int minLevel, maxLevel;
    int blockCount; // 0 = no pin
    struct pd_pin_block blocks[PD_PIN_MAX_SETS];
};

// Whether a slot is a real encounter entry (a species, 1 <= min <= max <= 100).
bool pd_wild_pin_valid_slot(const uint8_t* slot);
// `species` pinned on map group.num from its slot arrays (one method's), or false when none holds it, one isn't a ROM
// range or two overlap. Identical addresses count once.
bool pd_wild_pin_make(int species, int group, int num, int method, const struct pd_pin_slots* sets, int setCount,
                      struct pd_wild_pin* out);
// The same, read from the game's ROM for the snapshot's map.
bool pd_wild_pin_for(const struct pd_game* g, const struct pd_snapshot* s, int method, int species, struct pd_wild_pin* out);
bool pd_wild_pin_on_map(const struct pd_wild_pin* p, int group, int num);

// The games so far (the app's WildPin.offered): retail English FireRed rev 1, LeafGreen rev 0 / 1, Emerald (randomized
// too), Monomyth v1.0 / v1.1, and the expansion's ROMs with standard time-of-day tables; only where HERE reads the ROM.
bool pd_wild_pin_offered(const struct pd_game* g);

// Why PIN can't be tapped now, or NULL: the NUZLOCKE tracker on (one catch per area: a chosen encounter isn't one), or a
// battle up (it waits for the field).
const char* pd_wild_pin_blocked(bool nuzlocke, bool inBattle);

// A battle just started with these gBattleTypeFlags (readable false: couldn't be read): whether it ends the pin. A wild
// one does, a trainer's doesn't; one that can't be read ends it (a pin is one encounter).
bool pd_wild_pin_ends_on_battle(uint32_t battleTypeFlags, bool readable);

// The headless check's lines ("block ADDR CRC DATA\n" each, the app's Pin.toText). Returns the length written.
int pd_wild_pin_text(const struct pd_wild_pin* p, char* out, size_t len);

#endif

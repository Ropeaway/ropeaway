// Names read from the player's own cart, for the hacks whose tables the app reads live instead of shipping them
// (PokeDaisy 1.7.0's MappedExpansionText.kt and MercuryRomText.kt): species, types, gender ratios, moves, items and map
// sections, built once per ROM into a struct pd_text.
#ifndef PD_ROM_TEXT_H
#define PD_ROM_TEXT_H

#include <stddef.h>
#include <stdint.h>

#include "pd_tables.h"

struct pd_game;

enum pd_rom_text_kind {
    PD_ROM_TEXT_NONE,
    PD_ROM_TEXT_EXPANSION, // pokeemerald-expansion's gSpeciesInfo / gMovesInfo / gItemsInfo / gRegionMapEntries
    PD_ROM_TEXT_MERCURY,   // Mercury's CFRU tables (fixed-width names, retail-style base stats)
};

struct pd_rom_text_desc {
    enum pd_rom_text_kind kind;
    uint32_t speciesBase;
    int speciesCount;
    uint32_t movesBase;
    int moveStride;
    int moveCount;
    uint32_t itemsBase;
    int itemCount;
    uint32_t sectionsBase;
    int speciesStride;     // 0 = 0x108
    int speciesNameOffset; // 0 = 0x2C
    int itemStride;        // 0 = 0x30
};

extern const struct pd_rom_text_desc pd_rom_text_crestfall, pd_rom_text_crestfall_v2_1_0, pd_rom_text_petalburg_dynasty, pd_rom_text_heart_and_soul_de,
    pd_rom_text_mercury, pd_rom_text_super_emerald,
    pd_rom_text_spirits_of_the_storm, pd_rom_text_investigations;

struct pd_config;

// cfg with its .text the names g's ROM holds, read where d says (built on the first call for a ROM, then kept for the
// run: the host and its game grid's support scan may both ask). cfg itself when the ROM can't be read.
const struct pd_config* pd_rom_text_config(const struct pd_game* g, const struct pd_config* cfg, const struct pd_rom_text_desc* d);

// A Gen 3 string (the European games' charset too: accents, ß, umlauts) as UTF-8; false when it has no 0xFF end within
// maxLen, holds a byte this doesn't know, or has no letter.
int pd_rom_text_decode(const uint8_t* src, size_t maxLen, char* out, size_t outLen);

#endif

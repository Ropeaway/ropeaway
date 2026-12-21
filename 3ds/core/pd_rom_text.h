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
    // The fixed-width kind (MERCURY) only; 0 = Mercury's own. Tourmaline keeps the same names but its own tables.
    uint32_t statsBase;    // 0 = 0x0976DFBC
    int statsStride;       // 0 = 28
    uint32_t battleBase;   // 0 = 0x09E0326F
    int battleStride;      // 0 = 12
    int battlePowerOff;    // 0 = 1
    int battleTypeOff;     // 0 = 2
    int sectionsCount;     // != 0: gRegionMapEntries (8 bytes, the name's pointer at +4) from section 0, this many
    uint32_t typeNamesBase; // != 0: 7-byte type names, typeNamesCount of them (else retail's and FAIRY at 23)
    int typeNamesCount;
    bool itemNameInline;   // EXPANSION: the item's name in the entry at +0x14 (expansion 1.9), not a pointer there
};

extern const struct pd_rom_text_desc pd_rom_text_crestfall, pd_rom_text_crestfall_v2_1_0, pd_rom_text_petalburg_dynasty, pd_rom_text_heart_and_soul_de,
    pd_rom_text_mercury, pd_rom_text_super_emerald,
    pd_rom_text_spirits_of_the_storm, pd_rom_text_investigations, pd_rom_text_tourmaline,
    pd_rom_text_mu_magma, pd_rom_text_gen3_evolved_v1_1_3, pd_rom_text_gen3_evolved_v1_1_7, pd_rom_text_phoenix_red;

struct pd_config;

// cfg with its .text the names g's ROM holds, read where d says (built on the first call for a ROM, then kept for the
// run: the host and its game grid's support scan may both ask). cfg itself when the ROM can't be read.
const struct pd_config* pd_rom_text_config(const struct pd_game* g, const struct pd_config* cfg, const struct pd_rom_text_desc* d);

// A Gen 3 string (the European games' charset too: accents, ß, umlauts) as UTF-8; false when it has no 0xFF end within
// maxLen, holds a byte this doesn't know, or has no letter.
int pd_rom_text_decode(const uint8_t* src, size_t maxLen, char* out, size_t outLen);

#endif

// GPL-3.0, see ../NOTICE. Names read from the player's own cart (pd_rom_text.h).
#include "pd_rom_text.h"

#include "pd_game.h"

#include <stdlib.h>
#include <string.h>

// MappedExpansionText.kt's three tables: each game's header points at them; entry sizes and map sections were checked
// against the names the games show.
const struct pd_rom_text_desc pd_rom_text_crestfall = {
    PD_ROM_TEXT_EXPANSION, 0x08A057B0, 1573, 0x089F66BC, 0x40, 848, 0x089EBCBC, 884, 0x08D235C4, 0, 0, 0,
};
// Crestfall v2.1.0: its GF header's tables, 0x1820 up; the map sections 0x1BE0 up (Kinneret Town first, as in v2.0.0).
const struct pd_rom_text_desc pd_rom_text_crestfall_v2_1_0 = {
    PD_ROM_TEXT_EXPANSION, 0x08A06FD0, 1573, 0x089F7EDC, 0x40, 848, 0x089ED4DC, 884, 0x08D251A4, 0, 0, 0,
};
const struct pd_rom_text_desc pd_rom_text_petalburg_dynasty = {
    PD_ROM_TEXT_EXPANSION, 0x0874BC34, 1574, 0x0872AFAC, 0x44, 849, 0x086F9188, 1018, 0x08D10688, 0, 0, 0,
};
const struct pd_rom_text_desc pd_rom_text_heart_and_soul_de = {
    PD_ROM_TEXT_EXPANSION, 0x089C83D0, 1573, 0x08A2F398, 0x44, 848, 0x089BE4B4, 901, 0x08D99428, 0x10C, 0x2F, 0x2C,
};
// Super Emerald (expansion 1.18.0): same tables as Crestfall's, found in the cart (pd_game.c's KNOWN_ROMS row).
const struct pd_rom_text_desc pd_rom_text_super_emerald = {
    PD_ROM_TEXT_EXPANSION, 0x08AF441C, 1573, 0x08AE5348, 0x40, 935, 0x08ADA8E8, 909, 0x0902A9D8, 0, 0, 0,
};
// Spirits of the Storm (expansion 1.13.1): species 0x104 apart, items 0x2C, moves 0x30, Hoenn's map sections.
const struct pd_rom_text_desc pd_rom_text_spirits_of_the_storm = {
    PD_ROM_TEXT_EXPANSION, 0x08693DC0, 1525, 0x0866F270, 0x30, 935, 0x08650854, 829, 0x08C3559C, 0x104, 0, 0x2C,
};
// Investigations: Turnabout at Sea (expansion 1.18.0): its GF header's gSpeciesInfo / gItemsInfo / gMovesInfo, Hoenn's map
// sections (gRegionMapEntries, matched into a 1.18.0 reference build).
const struct pd_rom_text_desc pd_rom_text_investigations = {
    PD_ROM_TEXT_EXPANSION, 0x0870B404, 1573, 0x086EF878, 0x40, 935, 0x086C325C, 922, 0x08CB8C4C, 0, 0, 0,
};
// MercuryRomText.kt: names 11 / 13 / 14 bytes wide, base stats 28 bytes, map sections 0x58 to 0xDD by pointer.
const struct pd_rom_text_desc pd_rom_text_mercury = {
    PD_ROM_TEXT_MERCURY, 0x0941B350, 1554, 0x09D97378, 13, 1000, 0x087C7E00, 750, 0x08C2B000, 28, 0, 44,
};

// The Gen 3 charset (pret's charmap.txt), the European letters included; NULL = a byte a name doesn't hold.
static const char* gen3_char(uint8_t c, char one[2]) {
    one[1] = 0;
    if (c >= 0xBB && c <= 0xD4) { one[0] = (char) ('A' + c - 0xBB); return one; }
    if (c >= 0xD5 && c <= 0xEE) { one[0] = (char) ('a' + c - 0xD5); return one; }
    if (c >= 0xA1 && c <= 0xAA) { one[0] = (char) ('0' + c - 0xA1); return one; }
    switch (c) {
    case 0x00: return " ";
    case 0x01: return "À"; case 0x02: return "Á"; case 0x03: return "Â"; case 0x04: return "Ç"; case 0x05: return "È";
    case 0x06: return "É"; case 0x07: return "Ê"; case 0x08: return "Ë"; case 0x09: return "Ì"; case 0x0B: return "Î";
    case 0x0C: return "Ï"; case 0x0D: return "Ò"; case 0x0E: return "Ó"; case 0x0F: return "Ô"; case 0x10: return "Œ";
    case 0x11: return "Ù"; case 0x12: return "Ú"; case 0x13: return "Û"; case 0x14: return "Ñ"; case 0x15: return "ß";
    case 0x16: return "à"; case 0x17: return "á"; case 0x19: return "ç"; case 0x1A: return "è"; case 0x1B: return "é";
    case 0x1C: return "ê"; case 0x1D: return "ë"; case 0x1E: return "ì"; case 0x20: return "î"; case 0x21: return "ï";
    case 0x22: return "ò"; case 0x23: return "ó"; case 0x24: return "ô"; case 0x25: return "œ"; case 0x26: return "ù";
    case 0x27: return "ú"; case 0x28: return "û"; case 0x29: return "ñ"; case 0x2A: return "º"; case 0x2B: return "ª";
    case 0x2D: return "&"; case 0x2E: return "+"; case 0x35: return "="; case 0x36: return ";"; case 0x51: return "¿";
    case 0x52: return "¡"; case 0x5A: return "Í"; case 0x5B: return "%"; case 0x5C: return "("; case 0x5D: return ")";
    case 0x68: return "â"; case 0x6F: return "í"; case 0x85: return "<"; case 0x86: return ">";
    case 0xAB: return "!"; case 0xAC: return "?"; case 0xAD: return "."; case 0xAE: return "-"; case 0xB0: return "...";
    case 0xB1: case 0xB2: return "\""; case 0xB3: case 0xB4: return "'"; case 0xB5: return "♂"; case 0xB6: return "♀";
    case 0xB7: return "$"; case 0xB8: return ","; case 0xB9: return "×"; case 0xBA: return "/"; case 0xF0: return ":";
    case 0xF1: return "Ä"; case 0xF2: return "Ö"; case 0xF3: return "Ü"; case 0xF4: return "ä"; case 0xF5: return "ö";
    case 0xF6: return "ü";
    case 0xFE: case 0xFA: case 0xFB: return " ";
    default: return NULL;
    }
}

int pd_rom_text_decode(const uint8_t* src, size_t maxLen, char* out, size_t outLen) {
    size_t n = 0, end = 0;
    bool letter = false;
    out[0] = 0;
    while (end < maxLen && src[end] != 0xFF) end++;
    if (end == maxLen) return 0;
    for (size_t i = 0; i < end; i++) {
        char one[2];
        uint8_t c = src[i];
        if (c == 0xFC) { // a control code and its arguments (the app's FC_ARGS)
            static const uint8_t FC_ARGS[] = { 0, 1, 1, 1, 3, 1, 1, 0, 1, 0, 0, 2, 1, 1, 1, 0, 2, 1, 1, 1, 1, 0, 0, 0, 0 };
            uint8_t code = i + 1 < end ? src[i + 1] : 0;
            i += 1 + (code < sizeof FC_ARGS ? FC_ARGS[code] : 0);
            continue;
        }
        const char* s = gen3_char(c, one);
        if (!s) return 0;
        if ((c >= 0xBB && c <= 0xEE) || (c >= 0x01 && c <= 0x29) || (c >= 0xF1 && c <= 0xF6)) letter = true;
        size_t l = strlen(s);
        if (n + l + 1 > outLen) break;
        if (*s == ' ' && (!n || out[n - 1] == ' ')) continue;
        memcpy(out + n, s, l);
        n += l;
    }
    while (n && out[n - 1] == ' ') n--;
    out[n] = 0;
    return letter && n > 0;
}

static uint32_t u32le(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }
static uint16_t u16le(const uint8_t* p) { return (uint16_t) (p[0] | p[1] << 8); }

static char* dup_name(const char* s) {
    size_t l = strlen(s) + 1;
    char* d = malloc(l);
    if (d) memcpy(d, s, l);
    return d;
}

// The string a ROM pointer names (expansion keeps names behind pointers), or NULL.
static char* name_at(const struct pd_game* g, uint32_t ptr) {
    uint8_t bytes[40];
    char buf[96];
    if (ptr < 0x08000000u || ptr - 0x08000000u >= g->romSize) return NULL;
    size_t avail = g->romSize - (ptr - 0x08000000u);
    size_t len = avail < sizeof bytes ? avail : sizeof bytes;
    if (!pd_rom_read(g, ptr, bytes, len)) return NULL;
    return pd_rom_text_decode(bytes, len, buf, sizeof buf) ? dup_name(buf) : NULL;
}

static char* name_in(const uint8_t* bytes, size_t len) {
    char buf[96];
    return pd_rom_text_decode(bytes, len, buf, sizeof buf) ? dup_name(buf) : NULL;
}

extern const struct pd_text pd_text_hns_legends;

struct built {
    char sha1[41];
    struct pd_text text;
    struct pd_config cfg;
};

static const char* const MERCURY_TYPES_EXTRA = "FAIRY";

static bool build(const struct pd_game* g, const struct pd_rom_text_desc* d, struct pd_text* t) {
    int sc = d->speciesCount, mc = d->moveCount, ic = d->itemCount;
    const char** species = calloc((size_t) sc, sizeof *species);
    uint8_t (*types)[2] = calloc((size_t) sc, sizeof *types);
    uint8_t* gender = malloc((size_t) sc);
    struct pd_move_info* moves = calloc((size_t) mc, sizeof *moves);
    const char** items = calloc((size_t) ic, sizeof *items);
    int secFirst = d->kind == PD_ROM_TEXT_MERCURY ? 0x58 : 0, secCount = d->kind == PD_ROM_TEXT_MERCURY ? 0xDD + 1 : 0xD1;
    const char** sections = calloc((size_t) secCount, sizeof *sections);
    size_t speciesStride = d->kind == PD_ROM_TEXT_MERCURY ? 11 : (size_t) (d->speciesStride ? d->speciesStride : 0x108);
    size_t itemStride = (size_t) (d->itemStride ? d->itemStride : 0x30);
    uint8_t* raw = malloc((size_t) (sc > ic ? sc : ic) * (speciesStride > itemStride ? speciesStride : itemStride) +
                          (size_t) mc * 0x44 + (size_t) sc * 28);
    if (!species || !types || !gender || !moves || !items || !sections || !raw) goto fail;
    memset(gender, 255, (size_t) sc);

    if (d->kind == PD_ROM_TEXT_EXPANSION) {
        // gSpeciesInfo: types at +6 / +7, gender ratio +0x12, the name at speciesNameOffset (13 characters).
        int nameOff = d->speciesNameOffset ? d->speciesNameOffset : 0x2C;
        if (!pd_rom_read(g, d->speciesBase, raw, (size_t) sc * speciesStride)) goto fail;
        for (int id = 1; id < sc; id++) {
            const uint8_t* e = raw + (size_t) id * speciesStride;
            char* name = name_in(e + nameOff, 13);
            if (!name) continue;
            species[id] = name;
            types[id][0] = e[6];
            types[id][1] = e[7];
            gender[id] = e[0x12];
        }
        // gMovesInfo: a pointer to its name first; type (5 bits) and power (above bit 7) in the u16 at +0x0A.
        if (pd_rom_read(g, d->movesBase, raw, (size_t) mc * (size_t) d->moveStride))
            for (int id = 1; id < mc; id++) {
                const uint8_t* e = raw + (size_t) id * (size_t) d->moveStride;
                char* name = name_at(g, u32le(e));
                if (!name) continue;
                uint16_t bits = u16le(e + 0x0A);
                moves[id] = (struct pd_move_info) { name, bits & 0x1F, bits >> 7 };
            }
        // gItemsInfo: the name's pointer at +0x14.
        if (pd_rom_read(g, d->itemsBase, raw, (size_t) ic * itemStride))
            for (int id = 1; id < ic; id++) items[id] = name_at(g, u32le(raw + (size_t) id * itemStride + 0x14));
        // gRegionMapEntries: 8 bytes each, the name's pointer at +4.
        if (pd_rom_read(g, d->sectionsBase, raw, (size_t) secCount * 8))
            for (int id = 0; id < secCount; id++) sections[id] = name_at(g, u32le(raw + (size_t) id * 8 + 4));
    } else {
        // Mercury: 11-byte species names, 28-byte base stats (types +6 / +7, gender +0x10), 13-byte move names with
        // 12-byte battle moves (power +1, type +2), 44-byte items (the name first, its id at +0x0E).
        uint8_t* stats = raw + (size_t) sc * 11;
        if (!pd_rom_read(g, d->speciesBase, raw, (size_t) sc * 11) || !pd_rom_read(g, 0x0976DFBC, stats, (size_t) sc * 28))
            goto fail;
        for (int id = 1; id < sc; id++) {
            char* name = name_in(raw + (size_t) id * 11, 11);
            if (!name) continue;
            species[id] = name;
            const uint8_t* s = stats + (size_t) id * 28;
            if (!s[0]) continue;
            types[id][0] = s[6];
            types[id][1] = s[7];
            gender[id] = s[0x10];
        }
        uint8_t* battle = raw + (size_t) mc * 13;
        if (pd_rom_read(g, d->movesBase, raw, (size_t) mc * 13) && pd_rom_read(g, 0x09E0326F, battle, (size_t) mc * 12))
            for (int id = 1; id < mc; id++) {
                char* name = name_in(raw + (size_t) id * 13, 13);
                if (name) moves[id] = (struct pd_move_info) { name, battle[id * 12 + 2], battle[id * 12 + 1] };
            }
        if (pd_rom_read(g, d->itemsBase, raw, (size_t) ic * itemStride))
            for (int id = 1; id < ic; id++) {
                const uint8_t* e = raw + (size_t) id * itemStride;
                if (u16le(e + 0x0E) == id) items[id] = name_in(e, 14);
            }
        if (pd_rom_read(g, d->sectionsBase, raw, (size_t) (secCount - secFirst) * 4))
            for (int i = 0; i < secCount - secFirst; i++) sections[secFirst + i] = name_at(g, u32le(raw + (size_t) i * 4));
    }
    free(raw);

    *t = (struct pd_text) {
        .species = species, .speciesCount = sc, .items = items, .itemsCount = ic, .moves = moves, .movesCount = mc,
        .speciesTypes = (const uint8_t (*)[2]) types, .speciesTypesCount = sc, .genderRatios = gender, .genderRatiosCount = sc,
        .mapsecs = sections, .mapsecsCount = secCount,
    };
    if (d->kind == PD_ROM_TEXT_EXPANSION) {
        // Expansion's type numbering and chart (Heart and Soul Legends', the same engine's).
        t->typeNames = pd_text_hns_legends.typeNames;
        t->typeNamesCount = pd_text_hns_legends.typeNamesCount;
        t->typeChart = pd_text_hns_legends.typeChart;
        t->typeChartCount = pd_text_hns_legends.typeChartCount;
    } else {
        // CFRU keeps retail's numbering and adds FAIRY at 23.
        const char** names = calloc(24, sizeof *names);
        if (names) {
            for (int i = 0; i < 24; i++) names[i] = i < pd_type_names_count ? pd_type_names[i] : NULL;
            names[23] = MERCURY_TYPES_EXTRA;
            t->typeNames = names;
            t->typeNamesCount = 24;
        }
    }
    return true;
fail:
    free(species);
    free(types);
    free(gender);
    free(moves);
    free(items);
    free(sections);
    free(raw);
    return false;
}

const struct pd_config* pd_rom_text_config(const struct pd_game* g, const struct pd_config* cfg, const struct pd_rom_text_desc* d) {
    // A few ROMs a run at most, kept for the run (the grid's support scan and the game ask for the same one).
    static struct built* cache[8];
    static int next;
    if (!g || !g->rom || !cfg || !d || d->kind == PD_ROM_TEXT_NONE) return cfg;
    for (int i = 0; i < 8; i++)
        if (cache[i] && !strcmp(cache[i]->sha1, g->sha1) && cache[i]->cfg.text == &cache[i]->text) return &cache[i]->cfg;
    struct built* b = calloc(1, sizeof *b);
    if (!b) return cfg;
    memcpy(b->sha1, g->sha1, sizeof b->sha1);
    if (!build(g, d, &b->text)) {
        free(b);
        return cfg;
    }
    b->cfg = *cfg;
    b->cfg.text = &b->text;
    // (A ninth ROM takes the oldest slot; the old one's tables stay allocated, as a game may still be showing them.)
    cache[next] = b;
    next = (next + 1) % 8;
    return &b->cfg;
}

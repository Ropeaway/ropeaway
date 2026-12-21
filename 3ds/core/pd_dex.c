#include "pd_dex.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_games.h"
#include "pd_gb.h"

#include "pd_gb.h"
#include "pd_map.h"
#include "pd_modern_emerald.h"
#include "pd_romart.h"
#include "pd_smol.h"
#include "pd_snapshot.h"
#include "pd_tables.h"

// Species ids and national numbers are bounded by the largest game's (Elite Redux: 2902 species).
#define SPECIES_MAX 2903
#define NATIONAL_MAX (PD_DEX_BYTES * 8)

static uint16_t u16(const uint8_t* p) {
    return (uint16_t) (p[0] | p[1] << 8);
}

static uint32_t u32(const uint8_t* p) {
    return (uint32_t) p[0] | (uint32_t) p[1] << 8 | (uint32_t) p[2] << 16 | (uint32_t) p[3] << 24;
}

int pd_level_moves(const struct pd_game* g,int species,struct pd_level_move* out,int capacity){
    const struct pd_config* cfg=g->cfg;
    if(!cfg || !cfg->learnsets || species<=0)return 0;
    const uint8_t* ptr=pd_rom_at(g,pd_modern_emerald_learnsets(g,cfg->learnsets)+(uint32_t)species*(uint32_t)(cfg->learnsetStride?cfg->learnsetStride:4),4);
    if(!ptr)return 0;
    const uint32_t at=u32(ptr);
    const int stride=cfg->learnsetPairs?4:cfg->learnsetCfru?3:2;
    int count=0;
    for(;count<capacity && count<64;count++){
        const uint8_t* e=pd_rom_at(g,at+(uint32_t)count*stride,(size_t)stride);
        if(!e)break;
        const int word=u16(e);
        const int move=stride==2?word&0x1ff:word;
        const int level=cfg->learnsetPairs?u16(e+2):cfg->learnsetCfru?e[2]:word>>9;
        if((cfg->learnsetCfru && level==0xff) || (!cfg->learnsetCfru && word==0xffff))break;
        out[count]=(struct pd_level_move){move,level};
    }
    return count;
}

// species -> national and back, built once per ROM.
static unsigned tablesRom;
static uint16_t toNational[SPECIES_MAX];
static uint16_t toSpecies[NATIONAL_MAX + 1];
static bool available;

// The generated 0 means retail's 412 species.
static int species_count(const struct pd_config* cfg) {
    return cfg->speciesCount ? cfg->speciesCount : 412;
}

int pd_dex_evolutions(const struct pd_game* g, int species, struct pd_dex_evolution* out, int capacity) {
    const struct pd_config* cfg = g->cfg;
    if (!cfg || !cfg->dexEvolutions || species <= 0 || species >= species_count(cfg)) return -1;
    switch (g->guide) {
        case PD_GUIDE_FIRERED: case PD_GUIDE_LEAFGREEN: case PD_GUIDE_EMERALD: case PD_GUIDE_RUBY: case PD_GUIDE_SAPPHIRE: break;
        default: return -1;
    }
    enum { STRIDE = 40, RECORD = 8 };
    const int limit = species_count(cfg);
    const uint8_t* table = pd_rom_at(g, cfg->dexEvolutions, (size_t)limit * STRIDE);
    if (!table || u16(table + STRIDE) != 4 || u16(table + STRIDE + 2) != 16 || u16(table + STRIDE + 4) != 2)
        return -1; // Android's stock evolution table probe: Bulbasaur -> Ivysaur at Lv16.
    int count = 0;
    for (int from = 1; from < limit && count < capacity; from++) {
        const uint8_t* row = table + from * STRIDE;
        for (int i = 0; i < STRIDE && count < capacity; i += RECORD) {
            const int method = u16(row + i), target = u16(row + i + 4);
            if (method < 1 || method > 15 || target < 1 || target >= limit ||
                (from != species && target != species)) continue;
            const int parameter = u16(row + i + 2);
            out[count++] = (struct pd_dex_evolution){from, target, method, parameter};
        }
    }
    return count;
}

static uint32_t expansion_dex_pointer(const struct pd_game* g, int species, int field) {
    const struct pd_dex_x* x = g->cfg->expansion;
    if (field < 0 || field > x->stride - 4) return 0;
    const uint8_t* ptr = pd_rom_at(g, g->cfg->speciesInfo + (uint32_t) species * x->stride + field, 4);
    return ptr ? u32(ptr) : 0;
}

int pd_dex_level_moves(const struct pd_game* g, int species, struct pd_level_move* out, int capacity) {
    const struct pd_config* cfg = g->cfg;
    if (!cfg || species <= 0) return -1;
    if (cfg->gb) return pd_polished_level_moves(g, species, out, capacity);
    if (species >= species_count(cfg)) return -1;
    const struct pd_dex_x* x = cfg->expansion;
    if (!x || x->levelUpOff < 0)
        return cfg->learnsets ? pd_level_moves(g, species, out, capacity) : -1;
    const uint32_t ptr = expansion_dex_pointer(g, species, x->levelUpOff);
    int count = 0;
    for (int i = 0; i < 100 && count < capacity; i++) {
        const uint8_t* row = pd_rom_at(g, ptr + (uint32_t) i * 4, 4);
        if (!row || !u16(row) || u16(row) == 0xffff) break;
        const int level = u16(row + 2);
        if (level <= 100) out[count++] = (struct pd_level_move){u16(row), level};
    }
    return count;
}

int pd_machine_moves(const struct pd_game* g, int species, struct pd_machine_move* out, int capacity) {
    const struct pd_config* cfg = g->cfg;
    if (!cfg || species <= 0 || species >= species_count(cfg)) return -1;
    const struct pd_dex_x* x = cfg->expansion;
    if (x && x->teachableOff >= 0) {
        const uint32_t ptr = expansion_dex_pointer(g, species, x->teachableOff);
        int count = 0;
        for (int i = 0; i < 400 && count < capacity; i++) {
            const uint8_t* row = pd_rom_at(g, ptr + (uint32_t) i * 2, 2);
            if (!row || !u16(row) || u16(row) == 0xffff) break;
            const int move = u16(row);
            bool duplicate = false;
            for (int j = 0; j < count; j++) duplicate |= out[j].move == move;
            if (!duplicate) out[count++] = (struct pd_machine_move){move, 0, false};
        }
        return count;
    }
    if (!cfg->dexTmhm || !cfg->dexTmhmMoves) return -1;
    const uint8_t* moves = pd_rom_at(g, cfg->dexTmhmMoves, 58 * 2);
    const uint8_t* probe = pd_rom_at(g, cfg->dexTmhm + 8, 8);
    const uint8_t* bits = pd_rom_at(g, pd_modern_emerald_tmhm(g, cfg->dexTmhm) + (uint32_t) species * 8, 8);
    if (!moves || !probe || !bits) return -1;
    // DexDetails.tmhmChecks: the first four TMs, Cut and Bulbasaur's compatibility.
    static const uint8_t bulbasaur[] = {0x20, 0x07, 0x35, 0x84, 0x08, 0x1E, 0xE4, 0};
    if (u16(moves) != 264 || u16(moves + 2) != 337 || u16(moves + 4) != 352 ||
        u16(moves + 6) != 347 || u16(moves + 100) != 15 || memcmp(probe, bulbasaur, 8))
        return -1;
    int count = 0;
    for (int i = 0; i < 58 && count < capacity; i++) {
        if (!(bits[i / 8] & (1 << (i % 8)))) continue;
        const bool hm = i >= 50;
        out[count++] = (struct pd_machine_move){u16(moves + i * 2), hm ? i - 49 : i + 1, hm};
    }
    return count;
}

static bool in_rom(const struct pd_game* g, uint32_t addr) {
    return addr >= 0x08000000 && addr < 0x08000000 + g->romSize;
}

// The entry's category text (the game's own language) and its height / weight offsets, as the probe and the page read them.
static void entry_category(const struct pd_game* g, const uint8_t* e, char* out, size_t outLen) {
    const struct pd_config* cfg = g->cfg;
    out[0] = 0;
    if (cfg->entryCategoryPtr) {
        uint32_t p = u32(e);
        const uint8_t* s = in_rom(g, p) ? pd_rom_at(g, p, (size_t) cfg->entryCategoryLen + 1) : NULL;
        if (s) pd_gen3_text(s, (size_t) cfg->entryCategoryLen + 1, out, outLen);
    } else {
        pd_gen3_text(e, (size_t) cfg->entryCategoryLen, out, outLen);
    }
}

static bool same_text(const char* a, const char* b) {
    for (; *a && *b; a++, b++) {
        if (tolower((unsigned char) *a) != tolower((unsigned char) *b)) return false;
    }
    return *a == *b;
}

static void build(const struct pd_game* g) {
    if (tablesRom == pd_rom_id(g)) return;
    tablesRom = pd_rom_id(g);
    available = false;
    memset(toNational, 0, sizeof(toNational));
    memset(toSpecies, 0, sizeof(toSpecies));
    const struct pd_config* cfg = g->cfg;
    if (!cfg || !g->rom || (!cfg->dexEntries && !cfg->expansion)) return;
    int speciesCount = species_count(cfg), nationalCount = cfg->nationalCount;
    if (speciesCount < 2 || speciesCount > SPECIES_MAX || nationalCount < 1 || nationalCount > NATIONAL_MAX) return;
    if (cfg->expansion) {
        // The page lives in gSpeciesInfo (the app's speciesNationals): each entry holds its own national number. As the
        // app's BestEffort.dexHolds, species 1 must read national 1, 0.7 m, 6.9 kg.
        const struct pd_dex_x* x = cfg->expansion;
        const uint8_t* one = pd_rom_at(g, cfg->speciesInfo + (uint32_t) x->stride, (size_t) x->natDexOff + 6);
        if (!one) return;
        // A game with its own numbering (Seaglass: Hoenn first, species 1 is No. 141) keeps species 1's height and
        // weight, its number anywhere in the dex.
        int n1 = u16(one + x->natDexOff);
        if (n1 < 1 || n1 > nationalCount || u16(one + x->natDexOff + 2) != 7 || u16(one + x->natDexOff + 4) != 69) {
            // A game that zeroes the species it leaves out (Lazarus: its dex starts elsewhere) is probed on species 25
            // instead, national 25, 0.4 m, 6.0 kg, its species 1 all zero.
            const uint8_t* p25 = pd_rom_at(g, cfg->speciesInfo + 25u * (uint32_t) x->stride, (size_t) x->natDexOff + 6);
            if (u16(one + x->natDexOff) || u16(one + x->natDexOff + 2) || u16(one + x->natDexOff + 4) || !p25 ||
                u16(p25 + x->natDexOff) != 25 || u16(p25 + x->natDexOff + 2) != 4 || u16(p25 + x->natDexOff + 4) != 60)
                return;
        }
        for (int s = 1; s < speciesCount; s++) {
            const uint8_t* e = pd_rom_at(g, cfg->speciesInfo + (uint32_t) s * (uint32_t) x->stride + (uint32_t) x->natDexOff, 2);
            if (!e) return;
            int n = u16(e);
            toNational[s] = (uint16_t) n;
            if (n >= 1 && n <= nationalCount && !toSpecies[n]) toSpecies[n] = (uint16_t) s;
        }
        available = true;
        return;
    }
    // The app's pokedexMatchesRom: the probe species' entry reads as the game's first Pokémon, and so do the species
    // tables. Its entry is the one under its own number: No. 1 in most games, but a game that numbers its dex its own
    // way puts it elsewhere (Amethyst 1.4.3: No. 301).
    size_t eLen = (size_t) cfg->entryHeightOff + 4;
    if (eLen < 0x10) eLen = 0x10;
    const uint8_t* nat = pd_rom_at(g, cfg->speciesToNational, (size_t) (speciesCount - 1) * 2);
    const uint8_t* pic = pd_rom_at(g, cfg->frontPics + 8u * (uint32_t) cfg->probeSpecies + 6, 2);
    if (!nat || !pic) return;
    int probeNo = u16(nat + (cfg->probeSpecies - 1) * 2);
    if (probeNo < 1 || probeNo > nationalCount) return;
    int probeAt = cfg->entriesBySpecies ? cfg->probeSpecies : probeNo;
    const uint8_t* e1 = pd_rom_at(g, cfg->dexEntries + (uint32_t) probeAt * cfg->dexEntryStride, eLen);
    if (!e1) return;
    char category[24];
    entry_category(g, e1, category, sizeof(category));
    if (!same_text(category, cfg->probeCategory) || u16(e1 + cfg->entryHeightOff) != cfg->probeHeight ||
        u16(e1 + cfg->entryHeightOff + 2) != cfg->probeWeight ||
        u16(pic) != cfg->probeSpecies) {
        return;
    }
    if (cfg->nationalToSpecies) {
        // Only this way round in the ROM (Celia): invert it, the lowest number winning.
        const uint8_t* raw = pd_rom_at(g, cfg->nationalToSpecies, (size_t) (nationalCount + 1) * 2);
        if (!raw) return;
        for (int n = nationalCount; n >= 1; n--) {
            int s = u16(raw + n * 2);
            if (s >= 1 && s < speciesCount) toNational[s] = (uint16_t) n;
        }
        for (int n = 1; n <= nationalCount; n++) {
            int s = u16(raw + n * 2);
            toSpecies[n] = s < speciesCount ? (uint16_t) s : 0;
        }
    } else {
        for (int s = 1; s < speciesCount; s++) {
            int n = u16(nat + (s - 1) * 2);
            toNational[s] = (uint16_t) n;
            // The lowest species id wins (the app's inverse).
            if (n >= 1 && n <= nationalCount && !toSpecies[n]) toSpecies[n] = (uint16_t) s;
        }
    }
    available = true;
}

bool pd_dex_tab(const struct pd_game* g) {
    const struct pd_config* cfg = g ? g->cfg : NULL;
    return cfg && (cfg->dexEntries || (cfg->expansion && pd_dex_available(g)) || pd_dex_gb_count(g));
}

bool pd_dex_available(const struct pd_game* g) {
    if (g->cfg->gb) return g->cfg->gb->dexCount > 0 || pd_gb2_dex(g);  // a Game Boy game: the list from the save's flags
    build(g);
    return available;
}

int pd_dex_species(const struct pd_game* g, int national) {
    if (g->cfg->gb && pd_gb2_dex(g)) return pd_gb2_dex_species(g, national); // Prism's own order, Polished's forms
    if (g->cfg->gb) return national >= 1 && national <= g->cfg->gb->dexCount ? national : 0;  // species ids are Dex numbers
    build(g);
    return available && national >= 1 && national <= g->cfg->nationalCount ? toSpecies[national] : 0;
}

int pd_dex_national(const struct pd_game* g, int species) {
    if (g->cfg && g->cfg->gb) return pd_gb2_dex(g) ? pd_gb2_dex_number(g, species) : species;
    build(g);
    return available && species >= 1 && species < species_count(g->cfg) ? toNational[species] : 0;
}

int pd_dex_regional(const struct pd_game* g, int i) {
    const struct pd_config* cfg = g->cfg;
    if (!cfg || i < 1 || i > cfg->regionalCount) return 0;
    if (!cfg->regionalOrder) return i; // Kanto: national 1..regionalCount
    int w = cfg->regionalOrderStride == 4 ? 4 : 2;
    const uint8_t* p = pd_rom_at(g, cfg->regionalOrder + (uint32_t) (i - 1) * (uint32_t) w, (size_t) w);
    if (!p) return 0;
    int id = w == 4 ? (int) u32(p) : u16(p);
    if (!cfg->regionalOrderIsSpecies) return id;
    return id >= 1 && id < species_count(cfg) ? pd_dex_national(g, id) : 0;
}

// An ability's name by id (gAbilityNames: records of abilityNameStride bytes holding the name or a pointer to it).
void pd_ability_name(const struct pd_game* g, int id, char* out, size_t outLen) {
    const struct pd_config* cfg = g->cfg;
    out[0] = 0;
    if (id <= 0 || !cfg || !cfg->abilityNames) return; // an unknown hack has no config
    uint32_t stride = (uint32_t) (cfg->abilityNameStride > 0 ? cfg->abilityNameStride : cfg->abilityNameLength);
    size_t len = (size_t) cfg->abilityNameLength;
    const uint8_t* at = pd_rom_at(g, cfg->abilityNames + (uint32_t) id * stride, cfg->abilityNamePtr ? 4 : len);
    if (!at) return;
    if (cfg->abilityNamePtr) {
        uint32_t p = u32(at);
        at = in_rom(g, p) ? pd_rom_at(g, p, len) : NULL;
        if (!at) return;
    }
    pd_gen3_text(at, len, out, outLen);
}

// ABILITY TEXTS: what each ability does, by id, from the first table in the ROM that reads as them (the app's
// readAbilityTexts): the expansion's gAbilitiesInfo (a description pointer after each record's name), the table the Game
// Freak header names beside the names (a hack that moved both and kept the header up to date), else a run of ROM pointers
// right before the names (FireRed, LeafGreen, Ruby, Sapphire) or after them (Emerald). Found once per ROM; each text is
// decoded when asked for.
#define ABILITY_IDS 1024
#define GF_HEADER 0x08000100u
static unsigned abilityTextRom;
static const struct pd_config* abilityTextCfg;
static uint32_t abilityTextPtr[ABILITY_IDS]; // 0 = none

static uint32_t rom_word(const struct pd_game* g, uint32_t at) {
    const uint8_t* p = pd_rom_at(g, at, 4);
    return p ? u32(p) : 0;
}

// The bytes up to 0xFF at P are all letters, digits, punctuation, spaces, breaks or control codes this port decodes:
// one byte it would draw as "?" (not the game's own "?") means it isn't English text.
static bool plain_text_at(const struct pd_game* g, uint32_t p, size_t* lenOut) {
    const uint8_t* b = pd_rom_at(g, p, 128);
    if (!b) return false;
    size_t i = 0;
    for (; i < 128 && b[i] != 0xFF; i++) {
        uint8_t c = b[i];
        if (c == 0xFC) { i++; continue; }
        bool ok = (c >= 0xA1 && c <= 0xEE && c != 0xAF && c != 0xB7 && c != 0xB9) || c == 0x00 || c == 0x1B ||
                  c == 0xF0 || c == 0xFA || c == 0xFB || c == 0xFE;
        if (!ok) return false;
    }
    if (i == 0 || i >= 128) return false;
    *lenOut = i;
    return true;
}

static uint32_t text_hash(const struct pd_game* g, uint32_t p, size_t len) {
    const uint8_t* b = pd_rom_at(g, p, len);
    uint32_t h = 2166136261u;
    for (size_t i = 0; b && i < len; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

static int cmp_u32(const void* a, const void* b) {
    uint32_t x = *(const uint32_t*) a, y = *(const uint32_t*) b;
    return x < y ? -1 : x > y;
}

// Ids 1 until COUNT through the pointer at BASE + id * STEP, up to the table's end (8 in a row that don't read), into
// abilityTextPtr; false (and none kept) unless it's plainly a description table: 40 entries or more, at least half the
// ids up to its end text, and at least a third of those different.
static bool ability_text_table(const struct pd_game* g, int count, uint32_t base, uint32_t step) {
    static uint32_t hashes[ABILITY_IDS];
    if (count < 40) return false;
    if (count > ABILITY_IDS) count = ABILITY_IDS;
    memset(abilityTextPtr, 0, sizeof(abilityTextPtr));
    int found = 0, last = 0;
    for (int id = 1; id < count; id++) {
        if (id - last > 8) break;
        uint32_t p = rom_word(g, base + (uint32_t) id * step);
        size_t len;
        if (!in_rom(g, p) || !plain_text_at(g, p, &len)) continue;
        abilityTextPtr[id] = p;
        hashes[found++] = text_hash(g, p, len);
        last = id;
    }
    int distinct = 0;
    qsort(hashes, (size_t) found, sizeof(*hashes), cmp_u32);
    for (int i = 0; i < found; i++)
        if (!i || hashes[i] != hashes[i - 1]) distinct++;
    if (found >= 40 && found >= last / 2 && distinct >= found / 3) return true;
    memset(abilityTextPtr, 0, sizeof(abilityTextPtr));
    return false;
}

static void find_ability_texts(const struct pd_game* g) {
    const struct pd_config* cfg = g->cfg;
    memset(abilityTextPtr, 0, sizeof(abilityTextPtr));
    if (!cfg->abilityNames || cfg->gb) return;
    uint32_t names = cfg->abilityNames;
    uint32_t len = (uint32_t) cfg->abilityNameLength;
    uint32_t stride = cfg->abilityNameStride > 0 ? (uint32_t) cfg->abilityNameStride : len;
    // One past the last id with a name: a blank one inside the table is an unused slot, so 8 in a row end it.
    int named = 1;
    for (int id = 1; id < ABILITY_IDS && id - named < 8; id++) {
        char name[32];
        pd_ability_name(g, id, name, sizeof(name));
        if (*name && !strchr(name, '?')) named = id + 1;
    }
    // The expansion's records: the name, then the description's pointer at the next word boundary.
    if (!cfg->abilityNamePtr && stride > len) {
        uint32_t descOff = (len + 3) & ~3u;
        if (descOff + 4 <= stride && ability_text_table(g, named, names + descOff, stride)) return;
    }
    // The Game Freak header: the names' address at +0xC0, the descriptions' at +0xC4, trusted while it names our table.
    if (rom_word(g, GF_HEADER + 0xC0) == names) {
        uint32_t table = rom_word(g, GF_HEADER + 0xC4);
        if (in_rom(g, table) && ability_text_table(g, named, table, 4)) return;
    }
    if (cfg->abilityNamePtr || stride > len) return;
    // Before the names: pointers ending where they begin.
    uint32_t end = names & ~3u, start;
    int before = 0, count;
    while (before < 512 && in_rom(g, rom_word(g, end - 4u * (uint32_t) (before + 1)))) before++;
    if (before >= 40) {
        start = end - 4u * (uint32_t) before;
        count = before;
    } else {
        // After the names: the first run of ROM pointers past them, its length at least the names counted to it.
        uint32_t at = (names + 40 * stride + 3) & ~3u, stop = names + 512 * stride;
        while (at < stop && !(in_rom(g, rom_word(g, at)) && !in_rom(g, rom_word(g, at - 4)))) at += 4;
        if (at >= stop) return;
        int n = 0;
        while (n < 512 && in_rom(g, rom_word(g, at + 4u * (uint32_t) n))) n++;
        start = at;
        count = n < (int) ((at - names) / stride) ? n : (int) ((at - names) / stride);
    }
    ability_text_table(g, count < named ? count : named, start, 4);
}

void pd_ability_text(const struct pd_game* g, int id, char* out, size_t outLen) {
    out[0] = 0;
    if (!g || !g->cfg || id <= 0 || id >= ABILITY_IDS) return;
    if (abilityTextRom != pd_rom_id(g) || abilityTextCfg != g->cfg) {
        abilityTextRom = pd_rom_id(g);
        abilityTextCfg = g->cfg;
        find_ability_texts(g);
    }
    uint32_t p = abilityTextPtr[id];
    size_t len;
    if (p && plain_text_at(g, p, &len)) pd_gen3_text(pd_rom_at(g, p, len + 1), len + 1, out, outLen);
}

// EGG_GROUP_* as the games' own summary screens name them (the app's EGG_GROUP_NAMES), the same ids in Gen 3 and 4.
static const char* const EGG_GROUPS[] = { NULL, "MONSTER", "WATER 1", "BUG", "FLYING", "FIELD", "FAIRY", "GRASS",
    "HUMAN-LIKE", "WATER 3", "MINERAL", "AMORPHOUS", "WATER 2", "DITTO", "DRAGON", "UNDISCOVERED" };

static void egg_groups(int a, int b, struct pd_dex_entry* out) {
    int ids[2] = { a, b == a ? 0 : b }, n = 0;
    for (int i = 0; i < 2; i++)
        if (ids[i] > 0 && ids[i] < (int) (sizeof(EGG_GROUPS) / sizeof(*EGG_GROUPS)))
            snprintf(out->eggGroups[n++], sizeof(out->eggGroups[0]), "%s", EGG_GROUPS[ids[i]]);
}

// The page of an expansion game (the app's readExpansionEntry): everything is in the species' gSpeciesInfo entry.
static bool expansion_entry(const struct pd_game* g, int national, int species, struct pd_dex_entry* out) {
    const struct pd_config* cfg = g->cfg;
    const struct pd_dex_x* x = cfg->expansion;
    const uint8_t* b = pd_rom_at(g, cfg->speciesInfo + (uint32_t) species * (uint32_t) x->stride, (size_t) x->stride);
    if (!b) return false;
    out->national = national;
    out->species = species;
    pd_gen3_text(b + x->categoryOff, 13, out->category, sizeof(out->category));
    out->heightDm = u16(b + x->natDexOff + 2);
    out->weightHg = u16(b + x->natDexOff + 4);
    uint32_t d = u32(b + x->descriptionOff);
    const uint8_t* text = in_rom(g, d) ? pd_rom_at(g, d, 200) : NULL;
    if (text) pd_gen3_text(text, 200, out->description, sizeof(out->description));
    static const int ORDER[6] = { 0, 1, 2, 4, 5, 3 };
    for (int i = 0; i < 6; i++) out->stats[i] = b[ORDER[i]];
    out->type1 = b[6];
    out->type2 = b[7];
    int a1 = u16(b + x->abilitiesOff), a2 = u16(b + x->abilitiesOff + 2);
    if (a1) pd_ability_name(g, a1, out->ability1, sizeof(out->ability1));
    if (a2 && a2 != a1) pd_ability_name(g, a2, out->ability2, sizeof(out->ability2));
    out->ability1Id = a1;
    out->ability2Id = a2 != a1 ? a2 : 0;
    int hidden = x->abilitiesOff + 6 <= x->stride ? u16(b + x->abilitiesOff + 4) : 0;
    if (hidden && hidden != a1 && hidden != a2) {
        pd_ability_name(g, hidden, out->hiddenAbility, sizeof(out->hiddenAbility));
        out->hiddenAbilityId = hidden;
    }
    if (x->eggGroupsOff > 0) egg_groups(b[x->eggGroupsOff], b[x->eggGroupsOff + 1], out);
    if (x->genderOff > 0) out->genderRatio = b[x->genderOff];
    if (x->catchRateOff > 0) out->catchRate = b[x->catchRateOff];
    return true;
}

// Retail Ruby / Sapphire / Emerald's national number for species slots 277 (Treecko) .. 411 (Chimecho)
// (pokeemerald's gSpeciesToNationalPokedexNum); 1..251 are their own numbers, 252..276 empty slots.
static const uint16_t RETAIL_HOENN_NATIONAL[135] = {
    252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275,
    290, 291, 292, 276, 277, 285, 286, 327, 278, 279, 283, 284, 320, 321, 300, 301, 352, 343, 344, 299, 324, 302, 339, 340,
    370, 341, 342, 349, 350, 318, 319, 328, 329, 330, 296, 297, 309, 310, 322, 323, 363, 364, 365, 331, 332, 361, 362, 337,
    338, 298, 325, 326, 311, 312, 303, 307, 308, 333, 334, 360, 355, 356, 315, 287, 288, 289, 316, 317, 357, 293, 294, 295,
    366, 367, 368, 359, 353, 354, 336, 335, 369, 304, 305, 306, 351, 313, 314, 345, 346, 347, 348, 280, 281, 282, 371, 372,
    373, 374, 375, 376, 377, 378, 379, 382, 383, 384, 380, 381, 385, 386, 358,
};

int pd_dex_retail_slot(int species) {
    if (species >= 1 && species <= 251) return species;
    if (species >= 277 && species <= 411) return RETAIL_HOENN_NATIONAL[species - 277];
    return 0;
}

// entriesBySlot (Light Platinum: the app's DexEntryFix): the hack numbered its dex its own way and left each entry
// under the retail slot its creature took, so No. N's entry is the slot of the creature that has No. N - its base
// form's when forms share the number (the shortest name: Deoxys over Deoxys Atk), entry 0 (the game's "newly
// discovered" page) for one in an empty slot.
static int slot_entry(const struct pd_game* g, int national) {
    const struct pd_config* cfg = g->cfg;
    int best = 0, count = 0;
    for (int s = 1; s < species_count(cfg) && s < SPECIES_MAX; s++)
        if (toNational[s] == national && !count++) best = s;
    size_t bestLen = (size_t) -1;
    for (int s = best; count > 1 && s < species_count(cfg) && s < SPECIES_MAX; s++) {
        if (toNational[s] != national) continue;
        char buf[24];
        const char* name = pd_species_name(g, s, buf, sizeof(buf));
        size_t len = name && *name ? strlen(name) : (size_t) -2;
        if (len < bestLen) best = s, bestLen = len;
    }
    int slot = pd_dex_retail_slot(best);
    return slot >= 1 && slot <= cfg->nationalCount ? slot : 0;
}

size_t pd_dex_entry_fix(const struct pd_game* g, uint8_t* out, size_t cap, uint32_t* addr) {
    const struct pd_config* cfg = g->cfg;
    if (!cfg || cfg->gb || !cfg->entriesBySlot || !pd_dex_available(g)) return 0;
    size_t stride = cfg->dexEntryStride, size = (size_t) (cfg->nationalCount + 1) * stride;
    const uint8_t* table = pd_rom_at(g, cfg->dexEntries, size);
    if (!table || size > cap) return 0;
    memcpy(out, table, size);
    for (int n = 1; n <= cfg->nationalCount; n++) {
        if (!toSpecies[n]) continue; // a number no creature has keeps its entry
        memcpy(out + (size_t) n * stride, table + (size_t) slot_entry(g, n) * stride, stride);
    }
    *addr = cfg->dexEntries;
    return size;
}

bool pd_dex_entry(const struct pd_game* g, int national, struct pd_dex_entry* out) {
    memset(out, 0, sizeof(*out));
    out->statCount = 6;
    out->genderRatio = out->catchRate = -1;
    const struct pd_config* cfg = g->cfg;
    if (cfg && cfg->gb) {
        out->heightIn = out->weightLbs10 = -1; // a metric cart has no feet / pounds (the app's Gen1Dex / Gen2Dex)
        bool ok = pd_gb_dex_entry(g, national, out);
        if (out->gen1Stats) out->statCount = 5;
        return ok;
    }
    if (!pd_dex_available(g)) return false;
    int species = pd_dex_species(g, national);
    if (!species) return false;
    if (cfg->expansion) return expansion_entry(g, national, species, out);
    const struct pd_base_stats* bs = cfg->baseStats;
    int at = cfg->entriesBySpecies ? species : cfg->entriesBySlot ? slot_entry(g, national) : national;
    const uint8_t* e = pd_rom_at(g, cfg->dexEntries + (uint32_t) at * cfg->dexEntryStride, cfg->dexEntryStride);
    if (!e) return false;
    out->national = national;
    out->species = species;
    entry_category(g, e, out->category, sizeof(out->category));
    out->heightDm = u16(e + cfg->entryHeightOff);
    out->weightHg = u16(e + cfg->entryHeightOff + 2);
    // The text pages (Ruby / Sapphire split it in two), joined by a space.
    int pageOff[2] = { cfg->entryDescOff, cfg->descriptionPage2Off };
    size_t used = 0;
    for (int k = 0; k < 2; k++) {
        if (pageOff[k] < 0) continue;
        uint32_t p = u32(e + pageOff[k]);
        const uint8_t* d = in_rom(g, p) ? pd_rom_at(g, p, 200) : NULL;
        if (!d) continue;
        if (used && used + 1 < sizeof(out->description)) out->description[used++] = ' ';
        pd_gen3_text(d, 200, out->description + used, sizeof(out->description) - used);
        used = strlen(out->description);
    }

    const uint8_t* b = pd_rom_at(g, cfg->speciesInfo + (uint32_t) species * (uint32_t) bs->stride, (size_t) bs->stride);
    if (b) {
        // gBaseStats: HP ATK DEF SPEED SP.ATK SP.DEF; shown with SPEED last.
        static const int ORDER[6] = { 0, 1, 2, 4, 5, 3 };
        for (int i = 0; i < 6; i++) out->stats[i] = bs->statsU16 ? u16(b + ORDER[i] * 2) : b[ORDER[i]];
        out->type1 = b[bs->typesOff];
        out->type2 = b[bs->typesOff + 1];
        int a1, a2;
        if (bs->abilityU16) {
            a1 = u16(b + bs->abilitiesOff);
            a2 = u16(b + bs->abilitiesOff + 2);
        } else {
            a1 = b[bs->abilitiesOff];
            a2 = b[bs->abilitiesOff + 1];
        }
        if (a1) pd_ability_name(g, a1, out->ability1, sizeof(out->ability1));
        if (a2 && a2 != a1) pd_ability_name(g, a2, out->ability2, sizeof(out->ability2));
        out->ability1Id = a1;
        out->ability2Id = a2 != a1 ? a2 : 0;
        int h = cfg->hiddenAbilityOff;
        int hidden = h > 0 && h + 2 <= bs->stride ? (bs->abilityU16 ? u16(b + h) : b[h]) : 0;
        if (hidden) {
            pd_ability_name(g, hidden, out->hiddenAbility, sizeof(out->hiddenAbility));
            out->hiddenAbilityId = hidden;
        }
        if (bs->eggGroupsOff > 0 && bs->eggGroupsOff + 1 < bs->stride) {
            int e1 = b[bs->eggGroupsOff];
            if (bs->eggGroupsPacked) egg_groups(e1 >> 4, e1 & 0x0F, out);
            else egg_groups(e1, b[bs->eggGroupsOff + 1], out);
        }
        if (bs->genderOff > 0 && bs->genderOff < bs->stride) out->genderRatio = b[bs->genderOff];
        if (bs->catchRateOff > 0 && bs->catchRateOff < bs->stride) out->catchRate = b[bs->catchRateOff];
    }
    return true;
}

bool pd_dex_sprite(const struct pd_game* g, int species, uint32_t* out) {
    const struct pd_config* cfg = g->cfg;
    if (cfg && cfg->gb) return pd_gb_dex_sprite(g, species, out);
    if (!pd_dex_available(g) || species < 1 || species >= species_count(cfg)) return false;
    uint32_t picPtr, palPtr;
    if (cfg->expansion) {
        // The pointers sit in the species' own gSpeciesInfo entry.
        const struct pd_dex_x* x = cfg->expansion;
        const uint8_t* info = pd_rom_at(g, cfg->speciesInfo + (uint32_t) species * (uint32_t) x->stride, (size_t) x->stride);
        if (!info) return false;
        picPtr = u32(info + x->frontPicOff);
        palPtr = u32(info + x->paletteOff);
    } else {
        const uint8_t* pic = pd_rom_at(g, cfg->frontPics + (uint32_t) species * 8, 8);
        const uint8_t* pal = pd_rom_at(g, cfg->palettes + (uint32_t) species * 8, 8);
        if (!pic || !pal) return false;
        picPtr = u32(pic);
        palPtr = u32(pal);
    }
    const uint8_t* picLz = in_rom(g, picPtr) ? pd_rom_at(g, picPtr, 4) : NULL;
    const uint8_t* palLz = in_rom(g, palPtr) ? pd_rom_at(g, palPtr, 4) : NULL;
    if (!picLz || !palLz) return false;
    // One 64x64 frame is 2048 bytes (Emerald's pics hold two frames; the first is used). The pictures are LZ77 or
    // expansion's smol; a palette is LZ77 (it starts with 0x10) or, in some expansion games, 16 raw colours.
    static uint8_t tiles[8192], colours[64];
    size_t picAvail = g->romSize - (size_t) (picLz - g->rom), palAvail = g->romSize - (size_t) (palLz - g->rom);
    size_t picSize;
    if (pd_is_smol(picLz, picAvail)) {
        picSize = pd_smol(picLz, picAvail, tiles, sizeof tiles);
        if (picSize < 2048) return false;
    } else {
        picSize = picLz[1] | (size_t) picLz[2] << 8 | (size_t) picLz[3] << 16;
        if (picLz[0] != 0x10 || picSize < 2048 || picSize > 8192 || pd_lz77(picLz, picAvail, tiles, picSize) != picSize) return false;
    }
    if (palLz[0] == 0x10) {
        size_t palSize = palLz[1] | (size_t) palLz[2] << 8 | (size_t) palLz[3] << 16;
        if (palSize < 32 || palSize > 64 || pd_lz77(palLz, palAvail, colours, palSize) != palSize) return false;
    } else {
        if (palAvail < 32) return false;
        memcpy(colours, palLz, 32);
    }
    uint32_t rgb[16];
    for (int i = 0; i < 16; i++) {
        uint16_t c = (uint16_t) (colours[i * 2] | colours[i * 2 + 1] << 8);
        uint32_t r = c & 0x1F, gg = (c >> 5) & 0x1F, bb = (c >> 10) & 0x1F;
        rgb[i] = (r << 3 | r >> 2) << 16 | (gg << 3 | gg >> 2) << 8 | (bb << 3 | bb >> 2);
    }
    for (int y = 0; y < PD_SPRITE; y++) {
        for (int x = 0; x < PD_SPRITE; x++) {
            int tile = (y / 8) * 8 + x / 8;
            uint8_t v = tiles[tile * 32 + (y % 8) * 4 + (x % 8) / 2];
            int c = x & 1 ? v >> 4 : v & 0xF;
            out[y * PD_SPRITE + x] = c ? rgb[c] : 0xFF000000u;
        }
    }
    return true;
}

void pd_dex_height(int dm, char* buf, int len) {
    long inches = 10000L * dm / 254;
    if (inches % 10 >= 5) inches += 10;
    long feet = inches / 120, rest = (inches - feet * 120) / 10;
    snprintf(buf, (size_t) len, "%ld'%02ld\"", feet, rest);
}

void pd_dex_weight(int hg, char* buf, int len) {
    long lbs = 100000L * hg / 4536;
    if (lbs % 10 >= 5) lbs += 10;
    snprintf(buf, (size_t) len, "%ld.%ld lbs.", lbs / 100, (lbs % 100) / 10);
}

void pd_dex_measures(const struct pd_game* g, const struct pd_dex_entry* e, char* height, int heightLen, char* weight, int weightLen) {
    const struct pd_gb_dex* d = g->entry ? g->entry->gbDex : NULL;
    // A Game Boy cart says it in its gbDex; a GBA one in its config (the app's PokedexTables.metric).
    bool metric = d ? d->metric : (g->cfg && g->cfg->dexMetric);
    char decimal = d ? d->decimal : (g->cfg && g->cfg->dexDecimal ? g->cfg->dexDecimal : ',');
    const char* space = (d ? d->unitSpace : (g->cfg && g->cfg->dexUnitSpace)) ? " " : "";
    if (e->heightIn > 0) snprintf(height, (size_t) heightLen, "%d'%02d\"", e->heightIn / 12, e->heightIn % 12);
    else if (metric) snprintf(height, (size_t) heightLen, "%d%c%d%sm", e->heightDm / 10, decimal, e->heightDm % 10, space);
    else pd_dex_height(e->heightDm, height, heightLen);
    if (e->weightLbs10 > 0) snprintf(weight, (size_t) weightLen, "%d.%d lbs.", e->weightLbs10 / 10, e->weightLbs10 % 10);
    else if (metric) snprintf(weight, (size_t) weightLen, "%d%c%d%skg", e->weightHg / 10, decimal, e->weightHg % 10, space);
    else pd_dex_weight(e->weightHg, weight, weightLen);
}

int pd_dex_gb_count(const struct pd_game* g) {
    if (!g->cfg || !g->cfg->gb) return 0;
    if (g->entry && g->entry->gbDex) return g->entry->gbDex->count;
    return g->cfg->gb->dexCount;
}

const char* pd_dex_category_suffix(const struct pd_game* g) {
    return g->entry && g->entry->gbDex && g->entry->gbDex->suffix ? g->entry->gbDex->suffix : "POKéMON";
}

int pd_growth_rate(const struct pd_game* g, int species) {
    if (!g->cfg || !g->cfg->speciesInfo || species <= 0 || species >= PD_SPECIES_EGG) return -1;
    const struct pd_base_stats* bs = g->cfg->baseStats;
    uint8_t rate = 0;
    uint32_t stride = bs && bs->stride ? (uint32_t) bs->stride : 28;
    return !g->cfg->expansion && pd_rom_read(g, g->cfg->speciesInfo + (uint32_t) species * stride + 19, &rate, 1) && rate <= 5 ? rate : -1;
}

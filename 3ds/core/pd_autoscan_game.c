// GPL-3.0, see ../NOTICE. AUTO's config for a game (pd_autoscan.h): the scan's result for g's ROM, kept per SHA-1 where
// the host says, and the companion's config built from it with the names from the ROM.
#include "pd_autoscan.h"

#include "pd_game.h"
#include "pd_rom_text.h"

#include <stdlib.h>
#include <string.h>

const char* pd_autoscan_dir;

static uint16_t u16at(const uint8_t* p) { return (uint16_t) (p[0] | p[1] << 8); }

bool pd_autoscan_for(const struct pd_game* g, struct pd_autoscan* out) {
    memset(out, 0, sizeof *out);
    return g && g->rom && pd_autoscan_cached(pd_autoscan_dir, g->sha1, g->rom, g->romSize, out);
}

// --- the config ---

struct built {
    char sha1[41];
    struct pd_autoscan scan;
    struct pd_text text;
    struct pd_config cfg;
};

static char* name_of(const struct pd_game* g, uint32_t at, size_t len) {
    char buf[64];
    if (at < 0x08000000u || at - 0x08000000u + len > g->romSize) return NULL;
    if (!pd_rom_text_decode(g->rom + (at - 0x08000000u), len, buf, sizeof buf)) return NULL;
    size_t l = strlen(buf) + 1;
    char* s = malloc(l);
    if (s) memcpy(s, buf, l);
    return s;
}

static bool build_text(const struct pd_game* g, const struct pd_autoscan* a, struct pd_text* t) {
    int sc = a->speciesCount, mc = a->moveCount, ic = a->itemCount;
    const char** species = calloc((size_t) sc, sizeof *species);
    uint8_t (*types)[2] = calloc((size_t) sc, sizeof *types);
    uint8_t* gender = malloc((size_t) sc);
    struct pd_move_info* moves = calloc((size_t) mc, sizeof *moves);
    const char** items = calloc((size_t) ic, sizeof *items);
    if (!species || !types || !gender || !moves || !items) {
        free(species);
        free(types);
        free(gender);
        free(moves);
        free(items);
        return false;
    }
    memset(gender, 255, (size_t) sc);
    for (int id = 1; id < sc; id++) {
        species[id] = name_of(g, a->speciesNames + (uint32_t) id * 11, 11);
        uint32_t s = a->baseStats - 0x08000000u + (uint32_t) id * 28;
        if (species[id] && s + 28 <= g->romSize) {
            types[id][0] = g->rom[s + 6];
            types[id][1] = g->rom[s + 7];
            gender[id] = g->rom[s + 0x10];
        }
    }
    for (int id = 1; id < mc; id++) {
        char* name = name_of(g, a->moveNames + (uint32_t) id * 13, 13);
        uint32_t b = a->battleMoves - 0x08000000u + (uint32_t) id * 12;
        if (name && b + 12 <= g->romSize) moves[id] = (struct pd_move_info) { name, g->rom[b + 2], g->rom[b + 1] };
        else free(name);
    }
    // An item only where its entry holds its own id (an unused one, id 0, stays unnamed).
    for (int id = 1; id < ic; id++) {
        uint32_t at = a->items - 0x08000000u + (uint32_t) id * 44;
        if (at + 44 <= g->romSize && u16at(g->rom + at + 0x0E) == id) items[id] = name_of(g, a->items + (uint32_t) id * 44, 14);
    }
    *t = (struct pd_text) {
        .species = species, .speciesCount = sc, .items = items, .itemsCount = ic, .moves = moves, .movesCount = mc,
        .speciesTypes = (const uint8_t (*)[2]) types, .speciesTypesCount = sc, .genderRatios = gender, .genderRatiosCount = sc,
    };
    return true;
}

const struct pd_config* pd_autoscan_config(const struct pd_game* g, const struct pd_autoscan* a) {
    // A few ROMs a run at most (the game grid's support scan and the game ask for the same one).
    static struct built* cache[8];
    static int next;
    if (!g || !g->rom || !a || !a->engine || !a->playerParty || a->speciesCount < 2 || a->moveCount < 2 || a->itemCount < 2) return NULL;
    for (int i = 0; i < 8; i++)
        if (cache[i] && !strcmp(cache[i]->sha1, g->sha1) && !memcmp(&cache[i]->scan, a, sizeof *a)) return &cache[i]->cfg;
    struct built* b = calloc(1, sizeof *b);
    if (!b) return NULL;
    memcpy(b->sha1, g->sha1, sizeof b->sha1);
    b->scan = *a;
    if (!build_text(g, a, &b->text)) {
        free(b);
        return NULL;
    }
    struct pd_config* c = &b->cfg;
    c->text = &b->text;
    c->partyLayout = &pd_party_layout_vanilla;
    c->playerParty = a->playerParty;
    c->playerPartyCount = a->playerPartyCount;
    c->speciesMask = 0xFFFF;
    c->moveMask = 0xFFFF;
    c->ppMask = 0xFF;
    c->heldItemMask = 0xFFFF;
    c->gMain = a->gMain; // 0 when not found: then nothing reads it (pd_snapshot.c)
    c->speciesInfo = a->baseStats;
    c->gItems = a->items;
    c->itemNameLen = 14;
    if (a->bagPockets && a->saveBlock2Ptr) {
        static const uint8_t FIRERED[5] = { PD_POCKET_ITEMS, PD_POCKET_KEY, PD_POCKET_BALLS, PD_POCKET_TMHM, PD_POCKET_BERRIES };
        static const uint8_t EMERALD[5] = { PD_POCKET_ITEMS, PD_POCKET_BALLS, PD_POCKET_TMHM, PD_POCKET_BERRIES, PD_POCKET_KEY };
        c->saveBlock2Ptr = a->saveBlock2Ptr;
        c->encryptionKeyOff = a->encryptionKeyOff;
        c->bagPockets = a->bagPockets;
        c->bagCount = 5;
        memcpy(c->bagOrder, a->engine == PD_AUTO_EMERALD ? EMERALD : FIRERED, 5);
    }
    // (A ninth ROM takes the oldest slot; the old one's tables stay allocated, as a game may still be showing them.)
    cache[next] = b;
    next = (next + 1) % 8;
    return c;
}

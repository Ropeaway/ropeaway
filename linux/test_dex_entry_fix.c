// SPDX-License-Identifier: GPL-3.0-or-later
// DEX ENTRY FIX (pd_dex_entry_fix, 3ds/core/pd_dex.c): a game that numbered its dex its own way but left each entry
// under its creature's retail slot (Light Platinum, entriesBySlot) gets its gPokedexEntries put in its own order. No
// real ROM: a made-up one whose dex swaps two creatures' numbers and gives one number to a creature in an empty slot.
// Given ROM paths (arguments), it reports each real cart instead: how many numbers show their own creature's entry as
// the game has it and after the fix (a check by hand: never point it at the only copy of a ROM, use a scratch copy).
#include "pd_dex.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "pd_tables.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROM_SIZE 0x40000u
#define BASE 0x08000000u
#define STRIDE 0x24u
#define ENTRIES 0x1000u
#define TO_NATIONAL 0x10000u
#define PICS 0x11000u

static uint8_t rom[ROM_SIZE];

static void put16(uint32_t at, int v) {
    rom[at] = (uint8_t) v;
    rom[at + 1] = (uint8_t) (v >> 8);
}

static int get16(const uint8_t* p) {
    return p[0] | p[1] << 8;
}

static void synthetic(void) {
    // Entry k: "SEED" (the probe's category) and k at +12 / +14, so each says where it came from.
    for (int k = 0; k <= 386; k++) {
        uint32_t at = ENTRIES + (uint32_t) k * STRIDE;
        const uint8_t seed[] = { 0xCD, 0xBF, 0xBF, 0xBE, 0xFF }; // SEED
        memcpy(rom + at, seed, sizeof seed);
        put16(at + 12, k == 1 ? 7 : k);
        put16(at + 14, k == 1 ? 69 : k);
    }
    // Species -> number: retail's, but 238 and 91 swapped, empty slot 252 given No. 252 (Treecko, whose slot it is,
    // moved past the dex) and the other empty slots past it.
    for (int s = 1; s < 412; s++) {
        int n = pd_dex_retail_slot(s);
        if (s >= 252 && s <= 276) n = 387 + s - 252;
        put16(TO_NATIONAL + 2u * (uint32_t) (s - 1), n);
    }
    put16(TO_NATIONAL + 2u * (238 - 1), 91);
    put16(TO_NATIONAL + 2u * (91 - 1), 238);
    put16(TO_NATIONAL + 2u * (252 - 1), 252);
    put16(TO_NATIONAL + 2u * (277 - 1), 400);
    for (int s = 0; s < 412; s++) put16(PICS + 8u * (uint32_t) s + 6, s);

    struct pd_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.dexEntries = BASE + ENTRIES;
    cfg.dexEntryStride = STRIDE;
    cfg.speciesToNational = BASE + TO_NATIONAL;
    cfg.frontPics = BASE + PICS;
    cfg.speciesCount = 412;
    cfg.nationalCount = 386;
    cfg.entryCategoryLen = 12;
    cfg.entryHeightOff = 12;
    cfg.entryDescOff = 0x10;
    cfg.descriptionPage2Off = -1;
    cfg.probeCategory = "SEED";
    cfg.probeHeight = 7;
    cfg.probeWeight = 69;
    cfg.probeSpecies = 1;

    struct pd_game g;
    memset(&g, 0, sizeof g);
    g.rom = rom;
    g.romSize = ROM_SIZE;
    g.loadId = 1;
    g.cfg = &cfg;
    static uint8_t out[0x8000];
    uint32_t at = 0;
    assert(pd_dex_entry_fix(&g, out, sizeof out, &at) == 0); // not such a game: nothing to do

    cfg.entriesBySlot = true;
    g.loadId = 2;
    size_t len = pd_dex_entry_fix(&g, out, sizeof out, &at);
    assert(len == 387 * STRIDE && at == BASE + ENTRIES);
    assert(pd_dex_entry_fix(&g, out, 100, &at) == 0); // too small a buffer
    pd_dex_entry_fix(&g, out, sizeof out, &at);
    for (int n = 1; n <= 386; n++) {
        int from = get16(out + (size_t) n * STRIDE + 14);
        int want = n == 91 ? 238 : n == 238 ? 91 : n == 252 ? 0 : n;
        if (n == 1) from = 1, want = 1; // the probe's own height / weight
        if (from != want) {
            fprintf(stderr, "No. %d got entry %d, want %d\n", n, from, want);
            exit(1);
        }
    }
    printf("swapped numbers, an empty slot and the rest: every entry where it should be\n");

    assert(pd_dex_retail_slot(1) == 1 && pd_dex_retail_slot(251) == 251);
    assert(pd_dex_retail_slot(252) == 0 && pd_dex_retail_slot(276) == 0 && pd_dex_retail_slot(412) == 0);
    assert(pd_dex_retail_slot(277) == 252 && pd_dex_retail_slot(286) == 261 && pd_dex_retail_slot(411) == 358);
    printf("retail slots: 1-251 own, 252-276 none, Treecko 252, Poochyena 261, Chimecho 358\n");
}

// Whether the entry's text names the creature (its first page holds its name in capitals, as most do).
static bool names_it(const char* text, const char* name) {
    char up[24], t[512];
    size_t i = 0;
    for (; name[i] && i + 1 < sizeof up; i++) up[i] = (char) toupper((unsigned char) name[i]);
    up[i] = 0;
    for (i = 0; text[i] && i + 1 < sizeof t; i++) t[i] = (char) toupper((unsigned char) text[i]);
    t[i] = 0;
    return *up && strstr(t, up);
}

static int real_roms(int argc, char** argv) {
    int bad = 0;
    for (int i = 1; i < argc; i++) {
        FILE* f = fopen(argv[i], "rb");
        if (!f) { fprintf(stderr, "%s: can't open\n", argv[i]); bad++; continue; }
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t* data = malloc((size_t) size);
        if (!data || fread(data, 1, (size_t) size, f) != (size_t) size) { fclose(f); free(data); bad++; continue; }
        fclose(f);
        struct pd_game g;
        memset(&g, 0, sizeof g);
        pd_game_detect(&g, data, (size_t) size);
        g.rom = data;
        g.romSize = (size_t) size;
        pd_game_identify_quiet(&g);
        static uint8_t fixed[0x8000];
        uint32_t at = 0;
        size_t len = pd_dex_entry_fix(&g, fixed, sizeof fixed, &at);
        printf("%s\n  %s: ", argv[i], g.title ? g.title : "(unknown)");
        if (!len) { printf("nothing to fix\n"); free(data); continue; }
        // As the game reads it (entry No. N) and after the fix, each number's creature against its entry's text.
        int before = 0, after = 0, numbers = 0;
        const struct pd_config* cfg = g.cfg;
        for (int n = 1; n <= cfg->nationalCount; n++) {
            int s = pd_dex_species(&g, n);
            if (!s) continue;
            numbers++;
            char buf[24], text[512];
            const char* name = pd_species_name(&g, s, buf, sizeof buf);
            for (int k = 0; k < 2; k++) {
                const uint8_t* e = k ? fixed + (size_t) n * cfg->dexEntryStride
                                     : data + (cfg->dexEntries - BASE) + (size_t) n * cfg->dexEntryStride;
                uint32_t p = (uint32_t) (e[0x10] | e[0x11] << 8 | e[0x12] << 16 | (uint32_t) e[0x13] << 24);
                if (p < BASE || p - BASE + 200 > (uint32_t) size) continue;
                pd_gen3_text(data + (p - BASE), 200, text, sizeof text);
                if (names_it(text, name)) *(k ? &after : &before) += 1;
            }
            if (n == 91 || n == 64) {
                struct pd_dex_entry d;
                if (pd_dex_entry(&g, n, &d)) printf("\n  No. %d %s: %.60s", n, name, d.description);
            }
        }
        printf("\n  %zu bytes at %08X; the entry names its creature for %d of %d numbers as the game has it, %d fixed\n",
            len, at, before, numbers, after);
        free(data);
    }
    return bad ? 1 : 0;
}

int main(int argc, char** argv) {
    if (argc > 1) return real_roms(argc, argv);
    synthetic();
    return 0;
}

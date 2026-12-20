// SPDX-License-Identifier: GPL-3.0-or-later
// ABILITY TEXTS (pd_ability_text, 3ds/core/pd_dex.c): what an ability does, read from the ROM by id. No real ROM: a
// made-up one laid out each way the games keep the table (pointers before the names as FireRed does, after them as
// Emerald does, the expansion's records, the Game Freak header's table), and one with no table, which gives "".
// Given ROM paths (arguments), it also reports each real cart instead: the game, how many abilities have a text, and
// the first few (a check on real games, by hand: never point it at the only copy of a ROM, use a scratch copy).
#include "pd_dex.h"
#include "pd_game.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROM_SIZE 0x40000u
#define BASE 0x08000000u
#define COUNT 78

static uint8_t rom[ROM_SIZE];

// Gen 3 text: capitals, small letters, digits, space and full stop; 0xFF ends it.
static uint32_t put_text(uint32_t at, const char* s) {
    for (; *s; s++, at++) {
        uint8_t c = 0;
        if (*s >= 'A' && *s <= 'Z') c = (uint8_t) (0xBB + *s - 'A');
        else if (*s >= 'a' && *s <= 'z') c = (uint8_t) (0xD5 + *s - 'a');
        else if (*s >= '0' && *s <= '9') c = (uint8_t) (0xA1 + *s - '0');
        else if (*s == '.') c = 0xAD;
        rom[at] = c;
    }
    rom[at++] = 0xFF;
    return at;
}

static void put_word(uint32_t at, uint32_t v) {
    for (int i = 0; i < 4; i++) rom[at + (uint32_t) i] = (uint8_t) (v >> (8 * i));
}

static const char* number(int id) {
    static const char* const W[] = { "ZERO", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE" };
    static char out[40];
    snprintf(out, sizeof out, "%s %s", W[id / 10], W[id % 10]);
    return out;
}

// Descriptions from 0x1000 (id N reads "Effect number N."), their addresses in texts[].
static uint32_t texts[COUNT];
static void put_texts(void) {
    uint32_t at = 0x1000;
    for (int id = 0; id < COUNT; id++) {
        char s[64];
        snprintf(s, sizeof s, "Effect number %d.", id);
        texts[id] = BASE + at;
        at = put_text(at, s);
    }
}

// Names at OFF, STRIDE bytes each (13 letters), with the description's pointer at +descOff when descOff > 0.
static void put_names(uint32_t off, uint32_t stride, uint32_t descOff) {
    for (int id = 0; id < COUNT; id++) {
        uint32_t at = off + (uint32_t) id * stride;
        memset(rom + at, 0xFF, stride);
        if (id) put_text(at, number(id));
        if (descOff) put_word(at + descOff, texts[id]);
    }
}

static void put_pointers(uint32_t off) {
    for (int id = 0; id < COUNT; id++) put_word(off + 4u * (uint32_t) id, texts[id]);
}

static unsigned loads;

static void check(const char* what, const struct pd_config* cfg, bool found) {
    struct pd_game g;
    memset(&g, 0, sizeof g);
    g.rom = rom;
    g.romSize = ROM_SIZE;
    g.loadId = ++loads;
    g.cfg = cfg;
    char text[256], name[32];
    pd_ability_name(&g, 7, name, sizeof name);
    assert(!strcmp(name, "ZERO SEVEN"));
    for (int id = 1; id < COUNT; id++) {
        pd_ability_text(&g, id, text, sizeof text);
        char want[64] = "";
        if (found) snprintf(want, sizeof want, "Effect number %d.", id);
        if (strcmp(text, want)) {
            fprintf(stderr, "%s: ability %d reads \"%s\", want \"%s\"\n", what, id, text, want);
            exit(1);
        }
    }
    pd_ability_text(&g, 0, text, sizeof text);
    assert(!*text);
    pd_ability_text(&g, COUNT + 40, text, sizeof text);
    assert(!*text);
    printf("%s: %s\n", what, found ? "every text read" : "none, as wanted");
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
        int found = 0, names = 0;
        char text[256], name[32], first[3][300] = { "", "", "" };
        for (int id = 1; id < 1024; id++) {
            pd_ability_name(&g, id, name, sizeof name);
            if (*name) names++;
            pd_ability_text(&g, id, text, sizeof text);
            if (!*text) continue;
            if (found < 3) snprintf(first[found], sizeof first[found], "%d %s: %s", id, name, text);
            found++;
        }
        printf("%s\n  %s: %d names, %d texts\n", argv[i], g.title ? g.title : "(unknown)", names, found);
        for (int k = 0; k < 3 && *first[k]; k++) printf("    %s\n", first[k]);
        free(data);
    }
    return bad ? 1 : 0;
}

int main(int argc, char** argv) {
    if (argc > 1) return real_roms(argc, argv);
    static struct pd_config cfg[5];
    // FireRed: the description pointers end where the names begin.
    memset(rom, 0, sizeof rom);
    put_texts();
    put_pointers(0x8000);
    put_names(0x8000 + 4 * COUNT, 13, 0);
    cfg[0].abilityNames = BASE + 0x8000 + 4 * COUNT;
    cfg[0].abilityNameLength = 13;
    check("pointers before the names", &cfg[0], true);

    // Emerald: the names, then (after other data) the pointers.
    memset(rom, 0, sizeof rom);
    put_texts();
    put_names(0x8000, 13, 0);
    put_pointers((0x8000 + 13 * COUNT + 0x40) & ~3u);
    cfg[1] = cfg[0];
    cfg[1].abilityNames = BASE + 0x8000;
    check("pointers after the names", &cfg[1], true);

    // The expansion: records of a 17-byte name and the description's pointer.
    memset(rom, 0, sizeof rom);
    put_texts();
    put_names(0x8000, 24, 20);
    cfg[2] = cfg[1];
    cfg[2].abilityNameLength = 17;
    cfg[2].abilityNameStride = 24;
    check("the expansion's records", &cfg[2], true);

    // A hack that moved both and kept the header's two words up to date.
    memset(rom, 0, sizeof rom);
    put_texts();
    put_names(0x20000, 13, 0);
    put_pointers(0x30000);
    put_word(0x100 + 0xC0, BASE + 0x20000);
    put_word(0x100 + 0xC4, BASE + 0x30000);
    cfg[3] = cfg[0];
    cfg[3].abilityNames = BASE + 0x20000;
    check("the Game Freak header's table", &cfg[3], true);

    // No table anywhere: the names alone.
    memset(rom, 0, sizeof rom);
    put_texts();
    put_names(0x20000, 13, 0);
    cfg[4] = cfg[3];
    check("no table", &cfg[4], false);
    return 0;
}

// SPDX-License-Identifier: GPL-3.0-or-later
// Borrowed bag icons (pd_icon.c's pd_item_icons_borrow, the app's ItemIconArt.kt): Ruby and Sapphire games draw items
// 1..348 from a retail Emerald / FireRed / LeafGreen, and so does Crown (its table blanked); anything else borrows nothing.
#include "pd_canvas.h"
#include "pd_game.h"
#include "pd_icon.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EMERALD_TABLE 0x08614410u

static void put32(uint8_t* p, uint32_t v) {
    for (int i = 0; i < 4; i++) p[i] = (uint8_t) (v >> (8 * i));
}

// BIOS LZ77 made of literals only; returns its length.
static size_t lz(uint8_t* out, const uint8_t* data, size_t n) {
    size_t o = 0;
    out[o++] = 0x10; out[o++] = (uint8_t) n; out[o++] = (uint8_t) (n >> 8); out[o++] = (uint8_t) (n >> 16);
    for (size_t i = 0; i < n; i += 8) {
        out[o++] = 0;
        for (size_t k = i; k < i + 8 && k < n; k++) out[o++] = data[k];
    }
    return o;
}

// A fake ROM with [code]: an Emerald-shaped icon table whose every item's top-left pixel is colour 1 (pure red).
static uint8_t* fake_rom(const char* code, size_t* size) {
    size_t tableAt = EMERALD_TABLE - 0x08000000u;
    *size = tableAt + 400 * 8 + 0x1000;
    uint8_t* rom = calloc(1, *size);
    memcpy(rom + 0xAC, code, 4);
    uint8_t tiles[9 * 32] = { 0x01 }, pal[32] = { 0 };
    pal[2] = 0x1F;
    size_t tilesAt = tableAt + 400 * 8;
    size_t palAt = tilesAt + lz(rom + tilesAt, tiles, sizeof tiles) + 4;
    lz(rom + palAt, pal, sizeof pal);
    for (int id = 0; id <= PD_BORROWED_ITEMS; id++) {
        put32(rom + tableAt + (size_t) id * 8, 0x08000000u + (uint32_t) tilesAt);
        put32(rom + tableAt + (size_t) id * 8 + 4, 0x08000000u + (uint32_t) palAt);
    }
    return rom;
}

int main(void) {
    assert(pd_retail_item_icon_table("BPEE", 0) == EMERALD_TABLE);
    assert(pd_retail_item_icon_table("BPRE", 1) != 0);
    assert(pd_retail_item_icon_table("AXVE", 0) == 0);

    // Light Platinum keeps Ruby's code: it needs the borrow, and draws nothing before it.
    size_t rubySize = 0x200;
    uint8_t* ruby = calloc(1, rubySize);
    memcpy(ruby + 0xAC, "AXVE", 4);
    struct pd_game g;
    pd_game_detect(&g, ruby, rubySize);
    g.rom = ruby;
    g.romSize = rubySize;
    assert(pd_item_icons_need_borrow(&g));
    uint32_t px[32 * 32];
    struct pd_canvas c = { .w = 32, .h = 32, .px = px, .cx0 = 0, .cy0 = 0, .cx1 = 32, .cy1 = 32 };
    memset(px, 0, sizeof px);
    assert(!pd_draw_item_icon(&c, &g, 4, 0, 0, false));

    // A hack's ROM that kept no known header lends nothing.
    size_t size;
    uint8_t* other = fake_rom("AXVE", &size);
    assert(pd_item_icons_borrow(other, size) == 0 && !pd_item_icons_borrowed());
    free(other);

    uint8_t* emerald = fake_rom("BPEE", &size);
    assert(pd_item_icons_borrow(emerald, size) == PD_BORROWED_ITEMS && pd_item_icons_borrowed());
    free(emerald); // decoded: the ROM can go

    // A fresh load (the draw cache keys on it) now draws the Poke Ball, red top-left, clear beside it.
    pd_game_detect(&g, ruby, rubySize);
    g.rom = ruby;
    g.romSize = rubySize;
    assert(pd_draw_item_icon(&c, &g, 4, 0, 0, false));
    assert((px[0] & 0xFFFFFF) == 0xFF0000 || (px[0] & 0xFFFFFF) == 0xF80000);
    assert(px[1] == 0);
    assert(!pd_draw_item_icon(&c, &g, PD_BORROWED_ITEMS + 1, 0, 0, false));
    free(ruby);

    // Crown: FireRed's header and table address, every item pointing at one 32-byte blank picture. It borrows too,
    // and lends nothing.
    uint32_t frTable = pd_retail_item_icon_table("BPRE", 0);
    size_t crownSize = frTable - 0x08000000u + 400 * 8 + 0x100;
    uint8_t* crown = calloc(1, crownSize);
    memcpy(crown + 0xAC, "BPRE", 4);
    uint8_t blank[32] = { 0 };
    size_t blankAt = frTable - 0x08000000u + 400 * 8;
    lz(crown + blankAt, blank, sizeof blank);
    for (int id = 0; id < 400; id++) {
        put32(crown + frTable - 0x08000000u + (size_t) id * 8, 0x08000000u + (uint32_t) blankAt);
        put32(crown + frTable - 0x08000000u + (size_t) id * 8 + 4, 0x08000000u + (uint32_t) blankAt);
    }
    assert(pd_item_icons_blanked(crown, crownSize));
    pd_game_detect(&g, crown, crownSize);
    g.rom = crown;
    g.romSize = crownSize;
    assert(pd_item_icons_need_borrow(&g));
    memset(px, 0, sizeof px);
    assert(pd_draw_item_icon(&c, &g, 4, 0, 0, false));
    assert((px[0] & 0xFFFFFF) == 0xFF0000 || (px[0] & 0xFFFFFF) == 0xF80000);
    free(crown);

    // A real Emerald's table (many pictures) is not blanked, and the fake one (all items one full icon) isn't either.
    emerald = fake_rom("BPEE", &size);
    assert(!pd_item_icons_blanked(emerald, size));
    free(emerald);
    puts("item icons: ok");
    return 0;
}

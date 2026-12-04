// SPDX-License-Identifier: GPL-3.0-or-later
// SHARE CARD (pd_share.c): the picture's layout from its parts, the frames, the 3x copy, and the CARD tab's SAVE PICTURE
// and FRAME buttons. PD_SHARE_SHOTS=<dir> writes the pictures as PNGs to look at.
#include "pd_card.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "pd_share.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t out[PD_SHARE_W * PD_SHARE_H];
static uint32_t big[PD_SHARE_W * PD_SHARE_H * PD_SHARE_SCALE * PD_SHARE_SCALE];
static uint32_t card[216 * 136];

static void shot(const char* name, const uint32_t* px, int w, int h) {
    const char* dir = getenv("PD_SHARE_SHOTS");
    if (!dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    assert(pd_png_write(path, w, h, px));
}

// A made-up card: a cream face with its corners see-through, like pd_card_bounds' crop of the game's.
static void fake_card(void) {
    for (int y = 0; y < 136; y++)
        for (int x = 0; x < 216; x++) {
            bool corner = (x < 3 || x >= 213) && (y < 3 || y >= 133);
            card[y * 216 + x] = corner ? 0 : 0xFFE9D9A8;
        }
}

static void test_compose(void) {
    fake_card();
    struct pd_share_info info;
    memset(&info, 0, sizeof info);
    snprintf(info.trainer, sizeof info.trainer, "AYON");
    snprintf(info.game, sizeof info.game, "Emerald");
    snprintf(info.date, sizeof info.date, "2026-12-04");
    info.partyCount = 6;
    for (int i = 0; i < 6; i++) {
        info.species[i] = i + 1;
        info.level[i] = 50 + i;
    }
    info.champion = true;
    for (int f = 0; f < PD_SHARE_FRAMES; f++) {
        memset(out, 0, sizeof out);
        pd_share_compose(NULL, card, 216, 136, &info, f, out);
        // The frame's ground at the corners, the card's face where it sits, the frame through its see-through corner.
        uint32_t ground = out[0];
        assert(ground && out[PD_SHARE_W * PD_SHARE_H - 1] == ground);
        int cy = (PD_SHARE_H - 136) / 2;
        assert(out[(cy + 60) * PD_SHARE_W + 14 + 100] == 0xE9D9A8);
        assert(out[cy * PD_SHARE_W + 14] == ground);
        // Something drawn on the panel right of the card (the names, the party's balls, the foot).
        int lit = 0;
        for (int y = 10; y < PD_SHARE_H - 10; y++)
            for (int x = 14 + 216 + 12; x < PD_SHARE_W - 10; x++) lit += out[y * PD_SHARE_W + x] == 0xFFFFFF;
        assert(lit > 100);
        char name[32];
        snprintf(name, sizeof name, "share-%s", pd_share_frame_names[f]);
        shot(name, out, PD_SHARE_W, PD_SHARE_H);
    }
    // Each frame looks different; one out of range falls back to the first.
    uint32_t first;
    pd_share_compose(NULL, card, 216, 136, &info, 0, out);
    first = out[0];
    pd_share_compose(NULL, card, 216, 136, &info, 1, out);
    assert(out[0] != first);
    pd_share_compose(NULL, card, 216, 136, &info, 99, out);
    assert(out[0] == first);
    // No card: the panel takes the width, nothing read out of bounds.
    pd_share_compose(NULL, NULL, 0, 0, &info, 0, out);
    assert(out[0] == first);
    // A card too big for the picture is left out rather than overrunning it.
    pd_share_compose(NULL, card, PD_CARD_W + 1, 10, &info, 0, out);
    // Nothing to render without a game or a save.
    assert(!pd_share_render(NULL, NULL, 0, "2026-12-04", out));
}

static void test_upscale(void) {
    for (int i = 0; i < PD_SHARE_W * PD_SHARE_H; i++) out[i] = (uint32_t) i * 2654435761u & 0xFFFFFF;
    pd_share_upscale(out, big);
    const int W = PD_SHARE_W * PD_SHARE_SCALE;
    for (int y = 0; y < PD_SHARE_H * PD_SHARE_SCALE; y += 7)
        for (int x = 0; x < W; x += 5) assert(big[y * W + x] == out[(y / PD_SHARE_SCALE) * PD_SHARE_W + x / PD_SHARE_SCALE]);
    assert(W == 1200 && PD_SHARE_H * PD_SHARE_SCALE == 630);
}

static void test_buttons(void) {
    static struct pd_ui ui;
    memset(&ui, 0, sizeof ui);
    // SAVE PICTURE asks the host; FRAME steps through the frames and wraps.
    assert(ui_card_act(&ui, HIT_CARD_SHARE));
    assert(pd_ui_take_action(&ui) == PD_ACTION_SHARE_CARD);
    for (int i = 1; i <= PD_SHARE_FRAMES; i++) {
        assert(ui_card_act(&ui, HIT_CARD_FRAME));
        assert(ui.shareFrame == i % PD_SHARE_FRAMES);
    }
    assert(pd_ui_take_action(&ui) == PD_ACTION_NONE);
}

// With POCKET_TEST_EMERALD=<retail English Emerald (pret's build)> and PD_SHARE_SHOTS: the real thing, from the app's
// Emerald fixture (its RAM) and the ROM's own card art.
static uint8_t ewram[0x40000], iwram[0x8000];
static bool fixture_read(void* ctx, uint32_t addr, void* out, size_t len) {
    if (pd_rom_read(ctx, addr, out, len)) return true;
    if (addr >= 0x02000000 && addr + len <= 0x02040000) {
        memcpy(out, ewram + (addr - 0x02000000), len);
        return true;
    }
    if (addr >= 0x03000000 && addr + len <= 0x03008000) {
        memcpy(out, iwram + (addr - 0x03000000), len);
        return true;
    }
    return false;
}
static bool load(const char* path, void* buf, size_t len) {
    FILE* f = fopen(path, "rb");
    size_t n = f ? fread(buf, 1, len, f) : 0;
    if (f) fclose(f);
    return n == len;
}
static void test_real(void) {
    const char* romPath = getenv("POCKET_TEST_EMERALD");
    if (!romPath || !getenv("PD_SHARE_SHOTS")) return;
    static uint8_t rom[32 << 20];
    FILE* f = fopen(romPath, "rb");
    size_t n = f ? fread(rom, 1, sizeof rom, f) : 0;
    if (f) fclose(f);
    // The fixture beside this file's folder (__FILE__ is linux/test_share.c).
    char dir[512], p1[600], p2[600];
    snprintf(dir, sizeof dir, "%s", __FILE__);
    char* cut = strstr(dir, "linux/test_share.c");
    if (cut) *cut = 0;
    snprintf(p1, sizeof p1, "%sapp/src/test/resources/fixtures/emerald_vanilla/ewram.bin", dir);
    snprintf(p2, sizeof p2, "%sapp/src/test/resources/fixtures/emerald_vanilla/iwram.bin", dir);
    if (n < 0xC0 || !load(p1, ewram, sizeof ewram) || !load(p2, iwram, sizeof iwram)) return;
    static struct pd_game g;
    pd_game_detect(&g, rom, n);
    g.rom = rom;
    g.romSize = n;
    pd_game_identify(&g);
    static struct pd_snapshot s;
    pd_snapshot_read(&s, &g, fixture_read, &g);
    for (int fr = 0; fr < PD_SHARE_FRAMES; fr++) {
        assert(pd_share_render(&g, &s, fr, "2026-12-04", out));
        pd_share_upscale(out, big);
        char name[32];
        snprintf(name, sizeof name, "share-emerald-%d", fr);
        shot(name, big, PD_SHARE_W * PD_SHARE_SCALE, PD_SHARE_H * PD_SHARE_SCALE);
    }
}

int main(void) {
    test_compose();
    test_real();
    test_upscale();
    test_buttons();
    puts("share: ok");
    return 0;
}

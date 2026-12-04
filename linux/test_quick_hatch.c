// SPDX-License-Identifier: GPL-3.0-or-later
// QUICK HATCH (field_items.c, the app's QuickHatch.kt): which ROMs get it, the summary's HATCH and its question, and
// the setting kept in settings.ini. With POCKET_TEST_EMERALD=<retail English Emerald>, also that the ROM's field and
// party functions are where the config says (CI has no ROM, so that part is skipped there).
#include "field_items.h"
#include "pd_game.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t pixels[480 * 360];

static void header(uint8_t* h, const char* code) {
    memset(h, 0, 0xC0);
    memcpy(h + 0xAC, code, 4);
}

static bool has(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return true;
    return false;
}
static void tap(struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) {
            struct pd_hit h = ui->hits[i];
            pd_ui_touch(ui, h.x + 1, h.y + 1, true);
            pd_ui_touch(ui, h.x + 1, h.y + 1, false);
            return;
        }
    assert(!"no such hit");
}

static void test_which_roms(void) {
    uint8_t h[0xC0];
    struct pd_game g;
    // Retail Emerald, every language: Emerald's daycare step counter.
    header(h, "BPEE");
    pd_game_detect(&g, h, 0x1000000);
    assert(g.cfg && quick_hatch_counter_off(&g) == 0x314C);
    header(h, "BPED");
    pd_game_detect(&g, h, 0x1000000);
    assert(!g.cfg || quick_hatch_counter_off(&g) == 0x314C);
    // A rebuild whose SaveBlock1 moved, Ruby / Sapphire and FireRed: not offered.
    header(h, "BPEE");
    pd_game_detect(&g, h, 0x1000000);
    g.guide = PD_GUIDE_EMERALD_LEGACY;
    assert(quick_hatch_counter_off(&g) == 0);
    g.guide = PD_GUIDE_EMERALD_KAIZO;
    assert(quick_hatch_counter_off(&g) == 0x314C);
    header(h, "AXVE");
    pd_game_detect(&g, h, 0x1000000);
    assert(quick_hatch_counter_off(&g) == 0);
    header(h, "BPRE");
    pd_game_detect(&g, h, 0x1000000);
    assert(quick_hatch_counter_off(&g) == 0);
    assert(quick_hatch_counter_off(NULL) == 0);
    // Without the ROM's bytes the code can't be checked: not supported.
    header(h, "BPEE");
    pd_game_detect(&g, h, 0x1000000);
    assert(!quick_hatch_supported(&g, NULL, 0));
    // The answers, in the app's words.
    assert(!strcmp(item_reason(ITEM_HATCHING), "Take one step and it hatches."));
    assert(strstr(item_reason(ITEM_EGG_AHEAD), "higher in your party"));
}

static void test_rom(void) {
    const char* path = getenv("POCKET_TEST_EMERALD");
    if (!path || !*path) {
        puts("quick hatch: no POCKET_TEST_EMERALD, ROM check skipped");
        return;
    }
    FILE* f = fopen(path, "rb");
    assert(f);
    static uint8_t rom[0x1000000];
    size_t len = fread(rom, 1, sizeof rom, f);
    fclose(f);
    struct pd_game g;
    pd_game_detect(&g, rom, len);
    g.rom = rom;
    g.romSize = len;
    pd_game_identify_quiet(&g);
    assert(quick_hatch_counter_off(&g) == 0x314C);
    assert(quick_hatch_supported(&g, rom, len));
}

static void test_summary(void) {
    uint8_t h[0xC0];
    struct pd_game g;
    header(h, "BPEE");
    pd_game_detect(&g, h, 0x1000000);
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(!st.quickHatch); // off until the player turns it on
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_snapshot snap = {.valid = true, .partyCount = 2};
    snap.party[0].species = 1;
    snap.party[0].level = 5;
    snap.party[0].hp = snap.party[0].maxHp = 20;
    snap.party[1].species = PD_SPECIES_EGG;
    snap.party[1].egg = true;
    snap.party[1].personality = 0x12345678;
    struct pd_host_info host = {.hasQuickHatch = true, .quickHatchFits = true, .batteryPct = -1};
    struct pd_canvas c;
    pd_canvas_init(&c, 480, 360, pixels);
    ui.tab = PD_TAB_PARTY;
    ui.summarySlot = 1;
    // Off: no HATCH.
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(!has(&ui, HIT_SUMMARY_HATCH));
    // On: the Egg gets HATCH, which asks first; HATCH there hands the host the job.
    st.quickHatch = true;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(has(&ui, HIT_SUMMARY_HATCH));
    tap(&ui, HIT_SUMMARY_HATCH);
    assert(ui.overlay == PD_OVERLAY_CONFIRM_HATCH);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_NO);
    assert(ui.overlay == PD_OVERLAY_NONE && pd_ui_take_action(&ui) == PD_ACTION_NONE);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_SUMMARY_HATCH);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_YES);
    assert(pd_ui_take_action(&ui) == PD_ACTION_QUICK_HATCH && ui.summarySlot == 1);
    // Not an Egg: none.
    ui.summarySlot = 0;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(!has(&ui, HIT_SUMMARY_HATCH));
    // A game it can't work in: none, and the row reads N/A.
    host.quickHatchFits = false;
    ui.summarySlot = 1;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(!has(&ui, HIT_SUMMARY_HATCH));
}

static void test_settings_file(void) {
    const char* path = "pd-quick-hatch-test.ini";
    struct pd_settings s, again;
    pd_settings_defaults(&s);
    s.quickHatch = true;
    assert(pd_settings_save(&s, path));
    pd_settings_load(&again, path);
    assert(again.quickHatch);
    s.quickHatch = false;
    assert(pd_settings_save(&s, path));
    pd_settings_load(&again, path);
    assert(!again.quickHatch);
    remove(path);
}

int main(void) {
    test_which_roms();
    test_rom();
    test_summary();
    test_settings_file();
    puts("quick hatch: ok");
    return 0;
}

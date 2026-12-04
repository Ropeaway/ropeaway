// SPDX-License-Identifier: GPL-3.0-or-later
// WILD PIN (pd_wild_pin.c, the app's WildPin.kt): the blocks a pin writes, when it ends, why it's greyed and the setting
// kept in settings.ini. With POCKET_TEST_EMERALD=<retail English Emerald>, also a real map's slots and GUIDE > HERE's
// PIN / UNPIN (CI has no ROM, so that part is skipped there).
#include "pd_game.h"
#include "pd_romart.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "pd_wild_pin.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t pixels[480 * 360];

static void slot(uint8_t* b, int i, int min, int max, int species) {
    b[i * 4] = (uint8_t) min;
    b[i * 4 + 1] = (uint8_t) max;
    b[i * 4 + 2] = (uint8_t) (species & 0xFF);
    b[i * 4 + 3] = (uint8_t) (species >> 8);
}

static void test_make(void) {
    struct pd_pin_slots land = { .addr = 0x083A0000u, .count = 12 };
    for (int i = 0; i < 12; i++) slot(land.bytes, i, 2 + i % 3, 3 + i % 3, i < 4 ? 300 : 301);
    slot(land.bytes, 11, 7, 9, 300);
    struct pd_wild_pin p;
    assert(pd_wild_pin_make(300, 0, 16, PD_PIN_LAND, &land, 1, &p));
    assert(p.blockCount == 1 && p.minLevel == 2 && p.maxLevel == 9 && p.species == 300);
    assert(p.blocks[0].addr == 0x083A0000u && p.blocks[0].size == 48);
    assert(p.blocks[0].crc == pd_crc32(land.bytes, 48));
    for (int i = 0; i < 12; i++) {
        const uint8_t* d = p.blocks[0].data + i * 4;
        assert(d[0] == 2 && d[1] == 9 && d[2] == (300 & 0xFF) && d[3] == 300 >> 8);
    }
    assert(pd_wild_pin_on_map(&p, 0, 16) && !pd_wild_pin_on_map(&p, 0, 17));
    // A species the slots don't hold, a slot array outside the ROM, too many slots for the method: no pin.
    assert(!pd_wild_pin_make(302, 0, 16, PD_PIN_LAND, &land, 1, &p) && p.blockCount == 0);
    struct pd_pin_slots off = land;
    off.addr = 0x02000000u;
    assert(!pd_wild_pin_make(300, 0, 16, PD_PIN_LAND, &off, 1, &p));
    assert(!pd_wild_pin_make(300, 0, 16, PD_PIN_WATER, &land, 1, &p));
    // Time-of-day sets: the same array twice counts once, overlapping ones are refused, levels span every table.
    struct pd_pin_slots sets[3] = { land, land, land };
    sets[2].addr = 0x083A1000u;
    slot(sets[2].bytes, 0, 20, 22, 300);
    assert(pd_wild_pin_make(300, 0, 16, PD_PIN_LAND, sets, 3, &p));
    assert(p.blockCount == 2 && p.minLevel == 2 && p.maxLevel == 22);
    sets[2].addr = 0x083A0010u;
    assert(!pd_wild_pin_make(300, 0, 16, PD_PIN_LAND, sets, 3, &p));
    // A slot that can't be real (level 0) is skipped for the levels.
    struct pd_pin_slots water = { .addr = 0x083A2000u, .count = 5 };
    for (int i = 0; i < 5; i++) slot(water.bytes, i, 20, 30, 400);
    slot(water.bytes, 2, 0, 50, 400);
    assert(pd_wild_pin_make(400, 1, 2, PD_PIN_WATER, &water, 1, &p) && p.minLevel == 20 && p.maxLevel == 30);
    char text[256];
    pd_wild_pin_text(&p, text, sizeof text);
    char want[48];
    snprintf(want, sizeof want, "block 083A2000 %08X 141E9001", (unsigned) pd_crc32(water.bytes, 20));
    assert(!strncmp(text, want, strlen(want)) && text[strlen(text) - 1] == '\n');
}

static void test_rules(void) {
    // HERE's sections: grass, surfing, rock smash and the three rods pin; HEADBUTT doesn't.
    assert(pd_wild_pin_method_for_section(0) == PD_PIN_LAND);
    assert(pd_wild_pin_method_for_section(1) == PD_PIN_WATER);
    assert(pd_wild_pin_method_for_section(2) == PD_PIN_ROCK_SMASH);
    for (int m = 3; m <= 5; m++) assert(pd_wild_pin_method_for_section(m) == PD_PIN_FISHING);
    assert(pd_wild_pin_method_for_section(6) == -1 && pd_wild_pin_method_for_section(7) == -1);
    assert(pd_wild_pin_method_slots(PD_PIN_LAND) == 12 && pd_wild_pin_method_slots(PD_PIN_FISHING) == 10);
    // Greyed: the NUZLOCKE tracker first, then a battle.
    assert(!strcmp(pd_wild_pin_blocked(true, true), "OFF IN A NUZLOCKE RUN"));
    assert(!strcmp(pd_wild_pin_blocked(false, true), "NOT IN A BATTLE"));
    assert(!pd_wild_pin_blocked(false, false));
    // A wild battle ends it, a trainer's doesn't, one that can't be read does.
    assert(pd_wild_pin_ends_on_battle(0, true));
    assert(!pd_wild_pin_ends_on_battle(0x0008, true));
    assert(!pd_wild_pin_ends_on_battle(0x0009, true));
    assert(pd_wild_pin_ends_on_battle(0x0008, false));
    // Without the ROM's bytes nothing can be checked: not offered.
    uint8_t h[0xC0] = { 0 };
    memcpy(h + 0xAC, "BPEE", 4);
    struct pd_game g;
    pd_game_detect(&g, h, 0x1000000);
    assert(!pd_wild_pin_offered(&g) && !pd_wild_pin_offered(NULL));
}

static void test_settings_file(void) {
    const char* path = "pd-wild-pin-test.ini";
    struct pd_settings s, again;
    pd_settings_defaults(&s);
    assert(!s.wildPinOff); // on until the player turns it off
    s.wildPinOff = true;
    assert(pd_settings_save(&s, path));
    pd_settings_load(&again, path);
    assert(again.wildPinOff);
    s.wildPinOff = false;
    assert(pd_settings_save(&s, path));
    pd_settings_load(&again, path);
    assert(!again.wildPinOff);
    remove(path);
}

static int hit_of(const struct pd_ui* ui, int lo, int hi) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id >= lo && ui->hits[i].id < hi) return i;
    return -1;
}
static void tap_hit(struct pd_ui* ui, int k) {
    struct pd_hit h = ui->hits[k];
    pd_ui_touch(ui, h.x + 1, h.y + 1, true);
    pd_ui_touch(ui, h.x + 1, h.y + 1, false);
}

static void test_rom(void) {
    const char* path = getenv("POCKET_TEST_EMERALD");
    if (!path || !*path) {
        puts("wild pin: no POCKET_TEST_EMERALD, ROM check skipped");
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
    assert(pd_wild_pin_offered(&g));
    // The first route's grass (map 0.16): 12 land slots, no water there.
    struct pd_snapshot snap = { .valid = true, .posOk = true, .mapGroup = 0, .mapNum = 16, .hour = -1 };
    struct pd_pin_slots sets[PD_PIN_MAX_SETS];
    assert(pd_wild_pin_slots(&g, &snap, PD_PIN_LAND, sets, PD_PIN_MAX_SETS) == 1 && sets[0].count == 12);
    assert(pd_wild_pin_slots(&g, &snap, PD_PIN_WATER, sets, PD_PIN_MAX_SETS) == 0);
    int species = sets[0].bytes[2] | sets[0].bytes[3] << 8;
    struct pd_wild_pin pin;
    assert(pd_wild_pin_for(&g, &snap, PD_PIN_LAND, species, &pin) && pin.blockCount == 1);
    assert(pin.blocks[0].crc == pd_crc32(rom + (pin.blocks[0].addr - 0x08000000u), 48));
    assert(!pd_wild_pin_for(&g, &snap, PD_PIN_LAND, 1, &pin));

    // GUIDE > HERE: the grass rows carry PIN; a tap asks the host; UNPIN on the one pinned; greyed in a battle.
    struct pd_settings st;
    pd_settings_defaults(&st);
    st.guideNotice = ~0;
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .hasWildPin = true, .wildPinFits = true, .batteryPct = -1 };
    struct pd_canvas c;
    pd_canvas_init(&c, 480, 360, pixels);
    ui.tab = PD_TAB_GUIDE;
    ui.guidePage = 0;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    int k = hit_of(&ui, HIT_GUIDE_PIN, HIT_GUIDE_PIN + 160);
    assert(k >= 0);
    tap_hit(&ui, k);
    assert(pd_ui_take_action(&ui) == PD_ACTION_WILD_PIN && ui.pinMethod == PD_PIN_LAND && ui.pinSpecies > 0);
    assert(pd_wild_pin_for(&g, &snap, ui.pinMethod, ui.pinSpecies, &pin));
    host.wildPinSpecies = ui.pinSpecies;
    host.wildPinMethod = ui.pinMethod;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    bool unpinned = false;
    for (int i = 0; i < ui.hitCount && !unpinned; i++) {
        if (ui.hits[i].id < HIT_GUIDE_PIN || ui.hits[i].id >= HIT_GUIDE_PIN + 160) continue;
        tap_hit(&ui, i);
        unpinned = pd_ui_take_action(&ui) == PD_ACTION_WILD_UNPIN;
        pd_ui_draw(&ui, &c, &g, &snap, &host);
    }
    assert(unpinned);
    // WILD PIN off, or a battle up: no PIN to tap.
    st.wildPinOff = true;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_of(&ui, HIT_GUIDE_PIN, HIT_GUIDE_PIN + 160) < 0);
    st.wildPinOff = false;
    snap.inBattle = true;
    ui.tab = PD_TAB_GUIDE;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    if (ui.tab == PD_TAB_GUIDE) assert(hit_of(&ui, HIT_GUIDE_PIN, HIT_GUIDE_PIN + 160) < 0);
    // A game it doesn't work in: none.
    snap.inBattle = false;
    host.wildPinFits = false;
    ui.tab = PD_TAB_GUIDE;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_of(&ui, HIT_GUIDE_PIN, HIT_GUIDE_PIN + 160) < 0);
}

int main(void) {
    test_make();
    test_rules();
    test_settings_file();
    test_rom();
    puts("wild pin: ok");
    return 0;
}

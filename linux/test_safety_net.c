// SPDX-License-Identifier: GPL-3.0-or-later
// SAFETY NET (safety_net.c): which battles keep a state and once only, when it's off, the files and the ring of three,
// the setting in settings.ini, and STATES' section (a kept one's LOAD asks first, then goes to the host).
#include "pd_game.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "safety_net.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t pixels[480 * 360];

// A battle seen from its first turn on: a trainer's or a wild one, foes read.
static struct safety_net_seen battle(uint32_t now, bool trainer, uint32_t flags) {
    struct safety_net_seen s = { .now = now, .battle = true, .foesRead = true, .trainer = trainer, .flagsKnown = true,
                                 .battleTypeFlags = flags | (trainer ? SAFETY_NET_TYPE_TRAINER : 0),
                                 .foeSpecies = 74, .foeLevel = 12, .shinyName = "GLIMMOTH",
                                 .bossSpecies = 95, .bossLevel = 14, .bossTitle = "GYM LEADER BRINE" };
    return s;
}

static void test_triggers(void) {
    struct safety_net sn = { 0 };
    char arg[64], label[96];
    // An ordinary wild battle keeps none, all battle long.
    struct safety_net_seen s = battle(1000, false, 0);
    for (uint32_t t = 1000; t < 1000 + SAFETY_NET_WINDOW_MS + 2000; t += 500) {
        s.now = t;
        assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    }
    // An ordinary trainer (its lead isn't the boss's) keeps none either.
    struct safety_net_seen off = { .now = 30000 };
    assert(safety_net_check(&sn, &off, arg, sizeof arg) == SAFETY_NET_NONE);
    s = battle(31000, true, 0);
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    // The NEXT BOSS: lead species and level both match.
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(40000, true, 0);
    s.foeSpecies = 95;
    s.foeLevel = 13; // the species alone isn't enough
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    s.foeLevel = 14;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_BOSS && !strcmp(arg, "GYM LEADER BRINE"));
    safety_net_label(SAFETY_NET_BOSS, arg, label, sizeof label);
    assert(!strcmp(label, "BEFORE GYM LEADER BRINE"));
    // One per battle: the same battle never fires again.
    s.now += 500;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    s.foeShiny = true;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    // A boss whose foes aren't read yet waits for them (the field read says "battle" first).
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(50000, true, 0);
    s.foeSpecies = 95;
    s.foeLevel = 14;
    s.foesRead = false;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    s.foesRead = true;
    s.now += 500;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_BOSS);
    // No boss known: a trainer is just a trainer.
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(60000, true, 0);
    s.foeSpecies = 95;
    s.foeLevel = 14;
    s.bossSpecies = 0;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);

    // The legendary bit, where battleTypeFlags is known ...
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(70000, false, SAFETY_NET_TYPE_LEGENDARY);
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_LEGENDARY && !arg[0]);
    safety_net_label(SAFETY_NET_LEGENDARY, arg, label, sizeof label);
    assert(!strcmp(label, "LEGENDARY"));
    // ... and not where it isn't (the same bits, unread, are no legendary).
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(80000, false, SAFETY_NET_TYPE_LEGENDARY);
    s.flagsKnown = false;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    // A shiny foe, wild, its species named.
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(90000, false, 0);
    s.foeShiny = true;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_SHINY && !strcmp(arg, "GLIMMOTH"));
    safety_net_label(SAFETY_NET_SHINY, arg, label, sizeof label);
    assert(!strcmp(label, "SHINY GLIMMOTH"));
    // A shiny legendary is kept as the shiny it is; still one state.
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(100000, false, SAFETY_NET_TYPE_LEGENDARY);
    s.foeShiny = true;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_SHINY);
    s.now += 500;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    // A link or co-op battle never keeps one.
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(110000, true, SAFETY_NET_TYPE_LINK);
    s.foeSpecies = 95;
    s.foeLevel = 14;
    s.foeShiny = true;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    // A shiny first seen long after the battle started is no battle's start.
    safety_net_check(&sn, &off, arg, sizeof arg);
    s = battle(120000, false, 0);
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
    s.now += SAFETY_NET_WINDOW_MS + 1;
    s.foeShiny = true;
    assert(safety_net_check(&sn, &s, arg, sizeof arg) == SAFETY_NET_NONE);
}

static void test_gate(void) {
    struct safety_net_gate g = { .setting = -1 };
    assert(safety_net_on(&g)); // ON at first
    g.nuzlocke = true;
    assert(!safety_net_on(&g)); // OFF at first in a NUZLOCKE game ...
    g.setting = 1;
    assert(safety_net_on(&g)); // ... until the player turns it on
    g.setting = 0;
    g.nuzlocke = false;
    assert(!safety_net_on(&g)); // the setting off
    g.setting = 1;
    g.hardcore = true;
    assert(!safety_net_on(&g)); // never in RetroAchievements hardcore
    g.hardcore = false;
    g.linked = true;
    assert(!safety_net_on(&g)); // nor link play
    assert(!safety_net_on(NULL));
    assert(pd_settings_safety_net(-1, false) && !pd_settings_safety_net(-1, true));
    assert(pd_settings_safety_net(1, true) && !pd_settings_safety_net(0, false));
}

static void test_refresh(void) {
    assert(safety_net_refresh_due(false, 0, 10)); // nothing kept yet: at once
    assert(!safety_net_refresh_due(true, 1000, 1000 + SAFETY_NET_REFRESH_MS - 1));
    assert(safety_net_refresh_due(true, 1000, 1000 + SAFETY_NET_REFRESH_MS));
    assert(safety_net_refresh_due(true, 0xFFFFF000u, 0xFFFFF000u + SAFETY_NET_REFRESH_MS)); // across the wrap
}

static void test_files(void) {
    char path[256];
    safety_net_path(path, sizeof path, "DATA", "Emerald.gba", 2);
    assert(!strcmp(path, "DATA/states/Emerald.gba.safety.2.ss"));
    // The ring: the first missing, then the oldest.
    time_t when[SAFETY_NET_STATES] = { 0, 0, 0 };
    assert(safety_net_next(when, -1) == 0);
    when[0] = 100;
    assert(safety_net_next(when, -1) == 1);
    when[1] = 200;
    when[2] = 300;
    assert(safety_net_next(when, -1) == 0);
    when[0] = 400;
    assert(safety_net_next(when, -1) == 1);
    // The same battle again (a boss tried twice) replaces its own.
    assert(safety_net_next(when, 2) == 2);
    // Newest first for STATES.
    int order[SAFETY_NET_STATES];
    assert(safety_net_order(when, order) == 3 && order[0] == 0 && order[1] == 2 && order[2] == 1);
    time_t some[SAFETY_NET_STATES] = { 0, 50, 0 };
    assert(safety_net_order(some, order) == 1 && order[0] == 1);
    // The label file's line, and back.
    char line[128], arg[64];
    safety_net_label_line(SAFETY_NET_BOSS, "GYM LEADER BRINE", line, sizeof line);
    assert(!strcmp(line, "BOSS\tGYM LEADER BRINE"));
    assert(safety_net_label_parse(line, arg, sizeof arg) == SAFETY_NET_BOSS && !strcmp(arg, "GYM LEADER BRINE"));
    safety_net_label_line(SAFETY_NET_LEGENDARY, "x", line, sizeof line);
    assert(!strcmp(line, "LEGENDARY\t"));
    assert(safety_net_label_parse("LEGENDARY\t\n", arg, sizeof arg) == SAFETY_NET_LEGENDARY && !arg[0]);
    assert(safety_net_label_parse("SHINY\tGLIMMOTH\r\n", arg, sizeof arg) == SAFETY_NET_SHINY && !strcmp(arg, "GLIMMOTH"));
    assert(safety_net_label_parse("SHINYX\tA", arg, sizeof arg) == SAFETY_NET_NONE);
    assert(safety_net_label_parse("", arg, sizeof arg) == SAFETY_NET_NONE);
    assert(safety_net_label_parse(NULL, arg, sizeof arg) == SAFETY_NET_NONE);
}

static void test_settings_file(void) {
    const char* path = "pd-safety-net-test.ini";
    struct pd_settings s, again;
    pd_settings_defaults(&s);
    assert(s.safetyNet == -1); // not chosen: ON, OFF in a NUZLOCKE game
    for (int v = -1; v <= 1; v++) {
        s.safetyNet = v;
        assert(pd_settings_save(&s, path));
        assert(pd_settings_load(&again, path));
        assert(again.safetyNet == v);
    }
    // A settings.ini from before it: not chosen.
    FILE* f = fopen(path, "w");
    assert(f);
    fputs("rumble=1\n", f);
    fclose(f);
    assert(pd_settings_load(&again, path) && again.safetyNet == -1 && again.rumble);
    // A value out of range keeps the default.
    f = fopen(path, "w");
    fputs("safetynet=7\n", f);
    fclose(f);
    assert(pd_settings_load(&again, path) && again.safetyNet == -1);
    remove(path);
}

static int hit_of(const struct pd_ui* ui, int lo, int hi) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id >= lo && ui->hits[i].id < hi) return i;
    return -1;
}
static void tap_hit(struct pd_ui* ui, int k) {
    struct pd_hit h = ui->hits[k];
    pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, true);
    pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, false);
}

static void test_states_tab(void) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    uint8_t h[0xC0] = { 0 }; // an Emerald header: a game the companion reads
    memcpy(h + 0xAC, "BPEE", 4);
    struct pd_game g;
    pd_game_detect(&g, h, 0x1000000);
    assert(g.cfg);
    struct pd_snapshot snap = { .valid = true };
    static uint32_t thumb[PD_STATE_THUMB_W * PD_STATE_THUMB_H];
    struct pd_host_info host = { .batteryPct = -1, .hasStates = true, .hasSafetyNet = true, .fullSettings = true,
                                 .androidMenus = true };
    host.safety[0] = (struct pd_safety_slot) { .used = true, .kind = PD_SAFETY_BOSS, .arg = "GYM LEADER BRINE",
                                               .when = "12-13 18:40", .thumb = thumb };
    host.safety[1] = (struct pd_safety_slot) { .used = true, .kind = PD_SAFETY_SHINY, .arg = "GLIMMOTH",
                                               .when = "12-12 09:05" };
    struct pd_canvas c;
    for (int size = 0; size < 2; size++) { // the smallest companion and a roomy one
        pd_canvas_init(&c, size ? 480 : 320, size ? 360 : 240, pixels);
        ui.tab = PD_TAB_STATES;
        pd_ui_draw(&ui, &c, &g, &snap, &host);
        // Two kept, so two rows to tap, the empty third none; the slots' cards still there.
        assert(hit_of(&ui, HIT_STATE_SAFETY, HIT_STATE_SAFETY + 1) >= 0);
        assert(hit_of(&ui, HIT_STATE_SAFETY + 1, HIT_STATE_SAFETY + 2) >= 0);
        assert(hit_of(&ui, HIT_STATE_SAFETY + 2, HIT_STATE_SAFETY + 3) < 0);
        assert(hit_of(&ui, HIT_STATE_SLOT, HIT_STATE_SLOT + PD_STATE_SLOTS) >= 0);
        int k = hit_of(&ui, HIT_STATE_SAFETY, HIT_STATE_SAFETY + PD_SAFETY_SLOTS);
        assert(ui.hits[k].y + ui.hits[k].h <= c.h);
        // A tap asks first; YES hands the host that one to load.
        tap_hit(&ui, hit_of(&ui, HIT_STATE_SAFETY + 1, HIT_STATE_SAFETY + 2));
        assert(pd_ui_take_action(&ui) == PD_ACTION_NONE && ui.overlay == PD_OVERLAY_CONFIRM_SAFETY);
        pd_ui_draw(&ui, &c, &g, &snap, &host);
        tap_hit(&ui, hit_of(&ui, HIT_YES, HIT_YES + 1));
        assert(pd_ui_take_action(&ui) == PD_ACTION_SAFETY_LOAD && ui.actionSlot == 1);
        assert(ui.overlay == PD_OVERLAY_NONE);
    }
    // A host without it: no section.
    host.hasSafetyNet = false;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_of(&ui, HIT_STATE_SAFETY, HIT_STATE_SAFETY + PD_SAFETY_SLOTS) < 0);
}

int main(void) {
    test_triggers();
    test_gate();
    test_refresh();
    test_files();
    test_settings_file();
    test_states_tab();
    puts("safety net: ok");
    return 0;
}

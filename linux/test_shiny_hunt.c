// SPDX-License-Identifier: GPL-3.0-or-later
// SHINY HUNT (pd_hunt.c, the app's HuntLog.kt / ShinyHunts.kt; the HUNT tab, pd_ui_hunt.c): the log's text as the app
// writes it, the odds, the counter by method, the LOAD STATE hold and the tab's taps. PD_HUNT_SHOTS=<dir> writes the
// tab's pages as PNGs to look at; with POCKET_TEST_EMERALD=<retail English Emerald> they carry the game's icons.
#include "hud.h"
#include "pd_game.h"
#include "quick_menu.h"
#include "pd_hunt.h"
#include "pd_new.h"
#include "../3ds/desktop/pd_png.h"
#include "pd_romart.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct pd_hunts hunts; // big: kept off the stack

static void test_text(void) {
    // The app's text: a hunt kept before STEP (ten fields), one with phases and its shiny found, a second ACTIVE one
    // (on hold once read), a line that doesn't parse.
    const char* text = "v1\n"
                       "hunt\t1700000000000\tENCOUNTERS\t0\t\t120\t0\t3600000\tACTIVE\t0\n"
                       "hunt\t1690000000000\tRESETS\t280\tRALTS\t43\t4096\t600000\tFOUND\t1690000600000\t2\n"
                       "phase\t263\tZIGZAGOON\t12\t1690000100000\n"
                       "found\t280\tRALTS\t43\t1690000600000\n"
                       "hunt\t1680000000000\tEGGS\t0\t\t5\t0\t0\tACTIVE\t0\t1\n"
                       "hunt\tbroken\n";
    struct pd_hunt_log* log = &hunts.log;
    pd_hunt_decode(log, text);
    assert(log->count == 3);
    assert(log->hunts[0].method == PD_HUNT_ENCOUNTERS && log->hunts[0].step == 1 && log->hunts[0].count == 120);
    assert(log->hunts[0].status == PD_HUNT_ACTIVE && log->hunts[2].status == PD_HUNT_ON_HOLD);
    assert(log->hunts[1].phaseCount == 1 && log->hunts[1].phases[0].species == 263 && log->hunts[1].hasFound);
    assert(!strcmp(log->hunts[1].targetName, "RALTS") && log->hunts[1].step == 2 && log->hunts[1].odds == 4096);
    assert(pd_hunt_active(log) == 0 && pd_hunt_per_hour(&log->hunts[0]) == 120);
    // Written back the app's way, read again the same.
    static char out[8192];
#define FIRST "v1\nhunt\t1700000000000\tENCOUNTERS\t0\t\t120\t0\t3600000\tACTIVE\t0\t1\n"
    size_t n = pd_hunt_encode(log, out, sizeof out);
    assert(n == strlen(out) && !strncmp(out, FIRST, strlen(FIRST)));
    assert(strstr(out, "phase\t263\tZIGZAGOON\t12\t1690000100000\n") && strstr(out, "found\t280\tRALTS\t43\t1690000600000\n"));
    static struct pd_hunt_log again;
    pd_hunt_decode(&again, out);
    assert(again.count == 3 && again.hunts[2].status == PD_HUNT_ON_HOLD && again.hunts[1].found.count == 43);
    // A short buffer is cut but ended, and says the length it needed.
    char small[16];
    assert(pd_hunt_encode(log, small, sizeof small) == n && strlen(small) == sizeof small - 1);
    // Names never carry a tab.
    struct pd_hunt h = log->hunts[0];
    snprintf(h.targetName, sizeof h.targetName, "A\tB");
    h.target = 1;
    pd_hunt_put(log, &h);
    pd_hunt_encode(log, out, sizeof out);
    assert(strstr(out, "\t1\tA B\t"));
}

static void test_odds(void) {
    assert(pd_hunt_count_for(0.5, 8192) == 5678); // HuntOdds' own example
    assert(fabs(pd_hunt_chance_by(5678, 8192) - 0.5) < 0.001);
    assert(pd_hunt_chance_by(0, 8192) == 0 && pd_hunt_chance_by(3, 1) == 1.0);
    int pct, at;
    assert(pd_hunt_next_milestone(0, 8192, &pct, &at) && pct == 50 && at == 5678);
    assert(pd_hunt_next_milestone(5678, 8192, &pct, &at) && pct == 75);
    assert(!pd_hunt_next_milestone(100000, 8192, &pct, &at));
    char s[16];
    pd_hunt_number(1234567, s, sizeof s);
    assert(!strcmp(s, "1,234,567"));
    pd_hunt_number(999, s, sizeof s);
    assert(!strcmp(s, "999"));
}

static void test_log(void) {
    static struct pd_hunt_log log;
    memset(&log, 0, sizeof log);
    struct pd_hunt a = { .id = 1, .status = PD_HUNT_ACTIVE, .step = 1 }, b = { .id = 2, .status = PD_HUNT_ACTIVE, .step = 1 };
    pd_hunt_put(&log, &a);
    pd_hunt_put(&log, &b);
    // The newest first; making one ACTIVE put the one before on hold.
    assert(log.count == 2 && log.hunts[0].id == 2 && log.hunts[1].status == PD_HUNT_ON_HOLD);
    // Full: the oldest finished one makes room.
    for (int i = 0; log.count < PD_HUNT_MAX; i++) {
        struct pd_hunt f = { .id = 100 + i, .status = i == 0 ? PD_HUNT_FOUND : PD_HUNT_ON_HOLD, .step = 1 };
        pd_hunt_put(&log, &f);
    }
    struct pd_hunt c = { .id = 5000, .status = PD_HUNT_ON_HOLD, .step = 1 };
    pd_hunt_put(&log, &c);
    assert(log.count == PD_HUNT_MAX && log.hunts[0].id == 5000 && pd_hunt_index(&log, 100) < 0);
    pd_hunt_remove(&log, 5000);
    assert(log.count == PD_HUNT_MAX - 1 && pd_hunt_index(&log, 5000) < 0);
}

static struct pd_hunt_mon mon(int species, uint32_t pid, bool shiny, bool egg) {
    struct pd_hunt_mon m = { .species = species, .personality = pid, .shiny = shiny, .egg = egg };
    snprintf(m.name, sizeof m.name, "MON%d", species);
    return m;
}

static void test_counter(void) {
    struct pd_hunt_counter c;
    pd_hunt_counter_restart(&c);
    struct pd_hunt_sample s = { .valid = true, .partyCount = 1 };
    s.party[0] = mon(1, 0x11, false, false);
    // ENCOUNTERS: a wild double counts 2, once for the whole battle; trainers' don't.
    assert(pd_hunt_counter_sample(&c, PD_HUNT_ENCOUNTERS, &s).add == 0);
    s.inBattle = s.wild = true;
    s.foeCount = 2;
    s.foes[0] = mon(10, 0x20, false, false);
    s.foes[1] = mon(11, 0x21, false, false);
    assert(pd_hunt_counter_sample(&c, PD_HUNT_ENCOUNTERS, &s).add == 2);
    assert(pd_hunt_counter_sample(&c, PD_HUNT_ENCOUNTERS, &s).add == 0);
    s.inBattle = s.wild = false;
    s.foeCount = 0;
    pd_hunt_counter_sample(&c, PD_HUNT_ENCOUNTERS, &s);
    s.inBattle = true; // a trainer's
    assert(pd_hunt_counter_sample(&c, PD_HUNT_ENCOUNTERS, &s).add == 0);
    // A shiny foe is reported once.
    s.wild = true;
    s.foeCount = 1;
    s.foes[0] = mon(12, 0x30, true, false);
    struct pd_hunt_step st = pd_hunt_counter_sample(&c, PD_HUNT_ENCOUNTERS, &s);
    assert(st.add == 1 && st.hasShiny && st.shiny.species == 12);
    assert(!pd_hunt_counter_sample(&c, PD_HUNT_ENCOUNTERS, &s).hasShiny);

    // RESETS: the first foe after a load is the try; the same one again is a repeat, not a try.
    pd_hunt_counter_restart(&c);
    s.inBattle = false;
    s.foeCount = 0;
    pd_hunt_counter_sample(&c, PD_HUNT_RESETS, &s);
    pd_hunt_counter_reset(&c);
    s.inBattle = s.wild = true;
    s.foeCount = 1;
    s.foes[0] = mon(150, 0xABCD, false, false);
    assert(pd_hunt_counter_sample(&c, PD_HUNT_RESETS, &s).add == 1);
    pd_hunt_counter_reset(&c);
    st = pd_hunt_counter_sample(&c, PD_HUNT_RESETS, &s);
    assert(st.add == 0 && st.repeat && !strcmp(st.repeatName, "MON150"));
    // A gift joining the party, long after any battle: a try too (and a shiny one is reported).
    pd_hunt_counter_restart(&c);
    s.inBattle = s.wild = false;
    s.foeCount = 0;
    s.partyCount = 1;
    pd_hunt_counter_sample(&c, PD_HUNT_RESETS, &s);
    pd_hunt_counter_reset(&c);
    pd_hunt_counter_sample(&c, PD_HUNT_RESETS, &s); // the party read again after the load
    s.party[1] = mon(152, 0x5555, true, false);
    s.partyCount = 2;
    st = pd_hunt_counter_sample(&c, PD_HUNT_RESETS, &s);
    assert(st.add == 1 && st.hasShiny && st.shiny.species == 152);

    // EGGS: an egg that hatches counts.
    pd_hunt_counter_restart(&c);
    s.partyCount = 2;
    s.party[1] = mon(0, 0x7777, false, true);
    assert(pd_hunt_counter_sample(&c, PD_HUNT_EGGS, &s).add == 0);
    s.party[1] = mon(175, 0x7777, false, false);
    assert(pd_hunt_counter_sample(&c, PD_HUNT_EGGS, &s).add == 1);
    assert(pd_hunt_counter_sample(&c, PD_HUNT_EGGS, &s).add == 0);

    assert(pd_hunt_reset_between(5000, 100) && !pd_hunt_reset_between(5000, 4950) && !pd_hunt_reset_between(0, 10) &&
           !pd_hunt_reset_between(5000, 0));
}

static void test_hunts(void) {
    pd_hunts_load(&hunts, NULL);
    assert(hunts.gameOdds == PD_HUNT_NORMAL_ODDS && !pd_hunts_active(&hunts));
    int64_t t = 1700000000000LL;
    pd_hunts_new(&hunts, PD_HUNT_ENCOUNTERS, 0, NULL, t);
    const struct pd_hunt* h = pd_hunts_active(&hunts);
    assert(h && h->step == 1 && hunts.dirty);
    hunts.dirty = false;
    struct pd_hunt_sample s = { .valid = true, .frame = 1000, .partyCount = 1 };
    s.party[0] = mon(1, 0x11, false, false);
    struct pd_hunt_found f;
    // Time counts between samples, capped over a pause; it alone marks the log for an occasional write.
    assert(!pd_hunts_sample(&hunts, &s, true, t, &f));
    assert(!pd_hunts_sample(&hunts, &s, true, t + 1000, &f) && h->playMillis == 1000 && !hunts.dirty && hunts.timeDirty);
    pd_hunts_sample(&hunts, &s, true, t + 60000, &f);
    assert(h->playMillis == 1000 + PD_HUNT_MAX_GAP_MS);
    t += 60000;
    // A shiny of another species with a target set: a phase, the hunt goes on; LOAD STATE held through its battle.
    struct pd_hunt edit = *h;
    edit.target = 12;
    pd_hunts_update(&hunts, &edit);
    h = pd_hunts_active(&hunts);
    s.inBattle = s.wild = true;
    s.foeCount = 1;
    s.foes[0] = mon(11, 0x40, true, false);
    assert(pd_hunts_sample(&hunts, &s, true, t, &f) && f.phase && f.count == 1);
    h = pd_hunts_active(&hunts);
    assert(h && h->phaseCount == 1 && h->count == 1);
    char msg[96];
    pd_hunt_found_text(&f, msg, sizeof msg);
    assert(!strcmp(msg, "SHINY MON11! A phase after 1: the hunt goes on"));
    assert(pd_hunts_load_held(&hunts, t + PD_HUNT_HOLD_MS + 5000)); // its battle goes on
    s.inBattle = s.wild = false;
    s.foeCount = 0;
    pd_hunts_sample(&hunts, &s, true, t + 1000, &f);
    assert(pd_hunts_load_held(&hunts, t + 2000) && !pd_hunts_load_held(&hunts, t + PD_HUNT_HOLD_MS + 1));
    // The target: found, the hunt ends.
    s.inBattle = s.wild = true;
    s.foeCount = 1;
    s.foes[0] = mon(12, 0x41, true, false);
    assert(pd_hunts_sample(&hunts, &s, true, t + 2000, &f) && !f.phase && f.count == 2);
    pd_hunt_found_text(&f, msg, sizeof msg);
    assert(!strcmp(msg, "SHINY MON12! Found after 2"));
    assert(!pd_hunts_active(&hunts) && hunts.log.hunts[0].status == PD_HUNT_FOUND && hunts.log.hunts[0].found.species == 12);
    // Without the game's shinies read, only time moves.
    pd_hunts_resume(&hunts, hunts.log.hunts[0].id);
    s.foes[0] = mon(13, 0x42, true, false);
    pd_hunts_state_loaded(&hunts);
    assert(!pd_hunts_sample(&hunts, &s, false, t + 3000, &f) && pd_hunts_active(&hunts)->count == 2);
    // + / - never below 0; hold, found by hand, delete.
    pd_hunts_add(&hunts, -10);
    assert(pd_hunts_active(&hunts)->count == 0);
    int64_t id = pd_hunts_active(&hunts)->id;
    pd_hunts_hold(&hunts, id);
    assert(!pd_hunts_active(&hunts));
    pd_hunts_resume(&hunts, id);
    pd_hunts_mark_found(&hunts, id, t + 5000);
    assert(!pd_hunts_active(&hunts) && hunts.log.hunts[0].hasFound);
    pd_hunts_delete(&hunts, id);
    assert(hunts.log.count == 0);
}

// ---- The tab ----

static uint32_t pixels[480 * 360];

static int hit_id(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return i;
    return -1;
}
static void tap(struct pd_ui* ui, int id) {
    int k = hit_id(ui, id);
    assert(k >= 0);
    struct pd_hit h = ui->hits[k];
    pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, true);
    pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, false);
}
static void shot(const struct pd_canvas* c, const char* name) {
    const char* dir = getenv("PD_HUNT_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    pd_png_write(path, c->w, c->h, c->px);
}

static void test_tab(int w, int h) {
    static uint8_t rom[0x1000000];
    struct pd_game g;
    const char* path = getenv("POCKET_TEST_EMERALD");
    FILE* f = path && *path ? fopen(path, "rb") : NULL;
    size_t len = 0x1000000;
    if (f) {
        len = fread(rom, 1, sizeof rom, f);
        fclose(f);
    } else {
        memcpy(rom + 0xAC, "BPEE", 4);
    }
    pd_game_detect(&g, rom, len);
    if (f) {
        g.rom = rom;
        g.romSize = len;
        pd_game_identify_quiet(&g);
    }
    assert(pd_hunts_supports(&g));
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .batteryPct = -1, .nowMs = 1700000000000LL, .hasState = true };
    struct pd_snapshot snap = { .valid = true, .partyCount = 1, .hour = -1 };
    snap.party[0].species = 280;
    snap.party[0].personality = 0x1234;
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);
    char tag[32];

    // Without a host's hunts there's no tab; with them it's under MORE, off the bar while no hunt goes.
    ui.tab = PD_TAB_PARTY;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_TAB + PD_TAB_HUNT) < 0);
    pd_hunts_load(&hunts, NULL);
    ui.hunts = &hunts;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_TAB + PD_TAB_HUNT) < 0);
    ui.tab = PD_TAB_HUNT;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    snprintf(tag, sizeof tag, "hunt-none-%dx%d", w, h);
    shot(&c, tag);
    tap(&ui, HIT_HUNT_START);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_HUNT_PICK);
    snprintf(tag, sizeof tag, "hunt-start-%dx%d", w, h);
    shot(&c, tag);
    tap(&ui, HIT_OPTION + PD_HUNT_RESETS);
    assert(ui.overlay == PD_OVERLAY_NONE && pd_hunts_active(&hunts) && pd_hunts_active(&hunts)->method == PD_HUNT_RESETS);
    assert(pd_hunts_active(&hunts)->id == host.nowMs);

    // The counter: + adds the step. A full bar stays as the player picked it (HUNT only fills a gap), so it waits under MORE.
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_HUNT_LOAD) >= 0 && hit_id(&ui, HIT_HUNT_RESTART) >= 0);
    tap(&ui, HIT_HUNT_PLUS);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(pd_hunts_active(&hunts)->count == 1 && ui.tab == PD_TAB_HUNT);
    tap(&ui, HIT_HUNT_LOAD);
    assert(pd_ui_take_action(&ui) == PD_ACTION_LOAD_STATE);
    // TARGET: the party's Pokemon is one of the choices.
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_HUNT_TARGET);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_HUNT_PICK && hit_id(&ui, HIT_OPTION + 1) >= 0);
    tap(&ui, HIT_OPTION + 1);
    assert(pd_hunts_active(&hunts)->target == 280);
    struct pd_hunt more = *pd_hunts_active(&hunts);
    more.count = 4321;
    more.playMillis = 2 * 3600000LL + 5 * 60000;
    more.phaseCount = 1;
    more.phases[0] = (struct pd_hunt_shiny){ .species = 288, .count = 1200 };
    snprintf(more.phases[0].name, sizeof more.phases[0].name, "ZIGZAGOON");
    pd_hunts_update(&hunts, &more);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    snprintf(tag, sizeof tag, "hunt-dashboard-%dx%d", w, h);
    shot(&c, tag);
    assert(hit_id(&ui, HIT_HUNT_PHASES) >= 0 || h < 300);

    // OPTIONS: STEP's pick, then BACK.
    tap(&ui, HIT_HUNT_OPTIONS);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    snprintf(tag, sizeof tag, "hunt-options-%dx%d", w, h);
    shot(&c, tag);
    // TARGET, METHOD, ODDS, COUNT, STEP: scrolled to till STEP's row shows.
    for (int k = 0; k < 20 && hit_id(&ui, HIT_HUNT_ROW + 4) < 0; k++) {
        ui.huntScroll += 16;
        pd_ui_draw(&ui, &c, &g, &snap, &host);
    }
    tap(&ui, HIT_HUNT_ROW + 4);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_HUNT_PICK);
    tap(&ui, HIT_OPTION + 4);
    assert(pd_hunts_active(&hunts)->step == 5);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_HUNT_BACK);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_HUNT_MINUS);
    assert(pd_hunts_active(&hunts)->count == 4316);

    // FOUND IT, asked first: the hunt ends and shows among the earlier ones.
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_HUNT_FOUND);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_HUNT_CONFIRM);
    tap(&ui, HIT_YES);
    assert(!pd_hunts_active(&hunts) && hunts.log.hunts[0].status == PD_HUNT_FOUND);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    snprintf(tag, sizeof tag, "hunt-earlier-%dx%d", w, h);
    shot(&c, tag);
    tap(&ui, HIT_HUNT_ROW);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_OPTION + 0); // CONTINUE THIS HUNT
    assert(pd_hunts_active(&hunts) && pd_hunts_active(&hunts)->count == 4316);
    // NEW on the MORE tile and the HUD page's SHINY HUNT row.
    host.newTags = 1u << PD_NEW_SHINY_HUNT;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_MORE);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_MORE);
    snprintf(tag, sizeof tag, "hunt-more-%dx%d", w, h);
    shot(&c, tag);
    ui.overlay = PD_OVERLAY_HUD;
    ui.tab = PD_TAB_SETTINGS;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    snprintf(tag, sizeof tag, "hunt-hud-page-%dx%d", w, h);
    shot(&c, tag);
    ui.overlay = PD_OVERLAY_NONE;
    ui.hunts = NULL;
}

// The HUD's SHINY HUNT count: beside REPEL STEPS in every layout, a target to tap, hidden with its part.
static void test_hud(void) {
    static uint8_t rom[0x1000000];
    static uint32_t px[480 * 320];
    struct pd_game g;
    const char* path = getenv("POCKET_TEST_EMERALD");
    FILE* f = path && *path ? fopen(path, "rb") : NULL;
    size_t len = 0x1000000;
    if (f) {
        len = fread(rom, 1, sizeof rom, f);
        fclose(f);
    } else {
        memcpy(rom + 0xAC, "BPEE", 4);
    }
    pd_game_detect(&g, rom, len);
    if (f) {
        g.rom = rom;
        g.romSize = len;
        pd_game_identify_quiet(&g);
    }
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_snapshot snap = { .valid = true, .partyCount = 2, .hour = -1 };
    snap.party[0].species = 280;
    snap.party[0].level = 12;
    snap.party[0].hp = snap.party[0].maxHp = 30;
    snap.party[1].species = 288;
    snap.party[1].level = 5;
    snap.party[1].hp = snap.party[1].maxHp = 18;
    struct hud_state h = { .wild = 3, .focus = -1, .repel = 80, .repelFull = 100, .hunting = true, .huntSpecies = 280,
                           .huntCount = 4321, .huntPct = 40 };
    struct pd_canvas c;
    pd_canvas_init(&c, 480, 320, px);
    struct hud_hits hits;
    static const char* const NAMES[PD_HUD_LAYOUTS] = { "corners", "corners2", "rails", "dock" };
    for (int layout = 0; layout < PD_HUD_LAYOUTS; layout++) {
        st.hudLayout = layout;
        assert(hud_draw(&c, &g, &snap, &h, &st, &hits));
        bool found = false;
        for (int i = 0; i < hits.n; i++) found |= hits.at[i].id == HUD_HUNT;
        assert(found);
        const char* dir = getenv("PD_HUNT_SHOTS");
        if (dir && *dir) {
            for (int i = 0; i < 480 * 320; i++)
                if (px[i] == QUICK_CLEAR) px[i] = 0x4878A8;
                else px[i] &= 0xFFFFFF;
            char out[512];
            snprintf(out, sizeof out, "%s/hud-%s.png", dir, NAMES[layout]);
            pd_png_write(out, 480, 320, px);
        }
    }
    // No hunt, or the part hidden: no count.
    uint32_t key = hud_key(&g, &snap, &h, &st);
    h.huntCount++;
    assert(hud_key(&g, &snap, &h, &st) != key);
    st.hudLayout = PD_HUD_CORNERS;
    st.hudHidden |= 1 << PD_HUD_HUNT;
    hud_draw(&c, &g, &snap, &h, &st, &hits);
    for (int i = 0; i < hits.n; i++) assert(hits.at[i].id != HUD_HUNT);
    st.hudHidden = 0;
    h.hunting = false;
    hud_draw(&c, &g, &snap, &h, &st, &hits);
    for (int i = 0; i < hits.n; i++) assert(hits.at[i].id != HUD_HUNT);
}

int main(void) {
    test_text();
    test_odds();
    test_log();
    test_counter();
    test_hunts();
    test_tab(320, 240);
    test_tab(480, 360);
    test_hud();
    puts("shiny hunt: ok");
    return 0;
}

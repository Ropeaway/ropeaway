// SPDX-License-Identifier: GPL-3.0-or-later
// The QUICK MENU as a wheel (quick_menu.h): the left stick's angle to a tile on the RING for 4, 8 and 12 tiles, its dead
// zone, OPEN's HOLD (open, aim, let go runs; let go centred closes; a list tile stays open) beside PRESS, which tiles
// show for ACTIONS and the game, and SETTINGS > QUICK MENU's OPEN and ACTIONS rows. PD_QUICK_SHOTS=<dir> writes the ring
// and the ACTIONS page as PNGs to look at.
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "quick_menu.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static uint32_t pixels[640 * 480];
static struct pd_game game; // Emerald, from a stand-in cart header

// over: the overlay (alpha) over a plain green, as over a game; else the companion as drawn (opaque, no alpha).
static void shot(const struct pd_canvas* c, const char* name, bool over) {
    const char* dir = getenv("PD_QUICK_SHOTS");
    if (!dir || !*dir) return;
    static uint32_t out[640 * 480];
    for (int i = 0; i < c->w * c->h; i++) {
        if (!over) {
            out[i] = c->px[i] | 0xFF000000u;
            continue;
        }
        uint32_t p = c->px[i], a = p >> 24, under = 0x6CA858, o = 0;
        for (int sh = 0; sh <= 16; sh += 8) o |= ((((p >> sh) & 0xFF) * a + ((under >> sh) & 0xFF) * (255 - a)) / 255) << sh;
        out[i] = o | 0xFF000000u;
    }
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    pd_png_write(path, c->w, c->h, out);
}

// The stick pushed [r] of the way out at [turn] (0..1 from straight up, clockwise).
static int aim_at(int n, double turn, float r, int w, int h) {
    return quick_aim(n, (float) (r * sin(2 * M_PI * turn)), (float) (-r * cos(2 * M_PI * turn)), w, h);
}

static void test_aim(void) {
    quick_set_grid(false);
    // On the host's canvas (an oval: wider than tall) and a squarer one: pointing where tile i's turn would be on a
    // circle picks tile i, for 4, 8 and 12 tiles.
    const int sizes[][2] = {{512, 384}, {300, 300}, {426, 240}};
    const int counts[] = {4, 8, 12};
    for (int s = 0; s < 3; s++)
        for (int k = 0; k < 3; k++) {
            int n = counts[k];
            for (int i = 0; i < n; i++) {
                int got = aim_at(n, (double) i / n, 0.9f, sizes[s][0], sizes[s][1]);
                if (got != i) fprintf(stderr, "%dx%d, %d tiles: tile %d aimed %d\n", sizes[s][0], sizes[s][1], n, i, got);
                assert(got == i);
            }
            // Where the ring really put each tile (an oval spaces them unevenly): the stick that way picks it, and so
            // does a little either side of it, a third of the way to its neighbours.
            int w = sizes[s][0], h = sizes[s][1];
            struct pd_canvas c;
            pd_canvas_init(&c, w, h, pixels);
            struct quick_item items[12];
            for (int i = 0; i < n; i++) items[i] = (struct quick_item){.action = (enum quick_action) (i % QUICK_COUNT)};
            assert(quick_draw(&c, &game, items, n, 0));
            double turn[12];
            for (int i = 0; i < n; i++) {
                long sx = 0, sy = 0, count = 0;
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x++)
                        if (quick_hit(x, y) == i) sx += x, sy += y, count++;
                assert(count > 0);
                double dx = (double) sx / count - w / 2.0, dy = (double) sy / count - h / 2.0;
                turn[i] = atan2(dx, -dy) / (2 * M_PI);
                if (turn[i] < 0) turn[i] += 1;
            }
            for (int i = 0; i < n; i++) {
                double next = turn[(i + 1) % n] - turn[i], prev = turn[i] - turn[(i + n - 1) % n];
                if (next < 0) next += 1;
                if (prev < 0) prev += 1;
                assert(aim_at(n, turn[i], 0.8f, w, h) == i);
                assert(aim_at(n, turn[i] + next / 3, 1.0f, w, h) == i);
                assert(aim_at(n, turn[i] - prev / 3 + 1, 1.0f, w, h) == i);
            }
        }
    // Every action on (17 tiles): the ring opens out so no two tiles overlap, on the host's usual canvas.
    for (int n = 4; n <= 17; n++) {
        struct pd_canvas c;
        pd_canvas_init(&c, 512, 384, pixels);
        struct quick_item items[17];
        for (int i = 0; i < n; i++) items[i] = (struct quick_item){.action = (enum quick_action) (i % QUICK_COUNT)};
        assert(quick_draw(&c, &game, items, n, 0));
        int seen[17] = {0};
        for (int y = 0; y < 384; y++)
            for (int x = 0; x < 512; x++) {
                int k = quick_hit(x, y);
                if (k >= 0) seen[k]++;
            }
        for (int i = 0; i < n; i++) {
            if (seen[i] != 74 * 42) fprintf(stderr, "%d tiles: tile %d shows %d pixels\n", n, i, seen[i]);
            assert(seen[i] == 74 * 42); // its whole tile: nothing on top of it
        }
    }
    // The four ways on four tiles: up, right, down, left.
    assert(quick_aim(4, 0, -1, 512, 384) == 0 && quick_aim(4, 1, 0, 512, 384) == 1);
    assert(quick_aim(4, 0, 1, 512, 384) == 2 && quick_aim(4, -1, 0, 512, 384) == 3);
    // Eight: the diagonals are the odd ones.
    assert(quick_aim(8, 0.7f, -0.7f, 512, 384) == 1 && quick_aim(8, 0.7f, 0.7f, 512, 384) == 3);
    assert(quick_aim(8, -0.7f, 0.7f, 512, 384) == 5 && quick_aim(8, -0.7f, -0.7f, 512, 384) == 7);

    // The dead zone: half the stick's throw, as the app's.
    assert(quick_aim(4, 0, 0, 512, 384) == -1);
    assert(quick_aim(4, 0.3f, 0.3f, 512, 384) == -1);  // 0.42 out
    assert(quick_aim(4, 0, 0.49f, 512, 384) == -1);
    assert(quick_aim(4, 0, 0.51f, 512, 384) == 2);
    assert(quick_aim(4, -0.36f, -0.36f, 512, 384) == 3 || quick_aim(4, -0.36f, -0.36f, 512, 384) == 0); // 0.51 out
    assert(quick_aim(0, 1, 0, 512, 384) == -1); // no tiles
}

static void test_hold(void) {
    const int n = 4, w = 512, h = 384;
    quick_set_grid(false);
    struct quick_wheel q = {0};

    // HOLD: the press opens it; let go without aiming closes it, nothing run.
    assert(quick_wheel_button(&q, true, true, false) == QUICK_DO_OPEN && q.open && q.held);
    assert(quick_wheel_button(&q, true, false, false) == QUICK_DO_CLOSE && !q.open);

    // Open, aim right, let go: tile 1 runs and the menu goes.
    assert(quick_wheel_button(&q, true, true, false) == QUICK_DO_OPEN);
    assert(quick_wheel_stick(&q, 0.9f, 0, n, w, h) && q.sel == 1 && q.aimed);
    assert(!quick_wheel_stick(&q, 0.95f, 0.05f, n, w, h) && q.sel == 1); // still that way: no change, no tick
    assert(quick_wheel_button(&q, true, false, false) == QUICK_DO_RUN && q.sel == 1 && !q.open);

    // Aimed, then the stick back in the middle before letting go: closes, nothing run.
    quick_wheel_button(&q, true, true, false);
    quick_wheel_stick(&q, 0, 0.9f, n, w, h);
    assert(q.sel == 2 && q.aimed);
    quick_wheel_stick(&q, 0.1f, 0.1f, n, w, h);
    assert(!q.aimed && q.sel == 2);
    assert(quick_wheel_button(&q, true, false, false) == QUICK_DO_CLOSE && !q.open);

    // The D-pad still steps, and a step counts as aiming; while the stick aims, its own arrows don't step.
    quick_wheel_button(&q, true, true, false);
    q.sel = 0;
    assert(quick_wheel_step(&q, n, 1, 0, w, h) && q.sel == 1 && q.aimed);
    quick_wheel_stick(&q, -0.9f, 0, n, w, h);
    assert(q.sel == 3 && q.stickOut);
    assert(!quick_wheel_step(&q, n, -1, 0, w, h) && q.sel == 3);
    quick_wheel_stick(&q, 0, 0, n, w, h);
    assert(quick_wheel_step(&q, n, 0, -1, w, h) && q.aimed);
    assert(quick_wheel_button(&q, true, false, false) == QUICK_DO_RUN && !q.open);

    // A tile that opens a list (FLY's places, the spray's kinds): letting go leaves the menu up on its list, and
    // letting go again (or a stray release) doesn't close it; the button pressed again does.
    quick_wheel_button(&q, true, true, false);
    quick_wheel_stick(&q, 0, -0.9f, n, w, h);
    assert(quick_wheel_button(&q, true, false, true) == QUICK_DO_RUN && q.open && q.listing && q.sel == 0);
    assert(quick_wheel_button(&q, true, false, true) == QUICK_DO_NOTHING && q.open);
    assert(!quick_wheel_stick(&q, 0.9f, 0, n, w, h) && q.sel == 0); // the list has the stick, not the ring
    assert(quick_wheel_button(&q, true, true, false) == QUICK_DO_CLOSE && !q.open && !q.listing);
    quick_wheel_button(&q, true, false, false);

    // Opened some other way (a tip's TRY IT): letting go of a button that wasn't held does nothing.
    q = (struct quick_wheel){.open = true};
    assert(quick_wheel_button(&q, true, false, false) == QUICK_DO_NOTHING && q.open);

    // PRESS: a press opens it, letting go does nothing, the next press closes it.
    q = (struct quick_wheel){0};
    assert(quick_wheel_button(&q, false, true, false) == QUICK_DO_OPEN && q.open && !q.held);
    quick_wheel_stick(&q, 0.9f, 0, n, w, h);
    assert(quick_wheel_button(&q, false, false, false) == QUICK_DO_NOTHING && q.open && q.sel == 1);
    assert(quick_wheel_button(&q, false, true, false) == QUICK_DO_CLOSE && !q.open);

    // GRID: the stick doesn't aim (its arrows step, as the D-pad's).
    quick_set_grid(true);
    quick_wheel_button(&q, false, true, false);
    q.sel = 0;
    assert(!quick_wheel_stick(&q, 0.9f, 0.9f, n, w, h) && !q.stickOut && q.sel == 0);
    assert(quick_wheel_step(&q, n, 1, 0, w, h) && q.sel == 1);
    quick_set_grid(false);
}

static void test_pick(void) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    // The ones there were before ACTIONS, REWIND, MUTE, FLASH and ROD start on; the rest start off.
    for (int a = 0; a < QUICK_COUNT; a++) {
        bool on = a <= QUICK_HUD || a == QUICK_REWIND || a == QUICK_MUTE || a == QUICK_FLASH || a == QUICK_ROD || a == QUICK_HEAL;
        assert(quick_action_shown(st.quickHidden, (enum quick_action) a) == on);
    }
    assert(!st.quickHold);

    struct quick_item all[QUICK_COUNT], out[QUICK_COUNT];
    bool has[QUICK_COUNT];
    for (int a = 0; a < QUICK_COUNT; a++) {
        all[a] = (struct quick_item){.action = (enum quick_action) a};
        has[a] = a != QUICK_HUD; // the desktop's GBA loop offers every one but the libretro core's HUD
    }
    // A Game Boy Advance game with every field action: the old ones in their order, FLASH after FLY and ROD after
    // BIKE (the app's order), REWIND between LOAD STATE and FF, MUTE after FF.
    int n = quick_pick(all, has, st.quickHidden, out);
    const enum quick_action want[] = {QUICK_PC, QUICK_HEAL, QUICK_FLY, QUICK_FLASH, QUICK_REPEL, QUICK_BIKE, QUICK_ROD, QUICK_WILD, QUICK_SAVE_STATE,
                                      QUICK_LOAD_STATE, QUICK_REWIND, QUICK_FF, QUICK_MUTE, QUICK_COMPANION};
    assert(n == (int) (sizeof want / sizeof want[0]));
    for (int i = 0; i < n; i++) assert(out[i].action == want[i]);

    // Every one on, in a game with no PC, FLY, FLASH, spray, bike or rod (a Game Boy game the field reads don't know)
    // nor a GUIDE.
    has[QUICK_PC] = has[QUICK_HEAL] = has[QUICK_FLY] = has[QUICK_FLASH] = has[QUICK_REPEL] = has[QUICK_BIKE] = has[QUICK_ROD] = false;
    has[QUICK_GUIDE] = false;
    n = quick_pick(all, has, 0, out);
    const enum quick_action every[] = {QUICK_WILD, QUICK_SAVE_STATE, QUICK_LOAD_STATE, QUICK_REWIND, QUICK_FF, QUICK_SLOW,
                                       QUICK_MUTE, QUICK_SCREENSHOT, QUICK_COMPANION, QUICK_PARTY, QUICK_BAG, QUICK_MAP};
    assert(n == (int) (sizeof every / sizeof every[0]));
    for (int i = 0; i < n; i++) assert(out[i].action == every[i]);

    // All off: none (quick_draw says where to turn some on).
    assert(quick_pick(all, has, (1 << QUICK_COUNT) - 1, out) == 0);
    struct pd_canvas c;
    pd_canvas_init(&c, 512, 384, pixels);
    assert(quick_draw(&c, &game, out, 0, 0));
    assert(c.px[(384 / 2) * 512 + 256] != QUICK_CLEAR && c.px[0] == QUICK_CLEAR);
}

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

static void test_settings(int w, int h) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = {.batteryPct = -1, .fullSettings = true, .androidMenus = true, .hasQuickMenu = true,
                                .hasQuickWheel = true, .quickOffered = ((1u << QUICK_COUNT) - 1) & ~(1u << QUICK_HUD),
                                .newTags = 1ull << PD_NEW_QUICK_WHEEL};
    static struct pd_snapshot s;
    memset(&s, 0, sizeof s);
    s.valid = true;
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);
    char tag[48];

    // SETTINGS > CONTROLS > QUICK MENU opens its page: STYLE, OPEN and ACTIONS.
    ui.tab = PD_TAB_SETTINGS;
    pd_ui_draw(&ui, &c, &game, &s, &host);
    for (int i = 0; i < 80 && hit_id(&ui, HIT_SETTING + SETTING_PAGE_QUICK) < 0; i++) {
        ui.settingsScroll += 40;
        pd_ui_draw(&ui, &c, &game, &s, &host);
    }
    tap(&ui, HIT_SETTING + SETTING_PAGE_QUICK);
    pd_ui_draw(&ui, &c, &game, &s, &host);
    assert(hit_id(&ui, HIT_SETTING + SETTING_QUICK_MENU) >= 0 && hit_id(&ui, HIT_SETTING + SETTING_QUICK_OPEN) >= 0 &&
           hit_id(&ui, HIT_SETTING + SETTING_PAGE_QUICK_ACTIONS) >= 0);
    // OPEN flips PRESS / HOLD.
    tap(&ui, HIT_SETTING + SETTING_QUICK_OPEN);
    assert(st.quickHold && ui.action == PD_ACTION_SETTINGS_CHANGED);
    ui.action = PD_ACTION_NONE;
    pd_ui_draw(&ui, &c, &game, &s, &host);
    snprintf(tag, sizeof tag, "quick-page-%dx%d", w, h);
    shot(&c, tag, false);

    // ACTIONS: a row for each tile the host has (no HUD here), ON / OFF.
    tap(&ui, HIT_SETTING + SETTING_PAGE_QUICK_ACTIONS);
    pd_ui_draw(&ui, &c, &game, &s, &host);
    pd_ui_draw(&ui, &c, &game, &s, &host); // the scroll bar's column, from the first frame's height
    assert(hit_id(&ui, HIT_SETTING + SETTING_QUICK_ACTION + QUICK_PC) >= 0);
    assert(hit_id(&ui, HIT_SETTING + SETTING_QUICK_ACTION + QUICK_HUD) < 0);
    snprintf(tag, sizeof tag, "quick-actions-%dx%d", w, h);
    shot(&c, tag, false);
    for (int i = 0; i < 40 && hit_id(&ui, HIT_SETTING + SETTING_QUICK_ACTION + QUICK_GUIDE) < 0; i++) {
        ui.settingsScroll += 40;
        pd_ui_draw(&ui, &c, &game, &s, &host);
    }
    tap(&ui, HIT_SETTING + SETTING_QUICK_ACTION + QUICK_GUIDE);
    assert(quick_action_shown(st.quickHidden, QUICK_GUIDE));
    pd_ui_draw(&ui, &c, &game, &s, &host);
    // SLOW sits above GUIDE (FLASH and ROD came in above both): back up until its row is on the page.
    for (int i = 0; i < 40 && hit_id(&ui, HIT_SETTING + SETTING_QUICK_ACTION + QUICK_SLOW) < 0; i++) {
        ui.settingsScroll = ui.settingsScroll > 40 ? ui.settingsScroll - 40 : 0;
        pd_ui_draw(&ui, &c, &game, &s, &host);
    }
    tap(&ui, HIT_SETTING + SETTING_QUICK_ACTION + QUICK_SLOW);
    assert(quick_action_shown(st.quickHidden, QUICK_SLOW));
    pd_ui_draw(&ui, &c, &game, &s, &host);
    tap(&ui, HIT_SETTING + SETTING_QUICK_ACTION + QUICK_SLOW);
    assert(!quick_action_shown(st.quickHidden, QUICK_SLOW));
    // BACK: to QUICK MENU's page, then to SETTINGS.
    assert(pd_ui_back(&ui) && ui.settingsPage == PAGE_QUICK);
    assert(pd_ui_back(&ui) && ui.settingsPage == PAGE_HOME);

    // Kept in settings.ini.
    const char* path = "test_quick_menu_settings.ini";
    assert(pd_settings_save(&st, path));
    struct pd_settings back;
    assert(pd_settings_load(&back, path));
    remove(path);
    assert(back.quickHold && back.quickHidden == st.quickHidden);

    // Without hasQuickWheel (the libretro core): STYLE only.
    host.hasQuickWheel = false;
    ui.settingsPage = PAGE_QUICK;
    pd_ui_draw(&ui, &c, &game, &s, &host);
    assert(hit_id(&ui, HIT_SETTING + SETTING_QUICK_MENU) >= 0 && hit_id(&ui, HIT_SETTING + SETTING_QUICK_OPEN) < 0);
}

// The tab bar's MUTE chip: a tap asks the host to flip MUTE GAME; its icon follows settings.gameMuted. And SETTINGS'
// SOUND rows (hasSound).
static void test_mute_chip(int w, int h) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = {.batteryPct = -1, .fullSettings = true, .androidMenus = true, .hasFfChip = true,
                                .hasMuteChip = true, .hasSound = true};
    static struct pd_snapshot s;
    memset(&s, 0, sizeof s);
    s.valid = true;
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);
    ui.tab = PD_TAB_PARTY;
    pd_ui_draw(&ui, &c, &game, &s, &host);
    int k = hit_id(&ui, HIT_MUTE), ff = hit_id(&ui, HIT_FF), gear = hit_id(&ui, HIT_TAB + PD_TAB_SETTINGS);
    assert(k >= 0 && ff >= 0 && gear >= 0);
    // Between FF and the gear, on the bar's row.
    assert(ui.hits[ff].x < ui.hits[k].x && ui.hits[k].x < ui.hits[gear].x && ui.hits[k].y == ui.hits[gear].y);
    ui.action = PD_ACTION_NONE;
    tap(&ui, HIT_MUTE);
    assert(ui.action == PD_ACTION_TOGGLE_MUTE);
    char tag[48];
    snprintf(tag, sizeof tag, "mute-chip-on-%dx%d", w, h);
    shot(&c, tag, false);
    st.gameMuted = true;
    pd_canvas_init(&c, w, h, pixels);
    pd_ui_draw(&ui, &c, &game, &s, &host);
    snprintf(tag, sizeof tag, "mute-chip-muted-%dx%d", w, h);
    shot(&c, tag, false);

    // SETTINGS: SOUND's GAME VOLUME and MUTE GAME; a tap on MUTE GAME flips it.
    ui.tab = PD_TAB_SETTINGS;
    ui.settingsPage = 0;
    pd_ui_draw(&ui, &c, &game, &s, &host);
    for (int i = 0; i < 80 && hit_id(&ui, HIT_SETTING + SETTING_MUTE) < 0; i++) {
        ui.settingsScroll += 40;
        pd_ui_draw(&ui, &c, &game, &s, &host);
    }
    assert(hit_id(&ui, HIT_SETTING + SETTING_VOLUME) >= 0);
    tap(&ui, HIT_SETTING + SETTING_MUTE);
    assert(!st.gameMuted && ui.action == PD_ACTION_SETTINGS_CHANGED);

    // A host without it (the 3DS): no chip.
    host.hasMuteChip = false;
    ui.tab = PD_TAB_PARTY;
    pd_ui_draw(&ui, &c, &game, &s, &host);
    assert(hit_id(&ui, HIT_MUTE) < 0);
}

// The ring with the new tiles, one aimed and SLOW lit, for a look.
static void test_ring_shot(int w, int h) {
    struct quick_item items[] = {
        {.action = QUICK_PC},       {.action = QUICK_SAVE_STATE}, {.action = QUICK_LOAD_STATE},
        {.action = QUICK_REWIND},   {.action = QUICK_FF},         {.action = QUICK_SLOW, .lit = true},
        {.action = QUICK_MUTE, .lit = true}, {.action = QUICK_SCREENSHOT}, {.action = QUICK_COMPANION}, {.action = QUICK_PARTY},
        {.action = QUICK_BAG},      {.action = QUICK_MAP},        {.action = QUICK_GUIDE},
    };
    int n = (int) (sizeof items / sizeof items[0]);
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);
    quick_set_grid(false);
    int sel = quick_aim(n, 0.6f, 0.6f, w, h);
    assert(sel >= 0);
    assert(quick_draw(&c, &game, items, n, sel));
    assert(quick_hit(w / 2, h / 2) < 0);
    quick_finish(&c);
    char tag[48];
    snprintf(tag, sizeof tag, "quick-ring-%dx%d", w, h);
    shot(&c, tag, true);
    items[3].why = "REWIND is off";
    pd_canvas_init(&c, w, h, pixels);
    assert(quick_draw(&c, &game, items, n, 3));
    quick_finish(&c);
    snprintf(tag, sizeof tag, "quick-rewind-off-%dx%d", w, h);
    shot(&c, tag, true);
}

int main(void) {
    static uint8_t rom[0x1000000];
    memcpy(rom + 0xAC, "BPEE", 4);
    pd_game_detect(&game, rom, sizeof rom);
    test_aim();
    test_hold();
    test_pick();
    test_settings(400, 240);
    test_settings(512, 384);
    test_mute_chip(400, 240);
    test_mute_chip(512, 384);
    test_ring_shot(512, 384);
    test_ring_shot(426, 240);
    puts("quick menu ok");
    return 0;
}

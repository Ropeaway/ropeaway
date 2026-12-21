// SPDX-License-Identifier: GPL-3.0-or-later
// MENU ON THE SIDE (pk_wide.c's pk_wide_side_menu): its SETTINGS row (only with EXPAND, only where the host offers it,
// flipped by a tap, NEW while new) and the setting kept in settings.ini, on by default.
#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_snapshot.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t pixels[480 * 360];

static int hit_id(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return i;
    return -1;
}

// The row's hit after scrolling SETTINGS down to it (-1: not there).
static int find_row(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                    const struct pd_host_info* host) {
    ui->settingsScroll = 0;
    pd_ui_draw(ui, c, g, s, host);
    for (int i = 0; i < 60 && hit_id(ui, HIT_SETTING + SETTING_SIDE_MENU) < 0; i++) {
        ui->settingsScroll += 40;
        pd_ui_draw(ui, c, g, s, host);
    }
    return hit_id(ui, HIT_SETTING + SETTING_SIDE_MENU);
}

int main(void) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.sideMenu);   // on by default

    uint8_t h[0xC0] = {0};
    memcpy(h + 0xAC, "BPEE", 4);
    struct pd_game g;
    pd_game_detect(&g, h, 0x1000000);
    static struct pd_ui ui;
    pd_ui_init(&ui, &st);
    static struct pd_snapshot s;
    s.valid = true;
    s.partyCount = 1;
    s.party[0] = (struct pd_mon) {.species = 1, .level = 7};
    struct pd_canvas c;
    pd_canvas_init(&c, 480, 360, pixels);
    ui.tab = PD_TAB_SETTINGS;

    // Full settings and the short list both: shown with EXPAND on a host that has it, flipped by a tap.
    for (int full = 0; full < 2; full++) {
        struct pd_host_info host = {.hasExpand = true, .expandGame = true, .hasSideMenu = true, .batteryPct = -1,
                                    .fullSettings = full, .androidMenus = full,
                                    .newWide = 1ull << (PD_NEW_SIDE_MENU - PD_NEW_FIRST_WIDE)};
        st.aspect = PD_ASPECT_ZOOM_OUT;
        st.sideMenu = true;
        int k = find_row(&ui, &c, &g, &s, &host);
        assert(k >= 0);
        struct pd_hit hit = ui.hits[k];
        pd_ui_touch(&ui, hit.x + 1, hit.y + 1, true);
        pd_ui_touch(&ui, hit.x + 1, hit.y + 1, false);
        assert(!st.sideMenu);
        // ORIGINAL, or a host (a Game Boy game) without it: no row.
        st.aspect = PD_ASPECT_ORIGINAL;
        assert(find_row(&ui, &c, &g, &s, &host) < 0);
        st.aspect = PD_ASPECT_ZOOM_OUT;
        host.hasSideMenu = false;
        assert(find_row(&ui, &c, &g, &s, &host) < 0);
    }

    // Kept in settings.ini.
    const char* path = "side_menu_test.ini";
    st.sideMenu = false;
    assert(pd_settings_save(&st, path));
    struct pd_settings back;
    pd_settings_defaults(&back);
    pd_settings_load(&back, path);
    assert(!back.sideMenu);
    st.sideMenu = true;
    assert(pd_settings_save(&st, path));
    pd_settings_load(&back, path);
    assert(back.sideMenu);
    remove(path);
    printf("side menu: ok\n");
    return 0;
}

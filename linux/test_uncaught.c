// SPDX-License-Identifier: GPL-3.0-or-later
// UNCAUGHT ALERT (pd_uncaught.c, the app's UncaughtAlert.kt): which games get it, when a wild battle is judged, what it
// says, SETTINGS' row, and the setting kept in settings.ini. PD_UNCAUGHT_SHOTS=<dir> writes the row as a PNG to look at.
#include "../3ds/desktop/pd_png.h"
#include "pd_dex.h"
#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_snapshot.h"
#include "pd_uncaught.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void header(uint8_t* h, const char* code) {
    memset(h, 0, 0xC0);
    memcpy(h + 0xAC, code, 4);
}

static void caught(struct pd_snapshot* s, int national) {
    s->dexCaught[(national - 1) / 8] |= (uint8_t) (1u << ((national - 1) % 8));
}

static void foe(struct pd_snapshot* s, int pos, int species) {
    s->battlers[pos].species = species;
    s->battlers[pos].level = 5;
    s->battlers[pos].hp = s->battlers[pos].maxHp = 20;
}

// One sample of [s] fed in; the line said, or "" for none.
static const char* feed(struct pd_uncaught* u, const struct pd_game* g, const struct pd_snapshot* s) {
    static char text[96];
    struct pd_uncaught_sample sample;
    pd_uncaught_sample_of(&sample, g, s);
    if (!pd_uncaught_feed(u, &sample, text, sizeof text)) text[0] = 0;
    return text;
}

static uint32_t pixels[480 * 360];

static int hit_id(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return i;
    return -1;
}

// SETTINGS > GAMEPLAY's row: N/A where the game isn't read, else ON / OFF, flipped by a tap, NEW while new.
static void test_row(const struct pd_game* g) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    static struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = {.hasUncaughtAlert = true, .uncaughtAlertFits = true, .batteryPct = -1, .fullSettings = true, .androidMenus = true,
                                .newWide = 1ull << (PD_NEW_UNCAUGHT_ALERT - PD_NEW_FIRST_WIDE)};
    static struct pd_snapshot s;
    s.valid = s.dexOk = true;
    s.partyCount = 1;
    s.party[0] = (struct pd_mon) {.species = 1, .level = 7};
    struct pd_canvas c;
    pd_canvas_init(&c, 480, 360, pixels);
    ui.tab = PD_TAB_SETTINGS;
    pd_ui_draw(&ui, &c, g, &s, &host);
    for (int i = 0; i < 60 && hit_id(&ui, HIT_SETTING + SETTING_UNCAUGHT_ALERT) < 0; i++) {
        ui.settingsScroll += 40;
        pd_ui_draw(&ui, &c, g, &s, &host);
    }
    int k = hit_id(&ui, HIT_SETTING + SETTING_UNCAUGHT_ALERT);
    assert(k >= 0);
    const char* dir = getenv("PD_UNCAUGHT_SHOTS");
    if (dir && *dir) {
        char path[1024];
        snprintf(path, sizeof path, "%s/uncaught-settings.png", dir);
        pd_png_write(path, c.w, c.h, c.px);
    }
    struct pd_hit h = ui.hits[k];
    pd_ui_touch(&ui, h.x + 1, h.y + 1, true);
    pd_ui_touch(&ui, h.x + 1, h.y + 1, false);
    assert(st.uncaughtAlert);
    // Not read here: the row is N/A, nothing to tap.
    host.uncaughtAlertFits = false;
    pd_ui_draw(&ui, &c, g, &s, &host);
    assert(hit_id(&ui, HIT_SETTING + SETTING_UNCAUGHT_ALERT) < 0);
}

int main(void) {
    uint8_t h[0xC0];
    struct pd_game g;
    header(h, "BPEE");
    pd_game_detect(&g, h, 0x1000000);
    assert(g.cfg && pd_uncaught_supports(&g));
    assert(!pd_uncaught_supports(NULL));

    struct pd_uncaught u;
    pd_uncaught_reset(&u);
    struct pd_snapshot s = {.valid = true, .dexOk = true, .dexCount = PD_NATIONAL_COUNT, .partyCount = 1};
    caught(&s, 16);

    // Out walking: nothing. A wild battle opens with the last battle's foe in memory: not judged until its menu.
    assert(!*feed(&u, &g, &s));
    s.inBattle = true;
    foe(&s, PD_POS_OPPONENT_LEFT, 19);
    s.battleState = PD_BATTLE_BUSY;
    assert(!*feed(&u, &g, &s));
    foe(&s, PD_POS_OPPONENT_LEFT, 25);
    s.battleState = PD_BATTLE_ACTION;
    const char* said = feed(&u, &g, &s);
    assert(strstr(said, "You haven't caught ") == said && strstr(said, " yet"));
    // Once a battle.
    assert(!*feed(&u, &g, &s));
    s.battleState = PD_BATTLE_MOVE;
    assert(!*feed(&u, &g, &s));

    // A caught one: nothing said.
    s.inBattle = false;
    assert(!*feed(&u, &g, &s));
    s.inBattle = true;
    foe(&s, PD_POS_OPPONENT_LEFT, 16);
    s.battleState = PD_BATTLE_ACTION;
    assert(!*feed(&u, &g, &s));

    // A trainer's battle: never, even with a foe not caught.
    s.inBattle = false;
    feed(&u, &g, &s);
    s.inBattle = s.isTrainer = true;
    foe(&s, PD_POS_OPPONENT_LEFT, 25);
    assert(!*feed(&u, &g, &s));
    s.isTrainer = false;

    // A game whose menu isn't read: the foe counts a few samples in.
    s.inBattle = false;
    feed(&u, &g, &s);
    s.inBattle = true;
    s.battleState = PD_BATTLE_BUSY;
    for (int i = 0; i < PD_UNCAUGHT_FOE_SAMPLES; i++) assert(!*feed(&u, &g, &s));
    assert(*feed(&u, &g, &s));

    // A double battle: both foes not caught are named, two of one kind once, a caught one left out.
    s.inBattle = false;
    feed(&u, &g, &s);
    s.inBattle = s.isDouble = true;
    s.battleState = PD_BATTLE_ACTION;
    foe(&s, PD_POS_OPPONENT_LEFT, 25);
    foe(&s, 3, 19);
    said = feed(&u, &g, &s);
    assert(strstr(said, " or "));
    s.inBattle = false;
    feed(&u, &g, &s);
    s.inBattle = true;
    foe(&s, 3, 25);
    said = feed(&u, &g, &s);
    assert(*said && !strstr(said, " or "));
    s.inBattle = false;
    feed(&u, &g, &s);
    s.inBattle = true;
    foe(&s, PD_POS_OPPONENT_LEFT, 16);
    said = feed(&u, &g, &s);
    assert(*said && !strstr(said, " or "));
    s.isDouble = false;
    memset(&s.battlers[3], 0, sizeof s.battlers[3]);

    // The Pokedex not read (the title screen, a torn read): nothing, and a failed read changes nothing.
    s.inBattle = false;
    feed(&u, &g, &s);
    s.inBattle = true;
    s.dexOk = false;
    foe(&s, PD_POS_OPPONENT_LEFT, 25);
    assert(!*feed(&u, &g, &s));
    struct pd_snapshot bad = {0};
    assert(!*feed(&u, &g, &bad) && u.judged);

    // A foe read wrong (no level): no foe, so the next sample may still judge the battle.
    s.inBattle = false;
    s.dexOk = true;
    feed(&u, &g, &s);
    s.inBattle = true;
    s.battlers[PD_POS_OPPONENT_LEFT].level = 0;
    assert(!*feed(&u, &g, &s) && !u.judged);
    s.battlers[PD_POS_OPPONENT_LEFT].level = 7;
    assert(*feed(&u, &g, &s));

    test_row(&g);

    // The setting: off at first, kept in settings.ini.
    const char* path = "pd-uncaught-test.ini";
    struct pd_settings st, again;
    pd_settings_defaults(&st);
    assert(!st.uncaughtAlert);
    st.uncaughtAlert = true;
    assert(pd_settings_save(&st, path));
    pd_settings_load(&again, path);
    assert(again.uncaughtAlert);
    remove(path);
    puts("uncaught alert: ok");
    return 0;
}

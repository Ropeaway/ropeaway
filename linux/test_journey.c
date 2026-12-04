// SPDX-License-Identifier: GPL-3.0-or-later
// JOURNEY (pd_journey.c, pd_ui_journey.c): the timeline a save writes - where a save starts, badges counted as they
// come, bosses, catches, a shiny joining, a NUZLOCKE partner falling, the champion - another save starting over, the
// text kept per game, and the JOURNEY tab with its chips. PD_JOURNEY_SHOTS=<dir> writes the tab as PNGs.
#include "pd_guide.h"
#include "pd_journey.h"
#include "pd_nuzlocke.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t rom[0x1000000];
static struct pd_game g;
static struct pd_journey j, back;
static struct pd_nuz_run run;
static uint32_t pixels[480 * 360];
static char text[1 << 16];

static void set_flag(struct pd_snapshot* s, int flag) { s->flags[flag / 8] |= (uint8_t) (1u << (flag % 8)); }
static void catch_(struct pd_snapshot* s, int n) { s->dexCaught[(n - 1) / 8] |= (uint8_t) (1u << ((n - 1) % 8)); }
static const struct pd_journey_event* last(void) { return &j.events[j.count - 1]; }

static void test_sample(void) {
    memcpy(rom + 0xAC, "BPEE", 4);
    pd_game_detect(&g, rom, sizeof rom);
    assert(g.cfg && g.cfg->badgeFlag > 0);
    pd_journey_reset(&j);
    static struct pd_snapshot s;
    memset(&s, 0, sizeof s);
    s.valid = s.flagsOk = s.dexOk = true;
    s.cfg = g.cfg;
    s.dexCount = 386;
    s.partyCount = 1;
    s.party[0].level = 5;
    s.playHours = 1;
    catch_(&s, 1);

    // Nothing read yet (a title screen): nothing written.
    struct pd_snapshot none = {0};
    assert(pd_journey_sample(&j, &g, &none, NULL, 10) == 0 && !j.primed);
    // The first sample notes where the save stands: one START line, no catches for what it already has.
    assert(pd_journey_sample(&j, &g, &s, NULL, 100) == 1 && j.primed && last()->kind == PD_J_START);
    assert(pd_journey_sample(&j, &g, &s, NULL, 101) == 0);

    // Two badges at once (the second and the fifth gym): counted as they come.
    set_flag(&s, g.cfg->badgeFlag + 1);
    set_flag(&s, g.cfg->badgeFlag + 4);
    s.playHours = 3;
    s.playMinutes = 7;
    assert(pd_journey_sample(&j, &g, &s, NULL, 200) >= 2);
    assert(pd_journey_count(&j, PD_J_BADGE) == 2);
    int b = 0;
    for (int i = 0; i < j.count; i++)
        if (j.events[i].kind == PD_J_BADGE) assert(!strcmp(j.events[i].title, b++ ? "Second badge" : "First badge"));
    assert(j.events[j.count - 1].hours == 3 && j.events[j.count - 1].minutes == 7);

    // A boss from the GUIDE that isn't a gym: its own line.
    const struct pd_guide* gd = pd_guide_for(&g);
    assert(gd && gd->bossCount > 2);
    int bosses = pd_journey_count(&j, PD_J_BOSS);
    set_flag(&s, gd->bosses[gd->bossCount - 1].doneFlag);
    pd_journey_sample(&j, &g, &s, NULL, 250);
    assert(pd_journey_count(&j, PD_J_BOSS) >= bosses + 1);

    // One catch: a line; a burst of them (another save's Pokedex) starts over instead.
    catch_(&s, 25);
    assert(pd_journey_sample(&j, &g, &s, NULL, 300) == 1 && last()->kind == PD_J_CATCH && !strncmp(last()->title, "Caught", 6));
    for (int n = 100; n < 120; n++) catch_(&s, n);
    assert(pd_journey_sample(&j, &g, &s, NULL, 310) == 0 && pd_journey_count(&j, PD_J_CATCH) == 1);

    // A shiny joins the party: once, as the first.
    s.partyCount = 2;
    s.party[1].shiny = true;
    s.party[1].personality = 0xBEEF;
    s.party[1].level = 12;
    snprintf(s.party[1].nickname, sizeof s.party[1].nickname, "GALEFINCH");
    assert(pd_journey_sample(&j, &g, &s, NULL, 400) == 1 && last()->kind == PD_J_SHINY);
    assert(!strcmp(last()->title, "First shiny: GALEFINCH") && !strcmp(last()->detail, "Lv12"));
    assert(pd_journey_sample(&j, &g, &s, NULL, 401) == 0);

    // NUZLOCKE: a partner falls.
    memset(&run, 0, sizeof run);
    run.monCount = 2;
    snprintf(run.mons[0].name, sizeof run.mons[0].name, "EMBERPUP");
    snprintf(run.mons[1].name, sizeof run.mons[1].name, "PEBBLON");
    pd_journey_sample(&j, &g, &s, &run, 450);
    run.mons[1].dead = true;
    run.mons[1].diedLevel = 27;
    snprintf(run.mons[1].diedIn, sizeof run.mons[1].diedIn, "ROUTE 117");
    assert(pd_journey_sample(&j, &g, &s, &run, 500) == 1 && last()->kind == PD_J_FALLEN);
    assert(!strcmp(last()->title, "PEBBLON fell") && !strcmp(last()->detail, "Lv27, ROUTE 117"));
    assert(pd_journey_sample(&j, &g, &s, &run, 501) == 0);

    // The text and back: the lines and where the save stood.
    size_t n = pd_journey_encode(&j, text, sizeof text);
    assert(n == strlen(text) && n < sizeof text);
    assert(pd_journey_decode(&back, text));
    assert(back.count == j.count && back.primed && back.badges == j.badges && back.fallenCount == 1);
    assert(back.shinyCount == 1 && back.shinies[0] == 0xBEEF && !memcmp(back.caught, j.caught, sizeof j.caught));
    assert(!memcmp(back.bosses, j.bosses, sizeof j.bosses));
    for (int i = 0; i < j.count; i++) {
        assert(back.events[i].kind == j.events[i].kind && back.events[i].at == j.events[i].at);
        assert(!strcmp(back.events[i].title, j.events[i].title) && !strcmp(back.events[i].detail, j.events[i].detail));
    }
    // A new session carries on: nothing new for what was already written.
    assert(pd_journey_sample(&back, &g, &s, &run, 600) == 0);
    char small[8];
    assert(pd_journey_encode(&j, small, sizeof small) == n && strlen(small) == sizeof small - 1);
    assert(!pd_journey_decode(&back, "nope") && !pd_journey_decode(&back, NULL));

    // Another save in the game (fewer badges): one line, and it carries on from there.
    static struct pd_snapshot other;
    memset(&other, 0, sizeof other);
    other.valid = other.flagsOk = true;
    other.cfg = g.cfg;
    int before = j.count;
    assert(pd_journey_sample(&j, &g, &other, NULL, 700) == 1 && last()->kind == PD_J_START && !strcmp(last()->title, "Another save"));
    assert(j.count == before + 1 && j.badges == 0);

    // Full: the oldest catches go first, the badges stay.
    int badges = pd_journey_count(&j, PD_J_BADGE);
    for (int i = 0; i < PD_JOURNEY_MAX + 5; i++) {
        catch_(&other, 200 + i % 150);
        other.dexOk = true;
        other.dexCount = 386;
        pd_journey_sample(&j, &g, &other, NULL, 800 + i);
        if (i % 150 == 149) memset(other.dexCaught, 0, sizeof other.dexCaught), pd_journey_reset(&back);
    }
    assert(j.count <= PD_JOURNEY_MAX && pd_journey_count(&j, PD_J_BADGE) == badges);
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
static void shot(const struct pd_canvas* c, const char* name) {
    const char* dir = getenv("PD_JOURNEY_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    pd_png_write(path, c->w, c->h, c->px);
}

static void test_tab(int w, int h) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    static struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .batteryPct = -1 };
    struct pd_snapshot snap = { .valid = true, .partyCount = 1, .hour = -1 };
    snap.party[0].species = 280;
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);
    char tag[40];

    // No journey kept (the 3DS, libretro): no tab.
    enum pd_tab more[UI_BAR_CHOICES];
    int n = ui_more_tabs(&ui, &g, more);
    for (int i = 0; i < n; i++) assert(more[i] != PD_TAB_JOURNEY);

    // A made-up run's timeline.
    pd_journey_reset(&j);
    struct { int kind, h, m; const char *title, *detail; } lines[] = {
        { PD_J_START, 0, 8, "Journey log started", "LITTLEROOT TOWN" },
        { PD_J_CATCH, 0, 40, "Caught EMBERPUP", "ROUTE 101" },
        { PD_J_BADGE, 4, 2, "First badge", "RUSTBORO CITY" },
        { PD_J_FALLEN, 6, 30, "PEBBLON fell", "Lv18, GRANITE CAVE" },
        { PD_J_BADGE, 9, 15, "Second badge", "DEWFORD TOWN" },
        { PD_J_SHINY, 11, 2, "First shiny: GALEFINCH", "Lv14" },
        { PD_J_CATCH, 12, 40, "Caught MOTHWICK", "ROUTE 119" },
        { PD_J_BOSS, 14, 3, "Beat RIVAL MAY", "ROUTE 110" },
        { PD_J_BADGE, 19, 55, "Third badge", "MAUVILLE CITY" },
    };
    for (size_t i = 0; i < sizeof lines / sizeof *lines; i++) {
        struct pd_journey_event* e = &j.events[j.count++];
        memset(e, 0, sizeof *e);
        e->kind = lines[i].kind;
        e->hours = lines[i].h;
        e->minutes = lines[i].m;
        snprintf(e->title, sizeof e->title, "%s", lines[i].title);
        snprintf(e->detail, sizeof e->detail, "%s", lines[i].detail);
    }
    ui.journey = &j;
    n = ui_more_tabs(&ui, &g, more);
    bool found = false;
    for (int i = 0; i < n; i++) found |= more[i] == PD_TAB_JOURNEY;
    assert(found);

    ui.tab = PD_TAB_JOURNEY;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.journeyFilter == PD_J_KINDS && hit_id(&ui, HIT_JOURNEY_LIST) >= 0);
    snprintf(tag, sizeof tag, "journey-all-%dx%d", w, h);
    shot(&c, tag);
    // BADGES keeps the badges; ALL brings everything back.
    tap(&ui, HIT_JOURNEY_CHIP + 1);
    assert(ui.journeyFilter == PD_J_BADGE);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    snprintf(tag, sizeof tag, "journey-badges-%dx%d", w, h);
    shot(&c, tag);
    tap(&ui, HIT_JOURNEY_CHIP + 0);
    assert(ui.journeyFilter == PD_J_KINDS);
    // A kind with nothing (no FALLEN after a reset of the run's lines) falls back to ALL.
    ui.journeyFilter = PD_J_CHAMPION;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.journeyFilter == PD_J_KINDS);
    // Empty: says so.
    j.count = 0;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_JOURNEY_LIST) < 0);
    ui.journey = NULL;
}

int main(void) {
    test_sample();
    test_tab(320, 240);
    test_tab(480, 360);
    puts("journey: ok");
    return 0;
}

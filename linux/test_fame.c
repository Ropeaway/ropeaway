// SPDX-License-Identifier: GPL-3.0-or-later
// HALL OF FAME (pd_fame.c, pd_ui_fame.c): a save's progress read into its record, becoming champion once, the text
// kept per game, the completion figure, and the FAME tab (only where the host keeps a book; a tap shows that game).
// PD_FAME_SHOTS=<dir> writes the tab as PNGs to look at.
#include "pd_fame.h"
#include "pd_guide.h"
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
static struct pd_fame_book book;
static uint32_t pixels[480 * 360];

static void set_flag(struct pd_snapshot* s, int flag) { s->flags[flag / 8] |= (uint8_t) (1u << (flag % 8)); }

static void emerald(void) {
    memcpy(rom + 0xAC, "BPEE", 4);
    pd_game_detect(&g, rom, sizeof rom);
    assert(g.cfg && g.cfg->badgeFlag > 0);
}

static const struct pd_boss* champion_of(const struct pd_guide* gd) {
    for (int i = 0; i < gd->bossCount; i++)
        if (!strncmp(gd->bosses[i].title, "CHAMPION", 8)) return &gd->bosses[i];
    return NULL;
}

static void test_update(void) {
    struct pd_fame r;
    memset(&r, 0, sizeof r);
    r.crc = 0x1234abcd;
    struct pd_snapshot s = { .valid = true, .flagsOk = true, .dexOk = true, .dexCount = 386, .partyCount = 2,
                             .playHours = 12, .playMinutes = 5 };
    s.cfg = g.cfg;
    snprintf(s.party[0].nickname, sizeof s.party[0].nickname, "EMBERPUP");
    s.party[0].level = 31;
    s.party[1].egg = true;
    snprintf(s.party[1].nickname, sizeof s.party[1].nickname, "EGG");
    for (int i = 0; i < 3; i++) set_flag(&s, g.cfg->badgeFlag + i);
    for (int n = 1; n <= 40; n++) s.dexCaught[(n - 1) / 8] |= (uint8_t) (1u << ((n - 1) % 8)), s.dexSeen[(n - 1) / 8] |= (uint8_t) (1u << ((n - 1) % 8));

    int bits = pd_fame_update(&r, &g, &s, 1000);
    assert(bits & PD_FAME_CHANGED && !(bits & PD_FAME_NEW_CHAMPION));
    assert(r.badges == 3 && r.dexCaught == 40 && r.dexTotal == 386 && r.hours == 12 && r.minutes == 5);
    assert(r.bossTotal > 0 && r.teamCount == 2 && !strcmp(r.team[0].name, "EMBERPUP") && r.team[0].level == 31);
    assert(r.team[1].level == 0); // an Egg has no level shown
    assert(r.firstSeen == 1000 && r.lastPlayed == 1000 && !r.champion);
    // The same save again: nothing new (the time played is kept, not counted as a change).
    assert(pd_fame_update(&r, &g, &s, 1100) == 0 && r.lastPlayed == 1100 && r.firstSeen == 1000);

    // The champion beaten: once, with the team and time then; the team stays the champion's after.
    const struct pd_guide* gd = pd_guide_for(&g);
    assert(gd);
    const struct pd_boss* champ = champion_of(gd);
    assert(champ && champ->doneFlag);
    for (int i = 0; i < 8; i++) set_flag(&s, g.cfg->badgeFlag + i);
    set_flag(&s, champ->doneFlag);
    s.playHours = 30;
    bits = pd_fame_update(&r, &g, &s, 2000);
    assert(bits & PD_FAME_NEW_CHAMPION);
    assert(r.champion && r.championAt == 2000 && r.championHours == 30 && r.badges == 8);
    s.party[0].level = 70;
    bits = pd_fame_update(&r, &g, &s, 3000);
    assert(!(bits & PD_FAME_NEW_CHAMPION) && r.team[0].level == 31 && r.championAt == 2000);

    // A new save in the same game, started over: the record follows it.
    struct pd_snapshot fresh = { .valid = true, .flagsOk = true, .partyCount = 1 };
    fresh.cfg = g.cfg;
    fresh.party[0].level = 5;
    pd_fame_update(&r, &g, &fresh, 4000);
    assert(!r.champion && r.badges == 0 && r.team[0].level == 5);
    // No save read: nothing at all.
    struct pd_snapshot none = {0};
    assert(pd_fame_update(&r, &g, &none, 5000) == 0 && r.lastPlayed == 4000);
}

static void test_percent(void) {
    struct pd_fame r;
    memset(&r, 0, sizeof r);
    r.badges = -1;
    assert(pd_fame_percent(&r) == 0);
    r.champion = true;
    assert(pd_fame_percent(&r) == 100); // nothing else known: the champion is all there is
    r.bossTotal = 20;
    r.bosses = 10;
    r.dexTotal = 100;
    r.dexCaught = 50;
    assert(pd_fame_percent(&r) == 65); // 30 + 20 + 15
    r.bossTotal = 0;
    r.badges = 4;
    assert(pd_fame_percent(&r) == 65); // the badges stand in for the bosses
    r.champion = false;
    r.badges = 8;
    r.dexCaught = 100;
    assert(pd_fame_percent(&r) == 70);
}

static void test_text(void) {
    struct pd_fame r, back;
    memset(&r, 0, sizeof r);
    memset(&back, 0, sizeof back);
    r.crc = back.crc = 7;
    snprintf(r.game, sizeof r.game, "Emerald\twith a tab");
    r.firstSeen = 100;
    r.lastPlayed = 200;
    r.badges = 6;
    r.bosses = 9;
    r.bossTotal = 21;
    r.dexCaught = 142;
    r.dexTotal = 386;
    r.hours = 41;
    r.minutes = 17;
    r.champion = true;
    r.championAt = 150;
    r.championHours = 39;
    r.championMinutes = 2;
    r.teamCount = 2;
    snprintf(r.team[0].name, sizeof r.team[0].name, "GALEFINCH");
    r.team[0].level = 51;
    snprintf(r.team[1].name, sizeof r.team[1].name, "SPROUT\nLING");
    r.team[1].level = 49;
    r.hasThumb = true;
    char text[2048];
    size_t n = pd_fame_encode(&r, text, sizeof text);
    assert(n == strlen(text) && !strncmp(text, "v1\n", 3));
    assert(pd_fame_decode(&back, text));
    assert(back.crc == 7 && !strcmp(back.game, "Emerald with a tab") && back.firstSeen == 100 && back.lastPlayed == 200);
    assert(back.badges == 6 && back.bosses == 9 && back.bossTotal == 21 && back.dexCaught == 142 && back.dexTotal == 386);
    assert(back.hours == 41 && back.minutes == 17 && back.champion && back.championAt == 150 && back.championHours == 39);
    assert(back.teamCount == 2 && !strcmp(back.team[1].name, "SPROUT LING") && back.team[1].level == 49 && back.hasThumb);
    // Windows line ends; not ours.
    assert(pd_fame_decode(&back, "v1\r\ngame\tFireRed\r\nbadges\t2\r\n") && !strcmp(back.game, "FireRed") && back.badges == 2);
    assert(!pd_fame_decode(&back, "something else"));
    assert(!pd_fame_decode(&back, NULL));
    // A short buffer: cut, ended, and the length it needs.
    char small[8];
    assert(pd_fame_encode(&r, small, sizeof small) == n && strlen(small) == sizeof small - 1);

    char name[40];
    pd_fame_game_name("Pok\xC3\xA9mon FireRed", name, sizeof name);
    assert(!strcmp(name, "FireRed"));
    pd_fame_game_name("Unbound", name, sizeof name);
    assert(!strcmp(name, "Unbound"));
    pd_fame_game_name("Pokemon ", name, sizeof name);
    assert(!strcmp(name, "Pokemon "));
}

static void test_sort(void) {
    memset(&book, 0, sizeof book);
    const char* names[] = { "Old", "Newest", "Middle" };
    long long when[] = { 10, 30, 20 };
    for (int i = 0; i < 3; i++) {
        book.recs[i].crc = (uint32_t) i + 1;
        snprintf(book.recs[i].game, sizeof book.recs[i].game, "%s", names[i]);
        book.recs[i].lastPlayed = when[i];
    }
    book.count = 3;
    book.current = 2; // Middle
    pd_fame_sort(&book);
    assert(!strcmp(book.recs[0].game, "Newest") && !strcmp(book.recs[2].game, "Old"));
    assert(book.current == 1 && book.recs[book.current].crc == 3);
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
    const char* dir = getenv("PD_FAME_SHOTS");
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
    char tag[32];

    // No book (the 3DS, libretro): no FAME tab anywhere.
    enum pd_tab more[UI_BAR_CHOICES];
    int n = ui_more_tabs(&ui, &g, more);
    for (int i = 0; i < n; i++) assert(more[i] != PD_TAB_FAME);
    // A book: FAME is under MORE (never a filler on the bar).
    memset(&book, 0, sizeof book);
    const char* names[] = { "Emerald", "FireRed", "Unbound" };
    for (int i = 0; i < 3; i++) {
        struct pd_fame* r = &book.recs[i];
        r->crc = (uint32_t) i + 1;
        snprintf(r->game, sizeof r->game, "%s", names[i]);
        r->lastPlayed = 100 - i;
        r->badges = 8 - 2 * i;
        r->bosses = 12 - i;
        r->bossTotal = 20;
        r->dexCaught = 140 - 30 * i;
        r->dexTotal = 386;
        r->hours = 41 - i;
        r->minutes = 17;
        r->champion = i != 2;
        r->championAt = 1764460800;
        r->teamCount = 6;
        for (int k = 0; k < 6; k++) {
            snprintf(r->team[k].name, sizeof r->team[k].name, "%s", k % 2 ? "GALEFINCH" : "EMBERPUP");
            r->team[k].level = 50 + k;
        }
    }
    // The first has its picture: a stand-in pattern.
    book.recs[0].hasThumb = true;
    for (int i = 0; i < PD_FAME_THUMB_W * PD_FAME_THUMB_H; i++)
        book.recs[0].thumb[i] = ((i % PD_FAME_THUMB_W) / 10 + (i / PD_FAME_THUMB_W) / 10) % 2 ? 0x3060A0 : 0x80C0F0;
    book.count = 3;
    book.current = 2;
    ui.fame = &book;
    ui.tab = PD_TAB_PARTY;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_TAB + PD_TAB_FAME) < 0);
    n = ui_more_tabs(&ui, &g, more);
    bool found = false;
    for (int i = 0; i < n; i++) found |= more[i] == PD_TAB_FAME;
    assert(found);

    // It opens on the running game's record; a tap on another game shows that one.
    ui.tab = PD_TAB_FAME;
    ui.fameSel = -1;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.fameSel == 2);
    snprintf(tag, sizeof tag, "fame-playing-%dx%d", w, h);
    shot(&c, tag);
    assert(hit_id(&ui, HIT_FAME_LIST) >= 0);
    // The list's rows may sit below the fold: scrolled down until the first shows.
    for (int k = 0; k < 40 && hit_id(&ui, HIT_FAME_ROW + 0) < 0; k++) {
        ui.fameScroll += 20;
        pd_ui_draw(&ui, &c, &g, &snap, &host);
    }
    tap(&ui, HIT_FAME_ROW + 0);
    assert(ui.fameSel == 0 && ui.fameScroll == 0);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    snprintf(tag, sizeof tag, "fame-champion-%dx%d", w, h);
    shot(&c, tag);
    // Scrolled to the end, the list's rows show.
    ui.fameScroll = 10000;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_FAME_ROW + 2) >= 0);
    snprintf(tag, sizeof tag, "fame-list-%dx%d", w, h);
    shot(&c, tag);
    // An empty book says so.
    book.count = 0;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_FAME_ROW + 0) < 0);
    ui.fame = NULL;
}

int main(void) {
    emerald();
    test_update();
    test_percent();
    test_text();
    test_sort();
    test_tab(320, 240);
    test_tab(480, 360);
    puts("fame: ok");
    return 0;
}

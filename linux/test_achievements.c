// SPDX-License-Identifier: GPL-3.0-or-later
// The ACHIEVEMENTS tab (pd_ui_achievements.c, the app's AchievementsScreen.kt): its messages, the list and its filter,
// LEADERBOARDS and a board's page, what it asks the host for, BACK, and its NEW tag. The data is invented, as the host
// (linux/ra.c's ra_sync) would fill it. PD_ACH_SHOTS=<dir> writes the pages as PNGs to look at.
#include "../3ds/desktop/pd_png.h"
#include "pd_achievements.h"
#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct pd_achievements ach; // big: kept off the stack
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
    const char* dir = getenv("PD_ACH_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    pd_png_write(path, c->w, c->h, c->px);
}

static void add(const char* title, const char* desc, int points, bool unlocked, const char* progress, int pct, int section) {
    struct pd_ach* a = &ach.list[ach.count++];
    a->id = (uint32_t)(1000 + ach.count);
    snprintf(a->title, sizeof a->title, "%s", title);
    snprintf(a->desc, sizeof a->desc, "%s", desc);
    snprintf(a->progress, sizeof a->progress, "%s", progress);
    a->percent = (uint8_t)pct;
    a->points = (uint16_t)points;
    a->unlocked = unlocked;
    a->section = (uint8_t)section;
}

// A set as ra_sync leaves it: two of five unlocked, one measured, two boards.
static void fill(void) {
    memset(&ach, 0, sizeof ach);
    ach.state = PD_ACH_READY;
    snprintf(ach.user, sizeof ach.user, "PLAYERONE");
    snprintf(ach.sections[0], sizeof ach.sections[0], "LOCKED");
    snprintf(ach.sections[1], sizeof ach.sections[1], "UNLOCKED");
    ach.sectionCount = 2;
    add("FIRST STEPS", "Leave your home town for the first time.", 5, true, "", 0, 1);
    add("BADGE COLLECTOR", "Earn your first badge from a gym leader.", 10, true, "", 0, 1);
    add("TALL GRASS", "Catch 10 different wild creatures.", 10, false, "4/10", 40, 0);
    add("NIGHT OWL", "Win a battle after midnight on the game's clock.", 5, false, "", 0, 0);
    add("CHAMPION", "Become the champion of the region and see the credits roll by.", 50, false, "", 0, 0);
    ach.unlocked = 2, ach.total = 5, ach.points = 15, ach.pointsTotal = 80;
    snprintf(ach.boardSections[0], sizeof ach.boardSections[0], "ALL LEADERBOARDS");
    ach.boardSectionCount = 1;
    ach.boards[0] = (struct pd_ach_board){ .id = 77, .title = "FASTEST CHAMPION", .desc = "Least play time to the credits." };
    ach.boards[1] = (struct pd_ach_board){ .id = 78, .title = "RICHEST TRAINER", .desc = "The most money at the end." };
    ach.boardCount = 2;
}

int main(void) {
    static uint8_t rom[0x1000];
    memcpy(rom + 0xAC, "BPEE", 4);
    struct pd_game g;
    pd_game_detect(&g, rom, sizeof rom);
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .batteryPct = -1 };
    struct pd_snapshot snap = { .valid = true, .hour = -1 };
    struct pd_canvas c;
    pd_canvas_init(&c, 320, 240, pixels);

    // No host's achievements: no tab, not even under MORE. With them: under MORE, with its NEW tag while it's new.
    ui.tab = PD_TAB_PARTY;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    enum pd_tab more[UI_BAR_CHOICES];
    int n = ui_more_tabs(&ui, &g, more);
    for (int i = 0; i < n; i++) assert(more[i] != PD_TAB_ACHIEVEMENTS);
    memset(&ach, 0, sizeof ach);
    ui.achievements = &ach;
    n = ui_more_tabs(&ui, &g, more);
    bool found = false;
    for (int i = 0; i < n; i++) found |= more[i] == PD_TAB_ACHIEVEMENTS;
    assert(found);
    assert(!strcmp(pd_new_key(PD_NEW_ACHIEVEMENTS), "achievements"));
    host.newTags = 1u << PD_NEW_ACHIEVEMENTS;
    ui.overlay = PD_OVERLAY_MORE;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    shot(&c, "ach-more");
    ui.overlay = PD_OVERLAY_NONE;
    host.newTags = 0;

    // The messages, one a state; offline has TRY AGAIN, which asks the host.
    ui.tab = PD_TAB_ACHIEVEMENTS;
    static const char* const names[] = { "signed-out", "offline", "looking-up", "no-set", "unsupported", "none-yet" };
    for (int s = PD_ACH_SIGNED_OUT; s < PD_ACH_READY; s++) {
        ach.state = s;
        snprintf(ach.hash, sizeof ach.hash, "0123456789abcdef0123456789abcdef");
        pd_ui_draw(&ui, &c, &g, &snap, &host);
        assert((hit_id(&ui, HIT_ACH_RETRY) >= 0) == (s == PD_ACH_OFFLINE));
        assert(hit_id(&ui, HIT_ACH_FILTER) < 0);
        char tag[48];
        snprintf(tag, sizeof tag, "ach-%s", names[s]);
        shot(&c, tag);
    }
    ach.state = PD_ACH_OFFLINE;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_ACH_RETRY);
    assert(ach.wantRetry);

    // The list: every achievement, FILTER and LEADERBOARDS on top, a paused game's reason beside them.
    fill();
    snprintf(ach.paused, sizeof ach.paused, "CHEATS ON");
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_ACH_FILTER) >= 0 && hit_id(&ui, HIT_ACH_BOARDS) >= 0);
    shot(&c, "ach-list");
    ach.paused[0] = 0;
    // A taller companion (the desktop's) draws it the same way, more of the list at once.
    struct pd_canvas big;
    pd_canvas_init(&big, 480, 360, pixels);
    pd_ui_draw(&ui, &big, &g, &snap, &host);
    shot(&big, "ach-list-480x360");

    // FILTER: LOCKED ONLY, then UNLOCKED ONLY; with none to show, the app's empty words.
    tap(&ui, HIT_ACH_FILTER);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_ACH_FILTER);
    shot(&c, "ach-filter");
    tap(&ui, HIT_OPTION + 1);
    assert(ui.overlay == PD_OVERLAY_NONE && ui.achFilter == 1);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    shot(&c, "ach-locked");
    for (int i = 0; i < ach.count; i++) ach.list[i].unlocked = true;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    shot(&c, "ach-all-unlocked");
    fill();
    ui.achFilter = 0;

    // LEADERBOARDS: the boards; one tapped asks the host for its entries and opens its page, loading.
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_ACH_BOARDS);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(ui.achPage == 1 && hit_id(&ui, HIT_ACH_ROW + 1) >= 0 && hit_id(&ui, HIT_ACH_FILTER) < 0);
    shot(&c, "ach-boards");
    tap(&ui, HIT_ACH_ROW + 1);
    assert(ach.wantBoard == 78 && ach.page.id == 78 && ach.page.state == PD_BOARD_LOADING && ui.achPage == 2);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    shot(&c, "ach-board-loading");

    // The board as the server answered: the top three, then the player's place further down, a gap between.
    ach.wantBoard = 0;
    ach.page.state = PD_BOARD_READY;
    ach.page.total = 420;
    static const char* const tops[] = { "SPEEDY", "NOSLEEP", "QUICKPAWS" };
    for (int i = 0; i < 3; i++) {
        ach.page.top[i] = (struct pd_ach_entry){ .rank = (uint32_t)i + 1 };
        snprintf(ach.page.top[i].user, sizeof ach.page.top[i].user, "%s", tops[i]);
        snprintf(ach.page.top[i].score, sizeof ach.page.top[i].score, "%d,500,000", 9 - i);
    }
    ach.page.topCount = 3;
    for (int i = 0; i < 3; i++) {
        ach.page.nearby[i] = (struct pd_ach_entry){ .rank = (uint32_t)(40 + i), .mine = i == 1 };
        snprintf(ach.page.nearby[i].user, sizeof ach.page.nearby[i].user, "%s", i == 1 ? "PLAYERONE" : "SOMEONE");
        snprintf(ach.page.nearby[i].score, sizeof ach.page.nearby[i].score, "%d,000", 120 - i * 10);
    }
    ach.page.nearCount = 3;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    shot(&c, "ach-board");
    // A failed fetch: TRY AGAIN asks for the board again.
    ach.page.state = PD_BOARD_ERROR;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_ACH_RETRY);
    assert(ach.wantBoard == 78 && !ach.wantRetry);

    // BACK (the button, or the host's back): the boards, then the list.
    assert(pd_ui_back(&ui) && ui.achPage == 1);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_ACH_BACK);
    assert(ui.achPage == 0 && ach.page.id == 0);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_ACH_FILTER) >= 0);

    // A game the companion doesn't know still has the tab (the server's, not the companion's).
    static uint8_t other[0x1000];
    memcpy(other + 0xAC, "ZZZZ", 4);
    struct pd_game unknown;
    pd_game_detect(&unknown, other, sizeof other);
    pd_ui_draw(&ui, &c, &unknown, &snap, &host);
    assert(hit_id(&ui, HIT_ACH_FILTER) >= 0);
    puts("achievements tab ok");
    return 0;
}

// SPDX-License-Identifier: GPL-3.0-or-later
// The ACHIEVEMENTS tab (the app's AchievementsScreen.kt): the game's RetroAchievements, grouped as the server's client
// groups them, each with its trophy, title, description, a bar for a measured one and its points. The title band says
// how many are unlocked; FILTER picks SHOW ALL / LOCKED ONLY / UNLOCKED ONLY; LEADERBOARDS lists the game's boards,
// and a board shows its top entries, then the ones round the player. Before the list there's a message: not signed
// in, offline (TRY AGAIN), the ROM looked up, no set for it. The host fills struct pd_achievements.
#include <stdio.h>
#include <string.h>

#include "pd_achievements.h"
#include "pd_icons_gen.h"
#include "pd_ui_internal.h"

#define TITLE_H 24
#define BUTTONS_H 22
#define LIST_Y (CONTENT_Y + TITLE_H + 4)
#define LINE_H 15

enum { ACH_LIST, ACH_BOARDS, ACH_BOARD };

static const char* const FILTERS[3] = { "SHOW ALL", "LOCKED ONLY", "UNLOCKED ONLY" };
static const char* const FILTER_SHORT[3] = { "ALL", "LOCKED", "UNLOCKED" };

// The trophy (the tab's tile): gold when unlocked, grey while locked.
static const uint32_t lockedColors[] = { 0x505058, 0xA8A8B0, 0xD0D0D8, 0x888890, 0x686870 };

static void trophy(struct pd_canvas* c, int x, int y, bool unlocked) {
    const struct pd_art* gold = ui_tab_art(PD_TAB_ACHIEVEMENTS);
    if (!gold) return;
    struct pd_art art = *gold;
    if (!unlocked) art.colors = lockedColors;
    ui_art(c, &art, x, y, 1);
}

static bool shown(const struct pd_ui* ui, const struct pd_ach* a) {
    return ui->achFilter == 0 || (ui->achFilter == 1 && !a->unlocked) || (ui->achFilter == 2 && a->unlocked);
}

static void group(struct pd_canvas* c, int x, int* y, const char* title) {
    *y += 3;
    if (pd_cur->groupTitleFill != PD_NO_SHADOW) pd_fill(c, x - 4, *y + 1, pd_text_width(title) + 8, ROW_H - 2, pd_cur->groupTitleFill);
    pd_text(c, x, pd_text_y(*y, ROW_H), title, pd_cur->groupTitleText, pd_cur->groupTitleShadow);
    *y += ROW_H;
}

// The title band: [title] at the left, [right] at the right.
static void title_band(struct pd_canvas* c, const char* title, const char* right) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, w, TITLE_H, PD_TITLE_FILL);
    int ty = pd_text_y(CONTENT_Y, TITLE_H);
    int rw = right && *right ? pd_text_width(right) : 0;
    pd_text_fit(c, x + f + 6, ty, w - 2 * (f + 6) - rw - 8, title, PD_TITLE_TEXT, PD_TITLE_SHADOW);
    if (rw) pd_text(c, x + w - f - 6 - rw, ty, right, PD_TITLE_TEXT, PD_TITLE_SHADOW);
}

// A message in the list window: a heading, a line or two, and TRY AGAIN where it helps.
static void message(struct pd_ui* ui, struct pd_canvas* c, const char* heading, const char* text, bool retry) {
    title_band(c, "ACHIEVEMENTS", "");
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int lh = c->h - LIST_Y - MARGIN;
    int lf = pd_list_box(c, x, LIST_Y, w, lh);
    int ix = x + lf + 6, iw = w - 2 * (lf + 6), y = LIST_Y + lf + 6;
    pd_text_fit(c, ix, y, iw, heading, PD_VALUE, PD_VALUE_SHADOW);
    y += ROW_H + 2;
    y += 16 * pd_text_wrap(c, ix, y, iw, 16, 6, text, PD_LABEL, PD_LABEL_SHADOW) + 8;
    if (retry) {
        ui->startId = HIT_ACH_RETRY;
        ui_button(ui, c, ix, y, iw < 140 ? iw : 140, 24, "TRY AGAIN", HIT_ACH_RETRY);
    }
}

// One achievement: the trophy, its title (the value colour once unlocked) and points, its description in grey, and
// a measured one's bar. With c NULL it only measures. Returns its height.
static int entry(struct pd_canvas* c, const struct pd_ach* a, int x, int y, int w) {
    char pts[16];
    snprintf(pts, sizeof pts, "%u PTS", (unsigned)a->points);
    int tx = x + 20, tw = x + w - tx;
    int lines = pd_text_wrap(NULL, tx, 0, tw, LINE_H, 2, a->desc, 0, 0);
    bool bar = !a->unlocked && a->progress[0];
    int h = 2 + ROW_H + lines * LINE_H + (bar ? 10 : 0) + 4;
    if (h < 24) h = 24;
    if (!c) return h;
    trophy(c, x, y + 3, a->unlocked);
    int pw = pd_text_width(pts);
    uint32_t tc = a->unlocked ? PD_VALUE : PD_LABEL, ts = a->unlocked ? PD_VALUE_SHADOW : PD_LABEL_SHADOW;
    pd_text_fit(c, tx, y + 2, tw - pw - 8, a->title, tc, ts);
    pd_text(c, x + w - pw, y + 2, pts, PD_MUTED, PD_MUTED_SHADOW);
    int ly = y + 2 + ROW_H;
    if (lines) pd_text_wrap(c, tx, ly, tw, LINE_H, 2, a->desc, PD_MUTED, PD_MUTED_SHADOW);
    ly += lines * LINE_H;
    if (bar) {
        int vw = pd_text_width(a->progress), bw = tw - vw - 8;
        if (bw > 8) {
            pd_fill(c, tx, ly + 2, bw, 6, 0x404048);
            int fw = (bw - 2) * (a->percent > 100 ? 100 : a->percent) / 100;
            pd_fill(c, tx + 1, ly + 3, bw - 2, 4, 0xD0D0D8);
            if (fw > 0) pd_fill(c, tx + 1, ly + 3, fw, 4, 0xF8C830);
        }
        pd_text(c, x + w - vw, ly - 3, a->progress, PD_MUTED, PD_MUTED_SHADOW);
    }
    return h;
}

// A scrolled list window under the title (and the button row when [buttons]): its clip and inner box.
struct list {
    int x, w, lf, top, bottom, view, ix, iw, y;
    int cx0, cy0, cx1, cy1;
};

static void list_open(struct pd_ui* ui, struct pd_canvas* c, struct list* l, int y0, int* scroll, int lastTotal) {
    l->x = MARGIN, l->w = c->w - 2 * MARGIN;
    int lh = c->h - y0 - MARGIN;
    l->lf = pd_list_box(c, l->x, y0, l->w, lh);
    l->top = y0 + l->lf, l->bottom = y0 + lh - l->lf, l->view = l->bottom - l->top;
    // The bar's room is always kept: a page's first draw (a board just answered) can't know its length yet.
    l->ix = l->x + l->lf + 4, l->iw = l->w - 2 * (l->lf + 4) - SCROLL_BAR_W - 2;
    *scroll = ui_clamp_scroll(*scroll, lastTotal, l->view);
    ui_add_scroll_hit(ui, l->x, l->top, l->w, l->view, HIT_ACH_LIST);
    l->cx0 = c->cx0, l->cy0 = c->cy0, l->cx1 = c->cx1, l->cy1 = c->cy1;
    pd_clip(c, l->x, l->top, l->w, l->view);
    l->y = l->top + 2 - *scroll;
}

static int list_close(struct pd_ui* ui, struct pd_canvas* c, struct list* l, int scroll) {
    c->cx0 = l->cx0, c->cy0 = l->cy0, c->cx1 = l->cx1, c->cy1 = l->cy1;
    int total = l->y + 4 + scroll - l->top;
    if (total > l->view)
        ui_scroll_rail(ui, c, l->x + l->w - l->lf - SCROLL_BAR_W - 2, l->top + 2, SCROLL_BAR_W, l->view - 4, scroll, total, l->view);
    return total;
}

static bool visible(const struct list* l, int y, int h) { return y >= l->top && y + h <= l->bottom; }

static void list_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_achievements* a) {
    char right[48];
    snprintf(right, sizeof right, "%d/%d  %d/%d PTS", a->unlocked, a->total, a->points, a->pointsTotal);
    title_band(c, "ACHIEVEMENTS", right);
    // The buttons: FILTER (what it shows), LEADERBOARDS (how many), and a paused game's reason.
    int x = MARGIN, w = c->w - 2 * MARGIN, by = LIST_Y;
    char filter[32], boards[32];
    snprintf(filter, sizeof filter, "FILTER: %s", FILTER_SHORT[ui->achFilter]);
    int fw = pd_text_width(filter) + 16;
    ui_button(ui, c, x, by, fw, BUTTONS_H, filter, HIT_ACH_FILTER);
    int bx = x + fw + 6;
    if (a->boardCount) {
        snprintf(boards, sizeof boards, "LEADERBOARDS (%d)", a->boardCount);
        int bw = pd_text_width(boards) + 16;
        ui_button(ui, c, bx, by, bw, BUTTONS_H, boards, HIT_ACH_BOARDS);
        bx += bw + 6;
    }
    if (a->paused[0]) {
        char why[56];
        snprintf(why, sizeof why, "PAUSED: %s", a->paused);
        int room = x + w - bx;
        if (pd_text_width(why) + 8 > room) snprintf(why, sizeof why, "PAUSED"); // a narrow companion: the word alone
        int ww = pd_text_width(why) + 8;
        if (ww <= room) {
            pd_round_rect(c, x + w - ww, by + 3, ww, BUTTONS_H - 6, 3, 0xF09020);
            pd_text_fit(c, x + w - ww + 4, pd_text_y(by + 3, BUTTONS_H - 6), ww - 8, why, PD_BADGE_TEXT, PD_NO_SHADOW);
        }
    }
    if (ui->startId < 0) ui->startId = HIT_ACH_FILTER;

    static int lastTotal;
    struct list l;
    list_open(ui, c, &l, by + BUTTONS_H + 4, &ui->achScroll, lastTotal);
    int drawn = 0;
    for (int s = 0; s < a->sectionCount || (s == 0 && !a->sectionCount); s++) {
        bool any = false;
        for (int i = 0; i < a->count && !any; i++) any = a->list[i].section == s && shown(ui, &a->list[i]);
        if (!any) continue;
        if (a->sectionCount) group(c, l.ix, &l.y, a->sections[s]);
        for (int i = 0; i < a->count; i++) {
            const struct pd_ach* e = &a->list[i];
            if (e->section != s || !shown(ui, e)) continue;
            int h = entry(NULL, e, l.ix, l.y, l.iw);
            if (l.y + h > l.top && l.y < l.bottom) entry(c, e, l.ix, l.y, l.iw);
            l.y += h;
            drawn++;
        }
    }
    if (!drawn) {
        const char* none = ui->achFilter == 2 ? "NONE UNLOCKED YET" : ui->achFilter == 1 ? "ALL UNLOCKED!" : "NO ACHIEVEMENTS";
        pd_text(c, l.ix, pd_text_y(l.y, ROW_H), none, PD_MUTED, PD_MUTED_SHADOW);
        l.y += ROW_H;
    }
    lastTotal = list_close(ui, c, &l, ui->achScroll);
}

static void boards_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_achievements* a) {
    char right[24];
    snprintf(right, sizeof right, "%d BOARDS", a->boardCount);
    title_band(c, "LEADERBOARDS", right);
    int x = MARGIN, by = LIST_Y;
    ui_button(ui, c, x, by, 64, BUTTONS_H, "BACK", HIT_ACH_BACK);
    static int lastTotal;
    struct list l;
    list_open(ui, c, &l, by + BUTTONS_H + 4, &ui->achBoardScroll, lastTotal);
    for (int s = 0; s < a->boardSectionCount || (s == 0 && !a->boardSectionCount); s++) {
        bool any = false;
        for (int i = 0; i < a->boardCount && !any; i++) any = a->boards[i].section == s;
        if (!any) continue;
        if (a->boardSectionCount) group(c, l.ix, &l.y, a->boardSections[s]);
        for (int i = 0; i < a->boardCount; i++) {
            const struct pd_ach_board* b = &a->boards[i];
            if (b->section != s) continue;
            int id = HIT_ACH_ROW + i;
            int lines = b->desc[0] ? pd_text_wrap(NULL, 0, 0, l.iw, LINE_H, 2, b->desc, 0, 0) : 0;
            int h = 2 + ROW_H + lines * LINE_H + 4;
            if (ui->pressedId == id) pd_fill(c, l.ix - 4, l.y, l.iw + 8, h, PD_ROW_SELECTED);
            pd_text_fit(c, l.ix, l.y + 2, l.iw, b->title, PD_LABEL, PD_LABEL_SHADOW);
            if (lines) pd_text_wrap(c, l.ix, l.y + 2 + ROW_H, l.iw, LINE_H, 2, b->desc, PD_MUTED, PD_MUTED_SHADOW);
            if (visible(&l, l.y, h)) ui_add_scroll_hit(ui, l.ix - 4, l.y, l.iw + 8, h, id);
            l.y += h;
        }
    }
    if (ui->startId < 0) ui->startId = a->boardCount ? HIT_ACH_ROW : HIT_ACH_BACK;
    lastTotal = list_close(ui, c, &l, ui->achBoardScroll);
}

static void entry_row(struct pd_canvas* c, const struct list* l, int y, const struct pd_ach_entry* e) {
    char rank[16];
    snprintf(rank, sizeof rank, "#%u", (unsigned)e->rank);
    if (e->mine) pd_fill(c, l->ix - 4, y, l->iw + 8, ROW_H, PD_ROW_SELECTED);
    int sw = pd_text_width(e->score);
    pd_text(c, l->ix, pd_text_y(y, ROW_H), rank, PD_MUTED, PD_MUTED_SHADOW);
    pd_text_fit(c, l->ix + 44, pd_text_y(y, ROW_H), l->iw - 44 - sw - 8, e->user, e->mine ? PD_VALUE : PD_LABEL,
                e->mine ? PD_VALUE_SHADOW : PD_LABEL_SHADOW);
    pd_text(c, l->ix + l->iw - sw, pd_text_y(y, ROW_H), e->score, PD_LABEL, PD_LABEL_SHADOW);
}

static void board_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_achievements* a) {
    const struct pd_ach_board* b = NULL;
    for (int i = 0; i < a->boardCount && !b; i++)
        if (a->boards[i].id == a->page.id) b = &a->boards[i];
    char right[24] = "";
    if (a->page.state == PD_BOARD_READY) snprintf(right, sizeof right, "%u ENTRIES", (unsigned)a->page.total);
    title_band(c, b ? b->title : "LEADERBOARD", right);
    int x = MARGIN, by = LIST_Y;
    ui_button(ui, c, x, by, 64, BUTTONS_H, "BACK", HIT_ACH_BACK);
    if (ui->startId < 0) ui->startId = HIT_ACH_BACK;
    static int lastTotal;
    struct list l;
    list_open(ui, c, &l, by + BUTTONS_H + 4, &ui->achBoardScroll, lastTotal); // a board's page scrolls as the boards did
    if (b && b->desc[0]) l.y += LINE_H * pd_text_wrap(c, l.ix, l.y, l.iw, LINE_H, 2, b->desc, PD_MUTED, PD_MUTED_SHADOW) + 4;
    if (a->page.state == PD_BOARD_LOADING) {
        pd_text(c, l.ix, pd_text_y(l.y, ROW_H), "LOADING THE BOARD...", PD_MUTED, PD_MUTED_SHADOW);
        l.y += ROW_H;
    } else if (a->page.state == PD_BOARD_ERROR) {
        pd_text(c, l.ix, pd_text_y(l.y, ROW_H), "CAN'T REACH RetroAchievements", PD_LABEL, PD_LABEL_SHADOW);
        l.y += ROW_H + 4;
        ui_button(ui, c, l.ix, l.y, 140, 24, "TRY AGAIN", HIT_ACH_RETRY);
        l.y += 28;
    } else if (!a->page.topCount && !a->page.nearCount) {
        pd_text(c, l.ix, pd_text_y(l.y, ROW_H), "NO ENTRIES YET", PD_MUTED, PD_MUTED_SHADOW);
        l.y += ROW_H;
    } else {
        uint32_t last = 0;
        for (int i = 0; i < a->page.topCount; i++) {
            entry_row(c, &l, l.y, &a->page.top[i]);
            last = a->page.top[i].rank;
            l.y += ROW_H;
        }
        bool gap = false;
        for (int i = 0; i < a->page.nearCount; i++) {
            const struct pd_ach_entry* e = &a->page.nearby[i];
            if (e->rank <= last) continue; // already among the top
            if (!gap && last && e->rank > last + 1) {
                pd_text(c, l.ix + (l.iw - pd_text_width(". . .")) / 2, pd_text_y(l.y, ROW_H), ". . .", PD_MUTED, PD_MUTED_SHADOW);
                l.y += ROW_H;
            }
            gap = true;
            entry_row(c, &l, l.y, e);
            last = e->rank;
            l.y += ROW_H;
        }
    }
    lastTotal = list_close(ui, c, &l, ui->achBoardScroll);
}

void ui_achievements_tab(struct pd_ui* ui, struct pd_canvas* c) {
    const struct pd_achievements* a = ui->achievements;
    if (!a) return;
    switch (a->state) {
    case PD_ACH_SIGNED_OUT:
        message(ui, c, "NOT SIGNED IN",
                "Sign in with your RetroAchievements account in the host's SETTINGS, under RETROACHIEVEMENTS, and this "
                "game's achievements show here.", false);
        return;
    case PD_ACH_OFFLINE:
        message(ui, c, "CAN'T REACH RetroAchievements", "The server didn't answer. Check your connection.", true);
        return;
    case PD_ACH_LOOKING_UP: message(ui, c, "LOOKING UP THIS ROM", "Asking RetroAchievements about this game...", false); return;
    case PD_ACH_NO_SET: {
        char text[160];
        snprintf(text, sizeof text, "RetroAchievements doesn't know this ROM. Its hash is %s.", a->hash[0] ? a->hash : "?");
        message(ui, c, "NO ACHIEVEMENTS FOR THIS ROM", text, false);
        return;
    }
    case PD_ACH_UNSUPPORTED:
        message(ui, c, "NO ACHIEVEMENTS FOR THIS VERSION",
                "RetroAchievements knows this game, but its set is made for another version of the ROM.", false);
        return;
    case PD_ACH_NONE_YET: message(ui, c, "NO ACHIEVEMENTS YET", "Nobody has made a set for this game yet.", false); return;
    default: break;
    }
    if (ui->achPage == ACH_BOARD && a->page.id) board_page(ui, c, a);
    else if (ui->achPage >= ACH_BOARDS && a->boardCount) boards_page(ui, c, a);
    else list_page(ui, c, a);
}

void ui_achievements_overlay(struct pd_ui* ui, struct pd_canvas* c) {
    if (ui->overlay == PD_OVERLAY_ACH_FILTER) ui_pick_list(ui, c, "FILTER", FILTERS, 3, ui->achFilter);
}

bool ui_achievements_act(struct pd_ui* ui, int id) {
    struct pd_achievements* a = ui->achievements;
    if (!a) return false;
    if (ui->overlay == PD_OVERLAY_ACH_FILTER) {
        if (id >= HIT_OPTION && id < HIT_OPTION + 3) {
            ui->achFilter = id - HIT_OPTION;
            ui->achScroll = 0;
            ui->overlay = PD_OVERLAY_NONE;
        } else if (id == HIT_NO || id == HIT_SCRIM) {
            ui->overlay = PD_OVERLAY_NONE;
        }
        return true;
    }
    if (ui->overlay != PD_OVERLAY_NONE || ui->tab != PD_TAB_ACHIEVEMENTS) return false;
    switch (id) {
    case HIT_ACH_FILTER: ui->overlay = PD_OVERLAY_ACH_FILTER; return true;
    case HIT_ACH_BOARDS:
        ui->achPage = ACH_BOARDS;
        ui->achBoardScroll = 0;
        ui->focusId = -1;
        return true;
    case HIT_ACH_BACK:
        ui->achPage = ui->achPage == ACH_BOARD ? ACH_BOARDS : ACH_LIST;
        ui->achBoardScroll = 0;
        if (ui->achPage == ACH_LIST) a->page.id = 0;
        ui->focusId = -1;
        return true;
    case HIT_ACH_RETRY:
        if (ui->achPage == ACH_BOARD && a->page.id) a->wantBoard = a->page.id;
        else a->wantRetry = true;
        return true;
    default: break;
    }
    if (id >= HIT_ACH_ROW && id < HIT_ACH_ROW + a->boardCount) {
        const struct pd_ach_board* b = &a->boards[id - HIT_ACH_ROW];
        memset(&a->page, 0, sizeof a->page);
        a->page.id = b->id;
        a->page.state = PD_BOARD_LOADING;
        a->wantBoard = b->id;
        ui->achPage = ACH_BOARD;
        ui->achBoardScroll = 0;
        ui->focusId = -1;
        return true;
    }
    return false;
}

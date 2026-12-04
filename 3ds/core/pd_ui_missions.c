// SPDX-License-Identifier: GPL-3.0-or-later
// The MISSIONS tab (the app's MissionsScreen.kt): the game's own mission log in the menus' look. The story's current
// line on top, then every mission the player has taken on, a reward waiting first. A tap opens one in place (one at a
// time): where, what it says now, what's left, its checklist. Only what the game's own log shows: a mission not started
// yet isn't listed, a checklist's items not found yet read ??????, as in the game. Its words are the game's, read from
// the ROM (pd_missions.c). Odyssey calls its list QUESTS, and so does the tab there.
#include <stdio.h>
#include <string.h>

#include "pd_missions.h"
#include "pd_ui_internal.h"

#define TITLE_H 24
#define LIST_Y (CONTENT_Y + TITLE_H + 4)
#define LINE 15
#define TAG_W 64

// TabIcons' MISSIONS: a clipboard with a list and a tick.
static const char* const clipboardRows[] = {
    "................", ".....kkkkkk.....", "..kkkkSSSSkkkk..", ".kBBkSSSSSSkBBk.", ".kBWkkkkkkkkWBk.", ".kBWWWWWWWWWWBk.",
    ".kBWllllWWWWWBk.", ".kBWWWWWWWWWgBk.", ".kBWlllllWWgWBk.", ".kBWWWWWgWgWWBk.", ".kBWllllWgWWWBk.", ".kBWWWWWWWWWWBk.",
    ".kBWllllllWWWBk.", ".kBWWWWWWWWWWBk.", ".kBBBBBBBBBBBBk.", "..kkkkkkkkkkkk..",
};
static const uint32_t clipboardColors[] = { 0x303038, 0xB07840, 0xF8F8F0, 0xC0C8D0, 0x8890A0, 0x38B048 };
const struct pd_art PD_TAB_MISSIONS_ART = { 16, 16, clipboardRows, "kBWSlg", clipboardColors };

// The filter (MissionFilter): its pick-list's words and the title button's.
static const char* const FILTERS[4] = { "SHOW ALL", "ACTIVE ONLY", "REWARD WAITING", "DONE ONLY" };
static const char* const FILTER_SHORT[4] = { "ALL", "ACTIVE", "REWARD", "DONE" };

static bool shows(int filter, enum pd_mis_state s) {
    switch (filter) {
    case 1: return s == PD_MIS_ACTIVE || s == PD_MIS_INACTIVE;
    case 2: return s == PD_MIS_REWARD;
    case 3: return s == PD_MIS_DONE;
    default: return true;
    }
}

bool ui_missions_available(const struct pd_ui* ui) { return ui->missions && ui->missions->table; }

const char* ui_missions_label(const struct pd_ui* ui) {
    return ui->missions && ui->missions->table && ui->missions->table->layout == PD_MIS_FLAG_QUESTS ? "QUESTS" : "MISSIONS";
}

// The state as the game's log colours it: ACTIVE blue, REWARD red, DONE green; a quest menu's INACTIVE grey.
static void state_tag(struct pd_canvas* c, int right, int y, enum pd_mis_state s) {
    static const char* const WORDS[4] = { "ACTIVE", "REWARD", "DONE", "INACTIVE" };
    static const uint32_t COLORS[4] = { 0x3868D8, 0xD03838, 0x30A048, 0x7C8494 };
    int w = pd_text_width(WORDS[s]) + 8;
    if (w < 40) w = 40;
    pd_round_rect(c, right - w, y + 2, w, 13, 2, COLORS[s]);
    pd_text(c, right - w + (w - pd_text_width(WORDS[s])) / 2, y, WORDS[s], 0xFFFFFF, 0x404040);
}

struct list {
    struct pd_ui* ui;
    struct pd_canvas* c;
    const struct pd_game* g;
    const struct pd_mis_log* log;
    int x, w, top, bottom;
    int y;
    int openTop; // where the opened mission's row began, from the list's start (-1 = not drawn)
};

static int wrap(struct list* l, int x, int w, int maxLines, const char* s, uint32_t color, uint32_t shadow) {
    if (!*s) return 0;
    int lines = pd_text_wrap(l->c, x, l->y, w, LINE, maxLines, s, color, shadow);
    l->y += lines * LINE;
    return lines;
}

static void section(struct list* l, const char* title, bool first) {
    l->y += first ? 2 : 6;
    pd_text(l->c, l->x + 2, l->y, title, PD_MUTED, PD_MUTED_SHADOW);
    l->y += LINE + 2;
}

static void story_row(struct list* l) {
    const struct pd_mis_log* log = l->log;
    char name[96], place[64], line[400];
    int x = l->x + 4, w = l->w - 8;
    l->y += 2;
    pd_mis_name(l->g, log->story.index, name, sizeof name);
    pd_text_fit(l->c, x, l->y, w - TAG_W, name, PD_LABEL, PD_LABEL_SHADOW);
    state_tag(l->c, x + w, l->y, log->story.state);
    l->y += ROW_H;
    const char* where = log->storyMapsec > 0 ? pd_mapsec_name(l->g, log->storyMapsec) : NULL;
    snprintf(place, sizeof place, "%s", where ? where : "");
    if (*place) {
        pd_text_fit(l->c, x, l->y, w, place, PD_MUTED, PD_MUTED_SHADOW);
        l->y += LINE;
    }
    pd_mis_text(l->g, log->storyText, log, NULL, line, sizeof line);
    if (*line) {
        l->y += 2;
        wrap(l, x, w, 4, line, PD_VALUE, PD_VALUE_SHADOW);
    }
    l->y += 4;
}

// A checklist mission's items, numbered as the game numbers them: found ones named, the rest ??????.
static void checklist(struct list* l, const struct pd_mis_entry* m, int x, int w) {
    const struct pd_mis_item* items;
    int n = pd_mis_items(l->g, m->index, &items);
    int digits = n >= 100 ? 3 : 2;
    char num[16], name[64], text[400];
    for (int i = 0; i < n; i++) {
        bool done = m->itemsDone >> i & 1;
        snprintf(num, sizeof num, "%0*d.", digits, i + 1);
        pd_text(l->c, x, l->y, num, PD_MUTED, PD_MUTED_SHADOW);
        int tx = x + pd_text_width(digits == 3 ? "000." : "00.") + 4;
        if (done) pd_mis_item_name(l->g, &items[i], name, sizeof name);
        pd_text_fit(l->c, tx, l->y, x + w - tx - (done ? TAG_W : 0), done ? name : "??????", PD_LABEL, PD_LABEL_SHADOW);
        if (done) state_tag(l->c, x + w, l->y, PD_MIS_DONE);
        l->y += LINE + 2;
        if (done) {
            pd_mis_text(l->g, items[i].text, l->log, NULL, text, sizeof text);
            if (*text) wrap(l, tx, x + w - tx, 3, text, PD_MUTED, PD_MUTED_SHADOW);
        }
        l->y += 2;
    }
}

// One mission: its name and state; opened, where it is, what it says, what's left, its reward and its checklist.
static void mission_row(struct list* l, const struct pd_mis_entry* m, bool divider) {
    struct pd_ui* ui = l->ui;
    const struct pd_mis_log* log = l->log;
    bool opened = ui->misOpen == m->index;
    int id = HIT_MIS_ROW + m->index, y0 = l->y, x = l->x + 4, w = l->w - 8;
    char name[96], place[64], text[400], line[160];
    if (opened) l->openTop = y0 - (l->top + 2 - ui->misScroll);
    // An opened row is laid out twice: once on a canvas that draws nothing, for its height (its highlight goes under
    // the words), then for real.
    int h = ROW_H + 6;
    struct pd_canvas* c = l->c;
    // Pass 1 (measure) and pass 2 (draw) for an opened row; a closed one is one line.
    for (int pass = opened ? 0 : 1; pass < 2; pass++) {
        struct pd_canvas none;
        struct pd_canvas* dc = c;
        int hits = ui->hitCount;
        if (pass == 0) {
            none = *c;
            pd_clip(&none, 0, 0, 0, 0);
            dc = &none;
        }
        struct list ll = *l;
        ll.c = dc;
        ll.y = y0 + 3;
        if (pass == 1 && (opened || ui->pressedId == id)) pd_fill(c, l->x, y0, l->w, h, PD_ROW_SELECTED);
        pd_mis_name(l->g, m->index, name, sizeof name);
        pd_text_fit(dc, x, ll.y, w - TAG_W - 4, *name ? name : "?", PD_LABEL, PD_LABEL_SHADOW);
        state_tag(dc, x + w, ll.y, m->state);
        ll.y += ROW_H;
        if (opened) {
            pd_mis_place(l->g, m->index, place, sizeof place);
            if (*place) {
                pd_text_fit(dc, x, ll.y, w, place, PD_MUTED, PD_MUTED_SHADOW);
                ll.y += LINE;
            }
            ll.y += 2;
            pd_mis_description(l->g, log, m, text, sizeof text);
            wrap(&ll, x, w, 6, text, PD_LABEL, PD_LABEL_SHADOW);
            if (pd_mis_remaining(l->g, log, m, line, sizeof line)) {
                ll.y += 2;
                pd_text_fit(dc, x, ll.y, w, line, PD_VALUE, PD_VALUE_SHADOW);
                ll.y += LINE;
            }
            if (m->state == PD_MIS_REWARD && *place) {
                pd_mis_reward(l->g, log, place, text, sizeof text);
                ll.y += 2;
                wrap(&ll, x, w, 2, text, PD_VALUE, PD_VALUE_SHADOW);
            }
            if (m->itemCount) {
                ll.y += 4;
                checklist(&ll, m, x, w);
            }
        }
        ll.y += 3;
        if (pass == 0) {
            h = ll.y - y0;
            ui->hitCount = hits;
        } else {
            l->y = ll.y;
        }
    }
    if (!opened) h = l->y - y0;
    if (divider) pd_fill(c, l->x + 4, l->y - 1, l->w - 8, 1, PD_DIVIDER);
    int vy0 = y0 > l->top ? y0 : l->top, vy1 = l->y < l->bottom ? l->y : l->bottom;
    if (vy1 > vy0) ui_add_scroll_hit(ui, l->x, vy0, l->w, vy1 - vy0, id);
}

void ui_missions_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g) {
    const struct pd_mis_log* log = ui->missions;
    const char* label = ui_missions_label(ui);
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, w, TITLE_H, PD_TITLE_FILL);
    int ty = pd_text_y(CONTENT_Y, TITLE_H);
    pd_text(c, x + f + 6, ty, label, PD_TITLE_TEXT, PD_TITLE_SHADOW);
    int filter = ui->misFilter >= 0 && ui->misFilter < 4 ? ui->misFilter : 0;
    if (log && log->table) {
        const char* fl = FILTER_SHORT[filter];
        int bw = pd_text_width(fl) + 14, bx = x + w - f - 3 - bw;
        ui_button(ui, c, bx, CONTENT_Y + f + 1, bw, TITLE_H - 2 * f - 2, fl, HIT_MIS_FILTER);
        if (log->count) {
            char done[32];
            snprintf(done, sizeof done, "%d OF %d DONE", log->done, log->count);
            pd_text(c, bx - 8 - pd_text_width(done), ty, done, PD_TITLE_TEXT, PD_TITLE_SHADOW);
        }
    }
    int lh = c->h - LIST_Y - MARGIN;
    int lf = pd_list_box(c, x, LIST_Y, w, lh);
    int top = LIST_Y + lf, bottom = LIST_Y + lh - lf, view = bottom - top;
    if (!log || !log->table) {
        pd_text(c, x + lf + 8, top + 8, "Waiting for the game...", PD_LABEL, PD_LABEL_SHADOW);
        return;
    }
    static int lastTotal;
    bool bar = lastTotal > view;
    int ix = x + lf + 2, iw = w - 2 * (lf + 2) - (bar ? SCROLL_BAR_W + 2 : 0);
    ui->misScroll = ui_clamp_scroll(ui->misScroll, lastTotal, view);
    ui_add_scroll_hit(ui, x, top, w, view, HIT_MIS_LIST);
    int cx0 = c->cx0, cy0 = c->cy0, cx1 = c->cx1, cy1 = c->cy1;
    pd_clip(c, x, top, w, view);
    struct list l = { ui, c, g, log, ix, iw, top, bottom, top + 2 - ui->misScroll, -1 };

    bool story = log->hasStory && shows(filter, log->story.state);
    if (story) {
        section(&l, "STORY", true);
        story_row(&l);
    }
    section(&l, label, !story);
    static const enum pd_mis_state ORDER[4] = { PD_MIS_REWARD, PD_MIS_ACTIVE, PD_MIS_INACTIVE, PD_MIS_DONE };
    int shown = 0, total = 0;
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < log->count; i++)
            if (log->missions[i].state == ORDER[k] && shows(filter, ORDER[k])) total++;
    if (!total) {
        l.y += 2;
        wrap(&l, ix + 4, iw - 8, 3,
             log->count ? "None here." : "No missions yet. Help someone who asks, and their mission shows up here.",
             PD_LABEL, PD_LABEL_SHADOW);
    }
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < log->count; i++) {
            const struct pd_mis_entry* m = &log->missions[i];
            if (m->state != ORDER[k] || !shows(filter, m->state)) continue;
            mission_row(&l, m, ++shown < total);
        }
    l.y += 4;

    c->cx0 = cx0, c->cy0 = cy0, c->cx1 = cx1, c->cy1 = cy1;
    lastTotal = l.y + ui->misScroll - top;
    if (ui->misJump) {
        // An opened mission comes up to the top of the list, so what it says shows: its place is known once drawn,
        // and the next draw has it there.
        ui->misScroll = ui_clamp_scroll(l.openTop, lastTotal, view);
        ui->misJump = false;
    }
    if (lastTotal > view)
        ui_scroll_rail(ui, c, x + w - lf - SCROLL_BAR_W - 2, top + 2, SCROLL_BAR_W, view - 4, ui->misScroll, lastTotal, view);
}

void ui_missions_overlay(struct pd_ui* ui, struct pd_canvas* c) {
    if (ui->overlay == PD_OVERLAY_MIS_FILTER) ui_pick_list(ui, c, "FILTER", FILTERS, 4, ui->misFilter);
}

bool ui_missions_act(struct pd_ui* ui, int id) {
    if (ui->overlay == PD_OVERLAY_MIS_FILTER) {
        if (id >= HIT_OPTION && id < HIT_OPTION + 4) {
            ui->misFilter = id - HIT_OPTION;
            ui->misScroll = 0;
            ui->overlay = PD_OVERLAY_NONE;
        } else if (id == HIT_NO || id == HIT_SCRIM) {
            ui->overlay = PD_OVERLAY_NONE;
        }
        return true;
    }
    if (ui->overlay != PD_OVERLAY_NONE || ui->tab != PD_TAB_MISSIONS) return false;
    if (id == HIT_MIS_FILTER) {
        ui->overlay = PD_OVERLAY_MIS_FILTER;
        return true;
    }
    if (id >= HIT_MIS_ROW && id < HIT_MIS_ROW + PD_MIS_MAX) {
        int index = id - HIT_MIS_ROW;
        ui->misOpen = ui->misOpen == index ? -1 : index;
        ui->misJump = ui->misOpen >= 0;
        return true;
    }
    return false;
}

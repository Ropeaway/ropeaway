// SPDX-License-Identifier: GPL-3.0-or-later
// The JOURNEY tab (the desktop host's): the save's timeline, newest first - each line the play time it happened at, a
// dot in its kind's colour, what happened and where. Chips along the top keep one kind (BADGES, BOSSES, CATCHES,
// SHINIES, FALLEN) or ALL. The host keeps the journey (pd_journey.h) and feeds it the samples.
#include <stdio.h>
#include <string.h>

#include "pd_journey.h"
#include "pd_new.h"
#include "pd_ui_internal.h"

#define TITLE_H 24
#define CHIP_H 20
#define ENTRY_H 34

// TabIcons: a winding path with a flag at its end.
static const char* const pathRows[] = {
    "................", "...........kr...", "...........krr..", "...........krrr.", "...........k....",
    "....wwwww..k....", "...wkkkkkw.k....", "..wk.....kwk....", "..wk.......w....", "...wkkkkkkw.....",
    "......kkkkkw....", ".........wkkw...", "....wwwwwkkw....", "...wkkkkkkw.....", "..wkk...........",
    "................",
};
static const uint32_t pathColors[] = { 0x6A4A28, 0xE83028, 0xF0D8A0 };
const struct pd_art PD_TAB_JOURNEY_ART = { 16, 16, pathRows, "krw", pathColors };

bool ui_journey_available(const struct pd_ui* ui) { return ui->journey != NULL; }

static const uint32_t KIND_COLOR[PD_J_KINDS] = {
    [PD_J_START] = 0x9AA1B2, [PD_J_BADGE] = 0xF0B84A, [PD_J_BOSS] = 0x9B7BE0, [PD_J_CATCH] = 0x4FB27A,
    [PD_J_SHINY] = 0x58A8F0, [PD_J_FALLEN] = 0xE85D4A, [PD_J_CHAMPION] = 0xF0B84A,
};
// The chips: a kind each (PD_J_KINDS = ALL), shown when it has lines.
static const int CHIP_KIND[] = { PD_J_KINDS, PD_J_BADGE, PD_J_BOSS, PD_J_CATCH, PD_J_SHINY, PD_J_FALLEN };
static const char* const CHIP_LABEL[] = { "ALL", "BADGES", "BOSSES", "CATCHES", "SHINIES", "FALLEN" };
#define CHIPS 6

static bool kept(int filter, int kind) {
    if (filter == PD_J_KINDS) return true;
    // BADGES keeps becoming champion too.
    return kind == filter || (filter == PD_J_BADGE && kind == PD_J_CHAMPION);
}

void ui_journey_tab(struct pd_ui* ui, struct pd_canvas* c) {
    const struct pd_journey* j = ui->journey;
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, w, TITLE_H, PD_TITLE_FILL);
    int ty = pd_text_y(CONTENT_Y, TITLE_H);
    pd_text(c, x + f + 6, ty, "JOURNEY", PD_TITLE_TEXT, PD_TITLE_SHADOW);
    char buf[64];
    if (!j || !j->count) {
        ui_notice(c, "NOTHING YET", "Badges, bosses, catches and shinies", "show up here as they happen.");
        return;
    }
    snprintf(buf, sizeof buf, "%d BADGES  %d CAUGHT", pd_journey_count(j, PD_J_BADGE), pd_journey_count(j, PD_J_CATCH));
    pd_text(c, x + w - f - 6 - pd_text_width(buf), ty, buf, PD_TITLE_TEXT, PD_TITLE_SHADOW);

    // The chips: ALL and the kinds this journey has, as many as fit.
    int filter = ui->journeyFilter;
    if (filter != PD_J_KINDS && !pd_journey_count(j, filter)) filter = ui->journeyFilter = PD_J_KINDS;
    int cy = CONTENT_Y + TITLE_H + 4, cx = x;
    for (int i = 0; i < CHIPS; i++) {
        if (CHIP_KIND[i] != PD_J_KINDS && !pd_journey_count(j, CHIP_KIND[i])) continue;
        int cw = pd_text_width(CHIP_LABEL[i]) + 12;
        if (cx + cw > x + w) break;
        bool on = filter == CHIP_KIND[i];
        pd_title_box(c, cx, cy, cw, CHIP_H, on ? PD_TITLE_FILL : PD_LIST_FILL);
        pd_text(c, cx + 6, pd_text_y(cy, CHIP_H), CHIP_LABEL[i], on ? PD_TITLE_TEXT : PD_LABEL,
                on ? PD_TITLE_SHADOW : PD_LABEL_SHADOW);
        ui_add_hit(ui, cx, cy, cw, CHIP_H, HIT_JOURNEY_CHIP + i);
        cx += cw + 4;
    }

    int ly = cy + CHIP_H + 4, lh = c->h - ly - MARGIN;
    int lf = pd_list_box(c, x, ly, w, lh);
    int top = ly + lf, bottom = ly + lh - lf, view = bottom - top;
    static int lastTotal;
    bool hasBar = lastTotal > view;
    int ix = x + lf + 4, iw = w - 2 * (lf + 4) - (hasBar ? SCROLL_BAR_W + 2 : 0);
    ui->journeyScroll = ui_clamp_scroll(ui->journeyScroll, lastTotal, view);
    ui_add_scroll_hit(ui, x, top, w, view, HIT_JOURNEY_LIST);
    int cx0 = c->cx0, cy0 = c->cy0, cx1 = c->cx1, cy1 = c->cy1;
    pd_clip(c, x, top, w, view);
    int y = top + 2 - ui->journeyScroll;
    int timeW = pd_text_width("000:00") + 4;
    bool wide = iw >= 300;
    for (int i = j->count - 1; i >= 0; i--) {
        const struct pd_journey_event* e = &j->events[i];
        if (!kept(filter, e->kind)) continue;
        if (y + ENTRY_H > top && y < bottom) {
            int tx = ix;
            if (wide) {
                snprintf(buf, sizeof buf, "%d:%02d", e->hours, e->minutes);
                pd_text_right(c, ix + timeW - 4, y + 1, buf, PD_MUTED, PD_MUTED_SHADOW);
                tx = ix + timeW;
            }
            // The line down the left, with the kind's dot on it.
            pd_fill(c, tx + 4, y, 2, ENTRY_H, PD_DIVIDER);
            pd_round_rect(c, tx, y + 5, 10, 10, 3, KIND_COLOR[e->kind]);
            int bx = tx + 16, bw = ix + iw - bx;
            pd_text_fit(c, bx, y, bw, e->title, PD_VALUE, PD_VALUE_SHADOW);
            if (e->detail[0] || !wide) {
                if (!wide) snprintf(buf, sizeof buf, "%d:%02d%s%s", e->hours, e->minutes, e->detail[0] ? "  " : "", e->detail);
                pd_text_fit(c, bx, y + 15, bw, wide ? e->detail : buf, PD_MUTED, PD_MUTED_SHADOW);
            }
        }
        y += ENTRY_H;
    }
    lastTotal = y + ui->journeyScroll - top;
    c->cx0 = cx0;
    c->cy0 = cy0;
    c->cx1 = cx1;
    c->cy1 = cy1;
    if (hasBar)
        ui_scroll_rail(ui, c, x + w - lf - SCROLL_BAR_W - 2, top + 2, SCROLL_BAR_W, view - 4, ui->journeyScroll, lastTotal, view);
}

bool ui_journey_act(struct pd_ui* ui, int id) {
    if (id >= HIT_JOURNEY_CHIP && id < HIT_JOURNEY_CHIP + CHIPS) {
        ui->journeyFilter = CHIP_KIND[id - HIT_JOURNEY_CHIP];
        ui->journeyScroll = 0;
        return true;
    }
    return false;
}

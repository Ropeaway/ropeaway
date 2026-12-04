// SPDX-License-Identifier: GPL-3.0-or-later
// The WEEKLY tab (the desktop host's WEEKLY CHALLENGES): this week's challenges, each with its rules, a START (or
// TRY AGAIN) button, and its progress since START, or DONE / OVER once it ends. The host downloads the week's file,
// keeps the progress per game and feeds the samples (pd_challenge.h).
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "pd_challenge.h"
#include "pd_ui_internal.h"

#define TITLE_H 24
#define LINE_H 13
#define BTN_H 20

// TabIcons: a flag on a pole over a calendar page.
static const char* const flagRows[] = {
    "................", "..krrrrr........", "..krrrrrr.......", "..krrrrr........", "..k.............",
    "..k.............", "..k..kkkkkkkkk..", "..k..kwwwwwwwk..", "..k..kkkkkkkkk..", "..k..kwgwgwgwk..",
    "..k..kwwwwwwwk..", "..k..kwgwgwgwk..", "..k..kwwwwwwwk..", "..k..kkkkkkkkk..", "................",
    "................",
};
static const uint32_t flagColors[] = { 0x3A3F4A, 0x4FB27A, 0xF4F1E8, 0x9AA1B2 };
const struct pd_art PD_TAB_CHALLENGES_ART = { 16, 16, flagRows, "krwg", flagColors };

#define DONE_FILL 0xF0B84A
#define DONE_TEXT 0x3A2A08
#define OVER_FILL 0xE85D4A
#define BAR_BACK 0x8A8F9A
#define BAR_FILL 0x4FB27A

bool ui_challenges_available(const struct pd_ui* ui) { return ui->challenges != NULL; }

static int card_height(const struct pd_challenge* ch) {
    char rules[4][40];
    int n = pd_challenge_rules(ch, rules);
    return 4 + 16 + n * LINE_H + 4 + BTN_H + 8;
}

static int pill(struct pd_canvas* c, int x, int y, const char* text, uint32_t fill, uint32_t ink) {
    int w = pd_text_width(text) + 10;
    pd_round_rect(c, x, y + 3, w, 14, 3, fill);
    pd_text(c, x + 5, y + 1, text, ink, PD_NO_SHADOW);
    return w;
}

void ui_challenges_tab(struct pd_ui* ui, struct pd_canvas* c) {
    const struct pd_challenge_week* w = ui->challenges;
    int x = MARGIN, wd = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, wd, TITLE_H, PD_TITLE_FILL);
    int ty = pd_text_y(CONTENT_Y, TITLE_H);
    pd_text(c, x + f + 6, ty, "WEEKLY CHALLENGES", PD_TITLE_TEXT, PD_TITLE_SHADOW);
    if (!w || !w->count) {
        ui_notice(c, "NO CHALLENGES YET", "This week's download when the", "computer is online.");
        return;
    }
    char buf[64];
    int days = pd_challenge_days_left(w, (long long) time(NULL));
    snprintf(buf, sizeof buf, days == 1 ? "LAST DAY" : "%d DAYS LEFT", days);
    pd_text(c, x + wd - f - 6 - pd_text_width(buf), ty, buf, PD_TITLE_TEXT, PD_TITLE_SHADOW);

    int ly = CONTENT_Y + TITLE_H + 4, lh = c->h - ly - MARGIN;
    int lf = pd_list_box(c, x, ly, wd, lh);
    int top = ly + lf, bottom = ly + lh - lf, view = bottom - top;
    static int lastTotal;
    bool hasBar = lastTotal > view;
    int ix = x + lf + 6, iw = wd - 2 * (lf + 6) - (hasBar ? SCROLL_BAR_W + 2 : 0);
    ui->challengeScroll = ui_clamp_scroll(ui->challengeScroll, lastTotal, view);
    ui_add_scroll_hit(ui, x, top, wd, view, HIT_CHALLENGE_LIST);
    int cx0 = c->cx0, cy0 = c->cy0, cx1 = c->cx1, cy1 = c->cy1;
    pd_clip(c, x, top, wd, view);
    int y = top - ui->challengeScroll;
    for (int i = 0; i < w->count; i++) {
        const struct pd_challenge* ch = &w->list[i];
        int h = card_height(ch);
        if (y + h > top && y < bottom) {
            int yy = y + 4;
            if (i) pd_fill(c, ix, y, iw, 1, PD_DIVIDER);
            pd_text_fit(c, ix, yy, iw, ch->title, PD_VALUE, PD_VALUE_SHADOW);
            yy += 16;
            char rules[4][40];
            int n = pd_challenge_rules(ch, rules);
            for (int r = 0; r < n; r++, yy += LINE_H) pd_text_fit(c, ix + 6, yy, iw - 6, rules[r], PD_MUTED, PD_MUTED_SHADOW);
            yy += 4;
            // The progress bar, then START or how it ended on the right.
            const char* label = ch->state == PD_CH_OPEN ? "START" : ch->state == PD_CH_FAILED ? "TRY AGAIN" : NULL;
            int bw = label ? pd_text_width(label) + 16 : 0;
            int rx = x + wd - lf - 6 - (hasBar ? SCROLL_BAR_W + 2 : 0);
            if (ch->state == PD_CH_DONE)
                bw = pill(c, rx - pd_text_width("DONE") - 10, yy, "DONE", DONE_FILL, DONE_TEXT);
            int barW = iw - bw - 10 - pd_text_width("00/00") - 6;
            if (barW > 20) {
                int done = ch->state == PD_CH_OPEN ? 0 : ch->progress;
                pd_fill(c, ix, yy + 8, barW, 4, BAR_BACK);
                pd_fill(c, ix, yy + 8, barW * done / (ch->count > 0 ? ch->count : 1), 4,
                        ch->state == PD_CH_FAILED ? OVER_FILL : BAR_FILL);
                snprintf(buf, sizeof buf, "%d/%d", done, ch->count);
                pd_text(c, ix + barW + 6, yy + 2, buf, PD_LABEL, PD_LABEL_SHADOW);
            }
            if (label && yy >= top && yy + BTN_H <= bottom)
                ui_button(ui, c, rx - bw, yy, bw, BTN_H, label, HIT_CHALLENGE_START + i);
            if (ch->state == PD_CH_FAILED && ch->why[0]) {
                // Why it ended, under the bar.
                pd_text_fit(c, ix, yy + 14, barW > 20 ? barW : iw, ch->why, OVER_FILL, PD_NO_SHADOW);
            }
        }
        y += h;
    }
    lastTotal = y + ui->challengeScroll - top;
    c->cx0 = cx0;
    c->cy0 = cy0;
    c->cx1 = cx1;
    c->cy1 = cy1;
    if (hasBar)
        ui_scroll_rail(ui, c, x + wd - lf - SCROLL_BAR_W - 2, top + 2, SCROLL_BAR_W, view - 4, ui->challengeScroll,
                       lastTotal, view);
}

bool ui_challenges_act(struct pd_ui* ui, int id) {
    if (id >= HIT_CHALLENGE_START && id < HIT_CHALLENGE_START + PD_CHALLENGE_MAX) {
        struct pd_challenge_week* w = ui->challenges;
        int i = id - HIT_CHALLENGE_START;
        if (w && i < w->count && w->list[i].state != PD_CH_DONE && w->list[i].state != PD_CH_ACTIVE) {
            // Started at the next sample (it needs the save as it stands then).
            w->startAsked = i;
            w->list[i].state = PD_CH_ACTIVE;
            w->list[i].progress = 0;
            w->list[i].why[0] = 0;
        }
        return true;
    }
    return false;
}

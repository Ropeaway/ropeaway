// SPDX-License-Identifier: GPL-3.0-or-later
// The FAME tab (HALL OF FAME, the desktop host's): the picked game's record - the picture taken when it became
// champion, its badges, bosses, Pokedex, play time and how much is done, its team - then every game played, newest
// first, each with its completion bar. A tap on a game shows its record. The host keeps the book (pd_fame.h).
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "pd_fame.h"
#include "pd_new.h"
#include "pd_ui_internal.h"

#define TITLE_H 24
#define LIST_Y (CONTENT_Y + TITLE_H + 4)
#define GOLD 0xF0B84A
#define GOLD_TEXT 0x3A2600
#define BAR_BACK 0x404858

// TabIcons: a gold cup on a stand.
static const char* const cupRows[] = {
    "................", "...kkkkkkkkkk...", "..kkyyyyyyWykk..", ".kykyyyyyyWyk.k.", ".k.kyyyyyyyyk.k.",
    ".k.kyyyyyyyyk.k.", "..kkyyyyyyyykk..", "....kyyyyyyk....", ".....kyyyyk.....", "......kyyk......",
    "......kyyk......", ".....kddddk.....", "....kddddddk....", "....kkkkkkkk....", "................",
    "................",
};
static const uint32_t cupColors[] = { 0x303030, 0xF8C830, 0xFFF4C0, 0x8A5A20 };
const struct pd_art PD_TAB_FAME_ART = { 16, 16, cupRows, "kyWd", cupColors };

bool ui_fame_available(const struct pd_ui* ui) { return ui->fame != NULL; }

static void date_of(long long t, char* out, size_t n) {
    time_t tt = (time_t) t;
    struct tm* tm = t > 0 ? localtime(&tt) : NULL;
    if (!tm || !strftime(out, n, "%Y-%m-%d", tm)) snprintf(out, n, "?");
}

static void bar(struct pd_canvas* c, int x, int y, int w, int pct) {
    pd_fill(c, x, y, w, 4, BAR_BACK);
    pd_fill(c, x, y, w * pct / 100, 4, GOLD);
}

// A gold pill with dark letters (readable on the light and the dark windows alike). Returns its width.
static int pill(struct pd_canvas* c, int x, int y, const char* text) {
    int w = pd_text_width(text) + 8;
    if (c) {
        pd_round_rect(c, x, y + 1, w, 14, 3, GOLD);
        pd_text(c, x + 4, y - 1, text, GOLD_TEXT, PD_NO_SHADOW);
    }
    return w;
}

// One fact: its label muted, its value after it. Returns the next line's y.
static int fact(struct pd_canvas* c, int x, int y, int w, const char* label, const char* value) {
    pd_text(c, x, y, label, PD_LABEL, PD_LABEL_SHADOW);
    pd_text_right(c, x + w, y, value, PD_VALUE, PD_VALUE_SHADOW);
    return y + 16;
}

// The picked record. Returns its height (drawn only when c is set).
static int record(struct pd_canvas* c, const struct pd_fame* r, int x, int y, int w) {
    char buf[64], when[16];
    int y0 = y;
    bool side = w >= PD_FAME_THUMB_W + 140;
    int tw = PD_FAME_THUMB_W, th = PD_FAME_THUMB_H;
    // The picture, or the place it will go.
    if (c) {
        if (r->hasThumb) {
            for (int dy = 0; dy < th; dy++)
                for (int dx = 0; dx < tw; dx++) {
                    int px = x + dx, py = y + dy;
                    if (px >= c->cx0 && px < c->cx1 && py >= c->cy0 && py < c->cy1)
                        c->px[py * c->w + px] = r->thumb[dy * tw + dx];
                }
        } else {
            pd_fill(c, x, y, tw, th, BAR_BACK);
            const char* l1 = r->champion ? "NO PICTURE" : "A PICTURE IS";
            const char* l2 = r->champion ? "OF THIS ONE" : "TAKEN WHEN YOU";
            const char* l3 = r->champion ? "" : "BECOME CHAMPION";
            pd_text(c, x + (tw - pd_text_width(l1)) / 2, y + 14, l1, PD_MUTED, PD_MUTED_SHADOW);
            pd_text(c, x + (tw - pd_text_width(l2)) / 2, y + 30, l2, PD_MUTED, PD_MUTED_SHADOW);
            pd_text(c, x + (tw - pd_text_width(l3)) / 2, y + 46, l3, PD_MUTED, PD_MUTED_SHADOW);
        }
    }
    int fx = side ? x + tw + 8 : x, fw = side ? w - tw - 8 : w;
    int fy = side ? y : y + th + 4;
    if (c) {
        pd_heading_fit(c, fx, fy, fw, r->game[0] ? r->game : "?", PD_VALUE, PD_VALUE_SHADOW);
        if (r->champion) {
            int pw = pill(c, fx, fy + 16, "CHAMPION");
            date_of(r->championAt, when, sizeof when);
            if (r->championAt) pd_text_fit(c, fx + pw + 6, fy + 16, fw - pw - 6, when, PD_MUTED, PD_MUTED_SHADOW);
        } else {
            pd_text_fit(c, fx, fy + 16, fw, "ON THE WAY", PD_MUTED, PD_MUTED_SHADOW);
        }
    }
    int ly = fy + 34;
    if (r->badges >= 0) {
        snprintf(buf, sizeof buf, "%d OF 8", r->badges);
        if (c) fact(c, fx, ly, fw, "BADGES", buf);
        ly += 16;
    }
    if (r->bossTotal > 0) {
        snprintf(buf, sizeof buf, "%d OF %d", r->bosses, r->bossTotal);
        if (c) fact(c, fx, ly, fw, "BOSSES", buf);
        ly += 16;
    }
    if (r->dexTotal > 0) {
        snprintf(buf, sizeof buf, "%d OF %d", r->dexCaught, r->dexTotal);
        if (c) fact(c, fx, ly, fw, "CAUGHT", buf);
        ly += 16;
    }
    if (r->hours || r->minutes) {
        snprintf(buf, sizeof buf, "%d:%02d", r->hours, r->minutes);
        if (c) fact(c, fx, ly, fw, "PLAY TIME", buf);
        ly += 16;
    }
    snprintf(buf, sizeof buf, "%d%%", pd_fame_percent(r));
    if (c) {
        fact(c, fx, ly, fw, "DONE", buf);
        bar(c, fx, ly + 16, fw, pd_fame_percent(r));
    }
    ly += 24;
    int bottom = side ? (ly > y + th ? ly : y + th) : ly;
    // The team: the champion's, else the party now.
    if (r->teamCount) {
        y = bottom + 4;
        if (c) pd_text(c, x, y, r->champion ? "CHAMPION TEAM" : "PARTY", PD_MUTED, PD_MUTED_SHADOW);
        y += 16;
        int cols = w >= 300 ? 3 : 2, cw = w / cols;
        for (int i = 0; i < r->teamCount; i++) {
            int cx = x + (i % cols) * cw, cy = y + (i / cols) * 16;
            if (c) {
                int lw = 0;
                if (r->team[i].level > 0) {
                    snprintf(buf, sizeof buf, "%d", r->team[i].level);
                    lw = pd_text_width(buf);
                    pd_text(c, cx + cw - 6 - lw, cy, buf, PD_MUTED, PD_MUTED_SHADOW);
                }
                pd_text_fit(c, cx, cy, cw - 10 - lw, r->team[i].name, PD_VALUE, PD_VALUE_SHADOW);
            }
        }
        bottom = y + ((r->teamCount + cols - 1) / cols) * 16;
    }
    return bottom - y0;
}

void ui_fame_tab(struct pd_ui* ui, struct pd_canvas* c) {
    struct pd_fame_book* book = ui->fame;
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, w, TITLE_H, PD_TITLE_FILL);
    int ty = pd_text_y(CONTENT_Y, TITLE_H);
    pd_text(c, x + f + 6, ty, "HALL OF FAME", PD_TITLE_TEXT, PD_TITLE_SHADOW);
    if (!book || !book->count) {
        ui_notice(c, "NO GAMES YET", "Every game you play shows up here,", "with how far you got.");
        return;
    }
    int champs = 0;
    for (int i = 0; i < book->count; i++) champs += book->recs[i].champion;
    char buf[64];
    snprintf(buf, sizeof buf, champs == 1 ? "1 CHAMPION" : "%d CHAMPIONS", champs);
    pd_text(c, x + w - f - 6 - pd_text_width(buf), ty, buf, PD_TITLE_TEXT, PD_TITLE_SHADOW);

    if (ui->fameSel < 0 || ui->fameSel >= book->count) ui->fameSel = book->current >= 0 ? book->current : 0;
    int lh = c->h - LIST_Y - MARGIN;
    int lf = pd_list_box(c, x, LIST_Y, w, lh);
    int top = LIST_Y + lf, bottom = LIST_Y + lh - lf, view = bottom - top;
    static int lastTotal;
    bool hasBar = lastTotal > view;
    int ix = x + lf + 4, iw = w - 2 * (lf + 4) - (hasBar ? SCROLL_BAR_W + 2 : 0);
    ui->fameScroll = ui_clamp_scroll(ui->fameScroll, lastTotal, view);
    ui_add_scroll_hit(ui, x, top, w, view, HIT_FAME_LIST);
    int cx0 = c->cx0, cy0 = c->cy0, cx1 = c->cx1, cy1 = c->cy1;
    pd_clip(c, x, top, w, view);
    int y = top + 4 - ui->fameScroll;

    y += record(c, &book->recs[ui->fameSel], ix, y, iw) + 8;
    pd_fill(c, ix, y, iw, 1, PD_DIVIDER);
    y += 4;
    pd_text(c, ix, y, "EVERY GAME", PD_MUTED, PD_MUTED_SHADOW);
    y += 18;
    for (int i = 0; i < book->count; i++) {
        const struct pd_fame* r = &book->recs[i];
        int rh = 26;
        if (i == ui->fameSel) pd_fill(c, ix - 2, y - 1, iw + 4, rh, PD_ROW_SELECTED);
        int pct = pd_fame_percent(r);
        snprintf(buf, sizeof buf, "%d%%", pct);
        int pw = pd_text_width("100%");
        const char* mark = r->champion ? "CHAMPION" : i == book->current ? "PLAYING" : "";
        int mw = *mark ? pd_text_width(mark) + 14 : 0;
        pd_text_fit(c, ix, y, iw - pw - mw - 6, r->game[0] ? r->game : "?", PD_VALUE, PD_VALUE_SHADOW);
        if (r->champion) pill(c, ix + iw - pw - mw, y, mark);
        else if (*mark) pd_text(c, ix + iw - pw - mw + 4, y, mark, PD_MUTED, PD_MUTED_SHADOW);
        pd_text_right(c, ix + iw, y, buf, PD_VALUE, PD_VALUE_SHADOW);
        bar(c, ix, y + 18, iw, pct);
        int hy = y - 1 < top ? top : y - 1, hb = y - 1 + rh > bottom ? bottom : y - 1 + rh;
        if (hb > hy) ui_add_hit(ui, x, hy, w, hb - hy, HIT_FAME_ROW + i);
        y += rh + 2;
    }
    lastTotal = y + ui->fameScroll - top;
    c->cx0 = cx0;
    c->cy0 = cy0;
    c->cx1 = cx1;
    c->cy1 = cy1;
    if (hasBar) ui_scroll_rail(ui, c, x + w - lf - SCROLL_BAR_W - 2, top + 2, SCROLL_BAR_W, view - 4, ui->fameScroll, lastTotal, view);
}

bool ui_fame_act(struct pd_ui* ui, int id) {
    if (id >= HIT_FAME_ROW && id < HIT_FAME_ROW + PD_FAME_MAX && ui->fame && id - HIT_FAME_ROW < ui->fame->count) {
        ui->fameSel = id - HIT_FAME_ROW;
        ui->fameScroll = 0;
        return true;
    }
    return false;
}

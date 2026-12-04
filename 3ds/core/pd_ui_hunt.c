// SPDX-License-Identifier: GPL-3.0-or-later
// The HUNT tab (the app's HuntScreen.kt, SHINY HUNT): the active hunt's counter (its target as it looks shiny, the count
// in big numbers, + / -), how its luck stands (the chance of a shiny by now, the next milestone, time and pace, phases),
// a RESETS hunt's LOAD STATE / RESTART GAME, FOUND IT and OPTIONS (target, method, odds, count, step, its phases, PUT ON
// HOLD, NEW HUNT and this game's earlier hunts). With no hunt going: what it does, START A HUNT and the earlier hunts.
#include <stdio.h>
#include <string.h>

#include "pd_guide.h"
#include "pd_hunt.h"
#include "pd_icon.h"
#include "pd_snapshot.h"
#include "pd_tables.h"
#include "pd_ui_internal.h"

#define TITLE_H 24
#define LIST_Y (CONTENT_Y + TITLE_H + 4)
#define ENTRY_H 34

// TabIcons.sparkles: three sparkles, the big one gold (the tab's tile, ANY SHINY's picture, the HUD's count).
static const char* const sparkleRows[] = {
    "................", "......k.........", ".....kyk........", ".....kyk........", "....kyWyk.....k.", "..kkyWWWykk..kpk",
    ".kyyWWWWWyyk.kpk", "..kkyWWWykk.kpWpk", "....kyWyk....kpk", ".....kyk.....kpk", ".....kyk......k.", "......k...k.....",
    ".........kbk....", "........kbWbk...", ".........kbk....", "..........k.....",
};
static const uint32_t sparkleColors[] = { 0x303030, 0xF8C830, 0xFFF4C0, 0xF070A8, 0x58A8F0 };
const struct pd_art PD_TAB_HUNT_ART = { 16, 16, sparkleRows, "kyWpb", sparkleColors };

enum hunt_pick { HP_START, HP_METHOD, HP_TARGET, HP_ODDS, HP_STEP, HP_COUNT, HP_EARLIER };
enum hunt_confirm { HC_FOUND, HC_DELETE };
enum hunt_row { R_TARGET, R_METHOD, R_ODDS, R_COUNT, R_STEP, R_PHASE, R_HOLD, R_NEW, R_EARLIER };
#define MAX_ROWS (PD_HUNT_MAX + PD_HUNT_PHASES + 8)
static struct {
    enum hunt_row kind;
    long long key; // an earlier hunt's id
} rows[MAX_ROWS];
static int rowCount;

// TARGET's choices, made when the tab is drawn: ANY SHINY, the foes out now, this map's wild Pokemon, the party's
// and the one picked before.
#define MAX_TARGETS 12
static int targets[MAX_TARGETS], targetCount;
static char targetNames[MAX_TARGETS][PD_HUNT_NAME];
static const int COUNT_STEPS[6] = { 10, 100, 1000, -1, -10, -100 };

static void add_target(const struct pd_game* g, int species) {
    if (species < 0 || targetCount >= MAX_TARGETS) return;
    for (int i = 0; i < targetCount; i++)
        if (targets[i] == species) return;
    targets[targetCount] = species;
    if (species) pd_species_name(g, species, targetNames[targetCount], sizeof targetNames[0]);
    else snprintf(targetNames[targetCount], sizeof targetNames[0], "ANY SHINY");
    targetCount++;
}

static void make_targets(const struct pd_game* g, const struct pd_snapshot* s, const struct pd_hunt* h) {
    targetCount = 0;
    add_target(g, 0);
    if (s && s->valid) {
        if (s->inBattle)
            for (int b = 1; b < 4; b += 2)
                if (s->battlers[b].species > 0) add_target(g, s->battlers[b].species);
        static struct pd_wild_set wild;
        if (g && pd_wild_here(g, s, &wild))
            for (int m = 0; m < PD_WILD_METHODS; m++)
                for (int i = 0; i < wild.count[m]; i++)
                    if (!pd_spoil_unseen(g, s, wild.mons[m][i].species)) add_target(g, wild.mons[m][i].species); // SPOILERS
        for (int i = 0; i < s->partyCount && i < PD_PARTY_SIZE; i++)
            if (!s->party[i].egg && s->party[i].species > 0 && s->party[i].species != PD_SPECIES_EGG)
                add_target(g, s->party[i].species);
    }
    if (h && h->target) {
        if (targetCount == MAX_TARGETS) targetCount--; // the current one always has a place
        add_target(g, h->target);
    }
}

static const char* target_label(const struct pd_game* g, const struct pd_hunt* h, char* buf, size_t n) {
    if (!h->target) return "ANY SHINY";
    if (h->targetName[0]) return h->targetName;
    return pd_species_name(g, h->target, buf, n);
}

static void odds_label(int odds, char* out, size_t n) {
    char num[16];
    pd_hunt_number(odds, num, sizeof num);
    snprintf(out, n, "1 IN %s", num);
}

static void percent(double p, char* out, size_t n) {
    if (p >= 0.999) snprintf(out, n, "99%%+");
    else if (p > 0 && p < 0.01) snprintf(out, n, "<1%%");
    else snprintf(out, n, "%d%%", (int) (p * 100));
}

static const char* method_line(int m) {
    switch (m) {
    case PD_HUNT_ENCOUNTERS: return "Every wild POKéMON you meet counts";
    case PD_HUNT_RESETS: return "A gift, a starter or a legendary: each new one after LOAD STATE counts";
    case PD_HUNT_EGGS: return "Every egg that hatches counts";
    default: return "Only + and - count";
    }
}

static void title(struct pd_canvas* c, const char* left, const char* right) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, w, TITLE_H, PD_TITLE_FILL);
    int ty = pd_text_y(CONTENT_Y, TITLE_H);
    pd_text(c, x + f + 6, ty, left, PD_TITLE_TEXT, PD_TITLE_SHADOW);
    if (right) pd_text(c, x + w - f - 6 - pd_text_width(right), ty, right, PD_TITLE_TEXT, PD_TITLE_SHADOW);
}

// ---- A scrolled list (OPTIONS, the earlier hunts) ----

struct list {
    struct pd_ui* ui;
    struct pd_canvas* c;
    const struct pd_game* g;
    int x, w, top, bottom, y;
};

static int add_row(enum hunt_row kind, long long key) {
    if (rowCount >= MAX_ROWS) return -1;
    rows[rowCount].kind = kind;
    rows[rowCount].key = key;
    return rowCount++;
}

static bool visible(const struct list* l, int h) { return l->y >= l->top && l->y + h <= l->bottom; }

static void group(struct list* l, const char* text) {
    l->y += 3;
    if (pd_cur->groupTitleFill != PD_NO_SHADOW)
        pd_fill(l->c, l->x - 4, l->y + 1, pd_text_width(text) + 8, ROW_H - 2, pd_cur->groupTitleFill);
    pd_text(l->c, l->x, pd_text_y(l->y, ROW_H), text, pd_cur->groupTitleText, pd_cur->groupTitleShadow);
    l->y += ROW_H;
}

// A row with an icon (species 0: the sparkles, -1: none): [label] and [value] on top, [sub] under them in grey.
static void entry(struct list* l, int species, const char* label, const char* value, const char* sub, int row) {
    int id = HIT_HUNT_ROW + row, x = l->x, w = l->w;
    if (row >= 0 && l->ui->pressedId == id) pd_fill(l->c, x - 4, l->y, w + 8, ENTRY_H, PD_ROW_SELECTED);
    int tx = x;
    if (species > 0) {
        pd_draw_mon_icon_shiny(l->c, l->g, species, true, x - 2, l->y + 1, 1, false);
        tx = x + PD_ICON + 2;
    } else if (species == 0) {
        ui_art(l->c, &PD_TAB_HUNT_ART, x + 6, l->y + 9, 1);
        tx = x + PD_ICON + 2;
    }
    int vw = value ? pd_text_width(value) : 0;
    pd_text_fit(l->c, tx, l->y + 2, x + w - tx - vw - 8, label, PD_LABEL, PD_LABEL_SHADOW);
    if (value) pd_text(l->c, x + w - vw, l->y + 2, value, PD_VALUE, PD_VALUE_SHADOW);
    if (sub) pd_text_fit(l->c, tx, l->y + 17, x + w - tx, sub, PD_MUTED, PD_MUTED_SHADOW);
    if (row >= 0 && visible(l, ENTRY_H)) ui_add_scroll_hit(l->ui, x - 4, l->y, w + 8, ENTRY_H, id);
    l->y += ENTRY_H;
}

// A LABEL  VALUE row, a grey line under it when [sub].
static void plain(struct list* l, const char* label, const char* value, const char* sub, int row) {
    int h = sub ? ROW_H + 14 : ROW_H, id = HIT_HUNT_ROW + row;
    ui_row(l->c, l->x, l->y, l->w, label, value, l->ui->pressedId == id);
    if (sub) pd_text_fit(l->c, l->x, l->y + ROW_H - 2, l->w, sub, PD_MUTED, PD_MUTED_SHADOW);
    if (row >= 0 && visible(l, h)) ui_add_scroll_hit(l->ui, l->x - 4, l->y, l->w + 8, h, id);
    l->y += h;
}

static void earlier_entry(struct list* l, const struct pd_hunt* h) {
    char name[PD_HUNT_NAME], count[16], sub[48];
    int shown = h->hasFound && h->found.species ? h->found.species : h->target;
    const char* label = h->hasFound && h->found.name[0] ? h->found.name : target_label(l->g, h, name, sizeof name);
    pd_hunt_number(h->count, count, sizeof count);
    const char* method = pd_hunt_method_name(h->method);
    if (h->status == PD_HUNT_FOUND) snprintf(sub, sizeof sub, "FOUND · %s", method);
    else if (h->status == PD_HUNT_ON_HOLD) snprintf(sub, sizeof sub, "ON HOLD · %s", method);
    else snprintf(sub, sizeof sub, "%s", method);
    entry(l, shown, label, count, sub, add_row(R_EARLIER, h->id));
}

static void fill_earlier(struct list* l, const struct pd_hunts* hs);
static void (*const fill_earlier_ref)(struct list*, const struct pd_hunts*) = fill_earlier;

// The list window from [y0] to the content's bottom, scrolled by huntScroll; [fill] draws its rows.
static void scrolled(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, int y0,
                     void (*fill)(struct list*, const struct pd_hunts*), const struct pd_hunts* hs) {
    int x = MARGIN, w = c->w - 2 * MARGIN, lh = c->h - y0 - MARGIN;
    if (lh < 40) return;
    int lf = pd_list_box(c, x, y0, w, lh);
    int top = y0 + lf, bottom = y0 + lh - lf, view = bottom - top;
    // Each page's own height from its last draw (one shared went wrong for a frame when the page changed).
    static int totals[2];
    int* last = &totals[fill == fill_earlier_ref ? 0 : 1];
    int lastTotal = *last;
    // The rail's room is kept while the page's height isn't known yet, so a first frame never runs under it.
    bool bar = lastTotal == 0 || lastTotal > view;
    ui->huntScroll = ui_clamp_scroll(ui->huntScroll, lastTotal, view);
    ui_add_scroll_hit(ui, x, top, w, view, HIT_HUNT_LIST);
    int cx0 = c->cx0, cy0 = c->cy0, cx1 = c->cx1, cy1 = c->cy1;
    pd_clip(c, x, top, w, view);
    struct list l = { ui, c, g, x + lf + 4, w - 2 * (lf + 4) - (bar ? SCROLL_BAR_W + 2 : 0), top, bottom,
                      top + 2 - ui->huntScroll };
    fill(&l, hs);
    l.y += 4;
    c->cx0 = cx0, c->cy0 = cy0, c->cx1 = cx1, c->cy1 = cy1;
    lastTotal = *last = l.y + ui->huntScroll - top;
    if (lastTotal > view)
        ui_scroll_rail(ui, c, x + w - lf - SCROLL_BAR_W - 2, top + 2, SCROLL_BAR_W, view - 4, ui->huntScroll, lastTotal, view);
}

static void fill_earlier(struct list* l, const struct pd_hunts* hs) {
    group(l, "EARLIER HUNTS");
    for (int i = 0; i < hs->log.count; i++) earlier_entry(l, &hs->log.hunts[i]);
}

static void fill_options(struct list* l, const struct pd_hunts* hs) {
    const struct pd_hunt* h = pd_hunts_active(hs);
    if (!h) return;
    char buf[48], name[PD_HUNT_NAME];
    group(l, "THIS HUNT");
    if (h->target) entry(l, h->target, "TARGET", target_label(l->g, h, name, sizeof name), NULL, add_row(R_TARGET, 0));
    else plain(l, "TARGET", "ANY SHINY", NULL, add_row(R_TARGET, 0));
    plain(l, "METHOD", pd_hunt_method_name(h->method), method_line(h->method), add_row(R_METHOD, 0));
    odds_label(pd_hunts_odds(hs, h), buf, sizeof buf);
    plain(l, "ODDS", buf, h->odds ? NULL : "The game's own", add_row(R_ODDS, 0));
    pd_hunt_number(h->count, buf, sizeof buf);
    plain(l, "COUNT", buf, "Add or take away many at once", add_row(R_COUNT, 0));
    snprintf(buf, sizeof buf, "+%d", h->step);
    plain(l, "STEP", buf, "What + and - count, for hordes or several at a time", add_row(R_STEP, 0));
    if (h->phaseCount) {
        snprintf(buf, sizeof buf, "PHASES (%d)", h->phaseCount);
        group(l, buf);
        for (int i = h->phaseCount - 1; i >= 0; i--) {
            pd_hunt_number(h->phases[i].count, buf, sizeof buf);
            entry(l, h->phases[i].species, h->phases[i].name, buf, NULL, -1);
        }
    }
    group(l, "DONE?");
    plain(l, "PUT ON HOLD", NULL, "Keeps its count for later", add_row(R_HOLD, 0));
    plain(l, "NEW HUNT", NULL, NULL, add_row(R_NEW, 0));
    bool any = false;
    for (int i = 0; i < hs->log.count; i++) {
        if (hs->log.hunts[i].id == h->id) continue;
        if (!any) group(l, "EARLIER HUNTS");
        any = true;
        earlier_entry(l, &hs->log.hunts[i]);
    }
}

// ---- The pages ----

static void none_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_hunts* hs) {
    title(c, "SHINY HUNT", "NO HUNT");
    int x = MARGIN, w = c->w - 2 * MARGIN;
    static const char* const INTRO =
        "Start a hunt and the companion counts it for you: wild encounters, resets or hatched eggs. It keeps your odds "
        "and time, stops fast forward when a shiny shows up, and holds LOAD STATE for a moment so a slip can't lose it.";
    static const char* const SHORT = "Start a hunt and the companion counts it for you.";
    const char* intro = INTRO;
    int lines = pd_text_wrap(NULL, 0, 0, w - 24, 16, 8, intro, PD_LABEL, PD_LABEL_SHADOW);
    int h = 7 + 4 + lines * 16 + 6 + 26 + 4 + 7;
    // With earlier hunts to list, a short screen keeps room for a few of them.
    if (hs->log.count && c->h - LIST_Y - MARGIN - h - 4 < 3 * ENTRY_H) {
        intro = SHORT;
        lines = pd_text_wrap(NULL, 0, 0, w - 24, 16, 8, intro, PD_LABEL, PD_LABEL_SHADOW);
        h = 7 + 4 + lines * 16 + 6 + 26 + 4 + 7;
    }
    if (!hs->log.count) h = c->h - LIST_Y - MARGIN;
    int lf = pd_list_box(c, x, LIST_Y, w, h);
    int ix = x + lf + 6, iw = w - 2 * (lf + 6), y = LIST_Y + lf + 4;
    y += 16 * pd_text_wrap(c, ix, y, iw, 16, 8, intro, PD_LABEL, PD_LABEL_SHADOW) + 6;
    ui->startId = HIT_HUNT_START;
    ui_button(ui, c, ix, y, iw, 26, "START A HUNT", HIT_HUNT_START);
    if (hs->log.count) scrolled(ui, c, g, LIST_Y + h + 4, fill_earlier, hs);
}

static void options_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_hunts* hs) {
    title(c, "HUNT OPTIONS", NULL);
    int x = MARGIN, w = c->w - 2 * MARGIN;
    ui_button(ui, c, x + w - 64, CONTENT_Y + 3, 58, TITLE_H - 6, "BACK", HIT_HUNT_BACK);
    if (ui->startId < 0) ui->startId = HIT_HUNT_ROW;
    scrolled(ui, c, g, LIST_Y, fill_options, hs);
}

// One of the numbers' cells: a grey label, its value at the right end.
static void cell(struct pd_ui* ui, struct pd_canvas* c, int x, int y, int w, int h, const char* label, const char* value,
                 int id) {
    pd_fill(c, x, y, w, h, ui->pressedId == id && id >= 0 ? PD_ROW_SELECTED : PD_LIST_FILL);
    pd_fill(c, x, y, w, 1, PD_MUTED);
    pd_fill(c, x, y + h - 1, w, 1, PD_MUTED);
    pd_fill(c, x, y, 1, h, PD_MUTED);
    pd_fill(c, x + w - 1, y, 1, h, PD_MUTED);
    int vw = pd_text_width(value);
    pd_text_fit(c, x + 4, pd_text_y(y, h), w - vw - 12, label, PD_MUTED, PD_MUTED_SHADOW);
    pd_text(c, x + w - 4 - vw, pd_text_y(y, h), value, PD_LABEL, PD_LABEL_SHADOW);
    if (id >= 0) ui_add_hit(ui, x, y, w, h, id);
}

static void dashboard(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_hunts* hs,
                      const struct pd_hunt* h, const struct pd_host_info* host) {
    title(c, "SHINY HUNT", pd_hunt_method_name(h->method));
    int x = MARGIN, w = c->w - 2 * MARGIN, lh = c->h - LIST_Y - MARGIN;
    int lf = pd_list_box(c, x, LIST_Y, w, lh);
    int ix = x + lf + 4, iw = w - 2 * (lf + 4), top = LIST_Y + lf + 2, bottom = LIST_Y + lh - lf - 2;
    bool resets = h->method == PD_HUNT_RESETS;
    const int BH = 22, GAP = 4;
    int buttonsH = (resets ? 2 : 1) * (BH + GAP);
    int odds = pd_hunts_odds(hs, h);
    char buf[48], name[PD_HUNT_NAME];

    // The buttons along the bottom: a RESETS hunt's LOAD STATE / RESTART GAME, then FOUND IT and OPTIONS.
    int by = bottom - BH, half = (iw - GAP) / 2;
    ui_button(ui, c, ix, by, half, BH, "FOUND IT", HIT_HUNT_FOUND);
    ui_button(ui, c, ix + half + GAP, by, iw - half - GAP, BH, "OPTIONS", HIT_HUNT_OPTIONS);
    if (resets) {
        by -= BH + GAP;
        ui_button(ui, c, ix, by, half, BH, host && host->hasState ? "LOAD STATE" : "NO STATE", HIT_HUNT_LOAD);
        ui_button(ui, c, ix + half + GAP, by, iw - half - GAP, BH, "RESTART GAME", HIT_HUNT_RESTART);
    }
    int areaH = bottom - buttonsH - top - 2;

    // The target as it looks shiny (sparkles for any shiny), its name under it; a tap picks another.
    int lw = iw * 28 / 100;
    int scale = 1;
    while (scale < 3 && areaH - 18 >= (scale + 1) * PD_ICON && lw >= (scale + 1) * PD_ICON) scale++;
    int size = PD_ICON * scale;
    int px = ix + (lw - size) / 2, py = top + (areaH - 16 - size) / 2;
    if (ui->pressedId == HIT_HUNT_TARGET) pd_fill(c, ix - 2, top, lw + 4, areaH, PD_ROW_SELECTED);
    if (!h->target || !pd_draw_mon_icon_shiny(c, g, h->target, true, px, py, scale, false))
        ui_art(c, &PD_TAB_HUNT_ART, ix + (lw - 16 * 2 * scale) / 2, py + (size - 16 * 2 * scale) / 2, 2 * scale);
    const char* label = target_label(g, h, name, sizeof name);
    int nw = pd_text_width(label);
    pd_text_fit(c, ix + (nw < lw ? (lw - nw) / 2 : 0), py + size + 2, lw, label, PD_LABEL, PD_LABEL_SHADOW);
    ui_add_hit(ui, ix - 2, top, lw + 4, areaH, HIT_HUNT_TARGET);

    // Beside it: the count big with + / - at its right, the odds under it, then the numbers.
    int rx = ix + lw + 6, rw = ix + iw - rx, bw = 52;
    pd_hunt_number(h->count, buf, sizeof buf);
    int big = 4;
    // As big as fits beside + / -, leaving two rows of numbers under it.
    while (big > 1 && (pd_text_width(buf) * big > rw - bw - 6 || 2 + 14 * big + 22 + 2 * 16 > areaH)) big--;
    pd_text_scaled(c, rx, top + 2, buf, PD_VALUE, PD_VALUE_SHADOW, big);
    odds_label(odds, buf, sizeof buf);
    pd_text(c, rx, top + 2 + 14 * big + 4, buf, PD_MUTED, PD_MUTED_SHADOW);
    char step[8];
    snprintf(step, sizeof step, "+%d", h->step);
    ui->startId = HIT_HUNT_PLUS; // +1 is what a counter is pressed for
    ui_button(ui, c, rx + rw - bw, top, bw, 24, step, HIT_HUNT_PLUS);
    snprintf(step, sizeof step, "-%d", h->step);
    ui_button(ui, c, rx + rw - bw, top + 27, bw, 18, step, HIT_HUNT_MINUS);

    int cy = top + 2 + 14 * big + 4 + 18, ch = 16, cw = rw / 2;
    if (cy < top + 50) cy = top + 50;
    char by_now[16], next[24], at[16];
    percent(pd_hunt_chance_by(h->count, odds), by_now, sizeof by_now);
    int pct, n;
    if (pd_hunt_next_milestone(h->count, odds, &pct, &n)) {
        snprintf(next, sizeof next, "%d%% AT", pct);
        pd_hunt_number(n, at, sizeof at);
    } else {
        snprintf(next, sizeof next, "BY NOW");
        snprintf(at, sizeof at, "99%%+");
    }
    long long minutes = h->playMillis / 60000;
    char time[24], pace[16], phases[8];
    snprintf(time, sizeof time, "%lldH %02lldM", minutes / 60, minutes % 60);
    int ph = pd_hunt_per_hour(h);
    if (ph < 0) snprintf(pace, sizeof pace, "-");
    else pd_hunt_number(ph, pace, sizeof pace);
    if (cy + 2 * ch <= top + areaH) {
        cell(ui, c, rx, cy, cw, ch, "BY NOW", by_now, -1);
        cell(ui, c, rx + cw - 1, cy, rw - cw + 1, ch, next, at, -1);
        cy += ch - 1;
        cell(ui, c, rx, cy, cw, ch, "TIME", time, -1);
        cell(ui, c, rx + cw - 1, cy, rw - cw + 1, ch, "PER HOUR", pace, -1);
        cy += ch - 1;
        if (h->phaseCount && cy + ch <= top + areaH) {
            snprintf(phases, sizeof phases, "%d", h->phaseCount);
            cell(ui, c, rx, cy, cw, ch, "PHASES", phases, HIT_HUNT_PHASES);
        }
    }
}

void ui_hunt_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                 const struct pd_host_info* host) {
    struct pd_hunts* hs = ui->hunts;
    rowCount = 0;
    if (host && host->nowMs) ui->huntNow = host->nowMs;
    if (!hs) return;
    const struct pd_hunt* h = pd_hunts_active(hs);
    make_targets(g, s, h);
    if (!h) {
        ui->huntOptions = false;
        none_page(ui, c, g, hs);
    } else if (ui->huntOptions) {
        options_page(ui, c, g, hs);
    } else {
        dashboard(ui, c, g, hs, h, host);
    }
}

// ---- Pick-lists and questions ----

void ui_hunt_overlay(struct pd_ui* ui, struct pd_canvas* c) {
    const struct pd_hunts* hs = ui->hunts;
    if (!hs) return;
    const struct pd_hunt* h = pd_hunts_active(hs);
    static const char* const METHODS[PD_HUNT_METHODS] = { "ENCOUNTERS", "RESETS", "EGGS", "BY HAND" };
    if (ui->overlay == PD_OVERLAY_HUNT_PICK) {
        switch (ui->huntPick) {
        case HP_START: ui_pick_list(ui, c, "HOW ARE YOU HUNTING?", METHODS, PD_HUNT_METHODS, 0); break;
        case HP_METHOD: ui_pick_list(ui, c, "METHOD", METHODS, PD_HUNT_METHODS, h ? h->method : 0); break;
        case HP_TARGET: {
            const char* names[MAX_TARGETS];
            int current = 0;
            for (int i = 0; i < targetCount; i++) {
                names[i] = targetNames[i];
                if (h && targets[i] == h->target) current = i;
            }
            ui_pick_list(ui, c, "TARGET", names, targetCount, current);
            break;
        }
        case HP_ODDS: {
            static char text[PD_HUNT_ODDS_CHOICES][40];
            const char* names[PD_HUNT_ODDS_CHOICES];
            int current = 0;
            for (int i = 0; i < PD_HUNT_ODDS_CHOICES; i++) {
                char o[24];
                odds_label(i ? PD_HUNT_ODDS[i] : hs->gameOdds, o, sizeof o);
                if (i) snprintf(text[i], sizeof text[i], "%s", o);
                else snprintf(text[i], sizeof text[i], "GAME'S (%s)", o);
                names[i] = text[i];
                if (h && h->odds == PD_HUNT_ODDS[i]) current = i;
            }
            ui_pick_list(ui, c, "ODDS", names, PD_HUNT_ODDS_CHOICES, current);
            break;
        }
        case HP_STEP: {
            static const char* const STEPS[PD_HUNT_STEP_CHOICES] = { "+1", "+2", "+3", "+4", "+5", "+6" };
            ui_pick_list(ui, c, "STEP", STEPS, PD_HUNT_STEP_CHOICES, h ? h->step - 1 : 0);
            break;
        }
        case HP_COUNT: {
            static const char* const COUNTS[6] = { "+10", "+100", "+1,000", "-1", "-10", "-100" };
            ui_pick_list(ui, c, "COUNT", COUNTS, 6, -1);
            break;
        }
        case HP_EARLIER: {
            static const char* const DO[2] = { "CONTINUE THIS HUNT", "DELETE" };
            int at = pd_hunt_index(&hs->log, ui->huntKey);
            char name[PD_HUNT_NAME];
            ui_pick_list(ui, c, at >= 0 ? target_label(ui->drawnGame, &hs->log.hunts[at], name, sizeof name) : "HUNT", DO, 2,
                         -1);
            break;
        }
        }
    } else if (ui->overlay == PD_OVERLAY_HUNT_CONFIRM) {
        if (ui->huntConfirm == HC_FOUND && h) {
            char num[16], text[96];
            pd_hunt_number(h->count, num, sizeof num);
            snprintf(text, sizeof text, "Ends this hunt at %s, its shiny found.", num);
            ui_confirm(ui, c, "FOUND IT?", text, "YES");
        } else if (ui->huntConfirm == HC_DELETE) {
            ui_confirm(ui, c, "DELETE THIS HUNT?", "Forgets this hunt and its count for good.", "YES");
        }
    }
}

bool ui_hunt_available(const struct pd_ui* ui) { return ui->hunts != NULL; }
bool ui_hunt_going(const struct pd_ui* ui) { return ui->hunts && pd_hunts_active(ui->hunts); }

static void pick(struct pd_ui* ui, int which) {
    ui->huntPick = which;
    ui->overlay = PD_OVERLAY_HUNT_PICK;
}

bool ui_hunt_act(struct pd_ui* ui, int id) {
    struct pd_hunts* hs = ui->hunts;
    if (!hs) return false;
    const struct pd_hunt* active = pd_hunts_active(hs);
    struct pd_hunt h = active ? *active : (struct pd_hunt){ 0 };
    long long now = ui->huntNow;
    if (ui->overlay == PD_OVERLAY_HUNT_PICK) {
        if (id >= HIT_OPTION && id < HIT_OPTION + 16) {
            int i = id - HIT_OPTION;
            ui->overlay = PD_OVERLAY_NONE;
            switch (ui->huntPick) {
            case HP_START: {
                if (i >= PD_HUNT_METHODS) break;
                // In a battle, its foe is the likely target.
                const struct pd_snapshot* s = ui->drawn;
                int foe = s && s->valid && s->inBattle && !s->isTrainer && s->battlers[1].species > 0 ? s->battlers[1].species : 0;
                char name[PD_HUNT_NAME] = "";
                if (foe) pd_species_name(ui->drawnGame, foe, name, sizeof name);
                pd_hunts_new(hs, i, foe, name, now);
                ui->huntOptions = false;
                break;
            }
            case HP_METHOD:
                if (active && i < PD_HUNT_METHODS) {
                    h.method = i;
                    pd_hunts_update(hs, &h);
                }
                break;
            case HP_TARGET:
                if (active && i < targetCount) {
                    h.target = targets[i];
                    snprintf(h.targetName, sizeof h.targetName, "%s", targets[i] ? targetNames[i] : "");
                    pd_hunts_update(hs, &h);
                }
                break;
            case HP_ODDS:
                if (active && i < PD_HUNT_ODDS_CHOICES) {
                    h.odds = PD_HUNT_ODDS[i];
                    pd_hunts_update(hs, &h);
                }
                break;
            case HP_STEP:
                if (active && i < PD_HUNT_STEP_CHOICES) {
                    h.step = i + 1;
                    pd_hunts_update(hs, &h);
                }
                break;
            case HP_COUNT:
                if (active && i < 6) pd_hunts_add(hs, COUNT_STEPS[i]);
                break;
            case HP_EARLIER:
                if (i == 0) {
                    pd_hunts_resume(hs, ui->huntKey);
                    ui->huntOptions = false;
                } else if (i == 1) {
                    ui->huntConfirm = HC_DELETE;
                    ui->overlay = PD_OVERLAY_HUNT_CONFIRM;
                }
                break;
            }
        } else if (id == HIT_NO || id == HIT_SCRIM) {
            ui->overlay = PD_OVERLAY_NONE;
        }
        return true;
    }
    if (ui->overlay == PD_OVERLAY_HUNT_CONFIRM) {
        if (id == HIT_YES) {
            if (ui->huntConfirm == HC_FOUND && active) pd_hunts_mark_found(hs, h.id, now);
            else if (ui->huntConfirm == HC_DELETE) pd_hunts_delete(hs, ui->huntKey);
            ui->overlay = PD_OVERLAY_NONE;
        } else if (id == HIT_NO || id == HIT_SCRIM) {
            ui->overlay = PD_OVERLAY_NONE;
        }
        return true;
    }
    if (ui->overlay != PD_OVERLAY_NONE || ui->tab != PD_TAB_HUNT) return false;
    switch (id) {
    case HIT_HUNT_START: pick(ui, HP_START); return true;
    case HIT_HUNT_PLUS: if (active) pd_hunts_add(hs, h.step); return true;
    case HIT_HUNT_MINUS: if (active) pd_hunts_add(hs, -h.step); return true;
    case HIT_HUNT_TARGET: if (active) pick(ui, HP_TARGET); return true;
    case HIT_HUNT_FOUND:
        if (active) {
            ui->huntConfirm = HC_FOUND;
            ui->overlay = PD_OVERLAY_HUNT_CONFIRM;
        }
        return true;
    case HIT_HUNT_OPTIONS:
    case HIT_HUNT_PHASES:
        ui->huntOptions = true;
        ui->huntScroll = 0;
        return true;
    case HIT_HUNT_BACK: ui->huntOptions = false; return true;
    case HIT_HUNT_LOAD: ui->action = PD_ACTION_LOAD_STATE; return true;
    case HIT_HUNT_RESTART: ui->overlay = PD_OVERLAY_CONFIRM_RESTART; return true;
    default: break;
    }
    if (id < HIT_HUNT_ROW || id >= HIT_HUNT_ROW + rowCount) return false;
    int i = id - HIT_HUNT_ROW;
    switch (rows[i].kind) {
    case R_TARGET: pick(ui, HP_TARGET); break;
    case R_METHOD: pick(ui, HP_METHOD); break;
    case R_ODDS: pick(ui, HP_ODDS); break;
    case R_COUNT: pick(ui, HP_COUNT); break;
    case R_STEP: pick(ui, HP_STEP); break;
    case R_HOLD:
        if (active) pd_hunts_hold(hs, h.id);
        ui->huntOptions = false;
        break;
    case R_NEW: pick(ui, HP_START); break;
    case R_EARLIER:
        ui->huntKey = rows[i].key;
        pick(ui, HP_EARLIER);
        break;
    case R_PHASE: break;
    }
    return true;
}

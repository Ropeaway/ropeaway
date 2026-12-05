// SPDX-License-Identifier: GPL-3.0-or-later
// Mystery Dungeon's own tabs (upstream's PmdScreens.kt), for Red Rescue Team and the Explorers games: TEAM, DUNGEON, JOBS and ITEMS in the
// game's look. Every colour is upstream's, sampled off the game's menus headless: navy windows in a periwinkle frame,
// text white with a black shadow, names yellow, moves green, the HP bar green over orange as the floor's top line draws
// it. The faces are the game's own, rebuilt from the player's cart (pd_pmd.c). The tabs take the places of PARTY (TEAM),
// MAP (DUNGEON), BAG (ITEMS) and MISSIONS (JOBS), so TAB BAR's picks carry over.
#include <stdio.h>
#include <string.h>

#include "pd_pmd.h"
#include "pd_ui_internal.h"

#define LINE 13
#define GAP 4
#define PAD 3

static const struct pd_layer FRAME[] = { { 0xADC6E7, 1 }, { 0x6384FF, 3 }, { 0x4A21FF, 1 } };
#define FRAME_N 3
#define FRAME_W 5
#define FILL 0x214A6B
#define TEXT 0xFFFFFF
#define SHADOW 0x000000
#define NAME 0xFFFF00
#define MOVE 0x5AFF5A
#define MUTED 0xA5B5CE
#define HP 0x5AFF5A
#define HP_LOST 0xFF845A
#define BAR_LINE 0x424242
#define LABEL 0xA5DE00 // the floor's label colour: levels, section titles
#define BACK_TOP 0x0E1E30
#define BACK_BOTTOM 0x1B3550
#define MAP_FLOOR 0x6384FF
#define MAP_EDGE 0xADC6E7
#define MAP_LIQUID 0x3A5FC0
#define MAP_REVEALED 0x41566E
#define MAP_STAIRS 0xFFFFFF

bool ui_pmd_game(const struct pd_ui* ui, const struct pd_game* g) { return ui && ui->pmd && g && g->kind == PD_GAME_PMD; }

bool ui_pmd_tab_available(const struct pd_ui* ui, enum pd_tab t) {
    switch (t) {
    case PD_TAB_PARTY: case PD_TAB_MAP: case PD_TAB_BAG: case PD_TAB_MISSIONS: case PD_TAB_SETTINGS: return true;
    case PD_TAB_STATES: return ui->hostHasStates;
    case PD_TAB_ACHIEVEMENTS: return ui->achievements != NULL;
    default: return false;
    }
}

const char* ui_pmd_tab_label(enum pd_tab t) {
    switch (t) {
    case PD_TAB_PARTY: return "TEAM";
    case PD_TAB_MAP: return "DUNGEON";
    case PD_TAB_BAG: return "ITEMS";
    case PD_TAB_MISSIONS: return "JOBS";
    default: return NULL;
    }
}

static int scroll_index(enum pd_tab t) {
    return t == PD_TAB_PARTY ? 0 : t == PD_TAB_MAP ? 1 : t == PD_TAB_BAG ? 2 : t == PD_TAB_MISSIONS ? 3 : -1;
}

int* ui_pmd_scroll(struct pd_ui* ui) {
    int i = scroll_index(ui->tab);
    return i >= 0 ? &ui->pmdScroll[i] : NULL;
}

static uint32_t mix(uint32_t a, uint32_t b, int t, int n) {
    if (n <= 0) return a;
    int r = (int) (a >> 16 & 255) + ((int) (b >> 16 & 255) - (int) (a >> 16 & 255)) * t / n;
    int g = (int) (a >> 8 & 255) + ((int) (b >> 8 & 255) - (int) (a >> 8 & 255)) * t / n;
    int bl = (int) (a & 255) + ((int) (b & 255) - (int) (a & 255)) * t / n;
    return (uint32_t) (r << 16 | g << 8 | bl);
}

// The game's night-blue under the windows, top to bottom.
static void backdrop(struct pd_canvas* c) {
    for (int y = 0; y < c->h; y++) pd_fill(c, 0, y, c->w, 1, mix(BACK_TOP, BACK_BOTTOM, y, c->h - 1));
}

// One of the game's windows; returns the inset to its content.
static int window(struct pd_canvas* c, int x, int y, int w, int h) {
    return pd_layered_box(c, x, y, w, h, 3, FRAME, FRAME_N, FILL) + PAD;
}

static void line(struct pd_canvas* c, int x, int y, int w, const char* s, uint32_t color) {
    pd_text_fit(c, x, y, w, s, color, SHADOW);
}

// A label on the left and its value on the right.
static void stat(struct pd_canvas* c, int x, int y, int w, const char* label, const char* value) {
    int vw = pd_text_width(value);
    pd_text_fit(c, x, y, w - vw - 4, pd_tr(label), TEXT, SHADOW);
    pd_text(c, x + w - vw, y, value, TEXT, SHADOW);
}

// A bar like the floor's HP bar: left of max in fill, the rest in lost, in its dark line; a sliver stays for any HP left.
static void bar(struct pd_canvas* c, int x, int y, int w, int h, int left, int max) {
    pd_fill(c, x, y, w, h, BAR_LINE);
    pd_fill(c, x + 1, y + 1, w - 2, h - 2, HP_LOST);
    int f = max <= 0 || left <= 0 ? 0 : left >= max ? w - 2 : (w - 2) * left / max;
    if (left > 0 && f < 1) f = 1;
    pd_fill(c, x + 1, y + 1, f, h - 2, HP);
}

// species' face from the player's cart, in a small frame of its own; the frame alone where the game has none.
static void portrait(struct pd_canvas* c, int x, int y, int species) {
    static const struct pd_layer FACE_FRAME[] = { { 0xADC6E7, 1 }, { 0x4A21FF, 1 } };
    int f = pd_layered_box(c, x, y, PD_PMD_FACE + 4, PD_PMD_FACE + 4, 2, FACE_FRAME, 2, FILL);
    const uint32_t* face = pd_pmd_face(species);
    if (!face) return;
    for (int py = 0; py < PD_PMD_FACE; py++) {
        int cy = y + f + py;
        if (cy < c->cy0 || cy >= c->cy1) continue;
        for (int px = 0; px < PD_PMD_FACE; px++) {
            int cx = x + f + px;
            if (cx >= c->cx0 && cx < c->cx1) c->px[cy * c->w + cx] = face[py * PD_PMD_FACE + px];
        }
    }
}

// A scrolled list's frame: clip to [top, top + view), the scroll clamped by the last draw's total; the content starts
// at the returned y. finish() puts the clip back and draws the rail.
struct list {
    int x, w, top, view, cx0, cy0, cx1, cy1, *scroll, *total;
};
static int list_begin(struct pd_ui* ui, struct pd_canvas* c, struct list* l, int x, int top, int w, int view, int* total) {
    l->x = x, l->w = w, l->top = top, l->view = view, l->total = total;
    l->scroll = ui_pmd_scroll(ui);
    *l->scroll = ui_clamp_scroll(*l->scroll, *total, view);
    ui_add_scroll_hit(ui, x, top, w, view, HIT_PMD_LIST);
    l->cx0 = c->cx0, l->cy0 = c->cy0, l->cx1 = c->cx1, l->cy1 = c->cy1;
    pd_clip(c, x, top, w, view);
    return top - *l->scroll;
}
static void list_end(struct pd_ui* ui, struct pd_canvas* c, struct list* l, int bottom) {
    c->cx0 = l->cx0, c->cy0 = l->cy0, c->cx1 = l->cx1, c->cy1 = l->cy1;
    *l->total = bottom + *l->scroll - l->top;
    if (*l->total > l->view)
        ui_scroll_rail(ui, c, l->x + l->w - SCROLL_BAR_W, l->top + 2, SCROLL_BAR_W, l->view - 4, *l->scroll, *l->total, l->view);
}

// ---- TEAM ----

// One member's window, the game's team summary: the face, the name in yellow, the species and level, HP (the bar as
// on a floor), then its moves in green with their PP; belly, IQ and what it holds along the bottom.
static int member(struct pd_canvas* c, int x, int y, int w, const struct pd_pmd_member* m, bool inDungeon) {
    const int h = 2 * FRAME_W + 2 * PAD + 4 * LINE + 6 + LINE;
    int in = window(c, x, y, w, h);
    int ix = x + in, iy = y + in - 3, iw = w - 2 * in;
    portrait(c, ix, y + in, m->species);
    int ax = ix + PD_PMD_FACE + 10, aw = (iw - PD_PMD_FACE - 10) * 9 / 20;
    int bx = ax + aw + 8, bw = ix + iw - bx;
    const char* species = pd_pmd_species(m->species);
    line(c, ax, iy, aw, *m->name ? m->name : species, NAME);
    line(c, ax, iy + LINE, aw, species, TEXT);
    char buf[48];
    snprintf(buf, sizeof buf, "%s %d", pd_tr("Lv"), m->level);
    line(c, ax, iy + 2 * LINE, aw, buf, LABEL);
    snprintf(buf, sizeof buf, "%d/%d", m->hp, m->maxHp);
    stat(c, ax, iy + 3 * LINE, aw, "HP", buf);
    bar(c, ax, iy + 4 * LINE + 2, aw, 4, m->hp, m->maxHp);
    // PP as the game's move list prints it (22/22). Out of a dungeon the game keeps none: they're full on the way in.
    for (int k = 0; k < 4; k++) {
        if (!m->moves[k]) continue;
        int full = pd_pmd_move_pp(m->moves[k]);
        char pp[16];
        snprintf(pp, sizeof pp, full > 0 ? "%d/%d" : "%d", inDungeon ? m->pp[k] : full, full);
        int pw = pd_text_width(pp);
        line(c, bx, iy + k * LINE, bw - pw - 4, pd_pmd_move(m->moves[k]), MOVE);
        pd_text(c, bx + bw - pw, iy + k * LINE, pp, TEXT, SHADOW);
    }
    // The bottom line: BELLY (in a dungeon), IQ, HELD ITEM.
    int ly = iy + 4 * LINE + 8, lx = ix;
    if (m->hasBelly) {
        snprintf(buf, sizeof buf, "%s %d/%d", pd_tr("BELLY"), m->belly, m->bellyMax);
        lx += pd_text(c, lx, ly, buf, TEXT, SHADOW) + 10;
    }
    snprintf(buf, sizeof buf, "%s %d", pd_tr("IQ"), m->iq);
    lx += pd_text(c, lx, ly, buf, TEXT, SHADOW) + 10;
    const char* held = m->held ? pd_pmd_item(m->held) : pd_tr("NONE");
    lx += pd_text(c, lx, ly, pd_tr("HELD ITEM"), MUTED, SHADOW) + 4;
    line(c, lx, ly, ix + iw - lx, held, TEXT);
    return h;
}

static void team_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_pmd_state* s) {
    static int total;
    int x = MARGIN, w = c->w - 2 * MARGIN, top = CONTENT_Y, view = c->h - CONTENT_Y - MARGIN;
    if (!s->count) {
        ui_notice(c, "TEAM", "Waiting for the game...", "");
        return;
    }
    bool rail = total > view;
    struct list l;
    int y = list_begin(ui, c, &l, x, top, w, view, &total);
    for (int i = 0; i < s->count; i++) y += member(c, x, y, w - (rail ? SCROLL_BAR_W + 2 : 0), &s->team[i], pd_pmd_in_dungeon(s)) + GAP;
    list_end(ui, c, &l, y - GAP);
}

// ---- DUNGEON ----

// The floor the team has seen, fitted to its box: only the part that's been seen (its bounding box, padded), each tile a
// square; the stairs (once a seen tile), the leader in yellow and the partners in green, like the game's own map dots.
static void floor_map(struct pd_canvas* c, const struct pd_pmd_state* s, int x, int y, int w, int h) {
    const int W = PD_PMD_MAP_W, H = PD_PMD_MAP_H;
    int x0 = W, y0 = H, x1 = -1, y1 = -1;
    for (int ty = 0; ty < H; ty++)
        for (int tx = 0; tx < W; tx++)
            if (s->map[ty * W + tx] != PD_PMD_UNSEEN) {
                if (tx < x0) x0 = tx;
                if (tx > x1) x1 = tx;
                if (ty < y0) y0 = ty;
                if (ty > y1) y1 = ty;
            }
    if (x1 < 0) {
        pd_text_wrap(c, x + 4, y + h / 2 - LINE, w - 8, LINE, 3, pd_tr("Walk the floor to fill in its map."), TEXT, SHADOW);
        return;
    }
    x0 = x0 - 2 < 0 ? 0 : x0 - 2, y0 = y0 - 2 < 0 ? 0 : y0 - 2;
    x1 = x1 + 2 >= W ? W - 1 : x1 + 2, y1 = y1 + 2 >= H ? H - 1 : y1 + 2;
    int cols = x1 - x0 + 1, rows = y1 - y0 + 1;
    int cell = w / cols < h / rows ? w / cols : h / rows;
    if (cell < 1) cell = 1;
    int ox = x + (w - cell * cols) / 2, oy = y + (h - cell * rows) / 2;
    int edge = cell / 6 > 1 ? cell / 6 : 1;
#define SEEN(tx, ty) ((tx) >= 0 && (tx) < W && (ty) >= 0 && (ty) < H && (s->map[(ty) * W + (tx)] == PD_PMD_FLOOR || s->map[(ty) * W + (tx)] == PD_PMD_LIQUID))
    for (int ty = y0; ty <= y1; ty++)
        for (int tx = x0; tx <= x1; tx++) {
            int t = s->map[ty * W + tx];
            if (t == PD_PMD_UNSEEN) continue;
            int px = ox + (tx - x0) * cell, py = oy + (ty - y0) * cell;
            pd_fill(c, px, py, cell, cell, t == PD_PMD_FLOOR ? MAP_FLOOR : t == PD_PMD_LIQUID ? MAP_LIQUID : MAP_REVEALED);
            if (t == PD_PMD_REVEALED) continue;
            // The rooms' outline, like the game's map: a light line where seen floor meets what isn't.
            if (!SEEN(tx, ty - 1)) pd_fill(c, px, py, cell, edge, MAP_EDGE);
            if (!SEEN(tx, ty + 1)) pd_fill(c, px, py + cell - edge, cell, edge, MAP_EDGE);
            if (!SEEN(tx - 1, ty)) pd_fill(c, px, py, edge, cell, MAP_EDGE);
            if (!SEEN(tx + 1, ty)) pd_fill(c, px + cell - edge, py, edge, cell, MAP_EDGE);
        }
#undef SEEN
    if (s->hasStairs && s->stairsX >= x0 && s->stairsX <= x1 && s->stairsY >= y0 && s->stairsY <= y1 &&
        s->map[s->stairsY * W + s->stairsX] != PD_PMD_UNSEEN) {
        // The stairs: three steps, a small staircase in white.
        int px = ox + (s->stairsX - x0) * cell, py = oy + (s->stairsY - y0) * cell, st = cell / 4 > 0 ? cell / 4 : 1;
        for (int k = 0; k < 3; k++) pd_fill(c, px + st * k + st / 2, py + st * (2 - k) + st / 2, st, st * (k + 1), MAP_STAIRS);
    }
    // Partners first, so the leader's dot is on top where they stand together.
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < s->count; i++) {
            bool lead = i == s->leader;
            if (lead != (pass == 1)) continue;
            int tx = s->spotX[i], ty = s->spotY[i];
            if (tx < x0 || tx > x1 || ty < y0 || ty > y1) continue;
            int px = ox + (tx - x0) * cell, py = oy + (ty - y0) * cell, d = cell * 6 / 10 > 2 ? cell * 6 / 10 : 2;
            int o = (cell - d) / 2;
            pd_fill(c, px + o + 1, py + o + 1, d, d, SHADOW);
            pd_fill(c, px + o, py + o, d, d, lead ? NAME : MOVE);
        }
}

static void dungeon_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_pmd_state* s) {
    int x = MARGIN, w = c->w - 2 * MARGIN, y = CONTENT_Y;
    bool in = pd_pmd_in_dungeon(s);
    // The floor's banner ("Tiny Woods B2F"), else the team's name.
    char title[64];
    if (in) pd_pmd_floor_name(s->dungeon, s->floor, title, sizeof title);
    else snprintf(title, sizeof title, "%s", *s->teamName ? s->teamName : pd_tr("RESCUE TEAM"));
    int bh = 2 * FRAME_W + LINE + 6;
    window(c, x, y, w, bh);
    pd_text_fit(c, x + (w - pd_text_width(title)) / 2 > x + 8 ? x + (w - pd_text_width(title)) / 2 : x + 8,
                pd_text_y(y, bh), w - 16, title, TEXT, SHADOW);
    y += bh + GAP;
    int h = c->h - MARGIN - y, mw = (w - GAP) * 7 / 12, sw = w - GAP - mw;
    int mi = window(c, x, y, mw, h);
    if (in) floor_map(c, s, x + mi, y + mi, mw - 2 * mi, h - 2 * mi);
    else {
        pd_text_fit(c, x + mi + 2, y + h / 2 - LINE - 4, mw - 2 * mi - 4, pd_tr("Not in a dungeon"), NAME, SHADOW);
        pd_text_wrap(c, x + mi + 2, y + h / 2 + 2, mw - 2 * mi - 4, LINE, 3, pd_tr("The floor map shows here in a dungeon."),
                     TEXT, SHADOW);
    }
    // The game's menu window: HP and belly for each member in a dungeon, else the team's points and savings; then money
    // and play time, and in a dungeon what the team carries.
    int sx = x + mw + GAP, si = window(c, sx, y, sw, h);
    static int total;
    bool rail = total > h - 2 * si;
    struct list l;
    int iw = sw - 2 * si - (rail ? SCROLL_BAR_W + 2 : 0), ix = sx + si;
    int ly = list_begin(ui, c, &l, ix, y + si, sw - 2 * si, h - 2 * si, &total) - 3;
    char buf[48];
    if (in) {
        for (int i = 0; i < s->count; i++) {
            const struct pd_pmd_member* m = &s->team[i];
            snprintf(buf, sizeof buf, "%d/%d", m->hp, m->maxHp);
            int vw = pd_text_width(buf);
            line(c, ix, ly, iw - vw - 4, *m->name ? m->name : pd_pmd_species(m->species), NAME);
            pd_text(c, ix + iw - vw, ly, buf, TEXT, SHADOW);
            bar(c, ix, ly + LINE + 1, iw, 3, m->hp, m->maxHp);
            snprintf(buf, sizeof buf, "%d/%d", m->belly, m->bellyMax);
            stat(c, ix, ly + LINE + 4, iw, "BELLY", buf);
            ly += 2 * LINE + 8;
        }
    } else {
        if (s->hasRank) {
            snprintf(buf, sizeof buf, "%d", s->rankPoints);
            stat(c, ix, ly, iw, "RANK POINTS", buf);
            ly += LINE;
        }
        snprintf(buf, sizeof buf, "%u", (unsigned) s->savings);
        stat(c, ix, ly, iw, "SAVINGS", buf);
        ly += LINE;
    }
    snprintf(buf, sizeof buf, "%u", (unsigned) s->money);
    stat(c, ix, ly, iw, "MONEY", buf);
    pd_pmd_play_time(s->playSeconds, buf, sizeof buf);
    stat(c, ix, ly + LINE, iw, "PLAY TIME", buf);
    ly += 2 * LINE;
    if (in && s->itemCount) {
        ly += 4;
        pd_text(c, ix, ly, pd_tr("ITEMS"), MUTED, SHADOW);
        ly += LINE;
        for (int i = 0; i < s->itemCount; i++, ly += LINE) line(c, ix, ly, iw, pd_pmd_item(s->items[i].id), TEXT);
    }
    list_end(ui, c, &l, ly + 3);
}

// ---- JOBS ----

// One job in two lines under a line in the frame's colour: the client (yellow) and where, then what it asks (green) and
// the reward in the game's words (Money + ??: its item stays the game's surprise).
static int job_row(struct pd_canvas* c, int x, int y, int w, const struct pd_pmd_job* j) {
    pd_fill(c, x, y + 1, w, 1, 0x6384FF);
    y += 3;
    char where[64], asks[80], reward[64];
    pd_pmd_floor_name(j->dungeon, j->floor, where, sizeof where);
    if (!*where) snprintf(where, sizeof where, "?");
    pd_pmd_job_asks(j, asks, sizeof asks);
    pd_pmd_job_reward(j, reward, sizeof reward);
    int ww = pd_text_width(where), rw = pd_text_width(reward);
    if (ww > w / 2) ww = w / 2;
    if (rw > w / 2) rw = w / 2;
    line(c, x, y, w - ww - 6, pd_pmd_species(j->client), NAME);
    line(c, x + w - ww, y, ww, where, TEXT);
    line(c, x, y + LINE, w - rw - 6, asks, MOVE);
    line(c, x + w - rw, y + LINE, rw, reward, TEXT);
    return 3 + 2 * LINE + 2;
}

// A section's title, with what it says when it has nothing beside it.
static int jobs_title(struct pd_canvas* c, int x, int y, int w, const char* title, const char* empty) {
    pd_text_fit(c, x, y, w, pd_tr(title), LABEL, SHADOW);
    if (empty) pd_text_right(c, x + w, y, pd_tr(empty), MUTED, SHADOW);
    return LINE + 1;
}

static void jobs_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_pmd_state* s) {
    int x = MARGIN, w = c->w - 2 * MARGIN, y = CONTENT_Y, h = c->h - MARGIN - y;
    int in = window(c, x, y, w, h);
    static int total;
    bool rail = total > h - 2 * in;
    struct list l;
    int ix = x + in, iw = w - 2 * in - (rail ? SCROLL_BAR_W + 2 : 0);
    int ly = list_begin(ui, c, &l, ix, y + in, w - 2 * in, h - 2 * in, &total) - 3;
    ly += jobs_title(c, ix, ly, iw, "JOB LIST", s->jobCount ? NULL : "No jobs taken");
    for (int i = 0; i < s->jobCount; i++) ly += job_row(c, ix, ly, iw, &s->jobs[i]);
    ly += 6;
    ly += jobs_title(c, ix, ly, iw, "BULLETIN BOARD", s->boardCount ? NULL : "Nothing posted");
    for (int i = 0; i < s->boardCount; i++) ly += job_row(c, ix, ly, iw, &s->board[i]);
    // Explorers of Sky's second board (Red has none).
    if (s->hasOutlaws) {
        ly += 6;
        ly += jobs_title(c, ix, ly, iw, "OUTLAW BOARD", s->outlawCount ? NULL : "Nothing posted");
        for (int i = 0; i < s->outlawCount; i++) ly += job_row(c, ix, ly, iw, &s->outlaws[i]);
    }
    list_end(ui, c, &l, ly + 3);
}

// ---- ITEMS ----

// The toolbox as the game lists it, a name and a count a row, with the money and the savings over it.
static void items_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_pmd_state* s) {
    int x = MARGIN, w = c->w - 2 * MARGIN, y = CONTENT_Y, h = c->h - MARGIN - y;
    int in = window(c, x, y, w, h);
    static int total;
    bool rail = total > h - 2 * in;
    struct list l;
    int ix = x + in, iw = w - 2 * in - (rail ? SCROLL_BAR_W + 2 : 0);
    int ly = list_begin(ui, c, &l, ix, y + in, w - 2 * in, h - 2 * in, &total) - 3;
    char buf[48];
    snprintf(buf, sizeof buf, "%u", (unsigned) s->money);
    stat(c, ix, ly, iw / 2 - 8, "MONEY", buf);
    snprintf(buf, sizeof buf, "%u", (unsigned) s->savings);
    stat(c, ix + iw / 2 + 8, ly, iw - iw / 2 - 8, "SAVINGS", buf);
    ly += LINE + 2;
    pd_fill(c, ix, ly + 1, iw, 1, 0x6384FF);
    ly += 4;
    snprintf(buf, sizeof buf, "%d/%d", s->itemCount, s->itemCap ? s->itemCap : PD_PMD_RED_ITEMS);
    pd_text_fit(c, ix, ly, iw - pd_text_width(buf) - 6, pd_tr("ITEMS"), LABEL, SHADOW);
    pd_text_right(c, ix + iw, ly, buf, MUTED, SHADOW);
    ly += LINE + 1;
    if (!s->itemCount) {
        pd_text(c, ix, ly, pd_tr("NONE"), MUTED, SHADOW);
        ly += LINE;
    }
    for (int i = 0; i < s->itemCount; i++, ly += LINE) {
        // Sticks and the like come in a pile: the game shows how many.
        char n[16] = "";
        if (s->items[i].count > 1) snprintf(n, sizeof n, "%d", s->items[i].count);
        int nw = pd_text_width(n);
        line(c, ix, ly, iw - nw - 6, pd_pmd_item(s->items[i].id), TEXT);
        if (*n) pd_text(c, ix + iw - nw, ly, n, TEXT, SHADOW);
    }
    list_end(ui, c, &l, ly + 3);
}

void pd_ui_pmd_tab(struct pd_ui* ui, struct pd_canvas* c) { ui_pmd_tab(ui, c); }
int* pd_ui_pmd_scroll(struct pd_ui* ui) { return ui_pmd_scroll(ui); }

void ui_pmd_tab(struct pd_ui* ui, struct pd_canvas* c) {
    const struct pd_pmd_state* s = ui->pmd;
    backdrop(c);
    if (!s || !s->valid) {
        ui_notice(c, ui_tab_label(ui->tab), "Waiting for the game...", "");
        return;
    }
    switch (ui->tab) {
    case PD_TAB_MAP: dungeon_tab(ui, c, s); break;
    case PD_TAB_MISSIONS: jobs_tab(ui, c, s); break;
    case PD_TAB_BAG: items_tab(ui, c, s); break;
    default: team_tab(ui, c, s); break;
    }
}

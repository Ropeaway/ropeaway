#include "pd_tips.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_canvas.h"
#include "pd_font.h"
#include "pd_icons_gen.h"
#include "pd_style.h"

static const char* const KEYS[PD_TIPS] = { "zoom", "expand", "quick_menu", "hud", "pc",
                                           "auto_run", "wild", "reusable_tms", "fly", "ds_triggers" };

const char* pd_tip_key(int tip) { return tip >= 0 && tip < PD_TIPS ? KEYS[tip] : ""; }

int pd_tip_of_key(const char* key) {
    for (int i = 0; key && i < PD_TIPS; i++)
        if (!strcmp(key, KEYS[i])) return i;
    return -1;
}

bool pd_tip_generic(int tip) { return tip >= PD_TIP_ZOOM && tip <= PD_TIP_PC; }
bool pd_tip_early(int tip) { return tip == PD_TIP_DS_TRIGGERS; }

void pd_tips_init(struct pd_tips* t, pd_tip_available_fn available, void* ctx) {
    memset(t, 0, sizeof *t);
    for (int i = 0; i < PD_TIPS; i++) {
        t->records[i].lastShownAt = -1;
        t->moments[i] = -1;
    }
    t->lastClosedAt = -1;
    t->current = -1;
    t->enabled = true;
    t->available = available;
    t->ctx = ctx;
}

bool pd_tips_load(struct pd_tips* t, const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return false;
    char line[160];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        const char* v = eq + 1;
        if (!strcmp(line, "field")) t->fieldMs = atoll(v);
        else if (!strcmp(line, "closed")) t->lastClosedAt = atoll(v);
        else {
            int tip = pd_tip_of_key(line);
            int shows = 0, done = 0;
            long long last = -1;
            if (tip >= 0 && sscanf(v, "%d,%lld,%d", &shows, &last, &done) == 3) {
                t->records[tip].shows = shows < 0 ? 0 : shows;
                t->records[tip].lastShownAt = last;
                t->records[tip].done = done != 0;
            }
        }
    }
    fclose(f);
    if (t->fieldMs < 0) t->fieldMs = 0;
    return true;
}

bool pd_tips_save(struct pd_tips* t, const char* path) {
    char tmp[1100];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE* f = fopen(tmp, "w");
    if (!f) return false;
    fprintf(f, "# Feature tips: field play time (ms), when the last card went away, and per tip shows,last,done\n");
    fprintf(f, "field=%lld\nclosed=%lld\n", t->fieldMs, t->lastClosedAt);
    for (int i = 0; i < PD_TIPS; i++) {
        const struct pd_tip_record* r = &t->records[i];
        if (r->shows || r->done) fprintf(f, "%s=%d,%lld,%d\n", KEYS[i], r->shows, r->lastShownAt, r->done ? 1 : 0);
    }
    bool ok = fclose(f) == 0;
    if (ok) {
        remove(path); // Windows' rename won't replace
        ok = rename(tmp, path) == 0;
    }
    if (ok) t->dirty = false;
    return ok;
}

static void close_tip(struct pd_tips* t, int tip) {
    if (t->current != tip) return;
    t->current = -1;
    t->calmMs = 0;
    t->lastClosedAt = t->fieldMs;
    t->dirty = true;
}

void pd_tips_set_enabled(struct pd_tips* t, bool on) {
    t->enabled = on;
    if (!on && t->current >= 0) close_tip(t, t->current);
}

static bool done(const struct pd_tips* t, int tip) { return t->records[tip].done; }

static bool can_show_again(const struct pd_tips* t, int tip) {
    const struct pd_tip_record* r = &t->records[tip];
    return r->shows < PD_TIP_MAX_SHOWS && (r->lastShownAt < 0 || t->fieldMs - r->lastShownAt >= PD_TIP_AGAIN_AFTER);
}

static bool ready(const struct pd_tips* t, int tip) {
    return !done(t, tip) && can_show_again(t, tip) && t->available && t->available(tip, t->ctx);
}

// The oldest fresh moment whose tip is ready ([early]: early tips only), or -1.
static int oldest_moment(const struct pd_tips* t, bool earlyOnly) {
    int best = -1;
    for (int i = 0; i < PD_TIPS; i++) {
        if (t->moments[i] < 0 || (earlyOnly && !pd_tip_early(i))) continue;
        if (!ready(t, i)) continue;
        if (best < 0 || t->moments[i] < t->moments[best]) best = i;
    }
    return best;
}

int pd_tips_next(struct pd_tips* t) {
    for (int i = 0; i < PD_TIPS; i++)
        if (t->moments[i] >= 0 && (t->fieldMs - t->moments[i] > PD_TIP_MOMENT_TTL || done(t, i))) t->moments[i] = -1;
    // An early tip's moment: no half hour first, no gap after another card.
    if (t->sessionMs >= PD_TIP_EARLY_SETTLE) {
        int early = oldest_moment(t, true);
        if (early >= 0) return early;
    }
    if (t->fieldMs < PD_TIP_FIRST_AFTER || t->sessionMs < PD_TIP_SESSION_SETTLE) return -1;
    if (t->lastClosedAt >= 0 && t->fieldMs - t->lastClosedAt < PD_TIP_GAP) return -1;
    int moment = oldest_moment(t, false);
    if (moment >= 0) return moment;
    for (int i = 0; i < PD_TIPS; i++)
        if (pd_tip_generic(i) && ready(t, i)) return i;
    return -1;
}

int pd_tips_tick(struct pd_tips* t, long long dtMs, bool onField, bool calm) {
    if (!onField || dtMs <= 0) {
        t->calmMs = 0;
        return -1;
    }
    t->fieldMs += dtMs;
    t->sessionMs += dtMs;
    t->calmMs = calm ? t->calmMs + dtMs : 0;
    if (t->current < 0 && t->enabled && t->calmMs >= PD_TIP_CALM_MS) {
        int tip = pd_tips_next(t);
        if (tip >= 0) {
            t->moments[tip] = -1;
            t->records[tip].shows++;
            t->records[tip].lastShownAt = t->fieldMs;
            t->current = tip;
            t->dirty = true;
            return tip;
        }
    }
    return -1;
}

void pd_tips_moment(struct pd_tips* t, int tip) {
    if (tip >= 0 && tip < PD_TIPS && !done(t, tip)) t->moments[tip] = t->fieldMs;
}

void pd_tips_used(struct pd_tips* t, int tip) {
    if (tip < 0 || tip >= PD_TIPS || done(t, tip)) return;
    t->records[tip].done = true;
    t->dirty = true;
    if (t->current == tip) close_tip(t, tip);
}

void pd_tips_answered(struct pd_tips* t, int tip) {
    if (tip < 0 || tip >= PD_TIPS) return;
    t->records[tip].done = true;
    t->dirty = true;
    close_tip(t, tip);
}

void pd_tips_timed_out(struct pd_tips* t, int tip) { close_tip(t, tip); }

void pd_tip_moments_init(struct pd_tip_moments* m) { memset(m, 0, sizeof *m); }

void pd_tip_moments_walk(struct pd_tip_moments* m, struct pd_tips* t, bool walking, bool bHeld, bool autoRun) {
    if (autoRun || !walking) return;
    m->walkFrames++;
    if (bHeld) m->runFrames++;
    if (m->walkFrames >= 60 * 60) {
        // Most of a minute's walking run with B held: AUTO-RUN would save the thumb.
        if (m->runFrames * 10 >= m->walkFrames * 6) pd_tips_moment(t, PD_TIP_AUTO_RUN);
        m->walkFrames = m->runFrames = 0;
    }
}

void pd_tip_moments_battle(struct pd_tip_moments* m, struct pd_tips* t, bool inBattle, bool trainer) {
    if (inBattle) {
        if (!m->inBattle) m->trainer = false;
        m->inBattle = true;
        if (trainer) m->trainer = true;
        return;
    }
    if (!m->inBattle) return;
    m->inBattle = false;
    if (m->trainer) return;
    if (m->wildCount == 3) {
        memmove(m->wildEnds, m->wildEnds + 1, 2 * sizeof m->wildEnds[0]);
        m->wildCount = 2;
    }
    m->wildEnds[m->wildCount++] = t->fieldMs;
    if (m->wildCount == 3 && m->wildEnds[2] - m->wildEnds[0] <= 3 * PD_TIP_MINUTE) {
        pd_tips_moment(t, PD_TIP_WILD);
        m->wildCount = 0;
    }
}

static int qty_of(const uint16_t* ids, const uint16_t* qty, int n, uint16_t id) {
    for (int i = 0; i < n; i++)
        if (ids[i] == id) return qty[i];
    return 0;
}

void pd_tip_moments_tms(struct pd_tip_moments* m, struct pd_tips* t, const uint16_t* ids, const uint16_t* qty, int n) {
    if (n > 128) n = 128;
    if (m->haveTms && m->tmCount > 0) {
        // Nothing new, nothing more of any, and one fewer in all: a TM taught a move and went.
        bool onlyFewer = true;
        int spent = 0;
        for (int i = 0; i < n && onlyFewer; i++) {
            bool known = false;
            for (int k = 0; k < m->tmCount; k++)
                if (m->tmIds[k] == ids[i]) known = true;
            if (!known) onlyFewer = false;
        }
        for (int k = 0; k < m->tmCount && onlyFewer; k++) {
            int now = qty_of(ids, qty, n, m->tmIds[k]);
            if (now > m->tmQty[k]) onlyFewer = false;
            spent += m->tmQty[k] - now;
        }
        if (onlyFewer && spent == 1) pd_tips_moment(t, PD_TIP_REUSABLE_TMS);
    }
    m->tmCount = n;
    memcpy(m->tmIds, ids, (size_t)n * sizeof ids[0]);
    memcpy(m->tmQty, qty, (size_t)n * sizeof qty[0]);
    m->haveTms = true;
}

void pd_tip_moments_map(struct pd_tip_moments* m, struct pd_tips* t, bool open) {
    if (m->mapWasOpen && !open) pd_tips_moment(t, PD_TIP_FLY);
    m->mapWasOpen = open;
}

static const struct pd_tip_text TEXTS[PD_TIPS] = {
    { "ZOOM OUT, LOOK AROUND", "With EXPAND you can see further than the game ever showed you.", "SHOW ME" },
    { "SEE MORE OF THE WORLD",
      "EXPAND draws the map past the game's edges, so the whole screen is the game. No black bars, nothing stretched.",
      "TURN ON" },
    { "EVERYTHING IN ONE PRESS",
      "The QUICK MENU opens the PC, flies, gets on your bike or saves a state without leaving the field.", "OPEN IT" },
    { "CLICK THE HUD", "Click a party icon for its summary, the minimap for the map, BAG to use an item.", "SHOW ME" },
    { "THE PC, FROM ANYWHERE", "Open your boxes from the BAG tab or the QUICK MENU. No walk back to town.", "OPEN PC" },
    { "NO NEED TO HOLD B", "AUTO-RUN makes you run on the field by itself. Hold B when you want to walk.", "TURN ON" },
    { "TIRED OF WILD BATTLES?", "Switch wild encounters off for a while. Fishing and story battles still happen.",
      "SWITCH OFF" },
    { "KEEP YOUR TMS", "With REUSABLE TMS a TM stays in your bag after it teaches a move.", "TURN ON" },
    { "FLY WITHOUT THE MENUS", "Pick a town you've been to and fly there: FLY on the MAP, or in the QUICK MENU.",
      "FLY NOW" },
    { "TRIGGERS IN DS GAMES",
      "A DS game on one screen keeps its touch screen out of the way. Your triggers bring it in and change how the two "
      "screens sit.",
      "SHOW ME" },
};

const struct pd_tip_text* pd_tip_text(int tip) { return tip >= 0 && tip < PD_TIPS ? &TEXTS[tip] : NULL; }

// A button face: the title window's, the list's fill while held; TRY IT's label in the values' red.
static void button(struct pd_canvas* c, int x, int y, int w, int h, const char* label, bool held, bool emphasis) {
    pd_title_box(c, x, y, w, h, held ? PD_LIST_FILL : PD_TITLE_FILL);
    int tw = pd_text_width(label);
    pd_text(c, x + (w - tw) / 2, pd_text_y(y, h), label, emphasis ? PD_VALUE : PD_TITLE_TEXT,
            emphasis ? PD_VALUE_SHADOW : PD_TITLE_SHADOW);
}

int pd_tip_card_draw(struct pd_canvas* c, const struct pd_tip_text* text, const char* badge, const char* noLabel,
                     float left, const char* const* keys, int keyCount, int maxW, int pressed,
                     struct pd_tip_card_hits* hits) {
    if (!text) return 0;
    if (!badge) badge = "TIP";
    if (!noLabel) noLabel = "NO THANKS";
    int w = c->w - 8;
    if (maxW > 0 && w > maxW) w = maxW;
    if (w < 180) w = c->w < 180 ? c->w : 180;
    const int lineH = 14, btnH = 20, logo = 32;
    int frame = 0; // the list window's frame, as pd_list_box draws it
    for (int i = 0; i < pd_cur->listCount; i++) frame += pd_cur->list[i].width;
    int inX = frame + 8, textX = inX + logo + 8, textW = w - textX - frame - 8;
    int bodyLines = pd_text_wrap(NULL, 0, 0, textW, lineH, 3, text->body, 0, 0);
    if (bodyLines < 1) bodyLines = 1;
    int keysH = keyCount > 0 ? 22 : 0;
    int textH = PD_FONT_HEIGHT + 2 + bodyLines * lineH + keysH;
    if (textH < logo) textH = logo;
    int h = frame + 6 + textH + 6 + btnH + 7 + 3 + 5 + frame;
    int x = (c->w - w) / 2, y = 4;
    pd_list_box(c, x, y, w, h);
    int top = y + frame + 6;
    ui_art_at(c, &PD_LOGO, x + inX, top + (textH > logo + 8 ? 4 : 0), 1);
    // TIP, then the feature's name.
    int bw = pd_text_width(badge) + 8;
    pd_round_rect(c, x + textX, top + 1, bw, 14, 3, PD_NEW_BADGE);
    pd_text(c, x + textX + 4, top - 1, badge, PD_BADGE_TEXT, PD_NO_SHADOW);
    pd_text_fit(c, x + textX + bw + 6, top, textW - bw - 6, text->title, PD_LABEL, PD_LABEL_SHADOW);
    int ty = top + PD_FONT_HEIGHT + 2;
    pd_text_wrap(c, x + textX, ty, textW, lineH, 3, text->body, PD_MUTED, PD_MUTED_SHADOW);
    ty += bodyLines * lineH;
    // The keys to try it with: a key cap, then what it does.
    int kx = x + textX;
    for (int k = 0; k < keyCount; k++) {
        const char* cap = keys[2 * k];
        const char* what = keys[2 * k + 1];
        if (!cap || !what) continue;
        int cw = pd_text_width(cap) + 10;
        pd_title_box(c, kx, ty + 3, cw, 18, PD_TITLE_FILL);
        pd_text(c, kx + 5, pd_text_y(ty + 3, 18), cap, PD_VALUE, PD_VALUE_SHADOW);
        kx += cw + 4;
        kx += pd_text(c, kx, pd_text_y(ty + 3, 18), what, PD_LABEL, PD_LABEL_SHADOW) + 12;
    }
    // NO THANKS and TRY IT at the bottom line's right end.
    int by = top + textH + 6;
    int tryW = pd_text_width(text->tryLabel) + 16, noW = pd_text_width(noLabel) + 16;
    int tryX = x + w - frame - 8 - tryW, noX = tryX - 6 - noW;
    button(c, noX, by, noW, btnH, noLabel, pressed == 1, false);
    button(c, tryX, by, tryW, btnH, text->tryLabel, pressed == 2, true);
    // How long it stays: it goes by itself (= later), so ignoring it is an answer too.
    int barY = by + btnH + 7, barX = x + frame + 8, barW = w - 2 * (frame + 8);
    if (left < 0) left = 0;
    if (left > 1) left = 1;
    pd_fill(c, barX, barY, barW, 3, PD_LIST_FILL);
    pd_fill(c, barX, barY, (int)(barW * left + 0.5f), 3, PD_MUTED);
    if (hits) {
        *hits = (struct pd_tip_card_hits){ x, y, w, h, noX, by, noW, btnH, tryX, by, tryW, btnH };
    }
    return h;
}

static bool inside(int px, int py, int x, int y, int w, int h) { return px >= x && py >= y && px < x + w && py < y + h; }

int pd_tip_card_hit(const struct pd_tip_card_hits* h, int x, int y) {
    if (!h || h->w <= 0) return 0;
    if (inside(x, y, h->noX, h->noY, h->noW, h->noH)) return 1;
    if (inside(x, y, h->tryX, h->tryY, h->tryW, h->tryH)) return 2;
    return inside(x, y, h->x, h->y, h->w, h->h) ? 3 : 0;
}

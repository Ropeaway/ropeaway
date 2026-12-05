// SPDX-License-Identifier: GPL-3.0-or-later
// Feature tips (pd_tips.c, the app's FeatureTips.kt / GameTips.kt / FeatureTip.kt): the scheduler's rules (half an hour
// first, a settled session, the gap, calm, moments first and while fresh, early moments, two shows an hour apart,
// answered or found means done), the tips file, the moments (AUTO-RUN, WILD, REUSABLE TMS, FLY), the TIPS setting and
// the card's buttons. PD_TIPS_SHOTS=<dir> writes the card as PNGs to look at.
#include "pd_settings.h"
#include "pd_tips.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "../3ds/desktop/pd_png.h"

#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool offered[PD_TIPS];
static bool available(int tip, void* ctx) {
    (void)ctx;
    return offered[tip];
}
static void offer_all(bool on) {
    for (int i = 0; i < PD_TIPS; i++) offered[i] = on;
}

// Plays [ms] of calm field in one-second steps; returns the first tip that came up, or -1.
static int play(struct pd_tips* t, long long ms) {
    int got = -1;
    for (long long done = 0; done < ms; done += 1000) {
        int tip = pd_tips_tick(t, 1000, true, true);
        if (tip >= 0 && got < 0) got = tip;
    }
    return got;
}

static void fresh(struct pd_tips* t) {
    offer_all(true);
    pd_tips_init(t, available, NULL);
    assert(t->enabled && t->current == -1);
}

static void test_first_half_hour(void) {
    struct pd_tips t;
    fresh(&t);
    // Nothing for the first half hour of field play.
    assert(play(&t, PD_TIP_FIRST_AFTER - 2000) < 0);
    // Then the first generic tip, in order.
    assert(play(&t, 5000) == PD_TIP_ZOOM);
    assert(t.current == PD_TIP_ZOOM);
    assert(t.records[PD_TIP_ZOOM].shows == 1);
    // Never another while one is up.
    assert(play(&t, 10 * PD_TIP_MINUTE) < 0);
}

static void test_off_field_and_calm(void) {
    struct pd_tips t;
    fresh(&t);
    // Menus and battles don't count as play time.
    for (int i = 0; i < 4000; i++) assert(pd_tips_tick(&t, 1000, false, false) < 0);
    assert(t.fieldMs == 0);
    // Field but never calm: time counts, no card.
    for (int i = 0; i < 40 * 60; i++) assert(pd_tips_tick(&t, 1000, true, false) < 0);
    assert(t.fieldMs == 40 * PD_TIP_MINUTE);
    // Calm under three seconds: still nothing.
    assert(pd_tips_tick(&t, 1000, true, true) < 0);
    assert(pd_tips_tick(&t, 1000, true, true) < 0);
    assert(pd_tips_tick(&t, 1000, true, true) == PD_TIP_ZOOM);
}

static void test_gap_and_answers(void) {
    struct pd_tips t;
    fresh(&t);
    assert(play(&t, PD_TIP_FIRST_AFTER + 5000) == PD_TIP_ZOOM);
    pd_tips_answered(&t, PD_TIP_ZOOM);
    assert(t.current == -1 && t.records[PD_TIP_ZOOM].done);
    // Five minutes before the next.
    assert(play(&t, PD_TIP_GAP - 5000) < 0);
    assert(play(&t, 10000) == PD_TIP_EXPAND);
    // Found by the player: the card goes away for good.
    pd_tips_used(&t, PD_TIP_EXPAND);
    assert(t.current == -1 && t.records[PD_TIP_EXPAND].done);
    // A tip the game doesn't have is skipped.
    offered[PD_TIP_QUICK_MENU] = false;
    assert(play(&t, PD_TIP_GAP + 5000) == PD_TIP_HUD);
    // TIPS off: the card goes, nothing more shows.
    pd_tips_set_enabled(&t, false);
    assert(t.current == -1);
    assert(play(&t, 60 * PD_TIP_MINUTE) < 0);
}

static void test_shows_again_once(void) {
    struct pd_tips t;
    fresh(&t);
    for (int i = 0; i < PD_TIPS; i++)
        if (i != PD_TIP_PC) offered[i] = false;
    assert(play(&t, PD_TIP_FIRST_AFTER + 5000) == PD_TIP_PC);
    pd_tips_timed_out(&t, PD_TIP_PC);
    assert(!t.records[PD_TIP_PC].done);
    // Not again within the hour.
    assert(play(&t, PD_TIP_AGAIN_AFTER - 10000) < 0);
    assert(play(&t, 20000) == PD_TIP_PC);
    pd_tips_timed_out(&t, PD_TIP_PC);
    // Twice is enough.
    assert(play(&t, 3 * PD_TIP_AGAIN_AFTER) < 0);
}

static void test_moments(void) {
    struct pd_tips t;
    fresh(&t);
    // A moment's tip comes before the generic ones.
    play(&t, PD_TIP_FIRST_AFTER - 60000);
    pd_tips_moment(&t, PD_TIP_WILD);
    assert(play(&t, 120000) == PD_TIP_WILD);
    pd_tips_answered(&t, PD_TIP_WILD);
    // A stale moment (over ten minutes old) is dropped.
    pd_tips_moment(&t, PD_TIP_REUSABLE_TMS);
    for (int i = 0; i < 11 * 60; i++) pd_tips_tick(&t, 1000, true, false);
    assert(play(&t, 5000) == PD_TIP_ZOOM);
    assert(t.moments[PD_TIP_REUSABLE_TMS] == -1);

    // An early moment: five seconds into a session, no half hour.
    struct pd_tips e;
    fresh(&e);
    pd_tips_moment(&e, PD_TIP_DS_TRIGGERS);
    assert(play(&e, 4000) < 0);
    assert(play(&e, 3000) == PD_TIP_DS_TRIGGERS);
    // A moment for a tip already done is ignored.
    pd_tips_answered(&e, PD_TIP_DS_TRIGGERS);
    pd_tips_moment(&e, PD_TIP_DS_TRIGGERS);
    assert(e.moments[PD_TIP_DS_TRIGGERS] == -1);
}

static void test_session_settle(void) {
    struct pd_tips t;
    fresh(&t);
    pd_tips_used(&t, PD_TIP_ZOOM);
    pd_tips_set_enabled(&t, false);
    play(&t, 2 * PD_TIP_FIRST_AFTER);
    // A new launch, well past the half hour: still a minute before anything.
    pd_tips_set_enabled(&t, true);
    t.sessionMs = 0;
    assert(play(&t, PD_TIP_SESSION_SETTLE - 5000) < 0);
    assert(play(&t, 10000) == PD_TIP_EXPAND);
}

static void test_file(void) {
    char dir[160];
    snprintf(dir, sizeof dir, "%s/pd-tips-XXXXXX", pocket_temp_root());
    assert(pocket_mkdtemp(dir));
    char path[256];
    snprintf(path, sizeof path, "%s/tips.ini", dir);
    struct pd_tips t;
    fresh(&t);
    // No file yet: defaults.
    assert(!pd_tips_load(&t, path) || t.fieldMs == 0);
    play(&t, PD_TIP_FIRST_AFTER + 5000);
    pd_tips_answered(&t, PD_TIP_ZOOM);
    play(&t, PD_TIP_GAP + 5000);
    pd_tips_timed_out(&t, PD_TIP_EXPAND);
    assert(pd_tips_save(&t, path));
    assert(!t.dirty);

    struct pd_tips u;
    fresh(&u);
    assert(pd_tips_load(&u, path));
    assert(u.fieldMs == t.fieldMs);
    assert(u.lastClosedAt == t.lastClosedAt);
    assert(u.records[PD_TIP_ZOOM].done && u.records[PD_TIP_ZOOM].shows == 1);
    assert(!u.records[PD_TIP_EXPAND].done && u.records[PD_TIP_EXPAND].shows == 1);
    assert(u.records[PD_TIP_EXPAND].lastShownAt == t.records[PD_TIP_EXPAND].lastShownAt);
    assert(u.records[PD_TIP_HUD].shows == 0 && u.records[PD_TIP_HUD].lastShownAt == -1);
    // A new launch: the session and the card on screen aren't remembered.
    assert(u.sessionMs == 0 && u.current == -1);
    remove(path);
    rmdir(dir);

    for (int i = 0; i < PD_TIPS; i++) assert(pd_tip_of_key(pd_tip_key(i)) == i);
    assert(pd_tip_of_key("nope") == -1);
}

static void test_moment_sources(void) {
    struct pd_tips t;
    fresh(&t);
    struct pd_tip_moments m;
    pd_tip_moments_init(&m);

    // A minute of walking with B held most of it: AUTO-RUN.
    for (int i = 0; i < 60 * 60; i++) pd_tip_moments_walk(&m, &t, true, i % 10 < 7, false);
    assert(t.moments[PD_TIP_AUTO_RUN] >= 0);
    t.moments[PD_TIP_AUTO_RUN] = -1;
    // Mostly walking: no.
    for (int i = 0; i < 60 * 60; i++) pd_tip_moments_walk(&m, &t, true, i % 10 < 3, false);
    assert(t.moments[PD_TIP_AUTO_RUN] == -1);
    // AUTO-RUN on already: never.
    for (int i = 0; i < 60 * 60; i++) pd_tip_moments_walk(&m, &t, true, true, true);
    assert(t.moments[PD_TIP_AUTO_RUN] == -1);

    // Three wild battles in three minutes: WILD. A trainer's doesn't count.
    for (int b = 0; b < 3; b++) {
        pd_tip_moments_battle(&m, &t, true, b == 1);
        pd_tip_moments_battle(&m, &t, false, false);
        t.fieldMs += 30000;
    }
    assert(t.moments[PD_TIP_WILD] == -1);
    pd_tip_moments_battle(&m, &t, true, false);
    pd_tip_moments_battle(&m, &t, false, false);
    assert(t.moments[PD_TIP_WILD] >= 0);
    t.moments[PD_TIP_WILD] = -1;
    // Spread over more than three minutes: no.
    for (int b = 0; b < 3; b++) {
        pd_tip_moments_battle(&m, &t, true, false);
        pd_tip_moments_battle(&m, &t, false, false);
        t.fieldMs += 2 * PD_TIP_MINUTE;
    }
    assert(t.moments[PD_TIP_WILD] == -1);

    // A TM taught and gone: REUSABLE TMS. A new one picked up, or one bought, isn't.
    uint16_t ids[3] = { 289, 290, 291 }, qty[3] = { 1, 2, 1 };
    pd_tip_moments_tms(&m, &t, ids, qty, 3);
    uint16_t qty2[3] = { 1, 3, 1 };
    pd_tip_moments_tms(&m, &t, ids, qty2, 3);
    assert(t.moments[PD_TIP_REUSABLE_TMS] == -1);
    uint16_t ids3[2] = { 289, 291 }, qty3[2] = { 1, 1 };
    pd_tip_moments_tms(&m, &t, ids3, qty3, 2);
    assert(t.moments[PD_TIP_REUSABLE_TMS] == -1); // three of 290 went at once: tossed, not taught
    uint16_t qty4[2] = { 0, 1 };
    pd_tip_moments_tms(&m, &t, ids3, qty4, 2);
    assert(t.moments[PD_TIP_REUSABLE_TMS] >= 0);

    // The region map closed: FLY.
    pd_tip_moments_map(&m, &t, true);
    assert(t.moments[PD_TIP_FLY] == -1);
    pd_tip_moments_map(&m, &t, false);
    assert(t.moments[PD_TIP_FLY] >= 0);
}

static void test_setting(void) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.tips);
    char dir[160];
    snprintf(dir, sizeof dir, "%s/pd-tipset-XXXXXX", pocket_temp_root());
    assert(pocket_mkdtemp(dir));
    char path[256];
    snprintf(path, sizeof path, "%s/settings.ini", dir);
    st.tips = false;
    assert(pd_settings_save(&st, path));
    struct pd_settings back;
    pd_settings_defaults(&back);
    assert(pd_settings_load(&back, path));
    assert(!back.tips);
    remove(path);
    rmdir(dir);
}

static uint32_t pixels[640 * 240];

static void test_card(void) {
    for (int tip = 0; tip < PD_TIPS; tip++) {
        const struct pd_tip_text* text = pd_tip_text(tip);
        assert(text && text->title[0] && text->body[0] && text->tryLabel[0]);
        // The manual's rule: no dashes standing in for punctuation in what the player reads.
        assert(!strstr(text->body, " - ") && !strstr(text->title, " - "));
    }
    assert(!pd_tip_text(PD_TIPS) && !pd_tip_text(-1));

    const int widths[] = { 360, 240 };
    for (int wi = 0; wi < 2; wi++) {
        const int w = widths[wi] + 40, h = 160;
        struct pd_canvas c;
        pd_canvas_init(&c, w, h, pixels);
        for (int tip = 0; tip < PD_TIPS; tip++) {
            memset(pixels, 0, sizeof pixels);
            const char* keys[] = { "Y", "QUICK MENU" };
            struct pd_tip_card_hits hits;
            int ch = pd_tip_card_draw(&c, pd_tip_text(tip), "TIP", "NO THANKS", 0.6f, keys,
                                      tip == PD_TIP_QUICK_MENU ? 1 : 0, widths[wi], 0, &hits);
            assert(ch > 40 && ch <= h);
            assert(hits.w <= widths[wi] && hits.x >= 0 && hits.x + hits.w <= w);
            assert(hits.h == ch);
            // The buttons sit inside the card, side by side, and answer clicks.
            assert(hits.noX >= hits.x && hits.tryX + hits.tryW <= hits.x + hits.w);
            assert(hits.noX + hits.noW <= hits.tryX);
            assert(hits.noY + hits.noH <= hits.y + hits.h && hits.tryY == hits.noY);
            assert(pd_tip_card_hit(&hits, hits.noX + 2, hits.noY + 2) == 1);
            assert(pd_tip_card_hit(&hits, hits.tryX + hits.tryW - 2, hits.tryY + hits.tryH - 2) == 2);
            assert(pd_tip_card_hit(&hits, hits.x + 4, hits.y + 4) == 3);
            assert(pd_tip_card_hit(&hits, hits.x - 1, hits.y) == 0);
            assert(pd_tip_card_hit(&hits, hits.x, hits.y + hits.h) == 0);
            // Something was drawn.
            int lit = 0;
            for (int i = 0; i < w * h; i++) lit += pixels[i] != 0;
            assert(lit > hits.w * hits.h / 2);

            const char* dir = getenv("PD_TIPS_SHOTS");
            if (dir && *dir) {
                char path[512];
                snprintf(path, sizeof path, "%s/tip-%s-%d.png", dir, pd_tip_key(tip), widths[wi]);
                pd_png_write(path, w, ch + 8, pixels);
            }
        }
    }
}

int main(void) {
    test_first_half_hour();
    test_off_field_and_calm();
    test_gap_and_answers();
    test_shows_again_once();
    test_moments();
    test_session_settle();
    test_file();
    test_moment_sources();
    test_setting();
    test_card();
    puts("tips: ok");
    return 0;
}

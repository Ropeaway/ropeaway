// SPDX-License-Identifier: GPL-3.0-or-later
// SPOILERS (pd_spoilers.c, the app's Spoilers.kt): the text a game keeps, what counts as seen, the moves still to come,
// the question and SETTINGS' row, and the screens that hide. PD_SPOIL_SHOTS=<dir> writes the screens as PNGs to look at;
// the DEX's and the GUIDE's need POCKET_TEST_EMERALD=<retail English Emerald> (their tables are the ROM's).
#include "pd_dex.h"
#include "pd_game.h"
#include "pd_new.h"
#include "../3ds/desktop/pd_png.h"
#include "pd_settings.h"
#include "pd_spoilers.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct pd_spoilers sp, again; // big: kept off the stack
static uint32_t pixels[480 * 360];
static uint8_t rom[0x2000000];

static void dex_mark(struct pd_snapshot* s, int national, bool caught) {
    s->dexCount = PD_NATIONAL_COUNT;
    s->dexSeen[(national - 1) / 8] |= (uint8_t) (1u << ((national - 1) % 8));
    if (caught) s->dexCaught[(national - 1) / 8] |= (uint8_t) (1u << ((national - 1) % 8));
}

static void test_text(void) {
    pd_spoilers_load(&sp, NULL);
    assert(sp.choice == PD_SPOIL_UNANSWERED && !sp.dirty);
    pd_spoilers_load(&sp, "v1\nchoice\t1\nseen\t1,4,300\nshown\t25\nmove\t1\t7\t73\nmove\tbroken\nwhat\t1\n");
    assert(sp.choice == PD_SPOIL_HIDE && sp.moveCount == 1 && sp.moves[0].species == 1 && sp.moves[0].level == 7);
    assert((sp.seen[0] >> 1 & 1) && (sp.seen[0] >> 4 & 1) && (sp.seen[300 / 8] >> (300 % 8) & 1));
    assert(sp.shown[25 / 8] >> (25 % 8) & 1);
    static char out[4096];
    size_t n = pd_spoilers_encode(&sp, out, sizeof out);
    assert(n == strlen(out));
    assert(!strcmp(out, "v1\nchoice\t1\nseen\t1,4,300\nshown\t25\nmove\t1\t7\t73\n"));
    pd_spoilers_load(&again, out);
    assert(again.choice == PD_SPOIL_HIDE && again.moveCount == 1 && !memcmp(again.seen, sp.seen, sizeof sp.seen));
    // A short buffer is cut but ended, and says the length it needed.
    char small[8];
    assert(pd_spoilers_encode(&sp, small, sizeof small) == n && strlen(small) == sizeof small - 1);
    // Windows line ends, an out-of-range species.
    pd_spoilers_load(&sp, "v1\r\nchoice\t0\r\nseen\t5,99999\r\n");
    assert(sp.choice == PD_SPOIL_SHOW && (sp.seen[0] >> 5 & 1));
}

static void test_rules(const struct pd_game* g) {
    struct pd_snapshot s = { .valid = true, .dexOk = true, .posOk = true };
    pd_spoilers_load(&sp, NULL);
    // No host keeps it: nothing hidden.
    pd_spoil = NULL;
    assert(!pd_spoil_hiding() && !pd_spoil_unseen(g, &s, 1) && !pd_spoil_move_ahead(1, 50, 33));
    pd_spoil = &sp;
    // Never answered = SHOW: the old rule (the Pokedex's mark).
    assert(!pd_spoil_hiding() && !pd_spoil_unseen(g, &s, 1));
    pd_spoil_set(true);
    assert(pd_spoil_hiding() && sp.dirty);
    // Seen by the Pokedex's mark, by the companion's read, by SHOW IT.
    dex_mark(&s, 1, false);
    assert(pd_spoil_seen_national(g, &s, 1) && !pd_spoil_seen_national(g, &s, 4) && pd_spoil_unseen(g, &s, 4));
    s.partyCount = 1;
    s.party[0] = (struct pd_mon) { .species = 4, .level = 12 };
    pd_spoil_sample(g, &s);
    assert(!pd_spoil_unseen(g, &s, 4) && pd_spoil_known_level(4) == 12);
    pd_spoil_reveal_species(7);
    assert(!pd_spoil_unseen(g, &s, 7) && pd_spoil_unseen(g, &s, 10));
    // A battle: the Pokemon out count, a trainer's still in their balls don't, an egg doesn't.
    s.inBattle = s.isTrainer = true;
    s.battlers[1].species = 16;
    s.foeCount = 2;
    s.foes[0].species = 16;
    s.foes[1].species = 19;
    s.party[0].egg = false;
    pd_spoil_sample(g, &s);
    assert(!pd_spoil_unseen(g, &s, 16) && pd_spoil_unseen(g, &s, 19));
    s.inBattle = s.isTrainer = false;
    s.battlers[1].species = 0;
    // Moves still to come: past the level you have it at (level 1 known from the start), on evolving until you have one.
    assert(pd_spoil_move_ahead(4, 13, 52) && !pd_spoil_move_ahead(4, 12, 52) && !pd_spoil_move_ahead(4, 1, 10));
    assert(!pd_spoil_move_ahead(4, 0, 99) && pd_spoil_move_ahead(10, 0, 99) && !pd_spoil_move_ahead(10, 1, 33));
    pd_spoil_reveal_move(4, 13, 52);
    assert(!pd_spoil_move_ahead(4, 13, 52) && pd_spoil_move_ahead(4, 13, 53));
    // SHOW: nothing ahead, nothing hidden but what the Pokedex never marked (the screens' old rule).
    pd_spoil_set(false);
    assert(!pd_spoil_move_ahead(4, 50, 52) && !pd_spoil_unseen(g, &s, 10));
    pd_spoil = NULL;
}

static void test_ask(const struct pd_game* g) {
    struct pd_snapshot s = { .valid = true, .dexOk = true, .posOk = true, .partyCount = 1 };
    s.party[0] = (struct pd_mon) { .species = 1, .level = 5 };
    pd_spoilers_load(&sp, NULL);
    pd_spoil = &sp;
    // An early save is asked once it's been in the game a moment, not as it fades in.
    pd_spoil_sample(g, &s);
    pd_spoil_sample(g, &s);
    assert(!sp.asking);
    pd_spoil_sample(g, &s);
    assert(sp.asking && sp.asked);
    // Let go by: not asked again this run.
    pd_spoil_dismiss();
    pd_spoil_sample(g, &s);
    pd_spoil_page_opened();
    assert(!sp.asking && sp.choice == PD_SPOIL_UNANSWERED);
    // A save further on: asked over the first DEX or GUIDE instead.
    pd_spoilers_load(&sp, NULL);
    s.partyCount = 3;
    s.party[1] = s.party[2] = s.party[0];
    for (int i = 0; i < 6; i++) pd_spoil_sample(g, &s);
    assert(!sp.asking);
    pd_spoil_page_opened();
    assert(sp.asking);
    // An answer is kept.
    pd_spoil_set(true);
    assert(!sp.asking && sp.choice == PD_SPOIL_HIDE && sp.dirty);
    pd_spoil = NULL;
}

// ---- The companion ----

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
    const char* dir = getenv("PD_SPOIL_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    pd_png_write(path, c->w, c->h, c->px);
}

static void test_companion(const struct pd_game* g, bool withRom, int w, int h) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .batteryPct = -1, .fullSettings = true, .androidMenus = true,
                                 .newTags = 1u << PD_NEW_SPOILERS };
    static struct pd_snapshot s;
    memset(&s, 0, sizeof s);
    s.valid = s.dexOk = s.posOk = s.flagsOk = true;
    s.dexNational = true;
    s.hour = -1;
    s.partyCount = 1;
    s.party[0] = (struct pd_mon) { .species = 1, .level = 7 };
    dex_mark(&s, 1, true);
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);
    char tag[48];
    pd_spoilers_load(&sp, NULL);

    // SETTINGS has no SPOILERS row where the host doesn't keep it.
    ui.tab = PD_TAB_SETTINGS;
    pd_ui_draw(&ui, &c, g, &s, &host);
    assert(hit_id(&ui, HIT_SETTING + SETTING_SPOILERS) < 0);
    pd_spoil = &sp;
    pd_spoil_sample(g, &s);

    // The first DEX a save that never answered opens asks; NO SPOILERS hides.
    ui.tab = PD_TAB_DEX;
    pd_ui_draw(&ui, &c, g, &s, &host);
    assert(ui.overlay == PD_OVERLAY_SPOILERS);
    pd_ui_draw(&ui, &c, g, &s, &host);
    snprintf(tag, sizeof tag, "spoil-ask-%dx%d", w, h);
    shot(&c, tag);
    tap(&ui, HIT_YES);
    assert(ui.overlay == PD_OVERLAY_NONE && pd_spoil_hiding() && !sp.asking);
    pd_ui_draw(&ui, &c, g, &s, &host);
    assert(ui.overlay == PD_OVERLAY_NONE); // asked once a run

    // SETTINGS' row flips it (with its NEW tag while new).
    ui.tab = PD_TAB_SETTINGS;
    for (int i = 0; i < 40 && hit_id(&ui, HIT_SETTING + SETTING_SPOILERS) < 0; i++) {
        ui.settingsScroll += 40;
        pd_ui_draw(&ui, &c, g, &s, &host);
    }
    snprintf(tag, sizeof tag, "spoil-settings-%dx%d", w, h);
    shot(&c, tag);
    tap(&ui, HIT_SETTING + SETTING_SPOILERS);
    assert(!pd_spoil_hiding());
    pd_ui_draw(&ui, &c, g, &s, &host);
    tap(&ui, HIT_SETTING + SETTING_SPOILERS);
    assert(pd_spoil_hiding());
    ui.settingsScroll = 0;

    if (withRom && pd_dex_available(g)) {
        // The DEX's list: what you haven't seen is "-----".
        ui.tab = PD_TAB_DEX;
        ui.dexOpen = 0;
        pd_ui_draw(&ui, &c, g, &s, &host);
        assert(hit_id(&ui, HIT_DEX_ROW + 4) >= 0);
        snprintf(tag, sizeof tag, "spoil-dex-list-%dx%d", w, h);
        shot(&c, tag);
        // An entry not seen stays shut, with SHOW IT.
        tap(&ui, HIT_DEX_ROW + 4);
        pd_ui_draw(&ui, &c, g, &s, &host);
        assert(ui.dexOpen == 4 && hit_id(&ui, HIT_SPOIL_SHOW) >= 0 && hit_id(&ui, HIT_DEX_SECTION) < 0);
        snprintf(tag, sizeof tag, "spoil-dex-shut-%dx%d", w, h);
        shot(&c, tag);
        tap(&ui, HIT_SPOIL_SHOW);
        pd_ui_draw(&ui, &c, g, &s, &host);
        assert(hit_id(&ui, HIT_SPOIL_SHOW) < 0 && !pd_spoil_unseen(g, &s, pd_dex_species(g, 4)));
        // MOVES: past the level you have it at, "???" until tapped.
        ui.dexOpen = 1;
        pd_ui_draw(&ui, &c, g, &s, &host);
        tap(&ui, HIT_DEX_SECTION + 3);
        pd_ui_draw(&ui, &c, g, &s, &host);
        assert(hit_id(&ui, HIT_SPOIL_MOVE) >= 0);
        snprintf(tag, sizeof tag, "spoil-dex-moves-%dx%d", w, h);
        shot(&c, tag);
        int before = sp.moveCount;
        tap(&ui, HIT_SPOIL_MOVE);
        assert(sp.moveCount == before + 1);
        // EVOLVE: the family members you haven't seen are "???".
        tap(&ui, HIT_DEX_SECTION + 1);
        pd_ui_draw(&ui, &c, g, &s, &host);
        snprintf(tag, sizeof tag, "spoil-dex-evolve-%dx%d", w, h);
        shot(&c, tag);
        ui.dexOpen = 0;
        // GUIDE's NEXT BOSS: the next one, and how many after.
        ui.tab = PD_TAB_GUIDE;
        ui.overlay = PD_OVERLAY_NONE;
        pd_ui_draw(&ui, &c, g, &s, &host);
        if (ui.overlay == PD_OVERLAY_GUIDE_NOTICE) {
            tap(&ui, HIT_NOTICE_OK);
            pd_ui_draw(&ui, &c, g, &s, &host);
        }
        for (int p = 0; p < 8; p++) {
            if (hit_id(&ui, HIT_GUIDE_PAGE + p) < 0) continue;
            tap(&ui, HIT_GUIDE_PAGE + p);
            pd_ui_draw(&ui, &c, g, &s, &host);
            snprintf(tag, sizeof tag, "spoil-guide-%d-%dx%d", p, w, h);
            shot(&c, tag);
        }
    }
    pd_spoil = NULL;
}

int main(void) {
    struct pd_game g;
    const char* path = getenv("POCKET_TEST_EMERALD");
    FILE* f = path && *path ? fopen(path, "rb") : NULL;
    size_t len = 0x1000000;
    if (f) {
        len = fread(rom, 1, sizeof rom, f);
        fclose(f);
    } else {
        memcpy(rom + 0xAC, "BPEE", 4);
    }
    pd_game_detect(&g, rom, len);
    if (f) {
        g.rom = rom;
        g.romSize = len;
        pd_game_identify_quiet(&g);
    }
    assert(g.cfg);
    test_text();
    test_rules(&g);
    test_ask(&g);
    test_companion(&g, f != NULL, 320, 240);
    test_companion(&g, f != NULL, 480, 360);
    puts("spoilers: ok");
    return 0;
}

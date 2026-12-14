// SPDX-License-Identifier: GPL-3.0-or-later
// COPY AS SHOWDOWN from the live party (3ds/core/pd_showdown.c): one Pokemon, the team, and the same text EDIT SAVE's
// COPY AS SHOWDOWN writes (linux/presets.c preset_export) for the same Pokemon. No ROM: names come from the tables
// built into the app (retail Emerald's, Crystal's, Yellow's, a made-up hack's moves).
//
// CASES is the table the Android app's test copies: each row a Pokemon as the party read gives it, and its text.
#include "pd_game.h"
#include "pd_settings.h"
#include "pd_gb.h"
#include "pd_showdown.h"
#include "pd_tables.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "presets.h"
#include "save_edit.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

extern const struct pd_text pd_text_gb_crystal, pd_text_gb_yellow;

enum game { GBA, HACK, NOSTATS, GEN1, GEN2 };
#define UNREAD (-1)

struct showdown_case {
    const char* what;
    enum game game;
    int species, level;
    const char* nickname;
    int heldItem;      // UNREAD: the party read doesn't know it
    bool shiny, egg;
    bool stats;        // IVs, EVs and the nature read (the IVs and EVs below; for Gen 1 / 2 the DVs)
    int ivs[6], evs[6]; // HP, Atk, Def, Spe, SpA, SpD
    int nature;        // with STATS
    unsigned personality;
    int moves[4];
    const char* want;
};

// Emerald's ids: 149 DRAGONITE, 130 GYARADOS, 25 PIKACHU, 6 CHARIZARD; items 200 LEFTOVERS, 186 CHOICE BAND; moves
// 349 DRAGON DANCE, 89 EARTHQUAKE, 237 HIDDEN POWER, 126 FIRE BLAST, 57 SURF, 85 THUNDERBOLT, 53 FLAMETHROWER.
// Crystal's item 146 is LEFTOVERS. HACK: Emerald with its move 2 renamed STARFALL KICK by the hack. NOSTATS: Emerald
// read by a layout that has no stats and no Mints (a Mint changes the nature the personality gives).
static const struct showdown_case CASES[] = {
    {"Gen 3, everything known", GBA, 149, 55, "DRAGONITE", 200, false, false, true,
     {31, 30, 31, 31, 31, 31}, {4, 252, 0, 252, 0, 0}, 3, 0, {349, 89, 237, 126},
     "Dragonite @ Leftovers\nLevel: 55\nEVs: 4 HP / 252 Atk / 252 Spe\nAdamant Nature\nIVs: 30 Atk\n"
     "- Dragon Dance\n- Earthquake\n- Hidden Power [Dragon]\n- Fire Blast\n"},
    {"Gen 3, stats not read: no EVs or IVs, the nature from the personality", NOSTATS, 130, 40, "GYARADOS", 0, false, false,
     false, {0}, {0}, 0, 15, {57, 237, 0, 0},
     "Gyarados\nLevel: 40\nModest Nature\n- Surf\n- Hidden Power\n"},
    {"Gen 3, held item not read", GBA, 25, 20, "PIKACHU", UNREAD, false, false, true,
     {31, 31, 31, 31, 31, 31}, {0}, 13, 0, {85, 0, 0, 0},
     "Pikachu\nLevel: 20\nJolly Nature\n- Thunderbolt\n"},
    {"Gen 3, nicknamed", GBA, 25, 20, "SPARKY", 0, false, false, true,
     {31, 31, 31, 31, 31, 31}, {0}, 13, 0, {85, 0, 0, 0},
     "SPARKY (Pikachu)\nLevel: 20\nJolly Nature\n- Thunderbolt\n"},
    {"Gen 3, shiny at level 100", GBA, 6, 100, "CHARIZARD", 186, true, false, true,
     {31, 31, 31, 31, 31, 31}, {0, 252, 0, 252, 4, 0}, 13, 0, {53, 0, 0, 0},
     "Charizard @ Choice Band\nShiny: Yes\nEVs: 252 Atk / 4 SpA / 252 Spe\nJolly Nature\n- Flamethrower\n"},
    {"an Egg: nothing", GBA, PD_SPECIES_EGG, 5, "EGG", 0, false, true, false, {0}, {0}, 0, 0, {33, 0, 0, 0}, ""},
    {"a hack's own move name", HACK, 25, 20, "PIKACHU", 0, false, false, true,
     {31, 31, 31, 31, 31, 31}, {0}, 13, 0, {2, 0, 0, 0},
     "Pikachu\nLevel: 20\nJolly Nature\n- Starfall Kick\n"},
    {"Gen 1: no item, ability, nature, shiny, EVs or IVs", GEN1, 25, 30, "PIKACHU", UNREAD, false, false, true,
     {10, 12, 9, 15, 11, 11}, {0}, 0, 0, {85, 0, 0, 0},
     "Pikachu\nLevel: 30\n- Thunderbolt\n"},
    {"Gen 2: item, shiny by the DVs, Hidden Power's type; no nature, EVs or IVs", GEN2, 6, 50, "CHARIZARD", 146, false,
     false, true, {0, 10, 10, 10, 10, 10}, {0}, 0, 0, {53, 237, 0, 0},
     "Charizard @ Leftovers\nLevel: 50\nShiny: Yes\n- Flamethrower\n- Hidden Power [Grass]\n"},
};
#define CASE_COUNT ((int) (sizeof CASES / sizeof *CASES))

static const struct pd_move_info HACK_MOVES[] = {{"-", 0, 0}, {"POUND", 0, 40}, {"STARFALL KICK", 1, 85}};
static const struct pd_text HACK_TEXT = {.moves = HACK_MOVES, .movesCount = 3};
static struct pd_config hackCfg, noStatsCfg, gen1Cfg, gen2Cfg;
static struct pd_party_layout noStatsLayout;

static void game_for(enum game which, struct pd_game* g) {
    uint8_t h[0xC0] = {0};
    memcpy(h + 0xAC, "BPEE", 4);
    pd_game_detect(g, h, 0x1000000);
    assert(g->cfg);
    if (which == HACK) {
        hackCfg = *g->cfg;
        hackCfg.text = &HACK_TEXT;
        g->cfg = &hackCfg;
    } else if (which == NOSTATS) {
        noStatsLayout = pd_party_layout_vanilla;
        noStatsLayout.hasStats = noStatsLayout.natureModifier = false;
        noStatsCfg = *g->cfg;
        noStatsCfg.partyLayout = &noStatsLayout;
        g->cfg = &noStatsCfg;
    } else if (which == GEN1) {
        gen1Cfg = (struct pd_config){.text = &pd_text_gb_yellow, .gb = &pd_gb_yellow};
        g->cfg = &gen1Cfg;
    } else if (which == GEN2) {
        gen2Cfg = (struct pd_config){.text = &pd_text_gb_crystal, .gb = &pd_gb_crystal};
        g->cfg = &gen2Cfg;
    }
}

// The Pokemon as the party read gives it (pd_snapshot.c / pd_gb.c).
static struct pd_mon mon_of(const struct showdown_case* k) {
    struct pd_mon m;
    memset(&m, 0, sizeof m);
    m.species = k->species;
    m.egg = k->egg;
    m.level = k->level;
    m.hp = m.maxHp = 50;
    snprintf(m.nickname, sizeof m.nickname, "%s", k->nickname);
    m.hasHeldItem = k->heldItem != UNREAD;
    m.heldItem = k->heldItem == UNREAD ? 200 : k->heldItem; // unread bytes are never named
    m.shiny = k->shiny;
    m.personality = k->personality;
    memcpy(m.moves, k->moves, sizeof m.moves);
    if (k->stats) {
        struct pd_mon_stats* st = &m.stats;
        st->valid = st->hasIvs = true;
        for (int i = 0; i < 6; i++) {
            st->ivs[i] = (uint8_t) k->ivs[i];
            st->evs[i] = (uint8_t) k->evs[i];
        }
        if (k->game == GEN2) { // as pd_gb.c's gen2_hidden_power
            int kind = (k->ivs[1] & 3) * 4 + (k->ivs[2] & 3);
            st->hiddenPowerType = kind < 8 ? kind + 1 : kind + 2;
            st->hasHiddenPower = true;
        } else if (k->game != GEN1) {
            st->hasEvs = st->hasNature = st->hasHiddenPower = true;
            st->nature = k->nature;
            st->hiddenPowerType = pd_hidden_power_type(st);
        }
    }
    return m;
}

static void test_cases(void) {
    for (int i = 0; i < CASE_COUNT; i++) {
        const struct showdown_case* k = &CASES[i];
        struct pd_game g;
        game_for(k->game, &g);
        struct pd_mon m = mon_of(k);
        char text[1024];
        int len = pd_showdown_mon(&g, &m, text, sizeof text);
        if (strcmp(text, k->want)) {
            fprintf(stderr, "%s:\n--- got\n%s--- want\n%s", k->what, text, k->want);
            assert(0);
        }
        assert(len == (int) strlen(k->want));
    }
    // Stats not read where a Mint may have changed the nature (retail's layout reads it with them): no nature line.
    struct pd_game g;
    game_for(GBA, &g);
    struct pd_mon m = mon_of(&CASES[1]);
    char text[256];
    pd_showdown_mon(&g, &m, text, sizeof text);
    assert(!strcmp(text, "Gyarados\nLevel: 40\n- Surf\n- Hidden Power\n"));
}

static void test_team(void) {
    struct pd_game g;
    game_for(GBA, &g);
    struct pd_mon party[PD_PARTY_SIZE];
    // The Egg in the middle is left out; a blank line between the others.
    party[0] = mon_of(&CASES[0]);
    party[1] = mon_of(&CASES[5]);
    party[2] = mon_of(&CASES[2]);
    char text[4096], want[4096];
    snprintf(want, sizeof want, "%s\n%s", CASES[0].want, CASES[2].want);
    assert(pd_showdown_team(&g, party, 3, text, sizeof text) == (int) strlen(want));
    assert(!strcmp(text, want));
    // Only an Egg: nothing.
    assert(pd_showdown_team(&g, party + 1, 1, text, sizeof text) == 0 && !*text);
    // Cut short: still ended, and the length it needed.
    char small[16];
    assert(pd_showdown_team(&g, party, 3, small, sizeof small) == (int) strlen(want));
    assert(strlen(small) == sizeof small - 1 && !strncmp(small, want, sizeof small - 1));
}

static void test_ability(void) {
    // Its only ability; a second one the read slot picks; a hidden one (or no slot read) can't be told.
    assert(!strcmp(pd_showdown_ability_of("INNER FOCUS", "", "", UNREAD), "INNER FOCUS"));
    assert(!strcmp(pd_showdown_ability_of("INNER FOCUS", NULL, NULL, 1), "INNER FOCUS"));
    assert(!strcmp(pd_showdown_ability_of("KEEN EYE", "TANGLED FEET", "", 1), "TANGLED FEET"));
    assert(!strcmp(pd_showdown_ability_of("KEEN EYE", "TANGLED FEET", "", 0), "KEEN EYE"));
    assert(!pd_showdown_ability_of("KEEN EYE", "TANGLED FEET", "", UNREAD));
    assert(!pd_showdown_ability_of("KEEN EYE", "TANGLED FEET", "BIG PECKS", 0));
    assert(!pd_showdown_ability_of("KEEN EYE", "", "BIG PECKS", 0));
    assert(!pd_showdown_ability_of("", "", "", 0));
    struct pd_showdown_set s = {.species = "PIDGEY", .level = 5, .ability = "KEEN EYE", .moves = {"TACKLE"}};
    char text[256];
    pd_showdown_write(&s, text, sizeof text);
    assert(!strcmp(text, "Pidgey\nAbility: Keen Eye\nLevel: 5\n- Tackle\n"));
}

// EDIT SAVE's side: a save editor whose names are the same tables'.
static struct pd_game exportGame;
static const char* ex_species(struct save_edit* e, int id) {
    (void) e;
    static char buf[48];
    return pd_species_name(&exportGame, id, buf, sizeof buf);
}
static const char* ex_move(struct save_edit* e, int id) {
    (void) e;
    static char buf[4][48];
    static int next;
    next = (next + 1) % 4;
    return pd_move_name(&exportGame, id, buf[next], sizeof buf[next]);
}
static const char* ex_item(struct save_edit* e, int id) {
    (void) e;
    const char* s = pd_item_name(&exportGame, id);
    return *s ? s : NULL;
}
static bool ex_abilities(struct save_edit* e, int species, const char** a, const char** b) {
    (void) e, (void) species, (void) a, (void) b;
    return false; // as the live party without the ROM's table
}

static void test_agrees_with_edit_save(void) {
    game_for(GBA, &exportGame);
    static struct se_ops ops;
    ops.species_name = ex_species;
    ops.move_name = ex_move;
    ops.item_name = ex_item;
    ops.abilities = ex_abilities;
    struct save_edit e = {.ops = &ops};
    // Every Gen 3 case with its stats read, as EDIT SAVE holds it.
    int compared = 0;
    for (int i = 0; i < CASE_COUNT; i++) {
        const struct showdown_case* k = &CASES[i];
        if (k->game != GBA || !k->stats || k->egg || k->heldItem == UNREAD) continue;
        struct se_mon sm;
        memset(&sm, 0, sizeof sm);
        sm.species = k->species;
        sm.level = k->level;
        sm.nature = k->nature;
        sm.held = k->heldItem;
        sm.shiny = k->shiny;
        snprintf(sm.nick, sizeof sm.nick, "%s", k->nickname);
        memcpy(sm.moves, k->moves, sizeof sm.moves);
        memcpy(sm.ivs, k->ivs, sizeof sm.ivs);
        memcpy(sm.evs, k->evs, sizeof sm.evs);
        char a[1024], b[1024];
        preset_export(&e, &sm, a, sizeof a);
        struct pd_mon m = mon_of(k);
        pd_showdown_mon(&exportGame, &m, b, sizeof b);
        if (strcmp(a, b)) {
            fprintf(stderr, "%s:\n--- EDIT SAVE\n%s--- PARTY\n%s", k->what, a, b);
            assert(0);
        }
        // ... and PASTE SET reads it back.
        struct preset_list back = {0};
        assert(presets_parse("copy.txt", a, strlen(a), 3, &back) == 1);
        assert(!strcmp(back.v[0].nature, se_nature_name(k->nature)) || !strcasecmp(back.v[0].nature, se_nature_name(k->nature)));
        presets_free(&back);
        compared++;
    }
    assert(compared >= 3);
}

static uint32_t pixels[480 * 360];
static bool has(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return true;
    return false;
}
static void tap(struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) {
            struct pd_hit h = ui->hits[i];
            pd_ui_touch(ui, h.x + 1, h.y + 1, true);
            pd_ui_touch(ui, h.x + 1, h.y + 1, false);
            return;
        }
    assert(!"no such hit");
}

// PARTY's summary: COPY AS SHOWDOWN and COPY TEAM where the host copies, COPY TEAM alone on an Egg, none in a box.
static void test_summary_buttons(void) {
    struct pd_game g;
    game_for(GBA, &g);
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_snapshot snap = {.valid = true, .partyCount = 2};
    snap.party[0] = mon_of(&CASES[0]);
    snap.party[1] = mon_of(&CASES[5]);
    struct pd_host_info host = {.batteryPct = -1};
    struct pd_canvas c;
    pd_canvas_init(&c, 480, 360, pixels);
    ui.tab = PD_TAB_PARTY;
    ui.summarySlot = 0;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(!has(&ui, HIT_SUMMARY_COPY) && !has(&ui, HIT_SUMMARY_COPY_TEAM)); // a host that can't copy
    host.hasShowdown = true;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(has(&ui, HIT_SUMMARY_COPY) && has(&ui, HIT_SUMMARY_COPY_TEAM));
    tap(&ui, HIT_SUMMARY_COPY);
    assert(pd_ui_take_action(&ui) == PD_ACTION_COPY_SHOWDOWN && ui.summarySlot == 0);
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    tap(&ui, HIT_SUMMARY_COPY_TEAM);
    assert(pd_ui_take_action(&ui) == PD_ACTION_COPY_TEAM);
    ui.summarySlot = 1; // the Egg
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(!has(&ui, HIT_SUMMARY_COPY) && has(&ui, HIT_SUMMARY_COPY_TEAM));
    // Both buttons inside the canvas, clear of the party column.
    ui.summarySlot = 0;
    for (int w = 320; w <= 480; w += 80) {
        pd_canvas_init(&c, w, 240, pixels);
        pd_ui_draw(&ui, &c, &g, &snap, &host);
        for (int i = 0; i < ui.hitCount; i++)
            if (ui.hits[i].id == HIT_SUMMARY_COPY || ui.hits[i].id == HIT_SUMMARY_COPY_TEAM)
                assert(ui.hits[i].x >= 0 && ui.hits[i].x + ui.hits[i].w <= w - 34);
    }
}

int main(void) {
    test_cases();
    test_team();
    test_ability();
    test_agrees_with_edit_save();
    test_summary_buttons();
    puts("showdown: ok");
    return 0;
}

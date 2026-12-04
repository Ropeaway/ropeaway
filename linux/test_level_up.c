// SPDX-License-Identifier: GPL-3.0-or-later
// LEVEL UP ALL (pd_level_up.c, the app's LevelUpAll.kt; its pop-ups in pd_ui_level_up.c) on a made-up Monomyth: the
// roster read from the party and the PC, the targets offered, each climb's evolutions and moves, the questions, the
// records written back (renamed, re-statted, re-checksummed) and the all-or-nothing write. PD_LVL_SHOTS=<dir> writes
// the pop-ups as PNGs to look at.
#include "pd_game.h"
#include "pd_level_up.h"
#include "pd_monomyth_exp.h"
#include "../3ds/desktop/pd_png.h"
#include "pd_settings.h"
#include "pd_snapshot.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- A made-up game: Monomyth's addresses, its own species ----

enum {
    STORAGE = 0x02010000,
    SB1 = 0x02030000,
    LEARN_LISTS = 0x08700000,
    EVERSTONE = 206,
};
// Monomyth v1.0's tables (pd_level_up.c), where the made-up ROM keeps its own.
enum {
    NAMES = 0x084E8BBC,
    MOVES = 0x084F17E0,
    SPECIES_INFO = 0x084F6DBC,
    LEARNSETS = 0x0850664C,
    EVOLUTIONS = 0x0850010C,
    FIELD_LOCKED = 0x080907E4,
};

static const struct pd_base_stats BASE = { .stride = 24, .abilitiesOff = 0x14, .typesOff = 6, .eggGroupsOff = 0x0D,
                                           .eggGroupsPacked = true, .genderOff = 0x09, .catchRateOff = 8 };
static const struct pd_config CFG = {
    .playerParty = 0x02025908,
    .partyLayout = &pd_party_layout_monomyth,
    .playerPartyCount = 0x02025905,
    .speciesMask = 0xFFFF,
    .saveBlock1Ptr = 0x03001240,
    .dexBlock = PD_DEX_SB1,
    .dexFirstBit = 1,
    .dexBytes = 0x33,
    .dexSeenOff = 0x37F4,
    .dexCaughtOff = 0x3827,
    .nationalCount = 362,
    .speciesCount = 405,
    .speciesInfo = SPECIES_INFO,
    .baseStats = &BASE,
    .learnsets = LEARNSETS,
    .learnsetPairs = true,
    .wildHeaders = 0x089C2E58,
    .dexEvolutions = EVOLUTIONS,
    .dexSpeciesCount = 405,
    .dexEvoPerMon = 8,
    .dexEvoScheme = 1,
};

static uint8_t rom[0x1000000];
static struct pd_game game;

static void put16(uint8_t* b, unsigned v) { b[0] = (uint8_t) v, b[1] = (uint8_t) (v >> 8); }
static void put32(uint8_t* b, uint32_t v) { for (int i = 0; i < 4; i++) b[i] = (uint8_t) (v >> (8 * i)); }
static uint16_t u16(const uint8_t* b) { return (uint16_t) (b[0] | b[1] << 8); }
static uint32_t u32(const uint8_t* b) { return (uint32_t) (b[0] | b[1] << 8 | b[2] << 16 | (uint32_t) b[3] << 24); }
static uint8_t* at(uint32_t addr) { return rom + (addr - 0x08000000u); }

// The game's text: A..Z from 0xBB, a space 0x00, 0xFF after the end.
static void text(uint8_t* out, int len, const char* s) {
    memset(out, 0xFF, (size_t) len);
    for (int i = 0; s[i] && i < len; i++) out[i] = s[i] == ' ' ? 0 : (uint8_t) (0xBB + (s[i] - 'A'));
}

static void species(int id, const char* name, int hp, int atk, int def) {
    text(at(NAMES + (uint32_t) id * 11), 10, name);
    uint8_t* b = at(SPECIES_INFO + (uint32_t) id * 24);
    b[0] = (uint8_t) hp, b[1] = (uint8_t) atk, b[2] = (uint8_t) def, b[3] = b[4] = b[5] = 50;
}

static void evolution(int from, int row, int method, int param, int to) {
    uint8_t* e = at(EVOLUTIONS + (uint32_t) (from * 8 + row) * 8);
    put16(e, (unsigned) method), put16(e + 2, (unsigned) param), put16(e + 4, (unsigned) to);
}

static uint32_t nextList = LEARN_LISTS;
// [pairs] move, level, ..., 0 at the end.
static void learnset(int id, const int* pairs) {
    put32(at(LEARNSETS + (uint32_t) id * 4), nextList);
    for (; *pairs; pairs += 2, nextList += 4) put16(at(nextList), (unsigned) pairs[0]), put16(at(nextList + 2), (unsigned) pairs[1]);
    put16(at(nextList), 0xFFFF);
    nextList += 4;
}

static void move(int id, int pp) { at(MOVES + (uint32_t) id * 16)[5] = (uint8_t) pp; }

static void make_rom(void) {
    memset(rom, 0, sizeof rom);
    memset(at(LEARNSETS), 0, 405 * 4);
    // ArePlayerFieldControlsLocked's first 32 bytes as the build check reads them: their CRC is the game's.
    memcpy(at(FIELD_LOCKED), "PDLVL-not-the-game's-code-01" "\x71\xF8\x02\x34", 32);
    // A three-stage line by level, a split by ATTACK against DEFENSE, a line an EVERSTONE holds back.
    species(1, "BUDLET", 45, 49, 49);
    species(2, "BLOOMET", 60, 62, 63);
    species(3, "GROVELORD", 80, 82, 83);
    species(4, "SCRAPPY", 50, 80, 40);
    species(5, "BRAWLER", 70, 100, 60);
    species(6, "BULWARK", 70, 60, 100);
    species(7, "PEBBLIT", 40, 40, 60);
    species(8, "BOULDRON", 60, 60, 90);
    evolution(1, 0, 4, 16, 2);
    evolution(2, 0, 4, 32, 3);
    evolution(4, 0, 8, 20, 5);
    evolution(4, 1, 10, 20, 6);
    evolution(4, 2, 9, 20, 7);
    evolution(7, 0, 4, 10, 8);
    evolution(7, 1, 7, 0, 8); // a friendship-like level-up: never taken by a climb
    learnset(1, (const int[]) { 10, 1, 11, 1, 20, 12, 21, 14, 23, 15, 0 });
    learnset(2, (const int[]) { 30, 0, 31, 20, 32, 25, 0 });
    learnset(3, (const int[]) { 40, 0, 41, 34, 0 });
    learnset(5, (const int[]) { 50, 0, 0 });
    learnset(7, (const int[]) { 60, 8, 0 });
    learnset(8, (const int[]) { 70, 0, 0 });
    int pp[][2] = { { 10, 35 }, { 11, 40 }, { 20, 25 }, { 21, 20 }, { 30, 15 }, { 31, 10 }, { 32, 5 }, { 40, 10 },
                    { 41, 5 }, { 50, 30 }, { 60, 15 }, { 70, 10 } }; // 23: no PP, so it can't be taught
    for (size_t i = 0; i < sizeof pp / sizeof *pp; i++) move(pp[i][0], pp[i][1]);
    memset(&game, 0, sizeof game);
    game.kind = PD_GAME_EMERALD;
    game.title = "Made-up Monomyth";
    game.guide = PD_GUIDE_MONOMYTH;
    game.cfg = &CFG;
    game.rom = rom;
    game.romSize = sizeof rom;
    game.loadId = 4242;
}

// ---- The made-up memory ----

static uint8_t ewram[0x40000], iwram[0x8000];
static int failIn = -1; // the write this many writes from now fails, once (-1 = none)

static uint8_t* mem(uint32_t addr, size_t n) {
    if (addr >= 0x02000000 && addr + n <= 0x02000000 + sizeof ewram) return ewram + (addr - 0x02000000);
    if (addr >= 0x03000000 && addr + n <= 0x03000000 + sizeof iwram) return iwram + (addr - 0x03000000);
    return NULL;
}
static bool read_mem(void* ctx, uint32_t addr, void* out, size_t n) {
    (void) ctx;
    if (addr >= 0x08000000) {
        if (addr - 0x08000000 + n > sizeof rom) return false;
        memcpy(out, rom + (addr - 0x08000000), n);
        return true;
    }
    uint8_t* p = mem(addr, n);
    if (p) memcpy(out, p, n);
    return p != NULL;
}
static bool write_mem(void* ctx, uint32_t addr, const void* in, size_t n) {
    (void) ctx;
    uint8_t* p = mem(addr, n);
    if (!p || failIn-- == 0) return false;
    memcpy(p, in, n);
    return true;
}

struct mon {
    uint32_t pid, ot;
    int species, item, level, hp; // level: a party record's byte (a box one's follows from its EXP)
    uint32_t ivs;
    int evs[6];
    int moves[4];
    const char* nick; // NULL = the species' name
    bool egg;
};

// The record encrypted the game's way (Monomyth's key, its substructs by personality % 24), with its checksum.
static void make_rec(const struct mon* m, bool party, uint8_t* out) {
    memset(out, 0, party ? 100 : 80);
    put32(out, m->pid), put32(out + 4, m->ot);
    if (m->nick) text(out + 8, 10, m->nick);
    else memcpy(out + 8, at(NAMES + (uint32_t) m->species * 11), 10);
    out[0x13] = m->egg ? 0x06 : 0x02;
    uint8_t block[48] = { 0 };
    int off[4];
    pd_gen3_substructs(m->pid, off);
    const unsigned* row = pd_monomyth_exp_row(m->species);
    assert(row);
    put16(block + off[0], (unsigned) m->species);
    put16(block + off[0] + 2, (unsigned) m->item);
    put32(block + off[0] + 4, row[m->level]);
    block[off[0] + 8] = 0xFF; // every move's PP Ups
    for (int i = 0; i < 4; i++) {
        put16(block + off[1] + 2 * i, (unsigned) m->moves[i]);
        block[off[1] + 8 + i] = m->moves[i] ? 7 : 0;
    }
    for (int i = 0; i < 6; i++) block[off[2] + i] = (uint8_t) m->evs[i];
    put32(block + off[3] + 4, m->ivs | (m->egg ? 1u << 30 : 0));
    uint32_t key = pd_gen3_key(&pd_party_layout_monomyth, m->pid, m->ot);
    unsigned sum = 0;
    for (int i = 0; i < 12; i++) {
        uint32_t w = u32(block + 4 * i);
        sum = (sum + (w & 0xFFFF) + (w >> 16)) & 0xFFFF;
        put32(out + 0x20 + 4 * i, w ^ key);
    }
    put16(out + 0x1C, sum);
    if (party) {
        out[0x54] = (uint8_t) m->level;
        put16(out + 0x56, (unsigned) m->hp);
        put16(out + 0x58, 30); // its max HP as the game last worked it out
    }
}

// The record opened: its substruct bytes in the clear (false = its checksum is wrong).
static bool open_rec(const uint8_t* r, uint8_t block[48], int off[4]) {
    uint32_t key = pd_gen3_key(&pd_party_layout_monomyth, u32(r), u32(r + 4));
    unsigned sum = 0;
    for (int i = 0; i < 12; i++) {
        uint32_t w = u32(r + 0x20 + 4 * i) ^ key;
        put32(block + 4 * i, w);
        sum = (sum + (w & 0xFFFF) + (w >> 16)) & 0xFFFF;
    }
    pd_gen3_substructs(u32(r), off);
    return sum == u16(r + 0x1C);
}

static uint8_t* party_rec(int i) { return mem(CFG.playerParty + (uint32_t) i * 100, 100); }
static uint8_t* box_rec(int n) { return mem(STORAGE + 4 + (uint32_t) n * 80, 80); }

// Party: BUDLET LV 10 (hurt), SCRAPPY LV 12 (ATTACK over DEFENSE), PEBBLIT LV 5 with an EVERSTONE, an egg.
// PC: a nicknamed BUDLET LV 5 in box 1, a BLOOMET LV 40 above every target, a Bad Egg.
static void make_memory(void) {
    memset(ewram, 0, sizeof ewram);
    memset(iwram, 0, sizeof iwram);
    put32(mem(0x03001248, 4), STORAGE);
    put32(mem(CFG.saveBlock1Ptr, 4), SB1);
    *mem(CFG.playerPartyCount, 1) = 4;
    const struct mon party[4] = {
        { 0x1234567u, 0xABCD1234u, 1, 0, 10, 25, 0x3FFFFFFF, { 0 }, { 10, 11, 0, 0 }, NULL, false },
        { 0x0BADF00Du, 0x00010002u, 4, 0, 12, 30, 0, { 0 }, { 10, 0, 0, 0 }, NULL, false },
        { 0x77777777u, 0x00010002u, 7, EVERSTONE, 5, 0, 0, { 0 }, { 10, 0, 0, 0 }, "ROCKY", false },
        { 0x13579BDFu, 0x00010002u, 1, 0, 5, 0, 0, { 0 }, { 10, 0, 0, 0 }, "EGG", true },
    };
    for (int i = 0; i < 4; i++) make_rec(&party[i], true, party_rec(i));
    const struct mon pal = { 0x2468ACE0u, 0x00010002u, 1, 0, 5, 0, 0, { 0 }, { 10, 11, 0, 0 }, "PAL", false };
    const struct mon high = { 0x11112222u, 0x00010002u, 2, 0, 40, 0, 0, { 0 }, { 10, 30, 31, 32 }, NULL, false };
    make_rec(&pal, false, box_rec(0));
    make_rec(&high, false, box_rec(5));
    make_rec(&pal, false, box_rec(31)); // box 2's first: a Bad Egg once its checksum is off
    box_rec(31)[0x1C] ^= 0x55;
}

// ---- The core ----

static struct pd_lvl_flow flow;

static const struct pd_lvl_plan* plan_for(const struct pd_lvl_flow* f, uint32_t addr) {
    for (int i = 0; i < f->planCount; i++)
        if (f->slots[f->plans[i].slot].addr == addr) return &f->plans[i];
    return NULL;
}

static void test_tables(void) {
    const struct pd_lvl_tables* t = pd_lvl_tables_for(&game);
    assert(t && t->storagePtr == 0x03001248 && t->everstone == EVERSTONE);
    // Another build, other code where the lock is, or no DEX: not offered.
    struct pd_config other = CFG;
    other.wildHeaders = 0x089C0000;
    struct pd_game g = game;
    g.cfg = &other;
    assert(!pd_lvl_tables_for(&g));
    other = CFG;
    other.dexEvolutions = 0;
    assert(!pd_lvl_tables_for(&g));
    g = game;
    g.guide = PD_GUIDE_EMERALD;
    assert(!pd_lvl_tables_for(&g));
    at(FIELD_LOCKED)[3] ^= 1;
    assert(!pd_lvl_tables_for(&game));
    at(FIELD_LOCKED)[3] ^= 1;
    assert(pd_lvl_tables_for(&game) == t);
}

static void test_roster(void) {
    const struct pd_lvl_tables* t = pd_lvl_tables_for(&game);
    make_memory();
    assert(pd_lvl_read_roster(&game, t, read_mem, NULL, &flow));
    assert(flow.count == 4 + 3); // the whole party, the three filled box slots
    int sp, lv;
    assert(pd_lvl_climber(&game, flow.slots[0].rec, true, &sp, &lv) && sp == 1 && lv == 10);
    assert(!pd_lvl_climber(&game, flow.slots[3].rec, true, &sp, &lv)); // the egg
    assert(pd_lvl_climber(&game, flow.slots[4].rec, false, &sp, &lv) && sp == 1 && lv == 5); // by its EXP
    assert(!pd_lvl_climber(&game, flow.slots[6].rec, false, &sp, &lv)); // the Bad Egg
    pd_lvl_offer(&game, NULL, &flow, 0);
    assert(flow.step == PD_LVL_STEP_WHO && flow.highest == 40 && flow.bossLevel == 0);
    assert(flow.lowest[PD_LVL_ALL] == 5 && flow.lowest[PD_LVL_PARTY_ONLY] == 5 && flow.lowest[PD_LVL_PC_ONLY] == 5);
    int from, to;
    assert(pd_lvl_pickable(&flow, PD_LVL_ALL, &from, &to) && from == 6 && to == 40);
    flow.levelCap = 30;
    assert(pd_lvl_pickable(&flow, PD_LVL_ALL, &from, &to) && to == 30);
    flow.levelCap = 6;
    assert(!pd_lvl_pickable(&flow, PD_LVL_ALL, &from, &to)); // one level isn't a pick
    flow.levelCap = 0;
    // Storage not set up yet: nothing to read.
    put32(mem(0x03001248, 4), 0);
    static struct pd_lvl_flow none;
    assert(!pd_lvl_read_roster(&game, t, read_mem, NULL, &none));
    put32(mem(0x03001248, 4), STORAGE);
}

static void test_plans(void) {
    const struct pd_lvl_tables* t = pd_lvl_tables_for(&game);
    assert(pd_lvl_plan_all(&game, t, &flow, 35, PD_LVL_PARTY_ONLY) == 3);
    assert(pd_lvl_plan_all(&game, t, &flow, 35, PD_LVL_PC_ONLY) == 1); // LV 40 is past it already
    assert(pd_lvl_plan_all(&game, t, &flow, 35, PD_LVL_ALL) == 4 && flow.level == 35);
    // Two level evolutions on the way, each stage's moves as it gets there, what it knows left out, 23 kept (the
    // question skips it).
    const struct pd_lvl_plan* p = plan_for(&flow, CFG.playerParty);
    assert(p && p->oldSpecies == 1 && p->species == 3 && p->oldLevel == 10 && p->newLevel == 35);
    assert(p->stageCount == 2 && p->stages[0] == 2 && p->stages[1] == 3);
    static const uint16_t learn[] = { 20, 21, 23, 30, 31, 32, 40, 41 };
    assert(p->learnCount == 8 && !memcmp(p->learnable, learn, sizeof learn));
    assert(p->known[0] == 10 && p->known[1] == 11 && !p->known[2]);
    // ATTACK over DEFENSE at LV 20 takes the first link, not the other two.
    p = plan_for(&flow, CFG.playerParty + 100);
    assert(p && p->species == 5 && p->stageCount == 1 && p->learnCount == 1 && p->learnable[0] == 50);
    // The EVERSTONE: it climbs, it doesn't evolve, and only its own moves come.
    p = plan_for(&flow, CFG.playerParty + 200);
    assert(p && p->species == 7 && !p->stageCount && p->learnCount == 1 && p->learnable[0] == 60);
    // The PC's: from LV 5.
    p = plan_for(&flow, STORAGE + 4);
    assert(p && p->species == 3 && p->oldLevel == 5);
    // DEFENSE over ATTACK: the other way.
    species(4, "SCRAPPY", 50, 40, 80);
    p = plan_for(&flow, CFG.playerParty + 100);
    struct pd_lvl_plan q;
    assert(pd_lvl_plan_one(&game, t, flow.slots[p->slot].rec, true, 35, &q) && q.species == 6);
    species(4, "SCRAPPY", 50, 80, 40);
    // Below the target already: nothing.
    assert(!pd_lvl_plan_one(&game, t, flow.slots[0].rec, true, 10, &q));
}

static void test_questions(void) {
    const struct pd_lvl_tables* t = pd_lvl_tables_for(&game);
    pd_lvl_plan_all(&game, t, &flow, 35, PD_LVL_ALL);
    pd_lvl_ask_start(&flow);
    int pi = (int) (plan_for(&flow, CFG.playerParty) - flow.plans), plan, mv;
    // The two free slots take 20 and 21, 23 can't be taught, so the first question is 30.
    assert(pd_lvl_question(&game, t, &flow, &plan, &mv) && plan == pi && mv == 30);
    pd_lvl_answer(&flow, 0); // forget 10
    assert(pd_lvl_question(&game, t, &flow, &plan, &mv) && plan == pi && mv == 31);
    pd_lvl_answer(&flow, -1);
    assert(pd_lvl_question(&game, t, &flow, &plan, &mv) && mv == 32);
    pd_lvl_answer(&flow, -1);
    assert(pd_lvl_question(&game, t, &flow, &plan, &mv) && mv == 40);
    pd_lvl_answer(&flow, 1); // forget 11
    assert(pd_lvl_question(&game, t, &flow, &plan, &mv) && mv == 41);
    pd_lvl_answer(&flow, -1);
    // SCRAPPY's and PEBBLIT's free slots take theirs without a question; PAL's take 20 and 21, then 30 asks.
    const struct pd_lvl_plan* pal = plan_for(&flow, STORAGE + 4);
    assert(pd_lvl_question(&game, t, &flow, &plan, &mv) && plan == (int) (pal - flow.plans) && mv == 30);
    pd_lvl_skip_rest(&flow); // what it took already stays (as upstream's session)
    assert(!pd_lvl_question(&game, t, &flow, &plan, &mv));
    const struct pd_lvl_plan* p = &flow.plans[pi];
    assert(p->moves[0] == 30 && p->moves[1] == 40 && p->moves[2] == 20 && p->moves[3] == 21);
    assert(plan_for(&flow, CFG.playerParty + 100)->moves[1] == 50);
    assert(plan_for(&flow, CFG.playerParty + 200)->moves[1] == 60);
    assert(pal->moves[0] == 10 && pal->moves[1] == 11 && pal->moves[2] == 20 && pal->moves[3] == 21);
    for (int i = 0; i < flow.planCount; i++)
        flow.plans[i].teach = memcmp(flow.plans[i].moves, flow.plans[i].known, sizeof flow.plans[i].moves) != 0;
}

static void stats_of(int sp, uint32_t ivs, int level, int out[6]) {
    const uint8_t* b = at(SPECIES_INFO + (uint32_t) sp * 24);
    for (int i = 0; i < 6; i++) {
        int n = (2 * b[i] + (int) (ivs >> (5 * i) & 0x1F)) * level / 100;
        out[i] = i == 0 ? n + level + 10 : n + 5;
    }
}

static void test_apply(void) {
    const struct pd_lvl_tables* t = pd_lvl_tables_for(&game);
    uint8_t before[100], untouched[80];
    // Something moved since the read: nothing is written.
    memcpy(before, party_rec(1), 100);
    party_rec(1)[0x56] = 3;
    assert(pd_lvl_apply(&game, t, &flow, read_mem, write_mem, NULL) == PD_LVL_CHANGED);
    assert(u16(party_rec(0) + 0x1C) == u16(flow.slots[0].rec + 0x1C));
    memcpy(party_rec(1), before, 100);
    // A write that fails half way: everything is put back.
    memcpy(untouched, box_rec(0), 80);
    failIn = 2;
    assert(pd_lvl_apply(&game, t, &flow, read_mem, write_mem, NULL) == PD_LVL_FAILED);
    failIn = -1;
    assert(!memcmp(party_rec(0), flow.slots[0].rec, 100) && !memcmp(box_rec(0), untouched, 80));

    assert(pd_lvl_apply(&game, t, &flow, read_mem, write_mem, NULL) == PD_LVL_DONE);
    uint8_t block[48];
    int off[4];
    // BUDLET: GROVELORD now, renamed (it went by its species' name), LV 35 by its EXP and its byte, stats worked out,
    // its damage carried over, the moves answered with full PP and no PP Ups on the changed ones.
    uint8_t* r = party_rec(0);
    assert(open_rec(r, block, off));
    assert(u16(block + off[0]) == 3 && u32(block + off[0] + 4) == pd_monomyth_exp_row(3)[35] && r[0x54] == 35);
    assert(!memcmp(r + 8, at(NAMES + 3 * 11), 10));
    int st[6];
    stats_of(3, 0x3FFFFFFF, 35, st);
    for (int i = 0; i < 6; i++) assert(u16(r + 0x58 + 2 * i) == st[i]);
    assert(u16(r + 0x56) == 25 + st[0] - 30);
    assert(u16(block + off[1]) == 30 && u16(block + off[1] + 2) == 40 && u16(block + off[1] + 4) == 20 &&
           u16(block + off[1] + 6) == 21);
    assert(block[off[1] + 8] == 15 && block[off[1] + 9] == 10 && block[off[1] + 10] == 25 && block[off[1] + 11] == 20);
    assert(block[off[0] + 8] == 0); // every slot changed: no PP Ups left
    // SCRAPPY: BRAWLER, its first slot's PP Ups kept.
    r = party_rec(1);
    assert(open_rec(r, block, off) && u16(block + off[0]) == 5 && block[off[0] + 8] == 0xF3);
    // PEBBLIT holds its EVERSTONE: LV 35, still itself, still ROCKY, fainted still.
    r = party_rec(2);
    assert(open_rec(r, block, off) && u16(block + off[0]) == 7 && r[0x54] == 35 && u16(r + 0x56) == 0);
    uint8_t rocky[10];
    text(rocky, 10, "ROCKY");
    assert(!memcmp(r + 8, rocky, 10));
    // The egg, the LV 40 and the Bad Egg: as they were.
    assert(!memcmp(party_rec(3), flow.slots[3].rec, 100));
    assert(!memcmp(box_rec(5), flow.slots[5].rec, 80) && !memcmp(box_rec(31), flow.slots[6].rec, 80));
    // PAL in the PC: GROVELORD by its EXP, its nickname kept, nothing past the 80 bytes.
    r = box_rec(0);
    assert(open_rec(r, block, off) && u16(block + off[0]) == 3 && u32(block + off[0] + 4) == pd_monomyth_exp_row(3)[35]);
    uint8_t pal[10];
    text(pal, 10, "PAL");
    assert(!memcmp(r + 8, pal, 10) && !box_rec(1)[0] && !box_rec(1)[0x1C]);
    assert(u16(block + off[1]) == 10 && u16(block + off[1] + 4) == 20 && block[off[1] + 10] == 25 &&
           block[off[0] + 8] == 0x0F); // the slots it kept keep their PP Ups
    int sp, lv;
    assert(pd_lvl_climber(&game, r, false, &sp, &lv) && sp == 3 && lv == 35);
    // Again on what's there now: it changed, so nothing.
    assert(pd_lvl_apply(&game, t, &flow, read_mem, write_mem, NULL) == PD_LVL_CHANGED);
    pd_lvl_notice(&flow, PD_LVL_DONE, 4);
    assert(flow.step == PD_LVL_STEP_NOTICE && !strncmp(flow.notice, "4 POK", 5));
}

// ---- The pop-ups ----

static uint32_t pixels[480 * 360];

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
static void shot(const struct pd_canvas* c, const char* name, int w, int h) {
    const char* dir = getenv("PD_LVL_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/lvl-%s-%dx%d.png", dir, name, w, h);
    pd_png_write(path, c->w, c->h, c->px);
}

static void test_popups(int w, int h, bool androidMenus) {
    make_memory();
    const struct pd_lvl_tables* t = pd_lvl_tables_for(&game);
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    // The desktop host's SETTINGS (main.c), in either look.
    struct pd_host_info host = { .batteryPct = -1, .nowMs = 1700000000000LL, .fullSettings = true,
                                 .androidMenus = androidMenus };
    struct pd_snapshot snap = { .valid = true, .partyCount = 1, .hour = -1 };
    snap.party[0].species = 1;
    snap.party[0].level = 10;
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);

    // No row without the host's say-so; with it, a row under SETTINGS that asks the host to read the roster.
    ui.tab = PD_TAB_SETTINGS;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(hit_id(&ui, HIT_SETTING + SETTING_LEVEL_UP) < 0);
    ui.levelUp = &flow;
    flow.step = PD_LVL_STEP_NONE;
    host.levelUpFits = true;
    bool found = false;
    for (int scroll = 0; scroll < 4000 && !found; scroll += 40) {
        ui.settingsScroll = scroll;
        pd_ui_draw(&ui, &c, &game, &snap, &host);
        found = hit_id(&ui, HIT_SETTING + SETTING_LEVEL_UP) >= 0;
    }
    assert(found);
    tap(&ui, HIT_SETTING + SETTING_LEVEL_UP);
    assert(pd_ui_take_action(&ui) == PD_ACTION_LEVEL_UP);
    // The host's part (main.c): read, offer, open.
    assert(pd_lvl_read_roster(&game, t, read_mem, NULL, &flow));
    pd_lvl_offer(&game, &snap, &flow, 0);
    ui.overlay = PD_OVERLAY_LEVEL_UP;

    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "who", w, h);
    tap(&ui, HIT_OPTION + PD_LVL_PARTY_ONLY);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.step == PD_LVL_STEP_TARGET && flow.scope == PD_LVL_PARTY_ONLY);
    shot(&c, "target", w, h);
    tap(&ui, HIT_OPTION + 2);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    int from, to;
    assert(pd_lvl_pickable(&flow, PD_LVL_PARTY_ONLY, &from, &to) && from == 6 && to >= 40);
    assert(flow.step == PD_LVL_STEP_PICK && flow.level == to); // from the top
    tap(&ui, HIT_LVL_STEP + 3); // +10: no higher
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.level == to);
    for (int i = 0; i < 12; i++) {
        tap(&ui, HIT_LVL_STEP + 0);
        pd_ui_draw(&ui, &c, &game, &snap, &host);
    }
    assert(flow.level == 6); // no lower than one past the lowest
    for (int i = 0; i < 29; i++) {
        tap(&ui, HIT_LVL_STEP + 2);
        pd_ui_draw(&ui, &c, &game, &snap, &host);
    }
    assert(flow.level == 35);
    shot(&c, "pick", w, h);
    tap(&ui, HIT_YES);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.step == PD_LVL_STEP_MOVES && flow.planCount == 3);
    shot(&c, "moves", w, h);
    tap(&ui, HIT_OPTION + 1); // ASK FOR EACH
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.step == PD_LVL_STEP_CONFIRM && flow.ask);
    shot(&c, "confirm", w, h);
    tap(&ui, HIT_YES);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.step == PD_LVL_STEP_ASK);
    shot(&c, "ask", w, h);
    tap(&ui, HIT_OPTION + 0); // forget the first move for 30
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.step == PD_LVL_STEP_ASK);
    tap(&ui, HIT_OPTION + 5); // SKIP THE REST
    assert(flow.step == PD_LVL_STEP_WRITE && ui.overlay == PD_OVERLAY_NONE);
    assert(pd_ui_take_action(&ui) == PD_ACTION_LEVEL_UP_APPLY);
    // The host writes, then shows what happened.
    pd_lvl_notice(&flow, pd_lvl_apply(&game, t, &flow, read_mem, write_mem, NULL), flow.planCount);
    ui.overlay = PD_OVERLAY_LEVEL_UP;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "notice", w, h);
    assert(!strncmp(flow.notice, "3 POK", 5));
    uint8_t block[48];
    int off[4];
    assert(open_rec(party_rec(0), block, off) && u16(block + off[0]) == 3 && u16(block + off[1]) == 30);
    assert(open_rec(box_rec(0), block, off) && u16(block + off[0]) == 1); // PARTY ONLY: the PC's as it was
    tap(&ui, HIT_YES);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_NONE && flow.step == PD_LVL_STEP_NONE);

    // A scope with nobody to climb isn't picked; CANCEL closes; a target nobody's below says so.
    pd_lvl_read_roster(&game, t, read_mem, NULL, &flow);
    pd_lvl_offer(&game, &snap, &flow, 0);
    ui.overlay = PD_OVERLAY_LEVEL_UP;
    flow.lowest[PD_LVL_PC_ONLY] = 0;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "who-na", w, h);
    tap(&ui, HIT_OPTION + PD_LVL_PC_ONLY);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.step == PD_LVL_STEP_WHO);
    tap(&ui, HIT_OPTION + PD_LVL_PARTY_ONLY);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    flow.highest = 5; // as if everyone were there
    tap(&ui, HIT_OPTION + 0);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(flow.step == PD_LVL_STEP_NOTICE);
    tap(&ui, HIT_YES);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(ui.overlay == PD_OVERLAY_NONE);
    // NOT NOW, as the host shows it off the field.
    pd_lvl_notice(&flow, PD_LVL_NOT_NOW, 0);
    ui.overlay = PD_OVERLAY_LEVEL_UP;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "not-now", w, h);
    tap(&ui, HIT_YES);
    assert(ui.overlay == PD_OVERLAY_NONE);
}

int main(void) {
    make_rom();
    test_tables();
    test_roster();
    test_plans();
    test_questions();
    test_apply();
    test_popups(320, 240, true);
    test_popups(480, 360, false);
    puts("level up all: ok");
    return 0;
}

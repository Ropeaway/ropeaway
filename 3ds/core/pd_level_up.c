// SPDX-License-Identifier: GPL-3.0-or-later
// LEVEL UP ALL: see pd_level_up.h.
#include "pd_level_up.h"

#include <stdio.h>
#include <string.h>

#include "pd_dex.h"
#include "pd_dex_details.h"
#include "pd_game.h"
#include "pd_monomyth_exp.h"
#include "pd_romart.h"
#include "pd_snapshot.h"
#include "pd_ui.h"

enum {
    BOX_SIZE = 80,
    PARTY_RECORD = 100,
    STORAGE_RECORDS = 4,
    SUBSTRUCTS = 0x20,
    CHECKSUM = 0x1C,
    PARTY_LEVEL = 0x54,
    PARTY_HP = 0x56,
    PARTY_MAX_HP = 0x58,
    GROWTH_SPECIES = 0,
    GROWTH_ITEM = 2,
    GROWTH_EXP = 4,
    GROWTH_PP_BONUSES = 8,
    ATTACKS_PP = 8,
    NICKNAME = 8,
    NICKNAME_LEN = 10,
    NAME_STRIDE = 11,
    MOVE_STRIDE = 16,
    MOVE_PP = 5,
    MISC_IV_WORD = 4,
    STAT_ATK = 1,
    STAT_DEF = 2,
};
#define EWRAM_START 0x02000000u
#define EWRAM_END 0x02040000u

// Monomyth v1.0: the storage pointer beside the save blocks', its name and move tables, EVERSTONE its item 206, the
// field lock FIELD_ITEMS_MONOMYTH's. v1.1: the species block moved +0x488 and the field code +0x1EC (the same bytes).
static const struct pd_lvl_tables MONOMYTH[] = {
    { 0x089C2E58, 0x03001248, 0x084E8BBC, 0x084F17E0, 206, 0x080907E4, 0x3E311A26 },
    { 0x089C3284, 0x03001248, 0x084E9044, 0x084F1C68, 206, 0x080909D0, 0x3E311A26 },
};

static uint16_t u16(const uint8_t* b) { return (uint16_t) (b[0] | b[1] << 8); }
static uint32_t u32(const uint8_t* b) { return (uint32_t) b[0] | (uint32_t) b[1] << 8 | (uint32_t) b[2] << 16 | (uint32_t) b[3] << 24; }
static void put16(uint8_t* b, unsigned v) { b[0] = (uint8_t) v, b[1] = (uint8_t) (v >> 8); }
static void put32(uint8_t* b, uint32_t v) { for (int i = 0; i < 4; i++) b[i] = (uint8_t) (v >> (8 * i)); }

const struct pd_lvl_tables* pd_lvl_tables_for(const struct pd_game* g) {
    if (!g || !g->cfg || !g->rom || (g->guide != PD_GUIDE_MONOMYTH && g->guide != PD_GUIDE_MONOMYTH_V1_1) || !g->cfg->partyLayout ||
        !g->cfg->partyLayout->monomythKey || !g->cfg->speciesInfo || !g->cfg->baseStats || !pd_dex_has_details(g))
        return NULL;
    for (size_t i = 0; i < sizeof MONOMYTH / sizeof *MONOMYTH; i++)
        if (g->cfg->wildHeaders == MONOMYTH[i].wildHeaders) {
            const uint8_t* code = pd_rom_at(g, MONOMYTH[i].fieldLocked & ~1u, 32);
            return code && pd_crc32(code, 32) == MONOMYTH[i].lockedCrc ? &MONOMYTH[i] : NULL;
        }
    return NULL;
}

// A record's 48 substruct bytes in the clear, and where each substruct sits in them.
struct opened {
    uint8_t block[48];
    int growth, attacks, evs, misc;
};

static bool open_rec(const struct pd_game* g, const uint8_t* r, struct opened* o) {
    uint32_t key = pd_gen3_key(g->cfg->partyLayout, u32(r), u32(r + 4));
    unsigned sum = 0;
    for (int i = 0; i < 12; i++) {
        uint32_t w = u32(r + SUBSTRUCTS + i * 4) ^ key;
        put32(o->block + i * 4, w);
        sum = (sum + (w & 0xFFFF) + (w >> 16)) & 0xFFFF;
    }
    if (sum != u16(r + CHECKSUM)) return false; // the game's Bad Egg, left as it is
    int off[4];
    pd_gen3_substructs(u32(r), off);
    o->growth = off[0], o->attacks = off[1], o->evs = off[2], o->misc = off[3];
    return true;
}

// [o]'s bytes encrypted back into [out] (a copy of the record), with their new checksum.
static void seal(const struct pd_game* g, const struct opened* o, uint8_t* out) {
    uint32_t key = pd_gen3_key(g->cfg->partyLayout, u32(out), u32(out + 4));
    unsigned sum = 0;
    for (int i = 0; i < 12; i++) {
        uint32_t w = u32(o->block + i * 4);
        sum = (sum + (w & 0xFFFF) + (w >> 16)) & 0xFFFF;
        put32(out + SUBSTRUCTS + i * 4, w ^ key);
    }
    put16(out + CHECKSUM, sum);
}

// The record's species once opened; 0 = an empty slot, an egg or a Bad Egg.
static int hatched_species(const struct pd_game* g, const uint8_t* rec, const struct opened* o) {
    const struct pd_party_layout* l = g->cfg->partyLayout;
    int species = u16(o->block + o->growth + GROWTH_SPECIES);
    bool egg = (rec[l->flags] & l->eggMask) || (u32(o->block + o->misc + MISC_IV_WORD) >> 30 & 1);
    return egg ? 0 : species;
}

static int level_from_exp(const unsigned* row, uint32_t exp) {
    int level = 1;
    while (level < 100 && exp >= row[level + 1]) level++;
    return level;
}

static bool climber(const struct pd_game* g, const uint8_t* rec, bool party, struct opened* o, int* species, int* level) {
    if (!open_rec(g, rec, o)) return false;
    int sp = hatched_species(g, rec, o);
    const unsigned* row = sp ? pd_monomyth_exp_row(sp) : NULL;
    if (!row) return false;
    *species = sp;
    *level = party ? rec[PARTY_LEVEL] : level_from_exp(row, u32(o->block + o->growth + GROWTH_EXP));
    return true;
}

bool pd_lvl_climber(const struct pd_game* g, const uint8_t* rec, bool party, int* species, int* level) {
    struct opened o;
    return g && g->cfg && g->cfg->partyLayout && climber(g, rec, party, &o, species, level);
}

bool pd_lvl_read_roster(const struct pd_game* g, const struct pd_lvl_tables* t, pd_lvl_read_fn read, void* ctx,
                        struct pd_lvl_flow* f) {
    memset(f, 0, sizeof *f);
    uint8_t w[4];
    if (!t || !read(ctx, t->storagePtr, w, 4)) return false;
    uint32_t storage = u32(w);
    if (storage < EWRAM_START || storage >= EWRAM_END) return false;
    uint8_t countByte = 0;
    if (!read(ctx, g->cfg->playerPartyCount, &countByte, 1)) return false;
    int count = countByte > PD_LVL_PARTY ? PD_LVL_PARTY : countByte;
    for (int i = 0; i < count; i++) {
        struct pd_lvl_slot* s = &f->slots[f->count];
        s->addr = g->cfg->playerParty + (uint32_t) (i * PARTY_RECORD);
        s->party = true;
        if (!read(ctx, s->addr, s->rec, PARTY_RECORD)) return false;
        f->count++;
    }
    uint32_t first = storage + STORAGE_RECORDS;
    for (int n = 0; n < PD_LVL_BOX_SLOTS; n++) {
        struct pd_lvl_slot* s = &f->slots[f->count];
        memset(s, 0, sizeof *s);
        s->addr = first + (uint32_t) (n * BOX_SIZE);
        if (!read(ctx, s->addr, s->rec, BOX_SIZE)) return false;
        bool empty = true;
        for (int k = 0; k < BOX_SIZE && empty; k++) empty = !s->rec[k];
        if (!empty) f->count++;
    }
    return true;
}

static bool in_scope(enum pd_lvl_scope scope, bool party) {
    return scope == PD_LVL_ALL || (scope == PD_LVL_PARTY_ONLY) == party;
}

void pd_lvl_offer(const struct pd_game* g, const struct pd_snapshot* s, struct pd_lvl_flow* f, int levelCap) {
    f->highest = 1;
    bool any = false;
    for (int i = 0; i < f->count; i++) {
        int species, level;
        if (!pd_lvl_climber(g, f->slots[i].rec, f->slots[i].party, &species, &level)) continue;
        if (!any || level > f->highest) f->highest = level;
        any = true;
        for (int k = 0; k < PD_LVL_SCOPES; k++)
            if (in_scope((enum pd_lvl_scope) k, f->slots[i].party) && (!f->lowest[k] || level < f->lowest[k]))
                f->lowest[k] = level;
    }
    f->bossName[0] = 0;
    f->bossLevel = s ? pd_ui_next_boss(g, s, f->bossName, sizeof f->bossName) : 0;
    f->levelCap = levelCap;
    f->step = PD_LVL_STEP_WHO;
    f->scope = PD_LVL_ALL;
    f->planCount = 0;
}

bool pd_lvl_pickable(const struct pd_lvl_flow* f, enum pd_lvl_scope scope, int* from, int* to) {
    int low = f->lowest[scope];
    if (!low) return false;
    int cap = f->highest > f->bossLevel ? f->highest : f->bossLevel;
    if (f->levelCap > 0 && f->levelCap < cap) cap = f->levelCap;
    if (cap > 100) cap = 100;
    *from = low + 1;
    *to = cap;
    return *from < *to;
}

// The species' base stats (HP, ATTACK, DEFENSE, SPEED, SP. ATK, SP. DEF) from gBaseStats.
static bool base_stats(const struct pd_game* g, int species, int base[6]) {
    const struct pd_base_stats* bs = g->cfg->baseStats;
    if (!bs || species <= 0) return false;
    const uint8_t* b = pd_rom_at(g, g->cfg->speciesInfo + (uint32_t) species * (uint32_t) bs->stride, 12);
    if (!b) return false;
    for (int i = 0; i < 6; i++) base[i] = bs->statsU16 ? u16(b + 2 * i) : b[i];
    return true;
}

// CalculateMonStats for Monomyth: its natures change no stat, and it has no Shedinja.
static void climbed_stats(const int base[6], const struct opened* o, int level, int out[6]) {
    uint32_t ivs = u32(o->block + o->misc + MISC_IV_WORD);
    for (int i = 0; i < 6; i++) {
        int iv = (int) (ivs >> (5 * i) & 0x1F), ev = o->block[o->evs + i];
        int n = (2 * base[i] + iv + ev / 4) * level / 100;
        out[i] = i == 0 ? n + level + 10 : n + 5;
    }
}

// Whether [e] is a link the climb takes at level [l]: a level, and at most ATTACK against DEFENSE beside it.
static bool evolves_at(const struct pd_game* g, const struct pd_evo* e, int l, const struct opened* o) {
    int p = e->param;
    if (p < 1 || p > 100) return false; // a level-up at any level (friendship, held items...) isn't a level
    switch (e->method) {
    case 4: case 13: return l >= p;
    case 8: case 9: case 10: {
        int base[6], stats[6];
        if (l < p || !base_stats(g, e->from, base)) return false;
        climbed_stats(base, o, l, stats);
        int cmp = stats[STAT_ATK] > stats[STAT_DEF] ? 1 : stats[STAT_ATK] == stats[STAT_DEF] ? 0 : -1;
        return cmp == (e->method == 8 ? 1 : e->method == 9 ? 0 : -1);
    }
    default: return false;
    }
}

static void add_move(struct pd_lvl_plan* p, int move) {
    if (move <= 0 || p->learnCount >= PD_LVL_LEARN) return;
    for (int i = 0; i < p->learnCount; i++)
        if (p->learnable[i] == move) return;
    p->learnable[p->learnCount++] = (uint16_t) move;
}

// [stage]'s moves at level [l] (and its evolution moves, level 0, with [evolved]).
static void moves_at(const struct pd_game* g, int stage, int l, bool evolved, struct pd_lvl_plan* p) {
    struct pd_level_move moves[64];
    int n = pd_dex_level_moves(g, stage, moves, 64);
    for (int i = 0; i < n; i++)
        if (moves[i].level == l || (evolved && moves[i].level == 0)) add_move(p, moves[i].move);
}

bool pd_lvl_plan_one(const struct pd_game* g, const struct pd_lvl_tables* t, const uint8_t* rec, bool party, int target,
                     struct pd_lvl_plan* out) {
    struct opened o;
    int species, level;
    if (!climber(g, rec, party, &o, &species, &level) || level >= target) return false;
    memset(out, 0, sizeof *out);
    for (int i = 0; i < 4; i++) out->known[i] = out->moves[i] = u16(o.block + o.attacks + 2 * i);
    bool canEvolve = u16(o.block + o.growth + GROWTH_ITEM) != t->everstone;
    int stage = species;
    struct pd_evo evos[8];
    int evoCount = pd_dex_evos_from(g, stage, evos, 8);
    // The way a Pokemon climbs in play: each level's moves, then its evolution, then what the new stage learns there.
    for (int l = level + 1; l <= target; l++) {
        moves_at(g, stage, l, false, out);
        while (canEvolve && out->stageCount < PD_LVL_STAGES) {
            int next = 0;
            for (int k = 0; k < evoCount && !next; k++)
                if (evolves_at(g, &evos[k], l, &o)) next = evos[k].to;
            if (!next) break;
            stage = next;
            out->stages[out->stageCount++] = (uint16_t) stage;
            evoCount = pd_dex_evos_from(g, stage, evos, 8);
            moves_at(g, stage, l, true, out);
        }
    }
    // Only what it doesn't know already.
    int n = 0;
    for (int i = 0; i < out->learnCount; i++) {
        bool known = false;
        for (int k = 0; k < 4; k++) known |= out->known[k] == out->learnable[i];
        if (!known) out->learnable[n++] = out->learnable[i];
    }
    out->learnCount = n;
    out->oldLevel = level;
    out->newLevel = target;
    out->species = stage;
    out->oldSpecies = species;
    return true;
}

int pd_lvl_plan_all(const struct pd_game* g, const struct pd_lvl_tables* t, struct pd_lvl_flow* f, int target,
                    enum pd_lvl_scope scope) {
    f->planCount = 0;
    f->level = target;
    for (int i = 0; i < f->count && f->planCount < PD_LVL_SLOTS; i++) {
        if (!in_scope(scope, f->slots[i].party)) continue;
        struct pd_lvl_plan* p = &f->plans[f->planCount];
        if (pd_lvl_plan_one(g, t, f->slots[i].rec, f->slots[i].party, target, p)) {
            p->slot = i;
            f->planCount++;
        }
    }
    return f->planCount;
}

static int move_pp(const struct pd_game* g, const struct pd_lvl_tables* t, int move) {
    const uint8_t* b = move > 0 ? pd_rom_at(g, t->battleMoves + (uint32_t) move * MOVE_STRIDE + MOVE_PP, 1) : NULL;
    return b ? *b : 0;
}

void pd_lvl_ask_start(struct pd_lvl_flow* f) {
    for (int i = 0; i < f->planCount; i++) memcpy(f->plans[i].moves, f->plans[i].known, sizeof f->plans[i].moves);
    f->qPlan = f->qNext = 0;
}

bool pd_lvl_question(const struct pd_game* g, const struct pd_lvl_tables* t, struct pd_lvl_flow* f, int* plan,
                     int* move) {
    while (f->qPlan < f->planCount) {
        struct pd_lvl_plan* p = &f->plans[f->qPlan];
        while (f->qNext < p->learnCount) {
            int m = p->learnable[f->qNext];
            if (!move_pp(g, t, m)) { // can't be taught
                f->qNext++;
                continue;
            }
            int free = -1;
            for (int k = 0; k < 4 && free < 0; k++)
                if (!p->moves[k]) free = k;
            if (free >= 0) { // a free slot takes it without a question
                p->moves[free] = (uint16_t) m;
                f->qNext++;
                continue;
            }
            *plan = f->qPlan;
            *move = m;
            return true;
        }
        f->qPlan++;
        f->qNext = 0;
    }
    return false;
}

void pd_lvl_answer(struct pd_lvl_flow* f, int forgetSlot) {
    if (f->qPlan >= f->planCount) return;
    struct pd_lvl_plan* p = &f->plans[f->qPlan];
    if (forgetSlot >= 0 && forgetSlot < 4 && f->qNext < p->learnCount) p->moves[forgetSlot] = p->learnable[f->qNext];
    f->qNext++;
}

void pd_lvl_skip_rest(struct pd_lvl_flow* f) {
    f->qPlan = f->planCount;
}

// The species' name as the game's text, 10 bytes with 0xFF after its end.
static bool species_text(const struct pd_game* g, const struct pd_lvl_tables* t, int species, uint8_t out[NICKNAME_LEN]) {
    const uint8_t* raw = pd_rom_at(g, t->speciesNames + (uint32_t) species * NAME_STRIDE, NICKNAME_LEN);
    if (!raw) return false;
    bool ended = false;
    for (int i = 0; i < NICKNAME_LEN; i++) {
        ended |= raw[i] == 0xFF;
        out[i] = ended ? 0xFF : raw[i];
    }
    return true;
}

static bool text_equals(const uint8_t* a, const uint8_t* b) {
    for (int i = 0; i < NICKNAME_LEN; i++) {
        if (a[i] != b[i]) return false;
        if (a[i] == 0xFF) return true;
    }
    return true;
}

bool pd_lvl_raise(const struct pd_game* g, const struct pd_lvl_tables* t, const uint8_t* rec, bool party,
                  const struct pd_lvl_plan* plan, uint8_t* out) {
    struct opened o;
    const unsigned* row = pd_monomyth_exp_row(plan->species); // the last stage's curve: an evolution can change it
    if (!open_rec(g, rec, &o) || !row || plan->newLevel < 1 || plan->newLevel > 100) return false;
    memset(out, 0, PARTY_RECORD);
    memcpy(out, rec, party ? PARTY_RECORD : BOX_SIZE);
    put16(o.block + o.growth + GROWTH_SPECIES, (unsigned) plan->species);
    put32(o.block + o.growth + GROWTH_EXP, row[plan->newLevel]);
    if (plan->teach) {
        // A changed slot gets the new move's full PP and loses its PP Ups, as the game does.
        unsigned bonuses = o.block[o.growth + GROWTH_PP_BONUSES];
        for (int i = 0; i < 4; i++) {
            if (u16(o.block + o.attacks + 2 * i) == plan->moves[i]) continue;
            int pp = move_pp(g, t, plan->moves[i]);
            if (!pp) return false;
            put16(o.block + o.attacks + 2 * i, plan->moves[i]);
            o.block[o.attacks + ATTACKS_PP + i] = (uint8_t) pp;
            bonuses &= ~(3u << (i * 2));
        }
        o.block[o.growth + GROWTH_PP_BONUSES] = (uint8_t) bonuses;
    }
    seal(g, &o, out);
    if (plan->species != plan->oldSpecies) {
        // EvolutionRenameMon: a Pokemon still called by its old species' name takes the new one; a nickname stays.
        uint8_t oldName[NICKNAME_LEN], newName[NICKNAME_LEN];
        if (species_text(g, t, plan->oldSpecies, oldName) && species_text(g, t, plan->species, newName) &&
            text_equals(out + NICKNAME, oldName))
            memcpy(out + NICKNAME, newName, NICKNAME_LEN);
    }
    if (!party) return true;
    int base[6], stats[6];
    if (!base_stats(g, plan->species, base)) return false;
    climbed_stats(base, &o, plan->newLevel, stats);
    out[PARTY_LEVEL] = (uint8_t) plan->newLevel;
    // CalculateMonStats: a fainted Pokemon stays fainted; damage carries over.
    int hp = u16(rec + PARTY_HP), oldMax = u16(rec + PARTY_MAX_HP);
    int newHp = hp + stats[0] - oldMax;
    put16(out + PARTY_HP, (unsigned) (hp == 0 ? 0 : newHp < 1 ? 1 : newHp));
    for (int i = 0; i < 6; i++) put16(out + PARTY_MAX_HP + 2 * i, (unsigned) stats[i]);
    return true;
}

static void set_bits(const struct pd_game* g, uint8_t* bits, int bytes, const struct pd_lvl_flow* f) {
    for (int i = 0; i < f->planCount; i++)
        for (int k = 0; k < f->plans[i].stageCount; k++) {
            int n = pd_dex_national(g, f->plans[i].stages[k]) - g->cfg->dexFirstBit;
            if (n >= 0 && n / 8 < bytes) bits[n / 8] |= (uint8_t) (1u << (n % 8));
        }
}

enum pd_lvl_result pd_lvl_apply(const struct pd_game* g, const struct pd_lvl_tables* t, const struct pd_lvl_flow* f,
                                pd_lvl_read_fn read, pd_lvl_write_fn write, void* ctx) {
    static uint8_t raised[PD_LVL_SLOTS][PARTY_RECORD];
    uint8_t now[PARTY_RECORD];
    if (!t || f->planCount <= 0) return PD_LVL_FAILED;
    for (int i = 0; i < f->planCount; i++) {
        const struct pd_lvl_slot* s = &f->slots[f->plans[i].slot];
        size_t n = s->party ? PARTY_RECORD : BOX_SIZE;
        if (!read(ctx, s->addr, now, n)) return PD_LVL_FAILED;
        if (memcmp(now, s->rec, n)) return PD_LVL_CHANGED;
    }
    for (int i = 0; i < f->planCount; i++) {
        const struct pd_lvl_slot* s = &f->slots[f->plans[i].slot];
        if (!pd_lvl_raise(g, t, s->rec, s->party, &f->plans[i], raised[i])) return PD_LVL_FAILED;
    }
    const struct pd_config* cfg = g->cfg;
    int bytes = cfg->dexBytes;
    uint8_t w[4], seenBefore[64], caughtBefore[64], seen[64], caught[64];
    uint32_t sb1 = 0;
    bool dex = cfg->dexBlock == PD_DEX_SB1 && bytes > 0 && bytes <= 64 && read(ctx, cfg->saveBlock1Ptr, w, 4);
    if (dex) {
        sb1 = u32(w);
        dex = sb1 >= EWRAM_START && sb1 < EWRAM_END && read(ctx, sb1 + cfg->dexSeenOff, seenBefore, (size_t) bytes) &&
              read(ctx, sb1 + cfg->dexCaughtOff, caughtBefore, (size_t) bytes);
    }
    bool ok = true;
    for (int i = 0; i < f->planCount && ok; i++) {
        const struct pd_lvl_slot* s = &f->slots[f->plans[i].slot];
        ok = write(ctx, s->addr, raised[i], s->party ? PARTY_RECORD : BOX_SIZE);
    }
    if (ok && dex) {
        memcpy(seen, seenBefore, (size_t) bytes);
        memcpy(caught, caughtBefore, (size_t) bytes);
        set_bits(g, seen, bytes, f);
        set_bits(g, caught, bytes, f);
        ok = write(ctx, sb1 + cfg->dexSeenOff, seen, (size_t) bytes) && write(ctx, sb1 + cfg->dexCaughtOff, caught, (size_t) bytes);
    }
    if (ok) return PD_LVL_DONE;
    // Put everything back as it was read.
    for (int i = 0; i < f->planCount; i++) {
        const struct pd_lvl_slot* s = &f->slots[f->plans[i].slot];
        write(ctx, s->addr, s->rec, s->party ? PARTY_RECORD : BOX_SIZE);
    }
    if (dex) {
        write(ctx, sb1 + cfg->dexSeenOff, seenBefore, (size_t) bytes);
        write(ctx, sb1 + cfg->dexCaughtOff, caughtBefore, (size_t) bytes);
    }
    return PD_LVL_FAILED;
}

void pd_lvl_notice(struct pd_lvl_flow* f, enum pd_lvl_result r, int raised) {
    switch (r) {
    case PD_LVL_DONE:
        snprintf(f->notice, sizeof f->notice, "%d POKéMON RAISED. Save in the game to keep it.", raised);
        break;
    case PD_LVL_NOT_NOW: snprintf(f->notice, sizeof f->notice, "Finish what's on the screen and try again from the field."); break;
    case PD_LVL_CHANGED: snprintf(f->notice, sizeof f->notice, "Your party or PC changed. Nothing was raised."); break;
    default: snprintf(f->notice, sizeof f->notice, "Something went wrong. Nothing was raised."); break;
    }
    f->step = PD_LVL_STEP_NOTICE;
}

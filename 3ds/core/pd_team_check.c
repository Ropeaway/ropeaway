// TEAM CHECK (pd_team_check.h): BEST, RISK, NO ANSWER and LEAD WITH from the type chart and both sides' moves.
#include "pd_team_check.h"

#include <string.h>

#include "pd_tables.h"

static void game_types(const void* ctx, int species, int* t1, int* t2) {
    pd_species_types((const struct pd_game*) ctx, species, t1, t2);
    if (*t1 == PD_TYPE_NONE) pd_species_type_pair((const struct pd_game*) ctx, species, t1, t2);
}
static int game_move_type(const void* ctx, int move) {
    return pd_move_type((const struct pd_game*) ctx, move);
}
static int game_move_power(const void* ctx, int move) {
    return pd_move_power((const struct pd_game*) ctx, move);
}
static int game_move_kind(const void* ctx, int move) {
    return pd_move_kind((const struct pd_game*) ctx, move);
}
static int game_mult(const void* ctx, int atk, int def1, int def2) {
    return pd_type_multiplier_pct((const struct pd_game*) ctx, atk, def1, def2);
}

void pd_tc_lookup_game(struct pd_tc_lookup* l, const struct pd_game* g) {
    l->ctx = g;
    l->types = game_types;
    l->move_type = game_move_type;
    l->move_power = game_move_power;
    l->move_kind = game_move_kind;
    l->mult = game_mult;
}

// A side's types: unknown is PD_TYPE_NONE for both; one type is the same type twice.
struct side {
    int t1, t2;
    const int* moves;
};

static bool known_type(int t) {
    return t >= 0 && t != PD_TYPE_NONE;
}

// The attacker's strongest move against the defender, as power x same type bonus x chart, in hundredths (a 1x 100
// power move without the bonus is 10000). 0 when no move does damage or a type is unknown; *move and *pct say which.
static int strongest(const struct pd_tc_lookup* l, const struct side* a, const struct side* d, int* move, int* pct) {
    int best = 0;
    *move = 0;
    *pct = 0;
    if (!known_type(d->t1)) return 0;
    int d2 = known_type(d->t2) ? d->t2 : d->t1;
    for (int k = 0; k < PD_NUM_MOVES; k++) {
        int m = a->moves[k];
        if (m <= 0) continue;
        int power = l->move_power(l->ctx, m);
        if (power <= 1) continue; // status moves, and fixed or varying damage (power 1)
        if (l->move_kind && l->move_kind(l->ctx, m) == PD_MOVE_STATUS) continue;
        int type = l->move_type(l->ctx, m);
        if (!known_type(type)) continue;
        int p = l->mult(l->ctx, type, d->t1, d2);
        bool stab = known_type(a->t1) && (type == a->t1 || type == a->t2);
        int score = power * (stab ? 150 : 100) * p / 100;
        if (score > best || (score == best && p > *pct)) {
            best = score;
            *move = m;
            *pct = p;
        }
    }
    return best;
}

int pd_team_check(const struct pd_tc_lookup* l, const struct pd_mon* party, int partyCount,
                  const struct pd_team_mon* foes, int foeCount, struct pd_tc_result* out) {
    memset(out, 0, sizeof(*out));
    out->lead = -1;
    if (foeCount > PD_TEAM_MAX) foeCount = PD_TEAM_MAX;
    if (partyCount > PD_PARTY_SIZE) partyCount = PD_PARTY_SIZE;
    out->count = foeCount < 0 ? 0 : foeCount;

    struct side mine[PD_PARTY_SIZE];
    bool in[PD_PARTY_SIZE];
    for (int i = 0; i < partyCount; i++) {
        const struct pd_mon* m = &party[i];
        in[i] = !m->egg && m->species > 0 && !(m->maxHp > 0 && m->hp <= 0);
        mine[i].moves = m->moves;
        if (m->hasTypes) {
            mine[i].t1 = m->type1;
            mine[i].t2 = m->type2;
        } else {
            l->types(l->ctx, m->species, &mine[i].t1, &mine[i].t2);
        }
    }

    long total[PD_PARTY_SIZE] = { 0 };
    int hits[PD_PARTY_SIZE] = { 0 };
    int known = 0;
    for (int f = 0; f < out->count; f++) {
        struct pd_tc_row* r = &out->row[f];
        r->best = r->risk = -1;
        struct side foe = { 0, 0, foes[f].moves };
        l->types(l->ctx, foes[f].species, &foe.t1, &foe.t2);
        r->known = known_type(foe.t1);
        if (!r->known) continue;
        known++;
        int bestScore = 0, riskScore = 0;
        for (int i = 0; i < partyCount; i++) {
            if (!in[i]) continue;
            int move, pct;
            int s = strongest(l, &mine[i], &foe, &move, &pct);
            total[i] += s;
            if (pct > 100) hits[i]++;
            bool better = s > bestScore ||
                          (s == bestScore && s > 0 && r->best >= 0 && party[i].level > party[r->best].level);
            if (better) {
                bestScore = s;
                r->best = i;
                r->bestMove = move;
                r->bestPct = pct;
            }
            // RISK: the boss POKéMON's strongest move into this member.
            if (!known_type(mine[i].t1)) continue;
            int threat = strongest(l, &foe, &mine[i], &move, &pct);
            if (pct > 100 && threat > riskScore) {
                riskScore = threat;
                r->risk = i;
                r->riskMove = move;
                r->riskPct = pct;
            }
        }
        r->noAnswer = r->bestPct <= 100;
    }

    for (int i = 0; i < partyCount; i++) {
        if (!in[i] || total[i] <= 0) continue;
        if (out->lead < 0 || total[i] > total[out->lead] ||
            (total[i] == total[out->lead] && party[i].level > party[out->lead].level)) {
            out->lead = i;
        }
    }
    if (out->lead >= 0) out->leadHits = hits[out->lead];
    return known;
}

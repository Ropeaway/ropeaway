// TEAM CHECK: the player's party against the next boss's team, from the type chart and the moves both sides know.
// For each of the boss's POKéMON it names the party member that hits it hardest (BEST), the one it hits hardest
// (RISK, only past 1x) and says NO ANSWER when nothing in the party hits it super effectively; LEAD WITH is the
// member with the most damage over the whole team. Only the move's power, the same type bonus (1.5x) and the type
// chart count: no stats, abilities or items, so it is a pointer, not a damage calculator.
#ifndef PD_TEAM_CHECK_H
#define PD_TEAM_CHECK_H

#include <stdbool.h>

#include "pd_guide.h"
#include "pd_snapshot.h"

struct pd_game;

// What the check reads. Games and tests fill it; pd_tc_lookup_game() wraps the game's own tables (a hack's changed
// types, moves and chart included). A type is PD_TYPE_NONE (255) when unknown; kind is -1 when unknown.
struct pd_tc_lookup {
    const void* ctx;
    void (*types)(const void* ctx, int species, int* t1, int* t2);
    int (*move_type)(const void* ctx, int move);
    int (*move_power)(const void* ctx, int move);
    int (*move_kind)(const void* ctx, int move); // PD_MOVE_PHYSICAL / SPECIAL / STATUS
    int (*mult)(const void* ctx, int atk, int def1, int def2); // percent, 100 = 1x
};
void pd_tc_lookup_game(struct pd_tc_lookup* l, const struct pd_game* g);

struct pd_tc_row {
    bool known;        // the boss POKéMON's types are known (else the row says nothing)
    int best;          // party index that hits it hardest, -1 when no party move does damage
    int bestMove, bestPct;
    bool noAnswer;     // no party move hits it past 1x
    int risk;          // party index it hits hardest past 1x, -1 when none
    int riskMove, riskPct;
};

struct pd_tc_result {
    int lead;          // party index for LEAD WITH, -1 when nobody can do damage
    int leadHits;      // how many of the boss's POKéMON the lead hits past 1x
    int count;         // rows, one per boss POKéMON
    struct pd_tc_row row[PD_TEAM_MAX];
};

// Eggs and fainted members (hp 0 of a known max) sit out. A member's own read types (hasTypes) win over its species'.
// Returns how many rows are known.
int pd_team_check(const struct pd_tc_lookup* l, const struct pd_mon* party, int partyCount,
                  const struct pd_team_mon* foes, int foeCount, struct pd_tc_result* out);

#endif

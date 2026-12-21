// OVERWORLD's looks, details and the wings' balance (pd_overworld.h).
#include "pd_overworld.h"

#include "pd_layout_scope.h"

static const char* const LOOK_IDS[PD_OVERWORLDS] = {"game_only", "details", "wings", "both"};
static const char* const LOOK_NAMES[PD_OVERWORLDS] = {"GAME ONLY", "SINGLE SCREEN WITH DETAILS", "WINGS",
                                                      "BOTH SCREENS"};
static const char* const DETAIL_IDS[PD_OW_DETAIL_COUNT] = {"party", "minimap", "repel", "wild",   "bag", "pc",
                                                           "money", "card",    "leader", "weak", "dex"};
static const char* const DETAIL_NAMES[PD_OW_DETAIL_COUNT] = {
    "PARTY", "MINIMAP", "REPEL STEPS", "WILD HERE", "BAG", "PC BOX", "MONEY", "TRAINER CARD", "NEXT LEADER", "WEAK TO", "DEX"};
// The party lists up to six rows, the minimap is a square, WILD HERE a row of icons, NEXT LEADER a line and their
// team; the rest are a line or two.
static const int WEIGHTS[PD_OW_DETAIL_COUNT] = {5, 3, 1, 2, 1, 1, 1, 1, 2, 1, 1};

#define D(x) (1 << PD_OWD_##x)
static const char* const SET_NAMES[PD_OW_SETS] = {"EXPLORER", "NUZLOCKE", "COLLECTOR", "MINIMAL"};
static const int SETS[PD_OW_SETS] = {
    [PD_OW_SET_EXPLORER] = D(PARTY) | D(MINIMAP) | D(REPEL) | D(WILD) | D(BAG) | D(PC) | D(LEADER),
    [PD_OW_SET_NUZLOCKE] = D(PARTY) | D(MINIMAP) | D(REPEL) | D(WILD) | D(LEADER) | D(WEAK),
    [PD_OW_SET_COLLECTOR] = D(PARTY) | D(MINIMAP) | D(WILD) | D(BAG) | D(PC) | D(DEX),
    [PD_OW_SET_MINIMAL] = D(PARTY) | D(MINIMAP),
};
#undef D

const char* pd_ow_set_name(int set) { return set >= 0 && set < PD_OW_SETS ? SET_NAMES[set] : "MINE"; }
int pd_ow_set_details(int set) { return set >= 0 && set < PD_OW_SETS ? SETS[set] : PD_OW_DETAILS_DEFAULT; }
int pd_ow_set_of(int details) {
    for (int i = 0; i < PD_OW_SETS; i++)
        if (SETS[i] == (details & PD_OW_DETAILS_ALL)) return i;
    return -1;
}

const char* pd_overworld_id(int look) { return look >= 0 && look < PD_OVERWORLDS ? LOOK_IDS[look] : ""; }
const char* pd_overworld_name(int look) { return look >= 0 && look < PD_OVERWORLDS ? LOOK_NAMES[look] : ""; }
const char* pd_ow_detail_id(int d) { return d >= 0 && d < PD_OW_DETAIL_COUNT ? DETAIL_IDS[d] : ""; }
const char* pd_ow_detail_name(int d) { return d >= 0 && d < PD_OW_DETAIL_COUNT ? DETAIL_NAMES[d] : ""; }
int pd_ow_weight(int d) { return d >= 0 && d < PD_OW_DETAIL_COUNT ? WEIGHTS[d] : 0; }

bool pd_overworld_offered(int look, bool twoScreens) {
    return look >= 0 && look < PD_OVERWORLDS && (look != PD_OW_BOTH || twoScreens);
}

int pd_overworld_in_use(int look, bool twoScreens) {
    if (look < 0 || look >= PD_OVERWORLDS) look = pd_layout_auto(PD_LAYOUT_OVERWORLD); // AUTO's pick
    return pd_overworld_offered(look, twoScreens) ? look : PD_OW_DETAILS;
}

int pd_ow_side_of(int sides, int d) {
    if (d < 0 || d >= PD_OW_DETAIL_COUNT) return PD_OW_AUTO;
    int s = sides >> (2 * d) & 3;
    return s == PD_OW_LEFT || s == PD_OW_RIGHT ? s : PD_OW_AUTO;
}

int pd_ow_with_side(int sides, int d, int side) {
    if (d < 0 || d >= PD_OW_DETAIL_COUNT) return sides;
    if (side != PD_OW_LEFT && side != PD_OW_RIGHT) side = PD_OW_AUTO;
    return (sides & ~(3 << (2 * d))) | side << (2 * d);
}

int pd_ow_move(int sides, int d, int side) { return pd_ow_with_side(sides, d, side); }

bool pd_ow_any_pinned(int details, int sides) {
    for (int d = 0; d < PD_OW_DETAIL_COUNT; d++)
        if (details >> d & 1 && pd_ow_side_of(sides, d) != PD_OW_AUTO) return true;
    return false;
}

static int weight_on(const int at[PD_WINGS_MAX], const int* weights, int count, int details, int side) {
    int n = 0;
    for (int d = 0; d < count; d++)
        if (details >> d & 1 && at[d] == side) n += weights[d];
    return n;
}

void pd_wings_split(int count, const int* weights, int details, int sides, struct pd_ow_split* out) {
    int at[PD_WINGS_MAX] = {0};
    if (count > PD_WINGS_MAX) count = PD_WINGS_MAX;
    details &= (1 << count) - 1;
    // Where everything goes with nothing pinned: the heaviest first onto the lighter side (ties keep the list's
    // order, and an even split goes left).
    int hl = 0, hr = 0;
    int order[PD_WINGS_MAX], n = 0;
    for (int d = 0; d < count; d++)
        if (details >> d & 1) order[n++] = d;
    for (int i = 1; i < n; i++) // a stable sort, heaviest first
        for (int j = i; j > 0 && weights[order[j]] > weights[order[j - 1]]; j--) {
            int t = order[j];
            order[j] = order[j - 1];
            order[j - 1] = t;
        }
    for (int i = 0; i < n; i++) {
        int d = order[i];
        if (hl <= hr) {
            at[d] = PD_OW_LEFT;
            hl += weights[d];
        } else {
            at[d] = PD_OW_RIGHT;
            hr += weights[d];
        }
    }
    // The pins win; the rest start where they'd be and only the fewest, smallest moves even the sides out again.
    for (int d = 0; d < count; d++)
        if (details >> d & 1 && pd_ow_side_of(sides, d) != PD_OW_AUTO) at[d] = pd_ow_side_of(sides, d);
    for (int guard = 0; guard < n; guard++) {
        int wl = weight_on(at, weights, count, details, PD_OW_LEFT);
        int wr = weight_on(at, weights, count, details, PD_OW_RIGHT);
        int heavy = wl > wr ? PD_OW_LEFT : PD_OW_RIGHT, diff = wl > wr ? wl - wr : wr - wl;
        int pick = -1;
        for (int d = 0; d < count; d++) {
            if (!(details >> d & 1) || pd_ow_side_of(sides, d) != PD_OW_AUTO || at[d] != heavy) continue;
            if (2 * weights[d] > diff) continue; // moving it would only tip the other way further
            if (pick < 0 || weights[d] < weights[pick]) pick = d;
        }
        if (pick < 0) break;
        at[pick] = heavy == PD_OW_LEFT ? PD_OW_RIGHT : PD_OW_LEFT;
    }
    out->nLeft = out->nRight = 0;
    for (int d = 0; d < PD_WINGS_MAX; d++) out->side[d] = PD_OW_AUTO;
    for (int d = 0; d < count; d++) {
        out->side[d] = details >> d & 1 ? at[d] : PD_OW_AUTO;
        if (!(details >> d & 1)) continue;
        if (at[d] == PD_OW_LEFT)
            out->left[out->nLeft++] = d;
        else
            out->right[out->nRight++] = d;
    }
    out->weightLeft = weight_on(at, weights, count, details, PD_OW_LEFT);
    out->weightRight = weight_on(at, weights, count, details, PD_OW_RIGHT);
}

void pd_ow_split(int details, int sides, struct pd_ow_split* out) {
    pd_wings_split(PD_OW_DETAIL_COUNT, WEIGHTS, details, sides, out);
}

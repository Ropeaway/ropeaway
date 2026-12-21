// BATTLE's looks, the battle wings' details and the full screen cards' places (pd_battle.h).
#include "pd_battle.h"

#include "pd_layout_scope.h"
#include "pd_settings.h"

static const char* const LOOK_IDS[PD_BATTLES] = {"wings", "cards", "same"};
static const char* const LOOK_NAMES[PD_BATTLES] = {"BATTLE WINGS", "FULL SCREEN CARDS", "SAME AS OVERWORLD"};
static const char* const DETAIL_IDS[PD_BT_DETAIL_COUNT] = {"foe", "moves", "side", "party_hp", "caught", "field"};
static const char* const DETAIL_NAMES[PD_BT_DETAIL_COUNT] = {"FOE", "MOVES", "YOUR SIDE", "PARTY", "CAUGHT",
                                                             "SPEED"};
static const char* const CARD_IDS[PD_BT_CARD_COUNT] = {"foe", "side", "commands", "moves"};
static const char* const CARD_NAMES[PD_BT_CARD_COUNT] = {"FOE", "YOUR SIDE", "FIGHT / BAG / PARTY / RUN", "MOVES"};
static const char* const SLOT_IDS[PD_BT_SLOT_COUNT] = {"top_left",    "top_middle",    "top_right",
                                                       "bottom_left", "bottom_middle", "bottom_right"};
static const char* const SLOT_NAMES[PD_BT_SLOT_COUNT] = {"TOP LEFT",    "TOP MIDDLE",    "TOP RIGHT",
                                                         "BOTTOM LEFT", "BOTTOM MIDDLE", "BOTTOM RIGHT"};
// The party is a list of every member (the tallest), the foe's card (kinds, what hurts it) and the moves a few lines
// each, your side a name, HP, EXP and stat changes, CAUGHT a line and a meter, SPEED two bars. These put the party,
// your side and SPEED on the left and the foe, your moves and CAUGHT on the right.
static const int WEIGHTS[PD_BT_DETAIL_COUNT] = {3, 3, 2, 5, 2, 1};
static const int CARD_DEFAULT[PD_BT_CARD_COUNT] = {PD_BTS_TOP_LEFT, PD_BTS_TOP_RIGHT, PD_BTS_BOTTOM_LEFT,
                                                   PD_BTS_BOTTOM_RIGHT};

const char* pd_battle_id(int look) { return look >= 0 && look < PD_BATTLES ? LOOK_IDS[look] : ""; }
const char* pd_battle_name(int look) { return look >= 0 && look < PD_BATTLES ? LOOK_NAMES[look] : ""; }
const char* pd_bt_detail_id(int d) { return d >= 0 && d < PD_BT_DETAIL_COUNT ? DETAIL_IDS[d] : ""; }
const char* pd_bt_detail_name(int d) { return d >= 0 && d < PD_BT_DETAIL_COUNT ? DETAIL_NAMES[d] : ""; }
const char* pd_bt_card_id(int c) { return c >= 0 && c < PD_BT_CARD_COUNT ? CARD_IDS[c] : ""; }
const char* pd_bt_card_name(int c) { return c >= 0 && c < PD_BT_CARD_COUNT ? CARD_NAMES[c] : ""; }
const char* pd_bt_slot_id(int s) { return s >= 0 && s < PD_BT_SLOT_COUNT ? SLOT_IDS[s] : ""; }
const char* pd_bt_slot_name(int s) { return s >= 0 && s < PD_BT_SLOT_COUNT ? SLOT_NAMES[s] : ""; }
int pd_bt_weight(int d) { return d >= 0 && d < PD_BT_DETAIL_COUNT ? WEIGHTS[d] : 0; }

int pd_battle_in_use(int look, bool twoScreensShown) {
    if (look < 0 || look >= PD_BATTLES) look = pd_layout_auto(PD_LAYOUT_BATTLE); // AUTO's pick
    return look == PD_BT_WINGS && twoScreensShown ? PD_BT_CARDS : look;
}

void pd_bt_split(int details, int sides, struct pd_ow_split* out) {
    pd_wings_split(PD_BT_DETAIL_COUNT, WEIGHTS, details, sides, out);
}

bool pd_bt_any_pinned(int details, int sides) {
    for (int d = 0; d < PD_BT_DETAIL_COUNT; d++)
        if (details >> d & 1 && pd_ow_side_of(sides, d) != PD_OW_AUTO) return true;
    return false;
}

// The places in CARDS, or false when it isn't one card a place.
static bool unpack(int cards, int at[PD_BT_CARD_COUNT]) {
    if (cards <= 0 || cards >= PD_BT_CARDS_COUNT) return false;
    int taken = 0;
    for (int c = 0; c < PD_BT_CARD_COUNT; c++) {
        at[c] = cards >> (3 * c) & 7;
        if (at[c] >= PD_BT_SLOT_COUNT || taken >> at[c] & 1) return false;
        taken |= 1 << at[c];
    }
    return true;
}

static int pack(const int at[PD_BT_CARD_COUNT]) {
    int v = 0;
    for (int c = 0; c < PD_BT_CARD_COUNT; c++) v |= at[c] << (3 * c);
    return v;
}

int pd_bt_cards_default(void) { return pack(CARD_DEFAULT); }

int pd_bt_card_slot(int cards, int card) {
    if (card < 0 || card >= PD_BT_CARD_COUNT) return -1;
    int at[PD_BT_CARD_COUNT];
    return unpack(cards, at) ? at[card] : CARD_DEFAULT[card];
}

int pd_bt_card_at(int cards, int slot) {
    for (int c = 0; c < PD_BT_CARD_COUNT; c++)
        if (pd_bt_card_slot(cards, c) == slot) return c;
    return -1;
}

int pd_bt_put_card(int cards, int card, int slot) {
    int at[PD_BT_CARD_COUNT];
    if (!unpack(cards, at))
        for (int c = 0; c < PD_BT_CARD_COUNT; c++) at[c] = CARD_DEFAULT[c];
    if (card < 0 || card >= PD_BT_CARD_COUNT || slot < 0 || slot >= PD_BT_SLOT_COUNT) return pack(at);
    for (int c = 0; c < PD_BT_CARD_COUNT; c++)
        if (c != card && at[c] == slot) at[c] = at[card]; // the card there takes the old place
    at[card] = slot;
    return pack(at);
}

bool pd_bt_cards_moved(int cards) {
    for (int c = 0; c < PD_BT_CARD_COUNT; c++)
        if (pd_bt_card_slot(cards, c) != CARD_DEFAULT[c]) return true;
    return false;
}

int pd_r3_press(unsigned heldMs, bool stillDown) {
    if (heldMs >= PD_R3_HOLD_MS) return PD_R3_HOLD;
    return stillDown ? PD_R3_NOTHING : PD_R3_TAP;
}

int pd_r3_tap_battle(int look) {
    return pd_layout_resolved(PD_LAYOUT_BATTLE, look) == PD_BT_WINGS ? PD_BT_CARDS : PD_BT_WINGS;
}

int pd_r3_tap_overworld(int look) {
    return pd_layout_resolved(PD_LAYOUT_OVERWORLD, look) == PD_OW_WINGS ? PD_OW_DETAILS : PD_OW_WINGS;
}

int pd_battle_move(int companionView) {
    switch (companionView) {
    case PD_VIEW_BATTLE_WINGS:
    case PD_VIEW_WINGS: return PD_BT_WINGS;
    case PD_VIEW_FULL_SCREEN: return PD_BT_CARDS;
    default: return PD_BT_SAME;
    }
}

// OVERWORLD: what shows around the game while you walk, and which details show there. GAME ONLY, SINGLE SCREEN WITH
// DETAILS (the details in the game's corners, the HUD), WINGS (the game at its biggest whole-number size, the details
// on both sides) and BOTH SCREENS (a DS or 3DS game's two screens). One list of details for both apps, each on or off.
//
// The wings arrange themselves: each detail weighs what it takes up (PARTY 5, MINIMAP 3, WILD HERE 2, the rest 1), and
// the heaviest go first onto the lighter side. A detail the player moves to the other wing stays there (a pin); the
// others stay put and only the fewest, smallest moves even the sides out again. BALANCE ALL AUTOMATICALLY lets go of
// every pin. The Android app has the same ids, weights and rules in companion/Overworld.kt.
#pragma once

#include <stdbool.h>

enum pd_overworld { PD_OW_GAME_ONLY, PD_OW_DETAILS, PD_OW_WINGS, PD_OW_BOTH, PD_OVERWORLDS };
#define PD_OW_DEFAULT PD_OW_DETAILS

// The details, in the order they're listed. The values are stored (a bit each): append only.
enum pd_ow_detail {
    PD_OWD_PARTY,
    PD_OWD_MINIMAP,
    PD_OWD_REPEL,
    PD_OWD_WILD,
    PD_OWD_BAG,
    PD_OWD_PC,
    PD_OWD_MONEY,
    PD_OWD_CARD,
    PD_OWD_LEADER, // the next leader (or boss), their team's top level, your badges
    PD_OWD_WEAK,   // the types most of your party is weak to
    PD_OWD_DEX,    // caught and seen
    PD_OW_DETAIL_COUNT
};
#define PD_OW_DETAILS_ALL ((1 << PD_OW_DETAIL_COUNT) - 1)
// On at first: what the HUD showed before OVERWORLD (the party, the minimap, REPEL STEPS and the PC, BAG and WILD
// buttons), so the screen a player knows stays as it was.
#define PD_OW_DETAILS_DEFAULT                                                                                         \
    (1 << PD_OWD_PARTY | 1 << PD_OWD_MINIMAP | 1 << PD_OWD_REPEL | 1 << PD_OWD_WILD | 1 << PD_OWD_BAG | 1 << PD_OWD_PC | \
     PD_OW_DETAILS_NEW)
// The details added with the fuller wings (LEADER and WEAK TO): on at first, and turned on once in a saved list that
// is older than them (settings files keep the list under a new key, "owdetails2" / "details2", from then on).
#define PD_OW_DETAILS_NEW (1 << PD_OWD_LEADER | 1 << PD_OWD_WEAK)
// SETTINGS > OVERWORLD DETAILS' QUICK SET: a list of details to start from (MINE: the player's own).
enum pd_ow_set { PD_OW_SET_EXPLORER, PD_OW_SET_NUZLOCKE, PD_OW_SET_COLLECTOR, PD_OW_SET_MINIMAL, PD_OW_SETS };
const char* pd_ow_set_name(int set);
int pd_ow_set_details(int set);
// The set DETAILS is, or -1 (MINE).
int pd_ow_set_of(int details);

// A detail's side in the wings: AUTO (the balance places it), or kept LEFT or RIGHT. Two bits a detail in a "sides"
// value (detail d at bits 2d, 2d + 1), so 0 is every detail on automatic.
enum pd_ow_side { PD_OW_AUTO, PD_OW_LEFT, PD_OW_RIGHT };
#define PD_OW_SIDES_COUNT (1 << (2 * PD_OW_DETAIL_COUNT))

// The ids both apps share ("game_only", "details", "wings", "both"; "party", "minimap", "repel", "wild", "bag", "pc",
// "money", "card", "leader", "weak", "dex").
const char* pd_overworld_id(int look);
const char* pd_ow_detail_id(int detail);
// What they're called on screen: "GAME ONLY", "SINGLE SCREEN WITH DETAILS", "WINGS", "BOTH SCREENS"; "PARTY",
// "MINIMAP", "REPEL STEPS", "WILD HERE", "BAG", "PC BOX", "MONEY", "TRAINER CARD", "NEXT LEADER", "WEAK TO", "DEX".
const char* pd_overworld_name(int look);
const char* pd_ow_detail_name(int detail);
// How much room a detail takes in a wing.
int pd_ow_weight(int detail);
// BOTH SCREENS needs two screens (a DS or 3DS game).
bool pd_overworld_offered(int look, bool twoScreens);
// The look in use: BOTH SCREENS on a one-screen game shows SINGLE SCREEN WITH DETAILS. A look that follows AUTO
// (PD_LAYOUT_FOLLOWS) is AUTO's pick (pd_layout_auto).
int pd_overworld_in_use(int look, bool twoScreens);

int pd_ow_side_of(int sides, int detail);
int pd_ow_with_side(int sides, int detail, int side);

// The most details a list of wings has (OVERWORLD's eleven; BATTLE's six, pd_battle.h).
#define PD_WINGS_MAX 11

struct pd_ow_split {
    int left[PD_WINGS_MAX], right[PD_WINGS_MAX]; // the details on each wing, in the list's order
    int nLeft, nRight;
    int weightLeft, weightRight;
    int side[PD_WINGS_MAX]; // each detail's wing (PD_OW_LEFT / PD_OW_RIGHT), PD_OW_AUTO for one that's off
};
// Where the shown DETAILS (a bit each) go, with the pins in SIDES.
void pd_ow_split(int details, int sides, struct pd_ow_split* out);
// The same balance for any list of COUNT details weighing WEIGHTS (BATTLE WINGS uses it with its own list).
void pd_wings_split(int count, const int* weights, int details, int sides, struct pd_ow_split* out);
// The player moved DETAIL to the other wing (a drag, or picked and moved with the D-pad): it stays on SIDE. A pin that
// lands it where the balance would put it anyway is still kept, so it stays there when other details come and go.
int pd_ow_move(int sides, int detail, int side);
// BALANCE ALL AUTOMATICALLY.
static inline int pd_ow_balance_all(void) { return 0; }
// Whether any shown detail is pinned (BALANCE ALL AUTOMATICALLY is offered).
bool pd_ow_any_pinned(int details, int sides);

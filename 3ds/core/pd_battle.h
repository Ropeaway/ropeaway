// BATTLE: what shows around the game in a battle. BATTLE WINGS (the game at its biggest whole-number size, the
// battle's details on both sides, every console, a DS game while it shows one screen), FULL SCREEN CARDS (the game
// full screen, four cards over it in the DS style) and SAME AS OVERWORLD (a battle looks like the field). It takes the
// battle half of the old COMPANION VIEW, whose looks move over once (pd_battle_move).
//
// BATTLE WINGS' details are a list like OVERWORLD's, each on or off, balanced on the two wings by the same rules
// (pd_wings_split): FOE 3, MOVES 3, YOUR SIDE 2, the rest 1. A detail moved to the other wing stays there; the
// arrangement is kept apart from the overworld's.
//
// FULL SCREEN CARDS has four cards (the foe, your side, FIGHT / BAG / PARTY / RUN, your moves), each in one of six
// places: the corners and the middle of the top and bottom edges. A card dragged onto a taken place swaps with the
// card there. The Android app has the same ids, weights and rules in companion/Battle.kt.
#pragma once

#include <stdbool.h>

#include "pd_overworld.h"

enum pd_battle { PD_BT_WINGS, PD_BT_CARDS, PD_BT_SAME, PD_BATTLES };
#define PD_BT_DEFAULT PD_BT_WINGS

// BATTLE WINGS' details, in the order they're listed. The values are stored (a bit each): append only.
enum pd_bt_detail { PD_BTD_FOE, PD_BTD_MOVES, PD_BTD_SIDE, PD_BTD_PARTY_HP, PD_BTD_CAUGHT, PD_BTD_FIELD, PD_BT_DETAIL_COUNT };
#define PD_BT_DETAILS_ALL ((1 << PD_BT_DETAIL_COUNT) - 1)
// On at first: all of them. YOUR SIDE and SPEED (PD_BTD_FIELD) joined when the wings were filled: a list saved before
// that ("btdetails") gets them once; it's saved as "btdetails2" after.
#define PD_BT_DETAILS_DEFAULT PD_BT_DETAILS_ALL
#define PD_BT_DETAILS_NEW (1 << PD_BTD_SIDE | 1 << PD_BTD_FIELD)
// A detail's wing: two bits a detail, as OVERWORLD's (pd_ow_side_of / pd_ow_with_side / pd_ow_move work on it).
#define PD_BT_SIDES_COUNT (1 << (2 * PD_BT_DETAIL_COUNT))

// The cards and their places. Both are stored: append only.
enum pd_bt_card { PD_BTC_FOE, PD_BTC_SIDE, PD_BTC_COMMANDS, PD_BTC_MOVES, PD_BT_CARD_COUNT };
enum pd_bt_slot { PD_BTS_TOP_LEFT, PD_BTS_TOP_MIDDLE, PD_BTS_TOP_RIGHT, PD_BTS_BOTTOM_LEFT, PD_BTS_BOTTOM_MIDDLE,
                  PD_BTS_BOTTOM_RIGHT, PD_BT_SLOT_COUNT };
// The cards' places in one value: three bits a card (card c at bits 3c..3c + 2). 0, or any value that puts two cards
// in one place or a card off the six, is the default: the foe top left, your side top right, the commands bottom
// left, your moves bottom right.
#define PD_BT_CARDS_COUNT (1 << (3 * PD_BT_CARD_COUNT))

// The ids both apps share ("wings", "cards", "same"; "foe", "moves", "side", "party_hp", "caught", "field"; the cards
// "foe", "side", "commands", "moves"; the places "top_left", "top_middle", "top_right", "bottom_left",
// "bottom_middle", "bottom_right").
const char* pd_battle_id(int look);
const char* pd_bt_detail_id(int detail);
const char* pd_bt_card_id(int card);
const char* pd_bt_slot_id(int slot);
// What they're called on screen: "BATTLE WINGS", "FULL SCREEN CARDS", "SAME AS OVERWORLD"; "FOE", "MOVES",
// "YOUR SIDE", "PARTY", "CAUGHT", "SPEED"; "FOE", "YOUR SIDE", "FIGHT / BAG / PARTY / RUN", "MOVES"; "TOP LEFT",
// "TOP MIDDLE", "TOP RIGHT", "BOTTOM LEFT", "BOTTOM MIDDLE", "BOTTOM RIGHT".
const char* pd_battle_name(int look);
const char* pd_bt_detail_name(int detail);
const char* pd_bt_card_name(int card);
const char* pd_bt_slot_name(int slot);
// How much room a detail takes in a wing.
int pd_bt_weight(int detail);

// The look a battle uses: BATTLE WINGS on a DS game showing both of its screens has no room either side, so it gets
// the cards there. A look that follows AUTO (PD_LAYOUT_FOLLOWS) is AUTO's pick (pd_layout_auto).
int pd_battle_in_use(int look, bool twoScreensShown);

// Where the shown DETAILS go on the two wings, with the pins in SIDES.
void pd_bt_split(int details, int sides, struct pd_ow_split* out);
bool pd_bt_any_pinned(int details, int sides);

// The card's place in CARDS (the default where CARDS isn't a good arrangement).
int pd_bt_card_slot(int cards, int card);
// CARD dropped on SLOT: a card already there swaps into CARD's old place. Returns the new value.
int pd_bt_put_card(int cards, int card, int slot);
// The card in SLOT, or -1 for an empty place.
int pd_bt_card_at(int cards, int slot);
// The next place round (Enter on a focused card steps it on, as a drag would).
static inline int pd_bt_next_slot(int slot) { return (slot + 1) % PD_BT_SLOT_COUNT; }
// The default arrangement, as a value (pd_bt_card_slot reads 0 the same way).
int pd_bt_cards_default(void);
// Whether the cards are where they start (PUT THE CARDS BACK is offered otherwise).
bool pd_bt_cards_moved(int cards);

// R3 (DISPLAY LAYOUT), the same on both apps: a hold of PD_R3_HOLD_MS opens the layout picker (BATTLE's in a battle,
// OVERWORLD's off one); a tap switches BATTLE between BATTLE WINGS and FULL SCREEN CARDS in a battle (SAME AS
// OVERWORLD goes to BATTLE WINGS), and OVERWORLD between WINGS and SINGLE SCREEN WITH DETAILS off one (GAME ONLY and
// BOTH SCREENS go to WINGS).
#define PD_R3_HOLD_MS 450u
enum pd_r3 { PD_R3_NOTHING, PD_R3_TAP, PD_R3_HOLD };
// What a press HELD_MS long has done so far: HOLD once it reaches PD_R3_HOLD_MS (STILL_DOWN or not), TAP when it's
// let go before that, NOTHING while it's still down short of it.
int pd_r3_press(unsigned heldMs, bool stillDown);
// What a tap changes the look to, from the one shown (AUTO's pick for a look that follows AUTO).
int pd_r3_tap_battle(int look);
int pd_r3_tap_overworld(int look);

// The one-time move from COMPANION VIEW (enum pd_companion_view): BATTLE WINGS and WINGS keep their wings, FULL SCREEN
// keeps its cards, and the rest (GAME ONLY, and the old WINDOW, SIDE PANEL, GLASS DRAWER and STEP BACK, which battles
// showed as the game alone) become SAME AS OVERWORLD.
int pd_battle_move(int companionView);

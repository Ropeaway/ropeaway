/* BATTLE BOXES (FULL SCREEN CARDS in a GBA battle): while the game waits for you, a panel drawn exactly over the
 * game's own bottom text box, where its own menu is: "What will X do?" and FIGHT / BAG / POKéMON / RUN as four big
 * buttons, then your moves as four boxes tinted by kind, each with what it does to the foe in the newer games' words
 * (Super effective, Not very effective, No effect), its PP, and the damage range on the one the game's cursor is on.
 * A tag under the game's foe box carries the foe's kinds and a wild one's catch chance, while the foe is on screen (foe_watch.h). Nothing covers the fight; the
 * panel goes away while the game talks. Taps press the game's menu (pd_binput); a controller moves the game's own
 * cursor and the panel follows it where the game's cursor address is known. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_BATTLE_BOX_H
#define POCKET_BATTLE_BOX_H
#include <stdbool.h>
#include <stdint.h>

#include "battle_cards.h"
#include "view_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ukit;
struct uk_look;

enum battle_box_menu { BATTLE_BOX_NONE, BATTLE_BOX_ACTIONS, BATTLE_BOX_MOVES };
#define BATTLE_BOX_BACK 4 // the moves' Back button

struct battle_box_move {
  char name[24];
  char kind[16];  // "" unknown
  int pct;        // what it does to the foe, percent (-1 unknown or no damage, 0 nothing, 200 double)
  int pp, maxPp;  // maxPp 0: unknown
  char range[24]; // "34-41%", "KO" ("" none)
};
struct battle_box_info {
  struct battle_card_info card; // the foe, your side, the catch hint, a trainer's battle
  int moves;
  struct battle_box_move mv[BATTLE_CARD_MOVES];
  enum battle_box_menu menu; // what the game waits on
  int cursor;                // the action (enum pd_battle_action) or move the game's cursor is on, -1 unknown
  bool foeAway;              // the foe isn't on screen just now (foe_watch.h): no tag
  bool gb;                   // a Game Boy game: its text box is the bottom 48 of 144 lines, its foe box higher
};

/* Where everything goes. CORE: the game's own picture (battle_box_core, battle_box_core_gb); the text box is its
 * bottom 48 of 160 lines (a Game Boy's 48 of 144), the foe's box its top left. */
struct battle_box_place {
  bool panel;   // the panel shows (the game waits on a menu)
  float em;     // the panel's text size base
  float x, y, w, h;
  int buttons;  // how many of b* are set: 4 actions, or the moves and Back (BATTLE_BOX_BACK)
  float bx[5], by[5], bw[5], bh[5];
  float mx, mw; // the actions' message column
  bool tag;     // the foe's tag shows
  float tx, ty, tem;
};
/* The GBA's 3:2 picture inside PIC, the picture as drawn (EXPAND's battle is wider, its middle 3:2 is the game's). */
struct view_rect battle_box_core(struct view_rect pic);
/* The same for a Game Boy game: its 10:9 picture inside PIC. */
struct view_rect battle_box_core_gb(struct view_rect pic);
void battle_box_place(struct view_rect core, const struct battle_box_info *in, struct battle_box_place *out);
/* The panel and its buttons in PANEL itself (a DS game's battle band), with no foe tag. */
void battle_box_place_rect(struct view_rect panel, const struct battle_box_info *in, struct battle_box_place *out);
/* A DS game's facts through its SOURCE (the cards' and each move's name, kind, PP, matchup and damage range); MENU what
 * its touch screen shows. */
struct pd_snapshot;
struct pd_battle_source;
void battle_box_fill_source(const struct pd_snapshot *s, const struct pd_battle_source *src, enum battle_box_menu menu,
                            struct battle_box_info *out);
/* The button at (X, Y): 0..3 (an action, enum pd_battle_action, or a move), BATTLE_BOX_BACK, -1 none. */
int battle_box_hit(const struct battle_box_place *p, float x, float y);
void battle_box_draw(struct ukit *u, const struct uk_look *l, const struct battle_box_place *p,
                     const struct battle_box_info *in);

/* A kind's colour by its name (case ignored), 0 for one it doesn't know (drawn as Normal). */
uint32_t battle_box_kind_rgb(const char *kind);
/* The word for a move's percent: "Super effective", "Effective", "Not very effective", "No effect" ("" unknown). */
const char *battle_box_word(int pct);

#ifdef __cplusplus
}
#endif
#endif

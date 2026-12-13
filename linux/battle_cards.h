/* FULL SCREEN's battle cards: the foe (name, level, HP rope, kinds, a wild one's catch hint) and your moves (what each
 * does to it), drawn in the look over the edges of a full-screen game, or in the side bars when they are wide enough.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_BATTLE_CARDS_H
#define POCKET_BATTLE_CARDS_H
#include <stdbool.h>

#include "view_layout.h"

struct ukit;
struct uk_look;

#define BATTLE_CARD_MOVES 4
struct battle_card_info {
  char foe[40];       // the foe's name, as the game spells it
  int level;          // 0: unknown
  int hp, maxHp;      // maxHp 0: no HP rope
  char kind[2][16];   // its kinds ("" none)
  char hint[40];      // a wild one's catch hint ("" none)
  int moves;          // how many of move[] are set
  char move[BATTLE_CARD_MOVES][24];
  int pct[BATTLE_CARD_MOVES]; // what the move does to the foe, percent (-1: unknown, 0: nothing, 200: double)
};

/* Where the two cards go on an SW x SH screen with the game at GAME, both W wide.
 * SIDE: the side bars are wide enough: the foe's card in the left bar, the moves' in the right one, or under the foe's
 * in the left bar when BUTTONS (BATTLE BUTTONS, which reach into the right bar) show (MOVES_UNDER).
 * Else COMPACT: over the game's edges, clear of its own boxes (a GBA battle's: the foe's top left, yours right of the
 * middle, the text box along the bottom third): the foe's card (its kinds and catch hint only, the game shows its
 * name, level and HP) at the left edge between the foe's box and the text box, the moves' card in the top right
 * corner. Y[k] is card k's top; draw stacks the moves' card under the foe's when MOVES_UNDER. */
struct battle_cards_place {
  float em;
  float x[2], y[2], w;
  bool side, compact, movesUnder;
};
void battle_cards_place(int sw, int sh, struct view_rect game, bool buttons, struct battle_cards_place *out);
/* The cards' heights for INFO in PLACE's mode, em: the foe's and the moves'. */
float battle_cards_foe_em(const struct battle_card_info *info, bool compact);
float battle_cards_moves_em(const struct battle_card_info *info);
/* The word for a move's percent ("Strong", "Weak", "No effect", "" for an ordinary hit or unknown). */
const char *battle_cards_word(int pct);
/* Draws both cards. */
void battle_cards_draw(struct ukit *u, const struct uk_look *l, int sw, int sh, struct view_rect game, bool buttons,
                       const struct battle_card_info *info);
#endif

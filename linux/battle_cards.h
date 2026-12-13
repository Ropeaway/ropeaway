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

/* Where the two cards go on an SW x SH screen with the game at GAME: the foe's on the left, the moves' on the right,
 * both W wide, their tops at Y. SIDE: both fit in the side bars beside the game (else they sit over its edges). */
struct battle_cards_place {
  float em;
  float x[2], y, w;
  bool side;
};
void battle_cards_place(int sw, int sh, struct view_rect game, struct battle_cards_place *out);
/* The word for a move's percent ("Strong", "Weak", "No effect", "" for an ordinary hit or unknown). */
const char *battle_cards_word(int pct);
/* Draws both cards. */
void battle_cards_draw(struct ukit *u, const struct uk_look *l, int sw, int sh, struct view_rect game,
                       const struct battle_card_info *info);
#endif

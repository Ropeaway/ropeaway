/* FULL SCREEN's battle cards: the foe (name, level, HP rope, kinds, a wild one's catch hint) and your moves (what each
 * does to it), drawn in the look over the edges of a full-screen game, or in the side bars when they are wide enough.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_BATTLE_CARDS_H
#define POCKET_BATTLE_CARDS_H
#include <stdbool.h>

#include "view_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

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

/* A DS battle in FULL SCREEN: the top screen at GAME, with ONE SCREEN's battle strip (BAND, h 0: none) along its foot.
 * SIDE when the side bars fit a card, as above (the foe's card left, the moves' right, both clear of the band).
 * Else the foe's card alone, at the band's left end (BAND_LEFT is the room the strip's buttons leave it there,
 * battle_cards_band_room), scaled to the band's height; no band: no cards. Never over the top screen's middle, where
 * the foe stands. SHOW[k]: card k shows. */
struct battle_cards_ds {
  struct battle_cards_place p;
  bool show[2];
  bool inBand; // the foe's card sits in the band
};
/* The room to keep clear at the band's left end for the foe's card on an SW x SH screen (0: none, SIDE has the bars). */
int battle_cards_band_room(int sw, int sh, struct view_rect game, const struct battle_card_info *in);
void battle_cards_place_ds(int sw, int sh, struct view_rect game, struct view_rect band,
                           const struct battle_card_info *info, struct battle_cards_ds *out);
void battle_cards_draw_ds(struct ukit *u, const struct uk_look *l, int sw, int sh, struct view_rect game,
                          struct view_rect band, const struct battle_card_info *info);
/* A move's Strong / Weak / No effect tag (battle_cards_word) at the top right corner of a button at X, Y, W wide, EM
 * the tag's text size base; nothing for an ordinary hit. */
void battle_cards_move_tag(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, int pct);

struct pd_snapshot;
struct pd_battle_source;
/* The cards' facts from a battle read through SOURCE's names (a DS game's: ds_read_battle_companion): the left foe,
 * your left battler's moves; nothing in a double. */
void battle_cards_fill_source(const struct pd_snapshot *s, const struct pd_battle_source *src,
                              struct battle_card_info *in);

#ifdef __cplusplus
}
#endif
#endif

/* FULL SCREEN CARDS (BATTLE, pd_battle.h): the foe (name, level, HP rope, kinds, a wild one's catch hint), your side,
 * FIGHT / BAG / PARTY / RUN and your moves (what each does to it), drawn in the look over a full-screen game, each in
 * its place. A DS game's are its battle strip with the foe's card at its end, or both cards in the side bars.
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
  char you[40];        // your side: the one out, as the game spells it ("" none)
  int youLevel;        // 0: unknown
  int youHp, youMaxHp; // youMaxHp 0: no HP rope
  bool trainer;        // a trainer's battle: no running
};

/* Where a DS game's two cards go on an SW x SH screen with the game at GAME, both W wide (battle_cards_place_ds).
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

/* ---------- FULL SCREEN CARDS (BATTLE, pd_battle.h) ----------
 * Four cards over a full-screen game, each in one of six places (pd_bt_card_slot of CARDS): the foe (its name, level,
 * HP rope, kinds, a wild one's catch hint), your side (the one out, its level and HP), FIGHT / BAG / PARTY / RUN as four
 * big buttons, and your moves as four buttons, each tagged with what it does to the foe. The corners hold their cards
 * in from the screen's edges, the middle places on the edge's middle. */
#define BATTLE_CARD_BUTTONS 4
struct battle_cards_slots {
  float em;
  float x[4], y[4], w[4], h[4]; // card c's box (enum pd_bt_card), drawn when show[c]
  bool show[4];
};
void battle_cards_slots(int sw, int sh, int cards, const struct battle_card_info *info, struct battle_cards_slots *out);
/* The place (enum pd_bt_slot) a card let go at (X, Y) goes to: the top or bottom half, the left, middle or right
 * third. */
int battle_cards_slot_at(int sw, int sh, float x, float y);
/* The card at (X, Y), -1 for none; *BUTTON (may be NULL): the button under it on FIGHT / BAG / PARTY / RUN (an enum
 * pd_battle_action) or the moves card (the move's index), -1 for none. */
int battle_cards_hit(const struct battle_cards_slots *s, const struct battle_card_info *info, float x, float y,
                     int *button);
/* Draws the cards. COMMANDS: the game's battle menu can be pressed from here (BATTLE BUTTONS' input): FIGHT / BAG /
 * PARTY / RUN and the moves look like buttons; else they're a list to read. LIFTED: the card being dragged (-1 none),
 * drawn at (LX, LY) instead of its place. */
void battle_cards_draw_slots(struct ukit *u, const struct uk_look *l, int sw, int sh, int cards,
                             const struct battle_card_info *info, bool commands, int lifted, float lx, float ly);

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

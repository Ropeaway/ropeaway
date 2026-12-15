/* AUTOSAVE's question at the start of a game (autosave.h): a card over the game with the save and the autosave side by
 * side (when, play time, badges, place, party; the further one's facts in green), the autosave's picture, and two
 * answers, RESTORE AUTOSAVE and PLAY FROM SAVE. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_AUTOSAVE_CARD_H
#define POCKET_AUTOSAVE_CARD_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "autosave.h"

struct pd_canvas;

struct autosave_card {
  const struct autosave_info *save, *autosave;
  const uint32_t *thumb; // the autosave's picture (PD_STATE_THUMB_W x PD_STATE_THUMB_H), NULL = none
  char game[64];
  time_t now;
  int selected; // 0 RESTORE AUTOSAVE, 1 PLAY FROM SAVE
  bool replaces; // RESTORE puts the autosave in the save's place (a PC fan game's, backed up first), not a state
};

/* What the autosave was kept after, in the player's language ("AFTER A NEW BADGE", "AFTER REACHING <area>"). */
void autosave_event_text(const struct autosave_info *a, char *out, size_t n);
/* The card in the middle of C (over QUICK_CLEAR, as WHERE WAS I's). */
void autosave_card_draw(struct pd_canvas *c, const struct autosave_card *k);
#endif

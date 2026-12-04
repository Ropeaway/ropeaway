/* WHERE WAS I (SETTINGS > RECAP ON START): a card over the game, once it reaches the field after a break, that
 * says where the player is, the play time, the badges, the party, the next boss and what's left to do here.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_RECAP_H
#define POCKET_RECAP_H
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

struct pd_game;
struct pd_snapshot;
struct pd_canvas;

/* A break long enough for the card: the game last played (its save or resume state written) an hour or more ago. */
#define RECAP_BREAK_SECONDS 3600
/* How long the card stays up by itself. */
#define RECAP_SECONDS 8

struct recap {
  char game[64], ago[24];
  char place[40];         // "" = not known
  int hours, minutes;     // play time; hours -1 = not known
  int badges, badgeSlots; // badges -1 = not known
  int partyCount;
  char party[6][40];      // "NAME\tLV 31" / "NAME\tFAINTED" / "EGG\t"
  int topLevel;           // the party's highest level, 0 = none
  char boss[48];          // the next boss not beaten, "" = none known
  int bossLevel;
  char todo[96];          // the guide's first thing left to do here, "" = none
};

/* True when a game last played at LAST (0 = never) is due a card at NOW. */
bool recap_due(time_t last, time_t now);
/* Fills R from the game and a snapshot read at the field; false when there's nothing to tell (no party yet).
 * G may be NULL (names from the snapshot only, no card, boss or guide). */
bool recap_build(struct recap *r, const struct pd_game *g, const struct pd_snapshot *s, const char *gameName,
                 time_t last, time_t now);
/* The card in the middle of C (over QUICK_CLEAR, as quick_list_draw), SECONDS_LEFT in its hint. */
void recap_draw(struct pd_canvas *c, const struct recap *r, int secondsLeft);
#endif

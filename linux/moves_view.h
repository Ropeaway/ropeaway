/* GPL-3.0, see ../NOTICE. EDIT SAVE's MOVES page on the UI kit: the four moves beside what the Pokemon can learn (over it
 * in a narrow window), and the message that names every move that can't be used. Both are drawn inside the card of a
 * settings_view page drawn bare, as LAYOUT's tiles are (layout_view.h). */
#ifndef POCKET_MOVES_VIEW_H
#define POCKET_MOVES_VIEW_H
#include <SDL.h>
#include <stdbool.h>

#include "ui_kit.h"

enum { MV_HEAD, MV_PICK, MV_KNOWN, MV_LOCKED, MV_DO }; /* a row: a group's title, a move, one it knows, one for later, a button */
struct mv_row {
  int kind, id; /* the move, or the caller's number for a button */
  char name[48], info[64], how[24];
};
struct mv_slot {
  char name[48], info[64]; /* an empty slot: "" */
};

enum { MV_SLOTS, MV_LIST };
#define MV_SHOWN 40
struct moves_view {
  struct mv_slot slot[4];
  int slotAt;           /* the slot being changed */
  bool boosts;          /* a PP BOOSTS button under the slots; slotAt 4 is it */
  int tab;              /* 0 NOW, 1 LATER; -1: no tabs (no list for this game) */
  int nowCount, laterCount;
  char head[96], note[240];
  const struct mv_row *rows;
  int count, selected, scroll;
  int focus;            /* MV_SLOTS, MV_LIST */
  int pressed;          /* a moves_view_hit a finger is on, -1 none */
  void (*cased)(char *s, bool words);
  /* after a draw */
  bool stacked;         /* the slots two by two over the list */
  int fits;             /* rows that fit */
  SDL_FRect slotBox[5], tabBox[2], rowBox[MV_SHOWN];
};
void moves_view_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body, struct moves_view *v);
/* What (X, Y) is on: 0..3 a slot, 4 PP BOOSTS, 10 / 11 the tabs, 100 + a row; -1 nothing. */
int moves_view_hit(const struct moves_view *v, float x, float y);
/* The next row the cursor can be on, DELTA (1, -1) from AT; AT when there's none. Locked and known moves count (their
 * line can be read); titles don't. */
int moves_view_step(const struct moves_view *v, int at, int delta);

/* The message: groups of names, each with what's wrong, then the answers side by side. */
struct mv_line {
  bool head;
  char text[120], detail[96];
};
struct moves_problems {
  const struct mv_line *lines;
  int count;
  const char *answer[2];
  int selected, pressed;
  void (*cased)(char *s, bool words);
  SDL_FRect box[2]; /* after a draw */
};
void moves_problems_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body,
                         struct moves_problems *v);
int moves_problems_hit(const struct moves_problems *v, float x, float y);
#endif

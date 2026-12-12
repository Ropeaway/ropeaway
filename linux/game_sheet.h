/* GPL-3.0, see ../NOTICE. The GAME menu as a side sheet (the redesign's in-game menu A), in the three new looks
 * (ui_kit.h), drawn at the window's own resolution over the game: a card down the right side with "Paused", the
 * game's name and where you are, four big tiles (Resume, Party, Save state, Load state) and a list of the rest. Its
 * questions (overwrite the state? load it? quit?) are a small card in the middle of the sheet.
 *
 * Items keep the GAME menu's own numbers (main.c's switch on gameMenu.selected), so only the drawing and the moving
 * are new here. */
#ifndef POCKET_GAME_SHEET_H
#define POCKET_GAME_SHEET_H
#include <stdbool.h>

#include "ui_kit.h"

enum {
  SHEET_RESUME, SHEET_PARTY, SHEET_SAVE, SHEET_LOAD, SHEET_FAST, SHEET_FULLSCREEN, SHEET_QUIT, SHEET_SWITCH,
  SHEET_ACHIEVEMENTS, SHEET_ABOUT, SHEET_ITEMS
};
#define SHEET_HITS 16

struct game_sheet {
  char title[128]; // the game's name
  char where[96];  // "Route 119" ("" when not known)
  char saveSub[64], loadSub[64]; // under Save state / Load state: "Saved 2 min ago", "None yet"
  bool fast;       // fast-forward is on
  bool fullscreen;
  int selected;    // SHEET_*
  // A question over the sheet: its words, its two answers, which is picked (0 / 1). NULL: none.
  const char *ask;
  int askSelected;
  // Out (filled by game_sheet_draw): where things were drawn, for taps. kind 0 an item (a = SHEET_*), 1 an answer.
  struct {
    SDL_FRect r;
    int kind, a;
  } hits[SHEET_HITS];
  int hitCount;
};

/* Draws the sheet over what's on the renderer (the game), into an OW x OH output. */
void game_sheet_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, struct game_sheet *s);
/* The item after SEL going DX across / DY down (tiles two a row, then the list). */
int game_sheet_move(int sel, int dx, int dy);
/* What a tap at (X, Y) hit: an item (*KIND 0) or an answer (*KIND 1), or -1. */
int game_sheet_hit(const struct game_sheet *s, float x, float y, int *kind);
#endif

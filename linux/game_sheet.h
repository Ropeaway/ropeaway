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
  const char *detail;    // a line under the question ("" / NULL: none)
  const char *answer[2]; // the two answers (NULL: Cancel, Yes); the second is the accent, on the right
  // Out (filled by game_sheet_draw): where things were drawn, for taps. kind 0 an item (a = SHEET_*), 1 an answer.
  struct {
    SDL_FRect r;
    int kind, a;
  } hits[SHEET_HITS];
  int hitCount;
};

/* Draws the sheet over what's on the renderer (the game), into an OW x OH output. */
void game_sheet_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, struct game_sheet *s);
/* Only the question (ASK, DETAIL, ANSWER), a card in the middle of the screen over the dimmed game: the questions
 * asked before the GAME menu was ever opened (continue where you left off?), HINT along the foot. */
void game_sheet_question(struct ukit *u, const struct uk_look *l, int ow, int oh, struct game_sheet *s,
                         const char *hint);
/* A notice with up to three answers (the update's: Update now, Later, Skip this version), a card in the middle over
 * the dimmed screen: TITLE, BODY (up to four lines), then the answers along the foot, ANSWER[0] (the accent) on the
 * right and the rest leftward from it; s->askSelected picks one. N 0: no answers (BUSY: a rope runs along the foot,
 * for work under way such as a download). Taps hit kind 1, a = the answer's index. */
void game_sheet_choice(struct ukit *u, const struct uk_look *l, int ow, int oh, struct game_sheet *s, const char *title,
                       const char *body, const char *const *answer, int n, bool busy, unsigned ticks);
/* ABOUT in the look: LOGO, NAME, the CREDIT (pass it in capitals), URL and FOOT (lines split at '\n': the GPL's
 * notices and the way back), on a card over the dimmed game. */
void game_sheet_about(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_Texture *logo, const char *name,
                      const char *credit, const char *url, const char *foot);
/* The item after SEL going DX across / DY down (tiles two a row, then the list). */
int game_sheet_move(int sel, int dx, int dy);
/* What a tap at (X, Y) hit: an item (*KIND 0) or an answer (*KIND 1), or -1. */
int game_sheet_hit(const struct game_sheet *s, float x, float y, int *kind);
#endif

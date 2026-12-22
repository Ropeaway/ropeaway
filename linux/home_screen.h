/* GPL-3.0, see ../NOTICE. HOME: the game list's front page in the redesign's three looks (ui_kit.h), drawn at the
 * window's own resolution. A hero card for the game in focus (its box art, what it is, tags, where the save is, a
 * rope meter, the three save slots and one Play bar) over shelves of box art: "Keep playing", then one per console.
 * The model is filled by the game list (main.c); this file only draws it and moves the focus. */
#ifndef POCKET_HOME_SCREEN_H
#define POCKET_HOME_SCREEN_H
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "ui_kit.h"

#define HOME_SHELVES 28
#define HOME_SHELF_MAX 400
#define HOME_TAGS 6
#define HOME_BAR_BUTTONS 4 // Play, Edit save, Box art, Back up
#define HOME_HITS 600
#define HOME_SECTIONS 24
#define HOME_ITEMS 1200 // GRID / LIST: games plus group headers
#define HOME_CONTROLS 6 // Shelves, Grid, List, Sort, Group, Filter
#define HOME_SHEET_ROWS 13
#define HOME_SHEET_CHIPS 40

enum { HOME_TAG_PLAIN, HOME_TAG_RED, HOME_TAG_GREEN, HOME_TAG_PURPLE, HOME_TAG_TAN };
enum { HOME_FOCUS_SHELF, HOME_FOCUS_BAR, HOME_FOCUS_SLOTS, HOME_FOCUS_CONTROLS };
enum { HOME_CONTROL_SORT = 3, HOME_CONTROL_GROUP, HOME_CONTROL_FILTER };
enum { HOME_BAR_PLAY, HOME_BAR_EDIT, HOME_BAR_ART, HOME_BAR_BACKUP };
enum { HOME_HIT_GAME, HOME_HIT_BAR, HOME_HIT_SLOT, HOME_HIT_VIEW, HOME_HIT_SEARCH, HOME_HIT_SETTINGS, HOME_HIT_PICK,
       HOME_HIT_TAB, HOME_HIT_CONTROL, HOME_HIT_SECTION, HOME_HIT_SHOWALL, HOME_HIT_CHIP, HOME_HIT_SHEET,
       HOME_HIT_SCRIM };
enum { HOME_VIEW_SHELVES, HOME_VIEW_GRID, HOME_VIEW_LIST };

struct home_game {
  const char *title;
  const char *console; // "GBA", "NDS"...
  SDL_Texture *art;    // NULL: a coloured card with the name
  uint32_t c1, c2;     // that card's colours
  const char *tags[HOME_TAGS];
  int tagKinds[HOME_TAGS];
  bool dim; // a game the player hasn't got (ORIGINALS' COMPLETE look): drawn faded
};

struct home_slot {
  char name[32];             // "Slot 1"
  char line1[64], line2[64]; // "Route 119 · 5 badges", "21 h 40 m · today"
  bool empty;
};

struct home_shelf {
  char title[48], why[160];
  int showAll; // what its "Show all" opens (the list's own code, 1 up; 0 or less: no Show all)
  uint32_t tint;   // PLAY ORDER's phases: the shelf on a band of this colour (0: none)
  int numberFrom;  // and its covers numbered from this (0: not numbered)
  int count;
  int games[HOME_SHELF_MAX]; // indexes into the model's games
};

/* A group in GRID / LIST: a header that folds its games away (SORT AND GROUP, library_arrange.h). */
struct home_section {
  char title[40];
  int first, count; // its games' places in the model's order
  bool collapsed;
};

/* A row of the SORT AND GROUP sheet: its title and chips (ON: picked). */
struct home_sheet_row {
  const char *title;
  int count;
  const char *chips[HOME_SHEET_CHIPS];
  bool on[HOME_SHEET_CHIPS];
};

struct home_hit {
  SDL_FRect r;
  int kind, a, b;
};

struct home_model {
  const struct home_game *games;
  int gameCount;
  struct home_shelf shelves[HOME_SHELVES];
  int shelfCount;
  // The hero: the game in focus.
  int hero;            // index into games, -1: none (an empty list)
  char meta[160];       // "Keep playing · GBA romhack · v1.2"
  char about[480];     // a line or two about it ("" when the game info has none)
  char where[96];      // "Route 119 · 21 h 40 m · 5 of 8 badges"
  float progress;      // the rope meter, 0..1; < 0 = hidden
  struct home_slot slots[3];
  int activeSlot;      // the one Play starts
  bool slotsShown;     // false: a game with no save slots (the row is left out)
  bool barHidden;      // true: the hero's game isn't in the folder (ORIGINALS' COMPLETE), so no PLAY row
  // Focus.
  int focus;           // HOME_FOCUS_*
  int shelf, index;    // HOME_FOCUS_SHELF: which cover
  int bar;             // HOME_FOCUS_BAR: which button
  int slot;            // HOME_FOCUS_SLOTS: which card
  float scroll;        // the shelves' scroll (em), eased toward the focused shelf by home_draw
  float shelfScroll[HOME_SHELVES]; // each shelf's sideways scroll (em)
  int view;            // the view switch's pick (HOME_VIEW_*): what home_draw draws
  bool carts;          // SHELF LOOK: CARTRIDGES, the shelves' games as their console's cart standing on a plank
  // GRID and LIST: every game in the list's order (games[0..gameCount)), the one in focus, and the rows scrolled past.
  int pick;
  int first;           // the first row drawn (a row of covers in GRID, a game in LIST)
  int columns;         // GRID: covers a row (worked out by home_draw, for home_move)
  int rows;            // rows in view (worked out by home_draw)
  // COLLECTIONS ("All 28", "GBA 12"...): a rail of them beside GRID and above LIST; HOME_HIT_TAB when one is tapped.
  const char *const *tabs;
  int tabCount, tab;
  // GRID and LIST in SORT AND GROUP's order: ORDER[0..orderCount) are games (NULL: every game in its own order),
  // SECTIONS the groups over them (none: not grouped). PICK and FIRST count items: the games and group headers
  // as shown (home_item_game), folded groups' games left out.
  const int *order;
  int orderCount;
  struct home_section sections[HOME_SECTIONS];
  int sectionCount;
  // The controls under the bar: the view switch, then Sort, Group and Filter (their words), focus HOME_FOCUS_CONTROLS.
  int control;
  char sortLabel[64], sortShort[40], groupLabel[48], filterLabel[32]; // SORTSHORT: without the order
  bool filtered; // a filter is on (its pill is lit)
  // The SORT AND GROUP or FILTER sheet over it all, while SHEETOPEN: its title, rows, and the chip in focus. Taller
  // than the window, it scrolls (SHEETSCROLL, px: home_draw keeps the chip in focus in view; the wheel moves it).
  bool sheetOpen;
  const char *sheetTitle;
  int sheetRow, sheetChip, sheetRowCount;
  float sheetScroll;
  struct home_sheet_row sheet[HOME_SHEET_ROWS];
  const char *hint;    // the line along the bottom ("A Play · X Options · SELECT View")
  const char *empty;   // shown in place of the hero when there are no games
  SDL_Texture *logo;   // the brand mark in the bar
  SDL_Texture *(*art)(int game); // a game's box art when its home_game has none (asked only for covers in view)
  // Out: where things were drawn, for taps (filled by home_draw).
  struct home_hit hits[HOME_HITS];
  int hitCount;
};

/* Draws the model into an OW x OH output. */
void home_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, struct home_model *m);
/* Moves the focus by DX, DY (one step); true when it moved. */
bool home_move(struct home_model *m, int dx, int dy);
/* The game in focus: on the shelves, or GRID / LIST's pick (-1: none, a group header). */
int home_focused_game(const struct home_model *m);
/* GRID / LIST's items as shown (OUT, up to MAX): a game's place in ORDER, or -1 - section for a group's header.
 * Returns how many. */
int home_items(const struct home_model *m, int *out, int max);
/* The game an item shows (-1: a header); the item showing GAME (its group's header when that's folded; -1: none). */
int home_item_game(const struct home_model *m, int item);
int home_item_of_game(const struct home_model *m, int game);
/* The group header in focus in GRID / LIST, else -1. */
int home_focused_section(const struct home_model *m);
/* What a tap at (X, Y) hit (one of hits), or NULL. */
const struct home_hit *home_hit_at(const struct home_model *m, float x, float y);
/* A game's name as the looks show it: less a leading "Pokemon" ("Pokemon - Emerald", "Pokémon Gaia" -> "Emerald",
 * "Gaia"). Points into the same string; a name that is only that word is kept whole. */
const char *home_short_name(const char *s);

#endif

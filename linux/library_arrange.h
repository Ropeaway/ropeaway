/* GPL-3.0, see ../NOTICE. HOME's SORT AND GROUP: how the game list is ordered (name, last played, console, the
 * project's play order, difficulty, date added, an original's release year; either way round), grouped (console, type,
 * region, status, the game a romhack is built on, Fakemon, an original's generation, the play order's phase; each
 * group a section with a header that folds away) and narrowed by FILTER's rows (play status, Fakemon, built on,
 * release, console, type, region, difficulty, companion, features: any pick in a row, every row; features: every
 * pick). One choice a view (Shelves, Grid, List), kept in DATA/library-arrange.txt. The Android app's
 * LibraryArrange.kt is the same rules: change one, change both. */
#ifndef POCKET_LIBRARY_ARRANGE_H
#define POCKET_LIBRARY_ARRANGE_H
#include <stdbool.h>
#include <stddef.h>

enum { ARRANGE_SORT_NAME, ARRANGE_SORT_PLAYED, ARRANGE_SORT_PLATFORM, ARRANGE_SORT_PLAY_ORDER, ARRANGE_SORT_DIFFICULTY,
       ARRANGE_SORT_ADDED, ARRANGE_SORT_RELEASE, ARRANGE_SORTS };
enum { ARRANGE_GROUP_NONE, ARRANGE_GROUP_PLATFORM, ARRANGE_GROUP_TYPE, ARRANGE_GROUP_REGION, ARRANGE_GROUP_STATUS,
       ARRANGE_GROUP_BASE, ARRANGE_GROUP_CREATURES, ARRANGE_GROUP_GENERATION, ARRANGE_GROUP_PHASE, ARRANGE_GROUPS };
/* FILTER's rows. A game has one word in each (or none: not known), and any number of FEATURE words (game info's own
 * tags). A pick is kept as "key:word" ("creatures:Some Fakemon"). */
enum { ARRANGE_F_STATUS, ARRANGE_F_CREATURES, ARRANGE_F_BASE, ARRANGE_F_RELEASE, ARRANGE_F_PLATFORM, ARRANGE_F_TYPE,
       ARRANGE_F_REGION, ARRANGE_F_DIFFICULTY, ARRANGE_F_COMPANION, ARRANGE_F_FEATURE, ARRANGE_FACETS };
extern const char *const ARRANGE_FACET_TITLES[ARRANGE_FACETS]; // "Play status", "Fakemon", "Built on"...
extern const char *const ARRANGE_FACET_KEYS[ARRANGE_FACETS];   // "status", "creatures", "base"...
/* Consoles, oldest first (the PLATFORM sort's order and its groups'). */
enum { ARRANGE_GB, ARRANGE_GBC, ARRANGE_GBA, ARRANGE_NDS, ARRANGE_3DS, ARRANGE_PC, ARRANGE_PLATFORMS };
enum { ARRANGE_ORIGINAL, ARRANGE_ROMHACK, ARRANGE_FAN_GAME };
enum { ARRANGE_VIEW_SHELVES, ARRANGE_VIEW_GRID, ARRANGE_VIEW_LIST, ARRANGE_VIEWS };

extern const char *const ARRANGE_SORT_NAMES[ARRANGE_SORTS];   // "Name", "Recently played"...
extern const char *const ARRANGE_GROUP_NAMES[ARRANGE_GROUPS]; // "None", "Platform"...
extern const char *const ARRANGE_PLATFORM_NAMES[ARRANGE_PLATFORMS]; // "Game Boy"... "PC fan games"
/* The order's two words for SORT: "A to Z" / "Z to A", "Newest first" / "Oldest first"... */
const char *arrange_order_name(int sort, bool desc);

#define ARRANGE_TAGS 16
#define ARRANGE_COLLAPSED 24
#define ARRANGE_WORD 48
struct arrange {
  int sort, group;
  bool desc;
  int tagCount;
  char tags[ARRANGE_TAGS][ARRANGE_WORD]; // FILTER's picks, "key:word" (arrange_toggle_filter)
  int collapsedCount;
  char collapsed[ARRANGE_COLLAPSED][ARRANGE_WORD]; // groups folded away, by title
};
/* A view's choice before the player made one: Shelves and List grouped by console, Grid not grouped; A to Z. */
void arrange_default(struct arrange *a, int view);

#define ARRANGE_ITEM_TAGS 12
/* A game as SORT AND GROUP sees it. The words below are game info's (NULL or "": not known). */
struct arrange_item {
  const char *name;   // as the list shows it
  int platform;       // ARRANGE_GB...
  long long played;   // seconds, 0 = never
  long long added;    // seconds, 0 = not known
  int difficulty;     // 0 Vanilla, 1 Harder, 2 Hardcore, -1 not known
  int playRank;       // place in the play order (gamedata/info/play_order.txt), -1 = not in it
  int type;           // ARRANGE_ORIGINAL...
  const char *region; // game info's ("Johto and Kanto"), NULL / "" = not known
  const char *status; // the play status the player gave it; NULL: from PLAYED (Playing now, Played before, Not started)
  int statusRank;     // that status's place in the statuses' order (its group's and chip's place)
  const char *creatures; // "Realmon" | "Mixed" | "Fakemon"
  const char *base;      // the game a romhack is built on ("Emerald")
  const char *release;   // "Complete" | "Beta" | "Demo"
  const char *companion; // how much the companion reads: "Full" | "Partly" | "Beta" | "Play only" | "Untested"
  const char *tags[ARRANGE_ITEM_TAGS]; // FEATURE's words (arrange_item_tags fills them)
  int year;              // an original's release year (game info's released), 0 = not known
  int gen;               // an original's generation, 0 = none (a spin-off, or not an original)
  int phase;             // its phase's place in the play order (play_order.h), with PHASETITLE
  const char *phaseTitle; // that phase's group title ("Phase 1 · Retro foundations"); NULL: not in the order
};
/* A phase's group title: "Phase 1 · Retro foundations" (PHASE counts from 0), into OUT. */
void arrange_phase_title(int phase, const char *name, char *out, size_t size);
/* ITEM's features: game info's own TAGS but "Original" (that's TYPE's). */
void arrange_item_tags(struct arrange_item *item, const char *const *infoTags, int infoCount);
/* ITEM's word in FILTER's row FACET (not FEATURE), NULL when not known; *RANK its place in the row (may be NULL). */
const char *arrange_facet_value(const struct arrange_item *item, int facet, long long now, int *rank);

#define ARRANGE_SECTIONS 24
struct arrange_section {
  char title[ARRANGE_WORD]; // "Game Boy Advance", "Hoenn", "Playing now"...
  int first, count;         // its games in ORDER (count: all of them, folded or not)
  bool collapsed;
};
/* ITEMS arranged by A: ORDER gets the shown items' indices (filtered, sorted, group by group); returns how many.
 * SECTIONS (up to ARRANGE_SECTIONS, *SECTION_COUNT of them) are the groups in their order; none when A doesn't group.
 * NOW (seconds) tells "Playing now" (played in the last 14 days) from "Played before". */
int arrange_items(const struct arrange_item *items, int n, const struct arrange *a, long long now, int *order,
                  struct arrange_section *sections, int *sectionCount);
/* A FILTER row's choices: every word ITEMS have there, in the row's order (STATUS, CREATURES, RELEASE, PLATFORM,
 * TYPE, REGION, DIFFICULTY, COMPANION: their fixed order; BASE and FEATURE: most games first), a picked word no game
 * has kept at the end. COUNT: how many games the word would show with the other rows' picks as they are. */
struct arrange_choice {
  const char *word;
  int count;
  bool on;
};
int arrange_facet_choices(const struct arrange_item *items, int n, const struct arrange *a, long long now, int facet,
                          struct arrange_choice *out, int max);
/* A region as its group: "Johto and Kanto" -> "Johto", "Aevium" -> "New regions", "" -> "Not known". */
const char *arrange_region_group(const char *region);
/* Folds or opens GROUP (by title); picks or drops WORD in FILTER's row FACET. */
void arrange_toggle_collapsed(struct arrange *a, const char *group);
void arrange_toggle_filter(struct arrange *a, int facet, const char *word);
bool arrange_has_filter(const struct arrange *a, int facet, const char *word);
/* FILTER's pill: "Filter", "Filter: Some Fakemon" (one pick), "Filter: 3 on". */
void arrange_filter_label(const struct arrange *a, char *out, size_t size);
/* "sort=1;desc=0;group=2;tags=difficulty:Harder|base:Emerald;collapsed=Hoenn" (the Android app's Prefs keep the same
 * words). A pick saved before FILTER had rows ("Hard", "Fakemon", "Long") is read into its row. */
void arrange_encode(const struct arrange *a, char *out, size_t size);
void arrange_decode(const char *s, struct arrange *a, int view);
/* DATA/library-arrange.txt: one "shelves|grid|list <encoded>" line a view. */
void arrange_load(const char *root, int view, struct arrange *a);
bool arrange_save(const char *root, int view, const struct arrange *a);
/* NAME folded for sorting: lower case, accents off, letters, digits and single spaces only. */
void arrange_fold(const char *name, char *out, size_t size);

#endif

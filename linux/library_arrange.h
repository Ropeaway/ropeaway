/* GPL-3.0, see ../NOTICE. HOME's SORT AND GROUP: how the game list is ordered (name, last played, console, the
 * project's play order, difficulty, date added; either way round), grouped (console, type, region, status; each group
 * a section with a header that folds away) and narrowed (only games with every picked tag). One choice a view
 * (Shelves, Grid, List), kept in DATA/library-arrange.txt. The Android app's LibraryArrange.kt is the same rules:
 * change one, change both. */
#ifndef POCKET_LIBRARY_ARRANGE_H
#define POCKET_LIBRARY_ARRANGE_H
#include <stdbool.h>
#include <stddef.h>

enum { ARRANGE_SORT_NAME, ARRANGE_SORT_PLAYED, ARRANGE_SORT_PLATFORM, ARRANGE_SORT_PLAY_ORDER, ARRANGE_SORT_DIFFICULTY,
       ARRANGE_SORT_ADDED, ARRANGE_SORTS };
enum { ARRANGE_GROUP_NONE, ARRANGE_GROUP_PLATFORM, ARRANGE_GROUP_TYPE, ARRANGE_GROUP_REGION, ARRANGE_GROUP_STATUS,
       ARRANGE_GROUPS };
/* Consoles, oldest first (the PLATFORM sort's order and its groups'). */
enum { ARRANGE_GB, ARRANGE_GBC, ARRANGE_GBA, ARRANGE_NDS, ARRANGE_3DS, ARRANGE_PC, ARRANGE_PLATFORMS };
enum { ARRANGE_ORIGINAL, ARRANGE_ROMHACK, ARRANGE_FAN_GAME };
enum { ARRANGE_VIEW_SHELVES, ARRANGE_VIEW_GRID, ARRANGE_VIEW_LIST, ARRANGE_VIEWS };

extern const char *const ARRANGE_SORT_NAMES[ARRANGE_SORTS];   // "Name", "Recently played"...
extern const char *const ARRANGE_GROUP_NAMES[ARRANGE_GROUPS]; // "None", "Platform"...
extern const char *const ARRANGE_PLATFORM_NAMES[ARRANGE_PLATFORMS]; // "Game Boy"... "PC fan games"
/* The order's two words for SORT: "A to Z" / "Z to A", "Newest first" / "Oldest first"... */
const char *arrange_order_name(int sort, bool desc);

#define ARRANGE_TAGS 8
#define ARRANGE_COLLAPSED 16
#define ARRANGE_WORD 40
struct arrange {
  int sort, group;
  bool desc;
  int tagCount;
  char tags[ARRANGE_TAGS][ARRANGE_WORD]; // only games with every one of these
  int collapsedCount;
  char collapsed[ARRANGE_COLLAPSED][ARRANGE_WORD]; // groups folded away, by title
};
/* A view's choice before the player made one: Shelves and List grouped by console, Grid not grouped; A to Z. */
void arrange_default(struct arrange *a, int view);

#define ARRANGE_ITEM_TAGS 12
struct arrange_item {
  const char *name;   // as the list shows it
  int platform;       // ARRANGE_GB...
  long long played;   // seconds, 0 = never
  long long added;    // seconds, 0 = not known
  int difficulty;     // 0 Vanilla, 1 Harder, 2 Hardcore, -1 not known
  int playRank;       // place in the play order (gamedata/info/play_order.txt), -1 = not in it
  int type;           // ARRANGE_ORIGINAL...
  const char *region; // game info's ("Johto and Kanto"), NULL / "" = not known
  const char *tags[ARRANGE_ITEM_TAGS]; // what the filter can pick (arrange_item_tags fills them)
};
/* ITEM's filter tags from what it is: its type ("Romhack"), how hard ("Hard", "Hardcore"), CREATURES ("Fakemon"),
 * game info's own TAGS (up to 6), and "Play only" when the companion can't read it. */
void arrange_item_tags(struct arrange_item *item, const char *creatures, const char *const *infoTags, int infoCount,
                       bool playOnly);

#define ARRANGE_SECTIONS 16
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
/* The filter's choices: every tag ITEMS have, in a fixed order (types, difficulty, creatures, then the rest A to Z),
 * with how many games have each. Returns how many (at most MAX). */
int arrange_tag_list(const struct arrange_item *items, int n, const char **tags, int *counts, int max);
/* A region as its group: "Johto and Kanto" -> "Johto", "Aevium" -> "New regions", "" -> "Not known". */
const char *arrange_region_group(const char *region);
/* Folds or opens GROUP (by title); toggles a filter TAG. */
void arrange_toggle_collapsed(struct arrange *a, const char *group);
void arrange_toggle_tag(struct arrange *a, const char *tag);
bool arrange_has_tag(const struct arrange *a, const char *tag);
/* "sort=1;desc=0;group=2;tags=Hard|Fakemon;collapsed=Hoenn" (the Android app's Prefs keep the same words). */
void arrange_encode(const struct arrange *a, char *out, size_t size);
void arrange_decode(const char *s, struct arrange *a, int view);
/* DATA/library-arrange.txt: one "shelves|grid|list <encoded>" line a view. */
void arrange_load(const char *root, int view, struct arrange *a);
bool arrange_save(const char *root, int view, const struct arrange *a);
/* NAME folded for sorting: lower case, accents off, letters, digits and single spaces only. */
void arrange_fold(const char *name, char *out, size_t size);

#endif

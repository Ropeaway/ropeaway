/* COLLECTION on the desktop (SETTINGS > LIBRARY), ported from the Android app's SaveCollection.kt and
 * SaveCollectionScreen.kt: every Pokemon in every save the save editor can read, party and PC, in one list, found by a
 * name or a species, by game or shininess, in Pokedex, level or save order. Read only: what's done with one (OPEN its
 * save, TRADE it) goes through the save editor and TRADE SAVES, which back the save up first. GPL-3.0, see ../NOTICE. */
#pragma once
#include <stdbool.h>
#include <stddef.h>

struct save_edit;

/* One Pokemon: which save (SOURCE, an index into the editors given), where in it (BOX is SE_PARTY for the party), its
 * National Dex number (0 = not known: a hack's own species) and what the list shows. */
struct coll_item {
  int source, box, slot;
  int species, national, level;
  bool shiny, egg;
  char nick[32];
  char speciesName[32];
};

enum coll_sort { COLL_BY_NUMBER, COLL_BY_LEVEL, COLL_BY_GAME, COLL_SORTS };

struct coll {
  struct coll_item *items;
  int count, cap;
};

/* Every readable Pokemon of the N saves, party first, then box by box (empty slots and Bad Eggs left out). Appends to
 * C; false when memory ran out. */
bool coll_gather(struct coll *c, struct save_edit *const *saves, int n);
void coll_free(struct coll *c);
/* How many different species C holds (eggs and unknown numbers don't count). */
int coll_species(const struct coll *c);
/* Whether ITEM matches: GAME (-1 = every save), SHINY ONLY, and QUERY (a part of its name or its species', any case;
 * empty = any). */
bool coll_matches(const struct coll_item *item, int game, bool shinyOnly, const char *query);
/* Fills OUT (room for C's count) with the indices of the items that match, in SORT's order: by Pokedex number (then
 * highest level first), by level (highest first, then number), or by save (party then boxes). Eggs last in the first
 * two. Returns how many. */
int coll_shown(const struct coll *c, int game, bool shinyOnly, const char *query, enum coll_sort sort, int *out);
const char *coll_sort_label(enum coll_sort sort);
/* Where in its save it is: PARTY or BOX n. */
void coll_where(const struct coll_item *item, char *out, size_t size);

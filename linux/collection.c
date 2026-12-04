/* COLLECTION: see collection.h. GPL-3.0, see ../NOTICE. */
#include "collection.h"
#include "save_edit.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool push(struct coll *c, const struct coll_item *it) {
  if (c->count == c->cap) {
    int cap = c->cap ? c->cap * 2 : 256;
    struct coll_item *grown = realloc(c->items, (size_t)cap * sizeof *grown);
    if (!grown)
      return false;
    c->items = grown;
    c->cap = cap;
  }
  c->items[c->count++] = *it;
  return true;
}

static bool add(struct coll *c, struct save_edit *e, int source, int box, int slot) {
  struct se_mon m;
  if (!e->ops->mon(e, box, slot, &m) || m.species <= 0)
    return true;
  struct coll_item it = {.source = source, .box = box, .slot = slot, .species = m.species, .level = m.level,
                         .shiny = m.shiny && !m.egg, .egg = m.egg};
  it.national = m.egg ? 0 : se_national(e, m.species);
  snprintf(it.nick, sizeof it.nick, "%s", m.egg ? "EGG" : m.nick);
  const char *name = m.egg ? NULL : e->ops->species_name(e, m.species);
  snprintf(it.speciesName, sizeof it.speciesName, "%s", name ? name : "");
  return push(c, &it);
}

bool coll_gather(struct coll *c, struct save_edit *const *saves, int n) {
  for (int i = 0; i < n; i++) {
    struct save_edit *e = saves[i];
    if (!e)
      continue;
    for (int p = 0; p < 6; p++)
      if (!add(c, e, i, SE_PARTY, p))
        return false;
    int boxes = e->ops->boxes(e), slots = e->ops->box_slots(e);
    for (int b = 0; b < boxes; b++)
      for (int s = 0; s < slots; s++)
        if (!add(c, e, i, b, s))
          return false;
  }
  return true;
}

void coll_free(struct coll *c) {
  free(c->items);
  memset(c, 0, sizeof *c);
}

int coll_species(const struct coll *c) {
  int count = 0;
  for (int i = 0; i < c->count; i++) {
    const struct coll_item *it = &c->items[i];
    if (it->egg || it->national <= 0)
      continue;
    bool before = false;
    for (int k = 0; k < i && !before; k++)
      before = !c->items[k].egg && c->items[k].national == it->national;
    count += !before;
  }
  return count;
}

static bool has_text(const char *hay, const char *needle) {
  size_t n = strlen(needle);
  for (const char *h = hay; *h; h++) {
    size_t k = 0;
    while (k < n && h[k] && tolower((unsigned char)h[k]) == tolower((unsigned char)needle[k]))
      k++;
    if (k == n)
      return true;
  }
  return n == 0;
}

bool coll_matches(const struct coll_item *it, int game, bool shinyOnly, const char *query) {
  if (game >= 0 && it->source != game)
    return false;
  if (shinyOnly && !it->shiny)
    return false;
  while (query && *query == ' ')
    query++;
  if (!query || !*query)
    return true;
  char q[64];
  snprintf(q, sizeof q, "%s", query);
  for (size_t len = strlen(q); len && q[len - 1] == ' '; len--)
    q[len - 1] = 0;
  return has_text(it->nick, q) || (!it->egg && has_text(it->speciesName, q));
}

static const struct coll *sorting;
static enum coll_sort sortBy;
static int by_order(const void *pa, const void *pb) {
  int a = *(const int *)pa, b = *(const int *)pb;
  const struct coll_item *x = &sorting->items[a], *y = &sorting->items[b];
  if (sortBy != COLL_BY_GAME && x->egg != y->egg)
    return x->egg - y->egg;
  /* Unknown numbers (a hack's own species) after the known ones. */
  int nx = x->national > 0 ? x->national : 100000, ny = y->national > 0 ? y->national : 100000;
  if (sortBy == COLL_BY_NUMBER) {
    if (nx != ny)
      return nx - ny;
    if (x->level != y->level)
      return y->level - x->level;
  } else if (sortBy == COLL_BY_LEVEL) {
    if (x->level != y->level)
      return y->level - x->level;
    if (nx != ny)
      return nx - ny;
  }
  return a - b; /* gathered order: save by save, party then boxes */
}

int coll_shown(const struct coll *c, int game, bool shinyOnly, const char *query, enum coll_sort sort, int *out) {
  int n = 0;
  for (int i = 0; i < c->count; i++)
    if (coll_matches(&c->items[i], game, shinyOnly, query))
      out[n++] = i;
  sorting = c;
  sortBy = sort;
  qsort(out, (size_t)n, sizeof *out, by_order);
  return n;
}

const char *coll_sort_label(enum coll_sort sort) {
  static const char *const labels[COLL_SORTS] = {"BY NUMBER", "BY LEVEL", "BY GAME"};
  return sort >= 0 && sort < COLL_SORTS ? labels[sort] : "";
}

void coll_where(const struct coll_item *it, char *out, size_t size) {
  if (it->box == SE_PARTY)
    snprintf(out, size, "PARTY");
  else
    snprintf(out, size, "BOX %d", it->box + 1);
}

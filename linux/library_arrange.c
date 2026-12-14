/* GPL-3.0, see ../NOTICE. HOME's SORT AND GROUP (library_arrange.h). */
#include "library_arrange.h"
#include "pocket_os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *const ARRANGE_SORT_NAMES[ARRANGE_SORTS] = {"Name",       "Recently played", "Platform",
                                                       "Play order", "Difficulty",      "Date added"};
const char *const ARRANGE_GROUP_NAMES[ARRANGE_GROUPS] = {"None", "Platform", "Type", "Region", "Status"};
const char *const ARRANGE_PLATFORM_NAMES[ARRANGE_PLATFORMS] = {"Game Boy",    "Game Boy Color", "Game Boy Advance",
                                                               "Nintendo DS", "Nintendo 3DS",   "PC fan games"};
static const char *const TYPE_NAMES[] = {"Original", "Romhack", "Fan game"};
static const char *const STATUS_NAMES[] = {"Playing now", "Played before", "Not started yet"};
static const char *const REGIONS[] = {"Kanto", "Johto", "Hoenn", "Sinnoh", "Unova", "Kalos",
                                      "Alola", "Galar", "Paldea", "Orre"};
#define REGION_COUNT (int)(sizeof REGIONS / sizeof REGIONS[0])
#define PLAYING_NOW (14LL * 24 * 3600)

const char *arrange_order_name(int sort, bool desc) {
  static const char *const W[ARRANGE_SORTS][2] = {
      {"A to Z", "Z to A"},           {"Newest first", "Oldest first"},   {"Oldest console first", "Newest console first"},
      {"First to last", "Last to first"}, {"Easiest first", "Hardest first"}, {"Newest first", "Oldest first"}};
  return sort >= 0 && sort < ARRANGE_SORTS ? W[sort][desc ? 1 : 0] : "";
}

void arrange_default(struct arrange *a, int view) {
  memset(a, 0, sizeof *a);
  a->sort = ARRANGE_SORT_NAME;
  a->group = view == ARRANGE_VIEW_GRID ? ARRANGE_GROUP_NONE : ARRANGE_GROUP_PLATFORM;
}

/* À..ÿ (UTF-8 C3 80..BF) as their plain letter, lower case; 0 = drop it. */
static char latin1(unsigned char b) {
  static const char *const T = "aaaaaaaceeeeiiiidnooooo ouuuuyts" // C3 80..9F (À..ß)
                               "aaaaaaaceeeeiiiidnooooo ouuuuyty"; // C3 A0..BF (à..ÿ)
  if (b < 0x80 || b > 0xBF)
    return 0;
  char c = T[b - 0x80];
  return c == ' ' ? 0 : c;
}

void arrange_fold(const char *name, char *out, size_t size) {
  size_t n = 0;
  bool space = false;
  if (!size)
    return;
  for (const unsigned char *p = (const unsigned char *)(name ? name : ""); *p && n + 1 < size; p++) {
    char c = 0;
    if (*p >= 'A' && *p <= 'Z')
      c = (char)(*p - 'A' + 'a');
    else if ((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9'))
      c = (char)*p;
    else if (*p == 0xC3 && p[1]) {
      c = latin1(p[1]);
      p++;
    } else if (*p == ' ' || *p == '-' || *p == '_' || *p == ':' || *p == '.' || *p == '&' || *p == '/')
      space = n > 0;
    if (!c)
      continue;
    if (space && n + 2 < size)
      out[n++] = ' ';
    space = false;
    out[n++] = c;
  }
  out[n] = 0;
}

const char *arrange_region_group(const char *region) {
  if (!region || !*region)
    return "Not known";
  const char *best = NULL, *at = NULL;
  for (int i = 0; i < REGION_COUNT; i++) {
    const char *p = strstr(region, REGIONS[i]);
    if (p && (!at || p < at))
      at = p, best = REGIONS[i];
  }
  return best ? best : "New regions";
}

static int region_rank(const char *group) {
  for (int i = 0; i < REGION_COUNT; i++)
    if (!strcmp(group, REGIONS[i]))
      return i;
  return strcmp(group, "New regions") ? REGION_COUNT + 1 : REGION_COUNT;
}

void arrange_item_tags(struct arrange_item *item, const char *creatures, const char *const *infoTags, int infoCount,
                       bool playOnly) {
  int t = 0;
  memset(item->tags, 0, sizeof item->tags);
  if (item->type >= 0 && item->type <= 2)
    item->tags[t++] = TYPE_NAMES[item->type];
  if (item->difficulty == 1)
    item->tags[t++] = "Hard";
  else if (item->difficulty == 2)
    item->tags[t++] = "Hardcore";
  if (creatures && *creatures)
    item->tags[t++] = creatures;
  for (int i = 0; i < infoCount && t < ARRANGE_ITEM_TAGS - 1; i++)
    if (infoTags[i] && *infoTags[i] && strcmp(infoTags[i], "Original")) // "Original" is the type already
      item->tags[t++] = infoTags[i];
  if (playOnly && t < ARRANGE_ITEM_TAGS)
    item->tags[t++] = "Play only";
}

static bool item_has(const struct arrange_item *it, const char *tag) {
  for (int i = 0; i < ARRANGE_ITEM_TAGS && it->tags[i]; i++)
    if (!strcmp(it->tags[i], tag))
      return true;
  return false;
}

bool arrange_has_tag(const struct arrange *a, const char *tag) {
  for (int i = 0; i < a->tagCount; i++)
    if (!strcmp(a->tags[i], tag))
      return true;
  return false;
}

static void toggle(char (*list)[ARRANGE_WORD], int *count, int max, const char *word) {
  for (int i = 0; i < *count; i++)
    if (!strcmp(list[i], word)) {
      memmove(list[i], list[i + 1], (size_t)(*count - i - 1) * ARRANGE_WORD);
      (*count)--;
      return;
    }
  if (*count < max && word && *word && !strpbrk(word, ";|=\n"))
    snprintf(list[(*count)++], ARRANGE_WORD, "%s", word);
}

void arrange_toggle_collapsed(struct arrange *a, const char *group) {
  toggle(a->collapsed, &a->collapsedCount, ARRANGE_COLLAPSED, group);
}
void arrange_toggle_tag(struct arrange *a, const char *tag) { toggle(a->tags, &a->tagCount, ARRANGE_TAGS, tag); }

/* The group an item is in: its rank (the groups' order) and title. */
static int group_of(const struct arrange_item *it, int group, long long now, const char **title) {
  switch (group) {
  case ARRANGE_GROUP_PLATFORM: {
    int p = it->platform >= 0 && it->platform < ARRANGE_PLATFORMS ? it->platform : ARRANGE_GBA;
    *title = ARRANGE_PLATFORM_NAMES[p];
    return p;
  }
  case ARRANGE_GROUP_TYPE: {
    int t = it->type >= 0 && it->type <= 2 ? it->type : 0;
    *title = TYPE_NAMES[t];
    return t;
  }
  case ARRANGE_GROUP_REGION:
    *title = arrange_region_group(it->region);
    return region_rank(*title);
  case ARRANGE_GROUP_STATUS: {
    int s = it->played <= 0 ? 2 : now - it->played <= PLAYING_NOW ? 0 : 1;
    *title = STATUS_NAMES[s];
    return s;
  }
  }
  *title = "";
  return 0;
}

static const struct arrange_item *sItems;
static const struct arrange *sArrange;
static long long sNow;
static char (*sFolded)[96];

static int by_name(int a, int b) {
  int c = strcmp(sFolded[a], sFolded[b]);
  return c ? c : a - b;
}

/* SORT's key compare, -1/0/1 before the name decides; "not known" (never played, not in the play order, difficulty
 * not known) always goes after, whichever way round. */
static int compare(const void *pa, const void *pb) {
  int a = *(const int *)pa, b = *(const int *)pb;
  const struct arrange_item *x = &sItems[a], *y = &sItems[b];
  const struct arrange *r = sArrange;
  if (r->group != ARRANGE_GROUP_NONE) {
    const char *t1, *t2;
    int g1 = group_of(x, r->group, sNow, &t1), g2 = group_of(y, r->group, sNow, &t2);
    if (g1 != g2)
      return g1 - g2;
    int c = strcmp(t1, t2); // "New regions" share a rank
    if (c)
      return c;
  }
  long long kx = 0, ky = 0;
  bool ux = false, uy = false; // not known
  switch (r->sort) {
  case ARRANGE_SORT_PLAYED:
    kx = -x->played, ky = -y->played, ux = x->played <= 0, uy = y->played <= 0;
    break;
  case ARRANGE_SORT_ADDED:
    kx = -x->added, ky = -y->added, ux = x->added <= 0, uy = y->added <= 0;
    break;
  case ARRANGE_SORT_PLATFORM:
    kx = x->platform, ky = y->platform;
    break;
  case ARRANGE_SORT_PLAY_ORDER:
    kx = x->playRank, ky = y->playRank, ux = x->playRank < 0, uy = y->playRank < 0;
    break;
  case ARRANGE_SORT_DIFFICULTY:
    kx = x->difficulty, ky = y->difficulty, ux = x->difficulty < 0, uy = y->difficulty < 0;
    break;
  }
  if (ux != uy)
    return ux ? 1 : -1;
  int sign = r->desc ? -1 : 1;
  if (!ux && kx != ky)
    return kx < ky ? -sign : sign;
  // Then by name: the reverse too when the name is the sort (Z to A).
  int n = by_name(a, b);
  return r->sort == ARRANGE_SORT_NAME && r->desc ? -n : n;
}

int arrange_items(const struct arrange_item *items, int n, const struct arrange *a, long long now, int *order,
                  struct arrange_section *sections, int *sectionCount) {
  int shown = 0;
  if (sectionCount)
    *sectionCount = 0;
  if (n <= 0)
    return 0;
  sFolded = calloc((size_t)n, sizeof *sFolded);
  if (!sFolded)
    return 0;
  for (int i = 0; i < n; i++) {
    arrange_fold(items[i].name, sFolded[i], sizeof sFolded[i]);
    bool ok = true;
    for (int t = 0; t < a->tagCount && ok; t++)
      ok = item_has(&items[i], a->tags[t]);
    if (ok)
      order[shown++] = i;
  }
  sItems = items, sArrange = a, sNow = now;
  qsort(order, (size_t)shown, sizeof *order, compare);
  free(sFolded);
  sFolded = NULL;
  if (a->group == ARRANGE_GROUP_NONE || !sections || !sectionCount)
    return shown;
  int sc = 0;
  for (int k = 0; k < shown; k++) {
    const char *title;
    group_of(&items[order[k]], a->group, now, &title);
    if (sc && !strcmp(sections[sc - 1].title, title)) {
      sections[sc - 1].count++;
      continue;
    }
    if (sc == ARRANGE_SECTIONS) { // more groups than fit: the rest join the last one
      sections[sc - 1].count++;
      continue;
    }
    struct arrange_section *s = &sections[sc++];
    snprintf(s->title, sizeof s->title, "%s", title);
    s->first = k, s->count = 1;
    s->collapsed = false;
    for (int c = 0; c < a->collapsedCount; c++)
      if (!strcmp(a->collapsed[c], title))
        s->collapsed = true;
  }
  *sectionCount = sc;
  return shown;
}

static int tag_rank(const char *t) {
  static const char *const FIRST[] = {"Original", "Romhack", "Fan game", "Hard",  "Hardcore",
                                      "Realmon",  "Fakemon", "Mixed",    "Play only"};
  for (int i = 0; i < (int)(sizeof FIRST / sizeof FIRST[0]); i++)
    if (!strcmp(t, FIRST[i]))
      return i;
  return 100;
}

static int cmp_tag(const void *pa, const void *pb) {
  const char *a = *(const char *const *)pa, *b = *(const char *const *)pb;
  int ra = tag_rank(a), rb = tag_rank(b);
  return ra != rb ? ra - rb : strcmp(a, b);
}

int arrange_tag_list(const struct arrange_item *items, int n, const char **tags, int *counts, int max) {
  int k = 0;
  for (int i = 0; i < n; i++)
    for (int t = 0; t < ARRANGE_ITEM_TAGS && items[i].tags[t]; t++) {
      int j = 0;
      while (j < k && strcmp(tags[j], items[i].tags[t]))
        j++;
      if (j < k)
        continue;
      if (k == max)
        continue;
      tags[k++] = items[i].tags[t];
    }
  qsort(tags, (size_t)k, sizeof *tags, cmp_tag);
  for (int j = 0; j < k; j++) {
    counts[j] = 0;
    for (int i = 0; i < n; i++)
      counts[j] += item_has(&items[i], tags[j]);
  }
  return k;
}

static void join(char *out, size_t size, char (*list)[ARRANGE_WORD], int count) {
  size_t at = strlen(out);
  for (int i = 0; i < count && at < size; i++)
    at += (size_t)snprintf(out + at, size - at, "%s%s", i ? "|" : "", list[i]);
}

void arrange_encode(const struct arrange *a, char *out, size_t size) {
  if (!size)
    return;
  snprintf(out, size, "sort=%d;desc=%d;group=%d;tags=", a->sort, a->desc ? 1 : 0, a->group);
  join(out, size, (char(*)[ARRANGE_WORD])a->tags, a->tagCount);
  size_t at = strlen(out);
  if (at < size)
    snprintf(out + at, size - at, ";collapsed=");
  join(out, size, (char(*)[ARRANGE_WORD])a->collapsed, a->collapsedCount);
}

static void split(const char *v, size_t len, char (*list)[ARRANGE_WORD], int *count, int max) {
  *count = 0;
  while (len && *count < max) {
    const char *bar = memchr(v, '|', len);
    size_t w = bar ? (size_t)(bar - v) : len;
    if (w && w < ARRANGE_WORD) {
      memcpy(list[*count], v, w);
      list[(*count)++][w] = 0;
    }
    if (!bar)
      break;
    len -= w + 1, v = bar + 1;
  }
}

void arrange_decode(const char *s, struct arrange *a, int view) {
  arrange_default(a, view);
  if (!s)
    return;
  while (*s) {
    const char *end = strchr(s, ';');
    size_t len = end ? (size_t)(end - s) : strlen(s);
    const char *eq = memchr(s, '=', len);
    if (eq) {
      size_t kl = (size_t)(eq - s), vl = len - kl - 1;
      const char *v = eq + 1;
      int num = atoi(v);
      if (kl == 4 && !strncmp(s, "sort", 4) && num >= 0 && num < ARRANGE_SORTS)
        a->sort = num;
      else if (kl == 4 && !strncmp(s, "desc", 4))
        a->desc = num != 0;
      else if (kl == 5 && !strncmp(s, "group", 5) && num >= 0 && num < ARRANGE_GROUPS)
        a->group = num;
      else if (kl == 4 && !strncmp(s, "tags", 4))
        split(v, vl, a->tags, &a->tagCount, ARRANGE_TAGS);
      else if (kl == 9 && !strncmp(s, "collapsed", 9))
        split(v, vl, a->collapsed, &a->collapsedCount, ARRANGE_COLLAPSED);
    }
    if (!end)
      break;
    s = end + 1;
  }
}

static const char *const VIEW_KEYS[ARRANGE_VIEWS] = {"shelves", "grid", "list"};

void arrange_load(const char *root, int view, struct arrange *a) {
  arrange_default(a, view);
  if (view < 0 || view >= ARRANGE_VIEWS)
    return;
  char path[1200], line[1400];
  snprintf(path, sizeof path, "%s/library-arrange.txt", root);
  FILE *f = fopen(path, "rb");
  if (!f)
    return;
  size_t kl = strlen(VIEW_KEYS[view]);
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    if (!strncmp(line, VIEW_KEYS[view], kl) && line[kl] == ' ') {
      arrange_decode(line + kl + 1, a, view);
      break;
    }
  }
  fclose(f);
}

bool arrange_save(const char *root, int view, const struct arrange *a) {
  if (view < 0 || view >= ARRANGE_VIEWS)
    return false;
  struct arrange all[ARRANGE_VIEWS];
  for (int v = 0; v < ARRANGE_VIEWS; v++)
    if (v == view)
      all[v] = *a;
    else
      arrange_load(root, v, &all[v]);
  char path[1200], tmp[1210], enc[1400];
  snprintf(path, sizeof path, "%s/library-arrange.txt", root);
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return false;
  for (int v = 0; v < ARRANGE_VIEWS; v++) {
    arrange_encode(&all[v], enc, sizeof enc);
    fprintf(f, "%s %s\n", VIEW_KEYS[v], enc);
  }
  bool ok = fclose(f) == 0;
  return ok && pocket_replace(tmp, path);
}

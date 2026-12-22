/* GPL-3.0, see ../NOTICE. HOME's SORT AND GROUP (library_arrange.h). */
#include "library_arrange.h"
#include "pocket_os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *const ARRANGE_SORT_NAMES[ARRANGE_SORTS] = {"Name",       "Recently played", "Platform",
                                                       "Play order", "Difficulty",      "Date added", "Release"};
const char *const ARRANGE_GROUP_NAMES[ARRANGE_GROUPS] = {"None",   "Platform", "Type",       "Region",
                                                         "Status", "Built on", "Fakemon",    "Generation",
                                                         "Phase"};
const char *const ARRANGE_FACET_TITLES[ARRANGE_FACETS] = {"Play status", "Fakemon", "Built on",   "Release",   "Console",
                                                          "Type",        "Region",  "Difficulty", "Companion", "Features"};
const char *const ARRANGE_FACET_KEYS[ARRANGE_FACETS] = {"status",  "creatures", "base",       "release",   "console",
                                                        "type",    "region",    "difficulty", "companion", "tag"};
const char *const ARRANGE_PLATFORM_NAMES[ARRANGE_PLATFORMS] = {"Game Boy",    "Game Boy Color", "Game Boy Advance",
                                                               "Nintendo DS", "Nintendo 3DS",   "PC fan games"};
static const char *const TYPE_NAMES[] = {"Original", "Romhack", "Fan game"};
static const char *const STATUS_NAMES[] = {"Playing now", "Played before", "Not started yet"};
static const char *const CREATURE_WORDS[] = {"Realmon", "Mixed", "Fakemon"};
static const char *const CREATURE_NAMES[] = {"No Fakemon", "Some Fakemon", "All Fakemon"};
static const char *const RELEASE_NAMES[] = {"Complete", "Beta", "Demo"};
static const char *const DIFFICULTY_NAMES[] = {"Vanilla", "Harder", "Hardcore"};
static const char *const COMPANION_NAMES[] = {"Full", "Partly", "Beta", "Play only", "Untested", "No"};
#define COUNT(a) (int)(sizeof a / sizeof a[0])
static const char *const REGIONS[] = {"Kanto", "Johto", "Hoenn", "Sinnoh", "Unova", "Kalos",
                                      "Alola", "Galar", "Paldea", "Orre"};
#define REGION_COUNT (int)(sizeof REGIONS / sizeof REGIONS[0])
#define PLAYING_NOW (14LL * 24 * 3600)

const char *arrange_order_name(int sort, bool desc) {
  static const char *const W[ARRANGE_SORTS][2] = {
      {"A to Z", "Z to A"},           {"Newest first", "Oldest first"},   {"Oldest console first", "Newest console first"},
      {"First to last", "Last to first"}, {"Easiest first", "Hardest first"}, {"Newest first", "Oldest first"},
      {"Oldest first", "Newest first"}};
  return sort >= 0 && sort < ARRANGE_SORTS ? W[sort][desc ? 1 : 0] : "";
}

void arrange_phase_title(int phase, const char *name, char *out, size_t size) {
  snprintf(out, size, "Phase %d \xC2\xB7 %s", phase + 1, name ? name : "");
  size_t n = strlen(out);
  if (!size || n + 1 < size)
    return;
  while (n && ((unsigned char)out[n - 1] & 0xC0) == 0x80) // cut short: back to a whole UTF-8 letter
    n--;
  if (n && (unsigned char)out[n - 1] >= 0xC0)
    n--;
  out[n] = 0;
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

void arrange_item_tags(struct arrange_item *item, const char *const *infoTags, int infoCount) {
  int t = 0;
  memset(item->tags, 0, sizeof item->tags);
  for (int i = 0; i < infoCount && t < ARRANGE_ITEM_TAGS; i++)
    if (infoTags[i] && *infoTags[i] && strcmp(infoTags[i], "Original")) // "Original" is the type already
      item->tags[t++] = infoTags[i];
}

static int index_of(const char *const *list, int n, const char *w) {
  for (int i = 0; w && i < n; i++)
    if (!strcmp(list[i], w))
      return i;
  return -1;
}

const char *arrange_facet_value(const struct arrange_item *it, int facet, long long now, int *rank) {
  int k = 0, dummy;
  const char *w = NULL;
  if (!rank)
    rank = &dummy;
  *rank = 0;
  switch (facet) {
  case ARRANGE_F_STATUS:
    if (it->status && *it->status) {
      *rank = it->statusRank;
      return it->status;
    }
    k = it->played <= 0 ? 2 : now - it->played <= PLAYING_NOW ? 0 : 1;
    *rank = k;
    return STATUS_NAMES[k];
  case ARRANGE_F_CREATURES:
    k = index_of(CREATURE_WORDS, COUNT(CREATURE_WORDS), it->creatures);
    *rank = k;
    return k < 0 ? NULL : CREATURE_NAMES[k];
  case ARRANGE_F_BASE:
    return it->base && *it->base ? it->base : NULL;
  case ARRANGE_F_RELEASE:
    k = index_of(RELEASE_NAMES, COUNT(RELEASE_NAMES), it->release);
    *rank = k;
    return k < 0 ? NULL : RELEASE_NAMES[k];
  case ARRANGE_F_PLATFORM:
    k = it->platform >= 0 && it->platform < ARRANGE_PLATFORMS ? it->platform : ARRANGE_GBA;
    *rank = k;
    return ARRANGE_PLATFORM_NAMES[k];
  case ARRANGE_F_TYPE:
    k = it->type >= 0 && it->type <= 2 ? it->type : 0;
    *rank = k;
    return TYPE_NAMES[k];
  case ARRANGE_F_REGION:
    if (!it->region || !*it->region)
      return NULL;
    w = arrange_region_group(it->region);
    *rank = region_rank(w);
    return w;
  case ARRANGE_F_DIFFICULTY:
    if (it->difficulty < 0 || it->difficulty > 2)
      return NULL;
    *rank = it->difficulty;
    return DIFFICULTY_NAMES[it->difficulty];
  case ARRANGE_F_COMPANION:
    k = index_of(COMPANION_NAMES, COUNT(COMPANION_NAMES), it->companion);
    *rank = k;
    return k < 0 ? NULL : COMPANION_NAMES[k];
  }
  return NULL;
}

static bool item_has(const struct arrange_item *it, const char *tag) {
  for (int i = 0; i < ARRANGE_ITEM_TAGS && it->tags[i]; i++)
    if (!strcmp(it->tags[i], tag))
      return true;
  return false;
}

/* "key:word" for FACET's WORD. */
static void filter_word(int facet, const char *word, char *out) {
  snprintf(out, ARRANGE_WORD, "%s:%.36s", facet >= 0 && facet < ARRANGE_FACETS ? ARRANGE_FACET_KEYS[facet] : "tag",
           word ? word : "");
}

/* A kept pick's row (-1: none) and word. */
static int filter_facet(const char *pick, const char **word) {
  const char *colon = strchr(pick, ':');
  *word = colon ? colon + 1 : pick;
  for (int f = 0; colon && f < ARRANGE_FACETS; f++)
    if (strlen(ARRANGE_FACET_KEYS[f]) == (size_t)(colon - pick) && !strncmp(pick, ARRANGE_FACET_KEYS[f], colon - pick))
      return f;
  return -1;
}

bool arrange_has_filter(const struct arrange *a, int facet, const char *word) {
  char w[ARRANGE_WORD];
  filter_word(facet, word, w);
  for (int i = 0; i < a->tagCount; i++)
    if (!strcmp(a->tags[i], w))
      return true;
  return false;
}

void arrange_filter_label(const struct arrange *a, char *out, size_t size) {
  const char *w;
  if (a->tagCount == 1) {
    filter_facet(a->tags[0], &w);
    snprintf(out, size, "Filter: %.20s", w);
  } else if (a->tagCount)
    snprintf(out, size, "Filter: %d on", a->tagCount);
  else
    snprintf(out, size, "Filter");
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
void arrange_toggle_filter(struct arrange *a, int facet, const char *word) {
  char w[ARRANGE_WORD];
  filter_word(facet, word, w);
  toggle(a->tags, &a->tagCount, ARRANGE_TAGS, w);
}

/* ITEM shown by A's picks; SKIP: a row left out (its own chips' counts), -1 none. Any pick in a row, every row;
 * FEATURE: every pick. */
static bool item_passes(const struct arrange_item *it, const struct arrange *a, long long now, int skip) {
  bool picked[ARRANGE_FACETS] = {0}, hit[ARRANGE_FACETS] = {0};
  for (int i = 0; i < a->tagCount; i++) {
    const char *w;
    int f = filter_facet(a->tags[i], &w);
    if (f < 0 || f == skip)
      continue;
    if (f == ARRANGE_F_FEATURE) {
      if (!item_has(it, w))
        return false;
      continue;
    }
    picked[f] = true;
    const char *v = arrange_facet_value(it, f, now, NULL);
    if (v && !strcmp(v, w))
      hit[f] = true;
  }
  for (int f = 0; f < ARRANGE_FACETS; f++)
    if (picked[f] && !hit[f])
      return false;
  return true;
}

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
    int s;
    *title = arrange_facet_value(it, ARRANGE_F_STATUS, now, &s);
    return s;
  }
  case ARRANGE_GROUP_BASE: // A to Z (by title), the rest after
    *title = arrange_facet_value(it, ARRANGE_F_BASE, now, NULL);
    if (*title)
      return 0;
    *title = it->type == ARRANGE_ROMHACK ? "Not known" : "Not a romhack";
    return it->type == ARRANGE_ROMHACK ? 1 : 2;
  case ARRANGE_GROUP_CREATURES: {
    int s;
    *title = arrange_facet_value(it, ARRANGE_F_CREATURES, now, &s);
    if (*title)
      return s;
    *title = "Not known";
    return 3;
  }
  case ARRANGE_GROUP_GENERATION: { // oldest first, then the spin-offs, then the rest
    static const char *const GEN[] = {"", "Generation 1", "Generation 2", "Generation 3", "Generation 4",
                                      "Generation 5", "Generation 6", "Generation 7", "Generation 8", "Generation 9"};
    if (it->gen >= 1 && it->gen <= 9) {
      *title = GEN[it->gen];
      return it->gen;
    }
    *title = it->type == ARRANGE_ORIGINAL ? "Spin-offs" : "Not an original";
    return it->type == ARRANGE_ORIGINAL ? 10 : 11;
  }
  case ARRANGE_GROUP_PHASE: // the play order's phases in order, then the games it hasn't
    if (it->phase >= 0 && it->phaseTitle && *it->phaseTitle) {
      *title = it->phaseTitle;
      return it->phase;
    }
    *title = "Not in the order";
    return 1000;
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
  case ARRANGE_SORT_RELEASE:
    kx = x->year, ky = y->year, ux = x->year <= 0, uy = y->year <= 0;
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
    if (item_passes(&items[i], a, now, -1))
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

/* A word while the choices are put in order: its rank, or how many games have it at all. */
struct ranked {
  const char *word;
  int key;
};
static int cmp_up(const void *pa, const void *pb) { // smallest key first, then A to Z
  const struct ranked *a = pa, *b = pb;
  return a->key != b->key ? (a->key < b->key ? -1 : 1) : strcmp(a->word, b->word);
}

static int word_count(const struct arrange_item *items, int n, const struct arrange *a, long long now, int facet,
                      const char *word, int skip) {
  int count = 0;
  for (int i = 0; i < n; i++) {
    if (a && !item_passes(&items[i], a, now, skip))
      continue;
    const char *v = facet == ARRANGE_F_FEATURE ? NULL : arrange_facet_value(&items[i], facet, now, NULL);
    count += facet == ARRANGE_F_FEATURE ? item_has(&items[i], word) : v && !strcmp(v, word);
  }
  return count;
}

int arrange_facet_choices(const struct arrange_item *items, int n, const struct arrange *a, long long now, int facet,
                          struct arrange_choice *out, int max) {
  if (facet < 0 || facet >= ARRANGE_FACETS || max <= 0)
    return 0;
  bool most = facet == ARRANGE_F_BASE || facet == ARRANGE_F_FEATURE;
  struct ranked *r = calloc((size_t)max, sizeof *r);
  if (!r)
    return 0;
  int k = 0;
  for (int i = 0; i < n; i++) { // every word the games have
    const char *ws[ARRANGE_ITEM_TAGS];
    int wn = 0, rank = 0;
    if (facet == ARRANGE_F_FEATURE)
      while (wn < ARRANGE_ITEM_TAGS && items[i].tags[wn])
        ws[wn] = items[i].tags[wn], wn++;
    else if ((ws[0] = arrange_facet_value(&items[i], facet, now, &rank)))
      wn = 1;
    for (int j = 0; j < wn; j++) {
      int c = 0;
      while (c < k && strcmp(r[c].word, ws[j]))
        c++;
      if (c == k && k < max)
        r[k].word = ws[j], r[k].key = rank, k++;
    }
  }
  if (most) // most games first
    for (int c = 0; c < k; c++)
      r[c].key = -word_count(items, n, NULL, now, facet, r[c].word, -1);
  qsort(r, (size_t)k, sizeof *r, cmp_up);
  for (int i = 0; i < a->tagCount && k < max; i++) { // a picked word no game has: kept, so it can be dropped
    const char *w;
    if (filter_facet(a->tags[i], &w) != facet)
      continue;
    int c = 0;
    while (c < k && strcmp(r[c].word, w))
      c++;
    if (c == k)
      r[k++].word = w;
  }
  for (int c = 0; c < k; c++) {
    out[c].word = r[c].word;
    out[c].count = word_count(items, n, a, now, facet, r[c].word, facet == ARRANGE_F_FEATURE ? -1 : facet);
    out[c].on = arrange_has_filter(a, facet, r[c].word);
  }
  free(r);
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

/* A pick kept before FILTER had rows ("Hard", "Fakemon", "Long") as its row's ("difficulty:Harder"...). */
static void old_pick(char *pick) {
  static const char *const OLD[][2] = {
      {"Original", "type:Original"},   {"Romhack", "type:Romhack"},         {"Fan game", "type:Fan game"},
      {"Hard", "difficulty:Harder"},   {"Hardcore", "difficulty:Hardcore"}, {"Realmon", "creatures:No Fakemon"},
      {"Mixed", "creatures:Some Fakemon"}, {"Fakemon", "creatures:All Fakemon"}, {"Play only", "companion:Play only"}};
  const char *w;
  if (filter_facet(pick, &w) >= 0)
    return;
  for (int i = 0; i < COUNT(OLD); i++)
    if (!strcmp(pick, OLD[i][0])) {
      snprintf(pick, ARRANGE_WORD, "%s", OLD[i][1]);
      return;
    }
  char t[ARRANGE_WORD];
  snprintf(t, sizeof t, "%s", pick);
  filter_word(ARRANGE_F_FEATURE, t, pick);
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
      else if (kl == 4 && !strncmp(s, "tags", 4)) {
        split(v, vl, a->tags, &a->tagCount, ARRANGE_TAGS);
        for (int i = 0; i < a->tagCount; i++)
          old_pick(a->tags[i]);
      }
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

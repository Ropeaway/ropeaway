/* HOME's SORT AND GROUP (library_arrange.h). The Android app's LibraryArrangeTest checks the same cases. */
#include "library_arrange.h"
#include "pocket_os.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DAY (24LL * 3600)
#define NOW (1000 * DAY)

static struct arrange_item items[] = {
    // name, platform, played, added, difficulty, playRank, type, region, status, statusRank, creatures, base, release,
    // companion
    {"Anime Version", ARRANGE_GBA, NOW - 2 * DAY, 50, 0, 7, ARRANGE_ROMHACK, "Kanto and the Orange Islands", NULL, 0,
     "Realmon", "FireRed", "Beta", "Full", {0}, 0, 0, 0, NULL},
    {"Black", ARRANGE_NDS, 0, 40, 0, -1, ARRANGE_ORIGINAL, "Unova", NULL, 0, "Realmon", "", "Complete", "Partly", {0}, 0, 0, 0, NULL},
    {"Aesthetic Red", ARRANGE_GBA, NOW - 30 * DAY, 60, 1, -1, ARRANGE_ROMHACK, "Kanto", NULL, 0, "Realmon", "FireRed",
     "Complete", "Full", {0}, 0, 0, 0, NULL},
    {"Blue", ARRANGE_GB, 0, 0, -1, -1, ARRANGE_ORIGINAL, "", NULL, 0, NULL, NULL, NULL, "Play only", {0}, 0, 0, 0, NULL},
    {"\xc3\x93palo", ARRANGE_PC, 0, 70, 2, 47, ARRANGE_FAN_GAME, "Kanto", NULL, 0, "Mixed", "", "Complete", NULL, {0}, 0, 0, 0, NULL},
    {"Unbound", ARRANGE_GBA, NOW - DAY, 30, 1, 61, ARRANGE_ROMHACK, "Borrius", NULL, 0, "Mixed", "FireRed", "Complete",
     "Partly", {0}, 0, 0, 0, NULL},
};
#define N (int)(sizeof items / sizeof items[0])

static void want(const struct arrange *a, const int *w, int n) {
  int order[N];
  int got = arrange_items(items, N, a, NOW, order, NULL, NULL);
  if (got != n) {
    fprintf(stderr, "sort %d desc %d: %d shown, want %d\n", a->sort, a->desc, got, n);
    assert(0);
  }
  for (int i = 0; i < n; i++)
    if (order[i] != w[i]) {
      fprintf(stderr, "sort %d desc %d group %d: place %d is %d, want %d\n", a->sort, a->desc, a->group, i, order[i], w[i]);
      assert(0);
    }
}

int main(void) {
  const char *t0[] = {"Anime story"};
  arrange_item_tags(&items[0], t0, 1);
  arrange_item_tags(&items[1], (const char *[]){"Original", "Long"}, 2);
  arrange_item_tags(&items[2], NULL, 0);
  arrange_item_tags(&items[3], NULL, 0);
  arrange_item_tags(&items[4], (const char *[]){"New region", "Long"}, 2);
  arrange_item_tags(&items[5], (const char *[]){"New region", "Open world"}, 2);
  assert(!strcmp(items[1].tags[0], "Long") && !items[1].tags[1] && !items[2].tags[0]);

  char f[64];
  arrange_fold("Pok\xc3\xa9mon - Heart & Soul", f, sizeof f);
  assert(!strcmp(f, "pokemon heart soul"));
  arrange_fold("\xc3\x93palo", f, sizeof f);
  assert(!strcmp(f, "opalo"));

  struct arrange a;
  arrange_default(&a, ARRANGE_VIEW_GRID);
  assert(a.group == ARRANGE_GROUP_NONE && a.sort == ARRANGE_SORT_NAME);
  want(&a, (const int[]){2, 0, 1, 3, 4, 5}, 6); // A to Z, accents aside
  a.desc = true;
  want(&a, (const int[]){5, 4, 3, 1, 0, 2}, 6);
  a.sort = ARRANGE_SORT_PLAYED, a.desc = false;
  want(&a, (const int[]){5, 0, 2, 1, 3, 4}, 6); // last played first, never played after by name
  a.desc = true;
  want(&a, (const int[]){2, 0, 5, 1, 3, 4}, 6); // never played still last
  a.sort = ARRANGE_SORT_PLAY_ORDER, a.desc = false;
  want(&a, (const int[]){0, 4, 5, 2, 1, 3}, 6);
  a.sort = ARRANGE_SORT_DIFFICULTY;
  want(&a, (const int[]){0, 1, 2, 5, 4, 3}, 6); // not known last
  a.desc = true;
  want(&a, (const int[]){4, 2, 5, 0, 1, 3}, 6);
  a.sort = ARRANGE_SORT_PLATFORM, a.desc = false;
  want(&a, (const int[]){3, 2, 0, 5, 1, 4}, 6);
  a.sort = ARRANGE_SORT_ADDED;
  want(&a, (const int[]){4, 2, 0, 1, 5, 3}, 6);

  // Filters: any pick in a row, every row; features: every pick.
  arrange_default(&a, ARRANGE_VIEW_GRID);
  arrange_toggle_filter(&a, ARRANGE_F_TYPE, "Romhack");
  want(&a, (const int[]){2, 0, 5}, 3);
  arrange_toggle_filter(&a, ARRANGE_F_DIFFICULTY, "Harder");
  want(&a, (const int[]){2, 5}, 2);
  arrange_toggle_filter(&a, ARRANGE_F_TYPE, "Romhack");
  arrange_toggle_filter(&a, ARRANGE_F_DIFFICULTY, "Hardcore");
  want(&a, (const int[]){2, 4, 5}, 3); // Harder or Hardcore
  assert(a.tagCount == 2 && arrange_has_filter(&a, ARRANGE_F_DIFFICULTY, "Harder"));
  arrange_default(&a, ARRANGE_VIEW_GRID);
  arrange_toggle_filter(&a, ARRANGE_F_CREATURES, "Some Fakemon");
  arrange_toggle_filter(&a, ARRANGE_F_CREATURES, "All Fakemon");
  want(&a, (const int[]){4, 5}, 2); // new creatures
  arrange_toggle_filter(&a, ARRANGE_F_BASE, "FireRed");
  want(&a, (const int[]){5}, 1);
  arrange_default(&a, ARRANGE_VIEW_GRID);
  arrange_toggle_filter(&a, ARRANGE_F_FEATURE, "New region");
  arrange_toggle_filter(&a, ARRANGE_F_FEATURE, "Long");
  want(&a, (const int[]){4}, 1);
  arrange_default(&a, ARRANGE_VIEW_GRID);
  arrange_toggle_filter(&a, ARRANGE_F_STATUS, "Not started yet");
  arrange_toggle_filter(&a, ARRANGE_F_RELEASE, "Complete");
  want(&a, (const int[]){1, 4}, 2);
  char label[48];
  arrange_filter_label(&a, label, sizeof label);
  assert(!strcmp(label, "Filter: 2 on"));
  arrange_toggle_filter(&a, ARRANGE_F_RELEASE, "Complete");
  arrange_filter_label(&a, label, sizeof label);
  assert(!strcmp(label, "Filter: Not started yet"));

  // A row's choices: in order, counted with the other rows' picks.
  struct arrange_choice ch[32];
  arrange_default(&a, ARRANGE_VIEW_GRID);
  int k = arrange_facet_choices(items, N, &a, NOW, ARRANGE_F_CREATURES, ch, 32);
  assert(k == 2 && !strcmp(ch[0].word, "No Fakemon") && ch[0].count == 3 && !strcmp(ch[1].word, "Some Fakemon"));
  k = arrange_facet_choices(items, N, &a, NOW, ARRANGE_F_FEATURE, ch, 32);
  assert(k == 4 && !strcmp(ch[0].word, "Long") && ch[0].count == 2 && !strcmp(ch[1].word, "New region"));
  arrange_toggle_filter(&a, ARRANGE_F_TYPE, "Romhack");
  arrange_toggle_filter(&a, ARRANGE_F_BASE, "Emerald"); // a pick no game has
  k = arrange_facet_choices(items, N, &a, NOW, ARRANGE_F_TYPE, ch, 32);
  assert(k == 3 && !strcmp(ch[1].word, "Romhack") && ch[1].on && ch[1].count == 0); // nothing's built on it
  k = arrange_facet_choices(items, N, &a, NOW, ARRANGE_F_BASE, ch, 32);
  assert(k == 2 && !strcmp(ch[0].word, "FireRed") && ch[0].count == 3 && !ch[0].on && ch[1].on && !ch[1].count);
  k = arrange_facet_choices(items, N, &a, NOW, ARRANGE_F_STATUS, ch, 32);
  assert(k == 3 && !strcmp(ch[0].word, "Playing now") && !strcmp(ch[2].word, "Not started yet"));

  // The play status the player gave a game wins over PLAYED.
  static const char *const ST[] = {"New", "Up next", "Playing", "On hold", "Done", "Dropped"};
  static const int PICK[N] = {2, 1, 4, 4, 0, 2};
  for (int i = 0; i < N; i++)
    items[i].status = ST[PICK[i]], items[i].statusRank = PICK[i];
  arrange_default(&a, ARRANGE_VIEW_GRID);
  k = arrange_facet_choices(items, N, &a, NOW, ARRANGE_F_STATUS, ch, 32);
  assert(k == 4 && !strcmp(ch[0].word, "New") && !strcmp(ch[1].word, "Up next") && !strcmp(ch[3].word, "Done"));
  assert(ch[3].count == 2);
  for (int i = 0; i < N; i++)
    items[i].status = NULL;

  // Groups.
  arrange_default(&a, ARRANGE_VIEW_LIST);
  assert(a.group == ARRANGE_GROUP_PLATFORM);
  struct arrange_section s[ARRANGE_SECTIONS];
  int sc, order[N];
  assert(arrange_items(items, N, &a, NOW, order, s, &sc) == N);
  assert(sc == 4 && !strcmp(s[0].title, "Game Boy") && !strcmp(s[1].title, "Game Boy Advance") && s[1].count == 3);
  assert(s[1].first == 1 && order[1] == 2 && order[2] == 0 && order[3] == 5);
  a.group = ARRANGE_GROUP_REGION;
  arrange_toggle_collapsed(&a, "Kanto");
  arrange_items(items, N, &a, NOW, order, s, &sc);
  assert(sc == 4 && !strcmp(s[0].title, "Kanto") && s[0].count == 3 && s[0].collapsed);
  assert(!strcmp(s[1].title, "Unova") && !strcmp(s[2].title, "New regions") && !strcmp(s[3].title, "Not known"));
  a.group = ARRANGE_GROUP_STATUS;
  arrange_items(items, N, &a, NOW, order, s, &sc);
  assert(sc == 3 && !strcmp(s[0].title, "Playing now") && s[0].count == 2 && !strcmp(s[1].title, "Played before"));
  a.group = ARRANGE_GROUP_TYPE;
  arrange_items(items, N, &a, NOW, order, s, &sc);
  assert(sc == 3 && !strcmp(s[0].title, "Original") && !strcmp(s[2].title, "Fan game"));
  assert(!strcmp(arrange_region_group("Johto and Kanto"), "Johto"));
  a.group = ARRANGE_GROUP_BASE;
  arrange_items(items, N, &a, NOW, order, s, &sc);
  assert(sc == 2 && !strcmp(s[0].title, "FireRed") && s[0].count == 3 && !strcmp(s[1].title, "Not a romhack"));
  a.group = ARRANGE_GROUP_CREATURES;
  arrange_items(items, N, &a, NOW, order, s, &sc);
  assert(sc == 3 && !strcmp(s[1].title, "Some Fakemon") && !strcmp(s[2].title, "Not known"));
  a.group = ARRANGE_GROUP_TYPE;

  // ORIGINALS: by release year, grouped by generation (spin-offs, then the rest, after); PLAY ORDER: by phase.
  {
    struct arrange_item o[5] = {
        {.name = "Emerald", .type = ARRANGE_ORIGINAL, .year = 2004, .gen = 3, .phase = -1, .playRank = -1},
        {.name = "Ruby", .type = ARRANGE_ORIGINAL, .year = 2002, .gen = 3, .phase = 6, .playRank = 70},
        {.name = "Crystal", .type = ARRANGE_ORIGINAL, .year = 2000, .gen = 2, .phase = -1, .playRank = -1},
        {.name = "Gates to Infinity", .type = ARRANGE_ORIGINAL, .year = 2012, .phase = -1, .playRank = -1},
        {.name = "Glazed", .type = ARRANGE_ROMHACK, .phase = 0, .playRank = 1},
    };
    char p0[ARRANGE_WORD], p6[ARRANGE_WORD];
    arrange_phase_title(0, "Retro foundations", p0, sizeof p0);
    arrange_phase_title(6, "Replays and challenges", p6, sizeof p6);
    assert(!strcmp(p0, "Phase 1 \xC2\xB7 Retro foundations"));
    o[4].phaseTitle = p0, o[1].phaseTitle = p6;
    struct arrange r;
    arrange_default(&r, ARRANGE_VIEW_LIST);
    r.sort = ARRANGE_SORT_RELEASE, r.group = ARRANGE_GROUP_GENERATION;
    int ord[5];
    int k = arrange_items(o, 5, &r, NOW, ord, s, &sc);
    assert(k == 5 && sc == 4 && !strcmp(s[0].title, "Generation 2") && !strcmp(s[1].title, "Generation 3"));
    assert(ord[0] == 2 && ord[1] == 1 && ord[2] == 0 && ord[3] == 3 && ord[4] == 4);
    assert(!strcmp(s[2].title, "Spin-offs") && !strcmp(s[3].title, "Not an original"));
    assert(!strcmp(arrange_order_name(ARRANGE_SORT_RELEASE, false), "Oldest first"));
    r.sort = ARRANGE_SORT_PLAY_ORDER, r.group = ARRANGE_GROUP_PHASE;
    k = arrange_items(o, 5, &r, NOW, ord, s, &sc);
    assert(sc == 3 && !strcmp(s[0].title, p0) && !strcmp(s[1].title, p6) && !strcmp(s[2].title, "Not in the order"));
    assert(ord[0] == 4 && ord[1] == 1 && s[2].count == 3);
    char tiny[12];
    arrange_phase_title(0, "Retro", tiny, sizeof tiny); // "Phase 1 · R": cut at a whole letter
    assert(!strcmp(tiny, "Phase 1 \xC2\xB7 "));
  }

  // Kept words.
  char enc[512];
  arrange_encode(&a, enc, sizeof enc);
  assert(!strcmp(enc, "sort=0;desc=0;group=2;tags=;collapsed=Kanto"));
  struct arrange b;
  arrange_decode("sort=3;desc=1;group=4;tags=Hard|Fakemon|Long|base:Emerald;collapsed=Hoenn|Not known", &b,
                 ARRANGE_VIEW_GRID);
  assert(b.sort == 3 && b.desc && b.group == 4 && b.tagCount == 4 && !strcmp(b.tags[0], "difficulty:Harder"));
  assert(!strcmp(b.tags[1], "creatures:All Fakemon") && !strcmp(b.tags[2], "tag:Long") && !strcmp(b.tags[3], "base:Emerald"));
  arrange_encode(&b, enc, sizeof enc);
  assert(strstr(enc, "tags=difficulty:Harder|creatures:All Fakemon|tag:Long|base:Emerald;"));
  assert(b.collapsedCount == 2 && !strcmp(b.collapsed[1], "Not known"));
  arrange_decode("sort=99;group=-1", &b, ARRANGE_VIEW_LIST); // nonsense: the default
  assert(b.sort == 0 && b.group == ARRANGE_GROUP_PLATFORM);

  // Per view, in a file.
  char dir[400];
  snprintf(dir, sizeof dir, "%s/arrange-testXXXXXX", pocket_temp_root());
  if (!pocket_mkdtemp(dir))
    return 1;
  struct arrange g;
  arrange_default(&g, ARRANGE_VIEW_GRID);
  g.sort = ARRANGE_SORT_PLAYED;
  assert(arrange_save(dir, ARRANGE_VIEW_GRID, &g));
  arrange_default(&g, ARRANGE_VIEW_LIST);
  g.group = ARRANGE_GROUP_TYPE;
  assert(arrange_save(dir, ARRANGE_VIEW_LIST, &g));
  arrange_load(dir, ARRANGE_VIEW_GRID, &g);
  assert(g.sort == ARRANGE_SORT_PLAYED && g.group == ARRANGE_GROUP_NONE);
  arrange_load(dir, ARRANGE_VIEW_LIST, &g);
  assert(g.group == ARRANGE_GROUP_TYPE && g.sort == ARRANGE_SORT_NAME);
  arrange_load(dir, ARRANGE_VIEW_SHELVES, &g);
  assert(g.group == ARRANGE_GROUP_PLATFORM);
  puts("library arrange ok");
  return 0;
}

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
    // name, platform, played, added, difficulty, playRank, type, region
    {"Anime Version", ARRANGE_GBA, NOW - 2 * DAY, 50, 0, 7, ARRANGE_ROMHACK, "Kanto and the Orange Islands", {0}},
    {"Black", ARRANGE_NDS, 0, 40, 0, -1, ARRANGE_ORIGINAL, "Unova", {0}},
    {"Aesthetic Red", ARRANGE_GBA, NOW - 30 * DAY, 60, 1, -1, ARRANGE_ROMHACK, "Kanto", {0}},
    {"Blue", ARRANGE_GB, 0, 0, -1, -1, ARRANGE_ORIGINAL, "", {0}},
    {"\xc3\x93palo", ARRANGE_PC, 0, 70, 2, 47, ARRANGE_FAN_GAME, "Kanto", {0}},
    {"Unbound", ARRANGE_GBA, NOW - DAY, 30, 1, 61, ARRANGE_ROMHACK, "Borrius", {0}},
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
  arrange_item_tags(&items[0], "Realmon", t0, 1, false);
  arrange_item_tags(&items[1], "Realmon", (const char *[]){"Original", "Long"}, 2, false);
  arrange_item_tags(&items[2], "Realmon", NULL, 0, false);
  arrange_item_tags(&items[3], "", NULL, 0, true);
  arrange_item_tags(&items[4], "Mixed", NULL, 0, false);
  arrange_item_tags(&items[5], "Realmon", (const char *[]){"New region"}, 1, false);
  assert(!strcmp(items[1].tags[0], "Original") && !strcmp(items[1].tags[2], "Long") && !items[1].tags[3]);
  assert(!strcmp(items[2].tags[1], "Hard") && !strcmp(items[3].tags[1], "Play only"));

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

  // Filters: every picked tag.
  arrange_default(&a, ARRANGE_VIEW_GRID);
  arrange_toggle_tag(&a, "Romhack");
  want(&a, (const int[]){2, 0, 5}, 3);
  arrange_toggle_tag(&a, "Hard");
  want(&a, (const int[]){2, 5}, 2);
  arrange_toggle_tag(&a, "Romhack");
  want(&a, (const int[]){2, 5}, 2);
  assert(a.tagCount == 1 && arrange_has_tag(&a, "Hard"));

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

  // The filter's choices.
  const char *tags[32];
  int counts[32];
  int k = arrange_tag_list(items, N, tags, counts, 32);
  assert(!strcmp(tags[0], "Original") && counts[0] == 2 && !strcmp(tags[1], "Romhack") && counts[1] == 3);
  assert(!strcmp(tags[k - 1], "New region") || !strcmp(tags[k - 1], "Long") || !strcmp(tags[k - 1], "Anime story"));

  // Kept words.
  char enc[512];
  arrange_encode(&a, enc, sizeof enc);
  assert(!strcmp(enc, "sort=0;desc=0;group=2;tags=;collapsed=Kanto"));
  struct arrange b;
  arrange_decode("sort=3;desc=1;group=4;tags=Hard|Fakemon;collapsed=Hoenn|Not known", &b, ARRANGE_VIEW_GRID);
  assert(b.sort == 3 && b.desc && b.group == 4 && b.tagCount == 2 && !strcmp(b.tags[1], "Fakemon"));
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

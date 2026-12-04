/* COLLECTION (collection.h): every save's Pokemon gathered (party then boxes, empty slots and unreadable ones left
 * out), counted by kind, found by name, species, game or shininess, and sorted by number, level or save. Two made-up
 * saves stand behind save_edit's ops, so no real save is needed. */
#include "collection.h"
#include "save_edit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x)                                                                                                       \
  do {                                                                                                                 \
    if (!(x)) {                                                                                                        \
      fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                                          \
      exit(1);                                                                                                         \
    }                                                                                                                  \
  } while (0)

/* A made-up save: party and two boxes of three slots, species numbered as the National Dex (as Gen 4's are). */
struct fake {
  struct se_mon party[6], box[2][3];
  bool unreadable[2][3];
};
static struct fake *F(struct save_edit *e) { return e->impl; }
static int boxes(struct save_edit *e) { (void)e; return 2; }
static int box_slots(struct save_edit *e) { (void)e; return 3; }
static bool mon(struct save_edit *e, int box, int slot, struct se_mon *out) {
  struct fake *f = F(e);
  if (box == SE_PARTY) {
    if (slot < 0 || slot >= 6 || !f->party[slot].species)
      return false;
    *out = f->party[slot];
    return true;
  }
  if (f->unreadable[box][slot])
    return false;
  *out = f->box[box][slot];
  return true;
}
static const char *species_name(struct save_edit *e, int species) {
  (void)e;
  switch (species) {
  case 1: return "SPROUTLE";
  case 4: return "EMBERKIT";
  case 25: return "ZAPMOUSE";
  case 133: return "FLUFFEON";
  default: return NULL;
  }
}
static const struct se_ops FAKE_OPS = {.boxes = boxes, .box_slots = box_slots, .mon = mon, .species_name = species_name};

static struct se_mon M(int species, int level, const char *nick, bool shiny, bool egg) {
  struct se_mon m;
  memset(&m, 0, sizeof m);
  m.species = species, m.level = level, m.shiny = shiny, m.egg = egg;
  snprintf(m.nick, sizeof m.nick, "%s", nick);
  return m;
}

int main(void) {
  struct fake a, b;
  memset(&a, 0, sizeof a);
  memset(&b, 0, sizeof b);
  a.party[0] = M(25, 30, "SPARKY", false, false);
  a.party[1] = M(4, 12, "EMBERKIT", true, false);
  a.box[0][0] = M(1, 5, "SPROUTLE", false, false);
  a.box[0][2] = M(133, 1, "EGG", false, true); /* an egg: no number, no level shown */
  a.unreadable[1][1] = true;                   /* a Bad Egg: left out */
  b.party[0] = M(25, 50, "VOLT", true, false);
  b.box[1][2] = M(999, 40, "HACKMON", false, false); /* a hack's own species: no number */
  struct save_edit ea = {.ops = &FAKE_OPS, .impl = &a}, eb = {.ops = &FAKE_OPS, .impl = &b};
  struct save_edit *saves[] = {&ea, NULL, &eb};

  struct coll c = {0};
  CHECK(coll_gather(&c, saves, 3));
  CHECK(c.count == 6);
  /* Party first, then box by box, save by save. */
  CHECK(c.items[0].source == 0 && c.items[0].box == SE_PARTY && c.items[0].slot == 0 && c.items[0].species == 25);
  CHECK(c.items[1].box == SE_PARTY && c.items[1].slot == 1 && c.items[1].shiny);
  CHECK(c.items[2].box == 0 && c.items[2].slot == 0);
  CHECK(c.items[3].egg && c.items[3].national == 0 && !c.items[3].shiny && !strcmp(c.items[3].nick, "EGG"));
  CHECK(c.items[4].source == 2 && c.items[4].national == 25 && !strcmp(c.items[4].speciesName, "ZAPMOUSE"));
  CHECK(c.items[5].box == 1 && c.items[5].slot == 2 && c.items[5].national == 999);
  /* Kinds: two of number 25 count once; the egg doesn't count. */
  CHECK(coll_species(&c) == 4); /* 25, 4, 1 and the hack's own */
  puts("PASS gather");

  int shown[16];
  /* BY NUMBER: lowest number first, the higher level first on a tie, eggs last. */
  int n = coll_shown(&c, -1, false, "", COLL_BY_NUMBER, shown);
  CHECK(n == 6);
  CHECK(c.items[shown[0]].species == 1 && c.items[shown[1]].species == 4);
  CHECK(c.items[shown[2]].level == 50 && c.items[shown[3]].level == 30);
  CHECK(c.items[shown[4]].species == 999 && c.items[shown[5]].egg);
  /* BY LEVEL: highest first, eggs last. */
  n = coll_shown(&c, -1, false, NULL, COLL_BY_LEVEL, shown);
  CHECK(c.items[shown[0]].level == 50 && c.items[shown[1]].level == 40 && c.items[shown[2]].level == 30);
  CHECK(c.items[shown[n - 1]].egg);
  /* BY GAME: as gathered. */
  n = coll_shown(&c, -1, false, "", COLL_BY_GAME, shown);
  for (int i = 0; i < n; i++)
    CHECK(shown[i] == i);
  puts("PASS sort");

  /* One game, shiny only, a name or a species in any case. */
  CHECK(coll_shown(&c, 2, false, "", COLL_BY_NUMBER, shown) == 2);
  CHECK(coll_shown(&c, 0, true, "", COLL_BY_NUMBER, shown) == 1 && c.items[shown[0]].species == 4);
  CHECK(coll_shown(&c, -1, true, "", COLL_BY_NUMBER, shown) == 2);
  CHECK(coll_shown(&c, -1, false, "zap", COLL_BY_NUMBER, shown) == 2); /* both by species */
  CHECK(coll_shown(&c, -1, false, " spark ", COLL_BY_NUMBER, shown) == 1);
  CHECK(coll_shown(&c, -1, false, "fluff", COLL_BY_NUMBER, shown) == 0); /* an egg's species stays hidden */
  CHECK(coll_shown(&c, -1, false, "egg", COLL_BY_NUMBER, shown) == 1);
  CHECK(coll_shown(&c, -1, false, "nothing", COLL_BY_NUMBER, shown) == 0);
  puts("PASS filter");

  char where[16];
  coll_where(&c.items[0], where, sizeof where);
  CHECK(!strcmp(where, "PARTY"));
  coll_where(&c.items[5], where, sizeof where);
  CHECK(!strcmp(where, "BOX 2"));
  CHECK(!strcmp(coll_sort_label(COLL_BY_NUMBER), "BY NUMBER") && !strcmp(coll_sort_label(COLL_BY_GAME), "BY GAME"));
  /* se_national: Gen 4 (any editor not Gen 3's) numbers by the National Dex already. */
  CHECK(se_national(&ea, 133) == 133 && se_national(&ea, 0) == 0 && se_national(NULL, 25) == 0);
  coll_free(&c);
  CHECK(!c.items && !c.count);
  puts("PASS collection");
  return 0;
}

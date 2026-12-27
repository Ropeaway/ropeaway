/* SAVE EDITOR (save_edit.h): what it refuses, and, given real games, a whole round of changes on a copy of a save:
 * POCKET_SAVE_EDIT_GBA="<rom>|<save>" and / or POCKET_SAVE_EDIT_NDS="<rom>|<save>" (never committed, never the
 * originals: the test copies the save into a scratch folder first). */
#include "contest.h"
#include "save_edit.h"
#include "legality.h"
#include "presets.h"
#include "stat_tools.h"
#include "save_tables_gen.h"
#include "pocket_os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CHECK(x)                                                                                                       \
  do {                                                                                                                 \
    if (!(x)) {                                                                                                        \
      fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                                          \
      exit(1);                                                                                                         \
    }                                                                                                                  \
  } while (0)

static void write_bytes(const char *path, const void *data, size_t n) {
  FILE *f = fopen(path, "wb");
  CHECK(f && fwrite(data, 1, n, f) == n);
  fclose(f);
}
static void copy_file(const char *from, const char *to) {
  FILE *f = fopen(from, "rb");
  CHECK(f);
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  char *b = malloc((size_t)n);
  CHECK(b && fread(b, 1, (size_t)n, f) == (size_t)n);
  fclose(f);
  write_bytes(to, b, (size_t)n);
  free(b);
}

static void round_trip(const char *spec, const char *scratch) {
  char rom[1024], save[1100];
  const char *bar = strchr(spec, '|');
  CHECK(bar);
  snprintf(rom, sizeof rom, "%.*s", (int)(bar - spec), spec);
  snprintf(save, sizeof save, "%s/edit-test-%s.sav", scratch, strstr(rom, ".nds") ? "nds" : "gba");
  copy_file(bar + 1, save);
  char err[200] = "";
  struct save_edit *e = se_open(save, rom, err, sizeof err);
  if (!e) {
    fprintf(stderr, "%s\n", err);
    CHECK(0);
  }
  const struct se_ops *o = e->ops;
  printf("%s: money %ld\n", o->title(e), o->money(e));
  long money = o->money(e) == 1234 ? 4321 : 1234;
  CHECK(o->set_money(e, money, err, sizeof err));
  CHECK(!o->set_money(e, o->money_max(e) + 1, err, sizeof err));
  /* ADD AN ITEM lists a pocket's own items: every item the save already keeps in a pocket goes in that one. */
  if (o->item_pocket) {
    int checked = 0;
    for (int p = 0; p < o->pockets(e); p++)
      for (int i = 0; i < o->pocket_slots(e, p); i++) {
        struct se_item it;
        if (!o->pocket_item(e, p, i, &it) || !it.id || o->item_pocket(e, it.id) < 0)
          continue;
        if (o->item_pocket(e, it.id) != p)
          fprintf(stderr, "item %d is in %s, read as %s\n", it.id, o->pocket_name(e, p),
                  o->pocket_name(e, o->item_pocket(e, it.id)));
        CHECK(o->item_pocket(e, it.id) == p);
        checked++;
      }
    printf("  %d items each in its own pocket\n", checked);
  }
  /* LEGALITY: a save from real play has nothing the game couldn't have made (a CHECK, an egg move, is fine). */
  {
    int legal = 0, soft = 0, slots = o->box_slots(e);
    for (int b = SE_PARTY; b < o->boxes(e); b++)
      for (int s = 0; s < (b == SE_PARTY ? 6 : slots); s++) {
        struct se_mon pm;
        if (!o->mon(e, b, s, &pm))
          continue;
        struct lg_issue v[LG_MAX];
        int n = lg_check(e, &pm, v, LG_MAX);
        for (int i = 0; i < n; i++)
          fprintf(stderr, "  box %d slot %d %s: %s%s\n", b, s, o->species_name(e, pm.species), v[i].text,
                  v[i].hard ? " (NOT LEGAL)" : "");
        CHECK(lg_soft_only(v, n));
        legal += !n;
        soft += n > 0;
      }
    printf("  legality: %d LEGAL, %d CHECK, none not legal\n", legal, soft);
    struct se_mon bad;
    CHECK(o->mon(e, SE_PARTY, 0, &bad));
    for (int i = 0; i < 6; i++)
      bad.evs[i] = 255, bad.ivs[i] = 40;
    bad.held = o->item_max(e) + 1;
    struct lg_issue v[LG_MAX];
    int n = lg_check(e, &bad, v, LG_MAX);
    CHECK(n >= 8 && !lg_soft_only(v, n));
    CHECK(lg_fix_all(e, &bad) >= 8);
    n = lg_check(e, &bad, v, LG_MAX);
    CHECK(lg_soft_only(v, n));
    int total = 0;
    for (int i = 0; i < 6; i++) {
      total += bad.evs[i];
      CHECK(bad.ivs[i] == (bad.noIvs ? 0 : 31));
    }
    CHECK(total == 510 && bad.evs[0] == 255 && bad.evs[5] == 0 && bad.held == 0);
    puts("  FIX ALL puts IVs, EVs and the item right");
  }
  /* STATS: the party's most HP, worked out from the base stats, is what the game itself keeps. */
  if (o->base_stats) {
    int checked = 0;
    for (int s = 0; s < 6; s++) {
      struct se_mon pm;
      int base[6], st[6];
      if (!o->mon(e, SE_PARTY, s, &pm) || pm.egg || !pm.maxHp)
        continue;
      CHECK(o->base_stats(e, pm.species, base));
      st_stats(base, pm.ivs, pm.evs, pm.level, pm.nature, st);
      if (st[0] != pm.maxHp)
        fprintf(stderr, "  %s Lv%d: HP worked out %d, the game's %d\n", o->species_name(e, pm.species), pm.level, st[0],
                pm.maxHp);
      CHECK(st[0] == pm.maxHp);
      checked++;
    }
    printf("  STATS: %d party HP worked out as the game has them\n", checked);
  }
  /* TRAINER (Gen 3): play time, badges and the Pokedex read, changed and read back. */
  if (se_move_ready(e)) {
    int h, mi, s;
    CHECK(se_play_time(e, &h, &mi, &s));
    int badges = se_badges(e), seen = se_dex_count(e, false), caught = se_dex_count(e, true);
    printf("  trainer: play time %d:%02d:%02d, badges %02X, dex %d seen / %d caught, national %s\n", h, mi, s, badges,
           seen, caught, se_dex_national(e) ? "on" : "off");
    // SAVE SLOTS' HALL OF FAME: known exactly where the badges are.
    CHECK((se_hall_of_fame(e) >= 0) == (badges >= 0));
    printf("  hall of fame: %d\n", se_hall_of_fame(e));
    CHECK(se_set_play_time(e, 123, 45, 6) && se_play_time(e, &h, &mi, &s) && h == 123 && mi == 45 && s == 6);
    CHECK(!se_set_play_time(e, 1, 60, 0));
    if (badges >= 0) {
      CHECK(se_set_badges(e, 0x5A) && se_badges(e) == 0x5A);
      CHECK(se_set_badges(e, badges) && se_badges(e) == badges);
      CHECK(seen >= caught && caught >= 0);
      int added = se_dex_fill(e, false);
      CHECK(added >= 0 && se_dex_count(e, true) == caught + added && se_dex_count(e, true) >= 151);
      printf("  dex fill: %d newly caught\n", added);
    }
  }
  /* COPY AS SHOWDOWN: the lead written as a set and read back by PASTE SET gives the same nature, EVs, IVs and moves. */
  {
    struct se_mon lead, back;
    CHECK(o->mon(e, SE_PARTY, 0, &lead));
    char text[1024];
    CHECK(preset_export(e, &lead, text, sizeof text) < (int)sizeof text);
    struct preset_list one = {0};
    CHECK(presets_parse("copy.txt", text, strlen(text), se_generation(e), &one) == 1);
    back = lead;
    for (int i = 0; i < 6; i++)
      back.evs[i] = back.ivs[i] = 0;
    back.nature = (lead.nature + 1) % 25;
    struct preset_notes notes;
    preset_apply(e, &one.v[0], &back, &notes);
    if (memcmp(back.evs, lead.evs, sizeof lead.evs) || memcmp(back.ivs, lead.ivs, sizeof lead.ivs) ||
        back.nature != lead.nature || memcmp(back.moves, lead.moves, sizeof lead.moves))
      fprintf(stderr, "%s\n", text);
    CHECK(!memcmp(back.evs, lead.evs, sizeof lead.evs) && !memcmp(back.ivs, lead.ivs, sizeof lead.ivs));
    CHECK(back.nature == lead.nature && !memcmp(back.moves, lead.moves, sizeof lead.moves));
    presets_free(&one);
    printf("  COPY AS SHOWDOWN reads back the same\n");
  }

  /* The party's first Pokemon: a new level, nature, IVs and a nickname; then refusals. */
  struct se_mon m, again;
  CHECK(o->mon(e, SE_PARTY, 0, &m));
  printf("  lead %s Lv%d %s\n", o->species_name(e, m.species), m.level, se_nature_name(m.nature));
  struct se_mon want = m;
  want.level = m.level < 100 ? m.level + 1 : 99;
  want.nature = (m.nature + 3) % 25;
  for (int i = 0; i < 6; i++)
    want.ivs[i] = m.noIvs ? 0 : 31; /* R.O.W.E. keeps none: an IV is refused */
  if (m.noIvs) {
    struct se_mon iv = m;
    iv.ivs[0] = 1;
    CHECK(!o->set_mon(e, SE_PARTY, 0, &iv, err, sizeof err));
  }
  snprintf(want.nick, sizeof want.nick, "DAISY");
  CHECK(o->set_mon(e, SE_PARTY, 0, &want, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
  CHECK(o->mon(e, SE_PARTY, 0, &again));
  CHECK(again.level == want.level && again.nature == want.nature && !strcmp(again.nick, "DAISY"));
  CHECK(again.ivs[5] == want.ivs[5] && again.species == m.species && again.shiny == m.shiny);
  CHECK(again.maxHp > 0 && again.hp <= again.maxHp);
  struct se_mon bad = again;
  bad.moves[1] = bad.moves[0];
  CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
  bad = again;
  bad.evs[0] = bad.evs[1] = bad.evs[2] = 255;
  CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
  bad = again;
  bad.species = o->species_max(e) + 1;
  CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
  bad = again;
  bad.level = 101;
  CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));

  /* BALL: the lead moved to the game's last ball and back; one the game doesn't have is refused. */
  {
    int balls[32], k = se_balls(e, balls, 32);
    if (k && again.ball) {
      struct se_mon ball = again, back;
      ball.ball = balls[k - 1] == again.ball ? balls[0] : balls[k - 1];
      CHECK(o->set_mon(e, SE_PARTY, 0, &ball, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
      CHECK(o->mon(e, SE_PARTY, 0, &back) && back.ball == ball.ball && back.species == again.species);
      CHECK(back.metLevel == again.metLevel && back.metGame == again.metGame && back.nature == again.nature);
      bad = back;
      bad.ball = 26;
      CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
      CHECK(o->set_mon(e, SE_PARTY, 0, &again, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
      CHECK(o->mon(e, SE_PARTY, 0, &back) && back.ball == again.ball);
      printf("  ball %s to %s and back (%d balls)\n", se_ball_name(again.ball), se_ball_name(ball.ball), k);
    }
  }

  /* DS games and R.O.W.E.: the second Pokemon made shiny (or not), its nature and gender kept. */
  if (se_generation(e) >= 4 || m.noIvs) { /* and R.O.W.E., whose shininess is a flag */
    struct se_mon two, back;
    if (o->mon(e, SE_PARTY, 1, &two) && !two.egg) {
      struct se_mon flip = two;
      flip.shiny = !two.shiny;
      CHECK(o->set_mon(e, SE_PARTY, 1, &flip, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
      CHECK(o->mon(e, SE_PARTY, 1, &back) && back.shiny == flip.shiny && back.nature == two.nature);
      CHECK(back.species == two.species && back.ability == two.ability && !strcmp(back.nick, two.nick));
      printf("  %s made %s\n", o->species_name(e, two.species), back.shiny ? "shiny" : "not shiny");
    }
  }

  /* Gen 3's extras: friendship, the first move's PP Ups, and EXP one past the level's least; then refusals. */
  if (again.extras && again.level < 100) {
    long lo = again.exp;
    want = again;
    want.friendship = again.friendship == 200 ? 201 : 200;
    if (want.moves[0] && !again.noIvs) /* R.O.W.E. keeps no PP Ups either */
      want.ppUps[0] = 3;
    want.exp = lo + 1;
    CHECK(o->set_mon(e, SE_PARTY, 0, &want, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
    CHECK(o->mon(e, SE_PARTY, 0, &again));
    CHECK(again.friendship == want.friendship && again.ppUps[0] == want.ppUps[0] && again.level == want.level);
    CHECK(again.exp == lo + 1 || (fprintf(stderr, "exp %ld, wanted %ld\n", again.exp, lo + 1), 0));
    bad = again;
    bad.exp = 0;
    CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
    printf("  refused: %s\n", err);
    bad = again;
    bad.friendship = 256;
    CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
    bad = again;
    bad.ppUps[0] = 4;
    CHECK(!o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
  }

  /* The contest stats, where the game's records keep them. */
  if (again.contest) {
    struct se_mon back;
    int need;
    want = again;
    for (int i = 0; i < SE_CONTEST; i++)
      want.contestStats[i] = again.contestStats[i] ^ (0x5A + i);
    CHECK(o->set_mon(e, SE_PARTY, 0, &want, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
    CHECK(o->mon(e, SE_PARTY, 0, &back) && !memcmp(back.contestStats, want.contestStats, sizeof back.contestStats));
    CHECK(!memcmp(back.evs, again.evs, sizeof back.evs) && !memcmp(back.ivs, again.ivs, sizeof back.ivs));
    CHECK(o->set_mon(e, SE_PARTY, 0, &again, err, sizeof err));
    printf("  contest stats changed and back; the fish that evolves by beauty needs %d (state %d for the lead)\n",
           ct_beauty(e, se_generation(e) == 3 ? 328 : 349, NULL), ct_state(e, &again, &need));
  }

  /* Legal moves: in a retail game a new move must be one it could learn; one it can is taken. */
  if (o->learnable) {
    static uint16_t ok[512];
    bool complete = false;
    int count = o->learnable(e, again.species, again.level, ok, 512, &complete);
    printf("  %d moves it can learn%s\n", count, complete ? " (retail lists)" : "");
    CHECK(count > 0 || (count == -1 && !complete)); /* -1: a hack whose lists the companion can't read */
    if (complete) {
      /* Egg moves count: Bulbasaur (species 1) hatches knowing Light Screen (113) in every Gen 3 game. */
      static uint16_t egg[512];
      int eggCount = o->learnable(e, 1, 1, egg, 512, &complete);
      bool lightScreen = false;
      for (int k = 0; k < eggCount; k++)
        lightScreen |= egg[k] == 113;
      CHECK(lightScreen);
      int no = 0, yes = 0;
      for (int mv = 1; mv <= 354 && (!no || !yes); mv++) {
        bool can = false, knows = false;
        for (int k = 0; k < count; k++)
          can |= ok[k] == mv;
        for (int k = 0; k < 4; k++)
          knows |= again.moves[k] == mv;
        if (!knows && !can && !no)
          no = mv;
        if (!knows && can && !yes)
          yes = mv;
      }
      bad = again;
      bad.moves[3] = no;
      CHECK(no && !o->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
      printf("  refused: %s\n", err);
      want = again;
      want.moves[3] = yes;
      want.ppUps[3] = 0;
      CHECK(yes && (o->set_mon(e, SE_PARTY, 0, &want, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0)));
      CHECK(o->mon(e, SE_PARTY, 0, &again) && again.moves[3] == yes);
    }
  }

  /* A stack in the first pocket: one fewer (or one more). */
  struct se_item it;
  int slot = -1;
  for (int i = 0; i < o->pocket_slots(e, 0) && slot < 0; i++)
    if (o->pocket_item(e, 0, i, &it) && it.id)
      slot = i;
  int count = -1;
  if (slot >= 0) {
    count = it.count > 1 ? it.count - 1 : 2;
    CHECK(o->set_item(e, 0, slot, it.id, count, err, sizeof err));
    CHECK(!o->set_item(e, 0, slot, it.id, o->item_max_count(e, 0, it.id) + 1, err, sizeof err));
  }
  for (int p = 0; p < o->pockets(e); p++)
    if (o->pocket_locked(e, p)) {
      CHECK(!o->set_item(e, p, 0, 0, 0, err, sizeof err));
      break;
    }

  /* The game's own pockets (BAG's ADD ANY ITEM): every item it names goes in one pocket or none; one of the third
   * pocket's (the balls in Gen 3) not in the bag yet goes in, and into the first pocket it's refused. */
  int addId = -1, addPocket = o->pockets(e) > 2 ? 2 : 0, addSlot = -1;
  if (o->item_pocket) {
    int sorted = 0;
    for (int id = 1; id <= o->item_max(e); id++) {
      int p = o->item_pocket(e, id);
      CHECK(p >= -1 && p < o->pockets(e));
      if (p < 0)
        continue;
      sorted++;
      bool inBag = false;
      for (int i = 0; i < o->pocket_slots(e, p) && !inBag; i++)
        inBag = o->pocket_item(e, p, i, &it) && it.id == id;
      if (p == addPocket && !inBag && addId < 0)
        addId = id;
    }
    printf("  %d items sorted into pockets%s\n", sorted, sorted ? "" : " (the game's pockets aren't known)");
    CHECK(sorted > 100 || (sorted == 0 && m.noIvs)); /* R.O.W.E.: its item table's pockets aren't mapped */
    for (int i = 0; i < o->pocket_slots(e, addPocket) && addSlot < 0; i++)
      if (o->pocket_item(e, addPocket, i, &it) && !it.id)
        addSlot = i;
    if (addId > 0 && addSlot >= 0) {
      int empty0 = -1;
      for (int i = 0; i < o->pocket_slots(e, 0) && empty0 < 0; i++)
        if (o->pocket_item(e, 0, i, &it) && !it.id)
          empty0 = i;
      if (addPocket != 0 && empty0 >= 0)
        CHECK(!o->set_item(e, 0, empty0, addId, 1, err, sizeof err));
      CHECK(o->set_item(e, addPocket, addSlot, addId, 3, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
      CHECK(o->pocket_item(e, addPocket, addSlot, &it) && it.id == addId && it.count == 3);
      printf("  added %s x3 to %s\n", o->item_name(e, addId), o->pocket_name(e, addPocket));
    }
  }
  o->heal(e);

  char backup[1100];
  CHECK(se_save(e, backup, sizeof backup, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
  se_close(e);
  FILE *b = fopen(backup, "rb");
  CHECK(b);
  fclose(b);

  e = se_open(save, rom, err, sizeof err);
  CHECK(e);
  o = e->ops;
  CHECK(o->money(e) == money);
  CHECK(o->mon(e, SE_PARTY, 0, &again));
  CHECK(again.level == want.level && again.nature == want.nature && !strcmp(again.nick, "DAISY"));
  CHECK(again.hp == again.maxHp);
  if (want.extras && want.level < 100)
    CHECK(again.friendship == want.friendship && again.ppUps[0] == want.ppUps[0] && again.exp == want.exp);
  if (slot >= 0) {
    CHECK(o->pocket_item(e, 0, slot, &it) && it.count == count);
  }
  if (addId > 0 && addSlot >= 0)
    CHECK(o->pocket_item(e, addPocket, addSlot, &it) && it.id == addId && it.count == 3);
  se_close(e);
  remove(backup);
  if (!getenv("POCKET_SAVE_EDIT_KEEP")) /* kept: a headless boot of the game checks it loads */
    remove(save);
  printf("PASS save editor round trip on %s\n", rom);
}

/* TRADE SAVES on copies of two real games' saves (POCKET_SAVE_TRADE="<romA>|<saveA>|<romB>|<saveB>"): A's first
 * Pokemon in its boxes sent to B's first empty slot, both written, read back, then sent home again. */
static bool first_slot(struct save_edit *e, int want, int *box, int *slot) {
  for (int b = 0; b < e->ops->boxes(e); b++)
    for (int s = 0; s < 30; s++)
      if ((se_trade_ready(e) ? se_trade_slot(e, b, s) : se_slot(e, b, s)) == want) {
        *box = b, *slot = s;
        return true;
      }
  return false;
}
/* MOVE IT on a copy of a GBA save: a box Pokemon into the party and back, party and box swaps, the last one that can
 * battle kept, then written and read back. */
static void move_round(const char *spec, const char *scratch) {
  char rom[1024], save[1100], err[200] = "";
  const char *bar = strchr(spec, '|');
  CHECK(bar);
  snprintf(rom, sizeof rom, "%.*s", (int)(bar - spec), spec);
  snprintf(save, sizeof save, "%s/move-test.sav", scratch);
  copy_file(bar + 1, save);
  struct save_edit *e = se_open(save, rom, err, sizeof err);
  CHECK(e && se_move_ready(e));
  const struct se_ops *o = e->ops;
  int count = se_party_count(e), bb, bs, eb, es;
  CHECK(count >= 1 && (count == 6 || se_slot(e, SE_PARTY, count) == 0) && se_slot(e, SE_PARTY, 0) == 1);
  CHECK(!se_move(e, SE_PARTY, 0, SE_PARTY, 0, err, sizeof err));
  CHECK(first_slot(e, 0, &eb, &es));
  struct se_mon lead, m, back;
  CHECK(o->mon(e, SE_PARTY, 0, &lead));
  if (count == 1) {
    CHECK(!se_move(e, SE_PARTY, 0, eb, es, err, sizeof err) && strstr(err, "last"));
    CHECK(se_party_count(e) == 1 && !e->dirty);
  }
  if (count < 6 && first_slot(e, 1, &bb, &bs)) {
    CHECK(o->mon(e, bb, bs, &m));
    CHECK(se_move(e, bb, bs, SE_PARTY, 5, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
    CHECK(se_party_count(e) == count + 1 && se_slot(e, bb, bs) == 0);
    CHECK(o->mon(e, SE_PARTY, count, &back));
    CHECK(back.species == m.species && back.level == m.level && !strcmp(back.nick, m.nick) &&
          back.hp == back.maxHp && back.maxHp > 0 && !memcmp(back.ivs, m.ivs, sizeof m.ivs));
    printf("move: %s Lv%d into the party, %d HP\n", back.nick, back.level, back.maxHp);
    /* Party order: the new one swaps with the lead. */
    CHECK(se_move(e, SE_PARTY, count, SE_PARTY, 0, err, sizeof err));
    CHECK(o->mon(e, SE_PARTY, 0, &back) && back.species == m.species);
    CHECK(o->mon(e, SE_PARTY, count, &back) && back.species == lead.species && !strcmp(back.nick, lead.nick));
    /* Back to its box slot, the gap closed. */
    CHECK(se_move(e, SE_PARTY, 0, bb, bs, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
    CHECK(se_party_count(e) == count && o->mon(e, bb, bs, &back) && back.species == m.species);
    CHECK(o->mon(e, SE_PARTY, count - 1, &back) && back.species == lead.species);
    /* Box to box: into the empty slot. */
    CHECK(se_move(e, bb, bs, eb, es, err, sizeof err));
    CHECK(se_slot(e, bb, bs) == 0 && o->mon(e, eb, es, &back) && back.species == m.species);
    /* And on to the last box's last slot (CFRU's last box is kept apart from the others). */
    int lb = o->boxes(e) - 1, ls = 29;
    if (se_slot(e, lb, ls) == 0) {
      CHECK(se_move(e, eb, es, lb, ls, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
      eb = lb, es = ls;
    }
    char backup[1100];
    CHECK(se_save(e, backup, sizeof backup, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
    se_close(e);
    remove(backup);
    e = se_open(save, rom, err, sizeof err);
    CHECK(e && se_party_count(e) == count && se_slot(e, bb, bs) == 0);
    CHECK(e->ops->mon(e, eb, es, &back) && back.species == m.species && !strcmp(back.nick, m.nick));
    CHECK(back.origin && back.ot[0]);
    printf("  OT %s %05ld, from %s; now in box %d slot %d\n", back.ot, back.tid,
           se_game_name(back.metGame) ? se_game_name(back.metGame) : "?", eb + 1, es + 1);
  }
  se_close(e);
  if (!getenv("POCKET_SAVE_EDIT_KEEP"))
    remove(save);
  puts("PASS move between the party and the boxes");
}
static void trade_round(const char *spec, const char *scratch) {
  char part[4][1024];
  const char *p = spec;
  for (int i = 0; i < 4; i++) {
    const char *bar = i < 3 ? strchr(p, '|') : p + strlen(p);
    CHECK(bar);
    snprintf(part[i], sizeof part[i], "%.*s", (int)(bar - p), p);
    p = bar + 1;
  }
  char saveA[1100], saveB[1100], err[200] = "";
  snprintf(saveA, sizeof saveA, "%s/trade-test-a.sav", scratch);
  snprintf(saveB, sizeof saveB, "%s/trade-test-b.sav", scratch);
  copy_file(part[1], saveA);
  copy_file(part[3], saveB);
  struct save_edit *a = se_open(saveA, part[0], err, sizeof err), *b = se_open(saveB, part[2], err, sizeof err);
  if (!a || !b)
    fprintf(stderr, "%s\n", err);
  CHECK(a && b && se_trade_ready(a) && se_trade_ready(b));
  CHECK(!se_trade(a, 0, 0, a, 0, 1, true, err, sizeof err));
  int ab, as, bb, bs;
  CHECK(first_slot(a, 1, &ab, &as) && first_slot(b, 0, &bb, &bs));
  char why[200];
  const char *block = se_trade_blocker(a, ab, as, b, why, sizeof why);
  printf("trade: %s box %d slot %d -> %s box %d slot %d%s%s\n", a->ops->title(a), ab + 1, as + 1,
         b->ops->title(b), bb + 1, bs + 1, block ? ": " : "", block ? block : "");
  if (block) {
    CHECK(!se_trade(a, ab, as, b, bb, bs, false, err, sizeof err));
    CHECK(se_trade_slot(a, ab, as) == 1 && se_trade_slot(b, bb, bs) == 0);
  } else {
    struct se_mon sent, got;
    CHECK(a->ops->mon(a, ab, as, &sent));
    CHECK(se_trade(a, ab, as, b, bb, bs, false, err, sizeof err));
    CHECK(se_trade_slot(a, ab, as) == 0 && se_trade_slot(b, bb, bs) == 1);
    CHECK(se_save_both(a, b, err, sizeof err));
    se_close(a);
    se_close(b);
    a = se_open(saveA, part[0], err, sizeof err);
    b = se_open(saveB, part[2], err, sizeof err);
    CHECK(a && b && se_trade_slot(a, ab, as) == 0 && b->ops->mon(b, bb, bs, &got));
    CHECK(got.species == sent.species && got.level == sent.level && !strcmp(got.nick, sent.nick) &&
          !memcmp(got.ivs, sent.ivs, sizeof got.ivs));
    /* Home again. */
    CHECK(se_trade(b, bb, bs, a, ab, as, false, err, sizeof err));
    CHECK(se_save_both(a, b, err, sizeof err));
    printf("PASS trade there and back (%s)\n", got.nick);
  }
  /* A save written behind the trade's back: refused. */
  CHECK(first_slot(a, 1, &ab, &as) && first_slot(b, 0, &bb, &bs));
  if (!se_trade_blocker(a, ab, as, b, why, sizeof why)) {
    CHECK(se_trade(a, ab, as, b, bb, bs, false, err, sizeof err));
    copy_file(part[1], saveA);
    struct save_edit *fresh = se_open(saveA, part[0], err, sizeof err);
    CHECK(fresh);
    fresh->dirty = true;
    se_close(fresh);
    FILE *f = fopen(saveA, "r+b");
    CHECK(f);
    fseek(f, 0x1FFFF, SEEK_SET);
    fputc(0x5A, f);
    fclose(f);
    CHECK(!se_save_both(a, b, err, sizeof err) && strstr(err, "changed"));
    puts("PASS a save changed underneath is left alone");
  }
  se_close(a);
  se_close(b);
  remove(saveA);
  remove(saveB);
}


/* SAVE BACKUPS' check on a made-up Emerald save: slot 0 whole (sectors summed as the game does), then three sectors
 * broken, then nothing like a Gen 3 save. */
static uint16_t test_sum(const unsigned char *p, int size) {
  uint32_t sum = 0;
  for (int i = 0; i + 4 <= size; i += 4)
    sum += (uint32_t)p[i] | (uint32_t)p[i + 1] << 8 | (uint32_t)p[i + 2] << 16 | (uint32_t)p[i + 3] << 24;
  return (uint16_t)((sum >> 16) + sum);
}
static void check_round(void) {
  static unsigned char sav[0x20000];
  memset(sav, 0, sizeof sav);
  struct se_check c;
  CHECK(se_check_gen3(sav, sizeof sav, &c) == SE_CHECK_UNKNOWN && c.hours == -1);
  CHECK(se_check_gen3(sav, 100, NULL) == SE_CHECK_UNKNOWN);
  const int sb2 = 0xF2C, sb1 = 0x3D88, storage = 0x83D0;
  for (int id = 0; id < 14; id++) {
    unsigned char *sec = sav + id * 0x1000;
    int size = id == 0 ? sb2 : id <= 4 ? sb1 - (id - 1) * 0xF80 : storage - (id - 5) * 0xF80;
    if (size > 0xF80)
      size = 0xF80;
    if (id == 0) {
      sec[0x0E] = 14, sec[0x10] = 32; /* play time 14:32 */
    }
    if (id == 1)
      sec[0x234] = 6; /* six in the party */
    sec[0xFF4] = (unsigned char)id;
    uint16_t sum = test_sum(sec, size);
    sec[0xFF6] = (unsigned char)sum, sec[0xFF7] = (unsigned char)(sum >> 8);
    sec[0xFF8] = 0x25, sec[0xFF9] = 0x20, sec[0xFFA] = 0x01, sec[0xFFB] = 0x08;
    sec[0xFFC] = 1;
  }
  CHECK(se_check_gen3(sav, sizeof sav, &c) == SE_CHECK_OK && c.status == SE_CHECK_OK);
  CHECK(c.hours == 14 && c.minutes == 32 && c.party == 6);
  for (int id = 2; id < 5; id++)
    sav[id * 0x1000 + 0x10] ^= 0xFF; /* three sectors' data changed, their sums not */
  CHECK(se_check_gen3(sav, sizeof sav, &c) == SE_CHECK_DAMAGED && c.hours == -1);
  /* Unbound's layout: FireRed's blocks at 0xFF0 bytes a sector, its own signature, more saved past them. */
  memset(sav, 0, sizeof sav);
  for (int id = 0; id < 14; id++) {
    unsigned char *sec = sav + id * 0x1000;
    int size = id == 0 ? 0xF24 : id <= 4 ? 0x3D68 - (id - 1) * 0xFF0 : storage - (id - 5) * 0xFF0;
    if (size > 0xFF0)
      size = 0xFF0;
    if (id == 0)
      sec[0x0E] = 3, sec[0x10] = 7;
    if (id == 1)
      sec[0x34] = 2;
    if (id == 13)
      sec[0x800] = 0x5A; /* past the storage block: not in the sum */
    sec[0xFF4] = (unsigned char)id;
    uint16_t sum = test_sum(sec, size);
    sec[0xFF6] = (unsigned char)sum, sec[0xFF7] = (unsigned char)(sum >> 8);
    sec[0xFF8] = 0x99, sec[0xFF9] = 0x19, sec[0xFFA] = 0x12, sec[0xFFB] = 0x01;
    sec[0xFFC] = 1;
  }
  CHECK(se_check_gen3(sav, sizeof sav, &c) == SE_CHECK_OK && c.hours == 3 && c.minutes == 7 && c.party == 2);
  puts("PASS save check: whole, damaged, unknown, a FireRed hack's own layout");
}

/* BAG POCKETS: each game's own numbering of struct Item.pocket. FireRed / LeafGreen number them Items 1, Key Items 2,
 * Poke Balls 3, TM Case 4, Berry Pouch 5; Ruby, Sapphire and Emerald Items 1, Poke Balls 2, TMs & HMs 3, Berries 4,
 * Key Items 5. Reading FireRed's numbers as Emerald's put Poke Balls under TMs and key items under Poke Balls. */
static void pockets_numbering(void) {
  /* The editor's pockets: ITEMS 0, KEY ITEMS 1, POKe BALLS 2, TMs & HMs 3, BERRIES 4. */
  const int kanto[6] = {-1, 0, 1, 2, 3, 4}, hoenn[6] = {-1, 0, 2, 3, 4, 1};
  for (int b = 0; b < 8; b++) {
    CHECK(se_gen3_pocket_of(true, b) == (b <= 5 ? kanto[b] : -1));
    CHECK(se_gen3_pocket_of(false, b) == (b <= 5 ? hoenn[b] : -1));
  }
  CHECK(se_gen3_pocket_of(true, -1) == -1 && se_gen3_pocket_of(false, -1) == -1);
  puts("PASS bag pockets: FireRed's numbering and Emerald's");
}

/* With a real ROM (pret's decomp builds, 3ds/test/build_decomps.sh): POCKET_TEST_FIRERED / POCKET_TEST_EMERALD. A save
 * with one item in each pocket: every item reads as belonging to the pocket it's in, and a ball can't go in TMs. */
static void pockets_round(const char *romPath, int sb1Size, int sb2Size, int pocketsOff, const int slots[5],
                          const char *label) {
  static unsigned char sav[0x20000];
  memset(sav, 0, sizeof sav);
  FILE *f = fopen(romPath, "rb");
  CHECK(f);
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  unsigned char *rom = malloc((size_t)n);
  CHECK(rom && fread(rom, 1, (size_t)n, f) == (size_t)n);
  fclose(f);
  /* A potion, a key item (the Itemfinder), a ball, TM01 and the first berry: retail's ids in both games. */
  const int ids[5] = {13, 261, 4, 289, 133};
  int off = pocketsOff;
  for (int p = 0; p < 5; p++) {
    unsigned char *sb1 = sav + 0x1000; /* sector ids 1 .. 4 in order: SaveBlock1's first 0xF80 bytes */
    CHECK(off < 0xF80);
    sb1[off] = (unsigned char)ids[p], sb1[off + 1] = (unsigned char)(ids[p] >> 8);
    sb1[off + 2] = 1; /* one of it (the key is 0) */
    off += slots[p] * 4;
  }
  for (int id = 0; id < 14; id++) {
    unsigned char *sec = sav + id * 0x1000;
    int size = id == 0 ? sb2Size : id <= 4 ? sb1Size - (id - 1) * 0xF80 : 0x83D0 - (id - 5) * 0xF80;
    if (size > 0xF80)
      size = 0xF80;
    sec[0xFF4] = (unsigned char)id;
    uint16_t sum = test_sum(sec, size);
    sec[0xFF6] = (unsigned char)sum, sec[0xFF7] = (unsigned char)(sum >> 8);
    sec[0xFF8] = 0x25, sec[0xFF9] = 0x20, sec[0xFFA] = 0x01, sec[0xFFB] = 0x08;
    sec[0xFFC] = 1;
  }
  char err[200] = "";
  struct save_edit *e = se_open_gen3(sav, sizeof sav, rom, (size_t)n, err, sizeof err);
  if (!e)
    fprintf(stderr, "%s: %s\n", label, err);
  CHECK(e);
  const struct se_ops *o = e->ops;
  for (int p = 0; p < 5; p++) {
    struct se_item it;
    CHECK(o->pocket_item(e, p, 0, &it) && it.id == ids[p] && it.count == 1);
    if (o->item_pocket(e, ids[p]) != p)
      fprintf(stderr, "%s: item %d is in %s, read as %d\n", label, ids[p], o->pocket_name(e, p),
              o->item_pocket(e, ids[p]));
    CHECK(o->item_pocket(e, ids[p]) == p);
  }
  CHECK(!o->set_item(e, 3, 1, 4, 5, err, sizeof err) && strstr(err, "doesn't go in"));
  CHECK(o->set_item(e, 2, 1, 1, 5, err, sizeof err)); /* a second kind of ball goes in POKe BALLS */
  se_close(e);
  printf("PASS bag pockets read with %s's own numbering\n", label);
}

/* NEW POKEMON (COPY IT, MAKE AN EGG, MAKE THE OTHER STARTERS) on a save built here for a real ROM (POCKET_TEST_FIRERED /
 * POCKET_TEST_EMERALD): the starter of the game's region in box 1 and the party, at level 10. */
static uint32_t t_rd32(const unsigned char *p) { return (uint32_t)(p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24); }
static void t_wr32(unsigned char *p, uint32_t v) {
  for (int i = 0; i < 4; i++)
    p[i] = (unsigned char)(v >> (8 * i));
}
static const char T_ORDERS[24][5] = {"ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC",
                                     "BCAD", "BCDA", "BDAC", "BDCA", "CABD", "CADB", "CBAD", "CBDA",
                                     "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"};
/* A record's 48 bytes in Growth, Attacks, EVs, Misc order, its checksum and encryption (pokeemerald's). */
static void t_seal(unsigned char rec[80], const unsigned char plain[48]) {
  uint16_t sum = 0;
  for (int i = 0; i < 24; i++)
    sum = (uint16_t)(sum + (plain[2 * i] | plain[2 * i + 1] << 8));
  rec[0x1C] = (unsigned char)sum, rec[0x1D] = (unsigned char)(sum >> 8);
  uint32_t pid = t_rd32(rec), key = pid ^ t_rd32(rec + 4);
  for (int s = 0; s < 4; s++)
    for (int w = 0; w < 3; w++)
      t_wr32(rec + 32 + s * 12 + w * 4, t_rd32(plain + (T_ORDERS[pid % 24][s] - 'A') * 12 + w * 4) ^ key);
}
static void t_open(const unsigned char rec[80], unsigned char plain[48]) {
  uint32_t pid = t_rd32(rec), key = pid ^ t_rd32(rec + 4);
  for (int s = 0; s < 4; s++)
    for (int w = 0; w < 3; w++)
      t_wr32(plain + (T_ORDERS[pid % 24][s] - 'A') * 12 + w * 4, t_rd32(rec + 32 + s * 12 + w * 4) ^ key);
}
/* The box record at BOX / SLOT in a written save: the newer slot's storage (sector ids 5 to 13). */
static void t_built_record(const unsigned char *b, int box, int slot, unsigned char out[80]) {
  static unsigned char storage[9 * 0xF80];
  int base = 0;
  uint32_t best = 0;
  for (int half = 0; half < 2; half++) {
    const unsigned char *sec = b + half * 0xE000;
    if (t_rd32(sec + 0xFF8) == 0x08012025u && t_rd32(sec + 0xFFC) >= best)
      best = t_rd32(sec + 0xFFC), base = half;
  }
  for (int i = 0; i < 14; i++) {
    const unsigned char *sec = b + base * 0xE000 + i * 0x1000;
    int id = sec[0xFF4];
    if (id >= 5 && id <= 13)
      memcpy(storage + (id - 5) * 0xF80, sec, 0xF80);
  }
  memcpy(out, storage + 4 + (box * 30 + slot) * 80, 80);
}
static bool t_same_build(struct save_edit *e, const unsigned char *before, size_t size) {
  uint8_t *now = NULL;
  size_t n = 0;
  char err[200];
  CHECK(e->ops->build(e, &now, &n, err, sizeof err));
  bool same = n == size && !memcmp(now, before, n);
  free(now);
  return same;
}
/* The save SAV from its blocks, one copy of it, each sector summed. */
static void t_sectors(unsigned char *sav, const unsigned char *sb2, int sb2Size, const unsigned char *sb1, int sb1Size,
                      const unsigned char *storage) {
  for (int id = 0; id < 14; id++) {
    unsigned char *sec = sav + id * 0x1000;
    int size = id == 0 ? sb2Size : id <= 4 ? sb1Size - (id - 1) * 0xF80 : 0x83D0 - (id - 5) * 0xF80;
    if (size > 0xF80)
      size = 0xF80;
    memcpy(sec, id == 0 ? sb2 : id <= 4 ? sb1 + (id - 1) * 0xF80 : storage + (id - 5) * 0xF80, (size_t)size);
    sec[0xFF4] = (unsigned char)id;
    uint16_t sum = test_sum(sec, size);
    sec[0xFF6] = (unsigned char)sum, sec[0xFF7] = (unsigned char)(sum >> 8);
    sec[0xFF8] = 0x25, sec[0xFF9] = 0x20, sec[0xFFA] = 0x01, sec[0xFFB] = 0x08;
    sec[0xFFC] = 1;
  }
}
/* CONTEST STATS on a made-up ROM of a game told by its code alone with only what they need (base stats, moves, one line that evolves by beauty) and a
 * made-up save: read where the game keeps them, changed alone, and told apart when something stops the evolution. */
static void contest_round(const char *code, uint32_t evolutions, int sb1Size, int sb2Size, int partyOff) {
  enum { ROM = 0x1000000, FISH = 328, GROWN = 329 };
  unsigned char *rom = calloc(1, ROM);
  CHECK(rom);
  memcpy(rom + 0xA0, "POKEMON TEST", 12), memcpy(rom + 0xAC, code, 4);
  rom[0xB2] = 0x96;
  static const unsigned char bulba[8] = {45, 49, 49, 45, 65, 65, 12, 3}, ivy[8] = {60, 62, 63, 60, 80, 80, 12, 3};
  static const unsigned char pound[5] = {0, 40, 0, 100, 35};
  unsigned char *stats = rom + 0x700000, *evo = rom + (evolutions - 0x08000000u) + FISH * 40;
  memcpy(stats + 28, bulba, 8), memcpy(stats + 56, ivy, 8), memcpy(stats + FISH * 28, bulba, 8);
  memcpy(rom + 0x780000 + 12, pound, 5), memcpy(rom + 0x780000 + 120, pound, 5);
  evo[0] = 15, evo[2] = 170, evo[4] = GROWN & 0xFF, evo[5] = GROWN >> 8;

  static unsigned char sav[0x20000], sb1[0x4000], sb2[0x1000], storage[9 * 0xF80];
  memset(sav, 0, sizeof sav), memset(sb1, 0, sizeof sb1), memset(sb2, 0, sizeof sb2), memset(storage, 0, sizeof storage);
  unsigned char plain[48] = {0}, rec[80] = {0};
  t_wr32(rec, 0x1234567u), t_wr32(rec + 4, 12345u);
  memset(rec + 8, 0xFF, 10), memset(rec + 0x14, 0xFF, 7);
  rec[8] = rec[0x14] = 0xBB; /* A */
  rec[0x12] = 2, rec[0x13] = 2;
  plain[0] = FISH & 0xFF, plain[1] = FISH >> 8;
  t_wr32(plain + 4, 1000);
  plain[12] = 1, plain[20] = 35; /* Pound */
  for (int i = 0; i < 12; i++)
    plain[24 + i] = (unsigned char)(i + 1); /* the six EVs, then cool to sheen */
  t_seal(rec, plain);
  memcpy(storage + 4, rec, 80);
  sb1[partyOff - 4] = 1;
  memcpy(sb1 + partyOff, rec, 80);
  sb1[partyOff + 0x54] = 10, sb1[partyOff + 0x55] = 0xFF, sb1[partyOff + 0x56] = 30, sb1[partyOff + 0x58] = 30;
  t_sectors(sav, sb2, sb2Size, sb1, sb1Size, storage);
  char err[200] = "", hint[120];
  struct save_edit *e = se_open_gen3(sav, sizeof sav, rom, ROM, err, sizeof err); /* takes ROM */
  if (!e)
    fprintf(stderr, "%s: %s\n", code, err);
  CHECK(e);
  const struct se_ops *o = e->ops;
  struct se_mon m, back;
  int need;
  CHECK(o->mon(e, 0, 0, &m) && m.species == FISH && m.contest);
  for (int i = 0; i < SE_CONTEST; i++)
    CHECK(m.contestStats[i] == 7 + i);
  CHECK(ct_beauty(e, FISH, NULL) == 170 && !ct_beauty(e, GROWN, NULL) && !ct_beauty(e, 1, NULL) && !ct_beauty(e, 0, NULL));
  /* FireRed and LeafGreen stop it before the National Dex only where the game is retail: this ROM isn't. */
  CHECK(ct_state(e, &m, &need) == CT_LOW && need == 170);
  ct_hint(CT_LOW, need, hint, sizeof hint);
  CHECK(strstr(hint, "170"));
  back = m, back.held = 195;
  CHECK(ct_state(e, &back, &need) == CT_EVERSTONE);
  back = m, back.level = 100;
  CHECK(ct_state(e, &back, &need) == CT_LEVEL_100);
  back = m, back.species = 1;
  CHECK(ct_state(e, &back, &need) == CT_NONE && !need);
  back = m, back.contestStats[SE_SHEEN] = 256;
  CHECK(!o->set_mon(e, 0, 0, &back, err, sizeof err) && strstr(err, "contest"));
  for (int box = -1; box < 1; box++) { /* SE_PARTY, then box 1 */
    CHECK(o->mon(e, box, 0, &m));
    m.contestStats[SE_BEAUTY] = need = 170;
    CHECK(o->set_mon(e, box, 0, &m, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
    CHECK(o->mon(e, box, 0, &back) && !memcmp(back.contestStats, m.contestStats, sizeof m.contestStats) &&
          !memcmp(back.evs, m.evs, sizeof m.evs) && ct_state(e, &back, &need) == CT_READY);
  }
  /* In the written save: the beauty byte and nothing else of the record. */
  uint8_t *built = NULL;
  size_t size = 0;
  unsigned char now[80], opened[48];
  CHECK(o->build(e, &built, &size, err, sizeof err));
  t_built_record(built, 0, 0, now);
  t_open(now, opened);
  CHECK(opened[31] == 170);
  opened[31] = plain[31];
  CHECK(!memcmp(opened, plain, sizeof plain) && !memcmp(now, rec, 0x1C));
  free(built);
  se_close(e);
  printf("PASS contest stats in a %s save\n", code);
}
static const struct se_learn *t_learns(const struct se_learn *l, int n, int move) {
  for (int i = 0; i < n; i++)
    if (l[i].move == move)
      return &l[i];
  return NULL;
}
/* MOVES in a made-up hack of Ruby with its own TMs and level-up moves: its TM list is read though it isn't retail's, and
 * a grown Pokemon has the egg moves and the machines of the one it evolved from. */
static void hack_moves_round(void) {
  enum { ROM = 0x1000000, FISH = 328, GROWN = 329, EGGS = 0x7A0000 };
  unsigned char *rom = calloc(1, ROM);
  CHECK(rom);
  memcpy(rom + 0xA0, "POKEMON TEST", 12), memcpy(rom + 0xAC, "AXVE", 4);
  rom[0xB2] = 0x96;
  static const unsigned char bulba[8] = {45, 49, 49, 45, 65, 65, 12, 3}, ivy[8] = {60, 62, 63, 60, 80, 80, 12, 3};
  static const unsigned char pound[5] = {0, 40, 0, 100, 35};
  memcpy(rom + 0x700000 + 28, bulba, 8), memcpy(rom + 0x700000 + 56, ivy, 8);
  memcpy(rom + 0x780000 + 12, pound, 5), memcpy(rom + 0x780000 + 120, pound, 5);
  unsigned char *evo = rom + 0x203B68 + FISH * 40;
  evo[0] = 4, evo[2] = 20, evo[4] = GROWN & 0xFF, evo[5] = GROWN >> 8;
  for (int s = 0; s < 412; s++) { /* every species: move 33 at level 1, FISH also 150 at 15, GROWN 56 at 30 */
    unsigned char *list = rom + 0x790000 + s * 8;
    unsigned second = s == FISH ? 15u << 9 | 150 : s == GROWN ? 30u << 9 | 56 : 0xFFFF;
    t_wr32(rom + 0x207BC8 + s * 4, 0x08790000u + (unsigned)s * 8);
    t_wr32(list, (1u << 9 | 33) | second << 16), t_wr32(list + 4, 0xFFFF);
    for (int i = 0; i < 8; i++)
      rom[0x1FD0F0 + s * 8 + i] = (unsigned char)(ST_TMHM_RS[s] >> 8 * i);
  }
  memset(rom + 0x1FD0F0 + FISH * 8, 0, 16);
  rom[0x1FD0F0 + FISH * 8] = 1, rom[0x1FD0F0 + GROWN * 8] = 2; /* TM01 the first's, TM02 the grown one's */
  for (int i = 0; i < 58; i++)
    rom[0x376504 + 2 * i] = (unsigned char)ST_TMHM_MOVES[i], rom[0x376505 + 2 * i] = (unsigned char)(ST_TMHM_MOVES[i] >> 8);
  rom[0x376504] = 85, rom[0x376505] = 0; /* TM01 teaches another move than retail's */
  static const uint16_t eggs[] = {20001, 113, 130, 20004, 187, 20000 + FISH, 109, 114, 0xFFFF};
  for (int i = 0; i < 9; i++)
    rom[EGGS + 2 * i] = (unsigned char)eggs[i], rom[EGGS + 1 + 2 * i] = (unsigned char)(eggs[i] >> 8);
  static const uint32_t used[] = {0x203B68, 0x1FD0F0, 0x376504, EGGS}; /* the tables the game's code names */
  for (int i = 0; i < 4; i++)
    t_wr32(rom + 0x400 + 4 * i, 0x08000000u + used[i]);

  static unsigned char sav[0x20000], sb1[0x4000], sb2[0x1000], storage[9 * 0xF80];
  memset(sav, 0, sizeof sav);
  t_sectors(sav, sb2, 0x890, sb1, 0x3AC0, storage);
  char err[200] = "";
  struct save_edit *e = se_open_gen3(sav, sizeof sav, rom, ROM, err, sizeof err); /* takes ROM */
  CHECK(e || (fprintf(stderr, "%s\n", err), 0));
  static struct se_learn l[512];
  unsigned missing = 0;
  int n = e->ops->learn_list(e, GROWN, 25, l, 512, &missing);
  const struct se_learn *m;
  CHECK(n > 0 && missing == SE_MISS_TUTOR);
  CHECK((m = t_learns(l, n, 85)) && m->how == SE_HOW_TM && m->number == 1);
  CHECK((m = t_learns(l, n, ST_TMHM_MOVES[1])) && m->how == SE_HOW_TM && m->number == 2);
  CHECK((m = t_learns(l, n, 109)) && m->how == SE_HOW_EGG && t_learns(l, n, 114));
  CHECK((m = t_learns(l, n, 150)) && m->how == SE_HOW_LEVEL && m->level == 15);
  CHECK((m = t_learns(l, n, 56)) && m->level == 30 && !t_learns(l, n, 113));
  n = e->ops->learn_list(e, FISH, 25, l, 512, &missing);
  CHECK(t_learns(l, n, 85) && t_learns(l, n, 109) && !t_learns(l, n, ST_TMHM_MOVES[1]) && !t_learns(l, n, 56));
  se_close(e);
  puts("PASS a hack's own TMs, and the egg moves of what a Pokemon evolved from");
}
static void new_pokemon_round(const char *romPath, int sb1Size, int sb2Size, int partyOff, bool kanto,
                              const char *label) {
  FILE *f = fopen(romPath, "rb");
  CHECK(f);
  fseek(f, 0, SEEK_END);
  long romSize = ftell(f);
  fseek(f, 0, SEEK_SET);
  unsigned char *rom = malloc((size_t)romSize);
  CHECK(rom && fread(rom, 1, (size_t)romSize, f) == (size_t)romSize);
  fclose(f);
  static unsigned char sav[0x20000], sb1[0x4000], sb2[0x1000], storage[9 * 0xF80];
  memset(sav, 0, sizeof sav), memset(sb1, 0, sizeof sb1), memset(sb2, 0, sizeof sb2), memset(storage, 0, sizeof storage);
  /* The player: ASH (A, S, H: BB, CD, C2), a boy, ID 12345 / 54321. */
  const unsigned char ash[8] = {0xBB, 0xCD, 0xC2, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  memcpy(sb2, ash, 8);
  uint32_t otId = 12345u | 54321u << 16;
  t_wr32(sb2 + 0x0A, otId);
  /* The region's grass starter, level 10 (Medium Slow: 560 EXP), Tackle and Growl, IVs 20 to 25. */
  int starter = kanto ? 1 : 277;
  unsigned char plain[48], rec[80];
  memset(plain, 0, sizeof plain), memset(rec, 0, sizeof rec);
  t_wr32(rec, 0x1234567u);
  t_wr32(rec + 4, otId);
  const unsigned char nick[10] = {0xBC, 0xCF, 0xC6, 0xBC, 0xBB, 0xCD, 0xBB, 0xCF, 0xCC, 0xFF}; /* BULBASAUR */
  const unsigned char tree[10] = {0xCE, 0xCC, 0xBF, 0xBF, 0xBD, 0xC9, 0xBF, 0xFF, 0xFF, 0xFF}; /* TREECKO */
  memcpy(rec + 8, kanto ? nick : tree, 10);
  rec[0x12] = 2;    /* English */
  rec[0x13] = 2;    /* hasSpecies */
  memcpy(rec + 0x14, ash, 7);
  plain[0] = (unsigned char)starter, plain[1] = (unsigned char)(starter >> 8);
  t_wr32(plain + 4, 560);
  plain[9] = 70;
  plain[12] = 33, plain[14] = 45; /* Tackle, Growl */
  plain[20] = 35, plain[21] = 40;
  plain[38] = 5, plain[39] = 4 << 3; /* met at 5, a Poke Ball */
  t_wr32(plain + 40, 20u | 21u << 5 | 22u << 10 | 23u << 15 | 24u << 20 | 25u << 25);
  t_seal(rec, plain);
  memcpy(storage + 4, rec, 80);
  sb1[partyOff - 4] = 1;
  memcpy(sb1 + partyOff, rec, 80);
  sb1[partyOff + 0x54] = 10, sb1[partyOff + 0x55] = 0xFF, sb1[partyOff + 0x56] = 30, sb1[partyOff + 0x58] = 30;
  t_sectors(sav, sb2, sb2Size, sb1, sb1Size, storage);
  char err[200] = "";
  struct save_edit *e = se_open_gen3(sav, sizeof sav, rom, (size_t)romSize, err, sizeof err);
  if (!e)
    fprintf(stderr, "%s: %s\n", label, err);
  CHECK(e && se_move_ready(e) && se_tables_ready(e));
  const struct se_ops *o = e->ops;
  struct se_mon src, m;
  CHECK(o->mon(e, 0, 0, &src) && src.species == starter && src.level == 10);
  uint8_t *before = NULL;
  size_t size = 0;

  /* COPY IT: a box copy has its own personality, the same nature, shininess and everything else. */
  CHECK(se_copy(e, 0, 0, 0, 1, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
  CHECK(o->mon(e, 0, 1, &m) && m.species == src.species && m.nature == src.nature && m.shiny == src.shiny &&
        m.exp == src.exp && !memcmp(m.ivs, src.ivs, sizeof m.ivs) && !memcmp(m.moves, src.moves, sizeof m.moves) &&
        !strcmp(m.nick, src.nick));
  uint8_t *built = NULL;
  CHECK(o->build(e, &built, &size, err, sizeof err));
  unsigned char a[80], b[80];
  t_built_record(built, 0, 0, a);
  t_built_record(built, 0, 1, b);
  CHECK(t_rd32(a) == 0x1234567u && t_rd32(b) != t_rd32(a) && t_rd32(b) % 25 == t_rd32(a) % 25 &&
        (t_rd32(b) & 0xFF) >= 31 /* still male: the starters' 1-in-8 female line is 31 */);
  free(built);
  /* Into the party: it goes last, with its stats and full HP. */
  CHECK(se_copy(e, 0, 0, SE_PARTY, 5, err, sizeof err));
  CHECK(se_party_count(e) == 2 && o->mon(e, SE_PARTY, 1, &m) && m.species == starter && m.level == 10 &&
        m.hp == m.maxHp && m.maxHp > 0);
  printf("  %s: COPY IT into box 1 and the party, a personality of its own\n", label);

  /* MAKE AN EGG: the starter's own, near perfect, with an egg move first. */
  int species[420], count = se_egg_species(e, species, 420);
  bool hasStarter = false, hasDratini = false, hasMew = false, hasPichu = false, hasIvysaur = false;
  for (int i = 0; i < count; i++) {
    hasStarter |= species[i] == starter;
    hasDratini |= species[i] == 147;
    hasMew |= species[i] == 151;
    hasPichu |= species[i] == 172;
    hasIvysaur |= species[i] == 2;
  }
  CHECK(count > 50 && hasStarter && !hasMew && !hasIvysaur && (!kanto || !hasPichu) /* not in Kanto's 151 */);
  CHECK(hasDratini == kanto); /* Dratini isn't in Hoenn's dex */
  uint16_t offered[256];
  int eggCount = 0, offeredN = se_egg_moves(e, starter, offered, 256, &eggCount);
  CHECK(eggCount >= 2 && offeredN > eggCount);
  struct se_egg egg;
  memset(&egg, 0, sizeof egg);
  egg.species = starter;
  egg.nature = 3; /* ADAMANT */
  for (int i = 0; i < 6; i++)
    egg.ivs[i] = 31;
  egg.ivs[4] = 30;
  CHECK(se_egg_default_moves(e, starter, egg.moves) >= 1);
  egg.moves[2] = offered[0]; /* after its two level 1 moves */
  CHECK(o->build(e, &before, &size, err, sizeof err));
  /* Refused, nothing changed: a filled slot, a move it can't have, a Pokemon that doesn't hatch. */
  CHECK(!se_make_egg(e, 0, 0, &egg, err, sizeof err) && strstr(err, "empty"));
  struct se_egg bad = egg;
  bad.moves[2] = 94; /* Psychic */
  CHECK(!se_make_egg(e, 0, 2, &bad, err, sizeof err));
  bad = egg;
  bad.species = 151;
  CHECK(!se_make_egg(e, 0, 2, &bad, err, sizeof err));
  CHECK(!se_copy(e, 0, 5, 0, 6, err, sizeof err)); /* nothing there */
  CHECK(t_same_build(e, before, size));
  CHECK(se_make_egg(e, 0, 2, &egg, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
  CHECK(o->mon(e, 0, 2, &m) && m.egg && m.species == starter && m.friendship == 0 && m.metLevel == 0 &&
        m.level == 5 && m.nature == 3 && !m.shiny && !memcmp(m.moves, egg.moves, sizeof m.moves) &&
        !memcmp(m.ivs, egg.ivs, sizeof m.ivs) && m.tid == 12345);
  struct lg_issue v[LG_MAX];
  CHECK(lg_check(e, &m, v, LG_MAX) == 0);
  CHECK(!se_copy(e, 0, 2, 0, 3, err, sizeof err) && strstr(err, "egg"));
  free(before);
  CHECK(o->build(e, &built, &size, err, sizeof err));
  t_built_record(built, 0, 2, a);
  t_open(a, plain);
  CHECK(a[0x13] == 6 && (t_rd32(plain + 40) >> 30 & 1) && a[0x12] == 1 && a[8] == 0x60 && a[9] == 0x6F &&
        a[10] == 0x8B && a[11] == 0xFF && plain[9] == 0 && (plain[38] & 0x7F) == 0 && (plain[39] >> 3 & 0xF) == 4 &&
        plain[20] > 0 && !memcmp(a + 0x14, ash, 7));
  free(built);
  /* One into the party too: an egg there hatches. */
  CHECK(se_make_egg(e, SE_PARTY, 0, &egg, err, sizeof err) && se_party_count(e) == 3);
  CHECK(o->mon(e, SE_PARTY, 2, &m) && m.egg && m.friendship == 0 && m.level == 5);
  printf("  %s: MAKE AN EGG: %d species, %d egg moves for the starter, hatches next cycle\n", label, count, eggCount);

  /* MAKE THE OTHER STARTERS: the party's next two slots, their own names and moves, the same EXP and IVs. */
  int others[2], natures[2] = {13 /* JOLLY */, 15 /* MODEST */}, toBox[2], toSlot[2];
  CHECK(se_starter_others(e, starter, others) == 2 && others[0] == starter + 3 && others[1] == starter + 6);
  /* IN-GAME natures' mixed attacker: the third Hoenn starter's last form (its line: strong moves of both kinds) is
   * one; the fish that only splashes and tackles isn't. */
  CHECK(se_mixed_moves(e, 282) && !se_mixed_moves(e, 129));
  /* The suggestions' last forms: the starter's third, each of a branching line's, a Pokemon's own when it doesn't
   * evolve. */
  int finals[8];
  CHECK(se_final_evolutions(e, starter, finals, 8) == 1 && finals[0] == starter + 2);
  CHECK(se_final_evolutions(e, 133, finals, 8) == 5 && se_final_evolutions(e, 290, finals, 8) == 2);
  CHECK(se_final_evolutions(e, 128, finals, 8) == 1 && finals[0] == 128);
  CHECK(se_same_line(e, starter, starter + 2) && !se_same_line(e, starter, starter + 3));
  CHECK(se_starter_others(e, 147, others) == 0 && se_starter_others(e, starter + 4, others) == 2 &&
        others[0] == starter + 1 && others[1] == starter + 7);
  CHECK(se_make_starters(e, 0, 0, natures, toBox, toSlot, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
  CHECK(toBox[0] == SE_PARTY && toSlot[0] == 3 && toBox[1] == SE_PARTY && toSlot[1] == 4);
  for (int i = 0; i < 2; i++) {
    CHECK(o->mon(e, SE_PARTY, 3 + i, &m));
    CHECK(m.species == starter + 3 * (i + 1) && m.exp == src.exp && m.level == src.level && m.nature == natures[i] &&
          !memcmp(m.ivs, src.ivs, sizeof m.ivs) && !strcmp(m.nick, o->species_name(e, m.species)) && m.moves[0] &&
          m.hp == m.maxHp && !m.held);
    CHECK(lg_check(e, &m, v, LG_MAX) == 0);
    char first[32];
    snprintf(first, sizeof first, "%s", o->move_name(e, m.moves[0])); /* the names share one buffer */
    printf("  %s: %s Lv%d, %s, %s / %s\n", label, m.nick, m.level, se_nature_name(m.nature), first,
           m.moves[1] ? o->move_name(e, m.moves[1]) : "-");
  }
  /* Again: one party slot left, then box 1's first empty one. */
  CHECK(se_make_starters(e, 0, 0, natures, toBox, toSlot, err, sizeof err));
  CHECK(toBox[0] == SE_PARTY && toSlot[0] == 5 && toBox[1] == 0 && toSlot[1] == 3);
  /* Every slot but one full: refused, the save as it was. */
  for (int bx = 0; bx < o->boxes(e); bx++)
    for (int s = 0; s < 30; s++)
      if (se_slot(e, bx, s) == 0 && !(bx == 13 && s == 29))
        CHECK(se_copy(e, 0, 0, bx, s, err, sizeof err) || (fprintf(stderr, "%s\n", err), 0));
  CHECK(!se_copy(e, 0, 0, SE_PARTY, 5, err, sizeof err) && strstr(err, "full"));
  CHECK(o->build(e, &before, &size, err, sizeof err));
  CHECK(!se_make_starters(e, 0, 0, natures, toBox, toSlot, err, sizeof err) && strstr(err, "room"));
  CHECK(t_same_build(e, before, size));
  free(before);
  se_close(e); /* the ROM's bytes with it */
  printf("PASS new Pokemon (copy, egg, the other starters) in %s\n", label);
}

int main(void) {
#ifdef POCKET_SAVE_EDIT_DS
  se_gen4_opener = se_open_gen4;
#endif
  const char *scratch = getenv("TEMP") ? getenv("TEMP") : "/tmp";
  char rom[1100], save[1100], err[200];
  snprintf(rom, sizeof rom, "%s/not-a-game.gba", scratch);
  snprintf(save, sizeof save, "%s/not-a-game.sav", scratch);
  static unsigned char zeros[0x20000];
  write_bytes(rom, zeros, 0x10000);
  write_bytes(save, zeros, sizeof zeros);
  CHECK(!se_open(save, rom, err, sizeof err) && *err);
  char missing[1200];
  snprintf(missing, sizeof missing, "%s/no-such-save.sav", scratch);
  err[0] = 0;
  CHECK(!se_open(missing, rom, err, sizeof err) && strstr(err, "save"));
  snprintf(rom, sizeof rom, "%s/not-a-game.nds", scratch);
  write_bytes(rom, zeros, 0x10000);
  err[0] = 0;
  CHECK(!se_open(save, rom, err, sizeof err) && *err);
  remove(rom);
  remove(save);
  puts("PASS save editor refuses what it doesn't know");
  CHECK(!strcmp(se_ball_name(1), "MASTER BALL") && !strcmp(se_ball_name(12), "PREMIER BALL"));
  CHECK(!strcmp(se_ball_name(16), "CHERISH BALL") && !strcmp(se_ball_name(25), "DREAM BALL"));
  CHECK(!strcmp(se_ball_name(0), "?") && !strcmp(se_ball_name(26), "?") && se_balls(NULL, NULL, 0) == 0);
  puts("PASS the balls' names by the games' numbers");
  check_round();
  pockets_numbering();
  hack_moves_round();
  contest_round("AXVE", 0x08203B68, 0x3AC0, 0x890, 0x238);
  contest_round("BPGE", 0x08259734, 0x3D68, 0xF24, 0x38);
  {
    const int frlg[5] = {42, 30, 13, 58, 43}, em[5] = {30, 30, 16, 64, 46};
    const char *fr = getenv("POCKET_TEST_FIRERED"), *emerald = getenv("POCKET_TEST_EMERALD");
    if (fr && *fr)
      pockets_round(fr, 0x3D68, 0xF24, 0x310, frlg, "FIRERED");
    if (emerald && *emerald)
      pockets_round(emerald, 0x3D88, 0xF2C, 0x560, em, "EMERALD");
    if (fr && *fr)
      new_pokemon_round(fr, 0x3D68, 0xF24, 0x38, true, "FIRERED");
    if (emerald && *emerald)
      new_pokemon_round(emerald, 0x3D88, 0xF2C, 0x238, false, "EMERALD");
  }

  /* An edit sets the game's resume states aside (renamed, kept); other games' and the slot states stay. */
  char states[1100], path[1300];
  snprintf(states, sizeof states, "%s/edit-test-states", scratch);
  pocket_mkdir(states);
  const char *files[] = {"My Game.gba.resume.ss", "My Game.nds.melonds.resume.ss", "My Game.gba.ss",
                         "Other.gba.resume.ss"};
  for (int i = 0; i < 4; i++) {
    snprintf(path, sizeof path, "%s/%s", states, files[i]);
    write_bytes(path, "state", 5);
  }
  CHECK(se_set_resume_aside(states, "My Game.gba", 0) == 1);
  CHECK(se_set_resume_aside(states, "My Game.nds", 0) == 1);
  CHECK(se_set_resume_aside(states, "My Game.gba", 0) == 0);
  snprintf(path, sizeof path, "%s/My Game.gba.resume.ss", states);
  CHECK(!pocket_exists(path));
  snprintf(path, sizeof path, "%s/My Game.nds.melonds.resume.ss", states);
  CHECK(!pocket_exists(path));
  snprintf(path, sizeof path, "%s/My Game.gba.ss", states);
  CHECK(pocket_exists(path));
  snprintf(path, sizeof path, "%s/Other.gba.resume.ss", states);
  CHECK(pocket_exists(path));
  int kept = 0;
  for (int i = 0; i < 2; i++) {
    char aside[1400];
    struct tm tm;
    time_t zero = 0;
    pocket_localtime(&zero, &tm);
    char stamp[32];
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tm);
    snprintf(aside, sizeof aside, "%s/%s.before-edit-%s", states, files[i], stamp);
    kept += pocket_exists(aside);
    remove(aside);
  }
  CHECK(kept == 2);
  for (int i = 2; i < 4; i++) {
    snprintf(path, sizeof path, "%s/%s", states, files[i]);
    remove(path);
  }
  pocket_rmdir(states);
  CHECK(se_set_resume_aside(states, "My Game.gba", 0) == 0);
  puts("PASS an edit sets the game's resume state aside");
  const char *gba = getenv("POCKET_SAVE_EDIT_GBA"), *nds = getenv("POCKET_SAVE_EDIT_NDS");
  if (gba && *gba) {
    round_trip(gba, scratch);
    move_round(gba, scratch);
  }
  if (nds && *nds)
    round_trip(nds, scratch);
  const char *trade = getenv("POCKET_SAVE_TRADE");
  if (trade && *trade)
    trade_round(trade, scratch);
  return 0;
}

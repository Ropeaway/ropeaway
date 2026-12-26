/* SAVE EDITOR: a game's battery save read and changed with the game closed (the library's game options), the way the
 * Android app's PC BOXES / SAVE EDITOR does it (companion/data/save/). Gen 3 saves (Ruby, Sapphire, Emerald, FireRed,
 * LeafGreen and the hacks that keep their save layout) here, HeartGold / SoulSilver in dsperate/save_edit_ds.cpp,
 * X / Y and Omega Ruby / Alpha Sapphire in n3ds/save_edit_3ds.cpp.
 *
 * Every change is checked against the game's own tables (species, moves, items, pockets) and refused otherwise; a
 * write always backs the file up beside it first, writes the way the game saves (checksums, the other Gen 3 slot) and
 * reads the result back before it's kept. Nothing is written until se_save. */
#ifndef POCKET_SAVE_EDIT_H
#define POCKET_SAVE_EDIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SE_PARTY (-1)    /* se_mon's box for the party */
#define SE_POCKETS_MAX 10

/* se_mon.contestStats, in every generation's order. */
enum { SE_COOL, SE_BEAUTY, SE_CUTE, SE_SMART, SE_TOUGH, SE_SHEEN, SE_CONTEST };

struct se_item {
  int id, count;
};

struct se_mon {
  int species, level, nature, held;
  int ability; /* 0 = the species' first ability, 1 = its second */
  int moves[4];
  int ivs[6], evs[6]; /* HP, Attack, Defense, Speed, Sp. Atk, Sp. Def */
  bool shiny, egg;
  char nick[32];      /* UTF-8, as the game prints it */
  int hp, maxHp;      /* the party's (0 in a box) */
  /* Read and changed where EXTRAS is set (Gen 3): friendship (0 to 255), each move's PP Ups (0 to 3) and the EXP
   * within the level (a level change starts it at the level's least). */
  bool extras;
  int friendship;
  int ppUps[4];
  long exp;
  /* Where it came from (Gen 3, ORIGIN set): its original trainer's name and ID, the game it was caught or hatched in
   * (se_game_name) and its level then (0 = hatched from an egg). */
  bool origin;
  char ot[16];
  long tid;
  int metGame, metLevel;
  bool noIvs; /* the game keeps no IVs (R.O.W.E.): they read 0 and stay 0 */
  /* The ball it was caught in, by the games' own numbering (1 MASTER BALL to 12 PREMIER BALL in every generation, then
   * Gen 4's and 5's: se_ball_name), 0 when the game's isn't read. set_mon changes it to one of se_balls'. */
  int ball;
  /* Read and changed where CONTEST is set (not in a hack whose records keep none): the contest stats and sheen, 0 to
   * 255 each. */
  bool contest;
  int contestStats[SE_CONTEST];
};

/* A move a Pokemon can learn, and how: by level up (LEVEL the level, 0 on evolving), from TM / HM NUMBER, from a move
 * tutor, as an egg move, or by Sketch. */
enum { SE_HOW_LEVEL, SE_HOW_TM, SE_HOW_HM, SE_HOW_TUTOR, SE_HOW_EGG, SE_HOW_SKETCH };
struct se_learn {
  uint16_t move;
  uint8_t how, level, number;
};
/* What a game's lists couldn't tell (learn_list's MISSING): its TMs, tutors, egg moves, what the Pokemon evolved from,
 * or that the species has forms with moves of their own. 0 = the list is whole. */
enum { SE_MISS_TM = 1, SE_MISS_TUTOR = 2, SE_MISS_EGG = 4, SE_MISS_EARLIER = 8, SE_MISS_FORMS = 16 };

struct save_edit;

/* One game's way of reading and changing its save (save_edit.c's Gen 3, save_edit_ds.cpp's Gen 4). */
struct se_ops {
  const char *(*title)(struct save_edit *);
  long (*money)(struct save_edit *);
  long (*money_max)(struct save_edit *);
  bool (*set_money)(struct save_edit *, long, char *, size_t);
  long (*coins)(struct save_edit *); /* -1 = the game keeps none */
  bool (*set_coins)(struct save_edit *, long, char *, size_t);
  int (*pockets)(struct save_edit *);
  const char *(*pocket_name)(struct save_edit *, int);
  int (*pocket_slots)(struct save_edit *, int);
  bool (*pocket_item)(struct save_edit *, int, int, struct se_item *);
  /* Why the pocket's items can't be changed, NULL when they can. */
  const char *(*pocket_locked)(struct save_edit *, int);
  bool (*set_item)(struct save_edit *, int pocket, int slot, int id, int count, char *, size_t);
  int (*item_max_count)(struct save_edit *, int pocket, int id);
  int (*boxes)(struct save_edit *);
  int (*box_slots)(struct save_edit *);
  bool (*mon)(struct save_edit *, int box, int slot, struct se_mon *);
  bool (*set_mon)(struct save_edit *, int box, int slot, const struct se_mon *, char *, size_t);
  int (*heal)(struct save_edit *);
  const char *(*species_name)(struct save_edit *, int); /* NULL = not a species this game has */
  int (*species_max)(struct save_edit *);
  const char *(*move_name)(struct save_edit *, int);
  int (*move_max)(struct save_edit *);
  const char *(*item_name)(struct save_edit *, int);
  int (*item_max)(struct save_edit *);
  /* The species' two abilities' names (NULL second = it has one). */
  bool (*abilities)(struct save_edit *, int species, const char **first, const char **second);
  /* The changed save's bytes (whole file), or false with why. */
  bool (*build)(struct save_edit *, uint8_t **out, size_t *size, char *, size_t);
  /* The file's bytes read back: the same save as built? */
  bool (*verify)(struct save_edit *, const uint8_t *bytes, size_t size, char *, size_t);
  void (*free)(struct save_edit *);
  /* The pocket (0 .. pockets - 1) the item goes in, from the game's own item table; -1 when it isn't known or never
   * goes in the bag. NULL: the game can't tell (the pocket's ADD AN ITEM then searches every item). */
  int (*item_pocket)(struct save_edit *, int id);
  /* The moves SPECIES may know at LEVEL (by level, TM / HM, the move tutors, and what it evolved from): how many, or -1
   * when the game's lists aren't known. COMPLETE: the game is retail, so set_mon refuses a new move outside them (egg
   * moves aren't listed: a Pokemon keeps the ones it knows). NULL = not offered. */
  int (*learnable)(struct save_edit *, int species, int level, uint16_t *out, int cap, bool *complete);
  /* SPECIES' base stats, in se_mon's order (HP, Attack, Defense, Speed, Sp. Atk, Sp. Def): false when the game's table
   * isn't known. NULL = not offered. */
  bool (*base_stats)(struct save_edit *, int species, int out[6]);
  /* The balls a Pokemon in this game can be in (se_mon.ball's numbers), the order to offer them in: how many. NULL =
   * the ball isn't changed here (a hack that keeps it its own way). */
  int (*balls)(struct save_edit *, int *out, int cap);
  /* Every move SPECIES can learn, each once: first those it can have by LEVEL (what it evolved from counts), then the
   * ones it learns at a later level (how LEVEL, level over LEVEL). How many, or -1 when the game's level-up moves
   * aren't known; MISSING takes the SE_MISS_* the lists couldn't tell. NULL = not offered. */
  int (*learn_list)(struct save_edit *, int species, int level, struct se_learn *out, int cap, unsigned *missing);
  /* A move's type's name, its power (0 = no set damage) and its PP (-1 = not known). NULL = not offered. */
  bool (*move_info)(struct save_edit *, int move, const char **type, int *power, int *pp);
  /* The BEAUTY that makes SPECIES evolve at a level up, from the game's own evolution table (0 = it doesn't, or the
   * table isn't known). NATIONAL: the game stops that evolution until the National Dex, which this save hasn't got.
   * NULL = not known. contest.h's ct_beauty asks it. */
  int (*evo_beauty)(struct save_edit *, int species, bool *national);
  bool gen3; /* GBA items' numbers (contest.h's Everstone) */
};

struct save_edit {
  const struct se_ops *ops;
  void *impl;
  char path[1024];
  bool dirty;
};

/* Opens SAVE for the game in ROM (its header and tables decide the layout): NULL with why in ERR when the editor
 * can't change it safely. */
struct save_edit *se_open(const char *save, const char *rom, char *err, size_t errSize);
void se_close(struct save_edit *e);
/* Backs SAVE up beside it (<save>.before-edit-<date>.sav), writes the changes through a temporary file and a rename,
 * reads them back. The backup's path in BACKUP. */
bool se_save(struct save_edit *e, char *backup, size_t backupSize, char *err, size_t errSize);
/* After an edit: a resume state left from before it (statesDir/<romFile>*.resume.ss, GBA's and DS's alike) would put
 * the old save back with CONTINUE, so each is renamed to <state>.before-edit-<stamp> (kept, never deleted) and the
 * next start boots from the edited save. Returns how many were set aside, -1 if one couldn't be. */
int se_set_resume_aside(const char *statesDir, const char *romFile, time_t now);

/* Gen 3 from bytes (tests, and se_open's GBA path). ROM is kept by the editor (not copied). */
struct save_edit *se_open_gen3(const uint8_t *save, size_t saveSize, const uint8_t *rom, size_t romSize, char *err,
                               size_t errSize);
/* Gen 3's struct Item.pocket (1 .. 5) as the editor's pocket (0 ITEMS, 1 KEY ITEMS, 2 POKe BALLS, 3 TMs & HMs,
 * 4 BERRIES), -1 for none. KANTO: FireRed / LeafGreen's numbering (Items, Key Items, Poke Balls, TM Case, Berry
 * Pouch), else Ruby / Sapphire / Emerald's (Items, Poke Balls, TMs & HMs, Berries, Key Items). */
int se_gen3_pocket_of(bool kanto, int gamePocket);
/* HeartGold / SoulSilver (dsperate/save_edit_ds.cpp's se_open_gen4): the DS build sets it at start, NULL without one. */
extern struct save_edit *(*se_gen4_opener)(const uint8_t *save, size_t saveSize, const uint8_t *rom, size_t romSize,
                                           char *err, size_t errSize);
struct save_edit *se_open_gen4(const uint8_t *save, size_t saveSize, const uint8_t *rom, size_t romSize, char *err,
                               size_t errSize);

/* X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon and Ultra Sun / Ultra Moon (n3ds/save_edit_3ds.cpp's se_open_gen6): SAVE
 * is the cart's "main" file, CART
 * the .3ds / .cci it belongs to (its tables are read from the file). The 3DS build sets it at start, NULL without one. */
extern struct save_edit *(*se_n3ds_opener)(const uint8_t *save, size_t saveSize, const char *cart, char *err,
                                           size_t errSize);
struct save_edit *se_open_gen6(const uint8_t *save, size_t saveSize, const char *cart, char *err, size_t errSize);
/* The same with the cart's tables already read (tests): NAMES an n3ds::Gen6Tables, TABLES an n3ds::Gen6SaveTables. */
struct save_edit *se_open_gen6_tables(const uint8_t *save, size_t saveSize, uint64_t titleId, const void *names,
                                      const void *tables, char *err, size_t errSize);

const char *se_nature_name(int nature);
/* A ball's name by se_mon.ball's number ("POKé BALL"), "?" when it isn't one. */
const char *se_ball_name(int ball);
/* E's balls (its ops' balls), 0 when its ball isn't changed. */
int se_balls(struct save_edit *e, int *out, int cap);
/* SPECIES' National Dex number in E's game, 0 when not known (a hack's own species past the GBA games' 411). */
int se_national(struct save_edit *e, int species);
/* The game's generation: 3 for the GBA games, 4 for Platinum and HeartGold / SoulSilver, 5 for Black / White and
 * Black 2 / White 2, 6 for X / Y and Omega Ruby / Alpha Sapphire (PRESETS lists that generation's sets). */
int se_generation(struct save_edit *e);
/* Black / White and Black 2 / White 2's ops (set by dsperate/save_edit_ds.cpp when it opens one), and X / Y and Omega
 * Ruby / Alpha Sapphire's and Sun / Moon and Ultra Sun / Ultra Moon's (n3ds/save_edit_3ds.cpp), for se_generation (6
 * and 7 for those). */
extern const struct se_ops *se_gen5_ops, *se_gen6_ops, *se_gen7_ops;

/* TRADE SAVES (Gen 3 saves only), PC box to PC box with the games' own rules; nothing is written until se_save_both.
 * se_trade_ready: a save the trade works with (the retail games' and the hacks that keep their Pokemon as they do;
 * not the hacks EDIT SAVE knows by their ROM: Gaia, Odyssey, Unbound, Radical Red, Wishes, Petalburg,
 * Heart and Soul, R.O.W.E.).
 * se_trade_slot: 1 a Pokemon, 0 empty, -1 unreadable (a Bad Egg). */
bool se_trade_ready(struct save_edit *e);
int se_trade_slot(struct save_edit *e, int box, int slot);
/* Why FireRed / LeafGreen and Ruby / Sapphire / Emerald can't link yet, or NULL (BUF holds the text). */
const char *se_trade_link_blocker(struct save_edit *a, struct save_edit *b, char *buf, size_t n);
/* Why the Pokemon at FROM's BOX / SLOT can't go to TO, or NULL. */
const char *se_trade_blocker(struct save_edit *from, int box, int slot, struct save_edit *to, char *buf, size_t n);
/* The species it becomes on arriving in TO (a trade evolution), or 0. */
int se_trade_evolution(struct save_edit *from, int box, int slot, struct save_edit *to);
/* The trade: A's slot and B's swap (one may be empty: a Pokemon sent over), each evolving on arrival when EVOLVE.
 * Refused, with nothing changed, when the games wouldn't. */
bool se_trade(struct save_edit *a, int boxA, int slotA, struct save_edit *b, int boxB, int slotB, bool evolve,
              char *err, size_t n);
/* MOVE (every Gen 3 save the editor opens, se_move_ready): what's in a slot, the party's too (SE_PARTY): 1 a Pokemon or an egg, 0 empty,
 * -1 a Bad Egg or unreadable. */
bool se_move_ready(struct save_edit *e);
int se_slot(struct save_edit *e, int box, int slot);
int se_party_count(struct save_edit *e);
/* Moves the Pokemon at FROM to TO the way the game's PC does: two Pokemon swap; one into the party goes last, with its
 * stats worked out and full HP; one out of the party closes the gap. Refused, with nothing changed, when the party
 * would have no Pokemon left that can battle, the party is full, it holds mail or a slot holds a Bad Egg. */
bool se_move(struct save_edit *e, int fromBox, int fromSlot, int toBox, int toSlot, char *err, size_t n);
/* NEW POKEMON (Gen 3 saves). COPY IT (se_move_ready): the Pokemon at FROM into an empty slot TO (the party's goes
 * last; refused when the party is full), with a new personality that keeps its nature, shininess, gender and Unown
 * letter. Not an egg, a Bad Egg or one holding mail. */
bool se_copy(struct save_edit *e, int fromBox, int fromSlot, int toBox, int toSlot, char *err, size_t n);
/* MAKE AN EGG and MAKE THE OTHER STARTERS need the retail game's own tables (learnsets, egg moves, base stats). */
bool se_tables_ready(struct save_edit *e);
/* The species an egg can be: a line's first form that one of the line lays eggs for, in the game's Pokedex now (the
 * regional one until the national one is on), by National Dex number. */
int se_egg_species(struct save_edit *e, int *out, int cap);
/* SPECIES' line's last forms (all of a branching line's, by National Dex number), SPECIES alone when it doesn't
 * evolve or the game's evolution table isn't known (a hack); how many. se_line_finals is the retail table's answer. */
int se_final_evolutions(struct save_edit *e, int species, int *out, int cap);
int se_line_finals(int species, int *out, int cap);
/* SPECIES' line's last form (the first branch), SPECIES when it doesn't evolve. */
int se_final_evolution(struct save_edit *e, int species);
/* Whether A and B are in one evolution line (only A == B when the game's table isn't known). */
bool se_same_line(struct save_edit *e, int a, int b);
bool se_line_same(int a, int b);
/* Whether SPECIES (its line's level-up moves to 100, TMs, HMs and tutors) learns two physical and two special damaging
 * moves of 60+ power (Gen 3: by type). False when the game's moves aren't known (a hack). */
bool se_mixed_moves(struct save_edit *e, int species);
/* The moves offered for SPECIES' egg: its egg moves first (EGGCOUNT of them), then its level-up moves. */
int se_egg_moves(struct save_edit *e, int species, uint16_t *out, int cap, int *eggCount);
/* What it hatches knowing without a parent's: its level-up moves to level 5, as the game gives them. */
int se_egg_default_moves(struct save_edit *e, int species, int out[4]);
struct se_egg {
  int species, nature, ivs[6], moves[4];
  bool shiny;
};
/* The egg the game's day care would make (level 5, the player's, a Poke Ball, met at level 0), into an empty slot
 * (the party's goes last), its egg cycles at 0 so it hatches within 256 steps. Its moves are its egg moves, level-up
 * moves and TM / HM moves only. */
bool se_make_egg(struct save_edit *e, int toBox, int toSlot, const struct se_egg *egg, char *err, size_t n);
/* MAKE THE OTHER STARTERS: when SPECIES is in a starter line (Bulbasaur's, Chikorita's, Treecko's generations), the
 * other two of its generation at its stage in OUT, returning 2; else 0. */
int se_starter_others(struct save_edit *e, int species, int out[2]);
/* Those two made from the Pokemon at BOX / SLOT (its EXP, IVs, EVs and OT; their own name, their last four level-up
 * moves at its level and NATURES[i] for se_starter_others' OUT[i]) into the party's empty slots, then the first box
 * slots with room: where each went in TOBOX / TOSLOT. Refused, with nothing changed, without two empty slots. */
bool se_make_starters(struct save_edit *e, int box, int slot, const int natures[2], int toBox[2], int toSlot[2],
                      char *err, size_t n);
/* TRAINER (Gen 3 saves). Play time (hours up to 999); the eight badges as bits, -1 when not known (a hack); the
 * Pokedex's caught or seen count (-1 not known), whether the national one is on, and FILL: every regional species (or
 * all 386 when NATIONAL) seen and caught, returning how many are newly caught. */
bool se_play_time(struct save_edit *e, int *h, int *m, int *s);
/* SAVE BACKUPS' check of a GBA save file's bytes, no game file needed: OK (a whole slot under a retail Gen 3 layout,
 * with its play time and party size), DAMAGED (most of a slot there but sectors broken) or UNKNOWN (another layout:
 * a hack's own, a Game Boy or DS save, an empty file). OUT may be NULL; its numbers are -1 unless OK. */
enum { SE_CHECK_UNKNOWN, SE_CHECK_OK, SE_CHECK_DAMAGED };
struct se_check {
  int status, hours, minutes, party;
};
int se_check_gen3(const uint8_t *bytes, size_t size, struct se_check *out);
bool se_set_play_time(struct save_edit *e, int h, int m, int s);
int se_badges(struct save_edit *e);
bool se_set_badges(struct save_edit *e, int mask);
/* SAVE SLOTS: 1 when the player has entered the Hall of Fame, 0 not yet, -1 not known (a hack, another generation). */
int se_hall_of_fame(struct save_edit *e);
/* SAVE SLOTS: the trainer's name (Gen 3 saves), UTF-8; false when it isn't known. */
bool se_trainer_name(struct save_edit *e, char *out, size_t n);
int se_dex_count(struct save_edit *e, bool caught);
bool se_dex_national(struct save_edit *e);
int se_dex_fill(struct save_edit *e, bool national);
/* The game a Pokemon came from (se_mon.metGame): "EMERALD" and so on, NULL when unknown. */
const char *se_game_name(int game);
/* Writes both (se_save each, after checking neither file changed since it was read); if the second can't be
 * written, the first is put back from its backup. */
bool se_save_both(struct save_edit *a, struct save_edit *b, char *err, size_t n);

#ifdef __cplusplus
}
#endif

#endif

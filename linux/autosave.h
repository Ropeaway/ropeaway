/* AUTOSAVE (SETTINGS > GAMEPLAY): a state kept by itself after each big moment of a run (a badge, a new Pokemon, a
 * trainer beaten, a new area, the Hall of Fame, and every ten minutes of play), so a game closed without saving in the
 * game (a crash, a flat battery, a forgotten SAVE) loses nothing. When the game starts again and the autosave is
 * further on than the save, a card shows the two side by side (when, play time, badges, place, party) and asks:
 * RESTORE AUTOSAVE or PLAY FROM SAVE. Restoring loads the state; the save file is never written (save in the game to
 * keep it). Pure: when to keep one, its label, its summary file and when to ask (test_autosave.c). GPL-3.0, see
 * ../NOTICE. */
#ifndef POCKET_AUTOSAVE_H
#define POCKET_AUTOSAVE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "save_slots.h"

#define AUTOSAVE_SETTLE_MS 1500u          // on the field this long first (a door's fade, a cut scene's last step)
#define AUTOSAVE_GAP_MS 30000u            // two autosaves this far apart at least
#define AUTOSAVE_AREA_GAP_MS 120000u      // a new area alone: one every two minutes at most
#define AUTOSAVE_PLAY_MS (10u * 60u * 1000u) // play this long without a save or an autosave keeps one anyway
#define AUTOSAVE_NEWER_S 10               // the autosave counts as newer than the save past this many seconds
#define AUTOSAVE_PARTY 6

enum autosave_kind {
  AUTOSAVE_NONE,
  AUTOSAVE_PLAYED,   // ten minutes of play
  AUTOSAVE_AREA,     // a new area (arg: its name)
  AUTOSAVE_CAUGHT,   // a new Pokemon in the POKEDEX (caught, hatched, evolved, traded; arg: the newest in the party)
  AUTOSAVE_TRAINER,  // a trainer's battle won
  AUTOSAVE_BADGE,    // a new badge
  AUTOSAVE_CHAMPION, // the Hall of Fame
  AUTOSAVE_KINDS
};

/* Whether AUTOSAVE runs: the setting (ON at first), never during RetroAchievements hardcore or link play. */
bool autosave_on(bool setting, bool hardcore, bool linked);

/* What the host saw this turn of its loop. */
struct autosave_seen {
  uint32_t now;      // ms
  bool valid;        // the snapshot read, with a party
  bool field;        // standing on the field, free to walk (where a state is safe to keep)
  bool battle;       // a battle is on
  bool trainer;      // ... a trainer's
  bool partyAlive;   // a Pokemon of the party still standing
  int badges;        // -1 = not known
  int caught;        // the POKEDEX's caught count, -1 = not known
  int mapsec;        // -1 = not known
  const char *place; // its name, NULL / "" = not known
  const char *newest; // the party's last Pokemon's name (CAUGHT's label)
  bool champion;     // in the Hall of Fame
  unsigned saves;    // the game's own save writes so far
};

struct autosave_watch {
  bool primed;
  int badges, caught, mapsec;
  bool champion, battle, trainer;
  unsigned saves;
  enum autosave_kind pending;
  char pendingArg[48];
  uint32_t lastAt;     // the last autosave or the game's last save, 0 = none yet
  uint32_t fieldSince; // standing on the field since, 0 = not now
  uint32_t playMs, tickAt;
};

/* One turn: what happened since the last is noted (the biggest moment waits for the field), and the kind to keep now
 * (NONE every other time; arg gets its detail). The game saving by itself clears what waits: it's in the save. Call
 * autosave_kept once the state is written (or it's tried again after AUTOSAVE_GAP_MS). */
enum autosave_kind autosave_check(struct autosave_watch *w, const struct autosave_seen *in, char *arg, size_t n);
void autosave_kept(struct autosave_watch *w, uint32_t now);

/* AFTER A BADGE, AFTER <area>, ... in English (the companion's pd_tr translates the pieces). */
const char *autosave_kind_key(enum autosave_kind k); // "BADGE", "AREA", ... the summary file's word
enum autosave_kind autosave_kind_of(const char *key);

/* What a save or an autosave holds: the save slots' summary, the party's lines ("NAME\tLV 31") and for an autosave
 * what it was kept after. */
struct autosave_info {
  struct slot_summary sum;
  int partyCount;
  char party[AUTOSAVE_PARTY][40];
  int kind; // enum autosave_kind (an autosave's), NONE for a save
  char arg[48];
  long long saveTime; // the save file's date as it was (an autosave: the save then; a save: the save it describes)
  bool declined;      // PLAY FROM SAVE was picked over it: not asked again
};
void autosave_info_init(struct autosave_info *a);

/* states/<rom>.autosave.ss (its picture <state>.thumb), states/<rom>.autosave.ini its summary, states/<rom>.saved.ini
 * the save's as the game last wrote it. */
void autosave_paths(const char *root, const char *rom, char *state, size_t sn, char *info, size_t in, char *saved,
                    size_t svn);
bool autosave_info_write(const char *path, const struct autosave_info *a);
bool autosave_info_read(const char *path, struct autosave_info *a);

/* Whether to ask at the start: an autosave there (with a state), not declined, newer than the save file (SAVE_TIME, 0
 * none) by more than AUTOSAVE_NEWER_S and than CONTINUE's resume state (RESUME_TIME, 0 none; when that's newer, its own
 * question covers it), and not behind the save in play time when both are known. */
bool autosave_ask(const struct autosave_info *a, bool haveState, long long saveTime, long long resumeTime,
                  const struct autosave_info *save);

/* The card's facts for one side: "3 OF 8", "12 H 04 M", "6, TOP LV 31", the place; "?" when not known. */
void autosave_side_text(const struct autosave_info *a, char *badges, size_t bn, char *time, size_t tn, char *party,
                        size_t pn, char *place, size_t pln);
/* Which side is further on, for the card's mark: 1 the autosave, -1 the save, 0 can't tell. */
int autosave_further(const struct autosave_info *autosave, const struct autosave_info *save);
#endif

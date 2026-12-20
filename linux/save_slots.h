/* SAVE SLOTS: up to three saves of one game, side by side. GPL-3.0, see ../NOTICE.
 *
 * The game always plays the save at its usual place (the battery save beside the game or in DATA/saves, a 3DS game's
 * save folder, a PC fan game's Game.rxdata), so EDIT SAVE, SAVE BACKUPS, the companion and the emulators never need
 * to know about slots. The slots not in play are kept in DATA/save-slots/<game file>/slot<N>/: switching copies the
 * save in play (and its states: CONTINUE's resume state is a slot's too) there, checks every byte of the copy, and
 * only then clears the usual place and copies the other slot in (nothing at all for a new game). A slot's own copy
 * stays after it's put in play, so it is never the only copy while a switch runs.
 *
 * DATA/save-slots/<game file>/slots.ini keeps which slot is in play, the slots' names and each one's last known
 * summary (badges, party, play time, Pokedex, place, next boss, Hall of Fame), written when the game closes and when
 * a slot is put away. */
#ifndef POCKET_SAVE_SLOTS_H
#define POCKET_SAVE_SLOTS_H
#include <stdbool.h>
#include <stddef.h>

#define SLOTS_COUNT 3
#define SLOTS_FILES 4
#define SLOTS_GROUPS 2

/* What one slot was like when last seen; -1 (or "") = not known. */
struct slot_summary {
  long long when; /* last played, seconds since 1970; 0 = never */
  int hours, minutes;
  int badges;
  int party, topLevel;
  int dex; /* caught */
  int champion; /* 1 in the Hall of Fame, 0 not yet, -1 not known */
  char trainer[24], place[48], boss[48];
};

/* Files in DIR that belong to the save: STATES, every name starting with PREFIX (a game's states, its resume state:
 * "<game file>.ss", ".1.ss", ".resume.ss"; never an EDIT SAVE ".before-edit-" copy); PC, RPG Maker save files
 * named <PREFIX>[_ or space and a word].rxdata / .rvdata / .rvdata2 (and their .bak), never the game's own files. */
enum { SLOT_GROUP_STATES, SLOT_GROUP_PC };
struct slot_group {
  int kind;
  char dir[1100], prefix[260];
};

/* Where a game keeps its save now: whole files or folders (absent ones skipped) and groups of files. */
struct slot_live {
  int fileCount, groupCount;
  char files[SLOTS_FILES][1100];
  struct slot_group groups[SLOTS_GROUPS];
};
void slots_live_init(struct slot_live *l);
void slots_live_file(struct slot_live *l, const char *path);
void slots_live_group(struct slot_live *l, int kind, const char *dir, const char *prefix);
/* Something of the save is there now (a file not empty, a folder with a file in it, a group's file). */
bool slots_live_any(const struct slot_live *l);
/* The newest change among the save's files (seconds since 1970), 0 when there's none. */
long long slots_live_time(const struct slot_live *l);
/* A group file's name belongs to the save (slot_group's rules). */
bool slots_group_match(int kind, const char *prefix, const char *name);

struct save_slots {
  char dir[1100];   /* DATA/save-slots/<game file> */
  int active;       /* 0 .. SLOTS_COUNT - 1 */
  char name[SLOTS_COUNT][32]; /* "" = SLOT <N> */
  bool stored[SLOTS_COUNT];   /* the slot has a kept copy with something in it */
  struct slot_summary sum[SLOTS_COUNT];
  char pcSave[1100]; /* a PC fan game's save file, as its companion said (pc_state.save) */
};
/* Reads GAME's slots (GAME: the game's file or folder name) under ROOT; a game never switched has slot 1 in play. */
void slots_load(struct save_slots *s, const char *root, const char *game);
bool slots_store(const struct save_slots *s);
/* How many slots have a save: the one in play when LIVE has something, and every other with a kept copy. */
int slots_used(const struct save_slots *s, const struct slot_live *live);
/* Puts slot TO in play: the save in play now is copied to its slot and checked, the usual places cleared, TO's copy
 * (if it has one: else the game starts new) put there and checked. On any failure the save in play is put back as it
 * was and false is returned with why in ERR. NOW dates the slot put away. */
bool slots_switch(struct save_slots *s, const struct slot_live *live, int to, long long now, char *err, size_t n);
/* Sets a kept slot (not the one in play) aside: its folder becomes erased-<NOW>-slot<N> beside the others (kept). */
bool slots_erase(struct save_slots *s, int slot, long long now);
/* Swaps slots A and B: their saves, names and summaries trade places (the one in play stays the one in play, now
 * under the other number when it was one of them). Only folders are renamed, so no save is copied or at risk; on any
 * failure they are put back as they were and false is returned. */
bool slots_swap(struct save_slots *s, int a, int b);
/* The kept copy of LIVE's file I in SLOT (to read its summary), or false when it has none. */
bool slots_kept_file(const struct save_slots *s, const struct slot_live *live, int slot, int i, char *out, size_t n);
/* The row's value ("3 BADGES, 6 POKEMON, 12:04") and the line under the list ("HALL OF FAME. ROUTE 110. NEXT:
 * WATTSON. 41 CAUGHT. <ago>"), from what's known. AGO: when it was played, in words ("" to leave it out). */
void slots_summary_text(const struct slot_summary *m, const char *ago, char *value, size_t vn, char *line, size_t ln);
/* Copies FROM (a file or a whole folder) to TO and compares every byte; false (TO partly there) when it couldn't. */
bool slots_copy_tree(const char *from, const char *to);
/* Removes PATH, a file or a folder and all in it; true when it's gone. */
bool slots_remove_tree(const char *path);
#endif

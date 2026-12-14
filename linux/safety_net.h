/* SAFETY NET (SETTINGS > GAMEPLAY): a state kept by itself from just before the battles a long run can't afford to
 * lose (the NEXT BOSS, a legendary, a shiny foe), apart from STATES' ten slots. The host keeps the game in memory every
 * few seconds on the field; when a battle starts that this says is one of those, that copy goes to disk. Pure: which
 * battles count, the labels, the file names and which of the three the next one replaces (test_safety_net.c).
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_SAFETY_NET_H
#define POCKET_SAFETY_NET_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define SAFETY_NET_STATES 3          // kept per game at most, so the disk they take is capped
#define SAFETY_NET_REFRESH_MS 5000u  // the game kept in memory this often while on the field
#define SAFETY_NET_WINDOW_MS 15000u  // a battle's first seconds, when its foes are read and a trigger can fire
// battleTypeFlags' bits (the Gen 3 decomps': FireRed / LeafGreen, Ruby / Sapphire, Emerald and the hacks on them).
#define SAFETY_NET_TYPE_LINK 0x0002u      // BATTLE_TYPE_LINK: a link or co-op battle
#define SAFETY_NET_TYPE_TRAINER 0x0008u   // BATTLE_TYPE_TRAINER
#define SAFETY_NET_TYPE_LEGENDARY 0x2000u // BATTLE_TYPE_LEGENDARY (1 << 13): the scripted legendary encounters

enum safety_net_kind { SAFETY_NET_NONE, SAFETY_NET_BOSS, SAFETY_NET_LEGENDARY, SAFETY_NET_SHINY };

/* Whether SAFETY NET runs: settings.safetyNet (-1 not chosen yet: ON, OFF in a game with NUZLOCKE on; 0 OFF; 1 ON),
 * never during RetroAchievements hardcore, link play or a co-op battle. */
struct safety_net_gate {
  int setting;
  bool nuzlocke, hardcore, linked;
};
bool safety_net_on(const struct safety_net_gate *g);

/* What the host saw this turn of its loop. */
struct safety_net_seen {
  uint32_t now;            // ms
  bool battle;             // a battle is on (the snapshot's or the field read's)
  bool foesRead;           // the snapshot read in this battle: its foes are this battle's
  bool trainer;            // a trainer's battle
  bool flagsKnown;         // battleTypeFlags read (the game's config gives its address)
  uint32_t battleTypeFlags;
  int foeSpecies, foeLevel; // the foe party's lead, 0 = not read
  bool foeShiny;           // a foe in the battle is shiny ...
  const char *shinyName;   // ... its species' name
  int bossSpecies, bossLevel; // the NEXT BOSS team's lead (0 = no boss known) ...
  const char *bossTitle;      // ... and its title
};

/* One battle's state: a battle keeps one safety state at most. */
struct safety_net {
  bool inBattle, done;
  uint32_t battleAt;
};

/* Which trigger fires now, once per battle (NONE every other time): the NEXT BOSS (a trainer whose lead matches the
 * boss team's lead, species and level), a shiny foe, then the legendary bit. arg gets the boss's title or the shiny's
 * species name (safety_net_label makes the state's name from both). */
enum safety_net_kind safety_net_check(struct safety_net *sn, const struct safety_net_seen *in, char *arg,
                                      size_t argSize);
/* BEFORE <boss title>, LEGENDARY, SHINY <species name> (the companion translates it: pd_ui_states.c). */
void safety_net_label(enum safety_net_kind kind, const char *arg, char *out, size_t n);

/* The in-memory copy: due again SAFETY_NET_REFRESH_MS after the last (or at once with none). */
bool safety_net_refresh_due(bool have, uint32_t keptAt, uint32_t now);

/* states/<rom>.safety.<i>.ss (its picture <state>.thumb, its name <state>.label). */
void safety_net_path(char *out, size_t n, const char *root, const char *rom, int i);
/* The one the next write replaces: one kept before the same battle (same, -1 = none: a boss tried again replaces its
 * last try rather than another battle's), else the first missing (when 0), else the oldest. */
int safety_net_next(const time_t when[SAFETY_NET_STATES], int same);
/* The kept ones newest first into order; returns how many. */
int safety_net_order(const time_t when[SAFETY_NET_STATES], int order[SAFETY_NET_STATES]);

/* The label file's one line ("BOSS\t<title>", "LEGENDARY\t", "SHINY\t<name>") and back. */
void safety_net_label_line(enum safety_net_kind kind, const char *arg, char *out, size_t n);
enum safety_net_kind safety_net_label_parse(const char *line, char *arg, size_t argSize);
#endif

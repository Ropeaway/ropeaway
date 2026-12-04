// SPDX-License-Identifier: GPL-3.0-or-later
// SHINY HUNT (the app's HuntLog.kt and ShinyHunts.kt): a game's hunts, the one going and the ones before it, counted
// from the companion's samples. A hunt counts wild encounters (a double battle 2), resets (the first Pokemon read after
// a LOAD STATE or RESTART GAME, not when it's the same one as the last try), hatched eggs, or only the + / - buttons.
// It keeps the odds, the play time and the shinies met on the way (phases), never touches the game or the save, and its
// text is the app's (HuntLog.encode), so a game's hunts read the same on either. LOAD STATE and RESTART GAME wait while a
// shiny is on screen (its battle, and 10 s after it showed), so a slip of the load button can't lose it.
#ifndef PD_HUNT_H
#define PD_HUNT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pd_game;
struct pd_snapshot;

#define PD_HUNT_MAX 200   // HuntLog.MAX_HUNTS: the oldest finished hunts go first
#define PD_HUNT_PHASES 24 // phases kept per hunt (the oldest go past this)
#define PD_HUNT_NAME 24
#define PD_HUNT_NORMAL_ODDS 8192
#define PD_HUNT_HOLD_MS 10000 // ShinyHunts.HOLD_MILLIS
#define PD_HUNT_MAX_GAP_MS 5000 // a longer gap between samples (a pause) isn't hunting time

enum pd_hunt_method { PD_HUNT_ENCOUNTERS, PD_HUNT_RESETS, PD_HUNT_EGGS, PD_HUNT_BY_HAND, PD_HUNT_METHODS };
enum pd_hunt_status { PD_HUNT_ACTIVE, PD_HUNT_ON_HOLD, PD_HUNT_FOUND };

// The ODDS row's choices (0 = the game's own) and the STEP row's.
#define PD_HUNT_ODDS_CHOICES 8
extern const int PD_HUNT_ODDS[PD_HUNT_ODDS_CHOICES];
#define PD_HUNT_STEP_CHOICES 6 // + and - count 1 to 6

// A shiny met during a hunt: its species, the count it came at, when (epoch ms).
struct pd_hunt_shiny {
    int species, count;
    int64_t at;
    char name[PD_HUNT_NAME];
};

struct pd_hunt {
    int64_t id; // when it was started (epoch ms)
    int method; // enum pd_hunt_method
    int target; // the species hunted, 0 = any shiny ends it
    char targetName[PD_HUNT_NAME];
    int count, odds; // odds: 1 in it per try, 0 = the game's own
    int64_t playMillis; // play time while it was the game's active hunt
    int phaseCount;
    struct pd_hunt_shiny phases[PD_HUNT_PHASES];
    bool hasFound;
    struct pd_hunt_shiny found;
    int status; // enum pd_hunt_status
    int64_t ended;
    int step; // what + and - add, 1 to 6
};

// A game's hunts, newest first; at most one ACTIVE.
struct pd_hunt_log {
    int count;
    struct pd_hunt hunts[PD_HUNT_MAX];
};

const char* pd_hunt_method_name(int method); // ENCOUNTERS, RESETS, EGGS, BY HAND
// A count as the app shows it (groupedNumber): 12,345.
void pd_hunt_number(int n, char* out, size_t len);
// The active hunt's place in the log, or -1.
int pd_hunt_active(const struct pd_hunt_log* log);
int pd_hunt_index(const struct pd_hunt_log* log, int64_t id);
// HuntLog.with: [h] in place of the hunt with its id, or first when new; making one ACTIVE puts the one before ON HOLD.
// Past PD_HUNT_MAX the oldest finished hunts go (else the oldest).
void pd_hunt_put(struct pd_hunt_log* log, const struct pd_hunt* h);
void pd_hunt_remove(struct pd_hunt_log* log, int64_t id);
// Whether a shiny of [species] ends the hunt (else it's a phase).
bool pd_hunt_wants(const struct pd_hunt* h, int species);
// Encounters an hour of play, -1 before a minute of it.
int pd_hunt_per_hour(const struct pd_hunt* h);

// HuntLog.encode / decode: "v1", then "hunt", "phase" and "found" lines, tab-separated. Encode returns the length the
// whole text needs (written as far as len allows, always ended); decode skips a line that doesn't parse.
size_t pd_hunt_encode(const struct pd_hunt_log* log, char* out, size_t len);
void pd_hunt_decode(struct pd_hunt_log* log, const char* text);

// The chance of at least one shiny in [count] tries at 1 in [odds] (0..1), and the tries a [chance] takes.
double pd_hunt_chance_by(int count, int odds);
int pd_hunt_count_for(double chance, int odds);
// The next of 50 / 75 / 90 / 99% not reached yet: its percent and the count it comes at; false past them all.
bool pd_hunt_next_milestone(int count, int odds, int* pct, int* at);

// One Pokemon as the counter sees it.
struct pd_hunt_mon {
    int species;
    uint32_t personality;
    bool shiny, egg;
    char name[PD_HUNT_NAME];
};

// A sample cut down to what the counter reads.
struct pd_hunt_sample {
    bool valid, inBattle, wild;
    uint32_t frame; // the game's frame counter (gMain's), 0 = not read
    int foeCount, partyCount;
    struct pd_hunt_mon foes[2], party[6];
};
void pd_hunt_sample_of(struct pd_hunt_sample* out, const struct pd_game* g, const struct pd_snapshot* s);

// HuntCounter: counts the active hunt from samples, the way its method says, and spots the shinies it can meet.
struct pd_hunt_counter {
    bool battleCounted, battleShinyReported;
    int sinceBattle;
    bool partyKnown;
    int partyCount;
    uint32_t partyPid[6];
    bool partyEgg[6];
    bool armed; // RESETS: a load happened and its Pokemon hasn't been read yet
    uint32_t lastRoll; // RESETS: the last try's Pokemon (personality), 0 = none
};
struct pd_hunt_step {
    int add;
    bool hasShiny, repeat; // a shiny met; a reset gave the last try's Pokemon again
    struct pd_hunt_mon shiny;
    char repeatName[PD_HUNT_NAME];
};
#define PD_HUNT_JUST_CAUGHT 20 // samples after a battle in which a new party member is taken as caught there
void pd_hunt_counter_reset(struct pd_hunt_counter* c);   // a state loaded or the game restarted
void pd_hunt_counter_restart(struct pd_hunt_counter* c); // a new hunt: no try pending, no last Pokemon
struct pd_hunt_step pd_hunt_counter_sample(struct pd_hunt_counter* c, int method, const struct pd_hunt_sample* s);
// The game reset itself between two samples: its frame counter went back by more than 120. 0 = not read.
bool pd_hunt_reset_between(uint32_t before, uint32_t now);

// The host's hunts for the running game (ShinyHunts): the log, the counter, the LOAD STATE hold.
struct pd_hunts {
    struct pd_hunt_log log;
    struct pd_hunt_counter counter;
    bool dirty;     // changed since the host last stored it ...
    bool timeDirty; // ... or only its play time did (the host writes that now and then)
    int gameOdds; // the game's own odds (SHINY ODDS where it's raised), for a hunt that didn't set its own
    int64_t lastSampleAt, holdUntil;
    uint32_t lastFrames;
    bool shinyBattle;
};
// What the game screen should say after a sample.
struct pd_hunt_found {
    bool any, phase, repeat;
    int count, species;
    char name[PD_HUNT_NAME];
};

// The game's hunts from their text (NULL: none yet); a starting game is a reset too.
void pd_hunts_load(struct pd_hunts* h, const char* text);
// Games with a shiny to find: every one but Gen 1's.
bool pd_hunts_supports(const struct pd_game* g);
// Whether the game's shinies are read, so a hunt counts by itself (else only the time and the buttons).
bool pd_hunts_reads(const struct pd_game* g);
// A fresh sample: the active hunt's count and time move; true with [out] filled when there's something to say.
bool pd_hunts_sample(struct pd_hunts* h, const struct pd_hunt_sample* s, bool reads, int64_t now, struct pd_hunt_found* out);
void pd_hunt_found_text(const struct pd_hunt_found* f, char* out, size_t len);
// A state loaded or the game restarted: the battle and party start over, a RESETS hunt waits for its next try.
void pd_hunts_state_loaded(struct pd_hunts* h);
// Whether LOAD STATE / RESTART GAME should wait: a shiny on screen (its battle, or a few seconds after it showed).
bool pd_hunts_load_held(const struct pd_hunts* h, int64_t now);
const struct pd_hunt* pd_hunts_active(const struct pd_hunts* h);
int pd_hunts_odds(const struct pd_hunts* h, const struct pd_hunt* hunt); // its own, else the game's

// The tab's changes.
void pd_hunts_new(struct pd_hunts* h, int method, int target, const char* targetName, int64_t now);
void pd_hunts_update(struct pd_hunts* h, const struct pd_hunt* hunt);
void pd_hunts_add(struct pd_hunts* h, int n); // never below 0
void pd_hunts_hold(struct pd_hunts* h, int64_t id);
void pd_hunts_resume(struct pd_hunts* h, int64_t id);
void pd_hunts_mark_found(struct pd_hunts* h, int64_t id, int64_t now);
void pd_hunts_delete(struct pd_hunts* h, int64_t id);

#endif

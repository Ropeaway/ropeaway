// JOURNEY (the desktop's JOURNEY tab): a timeline a save writes as it's played - each badge, each boss beaten, each
// new Pokemon caught, each shiny that joins the party, each NUZLOCKE partner that falls, becoming champion. The core
// compares each sample with the last one it kept (pd_journey_sample) and adds a line for what's new; the host keeps
// the whole thing as text per game (pd_journey_encode).
#ifndef PD_JOURNEY_INCLUDED
#define PD_JOURNEY_INCLUDED

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pd_game.h"
#include "pd_snapshot.h"

struct pd_nuz_run;

#define PD_JOURNEY_MAX 400   // lines kept; past that the oldest catches go first
#define PD_JOURNEY_TEXT 48
#define PD_JOURNEY_SHINIES 64
#define PD_JOURNEY_BOSSES 128

enum pd_journey_kind { PD_J_START, PD_J_BADGE, PD_J_BOSS, PD_J_CATCH, PD_J_SHINY, PD_J_FALLEN, PD_J_CHAMPION,
                       PD_J_KINDS };

struct pd_journey_event {
    long long at;        // unix seconds
    int hours, minutes;  // the save's play time then
    int kind;            // enum pd_journey_kind
    char title[PD_JOURNEY_TEXT], detail[PD_JOURNEY_TEXT];
};

struct pd_journey {
    int count;
    struct pd_journey_event events[PD_JOURNEY_MAX]; // oldest first
    // What the last sample showed (kept with the text, so a new session carries on where the last stopped).
    bool primed;
    int badges;                                 // bits
    uint8_t bosses[PD_JOURNEY_BOSSES / 8];      // the GUIDE's bosses beaten, a bit each
    uint8_t caught[PD_DEX_BYTES];               // national numbers caught
    int shinyCount;
    uint32_t shinies[PD_JOURNEY_SHINIES];       // personalities of the shinies seen in the party
    int fallenCount;                            // NUZLOCKE partners already written down as fallen
    bool champion;
    int dropped[PD_J_KINDS];                    // lines of each kind dropped when it was full
    bool dirty;                                 // changed since the host last stored it
};

// Clears it (a game never played).
void pd_journey_reset(struct pd_journey* j);
// One sample in. nuz = the NUZLOCKE run while the tracker is on (NULL = off). Returns how many lines it added. The
// first sample of a save only notes where it stands (one START line on a save that's new to it); a sample that looks
// like another save (badges gone, many catches at once) starts over the same way.
int pd_journey_sample(struct pd_journey* j, const struct pd_game* g, const struct pd_snapshot* s,
                      const struct pd_nuz_run* nuz, long long now);
// How many lines of a kind (PD_J_KINDS = all).
int pd_journey_count(const struct pd_journey* j, int kind);
// How many lines of a kind were ever written, the ones dropped when it was full too (WEEKLY CHALLENGES count these).
int pd_journey_total(const struct pd_journey* j, int kind);

// The text kept per game ("v1", the state, then one "e\t..." line per event). Encode returns the length it needs.
size_t pd_journey_encode(const struct pd_journey* j, char* out, size_t n);
bool pd_journey_decode(struct pd_journey* j, const char* text);

#endif

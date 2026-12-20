// SPDX-License-Identifier: GPL-3.0-or-later
// UNCAUGHT ALERT: a line on the game screen when a wild Pokemon the Pokedex hasn't caught shows up. Once a battle, at
// its first menu (or a few samples in, where the game's menu isn't read), never in a trainer's battle; both foes of a
// double battle. It reads the companion's sample and nothing else: the game isn't touched or stopped. The app's
// UncaughtAlert.kt, rule for rule.
#ifndef PD_UNCAUGHT_H
#define PD_UNCAUGHT_H

#include <stdbool.h>
#include <stddef.h>

struct pd_game;
struct pd_snapshot;

#define PD_UNCAUGHT_NAME 24
#define PD_UNCAUGHT_FOE_SAMPLES 4 // a battle's foe is this battle's past this many samples with no menu read

struct pd_uncaught_foe {
    int dex; // National Dex number, 0 = none read
    bool caught;
    char name[PD_UNCAUGHT_NAME];
};

// A sample cut down to what the alert reads.
struct pd_uncaught_sample {
    bool valid, inBattle, trainer, menuUp, dexKnown;
    int foeCount;
    struct pd_uncaught_foe foes[2];
};

struct pd_uncaught {
    bool judged;     // this battle has had its say
    int battleSamples; // samples since the battle began
};

// Games whose Pokedex the companion reads and whose battles it follows (GBA games, Game Boy games with a DEX).
bool pd_uncaught_supports(const struct pd_game* g);
void pd_uncaught_sample_of(struct pd_uncaught_sample* out, const struct pd_game* g, const struct pd_snapshot* s);
void pd_uncaught_reset(struct pd_uncaught* u); // another game, a state loaded, the setting turned on
// One sample in: true with [out] filled ("You haven't caught X yet") when there's something to say.
bool pd_uncaught_feed(struct pd_uncaught* u, const struct pd_uncaught_sample* s, char* out, size_t len);

#endif

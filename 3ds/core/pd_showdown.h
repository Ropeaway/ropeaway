// COPY AS SHOWDOWN: a Pokémon as Showdown writes a set (the team builder's import / export text), for the live
// party (PARTY's COPY AS SHOWDOWN and COPY TEAM) and for EDIT SAVE's COPY AS SHOWDOWN (linux/presets.c, which fills
// a pd_showdown_set from the save's Pokémon and writes it with pd_showdown_write, so both give the same text).
//
// What a set says, in Showdown's order:
//   Nickname (Species) @ Item      the nickname only when it isn't the species' name; @ Item only when one is held
//   Ability: X                     only when the game lets it be worked out
//   Level: N                       left out at 100, as Showdown does
//   Shiny: Yes
//   EVs: 252 Atk / 4 SpD / ...     only when the stats are read, and only the ones that aren't 0
//   Adamant Nature                 Gen 3 and later
//   IVs: 0 Atk / ...               only when the stats are read, and only the ones that aren't 31
//   - Move                         one a move; Hidden Power with its [Type] where it is known
// Names are the game's own (a hack's new moves as the hack names them), each word capitalised.
#ifndef PD_SHOWDOWN_H
#define PD_SHOWDOWN_H

#include <stdbool.h>
#include <stddef.h>

#include "pd_game.h"
#include "pd_snapshot.h"

#ifdef __cplusplus
extern "C" {
#endif

struct pd_showdown_set {
    const char* species;    // the game's name for it
    const char* nickname;   // NULL or "" = none
    const char* item;       // NULL = none held, or not known
    const char* ability;    // NULL = not known
    int level;
    bool shiny;
    bool hasEvs, hasIvs;    // read: the lines below are written (else left out, never as zeros)
    int evs[6], ivs[6];     // HP, Attack, Defense, Speed, Sp. Atk, Sp. Def (pd_mon_stats' and se_mon's order)
    const char* nature;     // NULL = the game has none
    const char* hiddenPower; // Hidden Power's type, NULL = not known (then "- Hidden Power" alone)
    const char* moves[4];   // NULL = an empty slot
};

// S as Showdown text into OUT (always ended, cut to N). Returns the length it needed, like snprintf.
int pd_showdown_write(const struct pd_showdown_set* s, char* out, size_t n);
// S with each word's first letter capitalised and the rest small ("SOLAR BEAM" -> "Solar Beam"), into OUT.
void pd_showdown_title(char* out, size_t n, const char* s);

// The ability a set can name for a species whose abilities are A1, A2 (its second, "" or NULL = none) and HIDDEN
// ("" or NULL = none): the only one it can have, else the one ABILITY_NUM (0 or 1, -1 = not read) picks while no
// hidden ability could be it. NULL = it can't be worked out.
const char* pd_showdown_ability_of(const char* a1, const char* a2, const char* hidden, int abilityNum);

// One Pokémon of the live party in G's names: 0 (and "") for an egg or an empty slot.
int pd_showdown_mon(const struct pd_game* g, const struct pd_mon* m, char* out, size_t n);
// The party's (COUNT of them, eggs skipped), a blank line between sets. 0 when none is left.
int pd_showdown_team(const struct pd_game* g, const struct pd_mon* party, int count, char* out, size_t n);

#ifdef __cplusplus
}
#endif

#endif

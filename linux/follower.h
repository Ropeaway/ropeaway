/* GPL-3.0. FOLLOWER (SETTINGS > MAKEOVER), as the Android app's FollowerSpecies.kt and PokeDaisyActivity.applyFollower:
 * the party's first Pokémon walks behind the player in a GBA game without following Pokémon of its own, its sprite from
 * a hack with following Pokémon the player has (mon_art.h), drawn by pk_wide.c (pk_follower_set / pk_follower_show).
 *
 * Which real creature a party Pokémon is: the game's species-to-dex number, checked against the creature's name in the
 * game (a hack can number its dex its own way, or fill a retail slot with another creature): the name wins, a form of the
 * table's creature keeps its number, and an English game's creature that isn't in the real dex gets none, so nothing is
 * drawn rather than the wrong one. A game whose names don't read as English keeps its table's numbers. */
#ifndef POCKET_FOLLOWER_H
#define POCKET_FOLLOWER_H

#include <stdbool.h>
#include <stddef.h>

/* NAME (UTF-8) compared loosely: capitals, letters and digits only, the female / male signs as F / M. */
void follower_key(const char *name, char *out, size_t size);

/* The real dex number of the species named NAME (KEY'd) whose table number is NATIONAL (0: none); 0 = unknown. */
int follower_national(int tableNational, const char *name, bool english);

/* Whether a game's species names (COUNT of them) read as English: at least 150 are real English names. */
bool follower_english(const char *const *names, int count);

/* Who walks behind the player: the lead (NATIONAL[0], 0 = none) when HAS_SPRITE; else with HIGHEST (IF NO SPRITE's
 * HIGHEST LEVEL) the highest-level one with a sprite (the first of a tie); else 0. */
int follower_pick(const int *national, const int *level, int count, bool highest, const bool *hasSprite, int hasCount);

#endif

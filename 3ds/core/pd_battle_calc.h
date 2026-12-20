// The BATTLE tab's and wing's numbers: a move's damage range on the foe out and a wild one's catch odds, by Gen 3's
// formulas (pokeemerald's CalculateBaseDamage / typecalc / ApplyRandomDmgMultiplier and Cmd_handleballthrow), and
// the damage by Gen 4's and Gen 5's order of the same steps for the DS games.
// Estimates: no critical hits, abilities, held items, weather or screens.
#ifndef PD_BATTLE_CALC_H
#define PD_BATTLE_CALC_H

#include <stdbool.h>
#include <stdint.h>

struct pd_game;
struct pd_battle_mon;

// The damage range a move would do (the random roll's 85 to 100), with the move's power, type and kind given:
// kind PD_MOVE_PHYSICAL / PD_MOVE_SPECIAL (pd_tables.h), typePct the move's multiplier on the target (100 = 1x).
// False without both battlers' stats, or for a move with no set power (status, fixed damage).
bool pd_damage_calc(const struct pd_battle_mon* atk, const struct pd_battle_mon* def, int power, int type, int kind,
                    int typePct, int* minDmg, int* maxDmg);
// The same by generation GEN's order of steps (3 the GBA games, 4 Platinum / HeartGold / SoulSilver, 5 the Unova
// games): Gen 4 and 5 roll before STAB and the chart, and Gen 5 halves a burn last.
bool pd_damage_calc_gen(int gen, const struct pd_battle_mon* atk, const struct pd_battle_mon* def, int power, int type,
                        int kind, int typePct, int* minDmg, int* maxDmg);
// The same for move id on the running game (its power, type, kind and the type chart).
bool pd_damage_range(const struct pd_game* g, int move, const struct pd_battle_mon* atk, const struct pd_battle_mon* def,
                     int* minDmg, int* maxDmg);
// "34-41%" of the target's max HP, then KO when even the lowest roll takes what's left, KO? when the highest does.
// Returns 2 sure KO, 1 maybe, 0 not.
int pd_damage_text(int minDmg, int maxDmg, int hp, int maxHp, char* out, int len);

// A ball throw's catch chance in tenths of a percent (0 .. 1000): the species' catch rate, the foe's HP and status
// (Gen 3's bits: sleep 0x07, poison 0x08, burn 0x10, freeze 0x20, paralysis 0x40, bad poison 0x80) and the ball's
// multiplier in tenths (10 = x1, 15 = x1.5, 20 = x2). -1 with no catch rate.
int pd_catch_chance(int catchRate, int hp, int maxHp, uint32_t status, int ballX10);
// The species' catch rate (-1 unknown), from the game's POKéDEX tables; remembered for the last species asked.
int pd_species_catch_rate(const struct pd_game* g, int species);

#endif

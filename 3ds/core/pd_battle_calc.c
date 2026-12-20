// pd_battle_calc.h. GPL-3.0, see ../../NOTICE.
#include "pd_battle_calc.h"

#include "pd_dex.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "pd_tables.h"
#include <stdio.h>

// gStatStageRatios: stage -6 .. +6 as numerator / denominator.
static int staged(int value, int stage) {
    if (stage < -6) stage = -6;
    if (stage > 6) stage = 6;
    return stage >= 0 ? value * (2 + stage) / 2 : value * 2 / (2 - stage);
}

bool pd_damage_calc_gen(int gen, const struct pd_battle_mon* atk, const struct pd_battle_mon* def, int power, int type,
                        int kind, int typePct, int* minDmg, int* maxDmg) {
    if (!atk || !def || !atk->species || !def->species || !atk->hasBattleStats || !def->hasBattleStats) return false;
    if (power <= 1 || (kind != PD_MOVE_PHYSICAL && kind != PD_MOVE_SPECIAL)) return false;
    // stats[]: Attack, Defense, Speed, Sp. Atk, Sp. Def; stages[] the same order.
    int a = kind == PD_MOVE_PHYSICAL ? 0 : 3, d = kind == PD_MOVE_PHYSICAL ? 1 : 4;
    long attack = staged(atk->stats[a], atk->stages[a]), defense = staged(def->stats[d], def->stages[d]);
    if (attack <= 0 || defense <= 0) return false;
    if (!typePct) {
        *minDmg = *maxDmg = 0;
        return true;
    }
    bool stab = type != PD_TYPE_NONE && (type == atk->type1 || type == atk->type2);
    bool burned = kind == PD_MOVE_PHYSICAL && (atk->status & 0x10); // the same burn bit in Gen 3, 4 and 5
    long base = attack * power * (2 * atk->level / 5 + 2) / defense / 50;
    long out[2];
    for (int i = 0; i < 2; i++) {
        int roll = i ? 100 : 85;
        long damage = base;
        if (gen <= 3) {
            // pokeemerald: the burn on the base, +2, STAB, the chart, then the roll last.
            if (burned) damage /= 2;
            damage += 2;
            if (stab) damage = damage * 15 / 10;
            damage = damage * typePct / 100;
            damage = damage * roll / 100;
        } else if (gen == 4) {
            // pokeplatinum's CalcBaseDamage (the burn there), +2, then the roll, STAB and the chart.
            if (burned) damage /= 2;
            damage += 2;
            damage = damage * roll / 100;
            if (stab) damage = damage * 15 / 10;
            damage = damage * typePct / 100;
        } else {
            // Gen 5: +2, the roll, STAB (x1.5 in 4096ths, rounded half down), the chart, then the burn's half.
            damage += 2;
            damage = damage * roll / 100;
            if (stab) damage = (damage * 6144 + 2047) / 4096;
            damage = damage * typePct / 100;
            if (burned) damage = (damage * 2048 + 2047) / 4096;
        }
        out[i] = damage ? damage : 1;
    }
    *minDmg = (int)out[0];
    *maxDmg = (int)out[1];
    return true;
}

bool pd_damage_calc(const struct pd_battle_mon* atk, const struct pd_battle_mon* def, int power, int type, int kind,
                    int typePct, int* minDmg, int* maxDmg) {
    return pd_damage_calc_gen(3, atk, def, power, type, kind, typePct, minDmg, maxDmg);
}

bool pd_damage_range(const struct pd_game* g, int move, const struct pd_battle_mon* atk, const struct pd_battle_mon* def,
                     int* minDmg, int* maxDmg) {
    if (!g || move <= 0 || g->kind == PD_GAME_GB) return false;
    int type = pd_move_type(g, move);
    return pd_damage_calc(atk, def, pd_move_power(g, move), type, pd_move_kind(g, move),
                          pd_type_multiplier_pct(g, type, def->type1, def->type2), minDmg, maxDmg);
}

int pd_damage_text(int minDmg, int maxDmg, int hp, int maxHp, char* out, int len) {
    if (maxHp <= 0) {
        snprintf(out, (size_t)len, "%d-%d", minDmg, maxDmg);
        return 0;
    }
    int lo = minDmg * 100 / maxHp, hi = (maxDmg * 100 + maxHp - 1) / maxHp;
    if (lo > 100) lo = 100;
    if (hi > 100) hi = 100;
    int ko = hp > 0 && minDmg >= hp ? 2 : hp > 0 && maxDmg >= hp ? 1 : 0;
    if (lo == hi) snprintf(out, (size_t)len, "%d%%%s", lo, ko == 2 ? " KO" : ko ? " KO?" : "");
    else snprintf(out, (size_t)len, "%d-%d%%%s", lo, hi, ko == 2 ? " KO" : ko ? " KO?" : "");
    return ko;
}

static unsigned isqrt(unsigned v) {
    unsigned r = 0;
    while ((r + 1) * (r + 1) <= v) r++;
    return r;
}

int pd_catch_chance(int catchRate, int hp, int maxHp, uint32_t status, int ballX10) {
    if (catchRate <= 0 || maxHp <= 0) return catchRate == 0 ? 0 : -1;
    if (hp > maxHp) hp = maxHp;
    if (hp < 0) hp = 0;
    unsigned odds = (unsigned)(catchRate * ballX10 / 10) * (unsigned)(maxHp * 3 - hp * 2) / (unsigned)(3 * maxHp);
    if (status & (0x07 | 0x20)) odds *= 2;
    else if (status & (0x08 | 0x10 | 0x40 | 0x80)) odds = odds * 15 / 10;
    if (odds > 254) return 1000;
    if (!odds) return 0;
    unsigned shake = 1048560u / isqrt(isqrt(16711680u / odds)); // each of four shakes passes when Random() < shake
    double p = (double)shake / 65536.0;
    if (p > 1) p = 1;
    p = p * p * p * p;
    return (int)(p * 1000 + 0.5);
}

int pd_species_catch_rate(const struct pd_game* g, int species) {
    static const struct pd_game* lastGame;
    static int lastSpecies, lastRate = -1;
    if (!g || species <= 0) return -1;
    if (g == lastGame && species == lastSpecies) return lastRate;
    lastGame = g;
    lastSpecies = species;
    lastRate = -1;
    int national = pd_dex_national(g, species);
    static struct pd_dex_entry e;
    if (national > 0 && pd_dex_entry(g, national, &e)) lastRate = e.catchRate;
    return lastRate;
}

package com.pokedaisy.app.companion.data

/**
 * A move's damage range on the foe out, as a share of its max HP: the BATTLE tab's "34-41%" beside each of your
 * moves, with KO when even the lowest roll finishes what HP it has left and KO? when the highest does. The desktop's
 * 3ds/core/pd_battle_calc.c works the same numbers the same way (both apps show the same).
 *
 * Each generation's own order of the steps: Gen 3 (pokeemerald) rolls last; Gen 4 (pokeplatinum) and Gen 5 roll before
 * STAB and the type chart, and Gen 5 rounds STAB half down and halves a burn last. Estimates: no critical hits,
 * abilities, held items, weather or screens. The idea of showing it comes from FullDex.
 */
data class DamageRange(val min: Int, val max: Int, val minPct: Int, val maxPct: Int, val ko: Int) {
    /** "34-41%", "100% KO", "12-14% KO?". */
    val label: String get() = (if (minPct == maxPct) "$minPct%" else "$minPct-$maxPct%") +
        when (ko) { 2 -> " KO"; 1 -> " KO?"; else -> "" }
}

/** stage -6..+6 as Gen 3 to 5's ratios (2/8 .. 8/2). */
private fun staged(value: Int, stage: Int): Int {
    val s = stage.coerceIn(-6, 6)
    return if (s >= 0) value * (2 + s) / 2 else value * 2 / (2 - s)
}

/**
 * The raw range ([min] to [max] HP) or null: [gen] 3, 4 or 5; the attacker's and defender's battle stats (Attack,
 * Defense, Speed, Sp. Atk, Sp. Def) and stages (the same, -6..+6); the move's [power], [kind], [stab] and [typePct]
 * (100 = 1x). Null for a status move, a fixed or varying power (0, 1) or stats that weren't read.
 */
fun damageRange(
    gen: Int, level: Int, atkStats: List<Int>, atkStages: List<Int>, defStats: List<Int>, defStages: List<Int>,
    power: Int, kind: MoveKind?, stab: Boolean, typePct: Int, burned: Boolean,
): Pair<Int, Int>? {
    if (power <= 1 || (kind != MoveKind.PHYSICAL && kind != MoveKind.SPECIAL)) return null
    if (atkStats.size < 5 || defStats.size < 5 || atkStages.size < 5 || defStages.size < 5) return null
    val a = if (kind == MoveKind.PHYSICAL) 0 else 3
    val d = if (kind == MoveKind.PHYSICAL) 1 else 4
    val attack = staged(atkStats[a], atkStages[a]).toLong()
    val defense = staged(defStats[d], defStages[d]).toLong()
    if (attack <= 0 || defense <= 0) return null
    if (typePct == 0) return 0 to 0
    val burn = burned && kind == MoveKind.PHYSICAL
    val base = attack * power * (2 * level / 5 + 2) / defense / 50
    fun roll(r: Int): Int {
        var dmg = base
        when {
            gen <= 3 -> {
                if (burn) dmg /= 2
                dmg += 2
                if (stab) dmg = dmg * 15 / 10
                dmg = dmg * typePct / 100
                dmg = dmg * r / 100
            }
            gen == 4 -> {
                if (burn) dmg /= 2
                dmg += 2
                dmg = dmg * r / 100
                if (stab) dmg = dmg * 15 / 10
                dmg = dmg * typePct / 100
            }
            else -> {
                dmg += 2
                dmg = dmg * r / 100
                if (stab) dmg = (dmg * 6144 + 2047) / 4096
                dmg = dmg * typePct / 100
                if (burn) dmg = (dmg * 2048 + 2047) / 4096
            }
        }
        return if (dmg == 0L) 1 else dmg.toInt()
    }
    return roll(85) to roll(100)
}

/** [min]..[max] HP as a share of the target's [maxHp], with whether it can finish the [hp] it has left. */
fun damageShare(min: Int, max: Int, hp: Int, maxHp: Int): DamageRange? {
    if (maxHp <= 0) return null
    val lo = (min * 100 / maxHp).coerceAtMost(100)
    val hi = ((max * 100 + maxHp - 1) / maxHp).coerceAtMost(100)
    val ko = if (hp > 0 && min >= hp) 2 else if (hp > 0 && max >= hp) 1 else 0
    return DamageRange(min, max, lo, hi, ko)
}

/** The generation whose damage steps the running game follows. */
internal fun damageGen(): Int = if (!activeGame.isDsGame) 3 else if (activeGame.isGen5) 5 else 4

/** [b]'s move [mv] on [foe] (both battlers as the battle has them), or null where it can't be worked out. */
internal fun battleDamage(b: BattleMon, mv: MoveView, typeId: Int, typePct: Int, foe: BattleMon): DamageRange? {
    val atkStats = b.stats ?: return null
    val defStats = foe.stats ?: return null
    val atkStages = b.statStages?.map { it - 6 } ?: return null
    val defStages = foe.statStages?.map { it - 6 } ?: return null
    if (b.level !in 1..100 || foe.maxHp <= 0) return null
    val stab = typeId != TYPE_NONE && (typeId == b.type1 || typeId == b.type2)
    // The same burn bit in Gen 3 and 4 (Gen 5's status isn't read: 0).
    val burned = (b.status1 and 0x10L) != 0L
    val (min, max) = damageRange(
        damageGen(), b.level, atkStats.toList(), atkStages, defStats.toList(), defStages,
        mv.power, moveKind(mv), stab, typePct, burned,
    ) ?: return null
    return damageShare(min, max, foe.hp, foe.maxHp)
}

package com.pokedaisy.app.companion.data

import java.util.Random

/**
 * SHINY ODDS in Gold, Silver and Crystal (the desktop's linux/shiny_gb.c does the same): Gen 2 has no personality, a
 * Pokémon is shiny by its DVs (hidden stats): Defense, Speed and Special 10, Attack 2, 3, 6, 7, 10, 11, 14 or 15.
 *
 * The game makes a wild foe in LoadEnemyMon, right after InitEnemyWildmon sets wBattleMode to 1 (pret's pokecrystal /
 * pokegold): it clears wEnemyMon, rolls its DVs, works its stats out from them and fills its HP. The battle's own shiny
 * check (the sparkle as it appears) and its colours come a second later, after the foe slides in. In between, a foe
 * picked at the chosen odds gets shiny DVs, with the Attack DV that keeps its gender (the Attack and Speed DVs against
 * the species' ratio, so a female of a 1-in-8 species can't be shiny, as in the real game, and is left alone), and its
 * stats and HP worked out again the game's way (CalcMonStatC, no stat experience). A caught one keeps its DVs, so it
 * stays shiny with the setting off.
 *
 * Left alone: the roaming beasts (their DVs are kept apart, in wRoamMon), a battle that is shiny already, UNOWN (its
 * letter is the DVs) and trainers' Pokémon. Retail Gold, Silver and Crystal in every language ([RETAIL]).
 */
object Gen2ShinyOdds {
    const val SPECIES = 251
    const val MON = 32
    private const val BASE_SIZE = 32
    private const val BASE_GENDER = 13
    private const val WILD_BATTLE = 1
    private const val BATTLETYPE_ROAMING = 5
    private const val BATTLETYPE_FORCESHINY = 7
    private const val UNOWN = 201
    /** Frames after the battle starts in which its foe is looked at (the sparkle comes about a second later). */
    private const val WINDOW = 40
    private const val M_DVS = 6
    private const val M_LEVEL = 13
    private const val M_HP = 16
    private const val M_MAXHP = 18

    /** The configs it works on: the retail carts, every language (their RAM is English's). */
    val RETAIL: Set<Gen2Config> by lazy {
        setOf(GEN2_CRYSTAL, GEN2_GOLD, GEN2_SILVER) + GEN2_CRYSTAL_EU + GEN2_GOLD_SILVER_EU
    }

    /** wBattleMode (wBattleType 3 bytes on), wEnemyMon, and each species' base HP .. SpDef and gender ratio. */
    class Target(val battleMode: Long, val enemyMon: Long, val base: Array<IntArray>) {
        val battleType: Long get() = battleMode + 3
    }

    /** [cfg]'s target on [rom], its base data checked (entry i is species i for all 251); null for any other game. */
    fun targetFor(cfg: Gen2Config?, rom: ByteArray?): Target? {
        cfg ?: return null
        rom ?: return null
        if (cfg !in RETAIL) return null
        val t = cfg.pokedex?.gen2 ?: return null
        if (t.baseDataSize != BASE_SIZE) return null
        val (bank, addr) = t.baseData
        return make(rom, if (bank == 0) addr else bank * 0x4000 + (addr - 0x4000), cfg.battleMode, cfg.enemyMon)
    }

    fun make(rom: ByteArray, baseData: Int, battleMode: Long, enemyMon: Long): Target? {
        if (baseData <= 0 || baseData.toLong() + SPECIES.toLong() * BASE_SIZE > rom.size) return null
        val base = Array(SPECIES + 1) { IntArray(7) }
        for (s in 1..SPECIES) {
            val e = baseData + (s - 1) * BASE_SIZE
            if (u8(rom, e) != s) return null
            for (i in 0 until 6) base[s][i] = u8(rom, e + 1 + i)
            base[s][6] = u8(rom, e + BASE_GENDER)
        }
        return Target(battleMode, enemyMon, base)
    }

    /** CheckShininess on the battle struct's two DV bytes (Atk shl 4 or Def, Spd shl 4 or Spc). */
    fun isShiny(dv0: Int, dv1: Int): Boolean = dv0 and 0x0F == 10 && dv1 == 0xAA && dv0 and 0x20 != 0

    /** GetGender: 1 male, 0 female, -1 genderless, for a species' [ratio]. */
    fun gender(dv0: Int, dv1: Int, ratio: Int): Int = when (ratio) {
        255 -> -1
        0 -> 1
        254 -> 0
        else -> if (ratio < ((dv0 and 0xF0) or (dv1 shr 4))) 1 else 0
    }

    /** Shiny DVs keeping the gender [dv0] / [dv1] have at [ratio], the Attack DV picked at random; null if none. */
    fun shinyDvs(dv0: Int, dv1: Int, ratio: Int, random: Random): Pair<Int, Int>? {
        val want = gender(dv0, dv1, ratio)
        val fits = listOf(2, 3, 6, 7, 10, 11, 14, 15).map { (it shl 4) or 10 }.filter { gender(it, 0xAA, ratio) == want }
        return if (fits.isEmpty()) null else fits[random.nextInt(fits.size)] to 0xAA
    }

    /** CalcMonStats without stat experience: max HP, Atk, Def, Spd, SpAtk, SpDef. */
    fun stats(base: IntArray, dv0: Int, dv1: Int, level: Int): IntArray {
        val atk = dv0 shr 4
        val def = dv0 and 15
        val spd = dv1 shr 4
        val spc = dv1 and 15
        val hp = ((atk and 1) shl 3) or ((def and 1) shl 2) or ((spd and 1) shl 1) or (spc and 1)
        val dv = intArrayOf(hp, atk, def, spd, spc, spc)
        return IntArray(6) { i -> ((base[i] + dv[i]) * 2 * level / 100 + if (i == 0) level + 10 else 5).coerceAtMost(999) }
    }

    class Roller(private val target: Target, private val random: Random = Random()) {
        private var wasOut = false
        private var window = 0
        private var settling: ByteArray? = null

        /** One frame: a new wild foe made shiny at 1 in [odds] ([ShinyOdds.NORMAL]: nothing). 1 = it was. */
        fun tick(odds: Int, read: (Long, Int) -> ByteArray, write: (Long, ByteArray) -> Boolean): Int {
            val mode = u8(read(target.battleMode, 1), 0)
            if (mode != WILD_BATTLE) {
                // Out of a battle: the next wild one gets looked at; a trainer's, or one on when the game was loaded, never.
                wasOut = mode == 0
                window = 0
                settling = null
                return 0
            }
            if (wasOut) {
                wasOut = false
                window = WINDOW
            }
            if (window <= 0) return 0
            window--
            val mon = read(target.enemyMon, MON)
            if (mon.size < MON || u8(mon, 0) == 0 || u8(mon, M_LEVEL) == 0) return 0
            // Decided on only once the same bytes are there two frames running (a frame can end mid-LoadEnemyMon).
            if (!mon.contentEquals(settling)) { settling = mon; return 0 }
            window = 0
            val species = u8(mon, 0)
            val level = u8(mon, M_LEVEL)
            val type = u8(read(target.battleType, 1), 0)
            if (type == BATTLETYPE_ROAMING || type == BATTLETYPE_FORCESHINY) return 0
            val dv0 = u8(mon, M_DVS)
            val dv1 = u8(mon, M_DVS + 1)
            if (species > SPECIES || species == UNOWN || level > 100 || be16(mon, M_HP) != be16(mon, M_MAXHP) || isShiny(dv0, dv1)) return 0
            val base = target.base[species]
            // The game's own stats from its own DVs: anything else means the struct isn't what this expects.
            val was = stats(base, dv0, dv1, level)
            for (i in 0 until 6) if (was[i] != be16(mon, M_MAXHP + 2 * i)) return 0
            val chance = ShinyOdds.rerollChance(odds, 8)
            if (chance <= 0.0 || random.nextDouble() >= chance) return 0
            val (n0, n1) = shinyDvs(dv0, dv1, base[6], random) ?: return 0
            val now = stats(base, n0, n1, level)
            if (!read(target.enemyMon, MON).contentEquals(mon)) return 0
            val hp = ByteArray(14)
            hp[0] = (now[0] shr 8).toByte(); hp[1] = now[0].toByte()
            for (i in 0 until 6) { hp[2 + 2 * i] = (now[i] shr 8).toByte(); hp[3 + 2 * i] = now[i].toByte() }
            write(target.enemyMon + M_DVS, byteArrayOf(n0.toByte(), n1.toByte()))
            write(target.enemyMon + M_HP, hp)
            return 1
        }
    }

    private fun u8(b: ByteArray, o: Int) = if (o < b.size) b[o].toInt() and 0xFF else 0
    private fun be16(b: ByteArray, o: Int) = (u8(b, o) shl 8) or u8(b, o + 1)
}

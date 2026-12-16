package com.pokedaisy.app.saveedit

import java.io.File

/**
 * EDIT SAVE for a GBA or DS game, the desktop's editor itself (linux/save_edit.c and linux/dsperate/save_edit_ds.cpp,
 * through [SaveEditNative]): Ruby to Emerald, FireRed / LeafGreen and the hacks the desktop opens, then Diamond / Pearl,
 * Platinum, HeartGold / SoulSilver, Black / White and Black 2 / White 2. Every change is checked against the game's own
 * tables, and refused with its reason (a String) when the game couldn't have it; a done change returns null. Nothing is
 * written until [build]'s bytes go through the app's checked write. The screens use this interface; the tests a fake
 * of it.
 */
interface SaveEditor {
    val title: String
    /** 3 for the GBA games, 4 for Diamond to SoulSilver, 5 for Black to White 2. */
    val generation: Int

    val money: Long
    val moneyMax: Long
    fun setMoney(value: Long): String?
    /** -1: the game keeps none. */
    val coins: Long
    fun setCoins(value: Long): String?

    val pockets: List<Pocket>
    /** [pocket]'s slots in order, an empty one as id 0. */
    fun items(pocket: Int): List<Stack>
    fun setItem(pocket: Int, slot: Int, id: Int, count: Int): String?
    fun itemMaxCount(pocket: Int, id: Int): Int
    /** The pocket [id] goes in: -1 when it never goes in the bag, [ANY_POCKET] when the game can't tell. */
    fun itemPocket(id: Int): Int

    val boxes: Int
    val boxSlots: Int
    /** The Pokemon in [box] ([PARTY] for the party), or null for an empty slot. */
    fun mon(box: Int, slot: Int): Mon?
    fun setMon(box: Int, slot: Int, mon: Mon): String?
    /** The party healed: how many were changed. */
    fun heal(): Int

    /** Names by id (null: not one this game has). */
    val speciesNames: List<String?>
    val moveNames: List<String?>
    val itemNames: List<String?>
    /** [species]' first and second ability (second null when it has one). */
    fun abilities(species: Int): Pair<String?, String?>
    /** The moves [species] may know at [level], or null when the game's lists aren't known. */
    fun learnable(species: Int, level: Int): Learnable?
    /** [species]' base stats in [STATS]' order, or null when the game's table isn't known. */
    fun baseStats(species: Int): List<Int>?
    /** The balls a Pokemon here can be in, in the order to offer them; empty when this game's ball isn't changed. */
    fun balls(): List<Int>
    /** A ball's name by its number ("?" when it isn't one). */
    fun ballName(ball: Int): String
    /** [species]' National Dex number, 0 when not known (a hack's own species). */
    fun national(species: Int): Int

    /** MOVE and COPY IT: the Gen 3 saves. */
    val moveReady: Boolean
    /** 1 a Pokemon or an egg, 0 empty, -1 a Bad Egg or unreadable. */
    fun slot(box: Int, slot: Int): Int
    val partyCount: Int
    fun move(fromBox: Int, fromSlot: Int, toBox: Int, toSlot: Int): String?
    fun copy(fromBox: Int, fromSlot: Int, toBox: Int, toSlot: Int): String?

    /** MAKE AN EGG and MAKE THE OTHER STARTERS: the retail games' tables are known. */
    val tablesReady: Boolean
    val eggSpecies: List<Int>
    fun finalEvolutions(species: Int): List<Int>
    fun sameLine(a: Int, b: Int): Boolean
    fun mixedMoves(species: Int): Boolean
    /** [species]' egg moves ([EggMoves.eggCount] of them, first) then its level-up moves. */
    fun eggMoves(species: Int): EggMoves
    fun eggDefaultMoves(species: Int): List<Int>
    fun makeEgg(box: Int, slot: Int, egg: Egg): String?
    /** The other two starters of [species]' generation at its stage, empty when it isn't a starter. */
    fun starterOthers(species: Int): List<Int>
    /** Made from the Pokemon at [box] / [slot] with [natures]: where each went, or why not. */
    fun makeStarters(box: Int, slot: Int, natures: List<Int>): Result<List<Pair<Int, Int>>>

    /** TRAINER (Gen 3). Hours, minutes, seconds, or null when not known. */
    val playTime: Triple<Int, Int, Int>?
    fun setPlayTime(hours: Int, minutes: Int, seconds: Int): Boolean
    /** The eight badges as bits, -1 when not known. */
    val badges: Int
    fun setBadges(mask: Int): Boolean
    /** 1 entered, 0 not yet, -1 not known. */
    val hallOfFame: Int
    val trainerName: String?
    /** -1 when not known. */
    fun dexCount(caught: Boolean): Int
    val dexNational: Boolean
    /** Every species seen and caught (all of them when [national]): how many are newly caught. */
    fun dexFill(national: Boolean): Int

    /** The changed save, whole, or throws with why it can't be. */
    fun build(): ByteArray
    /** The file as read back: null when it's what [build] gave, else why not. */
    fun verify(bytes: ByteArray): String?
    fun close()

    class Pocket(val name: String, val slots: Int, val locked: String?)
    data class Stack(val id: Int, val count: Int)
    /** [complete]: a retail game, so a move outside [moves] is refused. */
    data class Learnable(val moves: List<Int>, val complete: Boolean)
    data class EggMoves(val moves: List<Int>, val eggCount: Int)
    data class Egg(val species: Int, val nature: Int, val ivs: List<Int>, val moves: List<Int>, val shiny: Boolean) {
        internal fun ints(): IntArray = (listOf(species, nature) + ivs + moves + listOf(if (shiny) 1 else 0)).toIntArray()
    }

    /**
     * A Pokemon. [ivs] / [evs] in [STATS]' order. Where [extras] is set (Gen 3) [friendship], [ppUps] and [exp] (within
     * the level) are read and changed; where [origin] is set its [ot], [tid], [metGame] and [metLevel] are read (never
     * changed). [noIvs]: the game keeps none, so they stay 0. [ball]: the ball it was caught in (the games' own number,
     * [SaveEditor.ballName]), 0 when the game's isn't read; changed to one of [SaveEditor.balls].
     */
    data class Mon(
        val species: Int, val level: Int, val nature: Int, val held: Int, val ability: Int,
        val moves: List<Int>, val ivs: List<Int>, val evs: List<Int>, val shiny: Boolean, val egg: Boolean,
        val hp: Int, val maxHp: Int,
        val extras: Boolean = false, val friendship: Int = 0, val ppUps: List<Int> = listOf(0, 0, 0, 0), val exp: Long = 0,
        val origin: Boolean = false, val tid: Long = 0, val metGame: Int = 0, val metLevel: Int = 0, val noIvs: Boolean = false,
        val ball: Int = 0, val nick: String = "", val ot: String = "",
    ) {
        /** The 38 ints pk_saveedit_jni.cpp reads and writes, in its order. */
        internal fun ints(): IntArray = (listOf(species, level, nature, held, ability) + moves + ivs + evs +
            listOf(b(shiny), b(egg), hp, maxHp, b(extras), friendship) + ppUps +
            listOf(exp.toInt(), b(origin), tid.toInt(), metGame, metLevel, b(noIvs), ball)).toIntArray()

        companion object {
            const val INTS = 38
            private fun b(v: Boolean) = if (v) 1 else 0

            internal fun of(v: IntArray, nick: String, ot: String) = Mon(
                v[0], v[1], v[2], v[3], v[4], v.slice(5..8), v.slice(9..14), v.slice(15..20), v[21] != 0, v[22] != 0,
                v[23], v[24], v[25] != 0, v[26], v.slice(27..30), v[31].toLong(), v[32] != 0,
                v[33].toLong() and 0xFFFFFFFFL, v[34], v[35], v[36] != 0, v[37], nick, ot,
            )
        }
    }

    companion object {
        const val PARTY = -1
        const val PARTY_SLOTS = 6
        const val ANY_POCKET = -2
        const val EV_MAX = 252
        const val EV_TOTAL = 510
        const val IV_MAX = 31
        val STATS = listOf("HP", "Attack", "Defense", "Speed", "Sp. Atk", "Sp. Def")
    }
}

/** What [SaveEdit.open] found: the editor, or why the save can't be edited. */
sealed class SaveEditOpen {
    class Ok(val editor: SaveEditor) : SaveEditOpen()
    class Refused(val reason: String) : SaveEditOpen()
}

object SaveEdit {
    /** False when the library isn't in this build (a test run on the JVM). */
    val available: Boolean get() = SaveEditNative.available

    /** The game's 25 natures by id, as the desktop names them. */
    val natureNames: List<String> by lazy {
        if (available) SaveEditNative.nNatureNames().map { it.orEmpty() } else emptyList()
    }

    /**
     * [save] opened for the game in [rom] (a .gba or .nds file, not an archive: [com.pokedaisy.app.RomArchive.playable]
     * gives one). Blocking: it reads the game file.
     */
    fun open(save: File, rom: File): SaveEditOpen {
        if (!available) return SaveEditOpen.Refused("This build has no save editor")
        val why = arrayOfNulls<String>(1)
        val h = SaveEditNative.nOpen(save.absolutePath, rom.absolutePath, why)
        return if (h == 0L) SaveEditOpen.Refused(why[0] ?: "This save can't be read") else SaveEditOpen.Ok(NativeSaveEdit(h))
    }

    /** The game a Pokemon came from ([SaveEditor.Mon.metGame]), null when not known. */
    fun gameName(game: Int): String? = if (available) SaveEditNative.nGameName(game) else null
}

private class NativeSaveEdit(private var h: Long) : SaveEditor {
    private val n = SaveEditNative
    override val title: String = n.nTitle(h).orEmpty()
    override val generation: Int = n.nGeneration(h)

    override val money: Long get() = n.nMoney(h)
    override val moneyMax: Long = n.nMoneyMax(h)
    override fun setMoney(value: Long) = n.nSetMoney(h, value)
    override val coins: Long get() = n.nCoins(h)
    override fun setCoins(value: Long) = n.nSetCoins(h, value)

    override val pockets: List<SaveEditor.Pocket> = (0 until n.nPockets(h)).map {
        SaveEditor.Pocket(n.nPocketName(h, it).orEmpty(), n.nPocketSlots(h, it), n.nPocketLocked(h, it))
    }
    override fun items(pocket: Int): List<SaveEditor.Stack> {
        val v = n.nPocketItems(h, pocket)
        return List(v.size / 2) { SaveEditor.Stack(v[it * 2], v[it * 2 + 1]) }
    }
    override fun setItem(pocket: Int, slot: Int, id: Int, count: Int) = n.nSetItem(h, pocket, slot, id, count)
    override fun itemMaxCount(pocket: Int, id: Int) = n.nItemMaxCount(h, pocket, id)
    override fun itemPocket(id: Int) = n.nItemPocket(h, id)

    override val boxes: Int = n.nBoxes(h)
    override val boxSlots: Int = n.nBoxSlots(h)
    override fun mon(box: Int, slot: Int): SaveEditor.Mon? {
        val v = n.nMon(h, box, slot) ?: return null
        val text = n.nMonText(h, box, slot)
        return SaveEditor.Mon.of(v, text?.getOrNull(0).orEmpty(), text?.getOrNull(1).orEmpty())
    }
    override fun setMon(box: Int, slot: Int, mon: SaveEditor.Mon) = n.nSetMon(h, box, slot, mon.ints(), mon.nick)
    override fun heal() = n.nHeal(h)

    override val speciesNames: List<String?> by lazy { n.nSpeciesNames(h).toList() }
    override val moveNames: List<String?> by lazy { n.nMoveNames(h).toList() }
    override val itemNames: List<String?> by lazy { n.nItemNames(h).toList() }
    override fun abilities(species: Int): Pair<String?, String?> = n.nAbilities(h, species).let { it[0] to it[1] }
    override fun learnable(species: Int, level: Int): SaveEditor.Learnable? =
        n.nLearnable(h, species, level)?.let { SaveEditor.Learnable(it.dropLast(1), it.last() != 0) }
    override fun baseStats(species: Int): List<Int>? = n.nBaseStats(h, species)?.toList()
    override fun balls(): List<Int> = n.nBalls(h).toList()
    override fun ballName(ball: Int): String = n.nBallName(ball) ?: "?"
    override fun national(species: Int) = n.nNational(h, species)

    override val moveReady: Boolean = n.nMoveReady(h)
    override fun slot(box: Int, slot: Int) = n.nSlot(h, box, slot)
    override val partyCount: Int get() = n.nPartyCount(h)
    override fun move(fromBox: Int, fromSlot: Int, toBox: Int, toSlot: Int) = n.nMove(h, fromBox, fromSlot, toBox, toSlot)
    override fun copy(fromBox: Int, fromSlot: Int, toBox: Int, toSlot: Int) = n.nCopy(h, fromBox, fromSlot, toBox, toSlot)

    override val tablesReady: Boolean = n.nTablesReady(h)
    override val eggSpecies: List<Int> by lazy { n.nEggSpecies(h).toList() }
    override fun finalEvolutions(species: Int) = n.nFinalEvolutions(h, species).toList()
    override fun sameLine(a: Int, b: Int) = n.nSameLine(h, a, b)
    override fun mixedMoves(species: Int) = n.nMixedMoves(h, species)
    override fun eggMoves(species: Int): SaveEditor.EggMoves =
        n.nEggMoves(h, species).let { SaveEditor.EggMoves(it.dropLast(1), it.last()) }
    override fun eggDefaultMoves(species: Int) = n.nEggDefaultMoves(h, species).toList()
    override fun makeEgg(box: Int, slot: Int, egg: SaveEditor.Egg) = n.nMakeEgg(h, box, slot, egg.ints())
    override fun starterOthers(species: Int) = n.nStarterOthers(h, species).toList()
    override fun makeStarters(box: Int, slot: Int, natures: List<Int>): Result<List<Pair<Int, Int>>> {
        val why = arrayOfNulls<String>(1)
        val v = n.nMakeStarters(h, box, slot, natures.toIntArray(), why)
            ?: return Result.failure(IllegalStateException(why[0] ?: "refused"))
        return Result.success(listOf(v[0] to v[1], v[2] to v[3]))
    }

    override val playTime: Triple<Int, Int, Int>? get() = n.nPlayTime(h)?.let { Triple(it[0], it[1], it[2]) }
    override fun setPlayTime(hours: Int, minutes: Int, seconds: Int) = n.nSetPlayTime(h, hours, minutes, seconds)
    override val badges: Int get() = n.nBadges(h)
    override fun setBadges(mask: Int) = n.nSetBadges(h, mask)
    override val hallOfFame: Int get() = n.nHallOfFame(h)
    override val trainerName: String? get() = n.nTrainerName(h)
    override fun dexCount(caught: Boolean) = n.nDexCount(h, caught)
    override val dexNational: Boolean get() = n.nDexNational(h)
    override fun dexFill(national: Boolean) = n.nDexFill(h, national)

    override fun build(): ByteArray {
        val why = arrayOfNulls<String>(1)
        return n.nBuild(h, why) ?: error(why[0] ?: "The save couldn't be built")
    }
    override fun verify(bytes: ByteArray) = n.nVerify(h, bytes)
    override fun close() {
        if (h != 0L) n.nClose(h)
        h = 0L
    }
}

/** The JNI side of [SaveEditor] (app/src/main/cpp/pk_saveedit_jni.cpp). Handles are the native editor's address. */
internal object SaveEditNative {
    val available: Boolean by lazy { runCatching { System.loadLibrary("pk_saveedit") }.isSuccess }

    external fun nOpen(save: String, rom: String, why: Array<String?>): Long
    external fun nClose(h: Long)
    external fun nTitle(h: Long): String?
    external fun nGeneration(h: Long): Int
    external fun nMoney(h: Long): Long
    external fun nMoneyMax(h: Long): Long
    external fun nSetMoney(h: Long, v: Long): String?
    external fun nCoins(h: Long): Long
    external fun nSetCoins(h: Long, v: Long): String?
    external fun nPockets(h: Long): Int
    external fun nPocketName(h: Long, p: Int): String?
    external fun nPocketSlots(h: Long, p: Int): Int
    external fun nPocketLocked(h: Long, p: Int): String?
    external fun nPocketItems(h: Long, p: Int): IntArray
    external fun nSetItem(h: Long, p: Int, s: Int, id: Int, count: Int): String?
    external fun nItemMaxCount(h: Long, p: Int, id: Int): Int
    external fun nItemPocket(h: Long, id: Int): Int
    external fun nBoxes(h: Long): Int
    external fun nBoxSlots(h: Long): Int
    external fun nMon(h: Long, box: Int, slot: Int): IntArray?
    external fun nMonText(h: Long, box: Int, slot: Int): Array<String?>?
    external fun nSetMon(h: Long, box: Int, slot: Int, values: IntArray, nick: String?): String?
    external fun nHeal(h: Long): Int
    external fun nSpeciesNames(h: Long): Array<String?>
    external fun nMoveNames(h: Long): Array<String?>
    external fun nItemNames(h: Long): Array<String?>
    external fun nNatureNames(): Array<String?>
    external fun nAbilities(h: Long, species: Int): Array<String?>
    external fun nLearnable(h: Long, species: Int, level: Int): IntArray?
    external fun nBaseStats(h: Long, species: Int): IntArray?
    external fun nBalls(h: Long): IntArray
    external fun nBallName(ball: Int): String?
    external fun nNational(h: Long, species: Int): Int
    external fun nGameName(game: Int): String?
    external fun nMoveReady(h: Long): Boolean
    external fun nSlot(h: Long, box: Int, slot: Int): Int
    external fun nPartyCount(h: Long): Int
    external fun nMove(h: Long, fb: Int, fs: Int, tb: Int, ts: Int): String?
    external fun nCopy(h: Long, fb: Int, fs: Int, tb: Int, ts: Int): String?
    external fun nTablesReady(h: Long): Boolean
    external fun nEggSpecies(h: Long): IntArray
    external fun nFinalEvolutions(h: Long, species: Int): IntArray
    external fun nSameLine(h: Long, a: Int, b: Int): Boolean
    external fun nMixedMoves(h: Long, species: Int): Boolean
    external fun nEggMoves(h: Long, species: Int): IntArray
    external fun nEggDefaultMoves(h: Long, species: Int): IntArray
    external fun nMakeEgg(h: Long, box: Int, slot: Int, values: IntArray): String?
    external fun nStarterOthers(h: Long, species: Int): IntArray
    external fun nMakeStarters(h: Long, box: Int, slot: Int, natures: IntArray, why: Array<String?>): IntArray?
    external fun nPlayTime(h: Long): IntArray?
    external fun nSetPlayTime(h: Long, hh: Int, mm: Int, ss: Int): Boolean
    external fun nBadges(h: Long): Int
    external fun nSetBadges(h: Long, mask: Int): Boolean
    external fun nHallOfFame(h: Long): Int
    external fun nTrainerName(h: Long): String?
    external fun nDexCount(h: Long, caught: Boolean): Int
    external fun nDexNational(h: Long): Boolean
    external fun nDexFill(h: Long, national: Boolean): Int
    external fun nBuild(h: Long, why: Array<String?>): ByteArray?
    external fun nVerify(h: Long, bytes: ByteArray): String?
}

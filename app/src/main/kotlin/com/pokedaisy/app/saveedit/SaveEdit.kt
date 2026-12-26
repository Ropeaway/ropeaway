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
interface SaveEditor : MoveSource {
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
    override val moveNames: List<String?>
    val itemNames: List<String?>
    /** [species]' first and second ability (second null when it has one). */
    fun abilities(species: Int): Pair<String?, String?>
    /** The moves [species] may know at [level], or null when the game's lists aren't known. */
    fun learnable(species: Int, level: Int): Learnable?
    /** The moves of [mon] (being changed, in [box] / [slot]) the game won't take; the ones it knew already are fine. */
    fun moveProblems(box: Int, slot: Int, mon: Mon): List<MoveProblem> = emptyList()
    /** KEEP THE REST: [mon] with those moves gone back to the ones it knew. */
    fun keepRest(box: Int, slot: Int, mon: Mon): Mon = mon
    /** CONTEST STATS: how near [mon] (being changed, in [box] / [slot]) is to evolving by its beauty. */
    fun contest(box: Int, slot: Int, mon: Mon): ContestInfo = ContestInfo(ContestInfo.NONE, 0)
    /** [species]' base stats in [STATS]' order, or null when the game's table isn't known. */
    fun baseStats(species: Int): List<Int>?
    /** The balls a Pokemon here can be in, in the order to offer them; empty when this game's ball isn't changed. */
    fun balls(): List<Int>
    /** A ball's name by its number ("?" when it isn't one). */
    fun ballName(ball: Int): String
    /** [species]' National Dex number, 0 when not known (a hack's own species). */
    fun national(species: Int): Int

    /** LEGALITY: what about [mon] (being changed, in [box] / [slot]) the game couldn't have made; empty = LEGAL. */
    fun legality(box: Int, slot: Int, mon: Mon): List<Issue>
    /** [mon] with the issue at [which] put right (-1: every one that can be). */
    fun legalFix(box: Int, slot: Int, mon: Mon, which: Int): Mon
    /** PRESETS and PASTE SET: set [which] of [Presets] (-1: the one [Presets.paste] read) filled into [mon], its [parts]
     *  ([Presets.PART_ALL] and the rest) kept; null when there's no such set. */
    fun fillSet(box: Int, slot: Int, mon: Mon, which: Int, parts: Int): Filled?
    /** COPY AS SHOWDOWN: [mon] as Showdown writes a set. */
    fun showdown(box: Int, slot: Int, mon: Mon): String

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

    /** [hard]: the game couldn't have it (else it's worth a look: an event's move); [fixable]: [legalFix] puts it right. */
    data class Issue(val text: String, val hard: Boolean, val fixable: Boolean)
    /** A set filled in: the Pokemon, what this game couldn't take of it (its moves in [bad], anything else in [notes]),
     * how much was filled and how many moves the set has. */
    data class Filled(val mon: Mon, val notes: List<String>, val filled: Int, val bad: List<MoveProblem> = emptyList(), val moves: Int = 0)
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
     * [SaveEditor.ballName]), 0 when the game's isn't read; changed to one of [SaveEditor.balls]. [contest]: the contest
     * stats and sheen in [ContestInfo.NAMES]' order, empty when the game's records keep none.
     */
    data class Mon(
        val species: Int, val level: Int, val nature: Int, val held: Int, val ability: Int,
        val moves: List<Int>, val ivs: List<Int>, val evs: List<Int>, val shiny: Boolean, val egg: Boolean,
        val hp: Int, val maxHp: Int,
        val extras: Boolean = false, val friendship: Int = 0, val ppUps: List<Int> = listOf(0, 0, 0, 0), val exp: Long = 0,
        val origin: Boolean = false, val tid: Long = 0, val metGame: Int = 0, val metLevel: Int = 0, val noIvs: Boolean = false,
        val ball: Int = 0, val nick: String = "", val ot: String = "", val contest: List<Int> = emptyList(),
    ) {
        /** The 45 ints pk_saveedit_jni.cpp reads and writes, in its order. */
        internal fun ints(): IntArray = (listOf(species, level, nature, held, ability) + moves + ivs + evs +
            listOf(b(shiny), b(egg), hp, maxHp, b(extras), friendship) + ppUps +
            listOf(exp.toInt(), b(origin), tid.toInt(), metGame, metLevel, b(noIvs), ball, b(contest.isNotEmpty())) +
            contest.ifEmpty { List(ContestInfo.NAMES.size) { 0 } }).toIntArray()

        companion object {
            const val INTS = 45
            private fun b(v: Boolean) = if (v) 1 else 0

            internal fun of(v: IntArray, nick: String, ot: String) = Mon(
                v[0], v[1], v[2], v[3], v[4], v.slice(5..8), v.slice(9..14), v.slice(15..20), v[21] != 0, v[22] != 0,
                v[23], v[24], v[25] != 0, v[26], v.slice(27..30), v[31].toLong(), v[32] != 0,
                v[33].toLong() and 0xFFFFFFFFL, v[34], v[35], v[36] != 0, v[37], nick, ot,
                if (v[38] != 0) v.slice(39..44) else emptyList(),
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
    override fun learnList(species: Int, level: Int) = MoveList.of(n.nLearnList(h, species, level))
    override fun moveInfo(move: Int) = MoveInfo.of(n.nMoveInfo(h, move))
    override fun moveProblems(box: Int, slot: Int, mon: SaveEditor.Mon) =
        n.nMoveProblems(h, box, slot, mon.ints())?.map { MoveProblem.of(it) }.orEmpty()
    override fun keepRest(box: Int, slot: Int, mon: SaveEditor.Mon) =
        n.nKeepRest(h, box, slot, mon.ints())?.let { mon.copy(moves = it.slice(0..3), ppUps = it.slice(4..7)) } ?: mon
    override fun contest(box: Int, slot: Int, mon: SaveEditor.Mon) = ContestInfo.of(n.nContest(h, box, slot, mon.ints()))
    override fun baseStats(species: Int): List<Int>? = n.nBaseStats(h, species)?.toList()
    override fun balls(): List<Int> = n.nBalls(h).toList()
    override fun ballName(ball: Int): String = n.nBallName(ball) ?: "?"
    override fun national(species: Int) = n.nNational(h, species)

    private fun back(out: Array<Any?>?, was: SaveEditor.Mon): SaveEditor.Mon? =
        out?.let { SaveEditor.Mon.of(it[0] as IntArray, it[1] as String? ?: was.nick, was.ot) }
    override fun legality(box: Int, slot: Int, mon: SaveEditor.Mon): List<SaveEditor.Issue> {
        val out = n.nLegality(h, box, slot, mon.ints(), mon.nick) ?: return emptyList()
        @Suppress("UNCHECKED_CAST") val text = out[0] as Array<String?>
        val flags = out[1] as IntArray
        return text.indices.map { SaveEditor.Issue(text[it].orEmpty(), flags[it] and 1 != 0, flags[it] and 2 != 0) }
    }
    override fun legalFix(box: Int, slot: Int, mon: SaveEditor.Mon, which: Int) =
        back(n.nLegalFix(h, box, slot, mon.ints(), mon.nick, which), mon) ?: mon
    override fun fillSet(box: Int, slot: Int, mon: SaveEditor.Mon, which: Int, parts: Int): SaveEditor.Filled? {
        val out = n.nPresetApply(h, box, slot, mon.ints(), mon.nick, which, parts) ?: return null
        @Suppress("UNCHECKED_CAST") val notes = (out[2] as Array<String?>).map { it.orEmpty() }
        @Suppress("UNCHECKED_CAST") val bad = (out[4] as Array<String?>).map { MoveProblem.ofSet(it) }
        val counts = out[3] as IntArray
        return SaveEditor.Filled(back(out, mon) ?: mon, notes.filterIndexed { i, _ -> bad[i] == null }, counts[0], bad.filterNotNull(), counts[1])
    }
    override fun showdown(box: Int, slot: Int, mon: SaveEditor.Mon) = n.nPresetExport(h, box, slot, mon.ints(), mon.nick).orEmpty()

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

/**
 * EDIT SAVE's STATS (linux/stat_tools.c): stats worked out as Gen 3 and later do, the natures' +/-, the quick EV roles
 * and the natures worth suggesting; and Hidden Power by the IVs (linux/presets.c). Stats in [SaveEditor.STATS]' order.
 */
object StatTools {
    private val n = SaveEditNative
    fun natureEffect(nature: Int): String = if (SaveEdit.available) n.nNatureEffect(nature).orEmpty() else ""
    /** The stat (1 to 5) [nature] raises / lowers, 0 for a neutral one. */
    fun natureUp(nature: Int) = n.nNatureUp(nature)
    fun natureDown(nature: Int) = n.nNatureDown(nature)
    class Stats(val now: List<Int>, val least: List<Int>, val most: List<Int>)
    fun stats(base: List<Int>, ivs: List<Int>, evs: List<Int>, level: Int, nature: Int): Stats {
        val v = n.nStats(base.toIntArray(), ivs.toIntArray(), evs.toIntArray(), level, nature) ?: IntArray(18)
        return Stats(v.slice(0..5), v.slice(6..11), v.slice(12..17))
    }
    val roleNames: List<String> by lazy { if (SaveEdit.available) n.nRoleNames().map { it.orEmpty() } else emptyList() }
    /** TRICK ROOM's role: PERFECT keeps its Speed IV at 0. */
    const val ROLE_TRICK_ROOM = 7
    /** [role]'s EVs for [base] and the nature it suggests. */
    fun roleSpread(role: Int, base: List<Int>): Pair<List<Int>, Int> =
        (n.nRoleSpread(role, base.toIntArray()) ?: IntArray(7)).let { it.slice(0..5) to it[6] }
    fun spreadText(evs: List<Int>): String = n.nSpreadText(evs.toIntArray()).orEmpty()
    fun bestRole(base: List<Int>) = n.nBestRole(base.toIntArray())
    /** Up to 3 natures for [base], each with whether it came from the sets ([counts]: each nature's uses in them). */
    fun recommend(base: List<Int>, counts: List<Int>): List<Pair<Int, Boolean>> {
        val v = n.nRecommend(base.toIntArray(), counts.toIntArray()) ?: return emptyList()
        val k = v.size / 2
        return List(k) { v[it] to (v[k + it] != 0) }
    }
    fun ingameNatures(base: List<Int>, mixed: Boolean): List<Int> = n.nIngameNatures(base.toIntArray(), mixed)?.toList().orEmpty()
    fun hiddenPowerType(ivs: List<Int>) = n.nHpType(ivs.toIntArray())
    fun hiddenPowerPower(ivs: List<Int>) = n.nHpPower(ivs.toIntArray())
    fun hiddenPowerName(type: Int): String = n.nHpTypeName(type).orEmpty()
    /** [ivs] moved one point a stat at most to give Hidden Power [type]. */
    fun hiddenPowerSet(ivs: List<Int>, type: Int): List<Int> = n.nHpSet(ivs.toIntArray(), type)?.toList() ?: ivs
}

/**
 * EDIT SAVE's PRESETS (linux/presets.c): the battle sets in the app's presets folder (GET SETS downloads Smogon's, IMPORT
 * SETS adds the player's own), as the desktop keeps them in its data folder. Blocking: off the UI thread.
 */
object Presets {
    const val PART_NATURE = 1
    const val PART_IVS = 2
    const val PART_EVS = 4
    const val PART_MOVES = 8
    const val PART_ITEM = 16
    const val PART_ABILITY = 32
    const val PART_ALL = 63
    const val PART_STATS = PART_NATURE or PART_IVS or PART_EVS

    /** A loaded set, as the PRESETS list shows it. */
    data class Set(val index: Int, val gen: Int, val format: String, val name: String, val item: String, val nature: String)

    private val n = SaveEditNative
    @Volatile private var loaded: List<Set>? = null
    /** The sets if they've been read, without reading them (the UI thread's). */
    val loadedNow: List<Set>? get() = loaded

    fun folder(filesDir: File) = File(filesDir, "presets")

    /** The sets, read from [dir] the first time (or again with [reload]). */
    fun all(dir: File, reload: Boolean = false): List<Set> {
        if (!SaveEdit.available) return emptyList()
        loaded?.takeIf { !reload }?.let { return it }
        synchronized(this) {
            loaded?.takeIf { !reload }?.let { return it }
            n.nPresetsLoad(dir.absolutePath)
            val v = n.nPresetsInfo()
            val gens = v[0] as IntArray
            @Suppress("UNCHECKED_CAST") val col = { k: Int -> (v[k] as Array<String?>) }
            val (formats, names, items, natures) = listOf(col(1), col(2), col(3), col(4))
            return List(gens.size) { Set(it, gens[it], formats[it].orEmpty(), names[it].orEmpty(), items[it].orEmpty(), natures[it].orEmpty()) }
                .also { loaded = it }
        }
    }
    /** The sets for the species named [species] (a form's count for its base species). */
    fun forSpecies(dir: File, species: String): List<Set> {
        val sets = all(dir)
        return if (species.isEmpty()) emptyList() else n.nPresetsFor(species).map { sets[it] }
    }
    /** GET SETS: what happened. The sets are read again after. */
    fun fetch(dir: File): String {
        if (!SaveEdit.available) return ""
        dir.mkdirs()
        return n.nPresetsFetch(dir.absolutePath).orEmpty().also { all(dir, reload = true) }
    }
    /** IMPORT SETS from [file] (named as the player's file was): what happened. */
    fun import(file: File, dir: File): String {
        if (!SaveEdit.available) return ""
        dir.mkdirs()
        return n.nPresetsImport(file.absolutePath, dir.absolutePath).orEmpty().also { all(dir, reload = true) }
    }
    /** PASTE SET: [text]'s first set kept for [SaveEditor.fillSet]'s -1; false when it holds none. */
    fun paste(text: String, gen: Int): Boolean = SaveEdit.available && n.nPresetsPaste(text, gen) > 0
}

/** The JNI side of [SaveEditor] (app/src/main/cpp/pk_saveedit_jni.cpp). Handles are the native editor's address. */
internal object SaveEditNative {
    /** presets.c's http_get: GET SETS' downloads (an https URL, at most [max] bytes), null on any failure. */
    @JvmStatic
    fun httpGet(url: String, max: Int): ByteArray? = runCatching {
        if (!url.startsWith("https://")) return null
        val c = java.net.URL(url).openConnection() as java.net.HttpURLConnection
        c.connectTimeout = 15_000
        c.readTimeout = 30_000
        c.instanceFollowRedirects = true
        try {
            if (c.responseCode != 200) return null
            c.inputStream.use { input ->
                val out = java.io.ByteArrayOutputStream()
                val buf = ByteArray(64 * 1024)
                while (true) {
                    val k = input.read(buf)
                    if (k < 0) break
                    out.write(buf, 0, k)
                    if (out.size() > max) return null
                }
                out.toByteArray()
            }
        } finally { c.disconnect() }
    }.getOrNull()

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
    external fun nLearnList(h: Long, species: Int, level: Int): IntArray?
    external fun nMoveInfo(h: Long, move: Int): String?
    external fun nMoveProblems(h: Long, box: Int, slot: Int, values: IntArray): Array<String>?
    external fun nKeepRest(h: Long, box: Int, slot: Int, values: IntArray): IntArray?
    external fun nContest(h: Long, box: Int, slot: Int, values: IntArray): IntArray?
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
    external fun nLegality(h: Long, box: Int, slot: Int, values: IntArray, nick: String?): Array<Any?>?
    external fun nLegalFix(h: Long, box: Int, slot: Int, values: IntArray, nick: String?, which: Int): Array<Any?>?
    external fun nNatureEffect(nature: Int): String?
    external fun nNatureUp(nature: Int): Int
    external fun nNatureDown(nature: Int): Int
    external fun nStats(base: IntArray, ivs: IntArray, evs: IntArray, level: Int, nature: Int): IntArray?
    external fun nRoleNames(): Array<String?>
    external fun nRoleSpread(role: Int, base: IntArray): IntArray?
    external fun nSpreadText(evs: IntArray): String?
    external fun nBestRole(base: IntArray): Int
    external fun nRecommend(base: IntArray, counts: IntArray): IntArray?
    external fun nIngameNatures(base: IntArray, mixed: Boolean): IntArray?
    external fun nHpType(ivs: IntArray): Int
    external fun nHpPower(ivs: IntArray): Int
    external fun nHpTypeName(type: Int): String?
    external fun nHpSet(ivs: IntArray, type: Int): IntArray?
    external fun nPresetsLoad(dir: String): Int
    external fun nPresetsFetch(dir: String): String?
    external fun nPresetsImport(file: String, dir: String): String?
    external fun nPresetsInfo(): Array<Any?>
    external fun nPresetsFor(species: String): IntArray
    external fun nPresetsPaste(text: String, gen: Int): Int
    external fun nPresetApply(h: Long, box: Int, slot: Int, values: IntArray, nick: String?, which: Int, parts: Int): Array<Any?>?
    external fun nPresetExport(h: Long, box: Int, slot: Int, values: IntArray, nick: String?): String?
}

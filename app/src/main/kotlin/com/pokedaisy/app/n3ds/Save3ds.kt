package com.pokedaisy.app.n3ds

import com.pokedaisy.app.saveedit.ContestInfo
import com.pokedaisy.app.saveedit.MoveInfo
import com.pokedaisy.app.saveedit.MoveList
import com.pokedaisy.app.saveedit.MoveProblem
import com.pokedaisy.app.saveedit.MoveSource
import java.io.File

/**
 * SAVE EDITOR for a 3DS game: X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon and Ultra Sun / Ultra Moon (and the hacks
 * that keep their save). The editing itself is the desktop's (linux/n3ds/save_edit_3ds.cpp, through [Save3dsNative]):
 * every change is checked against the cart's own tables, the block CRCs are written again, Sun on are signed again, and
 * [build] checks the whole file before it's handed back. The screens use this interface; the tests a fake of it.
 */
interface Save3dsEditor : MoveSource {
    val title: String
    /** 6 (X to Alpha Sapphire) or 7 (Sun to Ultra Moon). */
    val generation: Int
    val money: Long
    val moneyMax: Long
    /** Null when done, else why not (and nothing changed). */
    fun setMoney(value: Long): String?
    val pockets: List<Pocket>
    /** [pocket]'s slots in order, an empty one as id 0. */
    fun items(pocket: Int): List<Stack>
    fun setItem(pocket: Int, slot: Int, id: Int, count: Int): String?
    /** The most of [id] [pocket] holds in one slot. */
    fun itemMaxCount(pocket: Int, id: Int): Int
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
    /** The moves of [mon] (being changed, in [box] / [slot]) the game won't take; the ones it knew already are fine. */
    fun moveProblems(box: Int, slot: Int, mon: Mon): List<MoveProblem> = emptyList()
    /** KEEP THE REST: [mon] with those moves gone back to the ones it knew. */
    fun keepRest(box: Int, slot: Int, mon: Mon): Mon = mon
    /** The changed save, whole, or throws with why it can't be. */
    fun build(): ByteArray
    /** The file as read back: null when it's what [build] gave, else why not. */
    fun verify(bytes: ByteArray): String?
    /** CONTEST STATS: how near [mon] (being changed, in [box] / [slot]) is to evolving by its beauty. */
    fun contest(box: Int, slot: Int, mon: Mon): ContestInfo = ContestInfo(ContestInfo.NONE, 0)
    fun close()

    class Pocket(val name: String, val slots: Int, val locked: String?)
    data class Stack(val id: Int, val count: Int)

    /** A Pokemon: the fields the editor changes. [ivs] / [evs] in HP, Attack, Defense, Speed, Sp. Atk, Sp. Def; [contest] in
     * [ContestInfo.NAMES]' order. */
    data class Mon(
        val species: Int, val level: Int, val nature: Int, val held: Int, val ability: Int,
        val moves: List<Int>, val ivs: List<Int>, val evs: List<Int>, val shiny: Boolean, val egg: Boolean,
        val hp: Int, val maxHp: Int, val nick: String, val contest: List<Int> = List(6) { 0 },
    ) {
        internal fun ints(): IntArray = (listOf(species, level, nature, held, ability) + moves + ivs + evs +
            listOf(if (shiny) 1 else 0, if (egg) 1 else 0, hp, maxHp) + contest).toIntArray()

        companion object {
            internal fun of(v: IntArray, nick: String) = Mon(
                v[0], v[1], v[2], v[3], v[4], v.slice(5..8), v.slice(9..14), v.slice(15..20), v[21] != 0, v[22] != 0,
                v[23], v[24], nick, v.slice(25..30),
            )
        }
    }

    companion object {
        const val PARTY = -1
        const val PARTY_SLOTS = 6
        const val EV_MAX = 252
        const val EV_TOTAL = 510
        val NATURES = listOf(
            "Hardy", "Lonely", "Brave", "Adamant", "Naughty", "Bold", "Docile", "Relaxed", "Impish", "Lax",
            "Timid", "Hasty", "Serious", "Jolly", "Naive", "Modest", "Mild", "Quiet", "Bashful", "Rash",
            "Calm", "Gentle", "Sassy", "Careful", "Quirky",
        )
        val STATS = listOf("HP", "Attack", "Defense", "Speed", "Sp. Atk", "Sp. Def")
    }
}

/** What [Save3ds.open] found: the editor, or why the save can't be edited. */
sealed class Save3dsOpen {
    class Ok(val editor: Save3dsEditor) : Save3dsOpen()
    class Refused(val reason: String) : Save3dsOpen()
}

object Save3ds {
    /** Whether [rom] is a 3DS cart whose save the editor may read: decrypted, and a game whose save is handed over. */
    fun editable(rom: File): Boolean {
        if (!N3dsCart.isCartName(rom)) return false
        val h = N3dsCart.header(rom) ?: return false
        return h.decrypted && Save3dsNative.available && N3dsCart.mainSize(h.titleId) > 0
    }

    /** [save] (the cart's `main`, as kept beside the game) opened with [cart]'s tables. Blocking: it reads the cart. */
    fun open(save: ByteArray, cart: File): Save3dsOpen {
        val why = arrayOfNulls<String>(1)
        val h = Save3dsNative.nOpen(save, cart.absolutePath, why)
        return if (h == 0L) Save3dsOpen.Refused(why[0] ?: "This save can't be read") else Save3dsOpen.Ok(NativeSave3ds(h))
    }
}

private class NativeSave3ds(private var h: Long) : Save3dsEditor {
    private val n = Save3dsNative
    override val title: String = n.nTitle(h).orEmpty()
    override val generation: Int = n.nGeneration(h)
    override val money: Long get() = n.nMoney(h)
    override val moneyMax: Long = n.nMoneyMax(h)
    override fun setMoney(value: Long) = n.nSetMoney(h, value)
    override val pockets: List<Save3dsEditor.Pocket> = (0 until n.nPockets(h)).map {
        Save3dsEditor.Pocket(n.nPocketName(h, it).orEmpty(), n.nPocketSlots(h, it), n.nPocketLocked(h, it))
    }
    override fun items(pocket: Int): List<Save3dsEditor.Stack> {
        val v = n.nPocketItems(h, pocket)
        return List(v.size / 2) { Save3dsEditor.Stack(v[it * 2], v[it * 2 + 1]) }
    }
    override fun setItem(pocket: Int, slot: Int, id: Int, count: Int) = n.nSetItem(h, pocket, slot, id, count)
    override fun itemMaxCount(pocket: Int, id: Int) = n.nItemMaxCount(h, pocket, id)
    override val boxes: Int = n.nBoxes(h)
    override val boxSlots: Int = n.nBoxSlots(h)
    override fun mon(box: Int, slot: Int): Save3dsEditor.Mon? =
        n.nMon(h, box, slot)?.let { Save3dsEditor.Mon.of(it, n.nMonName(h, box, slot).orEmpty()) }
    override fun setMon(box: Int, slot: Int, mon: Save3dsEditor.Mon) = n.nSetMon(h, box, slot, mon.ints())
    override fun heal() = n.nHeal(h)
    override val speciesNames: List<String?> by lazy { n.nSpeciesNames(h).toList() }
    override val moveNames: List<String?> by lazy { n.nMoveNames(h).toList() }
    override val itemNames: List<String?> by lazy { n.nItemNames(h).toList() }
    override fun abilities(species: Int): Pair<String?, String?> = n.nAbilities(h, species).let { it[0] to it[1] }
    override fun learnList(species: Int, level: Int) = MoveList.of(n.nLearnList(h, species, level))
    override fun moveInfo(move: Int) = MoveInfo.of(n.nMoveInfo(h, move))
    override fun moveProblems(box: Int, slot: Int, mon: Save3dsEditor.Mon) =
        n.nMoveProblems(h, box, slot, mon.ints())?.map { MoveProblem.of(it) }.orEmpty()
    override fun contest(box: Int, slot: Int, mon: Save3dsEditor.Mon) = ContestInfo.of(n.nContest(h, box, slot, mon.ints()))
    override fun keepRest(box: Int, slot: Int, mon: Save3dsEditor.Mon) =
        n.nKeepRest(h, box, slot, mon.ints())?.let { mon.copy(moves = it.slice(0..3)) } ?: mon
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

/** The JNI side of [Save3dsEditor] (app/src/main/cpp/pk_save3ds_jni.cpp). Handles are the native editor's address. */
internal object Save3dsNative {
    /** False when the library isn't in this build (a test run on the JVM). */
    val available: Boolean by lazy { runCatching { System.loadLibrary("pk_save3ds") }.isSuccess }

    external fun nOpen(save: ByteArray, cart: String, why: Array<String?>): Long
    external fun nClose(h: Long)
    external fun nTitle(h: Long): String?
    external fun nGeneration(h: Long): Int
    external fun nMoney(h: Long): Long
    external fun nMoneyMax(h: Long): Long
    external fun nSetMoney(h: Long, v: Long): String?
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
    external fun nMonName(h: Long, box: Int, slot: Int): String?
    external fun nSetMon(h: Long, box: Int, slot: Int, values: IntArray): String?
    external fun nContest(h: Long, box: Int, slot: Int, values: IntArray): IntArray?
    external fun nHeal(h: Long): Int
    external fun nSpeciesNames(h: Long): Array<String?>
    external fun nMoveNames(h: Long): Array<String?>
    external fun nItemNames(h: Long): Array<String?>
    external fun nAbilities(h: Long, species: Int): Array<String?>
    external fun nLearnList(h: Long, species: Int, level: Int): IntArray?
    external fun nMoveInfo(h: Long, move: Int): String?
    external fun nMoveProblems(h: Long, box: Int, slot: Int, values: IntArray): Array<String>?
    external fun nKeepRest(h: Long, box: Int, slot: Int, values: IntArray): IntArray?
    external fun nBuild(h: Long, why: Array<String?>): ByteArray?
    external fun nVerify(h: Long, bytes: ByteArray): String?
}

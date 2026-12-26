package com.pokedaisy.app.saveedit

/**
 * What EDIT SAVE's MOVES page needs of an editor ([SaveEditor], n3ds/Save3dsEditor): what a Pokemon learns and when, and
 * which of its moves the game won't take. The rules are the desktop's (linux/move_picks.c, app/src/main/cpp/pk_moves_jni.h).
 */
interface MoveSource {
    /** Names by id (null: not one this game has). */
    val moveNames: List<String?>
    /** What [species] learns, the moves it can have by [level] first; null when the game has no list to read. */
    fun learnList(species: Int, level: Int): MoveList? = null
    /** [move]'s type, power and PP, null when not known. */
    fun moveInfo(move: Int): MoveInfo? = null
}

/** [missing]: the kinds of move the game's list can't tell ([MISS]); 0: the list is whole. */
class MoveList(val moves: List<Learn>, val missing: Int) {
    /** [how]: [LEVEL], [TM]...; [level] when it's learnt by level; [number] a machine's. */
    data class Learn(val move: Int, val how: Int, val level: Int, val number: Int)

    companion object {
        const val LEVEL = 0
        const val TM = 1
        const val HM = 2
        const val TUTOR = 3
        const val EGG = 4
        const val SKETCH = 5
        /** [missing]'s bits, in order. */
        val MISS = listOf("TM", "move tutor", "egg", "earlier stage's", "other form's")

        internal fun of(v: IntArray?): MoveList? =
            v?.let { MoveList(List((it.size - 1) / 4) { i -> Learn(it[4 * i + 1], it[4 * i + 2], it[4 * i + 3], it[4 * i + 4]) }, it[0]) }
    }
}

/** [power] 1 or less: no set damage. */
data class MoveInfo(val type: String, val power: Int, val pp: Int) {
    companion object {
        internal fun of(s: String?): MoveInfo? = s?.split('|', limit = 3)?.let { MoveInfo(it[2], it[0].toInt(), it[1].toInt()) }
    }
}

/** A move that can't be used, by [name], and [why]; [level] when it's learnt later. */
data class MoveProblem(val name: String, val why: Int, val level: Int, val slot: Int = 0) {
    companion object {
        const val NOT_HERE = 1
        const val LATER = 2
        const val NEVER = 3
        const val NO_PP = 4

        /** "slot|why|level|name". */
        internal fun of(s: String) = s.split('|', limit = 4).let { MoveProblem(it[3], it[1].toInt(), it[2].toInt(), it[0].toInt()) }
        /** "why|level|name" of a set's move, null for "". */
        internal fun ofSet(s: String?): MoveProblem? = s?.takeIf { it.isNotEmpty() }?.let { of("0|$it") }
    }
}

/** [moves] with [slot] set to [id] (0 empties it): no gap before it, the ones after an emptied slot closing up; [ppUps]
 * go along, a new move starting with none. */
internal fun withMove(moves: List<Int>, ppUps: List<Int>, slot: Int, id: Int): Pair<List<Int>, List<Int>> {
    val pairs = moves.zip(ppUps).toMutableList()
    if (pairs[slot].first != id) pairs[slot] = id to 0
    val kept = pairs.filter { it.first != 0 }
    return List(4) { kept.getOrNull(it)?.first ?: 0 } to List(4) { kept.getOrNull(it)?.second ?: 0 }
}

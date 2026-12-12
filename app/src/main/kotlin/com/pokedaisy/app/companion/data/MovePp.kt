package com.pokedaisy.app.companion.data

/**
 * Low PP, as the desktop host colours it in a summary's moves (3ds/core/pd_tables.c `pd_move_low_pp`): [EMPTY] at 0 PP,
 * [LOW] at a quarter of the move's base PP or less (at least 1), or at 2 or less where its base PP isn't known (a Game
 * Boy or DS game, a hack with its own moves). Base PP is the Gen 3 games' gBattleMoves, by move id.
 */
object MovePp {
    const val NONE = 0
    const val LOW = 1
    const val EMPTY = 2

    /** Orange (low) and red (empty), the desktop's, with their shadows. */
    const val LOW_COLOR = 0xFFF09020L
    const val LOW_SHADOW = 0xFF804810L
    const val EMPTY_COLOR = 0xFFE83838L
    const val EMPTY_SHADOW = 0xFF801818L

    private val BASE = intArrayOf(
    0, 35, 25, 10, 15, 20, 20, 15, 15, 15, 35, 30, 5, 10, 30, 30, 35, 35, 20, 15, 20, 20, 10, 20, 30, 5, 25, 15, 15,
    15, 25, 20, 5, 35, 15, 20, 20, 20, 15, 30, 35, 20, 20, 30, 25, 40, 20, 15, 20, 20, 20, 30, 25, 15, 30, 25, 5,
    15, 10, 5, 20, 20, 20, 5, 35, 20, 25, 20, 20, 20, 15, 20, 10, 10, 40, 25, 10, 35, 30, 15, 20, 40, 10, 15, 30,
    15, 20, 10, 15, 10, 5, 10, 10, 25, 10, 20, 40, 30, 30, 20, 20, 15, 10, 40, 15, 20, 30, 20, 20, 10, 40, 40, 30,
    30, 30, 20, 30, 10, 10, 20, 5, 10, 30, 20, 20, 20, 5, 15, 10, 20, 15, 15, 35, 20, 15, 10, 20, 30, 15, 40, 20,
    15, 10, 5, 10, 30, 10, 15, 20, 15, 40, 40, 10, 5, 15, 10, 10, 10, 15, 30, 30, 10, 10, 20, 10, 1, 1, 10, 10, 10,
    5, 15, 25, 15, 10, 15, 30, 5, 40, 15, 10, 25, 10, 30, 10, 20, 10, 10, 10, 10, 10, 20, 5, 40, 5, 5, 15, 5, 10, 5,
    15, 10, 5, 10, 20, 20, 40, 15, 10, 20, 20, 25, 5, 15, 10, 5, 20, 15, 20, 25, 20, 5, 30, 5, 10, 20, 40, 5, 20,
    40, 20, 15, 35, 10, 5, 5, 5, 15, 5, 20, 5, 5, 15, 20, 10, 5, 5, 15, 15, 15, 15, 10, 10, 10, 10, 10, 10, 10, 10,
    15, 15, 15, 10, 20, 20, 10, 20, 20, 20, 20, 20, 10, 10, 10, 20, 20, 5, 15, 10, 10, 15, 10, 20, 5, 5, 10, 10, 20,
    5, 10, 20, 10, 20, 20, 20, 5, 5, 15, 20, 10, 15, 20, 15, 10, 10, 15, 10, 5, 5, 10, 15, 10, 5, 20, 25, 5, 40, 10,
    5, 40, 15, 20, 20, 5, 15, 20, 30, 15, 15, 5, 10, 30, 20, 30, 15, 5, 40, 15, 5, 20, 5, 15, 25, 40, 15, 20, 15,
    20, 15, 20, 10, 20, 20, 5, 5
    )

    /** [move]'s base PP where the running game uses the Gen 3 games' own moves, else 0 (not known). */
    fun base(move: Int): Int = if (move in 1 until BASE.size && activeMoveData === moveData) BASE[move] else 0

    /** How low [pp] is for [move]: [NONE], [LOW] or [EMPTY]. */
    fun low(move: Int, pp: Int, base: Int = base(move)): Int {
        if (move <= 0) return NONE
        if (pp <= 0) return EMPTY
        val low = if (base > 0) maxOf(base / 4, 1) else 2
        return if (pp <= low) LOW else NONE
    }
}

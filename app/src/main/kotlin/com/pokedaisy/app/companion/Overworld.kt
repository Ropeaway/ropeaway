package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.i18n.tk

/**
 * SETTINGS > OVERWORLD ([com.pokedaisy.app.Prefs.overworld]): what shows while you walk, out of a battle. The desktop's
 * ids, names and order (3ds/core/pd_overworld.h enum pd_overworld); never renumber them. A battle keeps COMPANION
 * VIEW's look.
 */
enum class Overworld(val id: Int, val key: String, val label: String, val subtitle: String) {
    GAME_ONLY(0, "game_only", tk("GAME ONLY"), tk("The game alone, nothing over it")),
    DETAILS(1, "details", tk("SINGLE SCREEN WITH DETAILS"), tk("The game with its details in the corners")),
    WINGS(2, "wings", tk("WINGS"), tk("The game at its biggest whole size, details on both sides")),
    BOTH(3, "both", tk("BOTH SCREENS"), tk("Both of a DS or 3DS game's screens")),
    ;

    /** The FIELD HUD shows with this look (BOTH SCREENS on one screen shows as SINGLE SCREEN WITH DETAILS). */
    val hud get() = this == DETAILS || this == BOTH

    companion object {
        /** AUTO's pick before the AUTO layout has one: SINGLE SCREEN WITH DETAILS (the HUD, as before). */
        val DEFAULT = DETAILS

        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: DEFAULT

        /** [id]'s look, or [auto] (the AUTO layout's pick) for one that follows AUTO ([LayoutScopes.AUTO]). */
        fun of(id: Int, auto: Overworld) = entries.firstOrNull { it.id == id } ?: auto

        /** Whether [look] is offered: BOTH SCREENS only for a game with two screens (pd_overworld_offered). */
        fun offered(look: Overworld, twoScreens: Boolean) = look != BOTH || twoScreens

        /** The look in use: BOTH SCREENS on a one-screen game is SINGLE SCREEN WITH DETAILS; one that follows AUTO is
         * [auto], AUTO's pick (pd_overworld_in_use). */
        fun inUse(id: Int, twoScreens: Boolean, auto: Overworld = DEFAULT): Overworld =
            of(id, auto).let { if (offered(it, twoScreens)) it else DETAILS }

        /** The one-time move to AUTO (pd_auto_move): Global's look saved as the old default, SINGLE SCREEN WITH
         * DETAILS, wasn't a pick, so it follows AUTO from now on. */
        fun followsAutoAfterMove(id: Int) = id == DETAILS.id

        /** The one-time move from before OVERWORLD (pd_overworld_move): WINGS from COMPANION VIEW's WINGS, else the
         * HUD's switch: on, SINGLE SCREEN WITH DETAILS; off, GAME ONLY. */
        fun move(view: CompanionView, hud: Boolean) = when {
            view == CompanionView.WINGS -> WINGS
            hud -> DETAILS
            else -> GAME_ONLY
        }
    }
}

/**
 * OVERWORLD's details, each on or off ([com.pokedaisy.app.Prefs.overworldDetails], a bit per detail): the desktop's ids,
 * names, weights and order (3ds/core/pd_overworld.h enum pd_ow_detail). The same details show in the HUD's corners and
 * in the wings.
 */
enum class OwDetail(val key: String, val label: String, val weight: Int) {
    PARTY("party", tk("PARTY"), 5),
    MINIMAP("minimap", tk("MINIMAP"), 3),
    REPEL("repel", tk("REPEL STEPS"), 1),
    WILD("wild", tk("WILD HERE"), 2),
    BAG("bag", tk("BAG"), 1),
    PC("pc", tk("PC BOX"), 1),
    MONEY("money", tk("MONEY"), 1),
    CARD("card", tk("TRAINER CARD"), 1),
    /** The next leader (or boss), their team's top level, your badges. A wing card only (no HUD part). */
    LEADER("leader", tk("NEXT LEADER"), 2),
    /** The types most of your party is weak to. A wing card only. */
    WEAK("weak", tk("WEAK TO"), 1),
    /** Caught and seen. A wing card only. */
    DEX("dex", tk("DEX"), 1),
    ;

    val bit get() = 1 shl ordinal

    companion object {
        const val ALL = (1 shl 11) - 1
        /** The details added with the fuller wings, on at first and turned on once in an older saved list. */
        val NEW get() = LEADER.bit or WEAK.bit
        /** On at first: the HUD's parts as they were (party, minimap, the steps left, wild, bag, PC), and [NEW]. */
        val DEFAULT get() = PARTY.bit or MINIMAP.bit or REPEL.bit or WILD.bit or BAG.bit or PC.bit or NEW
        /** Two bits a detail ([OwSplit]). */
        const val SIDES_COUNT = 1 shl 22
    }
}

/** SETTINGS > OVERWORLD DETAILS' QUICK SET (the desktop's pd_ow_set): a list of details to start from. */
enum class OwSet(val label: String, val details: Int) {
    EXPLORER(tk("EXPLORER"), OwDetail.PARTY.bit or OwDetail.MINIMAP.bit or OwDetail.REPEL.bit or OwDetail.WILD.bit or OwDetail.BAG.bit or OwDetail.PC.bit or OwDetail.LEADER.bit),
    NUZLOCKE(tk("NUZLOCKE"), OwDetail.PARTY.bit or OwDetail.MINIMAP.bit or OwDetail.REPEL.bit or OwDetail.WILD.bit or OwDetail.LEADER.bit or OwDetail.WEAK.bit),
    COLLECTOR(tk("COLLECTOR"), OwDetail.PARTY.bit or OwDetail.MINIMAP.bit or OwDetail.WILD.bit or OwDetail.BAG.bit or OwDetail.PC.bit or OwDetail.DEX.bit),
    MINIMAL(tk("MINIMAL"), OwDetail.PARTY.bit or OwDetail.MINIMAP.bit),
    ;

    companion object {
        /** The set [details] is (null: the player's own, MINE). */
        fun of(details: Int) = entries.firstOrNull { it.details == details and OwDetail.ALL }
        /** QUICK SET's next pick after [details]' (MINE: the first). */
        fun next(details: Int) = of(details)?.let { entries[(it.ordinal + 1) % entries.size] } ?: entries.first()
    }
}

/** A detail's wing: AUTO (where the balance puts it), or kept on the LEFT or RIGHT (pd_ow_side). */
enum class OwSide { AUTO, LEFT, RIGHT }

/**
 * The wings' balance, the desktop's pd_ow_split line for line (a port of the design's splitWings): the heaviest first
 * onto the lighter side, an even split going left; then the pins win, and only the fewest, smallest moves even the
 * sides out again. [sides] holds two bits a detail ([OwSide.ordinal]).
 */
object OwSplit {
    data class Split(val left: List<OwDetail>, val right: List<OwDetail>, val weightLeft: Int, val weightRight: Int) {
        /** The wing [d] is on: LEFT or RIGHT, AUTO when it's off. */
        fun sideOf(d: OwDetail) = when (d) {
            in left -> OwSide.LEFT
            in right -> OwSide.RIGHT
            else -> OwSide.AUTO
        }
    }

    fun sideOf(sides: Int, d: OwDetail): OwSide = when (sides shr (2 * d.ordinal) and 3) {
        1 -> OwSide.LEFT
        2 -> OwSide.RIGHT
        else -> OwSide.AUTO
    }

    fun withSide(sides: Int, d: OwDetail, side: OwSide): Int = (sides and (3 shl (2 * d.ordinal)).inv()) or (side.ordinal shl (2 * d.ordinal))

    /** The player moved [d] to the other wing (a drag, or Left / Right on its row): it stays on [side]. */
    fun move(sides: Int, d: OwDetail, side: OwSide) = withSide(sides, d, side)

    /** BALANCE ALL AUTOMATICALLY: every pin let go. */
    const val BALANCE_ALL = 0

    fun anyPinned(details: Int, sides: Int) = OwDetail.entries.any { details and it.bit != 0 && sideOf(sides, it) != OwSide.AUTO }

    fun split(details: Int, sides: Int): Split {
        val (l, r) = WingsSplit.split(OwDetail.entries.map { it.weight }, details, sides)
        val left = l.map { OwDetail.entries[it] }
        val right = r.map { OwDetail.entries[it] }
        return Split(left, right, left.sumOf { it.weight }, right.sumOf { it.weight })
    }
}

/**
 * The wings' balance for any list of details (the desktop's pd_wings_split, which OVERWORLD and BATTLE share; a port of
 * the design's splitWings): the heaviest first onto the lighter side, an even split going left; then the pins win, and
 * only the fewest, smallest moves even the sides out again. [weights] by detail index, [details] a bit each, [sides] two
 * bits each ([OwSide.ordinal]). Returns the indexes on the left and on the right, in list order.
 */
object WingsSplit {
    fun sideOf(sides: Int, d: Int): OwSide = when (sides shr (2 * d) and 3) {
        1 -> OwSide.LEFT
        2 -> OwSide.RIGHT
        else -> OwSide.AUTO
    }

    fun split(weights: List<Int>, details: Int, sides: Int): Pair<List<Int>, List<Int>> {
        val on = weights.indices.filter { details and (1 shl it) != 0 }
        val at = HashMap<Int, OwSide>()
        var hl = 0
        var hr = 0
        // sortedByDescending is stable: equal weights keep the list's order.
        for (d in on.sortedByDescending { weights[it] }) {
            if (hl <= hr) {
                at[d] = OwSide.LEFT
                hl += weights[d]
            } else {
                at[d] = OwSide.RIGHT
                hr += weights[d]
            }
        }
        for (d in on) sideOf(sides, d).takeIf { it != OwSide.AUTO }?.let { at[d] = it }
        fun weight(side: OwSide) = on.filter { at[it] == side }.sumOf { weights[it] }
        repeat(on.size) {
            val wl = weight(OwSide.LEFT)
            val wr = weight(OwSide.RIGHT)
            val heavy = if (wl > wr) OwSide.LEFT else OwSide.RIGHT
            val diff = if (wl > wr) wl - wr else wr - wl
            var pick: Int? = null
            for (d in on) {
                if (sideOf(sides, d) != OwSide.AUTO || at[d] != heavy) continue
                if (2 * weights[d] > diff) continue // moving it would only tip the other way further
                if (pick == null || weights[d] < weights[pick]) pick = d
            }
            val p = pick ?: return@repeat
            at[p] = if (heavy == OwSide.LEFT) OwSide.RIGHT else OwSide.LEFT
        }
        return on.filter { at[it] == OwSide.LEFT } to on.filter { at[it] == OwSide.RIGHT }
    }
}

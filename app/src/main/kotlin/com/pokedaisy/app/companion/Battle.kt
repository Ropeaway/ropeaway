package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.i18n.tk

/**
 * SETTINGS > BATTLE ([com.pokedaisy.app.Prefs.battle]): what shows around the game in a battle. The desktop's ids, names
 * and order (3ds/core/pd_battle.h enum pd_battle); never renumber them. It takes the battle half of the old COMPANION
 * VIEW, whose looks move over once ([move]).
 */
enum class Battle(val id: Int, val key: String, val label: String, val subtitle: String) {
    WINGS(0, "wings", tk("BATTLE WINGS"), tk("The game at its biggest whole size, the battle's details on both sides")),
    CARDS(1, "cards", tk("FULL SCREEN CARDS"), tk("The game full screen, four cards over it")),
    SAME(2, "same", tk("SAME AS OVERWORLD"), tk("A battle looks like the field")),
    ;

    companion object {
        /** AUTO's pick before the AUTO layout has one. */
        val DEFAULT = WINGS

        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: DEFAULT

        /** [id]'s look, or [auto] (the AUTO layout's pick) for one that follows AUTO ([LayoutScopes.AUTO]). */
        fun of(id: Int, auto: Battle) = entries.firstOrNull { it.id == id } ?: auto

        /** The look a battle uses: BATTLE WINGS on a DS game showing both of its screens has no room either side, so it
         * gets the cards there; one that follows AUTO is [auto], AUTO's pick (pd_battle_in_use). */
        fun inUse(id: Int, twoScreensShown: Boolean, auto: Battle = DEFAULT): Battle =
            of(id, auto).let { if (it == WINGS && twoScreensShown) CARDS else it }

        /** The one-time move to AUTO (pd_auto_move): Global's look saved as the old default, BATTLE WINGS, wasn't a
         * pick, so it follows AUTO from now on. */
        fun followsAutoAfterMove(id: Int) = id == WINGS.id

        /** The one-time move from COMPANION VIEW (pd_battle_move): BATTLE WINGS and WINGS keep their wings, FULL SCREEN
         * its cards, the rest (GAME ONLY, and the views moved to COMPANION OPENS AS) become SAME AS OVERWORLD. */
        fun move(view: CompanionView): Battle = when (view) {
            CompanionView.BATTLE_WINGS, CompanionView.WINGS -> WINGS
            CompanionView.FULL_SCREEN -> CARDS
            else -> SAME
        }
    }
}

/**
 * BATTLE WINGS' details, each on or off ([com.pokedaisy.app.Prefs.battleDetails], a bit per detail): the desktop's ids,
 * names, weights and order (enum pd_bt_detail). They are balanced on the two wings as OVERWORLD's are ([WingsSplit]),
 * and the arrangement is kept apart from the overworld's.
 */
enum class BtDetail(val key: String, val label: String, val weight: Int) {
    // The weights put the party, your side and the speeds on the left and the foe, your moves and the catch on the
    // right (pd_bt_weight): the party is a list of every member now, the tallest card.
    FOE("foe", tk("FOE"), 3),
    MOVES("moves", tk("MOVES"), 3),
    SIDE("side", tk("YOUR SIDE"), 2),
    PARTY_HP("party_hp", tk("PARTY"), 5),
    CAUGHT("caught", tk("CAUGHT"), 2),
    FIELD("field", tk("SPEED"), 1),
    ;

    val bit get() = 1 shl ordinal

    companion object {
        const val ALL = (1 shl 6) - 1
        /** On at first: all of them (your side and the speeds joined when the wings were filled, [NEW]). */
        const val DEFAULT = ALL
        /** Turned on once in every saved list (Prefs.addNewBattleDetails, the desktop's btdetails2). */
        val NEW = SIDE.bit or FIELD.bit
        /** The pins: two bits a detail (pd_bt_sides). */
        const val SIDES_COUNT = 1 shl (2 * 6)
    }
}

/** BATTLE WINGS' balance (pd_bt_split), with pins as OVERWORLD's ([OwSplit.move] works on the value the same way). */
object BtSplit {
    data class Split(val left: List<BtDetail>, val right: List<BtDetail>, val weightLeft: Int, val weightRight: Int) {
        fun sideOf(d: BtDetail) = when (d) {
            in left -> OwSide.LEFT
            in right -> OwSide.RIGHT
            else -> OwSide.AUTO
        }
    }

    fun sideOf(sides: Int, d: BtDetail): OwSide = WingsSplit.sideOf(sides, d.ordinal)

    fun move(sides: Int, d: BtDetail, side: OwSide): Int =
        (sides and (3 shl (2 * d.ordinal)).inv()) or (side.ordinal shl (2 * d.ordinal))

    fun anyPinned(details: Int, sides: Int) = BtDetail.entries.any { details and it.bit != 0 && sideOf(sides, it) != OwSide.AUTO }

    fun split(details: Int, sides: Int): Split {
        val (l, r) = WingsSplit.split(BtDetail.entries.map { it.weight }, details and BtDetail.ALL, sides)
        val left = l.map { BtDetail.entries[it] }
        val right = r.map { BtDetail.entries[it] }
        return Split(left, right, left.sumOf { it.weight }, right.sumOf { it.weight })
    }
}

/** FULL SCREEN CARDS' four cards (enum pd_bt_card). Stored: append only. */
enum class BtCard(val key: String, val label: String) {
    FOE("foe", tk("FOE")),
    SIDE("side", tk("YOUR SIDE")),
    COMMANDS("commands", tk("FIGHT / BAG / PARTY / RUN")),
    MOVES("moves", tk("MOVES")),
}

/** The six places a card can be in (enum pd_bt_slot): the corners and the middle of the top and bottom edges. */
enum class BtSlot(val key: String, val label: String) {
    TOP_LEFT("top_left", tk("TOP LEFT")),
    TOP_MIDDLE("top_middle", tk("TOP MIDDLE")),
    TOP_RIGHT("top_right", tk("TOP RIGHT")),
    BOTTOM_LEFT("bottom_left", tk("BOTTOM LEFT")),
    BOTTOM_MIDDLE("bottom_middle", tk("BOTTOM MIDDLE")),
    BOTTOM_RIGHT("bottom_right", tk("BOTTOM RIGHT")),
    ;

    val top get() = ordinal < 3
    /** 0 left, 1 middle, 2 right. */
    val column get() = ordinal % 3

    /** The next place round (Enter on a focused card steps it on, as a drag would). */
    fun next(): BtSlot = entries[(ordinal + 1) % entries.size]
}

/**
 * The cards' places in one value ([com.pokedaisy.app.Prefs.battleCards]), three bits a card, the desktop's packing
 * (pd_bt_card_slot, pd_bt_put_card). 0, or any value that puts two cards in one place or a card off the six, is the
 * default: the foe top left, your side top right, the commands bottom left, your moves bottom right.
 */
object BtCards {
    /** Values a level can keep (PD_BT_CARDS_COUNT). */
    const val COUNT = 1 shl (3 * 4)
    private val DEFAULT_AT = listOf(BtSlot.TOP_LEFT, BtSlot.TOP_RIGHT, BtSlot.BOTTOM_LEFT, BtSlot.BOTTOM_RIGHT)

    private fun unpack(cards: Int): List<BtSlot>? {
        if (cards <= 0 || cards >= COUNT) return null
        var taken = 0
        return BtCard.entries.map { c ->
            val at = cards shr (3 * c.ordinal) and 7
            if (at >= BtSlot.entries.size || taken shr at and 1 != 0) return null
            taken = taken or (1 shl at)
            BtSlot.entries[at]
        }
    }

    private fun pack(at: List<BtSlot>): Int = at.foldIndexed(0) { c, v, s -> v or (s.ordinal shl (3 * c)) }

    val DEFAULT get() = pack(DEFAULT_AT)

    fun slotOf(cards: Int, card: BtCard): BtSlot = (unpack(cards) ?: DEFAULT_AT)[card.ordinal]

    /** The card in [slot], or null for an empty place. */
    fun cardAt(cards: Int, slot: BtSlot): BtCard? = BtCard.entries.firstOrNull { slotOf(cards, it) == slot }

    /** [card] dropped on [slot]: a card already there swaps into [card]'s old place. */
    fun put(cards: Int, card: BtCard, slot: BtSlot): Int {
        val at = (unpack(cards) ?: DEFAULT_AT).toMutableList()
        for (c in at.indices) if (c != card.ordinal && at[c] == slot) at[c] = at[card.ordinal]
        at[card.ordinal] = slot
        return pack(at)
    }

    /** Whether the cards are where they start (PUT THE CARDS BACK is offered otherwise). */
    fun moved(cards: Int) = BtCard.entries.any { slotOf(cards, it) != DEFAULT_AT[it.ordinal] }
}

/**
 * R3 (DISPLAY LAYOUT), the same on both apps (pd_r3_*): a hold of [HOLD_MS] opens the layout picker (BATTLE's in a
 * battle, OVERWORLD's off one); a tap switches BATTLE between BATTLE WINGS and FULL SCREEN CARDS in a battle (SAME AS
 * OVERWORLD goes to BATTLE WINGS), and OVERWORLD between WINGS and SINGLE SCREEN WITH DETAILS off one.
 */
object R3 {
    const val HOLD_MS = 450L

    enum class Press { NOTHING, TAP, HOLD }

    /** What a press [heldMs] long has done so far. */
    fun press(heldMs: Long, stillDown: Boolean): Press = when {
        heldMs >= HOLD_MS -> Press.HOLD
        stillDown -> Press.NOTHING
        else -> Press.TAP
    }

    fun tapBattle(look: Battle): Battle = if (look == Battle.WINGS) Battle.CARDS else Battle.WINGS

    fun tapOverworld(look: Overworld): Overworld = if (look == Overworld.WINGS) Overworld.DETAILS else Overworld.WINGS
}

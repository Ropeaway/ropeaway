package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/** BATTLE ([Battle], [BtDetail], [BtSplit], [BtCards], [R3]): the wings' balance and pins, the cards' places and swaps,
 * the one-time move, R3's tap and hold, and the ids, names and weights the desktop (3ds/core/pd_battle.c) shares. The
 * cases are the desktop's test_battle. */
class BattleTest {
    @Test fun theDefaultFourSplitEvenly() {
        val s = BtSplit.split(BtDetail.DEFAULT, 0)
        assertEquals(4, s.left.size + s.right.size)
        assertTrue(s.sideOf(BtDetail.FOE) != s.sideOf(BtDetail.MOVES))
        assertEquals(4, s.weightLeft)
        assertEquals(4, s.weightRight)
        assertEquals(OwSide.AUTO, s.sideOf(BtDetail.SIDE))
        assertEquals(OwSide.AUTO, s.sideOf(BtDetail.FIELD))
    }

    @Test fun yourSideAndFieldStartOff() {
        assertEquals(0, BtDetail.DEFAULT and BtDetail.SIDE.bit)
        assertEquals(0, BtDetail.DEFAULT and BtDetail.FIELD.bit)
        assertEquals(4, Integer.bitCount(BtDetail.DEFAULT))
    }

    @Test fun aKeptDetailStaysThere() {
        val sides = BtSplit.move(0, BtDetail.FOE, OwSide.RIGHT)
        val s = BtSplit.split(BtDetail.DEFAULT, sides)
        assertEquals(OwSide.RIGHT, s.sideOf(BtDetail.FOE))
        assertEquals(s.left.sumOf { it.weight }, s.weightLeft)
        assertTrue(BtSplit.anyPinned(BtDetail.DEFAULT, sides))
        assertFalse(BtSplit.anyPinned(BtDetail.DEFAULT, 0))
        assertFalse(BtSplit.anyPinned(BtDetail.SIDE.bit, sides))
        // Let go again: back where the balance puts it.
        assertEquals(
            BtSplit.split(BtDetail.DEFAULT, 0).sideOf(BtDetail.FOE),
            BtSplit.split(BtDetail.DEFAULT, BtSplit.move(sides, BtDetail.FOE, OwSide.AUTO)).sideOf(BtDetail.FOE),
        )
    }

    @Test fun everyDetailOnEvensOut() {
        val s = BtSplit.split(BtDetail.ALL, 0)
        assertEquals(6, s.left.size + s.right.size)
        assertTrue(kotlin.math.abs(s.weightLeft - s.weightRight) <= 1)
    }

    @Test fun theCardsStartInTheCorners() {
        for (v in listOf(0, BtCards.DEFAULT)) {
            assertEquals(BtSlot.TOP_LEFT, BtCards.slotOf(v, BtCard.FOE))
            assertEquals(BtSlot.TOP_RIGHT, BtCards.slotOf(v, BtCard.SIDE))
            assertEquals(BtSlot.BOTTOM_LEFT, BtCards.slotOf(v, BtCard.COMMANDS))
            assertEquals(BtSlot.BOTTOM_RIGHT, BtCards.slotOf(v, BtCard.MOVES))
            assertFalse(BtCards.moved(v))
        }
        assertNull(BtCards.cardAt(0, BtSlot.TOP_MIDDLE))
        assertEquals(BtCard.MOVES, BtCards.cardAt(0, BtSlot.BOTTOM_RIGHT))
    }

    @Test fun aCardOnATakenPlaceSwaps() {
        val v = BtCards.put(0, BtCard.FOE, BtSlot.TOP_RIGHT)
        assertEquals(BtSlot.TOP_RIGHT, BtCards.slotOf(v, BtCard.FOE))
        assertEquals(BtSlot.TOP_LEFT, BtCards.slotOf(v, BtCard.SIDE))
        assertTrue(BtCards.moved(v))
        val w = BtCards.put(v, BtCard.MOVES, BtSlot.BOTTOM_MIDDLE)
        assertEquals(BtSlot.BOTTOM_MIDDLE, BtCards.slotOf(w, BtCard.MOVES))
        assertNull(BtCards.cardAt(w, BtSlot.BOTTOM_RIGHT))
        // Put back where they started: not moved.
        assertFalse(BtCards.moved(BtCards.put(BtCards.put(w, BtCard.MOVES, BtSlot.BOTTOM_RIGHT), BtCard.FOE, BtSlot.TOP_LEFT)))
    }

    @Test fun aBadPackingIsTheDefault() {
        // Two cards in one place, a place off the six, out of range: the default.
        val twoInOne = 0 or (0 shl 3) or (3 shl 6) or (5 shl 9)
        val offTheSix = 0 or (7 shl 3) or (3 shl 6) or (5 shl 9)
        for (v in listOf(twoInOne, offTheSix, -1, BtCards.COUNT)) {
            for (c in BtCard.entries) assertEquals(BtCards.slotOf(0, c), BtCards.slotOf(v, c))
        }
    }

    @Test fun theDesktopsPacking() {
        // Card c's place at bits 3c..3c + 2 (pd_bt_card_slot).
        assertEquals(0 or (2 shl 3) or (3 shl 6) or (5 shl 9), BtCards.DEFAULT)
        assertEquals(1 shl 12, BtCards.COUNT)
    }

    @Test fun theOneTimeMove() {
        assertEquals(Battle.WINGS, Battle.move(CompanionView.BATTLE_WINGS))
        assertEquals(Battle.WINGS, Battle.move(CompanionView.WINGS))
        assertEquals(Battle.CARDS, Battle.move(CompanionView.FULL_SCREEN))
        for (v in listOf(CompanionView.WINDOW, CompanionView.SIDE_PANEL, CompanionView.GLASS_DRAWER, CompanionView.STEP_BACK))
            assertEquals(v.name, Battle.SAME, Battle.move(v))
    }

    @Test fun twoScreensShownGetTheCards() {
        assertEquals(Battle.CARDS, Battle.inUse(Battle.WINGS.id, twoScreensShown = true))
        assertEquals(Battle.WINGS, Battle.inUse(Battle.WINGS.id, twoScreensShown = false))
        assertEquals(Battle.SAME, Battle.inUse(Battle.SAME.id, twoScreensShown = true))
        assertEquals(Battle.DEFAULT, Battle.inUse(99, twoScreensShown = false))
    }

    /** A look that follows AUTO shows AUTO's pick (and two screens shown still turn its wings into the cards). The old
     * default saved before AUTO follows it once moved. */
    @Test fun autoFillsAFollowingLook() {
        assertEquals(Battle.CARDS, Battle.of(LayoutScopes.AUTO, Battle.CARDS))
        assertEquals(Battle.SAME, Battle.of(Battle.SAME.id, Battle.CARDS))
        assertEquals(Battle.CARDS, Battle.inUse(LayoutScopes.AUTO, twoScreensShown = true, auto = Battle.WINGS))
        assertEquals(Battle.SAME, Battle.inUse(LayoutScopes.AUTO, twoScreensShown = false, auto = Battle.SAME))
        assertEquals(listOf(Battle.WINGS), Battle.entries.filter { Battle.followsAutoAfterMove(it.id) })
    }

    @Test fun r3TapAndHold() {
        assertEquals(R3.Press.NOTHING, R3.press(100, stillDown = true))
        assertEquals(R3.Press.TAP, R3.press(100, stillDown = false))
        assertEquals(R3.Press.HOLD, R3.press(R3.HOLD_MS, stillDown = true))
        assertEquals(R3.Press.HOLD, R3.press(R3.HOLD_MS + 200, stillDown = false))
        assertEquals(R3.Press.TAP, R3.press(R3.HOLD_MS - 1, stillDown = false))
        assertEquals(Battle.CARDS, R3.tapBattle(Battle.WINGS))
        assertEquals(Battle.WINGS, R3.tapBattle(Battle.CARDS))
        assertEquals(Battle.WINGS, R3.tapBattle(Battle.SAME))
        assertEquals(Overworld.DETAILS, R3.tapOverworld(Overworld.WINGS))
        assertEquals(Overworld.WINGS, R3.tapOverworld(Overworld.DETAILS))
        assertEquals(Overworld.WINGS, R3.tapOverworld(Overworld.GAME_ONLY))
    }

    @Test fun theLayoutPlacesABattle() {
        val s = ViewState(1920, 1080, battle = true)
        val wings = CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(battleLook = Battle.WINGS))
        assertTrue(wings.hasWings)
        assertFalse(wings.cards)
        val cards = CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(battleLook = Battle.CARDS))
        assertFalse(cards.hasWings)
        assertTrue(cards.cards)
        assertFalse(CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(battleLook = Battle.CARDS, cardsHidden = true)).cards)
        // SAME AS OVERWORLD: as the field looks, here OVERWORLD's WINGS.
        val same = CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(battleLook = Battle.SAME, overworld = Overworld.WINGS))
        assertEquals(CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(battle = false, overworld = Overworld.WINGS)), same)
        // Off a battle BATTLE says nothing.
        val field = CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(battle = false, battleLook = Battle.CARDS))
        assertFalse(field.cards)
        // The companion open: no cards over it.
        assertFalse(CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(battleLook = Battle.CARDS, companionOpen = true)).cards)
    }

    @Test fun idsNamesAndWeightsMatchTheDesktops() {
        val dir = listOf(File("../3ds/core"), File("3ds/core")).first { it.isDirectory }
        val source = File(dir, "pd_battle.c").readText()
        fun list(xs: List<String>) = xs.joinToString(", ") { "\"$it\"" }
        assertTrue(source.contains("LOOK_IDS[PD_BATTLES] = {" + list(Battle.entries.map { it.key }) + "}"))
        assertTrue(source.contains("LOOK_NAMES[PD_BATTLES] = {" + list(Battle.entries.map { it.label }) + "}"))
        assertTrue(source.contains("DETAIL_IDS[PD_BT_DETAIL_COUNT] = {" + list(BtDetail.entries.map { it.key }) + "}"))
        assertTrue(source.contains("WEIGHTS[PD_BT_DETAIL_COUNT] = {" + BtDetail.entries.joinToString(", ") { "${it.weight}" } + "}"))
        assertTrue(source.contains("CARD_IDS[PD_BT_CARD_COUNT] = {" + list(BtCard.entries.map { it.key }) + "}"))
        assertTrue(source.contains("CARD_NAMES[PD_BT_CARD_COUNT] = {" + list(BtCard.entries.map { it.label }) + "}"))
        val flat = source.replace(Regex("\\s+"), " ")
        assertTrue(flat.contains("DETAIL_NAMES[PD_BT_DETAIL_COUNT] = {" + list(BtDetail.entries.map { it.label }) + "}"))
        assertTrue(flat.contains("SLOT_IDS[PD_BT_SLOT_COUNT] = {" + list(BtSlot.entries.map { it.key }) + "}"))
        assertTrue(flat.contains("SLOT_NAMES[PD_BT_SLOT_COUNT] = {" + list(BtSlot.entries.map { it.label }) + "}"))
        val header = File(dir, "pd_battle.h").readText()
        assertTrue(header.contains("#define PD_R3_HOLD_MS ${R3.HOLD_MS}u"))
        assertEquals(LayoutScopes.Key.BATTLE.count, Battle.entries.size)
        assertEquals(LayoutScopes.Key.BT_DETAILS.count, BtDetail.ALL + 1)
        assertEquals(LayoutScopes.Key.BT_SIDES.count, 1 shl (2 * BtDetail.entries.size))
        assertEquals(LayoutScopes.Key.BT_CARDS.count, BtCards.COUNT)
    }
}

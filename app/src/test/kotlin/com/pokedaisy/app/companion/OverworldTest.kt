package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/** OVERWORLD ([Overworld], [OwDetail], [OwSplit]): the wings' balance and pins, the HUD's parts both ways, and the ids,
 * names and weights the desktop (3ds/core/pd_overworld.c) shares. The cases are the desktop's test_overworld. */
class OverworldTest {
    private fun bits(vararg d: OwDetail) = d.fold(0) { a, x -> a or x.bit }
    private val three = bits(OwDetail.PARTY, OwDetail.MINIMAP, OwDetail.REPEL)

    @Test fun thePartyAloneOnTheLeft() {
        val s = OwSplit.split(three, 0)
        assertEquals(listOf(OwDetail.PARTY), s.left)
        assertEquals(listOf(OwDetail.MINIMAP, OwDetail.REPEL), s.right)
        assertEquals(5, s.weightLeft)
        assertEquals(4, s.weightRight)
        assertEquals(OwSide.AUTO, s.sideOf(OwDetail.BAG))
    }

    @Test fun aKeptDetailStaysAndTheRestEvenOut() {
        val sides = OwSplit.move(0, OwDetail.PARTY, OwSide.RIGHT)
        val s = OwSplit.split(three, sides)
        assertEquals(OwSide.RIGHT, s.sideOf(OwDetail.PARTY))
        assertEquals(OwSide.LEFT, s.sideOf(OwDetail.MINIMAP))
        assertEquals(OwSide.LEFT, s.sideOf(OwDetail.REPEL))
        assertEquals(4, s.weightLeft)
        assertEquals(5, s.weightRight)
        assertTrue(OwSplit.anyPinned(three, sides))
        assertFalse(OwSplit.anyPinned(OwDetail.BAG.bit, sides))
    }

    @Test fun theDefaultSix() {
        val s = OwSplit.split(OwDetail.DEFAULT, 0)
        for (d in listOf(OwDetail.PARTY, OwDetail.REPEL, OwDetail.PC)) assertEquals(d.name, OwSide.LEFT, s.sideOf(d))
        for (d in listOf(OwDetail.MINIMAP, OwDetail.WILD, OwDetail.BAG)) assertEquals(d.name, OwSide.RIGHT, s.sideOf(d))
        assertEquals(7, s.weightLeft)
        assertEquals(6, s.weightRight)
    }

    @Test fun pinningOneMovesOnlyWhatEvensTheSides() {
        val s = OwSplit.split(OwDetail.DEFAULT, OwSplit.move(0, OwDetail.BAG, OwSide.LEFT))
        assertEquals(OwSide.LEFT, s.sideOf(OwDetail.BAG))
        assertEquals(OwSide.LEFT, s.sideOf(OwDetail.PARTY))
        assertEquals(OwSide.RIGHT, s.sideOf(OwDetail.MINIMAP))
        assertTrue(kotlin.math.abs(s.weightLeft - s.weightRight) <= 1)
    }

    @Test fun nothingShownAndBalanceAll() {
        val sides = OwSplit.move(0, OwDetail.PARTY, OwSide.RIGHT)
        val s = OwSplit.split(0, sides)
        assertTrue(s.left.isEmpty() && s.right.isEmpty())
        assertEquals(0, s.weightLeft)
        assertEquals(0, OwSplit.BALANCE_ALL)
        assertEquals(OwSide.RIGHT, OwSplit.sideOf(sides, OwDetail.PARTY))
        assertEquals(OwSide.AUTO, OwSplit.sideOf(sides, OwDetail.BAG))
        assertEquals(OwSide.AUTO, OwSplit.sideOf(OwSplit.withSide(sides, OwDetail.PARTY, OwSide.AUTO), OwDetail.PARTY))
    }

    /** Every way of showing and pinning the eight: both wings always hold what's on, once each, and the pins win. */
    @Test fun everySplitKeepsItsDetailsAndPins() {
        val r = java.util.Random(40)
        repeat(4000) {
            val details = r.nextInt(OwDetail.ALL + 1)
            val sides = r.nextInt(1 shl 16)
            val s = OwSplit.split(details, sides)
            val on = OwDetail.entries.filter { details and it.bit != 0 }
            assertEquals(on.toSet(), (s.left + s.right).toSet())
            assertEquals(on.size, s.left.size + s.right.size)
            for (d in on) OwSplit.sideOf(sides, d).takeIf { it != OwSide.AUTO }?.let { assertEquals(it, s.sideOf(d)) }
            assertEquals(s.left.sumOf { it.weight }, s.weightLeft)
            assertEquals(s.right.sumOf { it.weight }, s.weightRight)
        }
    }

    @Test fun looksOfferedAndInUse() {
        assertEquals(Overworld.DETAILS, Overworld.DEFAULT)
        assertFalse(Overworld.offered(Overworld.BOTH, twoScreens = false))
        assertTrue(Overworld.offered(Overworld.BOTH, twoScreens = true))
        assertEquals(Overworld.DETAILS, Overworld.inUse(Overworld.BOTH.id, twoScreens = false))
        assertEquals(Overworld.WINGS, Overworld.inUse(Overworld.WINGS.id, twoScreens = false))
        assertEquals(Overworld.WINGS, Overworld.move(CompanionView.WINGS, hud = false))
        assertEquals(Overworld.DETAILS, Overworld.move(CompanionView.SIDE_PANEL, hud = true))
        assertEquals(Overworld.GAME_ONLY, Overworld.move(CompanionView.SIDE_PANEL, hud = false))
    }

    /** The HUD's parts and OVERWORLD's details are the same switches: POKé BALLS stays the HUD's own. */
    /** A look that follows AUTO (an id that isn't one) shows AUTO's pick; BOTH SCREENS still needs two screens. The
     * old default saved before AUTO follows it once moved. */
    @Test fun autoFillsAFollowingLook() {
        assertEquals(Overworld.WINGS, Overworld.of(LayoutScopes.AUTO, Overworld.WINGS))
        assertEquals(Overworld.GAME_ONLY, Overworld.of(Overworld.GAME_ONLY.id, Overworld.WINGS))
        assertEquals(Overworld.WINGS, Overworld.inUse(LayoutScopes.AUTO, twoScreens = false, auto = Overworld.WINGS))
        assertEquals(Overworld.DETAILS, Overworld.inUse(LayoutScopes.AUTO, twoScreens = false, auto = Overworld.BOTH))
        assertEquals(Overworld.DETAILS, Overworld.of(LayoutScopes.AUTO))
        assertTrue(Overworld.followsAutoAfterMove(Overworld.DETAILS.id))
        assertTrue(Overworld.entries.filter { Overworld.followsAutoAfterMove(it.id) } == listOf(Overworld.DETAILS))
    }

    @Test fun theHudsPartsFollowTheDetails() {
        val style = FieldHudStyle()
        assertEquals(OwDetail.DEFAULT, style.details)
        val noBag = style.withDetails(OwDetail.DEFAULT and OwDetail.BAG.bit.inv() or OwDetail.MONEY.bit)
        assertFalse(noBag.shows(FieldHudPart.BAG))
        assertTrue(noBag.shows(FieldHudPart.MONEY))
        assertTrue(noBag.shows(FieldHudPart.BALLS))
        assertEquals(OwDetail.DEFAULT and OwDetail.BAG.bit.inv() or OwDetail.MONEY.bit, noBag.details)
        val noBalls = FieldHudStyle(hidden = setOf(FieldHudPart.BALLS)).withDetails(0)
        assertTrue(FieldHudPart.BALLS in noBalls.hidden)
        assertEquals(0, noBalls.details)
    }

    @Test fun idsNamesAndWeightsMatchTheDesktops() {
        val dir = listOf(File("../3ds/core"), File("3ds/core")).first { it.isDirectory }
        val source = File(dir, "pd_overworld.c").readText()
        val header = File(dir, "pd_overworld.h").readText()
        fun list(items: List<String>) = items.joinToString(", ") { "\"$it\"" }
        assertTrue(source.contains("LOOK_IDS[PD_OVERWORLDS] = {" + list(Overworld.entries.map { it.key }) + "}"))
        assertTrue(source.contains("WEIGHTS[PD_OW_DETAIL_COUNT] = {" + OwDetail.entries.joinToString(", ") { "${it.weight}" } + "}"))
        val compact = source.replace(Regex("\\s+"), " ")
        assertTrue(compact.contains("DETAIL_IDS[PD_OW_DETAIL_COUNT] = {" + list(OwDetail.entries.map { it.key }) + "}"))
        assertTrue(compact.contains("LOOK_NAMES[PD_OVERWORLDS] = {" + list(Overworld.entries.map { it.label }) + "}"))
        assertTrue(compact.contains("DETAIL_NAMES[PD_OW_DETAIL_COUNT] = {" + list(OwDetail.entries.map { it.label }) + "}"))
        assertTrue(header.contains("enum pd_overworld { PD_OW_GAME_ONLY, PD_OW_DETAILS, PD_OW_WINGS, PD_OW_BOTH, PD_OVERWORLDS };"))
        for (look in Overworld.entries) assertEquals(look.ordinal, look.id)
        assertEquals(LayoutScopes.Key.OVERWORLD.count, Overworld.entries.size)
        assertEquals(LayoutScopes.Key.OW_DETAILS.count, OwDetail.ALL + 1)
        assertEquals(LayoutScopes.Key.OW_SIDES.count, 1 shl (2 * OwDetail.entries.size))
    }
}

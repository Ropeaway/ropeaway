package com.pokedaisy.app.companion.ui

import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.IntRect
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Test

/** ONE SCREEN's band for a DS game as the core hands it over (nds/pk_nds_band.h's list of numbers). */
class DsBandTest {
    private val numbers = intArrayOf(
        2, 100, 50, 40, 20, 24, 40, 80, 40, 0, 0, 0, 0, 1, 145, 78, 46,   // two places, the second not there
        90, 45, 60, 30, 0x202020, 1,                                      // the panel
        1, 0, 100, 50, 40, 20, 2, 1, DsBand.RING, -1, -65536, -16711936,  // one picture of two pixels
    )

    @Test
    fun theListIsRead() {
        val b = DsBand.read(DsBandAsk.COMMANDS, numbers)!!
        assertEquals(2, b.places.size)
        assertEquals(IntRect(90, 45, 150, 75), b.panel)
        assertEquals(b.panel, b.area)
        assertEquals(listOf(-65536, -16711936), b.faces.single().pixels.toList())
        assertEquals(-1, b.faces.single().ring)
    }

    @Test
    fun aPressLandsOnTheGamesOwnButton() {
        val b = DsBand.read(DsBandAsk.COMMANDS, numbers)!!
        assertEquals(0, b.placeAt(120, 60))
        assertEquals(-1, b.placeAt(10, 10))
        assertEquals(IntOffset(64, 60), b.touchAt(0, 120, 60))
        // A finger sliding off stays on the button's edge.
        assertEquals(IntOffset(103, 79), b.touchAt(0, 900, 900))
    }

    @Test
    fun theEdgeColumnTakesPressesOnItsPanel() {
        val b = DsBand.read(DsBandAsk.EDGE, numbers)!!
        assertEquals(DsBandAsk.EDGE, b.what)
        assertEquals(90, b.area.left)   // the HUD keeps off the window from here
        assertEquals(0, b.placeAt(101, 51))
        assertEquals(-1, b.placeAt(92, 47))   // the panel's rim picks nothing
    }

    @Test
    fun noButtonsOrAListCutShortIsNoBand() {
        assertNull(DsBand.read(DsBandAsk.MENU, IntArray(0)))
        assertNull(DsBand.read(DsBandAsk.MENU, numbers.copyOf(numbers.size - 1)))
        assertNotNull(DsBand.read(DsBandAsk.MENU, numbers))
    }
}

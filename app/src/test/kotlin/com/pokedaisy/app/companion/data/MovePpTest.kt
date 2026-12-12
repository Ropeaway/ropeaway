package com.pokedaisy.app.companion.data

import com.pokedaisy.app.companion.LevelCap
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** Low PP and LEVEL CAP's marks, as the desktop host draws them (3ds/core/pd_tables.c pd_move_low_pp). */
class MovePpTest {
    @Test
    fun lowIsAQuarterOfBasePpAtLeastOne() {
        // Base 35: low at 8 or less.
        assertEquals(MovePp.NONE, MovePp.low(1, 9, base = 35))
        assertEquals(MovePp.LOW, MovePp.low(1, 8, base = 35))
        // Base 5: a quarter is 1.
        assertEquals(MovePp.NONE, MovePp.low(1, 2, base = 5))
        assertEquals(MovePp.LOW, MovePp.low(1, 1, base = 5))
        assertEquals(MovePp.EMPTY, MovePp.low(1, 0, base = 5))
    }

    @Test
    fun unknownBaseFallsBackToTwo() {
        assertEquals(MovePp.NONE, MovePp.low(400, 3, base = 0))
        assertEquals(MovePp.LOW, MovePp.low(400, 2, base = 0))
        assertEquals(MovePp.EMPTY, MovePp.low(400, 0, base = 0))
        assertEquals(MovePp.NONE, MovePp.low(0, 0, base = 0))
    }

    @Test
    fun levelCapMarksOnlyLevelsPastIt() {
        LevelCap.load(true) {}
        LevelCap.setCap(20)
        assertFalse(LevelCap.over(20))
        assertTrue(LevelCap.over(21))
        assertFalse(LevelCap.over(30, egg = true))
        LevelCap.setOn(false)
        assertFalse(LevelCap.over(30))
        LevelCap.setCap(0)
    }
}

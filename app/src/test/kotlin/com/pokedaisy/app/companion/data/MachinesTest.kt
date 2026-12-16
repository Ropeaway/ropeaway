package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

/** The BAG's TM / HM pocket: each game family's own machine list, and the facts shown beside a machine's move. */
class MachinesTest {
    @After
    fun reset() {
        activeGame = GameKind.FIRERED
    }

    @Test
    fun `Gen 3 retail - TM01 at item 289, HM01 at 339`() {
        for (game in listOf(GameKind.FIRERED, GameKind.EMERALD)) {
            activeGame = game
            assertEquals(Machine("TM24", 85, false), Machines.machine(289 + 23, null))
            assertEquals(Machine("HM01", 15, true), Machines.machine(339, null))
            assertEquals(Machine("HM07", 127, true), Machines.machine(345, null))
            assertNull(Machines.machine(288, null))
            assertNull(Machines.machine(347, null))
            val f = Machines.facts(85)
            assertEquals(listOf(13, 95, 100, 15), listOf(f.type, f.power, f.accuracy, f.pp))
            assertEquals(MoveKind.SPECIAL, f.kind)
        }
        assertEquals(mapOf(289 + 23 to lookupMove(85).name), Machines.names(null, listOf(289 + 23, 13)))
    }

    @Test
    fun `Gen 4 - TM01 at item 328, each game's HMs, Gen 4's accuracies`() {
        activeGame = GameKind.PLATINUM
        assertEquals(Machine("TM24", 85, false), Machines.machine(351, null))
        assertEquals(Machine("HM08", 431, true), Machines.machine(427, null))
        assertNull(Machines.machine(618, null))
        val f = Machines.facts(85)
        assertEquals(listOf(100, 15), listOf(f.accuracy, f.pp))
        assertEquals(MoveKind.SPECIAL, f.kind)
        assertEquals(85, Machines.facts(92).accuracy)
        assertEquals(0, Machines.facts(129).accuracy) // never misses
        activeGame = GameKind.HEARTGOLD
        assertEquals(Machine("HM05", 250, true), Machines.machine(424, null))
    }

    @Test
    fun `Gen 5 - TM93 to TM95 at items 618 to 620, six HMs`() {
        activeGame = GameKind.BLACK
        assertEquals(Machine("TM24", 85, false), Machines.machine(351, null))
        assertEquals(Machine("TM93", 528, false), Machines.machine(618, null))
        assertEquals(Machine("HM01", 15, true), Machines.machine(420, null))
        assertEquals(Machine("HM06", 291, true), Machines.machine(425, null))
        assertNull(Machines.machine(426, null))
        assertEquals(90, Machines.facts(92).accuracy)
        assertEquals(MoveKind.STATUS, Machines.facts(92).kind)
    }

    @Test
    fun `Unbound - its own 120 TMs and 8 HMs, and its learnsets`() {
        activeGame = GameKind.UNBOUND
        val tm24 = Machines.machine(289 + 23, null)
        assertEquals(Machine("TM24", 85, false), tm24)
        assertEquals("TM120", Machines.machine(445, null)?.label)
        assertEquals(Machine("HM08", 392, true), Machines.machine(346, null))
        assertEquals(true, Machines.fits(null, null, 25, tm24!!, 289 + 23))
        assertEquals(false, Machines.fits(null, null, 129, tm24, 289 + 23))
        val f = Machines.facts(85)
        assertEquals(listOf(100, 15), listOf(f.accuracy, f.pp))
    }

    @Test
    fun `Radical Red - its own 120 TMs and 8 HMs, not Unbound's`() {
        activeGame = GameKind.RADICAL_RED
        val tm24 = Machines.machine(289 + 23, null)
        assertEquals(Machine("TM24", 85, false), tm24)
        assertEquals(Machine("TM01", 365, false), Machines.machine(289, null))
        assertEquals("TM120", Machines.machine(445, null)?.label)
        assertEquals(Machine("HM05", 148, true), Machines.machine(343, null))  // Unbound's HM05 is another move
        assertEquals(Machine("HM08", 392, true), Machines.machine(346, null))
        assertEquals(true, Machines.fits(null, null, 25, tm24!!, 289 + 23))
        assertEquals(false, Machines.fits(null, null, 129, tm24, 289 + 23))
        val f = Machines.facts(85)
        assertEquals(listOf(100, 15), listOf(f.accuracy, f.pp))
        assertEquals(MoveKind.SPECIAL, f.kind)
    }
}

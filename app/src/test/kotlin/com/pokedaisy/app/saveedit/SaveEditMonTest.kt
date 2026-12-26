package com.pokedaisy.app.saveedit

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Test

/**
 * The 38-int Pokemon pk_saveedit_jni.cpp reads and writes (its put / take order). The editing itself is the desktop's,
 * tested by its ctest (linux-save-edit-test).
 */
class SaveEditMonTest {
    private val mon = SaveEditor.Mon(
        species = 277, level = 36, nature = 3, held = 13, ability = 1,
        moves = listOf(52, 10, 98, 0), ivs = listOf(31, 30, 29, 28, 27, 26), evs = listOf(4, 252, 0, 252, 0, 0),
        shiny = true, egg = false, hp = 88, maxHp = 101,
        extras = true, friendship = 220, ppUps = listOf(3, 0, 1, 0), exp = 46_656,
        origin = true, tid = 0xFEDC_BA98L, metGame = 3, metLevel = 5, noIvs = false, ball = 11,
        nick = "FLAME", ot = "MAY",
    )

    @Test fun theIntsAreInTheBridgesOrder() {
        val v = mon.ints()
        assertEquals(SaveEditor.Mon.INTS, v.size)
        assertEquals(listOf(277, 36, 3, 13, 1), v.slice(0..4))
        assertEquals(listOf(52, 10, 98, 0), v.slice(5..8))
        assertEquals(listOf(31, 30, 29, 28, 27, 26), v.slice(9..14))
        assertEquals(listOf(4, 252, 0, 252, 0, 0), v.slice(15..20))
        assertEquals(listOf(1, 0, 88, 101), v.slice(21..24))
        assertEquals(listOf(1, 220), v.slice(25..26))
        assertEquals(listOf(3, 0, 1, 0), v.slice(27..30))
        assertEquals(listOf(46_656, 1), v.slice(31..32))
        assertEquals(listOf(3, 5, 0, 11), v.slice(34..37))
    }

    @Test fun aPokemonComesBackAsItWent() {
        assertEquals(mon, SaveEditor.Mon.of(mon.ints(), "FLAME", "MAY"))
    }

    @Test fun aTrainerIdPastTwoBillionStaysPositive() {
        // Gen 3's OT ID is 32 bits (its secret half on top): it crosses as an int and comes back unsigned.
        val back = SaveEditor.Mon.of(mon.ints(), "", "")
        assertEquals(0xFEDC_BA98L, back.tid)
        assertFalse(back.tid < 0)
    }

    @Test fun anEggCarriesItsMovesAndShininess() {
        val egg = SaveEditor.Egg(species = 258, nature = 13, ivs = List(6) { 31 }, moves = listOf(33, 45, 0, 0), shiny = true)
        assertEquals(listOf(258, 13, 31, 31, 31, 31, 31, 31, 33, 45, 0, 0, 1), egg.ints().toList())
    }

    @Test fun aNewMoveStartsWithNoBoostsAndGapsClose() {
        val moves = listOf(52, 10, 98, 0)
        val ups = listOf(3, 0, 1, 0)
        assertEquals(listOf(52, 45, 98, 0) to listOf(3, 0, 1, 0), withMove(moves, ups, 1, 45))
        assertEquals(listOf(10, 98, 0, 0) to listOf(0, 1, 0, 0), withMove(moves, ups, 0, 0))
        assertEquals(moves to ups, withMove(moves, ups, 0, 52))
        assertEquals(listOf(52, 10, 98, 45) to listOf(3, 0, 1, 0), withMove(moves, ups, 3, 45))
    }

    @Test fun theBridgesMoveListsAndProblemsRead() {
        val list = MoveList.of(intArrayOf(6, 33, MoveList.LEVEL, 5, 0, 15, MoveList.HM, 0, 1))!!
        assertEquals(6, list.missing)
        assertEquals(listOf(MoveList.Learn(33, MoveList.LEVEL, 5, 0), MoveList.Learn(15, MoveList.HM, 0, 1)), list.moves)
        assertEquals(null, MoveList.of(null))
        assertEquals(MoveInfo("NORMAL", 40, 35), MoveInfo.of("40|35|NORMAL"))
        assertEquals(MoveProblem("A|B", MoveProblem.LATER, 33, 2), MoveProblem.of("2|2|33|A|B"))
        assertEquals(MoveProblem("GUST", MoveProblem.NOT_HERE, 0), MoveProblem.ofSet("1|0|GUST"))
        assertEquals(null, MoveProblem.ofSet(""))
    }
}

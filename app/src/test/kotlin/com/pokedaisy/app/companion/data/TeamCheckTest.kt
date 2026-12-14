package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** [TeamCheck] on the desktop test's made-up chart (`linux/test_team_check.c`): the same inputs and the same answers,
 * so both apps give the same TEAM CHECK. */
class TeamCheckTest {
    /** Types: 0 FLAME, 1 WAVE, 2 LEAF (each beats the next round the circle), 3 PLAIN, 4 GHOST (PLAIN does nothing to
     * it). [swap] makes WAVE do 1x to FLAME, as a hack's chart might. */
    private class Chart : TeamCheck.Lookup {
        var swap = false
        private val species = listOf(255 to 255, 0 to 0, 1 to 1, 2 to 2, 3 to 3, 4 to 0, 255 to 255)
        /** type, power, kind */
        private val moves = listOf(
            Triple(255, 0, -1), Triple(0, 90, 1), Triple(1, 90, 1), Triple(2, 90, 1), Triple(3, 80, 0),
            Triple(3, 0, 2), Triple(3, 1, 0), Triple(255, 120, 0),
        )
        override fun types(species: Int) = this.species[species]
        override fun moveType(move: Int) = moves[move].first
        override fun movePower(move: Int) = moves[move].second
        override fun moveKind(move: Int) = moves[move].third
        private fun single(a: Int, d: Int): Int {
            if (a == 3 && d == 4) return 0
            if (a <= 2 && d <= 2) {
                if (swap && a == 1 && d == 0) return 100
                if ((a + 1) % 3 == d) return 50
                if ((d + 1) % 3 == a) return 200
                return if (a == d) 50 else 100
            }
            return 100
        }
        override fun mult(atk: Int, def1: Int, def2: Int): Int {
            val p = single(atk, def1)
            return if (def2 != def1 && def2 != 255) p * single(atk, def2) / 100 else p
        }
    }

    private fun mon(species: Int, level: Int, vararg moves: Int) = TeamCheck.Member(species, level, 40, 40, moves.toList())
    private fun foe(species: Int, level: Int, vararg moves: Int) = TeamCheck.Foe(species, level, moves.toList())

    private val l = Chart()
    private val party = listOf(mon(1, 20, 1, 4), mon(2, 18, 2, 0), mon(4, 22, 4, 0))
    private val team = listOf(foe(3, 21, 3, 0), foe(1, 22, 1, 0), foe(5, 24, 4, 0))

    @Test fun bestRiskAndLead() {
        val r = TeamCheck.check(l, party, team)
        assertEquals(3, r.known)
        with(r.rows[0]) { assertEquals(0, best); assertEquals(1, bestMove); assertEquals(200, bestPct); assertFalse(noAnswer) }
        with(r.rows[0]) { assertEquals(1, risk); assertEquals(3, riskMove); assertEquals(200, riskPct) }
        with(r.rows[1]) { assertEquals(1, best); assertEquals(200, bestPct); assertEquals(-1, risk) }
        with(r.rows[2]) { assertEquals(1, best); assertEquals(200, bestPct); assertFalse(noAnswer) }
        assertEquals(1, r.lead)
        assertEquals(2, r.leadHits)
    }

    @Test fun aHacksChart() {
        l.swap = true
        val r = TeamCheck.check(l, party, team)
        assertTrue(r.rows[1].noAnswer)
        assertEquals(100, r.rows[1].bestPct)
        assertTrue(r.rows[2].noAnswer)
        assertEquals(0, r.lead)
        assertEquals(1, r.leadHits)
    }

    @Test fun eggsAndFaintedSitOut() {
        val p = listOf(party[0].copy(egg = true), party[1].copy(hp = 0), party[2])
        val r = TeamCheck.check(l, p, team)
        with(r.rows[0]) { assertEquals(2, best); assertEquals(100, bestPct); assertTrue(noAnswer) }
        with(r.rows[2]) { assertEquals(-1, best); assertTrue(noAnswer) }
        assertEquals(2, r.lead)
        assertEquals(0, r.leadHits)
    }

    @Test fun movesThatDoNothing() {
        val r = TeamCheck.check(l, listOf(mon(4, 10, 5, 6, 7)), team.take(1))
        assertEquals(-1, r.rows[0].best)
        assertTrue(r.rows[0].noAnswer)
        assertEquals(-1, r.lead)
    }

    @Test fun unknownTypesAndReadTypes() {
        val odd = listOf(foe(6, 30, 4, 0), foe(3, 30, 3, 0))
        var r = TeamCheck.check(l, listOf(mon(4, 30, 1, 0)), odd)
        assertEquals(1, r.known)
        assertFalse(r.rows[0].known)
        assertTrue(r.rows[1].known)
        r = TeamCheck.check(l, listOf(mon(4, 30, 1, 0).copy(types = 0 to 0)), odd)
        assertEquals(200, r.rows[1].bestPct)
        r = TeamCheck.check(l, listOf(mon(4, 30, 1, 0).copy(types = 1 to 1)), odd)
        assertEquals(0, r.rows[1].risk)
        assertEquals(200, r.rows[1].riskPct)
    }

    @Test fun tiesGoToTheHigherLevel() {
        val r = TeamCheck.check(l, listOf(mon(1, 15, 1, 0), mon(1, 25, 1, 0)), team.take(1))
        assertEquals(1, r.rows[0].best)
        assertEquals(1, r.lead)
    }

    @Test fun times() {
        assertEquals("2X", TeamCheck.times(200))
        assertEquals("0.5X", TeamCheck.times(50))
        assertEquals("0.25X", TeamCheck.times(25))
        assertEquals("1.5X", TeamCheck.times(150))
        assertEquals("0X", TeamCheck.times(0))
    }
}

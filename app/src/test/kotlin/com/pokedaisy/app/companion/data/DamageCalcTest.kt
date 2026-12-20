package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

/** The BATTLE tab's damage ranges, the same cases as the desktop's linux/test_battle_calc.c. */
class DamageCalcTest {
    // Attack, Defense, Speed, Sp. Atk, Sp. Def.
    private val atk = listOf(100, 80, 50, 120, 80)
    private val def = listOf(80, 100, 50, 80, 90)
    private val flat = List(7) { 0 }

    private fun range(gen: Int, power: Int, kind: MoveKind?, stab: Boolean, pct: Int, burned: Boolean = false,
                      atkStages: List<Int> = flat, defStages: List<Int> = flat) =
        damageRange(gen, 50, atk, atkStages, def, defStages, power, kind, stab, pct, burned)

    @Test
    fun `gen 3 rolls last`() {
        assertEquals(31 to 37, range(3, 80, MoveKind.PHYSICAL, false, 100))
        assertEquals(93 to 110, range(3, 80, MoveKind.PHYSICAL, true, 200))
        assertEquals(40 to 48, range(3, 80, MoveKind.SPECIAL, false, 100))
        assertEquals(16 to 19, range(3, 80, MoveKind.PHYSICAL, false, 100, burned = true))
        assertEquals(91 to 108, range(3, 80, MoveKind.PHYSICAL, false, 100,
            atkStages = listOf(2, 0, 0, 0, 0, 0, 0), defStages = listOf(0, -1, 0, 0, 0, 0, 0)))
        assertEquals(0 to 0, range(3, 80, MoveKind.PHYSICAL, false, 0))
    }

    @Test
    fun `gen 4 and 5 roll before stab and the chart, gen 5 halves a burn last`() {
        assertEquals(92 to 110, range(4, 80, MoveKind.PHYSICAL, true, 200))
        assertEquals(92 to 110, range(5, 80, MoveKind.PHYSICAL, true, 200))
        assertEquals(16 to 19, range(4, 80, MoveKind.PHYSICAL, false, 100, burned = true))
        assertEquals(15 to 18, range(5, 80, MoveKind.PHYSICAL, false, 100, burned = true))
    }

    @Test
    fun `no range for status moves, fixed power or an unknown kind`() {
        assertNull(range(3, 0, MoveKind.STATUS, false, 100))
        assertNull(range(3, 1, MoveKind.PHYSICAL, false, 100))
        assertNull(range(5, 80, null, false, 100))
    }

    @Test
    fun `the share of the foe's HP and KO`() {
        assertEquals("31-37%", damageShare(31, 37, 100, 100)!!.label)
        assertEquals("31-37% KO?", damageShare(31, 37, 35, 100)!!.label)
        assertEquals("31-37% KO", damageShare(31, 37, 20, 100)!!.label)
        assertEquals("100% KO", damageShare(150, 180, 100, 100)!!.label)
        assertNull(damageShare(1, 2, 0, 0))
    }
}

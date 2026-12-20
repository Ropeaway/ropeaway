package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** REPEL STEPS' question: the desktop's test_repel_ask.c, case for case. */
class RepelAskTest {
    private val kinds = listOf(86 to 100, 83 to 200, 84 to 250)

    @Test
    fun sameKindOnceTheFieldIsFree() {
        val a = RepelAsk()
        val held = listOf(2, 1, 0)
        a.watch(kinds, 196, held, 0)
        a.watch(kinds, 1, held, 100)
        assertEquals(0, a.item)
        a.watch(kinds, 0, held, 200)
        assertEquals(83, a.item)
        assertFalse(a.open(false))
        assertTrue(a.open(true))
        assertEquals(83, a.answer(true))
        a.watch(kinds, 0, held, 300)
        assertFalse(a.open(true))
    }

    @Test
    fun weakestHeldAndNotNow() {
        val a = RepelAsk()
        val held = listOf(3, 0, 0)
        a.watch(kinds, 240, held, 0)
        a.watch(kinds, 0, held, 50)
        assertEquals(86, a.item)
        a.open(true)
        assertEquals(0, a.answer(false))
        assertFalse(a.asking)
    }

    @Test
    fun emptyBagAndLateQuestions() {
        val a = RepelAsk()
        a.watch(kinds, 50, listOf(0, 0, 0), 0)
        a.watch(kinds, 0, listOf(0, 0, 0), 10)
        assertFalse(a.open(true))
        a.watch(kinds, 50, listOf(1, 0, 0), 20)
        a.watch(kinds, 0, listOf(1, 0, 0), 30)
        a.watch(kinds, 0, listOf(1, 0, 0), 30 + RepelAsk.WAIT_MS + 1)
        assertFalse(a.open(true))
    }

    @Test
    fun usedAnotherWayOrBagRanDry() {
        val a = RepelAsk()
        val held = listOf(1, 0, 0)
        val none = listOf(0, 0, 0)
        a.watch(kinds, 10, held, 0)
        a.watch(kinds, 0, held, 1)
        a.open(true)
        a.watch(kinds, 100, none, 2)
        assertFalse(a.asking)
        a.watch(kinds, 0, none, 3)
        assertFalse(a.open(true))
        a.watch(kinds, 10, held, 4)
        a.watch(kinds, 0, held, 5)
        a.open(true)
        a.watch(kinds, 0, none, 6)
        assertFalse(a.asking)
    }
}

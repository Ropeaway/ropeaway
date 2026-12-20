package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

/** UNCAUGHT ALERT's latch (UncaughtAlert.kt; the desktop's linux/test_uncaught.c checks pd_uncaught.c the same way). */
class UncaughtAlertTest {
    private val walking = UncaughtSample(inBattle = false, trainer = null, menuUp = false, caughtKnown = true, foes = emptyList())
    private fun battle(vararg foes: UncaughtFoe, menu: Boolean = true, trainer: Boolean? = false, known: Boolean = true) =
        UncaughtSample(inBattle = true, trainer = trainer, menuUp = menu, caughtKnown = known, foes = foes.toList())
    private val pika = UncaughtFoe(25, caught = false, name = "PIKACHU")
    private val pidgey = UncaughtFoe(16, caught = true, name = "PIDGEY")
    private val rattata = UncaughtFoe(19, caught = false, name = "RATTATA")

    @Test
    fun `named once a battle, at its menu`() {
        val a = UncaughtAlert()
        assertNull(a.feed(walking))
        assertNull(a.feed(battle(rattata, menu = false))) // the last battle's foe, still in memory
        assertEquals(listOf("PIKACHU"), a.feed(battle(pika)))
        assertNull(a.feed(battle(pika)))
        assertNull(a.feed(walking))
        assertNull(a.feed(battle(pidgey))) // caught: nothing to say
    }

    @Test
    fun `never in a trainer's battle, nor before the Pokedex or the battle's kind is read`() {
        val a = UncaughtAlert()
        assertNull(a.feed(battle(pika, trainer = true)))
        a.feed(walking)
        assertNull(a.feed(battle(pika, trainer = null)))
        assertEquals(listOf("PIKACHU"), a.feed(battle(pika))) // read now: judged
        a.feed(walking)
        assertNull(a.feed(battle(pika, known = false)))
    }

    @Test
    fun `no menu read - a few samples in`() {
        val a = UncaughtAlert()
        repeat(UncaughtAlert.FOE_SAMPLES) { assertNull(a.feed(battle(pika, menu = false))) }
        assertEquals(listOf("PIKACHU"), a.feed(battle(pika, menu = false)))
    }

    @Test
    fun `double battles name both, two of a kind once, the caught one left out`() {
        val a = UncaughtAlert()
        assertEquals(listOf("PIKACHU", "RATTATA"), a.feed(battle(pika, rattata)))
        a.feed(walking)
        assertEquals(listOf("PIKACHU"), a.feed(battle(pika, pika)))
        a.feed(walking)
        assertEquals(listOf("RATTATA"), a.feed(battle(pidgey, rattata)))
    }

    @Test
    fun `the wild tally counts each kind once`() {
        assertEquals(1 to 2, wildCaughtTally(listOf(16 to true, 19 to false, 16 to true)))
        assertEquals(0 to 0, wildCaughtTally(emptyList()))
    }
}

package com.pokedaisy.app.n3ds

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

/** The 3DS SAVE EDITOR's page state over a fake editor (the editing itself is the desktop's, tested by its ctest). */
class Save3dsStateTest {
    @get:Rule val tmp = TemporaryFolder()

    private class Fake : Save3dsEditor {
        var cash = 100L
        override val title = "TEST"
        override val generation = 7
        override val money get() = cash
        override val moneyMax = 9_999_999L
        override fun setMoney(value: Long): String? = if (value > moneyMax) "too much" else { cash = value; null }
        override val pockets = listOf(Save3dsEditor.Pocket("ITEMS", 2, null), Save3dsEditor.Pocket("KEY ITEMS", 2, "locked"))
        override fun items(pocket: Int) = listOf(Save3dsEditor.Stack(1, 3), Save3dsEditor.Stack(0, 0))
        override fun setItem(pocket: Int, slot: Int, id: Int, count: Int): String? = null
        override fun itemMaxCount(pocket: Int, id: Int) = 999
        override val boxes = 32
        override val boxSlots = 30
        override fun mon(box: Int, slot: Int): Save3dsEditor.Mon? = null
        override fun setMon(box: Int, slot: Int, mon: Save3dsEditor.Mon): String? = null
        override fun heal() = 0
        override val speciesNames = listOf<String?>(null)
        override val moveNames = listOf<String?>(null)
        override val itemNames = listOf<String?>(null)
        override fun abilities(species: Int) = "A" to null
        override fun build() = ByteArray(0)
        override fun verify(bytes: ByteArray): String? = null
        override fun close() {}
    }

    @Test fun aRefusedChangeIsShownAndNothingCounts() {
        val f = Fake()
        val s = Save3dsState(f)
        val said = mutableListOf<String>()
        assertFalse(s.done(f.setMoney(10_000_000L), said::add))
        assertEquals(listOf("too much"), said)
        assertFalse(s.changed)
        assertEquals(0, s.version)
        assertTrue(s.done(f.setMoney(5L), said::add))
        assertTrue(s.changed)
        assertEquals(1, s.version)
        assertEquals(5L, f.money)
    }

    @Test fun backClimbsThePagesThenAsksBeforeDroppingEdits() {
        val s = Save3dsState(Fake())
        s.page = Save3dsState.Page.Pocket(0)
        assertTrue(s.back())
        assertTrue(s.page is Save3dsState.Page.Bag)
        assertTrue(s.back())
        assertTrue(s.page is Save3dsState.Page.Main)
        assertFalse(s.back()) // nothing changed: leave
        s.done(null) {}
        assertTrue(s.back())
        assertTrue(s.confirmDiscard)
        assertTrue(s.back())
        assertFalse(s.confirmDiscard)
    }

    @Test fun aMonGoesAcrossAsTheNativeSideReadsIt() {
        val mon = Save3dsEditor.Mon(25, 50, 3, 7, 1, listOf(1, 2, 3, 0), listOf(31, 30, 29, 28, 27, 26),
            listOf(252, 0, 6, 0, 0, 252), shiny = true, egg = false, hp = 90, maxHp = 100, nick = "N", contest = listOf(0, 170, 0, 0, 0, 9))
        val v = mon.ints()
        assertEquals(31, v.size) // pk_save3ds_jni.cpp's kMonInts
        assertEquals(mon, Save3dsEditor.Mon.of(v, "N"))
    }

    @Test fun aFileThatIsNoCartIsNotEditable() {
        val f = tmp.newFile("game.gba")
        assertFalse(Save3ds.editable(f))
        assertFalse(Save3ds.editable(tmp.newFile("blank.3ds")))
    }
}

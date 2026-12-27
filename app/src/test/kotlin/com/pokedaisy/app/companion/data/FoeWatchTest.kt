package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** The foe's tag follows the foe ([FoeWatch]): the desktop's test_foe_watch, on the same fixtures. */
class FoeWatchTest {
    /** A GBA's sprite list and sprite colours. */
    private class Screen(val oam: ByteArray = ByteArray(1024)) : MemoryReader {
        val pal = ByteArray(512)
        init { light(31) }
        override fun readCoreMemory(addr: Long, size: Int): ByteArray =
            if (addr >= 0x07000000L) (addr - 0x07000000L).toInt().let { oam.copyOfRange(it, it + size) }
            else (addr - 0x05000200L).toInt().let { pal.copyOfRange(it, it + size) }

        fun light(level: Int) {
            val c = level or (level shl 5) or (level shl 10)
            for (b in 0 until 16) { pal[b * 32 + 4] = c.toByte(); pal[b * 32 + 5] = (c shr 8).toByte() }
        }
        fun sprite(k: Int, shape: Int, x: Int, y: Int) {
            val a0 = (y and 255) or (shape shl 14)
            val a1 = (x and 511) or (3 shl 14)
            oam[k * 8] = a0.toByte(); oam[k * 8 + 1] = (a0 shr 8).toByte()
            oam[k * 8 + 2] = a1.toByte(); oam[k * 8 + 3] = (a1 shr 8).toByte()
        }
        fun off(k: Int) { oam[k * 8] = 160.toByte(); oam[k * 8 + 1] = 0; oam[k * 8 + 2] = 48; oam[k * 8 + 3] = 1 }
        fun box(x: Int) { sprite(7, 1, x, 14); sprite(8, 1, x + 64, 14) }
        fun foe() = sprite(10, 0, 144, 17)
        fun clear() { for (k in 0 until 128) off(k); sprite(5, 0, 126, 72); sprite(6, 0, 190, 72); sprite(9, 0, 40, 56) }
    }

    private fun FoeWatch.after(r: MemoryReader, reads: Int, menu: Boolean = false, tileMap: Long? = null): Boolean {
        var on = false
        repeat(reads) { on = step(r, tileMap, menu) }
        return on
    }

    @Test fun realGbaBattlesShowTheFoe() {
        for ((name, gMain) in listOf(
            "emerald_shiny_battle" to 0x030022c0L, "glazed_battle" to 0x030022c0L, "emerald_randomized_trainer" to 0x030022c0L,
            "firered_shiny_battle" to 0x030030f0L, "gaia_battle" to 0x030030f0L, "radical_red_battle" to 0x030030f0L,
            "lets_go_pikachu_battle" to 0x030030f0L,
        )) {
            val screen = Screen(FixtureMemoryReader.load(name).readCoreMemory(gMain + 0x38, 1024))
            assertTrue(name, FoeWatch().after(screen, FoeWatch.SETTLE))
        }
        assertFalse(FoeWatch().after(Screen(FixtureMemoryReader.load("emerald_vanilla").readCoreMemory(0x030022f8L, 1024)), 60))
    }

    @Test fun realGameBoyBattlesShowTheFoe() {
        for ((name, map, on) in listOf(
            Triple("red_battle", 0xC3A0L, true), Triple("gold_battle", 0xC3A0L, true), Triple("crystal_battle", 0xC4A0L, true),
            Triple("prism_battle", 0xC4A0L, true), Triple("polished_crystal_battle", 0xC1A0L, true),
            Triple("crystal_battle_party", 0xC4A0L, false), Triple("red_battle_party", 0xC3A0L, false),
        )) assertEquals(name, on, FoeWatch().after(FixtureMemoryReader.load(name), FoeWatch.SETTLE, tileMap = map))
    }

    @Test fun aBattleFromItsFirstFrameToItsLast() {
        val s = Screen()
        val w = FoeWatch()
        s.clear(); s.foe()
        assertFalse("the foe, no box yet", w.after(s, 60))
        for (x in -103 until 12 step 5) { s.box(x); assertFalse("sliding in", w.after(s, 1)) }
        s.box(12)
        assertFalse(w.after(s, 10))
        assertTrue("in place", w.after(s, 10))
        s.off(10)
        assertTrue("a hit's blink", w.after(s, 40))
        s.foe()
        assertTrue(w.after(s, 1))
        s.clear()
        assertFalse("the bag", w.after(s, 1))
        s.foe(); s.box(12)
        assertTrue("back from it", w.after(s, 20, menu = true))
        s.light(18)
        assertFalse("fading out", w.after(s, 1))
        s.light(31)
        assertTrue(w.after(s, 1))
        s.off(10)
        assertFalse("caught", w.after(s, FoeWatch.AWAY))
        s.foe()
        assertTrue(w.after(s, 1))
        s.off(7); s.off(8)
        assertFalse("fainted", w.after(s, 1))
    }

    @Test fun aBattleDrawnAnotherWayShowsItWithTheMenu() {
        val s = Screen().apply { clear() }
        val w = FoeWatch()
        assertFalse(w.after(s, 300))
        assertTrue(w.after(s, FoeWatch.NO_BOX, menu = true))
        assertFalse(w.after(s, 1))
    }
}

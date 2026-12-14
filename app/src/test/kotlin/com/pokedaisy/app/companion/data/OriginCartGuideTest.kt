package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * Origin HeartGold's GUIDE read from its cart: its formats pinned on made-up bytes (no game's). CartGuideRomTest checks
 * the real cart against the desktop's reader.
 */
class OriginCartGuideTest {
    @After
    fun reset() {
        originHeartGold = false
        OriginHeartGold.data = null
        activeGame = GameKind.FIRERED
    }

    private fun ByteArray.u16(at: Int, v: Int) { this[at] = v.toByte(); this[at + 1] = (v shr 8).toByte() }
    private fun ByteArray.u32(at: Int, v: Int) { u16(at, v and 0xFFFF); u16(at + 2, v ushr 16) }

    @Test
    fun `its teams - 28 bytes a mon, species past 1023`() {
        val t = byteArrayOf(0, 0, 0, 2)
        val p = ByteArray(56).also { p ->
            p.u16(6, 30); p.u16(8, 1100); p.u16(10, 234); p.u16(12, 33); p.u16(14, 45)
            p.u16(28 + 6, 32); p.u16(28 + 8, 25 or 0x800)                             // the form bits above 11 dropped
        }
        assertEquals(listOf("30 1100 234 33,45", "32 25 0 "), HgCartGuide.originTeam(t, p))
        // Any other size is retail's format (8 bytes a mon: level at 2, species at 4).
        val retail = ByteArray(8).also { it.u16(2, 9); it.u16(4, 16) }
        assertEquals(listOf("9 16 0 "), HgCartGuide.originTeam(byteArrayOf(0, 0, 0, 1), retail))
    }

    @Test
    fun `item balls from the map's own scripts - item sound, lock, 0x8004 the item, 0x8005 the count`() {
        val headers = ByteArray(HgCartGuide.MAP_HEADERS * 24)
        for (m in 0 until HgCartGuide.MAP_HEADERS) headers.u16(m * 24 + 16, 0xFFFF)
        headers.u16(2 * 24 + 16, 1); headers.u16(2 * 24 + 6, 3)                       // map 2: events 1, scripts 3
        val ev = ByteArray(4 + 4 + 64).also { e ->
            e.u32(4, 2)                                                                  // no background events, two objects
            e.u16(8 + 2, 87); e.u16(8 + 8, 1500); e.u16(8 + 10, 1)                       // the item ball: script 1
            e.u16(40 + 2, 3); e.u16(40 + 8, 1501); e.u16(40 + 10, 1)                     // someone else, same script
        }
        fun script(setvar: Int) = ByteArray(8 + 18).also { s ->
            s.u32(0, 4); s.u16(4, 0xFD13)
            byteArrayOf(0x49, 0, 0xDC.toByte(), 0x05, 0x60, 0, setvar.toByte(), 0, 0x04, 0x80.toByte()).copyInto(s, 8)
            s.u16(18, 42)
            byteArrayOf(setvar.toByte(), 0, 0x05, 0x80.toByte()).copyInto(s, 20)
            s.u16(24, 3)
        }
        val events = listOf(ByteArray(0), ev)
        assertEquals(listOf(CartItem(2, 42, 1500, 3, hidden = false)),
            HgCartGuide.ownScriptItems(headers, events) { if (it == 3) script(0x29) else null })
        assertTrue(HgCartGuide.ownScriptItems(headers, events) { if (it == 3) script(0x28) else null }.isEmpty())
    }

    @Test
    fun `its TMs run on past TM92`() {
        assertTrue(isOriginMachine(328) && isOriginMachine(427))
        assertTrue(isOriginMachine(OriginHeartGold.TM93_ITEM) && isOriginMachine(OriginHeartGold.TM93_ITEM + 37))
        assertFalse(isOriginMachine(OriginHeartGold.TM93_ITEM + 38) || isOriginMachine(327))
    }

    @Test
    fun `ORIGIN_HEARTGOLD once its cart is read - bosses by their aces, RED at his own id`() {
        // Kanto's leaders weaker than Johto's, as the hack has them; RED the strongest.
        val kanto = listOf("LT_SURGE", "SABRINA", "MISTY", "ERIKA", "JANINE", "BROCK", "BLAINE", "BLUE")
        val bosses = originBossKeys.mapIndexed { i, (key, id) ->
            val ace = when { key == "RED" -> 90; key in kanto -> 10 + kanto.indexOf(key); else -> 40 + i }
            "$key|$id|${ace - 1} 25 0 33;$ace 26 0 33"
        }
        val guide = CartGuide(emptyList(), bosses, listOf(CartItem(3, OriginHeartGold.TM93_ITEM, 1200, 1, hidden = false)),
            emptyList()) { hgHeaderPlaces[it] }
        activeGame = GameKind.HEARTGOLD
        originHeartGold = true
        assertNull(guideId(GameKind.HEARTGOLD, null))                                  // not read yet
        OriginHeartGold.data = OriginHeartGold.Data(emptyMap(), emptyMap(), emptyMap(), emptyMap(), IntArray(138), IntArray(0), guide)
        assertEquals(GuideId.ORIGIN_HEARTGOLD, guideId(GameKind.HEARTGOLD, null))
        val g = gameGuide(GuideId.ORIGIN_HEARTGOLD)!!
        assertEquals(22, g.bosses.size)
        assertEquals("LEADER LT. SURGE", g.bosses.first().title)
        assertEquals("RED", g.bosses.last().title)
        assertEquals(HG_TRAINER_FLAGS + OriginHeartGold.RED_TRAINER, g.bosses.last().done)
        assertTrue(g.pages.single().sections.first().entries.isNotEmpty())            // TM93 in WHERE IS
    }
}

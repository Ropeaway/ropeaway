package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * A Platinum-format hack's GUIDE read from its cart ([PtCartGuide], Renegade Platinum): the formats pinned on made-up bytes
 * (no game's). CartGuideRomTest checks real carts: retail Platinum against the generated tables, Renegade Platinum against
 * the desktop's reader.
 */
class PtCartGuideTest {
    @After
    fun reset() {
        renegadePlatinum = false
        RenegadePlatinum.data = null
        activeGame = GameKind.FIRERED
    }

    private fun ByteArray.u16(at: Int, v: Int) { this[at] = v.toByte(); this[at + 1] = (v shr 8).toByte() }
    private fun ByteArray.u32(at: Int, v: Int) { u16(at, v and 0xFFFF); u16(at + 2, v ushr 16) }

    /** Walking 20 (slot 0 level 3 species 403, its form bits above 10 dropped), the day's pair, surfing 10 (5-15). */
    private fun set(): ByteArray = ByteArray(PtCartGuide.SET_SIZE).also { d ->
        d.u32(0, 20); d.u32(4, 3); d.u32(8, 403 or (1 shl 10)); d.u32(108, 396); d.u32(112, 399)
        d.u32(204, 10); d[208] = 15; d[209] = 5; d.u32(212, 129)
    }

    @Test
    fun `the wild lines - gen_gen4_guide's Platinum format`() {
        val row = PtCartGuide.setRow(7, set()).split('|')
        assertEquals(listOf("E", "7", "20"), row.take(3))
        assertEquals("3:403", row[3].split(' ').first())
        assertEquals(12, row[3].split(' ').size)
        assertEquals("396,399", row[4])
        assertEquals("0,0", row[5])
        assertEquals("10", row[6])
        assertEquals("5-15:129", row[7].split(' ').first())
        assertEquals(14, row.size)
        // The headers: 593 of 24 bytes, the set a u16 at +14 (0xFFFF none); a short set is padded.
        val arm9 = ByteArray(100 + PtCartGuide.MAP_HEADERS * 24)
        for (m in 0 until PtCartGuide.MAP_HEADERS) arm9.u16(100 + m * 24 + 14, 0xFFFF)
        arm9.u16(100 + 3 * 24 + 14, 1)
        val rows = PtCartGuide.wildRows(arm9, 100, listOf(ByteArray(10), set().copyOf(380)))
        assertEquals("M|3|1", rows[0])
        assertEquals(2, rows.size)
        val world = Gen4World(rows, emptyList(), heartGold = false)
        assertEquals(403, world.encounters(0, 3, null).grass.first().species)
    }

    @Test
    fun `the items - Platinum's setvar (0x28) and its hidden table's flags (730 + index)`() {
        val arm9 = ByteArray(PtCartGuide.MAP_HEADERS * 24 + 16)
        arm9.u16(2 * 24 + 16, 1)                                                     // map 2's events: file 1
        val hidden = PtCartGuide.MAP_HEADERS * 24
        arm9.u16(hidden + 8, 26); arm9[hidden + 10] = 2; arm9.u16(hidden + 14, 5)    // entry 1: item 26 x2, index 5
        // One background event running 8005 (index 5: entry 1), one item ball (sprite 87) running 7000 with flag 1200.
        val ev = ByteArray(4 + 20 + 4 + 32).also { e ->
            e.u32(0, 1); e.u16(4, 8005); e.u32(24, 1); e.u16(28 + 2, 87); e.u16(28 + 8, 1200); e.u16(28 + 10, 7000)
        }
        val scripts = ByteArray(8 + 12).also { s ->
            s.u32(0, 4); s.u16(4, 0xFD13)
            val at = 8
            s[at] = 0x28; s[at + 2] = 0x08; s[at + 3] = 0x80.toByte(); s.u16(at + 4, 50)
            s[at + 6] = 0x28; s[at + 8] = 0x09; s[at + 9] = 0x80.toByte(); s.u16(at + 10, 1)
        }
        val items = HgCartGuide.items(arm9, 0, listOf(ByteArray(0), ev), scripts, hidden, PtCartGuide.ITEMS)
        assertEquals(listOf(CartItem(2, 26, 735, 2, hidden = true), CartItem(2, 50, 1200, 1, hidden = false)), items)
        // By position instead (HeartGold's way), 8005 is entry 5: nothing there.
        assertEquals(1, HgCartGuide.items(arm9, 0, listOf(ByteArray(0), ev), scripts, hidden, PtCartGuide.ITEMS.copy(hiddenByIndex = false)).size)
        // HeartGold's setvar (0x29) doesn't read Platinum's scripts.
        assertEquals(1, HgCartGuide.items(arm9, 0, listOf(ByteArray(0), ev), scripts, hidden, PtCartGuide.ITEMS.copy(setvar = 0x29)).size)
    }

    @Test
    fun `RENEGADE_PLATINUM once its cart is read - Platinum's bosses with its teams, WHERE IS from its items`() {
        val bosses = ptBossKeys.map { (key, id) -> "$key|$id|${10 + id % 40} 403 0 33" }
        val guide = CartGuide(listOf("M|3|1", PtCartGuide.setRow(1, set())), bosses,
            listOf(CartItem(3, 330, 1200, 1, hidden = false)), emptyList()) { mapPlaceIdsPlatinum[it] }
        val data = RenegadePlatinum.Data(emptyMap(), emptyMap(), emptyMap(), emptyMap(), IntArray(100), ByteArray(0), IntArray(0), guide)
        activeGame = GameKind.PLATINUM
        renegadePlatinum = true
        assertNull(guideId(GameKind.PLATINUM, null))                                 // not read yet
        RenegadePlatinum.data = data
        assertEquals(GuideId.RENEGADE_PLATINUM, guideId(GameKind.PLATINUM, null))
        val g = gameGuide(GuideId.RENEGADE_PLATINUM)!!
        assertEquals("LEADER ROARK", g.bosses.first().title)
        assertEquals(13, g.bosses.size)
        assertTrue(g.pages.single().sections.first().entries.isNotEmpty())          // TM03 (item 330) in WHERE IS
        renegadePlatinum = false
        assertEquals(GuideId.PLATINUM, guideId(GameKind.PLATINUM, null))
    }
}

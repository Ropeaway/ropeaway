package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * A DS hack's GUIDE read from its cart ([CartGuide], [HgCartGuide]): the formats pinned on made-up bytes (no game's).
 * CartGuideRomTest checks the same code against real carts when their paths are given.
 */
class CartGuideTest {
    private val dir = kotlin.io.path.createTempDirectory("cart-guide").toFile()

    @After
    fun reset() {
        sacredGold = false
        SacredGold.data = null
        activeGame = GameKind.FIRERED
        dir.deleteRecursively()
    }

    private fun ByteArray.u16(at: Int, v: Int) { this[at] = v.toByte(); this[at + 1] = (v shr 8).toByte() }
    private fun ByteArray.u32(at: Int, v: Int) { u16(at, v and 0xFFFF); u16(at + 2, v ushr 16) }

    /** A HeartGold wild set: walking 10 (levels 3.., morning species 16, day 19 and night 163 in slot 0), no surfing,
     *  the super rod 50 (5 x level 20-25 species 129), the night's fish 130. */
    private fun set(): ByteArray = ByteArray(196).also { d ->
        d[0] = 10; d[5] = 50
        for (i in 0 until 12) { d[8 + i] = (3 + i).toByte(); d.u16(20 + 2 * i, 16); d.u16(44 + 2 * i, 19); d.u16(68 + 2 * i, 16) }
        d.u16(68, 163)
        for (i in 0 until 5) { d[168 + 4 * i] = 20; d[169 + 4 * i] = 25; d.u16(170 + 4 * i, 129) }
        d.u16(192, 130)
    }

    @Test
    fun `a wild set - HeartGold's format as the generator writes it, a way with no rate listing nothing`() {
        val row = HgCartGuide.setRow(4, set())
        val f = row.split('|')
        assertEquals("E", f[0])
        assertEquals("4", f[1])
        assertEquals("10", f[2])
        assertEquals("3:16,19,163", f[3].split(' ')[0])
        assertEquals("14:16,19,16", f[3].split(' ')[11])
        assertEquals(listOf("0", ""), f.subList(4, 6))            // surfing: no rate, no slots
        assertEquals("50", f[12])
        assertEquals("20-25:129", f[13].split(' ').first())
        assertEquals("130", f[14])
        assertEquals(15, f.size)
    }

    @Test
    fun `the map headers - a map's set from its header's first byte, 0xFF none, and Gen4World reads the lines`() {
        val arm9 = ByteArray(0x100 + HgCartGuide.MAP_HEADERS * 24)
        for (m in 0 until HgCartGuide.MAP_HEADERS) arm9[0x100 + m * 24] = 0xFF.toByte()
        arm9[0x100 + 33 * 24] = 1
        val rows = HgCartGuide.wildRows(arm9, 0x100, listOf(ByteArray(196), set().copyOf(150)))   // a short member is padded
        assertTrue(rows.last().endsWith("|0"))   // the night fish, cut off
        assertEquals(listOf("M|33|1"), rows.filter { it.startsWith("M|") })
        assertEquals(1, rows.count { it.startsWith("E|1|") })
        val world = Gen4World(listOf(rows.joinToString("\n")), emptyList(), heartGold = true)
        val here = world.encounters(0, 33, null)
        assertTrue(here.grass.isNotEmpty())
        assertTrue(here.grass.all { it.species in setOf(16, 19, 163) })
        assertTrue(world.encounters(0, 34, null).grass.isEmpty())
    }

    @Test
    fun `a trainer's team - Gen 4's records with and without items and moves`() {
        // Type 3: an item and four moves (18 bytes a mon); two mons.
        val p = ByteArray(36).also { d ->
            d.u16(2, 12); d.u16(4, 84 or (1 shl 10)); d.u16(6, 0); d.u16(8, 332); d.u16(10, 355); d.u16(12, 98); d.u16(14, 45)
            d.u16(20, 15); d.u16(22, 17); d.u16(24, 155); d.u16(26, 355); d.u16(28, 332)
        }
        assertEquals(listOf("12 84 0 332,355,98,45", "15 17 155 355,332"), HgCartGuide.team(byteArrayOf(3, 0, 0, 2), p))
        // Type 0: 8 bytes, level and species only.
        assertEquals(listOf("5 25 0 "), HgCartGuide.team(byteArrayOf(0, 0, 0, 1), ByteArray(8).also { it.u16(2, 5); it.u16(4, 25) }))
        // A key whose trainer the cart lacks, or with no team, is left out.
        val rows = HgCartGuide.bossRows(listOf("A" to 0, "B" to 1, "C" to 9), { if (it < 2) byteArrayOf(0, 0, 0, it.toByte()) else null },
            { ByteArray(8).also { d -> d.u16(2, 5); d.u16(4, 25) } })
        assertEquals(listOf("B|1|5 25 0 "), rows)
    }

    @Test
    fun `the items - a hidden item's table entry and an item ball's script, other objects skipped`() {
        val arm9 = ByteArray(0x40 + HgCartGuide.MAP_HEADERS * 24 + HgCartGuide.HIDDEN_COUNT * 8)
        val headers = 0x40
        val hidden = headers + HgCartGuide.MAP_HEADERS * 24
        for (m in 0 until HgCartGuide.MAP_HEADERS) arm9.u16(headers + m * 24 + 16, 5)  // no such events bank
        arm9.u16(headers + 7 * 24 + 16, 1)
        arm9.u16(hidden + 8, 92); arm9[hidden + 10] = 2; arm9.u16(hidden + 14, 17)       // entry 1: 2 x item 92, flag index 17
        // Events: one background event (script 8001), then three objects: a ball (7001), a person, a ball with no script.
        val ev = ByteArray(4 + 20 + 4 + 3 * 32).also { e ->
            e.u32(0, 1); e.u16(4, 8001)
            e.u32(24, 3)
            val o = 28
            e.u16(o + 2, 87); e.u16(o + 8, 1218); e.u16(o + 10, 7001)
            e.u16(o + 32 + 2, 5); e.u16(o + 32 + 10, 7000)
            e.u16(o + 64 + 2, 87); e.u16(o + 64 + 10, 0)
        }
        // The item scripts: two entries, the second setvar 0x8008 = 312, 0x8009 = 1.
        val scripts = ByteArray(10 + 12 + 12).also { s ->
            s.u32(0, 4); s.u32(4, 12); s.u16(8, 0xFD13)
            val b = 8 + 12
            s[b] = 0x29; s[b + 2] = 0x08; s[b + 3] = 0x80.toByte(); s.u16(b + 4, 312)
            s[b + 6] = 0x29; s[b + 8] = 0x09; s[b + 9] = 0x80.toByte(); s.u16(b + 10, 1)
        }
        val items = HgCartGuide.items(arm9, headers, listOf(ByteArray(0), ev), scripts, hidden)
        assertEquals(listOf(CartItem(7, 92, 817, 2, hidden = true), CartItem(7, 312, 1218, 1, hidden = false)), items)
        // No hidden table found: only the ball.
        assertEquals(listOf(CartItem(7, 312, 1218, 1, hidden = false)), HgCartGuide.items(arm9, headers, listOf(ByteArray(0), ev), scripts, null))
    }

    @Test
    fun `the evolutions - Gen 4's methods, targets past the last species dropped`() {
        val records = mapOf(
            1 to ByteArray(42).also { it.u16(0, 7); it.u16(2, 82); it.u16(4, 2); it.u16(6, 4); it.u16(8, 30); it.u16(10, 600) },
            2 to ByteArray(42),
        )
        val links = HgCartGuide.evolutions(493, 7) { records[it] }
        assertEquals(listOf(EvoLink(1, 2, listOf(EvoReq.UseItem(82)))), links)
    }

    @Test
    fun `WHERE IS - each TM's and evolution item's spots, done once all are picked up`() {
        val guide = CartGuide(
            wild = emptyList(), bosses = emptyList(),
            items = listOf(
                CartItem(3, 330, 900, 1, hidden = false), CartItem(9, 330, 901, 1, hidden = true),
                CartItem(3, 82, 902, 1, hidden = false), CartItem(3, 17, 903, 1, hidden = false),
            ),
            evolutions = listOf(EvoLink(1, 2, listOf(EvoReq.UseItem(82)))),
        ) { it }
        val page = cartWhereIs(guide, ::isGen4Machine) { if (it == 3) "Route 31" else null }!!
        assertEquals("WHERE IS", page.title)
        assertEquals(listOf("TMs AND HMs", "EVOLUTION ITEMS"), page.sections.map { it.heading })
        val tm = page.sections[0].entries.single()
        assertEquals(Have.Flags(listOf(900, 901)), tm.have)
        assertEquals("In ROUTE 31.", tm.hint)
        assertEquals("Lying around ROUTE 31. Hidden around AREA 9.", tm.answer)
        assertEquals(Have.Flags(listOf(902)), page.sections[1].entries.single().have)
        // HERE's ITEMS by place: every spot, the item no page lists included.
        assertEquals(3, guide.areas.getValue(3).size)
        assertEquals(setOf(3, 9), guide.areas.keys)
    }

    @Test
    fun `Have Flags - every flag set`() {
        val ctx = GuideContext(SaveProgress(byteArrayOf(0b0000_0110), ByteArray(0)), null, null)
        assertTrue(ctx.has(Have.Flags(listOf(1, 2))))
        assertEquals(false, ctx.has(Have.Flags(listOf(1, 5))))
        assertEquals(false, ctx.has(Have.Flags(emptyList())))
    }

    /** A Sacred Gold-layout cart with a guide: map 33's set in each version's archive, every boss's trainer, one ball. */
    private fun cart(code: String): java.io.File {
        val arm9 = ByteArray(SacredGold.MAP_HEADERS_ARM9 + HgCartGuide.MAP_HEADERS * 24 + 0x730 + HgCartGuide.HIDDEN_COUNT * 8)
        for (m in 0 until HgCartGuide.MAP_HEADERS) arm9[SacredGold.MAP_HEADERS_ARM9 + m * 24] = if (m < 120) 0 else 0xFF.toByte()
        arm9[SacredGold.MAP_HEADERS_ARM9 + 33 * 24] = 1
        val hg = listOf(ByteArray(196), set())
        val ss = listOf(ByteArray(196), set().also { it.u16(20, 25) })   // SoulSilver's: morning slot 0 is species 25
        val trainers = 1000
        return NdsTestCart(code, arm9 = arm9, files = mapOf(
            "/a/0/0/2" to NdsTestCart.narc(List(4) { ByteArray(44) }),
            "/a/0/1/1" to NdsTestCart.narc(List(4) { ByteArray(16) }),
            SacredGold.ENCOUNTERS_HG to NdsTestCart.narc(hg),
            SacredGold.ENCOUNTERS_SS to NdsTestCart.narc(ss),
            "/a/0/3/2" to NdsTestCart.narc(listOf(ByteArray(8))),
            "/a/0/1/2" to NdsTestCart.narc(List(142) { ByteArray(4).also { it.u16(0, 0xFD13) } }),
            "/a/0/5/5" to NdsTestCart.narc(List(trainers) { byteArrayOf(0, 0, 0, 1) }),
            "/a/0/5/6" to NdsTestCart.narc(List(trainers) { id -> ByteArray(8).also { it.u16(2, 10 + id % 50); it.u16(4, 25) } }),
            "/a/0/3/4" to NdsTestCart.narc(List(494) { ByteArray(42) }),
        )).write(dir, "$code.nds")
    }

    @Test
    fun `Sacred Gold and Storm Silver - each version's own wild sets, the guide once read, none before`() {
        for ((code, kind, morning) in listOf(
            Triple(SacredGold.CODE_SACRED_GOLD, GameKind.HEARTGOLD, 16), Triple(SacredGold.CODE_STORM_SILVER, GameKind.SOULSILVER, 25),
        )) {
            val data = NdsArt.readSacredGold(cart(code))!!
            val guide = assertNotNull(data.guide).let { data.guide!! }
            assertTrue(code, "M|33|1" in guide.wild)
            assertTrue(code, guide.wild.any { it.startsWith("E|1|10|3:$morning,19,163 ") })
            assertEquals(code, 22, guide.bosses.size)
            activeGame = kind
            sacredGold = true
            SacredGold.data = null
            assertNull(code, guideId(kind, null))
            SacredGold.data = data
            assertEquals(code, GuideId.SACRED_GOLD, guideId(kind, null))
            val g = gameGuide(GuideId.SACRED_GOLD)!!
            assertTrue(code, g.bosses.isNotEmpty())
            assertEquals(code, "LEADER FALKNER", g.bosses.first().title)
            assertEquals(code, listOf(TrainerMon(25, 30, 0, emptyList())), g.world!!.party(20, null))
            // Retail keeps its own guide.
            sacredGold = false
            assertEquals(code, if (kind == GameKind.HEARTGOLD) GuideId.HEARTGOLD else GuideId.SOULSILVER, guideId(kind, null))
        }
    }
}

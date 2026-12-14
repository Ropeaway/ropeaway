package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/**
 * A Black 2-format hack's GUIDE read from its cart ([Gen5CartGuide]): the formats pinned on made-up bytes (no game's), and
 * read through [NdsArt.readGen5Hack] from a made-up Redux cart ([NdsTestCart]). CartGuideRomTest checks real carts.
 */
class Gen5CartGuideTest {
    private val dir = kotlin.io.path.createTempDirectory("gen5-cart-guide").toFile()

    @After
    fun reset() {
        gen5Hack = false
        Gen5Hack.data = null
        activeGame = GameKind.FIRERED
        dir.deleteRecursively()
    }

    private fun ByteArray.u16(at: Int, v: Int) { this[at] = v.toByte(); this[at + 1] = (v shr 8).toByte() }

    /** One season's block: grass 20 (slot 0 species 504 level 2-4, the form bits above 10 dropped), fishing 5. */
    private fun block(grassSpecies: Int = 504): ByteArray = ByteArray(Gen5CartGuide.BLOCK).also { b ->
        b[0] = 20; b[5] = 5
        b.u16(0x08, grassSpecies or (1 shl 11)); b[0x0A] = 2; b[0x0B] = 4
        b.u16(0xC0, 129); b[0xC2] = 10; b[0xC3] = 25
    }

    /** Three zones: zone 1 on set 1 (one block, its other bits above 12 set), zone 2 on set 2 (four seasons), zone 0 none. */
    private fun zones(): ByteArray = ByteArray(3 * 48).also { z ->
        z.u16(0x14, 0x1FFF)
        z.u16(48 + 0x14, 0xE001); z[48 + 0x1A] = 40; z.u16(48 + 0x16, 1)
        z.u16(96 + 0x14, 2); z[96 + 0x1A] = 41; z.u16(96 + 0x16, 5)
    }

    @Test
    fun `the wild lines - gen_gen5_guide's format, a season each for a seasonal set, -1 for one all year`() {
        val rows = Gen5CartGuide.wildRows(zones(), listOf(null, block(), block(506) + block() + block() + ByteArray(Gen5CartGuide.BLOCK)))
        assertEquals(listOf("M|1|1", "M|2|2"), rows.filter { it.startsWith("M|") })
        val e = rows.filter { it.startsWith("E|") }
        assertEquals(listOf("E|1|-1|", "E|2|0|", "E|2|1|", "E|2|2|", "E|2|3|"), e.map { it.split('|').take(3).joinToString("|") + "|" })
        val f = e.first().split('|')
        assertEquals(3 + 14, f.size)
        assertEquals("20", f[3])
        assertEquals("2-4:504", f[4].split(' ').first())
        assertEquals(12, f[4].split(' ').size)
        assertEquals("5", f[13])
        assertEquals("10-25:129", f[14].split(' ').first())
        // Gen5World reads them: zone 2's grass in spring is the other species, in winter none.
        val world = Gen5World(listOf(rows.joinToString("\n")), emptyList())
        assertTrue(world.seasonal(2))
        assertEquals(listOf(504), world.encounters(0, 1, null).grass.map { it.species })
    }

    @Test
    fun `a trainer's team - Gen 5's records, the level a byte, the species's low 11 bits`() {
        val p = ByteArray(18).also { d -> d[2] = 11; d.u16(4, 504); d.u16(8, 155); d.u16(10, 33); d.u16(12, 39) }
        assertEquals(listOf("11 504 155 33,39"), Gen5CartGuide.team(byteArrayOf(3, 0, 0, 1), p))
        assertEquals(listOf("13 506 0 "), Gen5CartGuide.team(byteArrayOf(0, 0, 0, 1), ByteArray(8).also { it[2] = 13; it.u16(4, 506) }))
    }

    /** Zone 1's events: one piece of furniture, then two people: an item ball (script 7001, flag 300) and one without a flag. */
    private fun events(): ByteArray = ByteArray(8 + 0x14 + 2 * 0x24).also { d ->
        d[4] = 1; d[5] = 2
        val o = 8 + 0x14
        d.u16(o + 8, 300); d.u16(o + 10, 7001)
        d.u16(o + 0x24 + 10, 7000)
    }

    /** Two item scripts, the second giving 3 of item 50. */
    private fun scripts(): ByteArray = ByteArray(8 + 4 + 16 + 16).also { s ->
        s.u16(0, 4); s.u16(4, 20); s.u16(8, 0xFD13)
        val b = 28                                                      // script 1: 4 + 4 + 20
        s[b + 2] = 0x28; s[b + 3] = 0; s[b + 4] = 0x0C; s[b + 5] = 0x80.toByte(); s.u16(b + 6, 50)
        s[b + 8] = 0x28; s[b + 9] = 0; s[b + 10] = 0x0D; s[b + 11] = 0x80.toByte(); s.u16(b + 12, 3)
    }

    @Test
    fun `the item balls - a person running 7000 + n with a flag, from its zone's event file`() {
        val items = Gen5CartGuide.items(zones(), listOf(null, events()), scripts())
        assertEquals(listOf(CartItem(1, 50, 300, 3, hidden = false)), items)
    }

    @Test
    fun `the evolutions - Gen 5's methods (7 a trade for a species, the rest one later)`() {
        val record = ByteArray(42).also { it.u16(0, 8); it.u16(2, 82); it.u16(4, 2); it.u16(6, 4); it.u16(8, 30); it.u16(10, 3) }
        val links = HgCartGuide.evolutions(649, 7, Gen4Dex::gen5EvoReqs) { if (it == 1) record else null }
        assertEquals(listOf(EvoLink(1, 2, listOf(EvoReq.UseItem(82))), EvoLink(1, 3, listOf(EvoReq.Level(30)))), links)
    }

    /** A guide's files: zone 1's set, every Black 2 boss's trainer, one item ball. */
    private fun guideFiles(): Map<String, ByteArray> {
        val trainers = 800
        return mapOf(
            "/a/0/1/6" to NdsTestCart.narc(List(650) { ByteArray(44) }),
            "/a/0/2/1" to NdsTestCart.narc(List(12) { ByteArray(36) }),
            "/a/0/1/2" to NdsTestCart.narc(listOf(zones())),
            "/a/1/2/7" to NdsTestCart.narc(listOf(ByteArray(Gen5CartGuide.BLOCK), block(), block(506) + block() + block() + block())),
            "/a/0/9/1" to NdsTestCart.narc(List(trainers) { byteArrayOf(0, 0, 0, 1) }),
            "/a/0/9/2" to NdsTestCart.narc(List(trainers) { id -> ByteArray(8).also { it[2] = (10 + id % 50).toByte(); it.u16(4, 504) } }),
            "/a/1/2/6" to NdsTestCart.narc(listOf(ByteArray(8), events())),
            "/a/0/5/6" to NdsTestCart.narc(List(Gen5CartGuide.ITEM_SCRIPTS + 1) { if (it == Gen5CartGuide.ITEM_SCRIPTS) scripts() else ByteArray(4) }),
            "/a/0/1/9" to NdsTestCart.narc(List(650) { ByteArray(42) }),
        )
    }

    /** The Redux layout ([Gen5HackTest]'s) with [guideFiles]. */
    private fun redux(code: String, ram: Int): File {
        val chart = ByteArray(18 * 18) { 4 }
        return NdsTestCart(code, files = guideFiles(), overlays = List(168) { if (it == 167) chart else ByteArray(4) },
            overlayTableOffset = 0x9EE00, overlayRam = { if (it == 167) ram else 0x02200000 }).write(dir, "$code.nds")
    }

    /** Black's layout (Blaze Black's): zone 1 on set 1, the whole +0x14 the set (0xFFFF none), a zone's event file its own. */
    private fun bwZones(): ByteArray = ByteArray(3 * 48).also { z ->
        z.u16(0x14, 0xFFFF)
        z.u16(48 + 0x14, 1); z[48 + 0x1A] = 40; z.u16(48 + 0x16, 7)            // +0x16 isn't Black's event file
        z.u16(96 + 0x14, 0xFFFF); z[96 + 0x1A] = 41
    }

    @Test
    fun `Black's files - the whole word the set, a zone's own event file`() {
        assertEquals(listOf("M|1|1"), Gen5CartGuide.wildRows(bwZones(), listOf(null, block()), 0xFFFF).filter { it.startsWith("M|") })
        assertEquals(listOf(CartItem(1, 50, 300, 3, hidden = false)), Gen5CartGuide.items(bwZones(), listOf(null, events()), scripts(), byHeader = false))
        assertEquals(emptyList<CartItem>(), Gen5CartGuide.items(bwZones(), listOf(null, events()), scripts()))
    }

    /** Blaze Black's guide files: Black's archives, every Black boss's trainer, one item ball. */
    private fun bwGuideFiles(): Map<String, ByteArray> {
        val trainers = 616
        return mapOf(
            "/a/0/1/6" to NdsTestCart.narc(List(650) { ByteArray(44) }),
            "/a/0/2/1" to NdsTestCart.narc(List(12) { ByteArray(36) }),
            "/a/0/1/2" to NdsTestCart.narc(listOf(bwZones())),
            "/a/1/2/6" to NdsTestCart.narc(listOf(ByteArray(Gen5CartGuide.BLOCK), block())),
            "/a/0/9/2" to NdsTestCart.narc(List(trainers) { byteArrayOf(0, 0, 0, 1) }),
            "/a/0/9/3" to NdsTestCart.narc(List(trainers) { id -> ByteArray(8).also { it[2] = (10 + id % 50).toByte(); it.u16(4, 504) } }),
            "/a/1/2/5" to NdsTestCart.narc(listOf(ByteArray(8), events())),
            "/a/0/5/7" to NdsTestCart.narc(List(865) { if (it == 864) scripts() else ByteArray(4) }),
            "/a/0/1/9" to NdsTestCart.narc(List(650) { ByteArray(42) }),
        )
    }

    @Test
    fun `Blaze Black - its guide read from its cart in Black's files, BLACK_HACK once read, Volt White none`() {
        val spaced: (ByteArray) -> Unit = { it[0x09] = ' '.code.toByte(); it[0x0A] = ' '.code.toByte() }
        val data = NdsArt.readGen5Hack(NdsTestCart("IRBO", files = bwGuideFiles(), header = spaced).write(dir, "blaze.nds"))!!
        assertEquals(Gen5Hack.Kind.UNOVA, data.kind)
        val guide = data.guide!!
        assertTrue("M|1|1" in guide.wild)
        assertEquals(bwBossKeys.size, guide.bosses.size)
        assertEquals(listOf(CartItem(1, 50, 300, 3, hidden = false)), guide.items)
        assertEquals(40, guide.placeOf(1))
        activeGame = GameKind.BLACK
        gen5Hack = true
        Gen5Hack.data = data
        assertEquals(GuideId.BLACK_HACK, guideId(GameKind.BLACK, null))
        val g = gameGuide(GuideId.BLACK_HACK)!!
        assertEquals("STRIATON GYM LEADER", g.bosses.first().title)
        assertEquals(listOf(TrainerMon(504, 21, 0, emptyList())), g.world!!.party(11, null))
        assertEquals(setOf(40), allAreaThings(GuideId.BLACK_HACK).keys)
        gen5Hack = false
        assertEquals(GuideId.BLACK, guideId(GameKind.BLACK, null))
        // Volt White: the same files under White's code read no guide (no cart of it was checked), so none, as before.
        val volt = NdsArt.readGen5Hack(NdsTestCart("IRAO", files = bwGuideFiles(), header = spaced).write(dir, "volt.nds"))!!
        assertNull(volt.guide)
        activeGame = GameKind.WHITE
        gen5Hack = true
        Gen5Hack.data = volt
        assertNull(guideId(GameKind.WHITE, null))
    }

    @Test
    fun `Moon Black 2 - the same guide read from its cart, Black 2's under its own`() {
        val moon = NdsTestCart("IREO", arm9SizeField = 0x73540, files = guideFiles(),
            header = { NdsTestCart.le32(0x7A200).copyInto(it, 0x30) }).write(dir, "moon.nds")
        val data = NdsArt.readGen5Hack(moon)!!
        assertEquals(Gen5Hack.Kind.MOON_BLACK2, data.kind)
        val guide = data.guide!!
        assertEquals(b2w2BossKeys.size, guide.bosses.size)
        assertEquals(listOf(CartItem(1, 50, 300, 3, hidden = false)), guide.items)
        activeGame = GameKind.BLACK2
        gen5Hack = true
        Gen5Hack.data = data
        assertEquals(GuideId.BLACK2_HACK, guideId(GameKind.BLACK2, null))
        assertEquals("LEADER CHEREN", gameGuide(GuideId.BLACK2_HACK)!!.bosses.first().title)
    }

    @Test
    fun `Redux - the guide read from the cart, BLACK2_HACK once read, retail's guide otherwise`() {
        for ((code, ram, kind) in listOf(Triple("IREO", 0x02199740, GameKind.BLACK2), Triple("IRDO", 0x02199780, GameKind.WHITE2))) {
            val data = NdsArt.readGen5Hack(redux(code, ram))!!
            val guide = assertNotNull(data.guide).let { data.guide!! }
            assertTrue(code, "M|1|1" in guide.wild)
            assertEquals(code, b2w2BossKeys.size, guide.bosses.size)
            assertEquals(code, listOf(CartItem(1, 50, 300, 3, hidden = false)), guide.items)
            assertEquals(code, 41, guide.placeOf(2))
            activeGame = kind
            gen5Hack = true
            Gen5Hack.data = null
            assertNull(code, guideId(kind, null))
            Gen5Hack.data = data
            assertEquals(code, GuideId.BLACK2_HACK, guideId(kind, null))
            assertEquals(code, 40, areaSection(kind, 1, 0))                         // the cart's place, not retail's
            val g = gameGuide(GuideId.BLACK2_HACK)!!
            assertEquals(code, "LEADER CHEREN", g.bosses.first().title)
            assertEquals(code, listOf(TrainerMon(504, 16, 0, emptyList())), g.world!!.party(156, null))
            assertEquals(code, setOf(40), allAreaThings(GuideId.BLACK2_HACK).keys)
            gen5Hack = false
            assertEquals(code, if (kind == GameKind.BLACK2) GuideId.BLACK2 else GuideId.WHITE2, guideId(kind, null))
        }
    }
}

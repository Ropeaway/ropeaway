package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/**
 * HeartFelt Gold (HeartfeltGold): HeartGold's reader over its grown bag on a new game played headless (the
 * heartfelt_gold fixture's README, the same the desktop's test reads), the check on its header, and its tables read
 * from a made-up cart ([NdsTestCart]: no game's bytes) the way the real one keeps them.
 */
class HeartfeltGoldTest {
    private val dir = kotlin.io.path.createTempDirectory("heartfelt-gold").toFile()

    @After
    fun reset() {
        heartfeltGold = false
        HeartfeltGold.data = null
        activeGame = GameKind.FIRERED
        romGameCode = ""
        dir.deleteRecursively()
    }

    private fun read(): Telemetry {
        activeGame = GameKind.HEARTGOLD
        heartfeltGold = true
        romLanguage = 'E'
        romGameCode = HeartfeltGold.CODE
        return readGen4Telemetry(FixtureMemoryReader.load("heartfelt_gold"), GEN4_HEARTFELT_GOLD)
    }

    @Test
    fun `party - species past 493 on HeartGold's layout`() {
        val t = read()
        assertFalse(t.inBattle)
        assertEquals(listOf(155, 750, 25, 937, 445, 6), t.party.map { it.species })
        assertEquals(listOf(12, 20, 9, 35, 40, 30), t.party.map { it.level })
        assertTrue(t.party.all { it.hp == it.maxHp && it.maxHp > 0 })
        assertEquals(234, t.party[2].heldItem)
    }

    @Test
    fun `save - money, the place after the grown bag and its pockets`() {
        val t = read()
        assertEquals(3000L, t.money)
        assertEquals(64, t.mapNum)
        fun count(id: Int) = t.items.firstOrNull { it.itemId == id }?.quantity ?: 0
        assertEquals(listOf(5, 10, 3, 2, 1, 1, 1), listOf(17, 4, 155, 79, 328, 450, 420).map(::count))
        fun pocketOf(id: Int) = t.items.first { it.itemId == id }.pocket
        assertEquals(POCKET_ITEMS, pocketOf(79))
        assertEquals(POCKET_KEY_ITEMS, pocketOf(450))
        assertEquals(POCKET_TM_HM, pocketOf(328))
        assertEquals(POCKET_MEDICINE, pocketOf(17))
        assertEquals(POCKET_BERRIES, pocketOf(155))
        assertEquals(POCKET_POKE_BALLS, pocketOf(4))
    }

    @Test
    fun `the reader picks HeartFelt's layout for the flagged cart`() {
        heartfeltGold = true
        assertEquals(GEN4_HEARTFELT_GOLD, gen4ConfigFor(GameKind.HEARTGOLD))
        heartfeltGold = false
        assertEquals(1534, GEN4_HEARTFELT_GOLD.maxSpecies)
        assertTrue(gen4ConfigFor(GameKind.HEARTGOLD) != GEN4_HEARTFELT_GOLD)
    }

    /** HeartGold's header with an ARM9 size field. */
    private fun layout(code: String, rev: Int = 0, arm9Size: Int = HeartfeltGold.SIG.toInt()) =
        NdsTestCart(code, rev, arm9SizeField = arm9Size).write(dir, "$code-$rev-$arm9Size.nds")

    @Test
    fun `the check - hg-engine's grown ARM9 under HeartGold's header, nothing else`() {
        assertTrue(HeartfeltGold.matches(layout("IPKE")))
        assertFalse(HeartfeltGold.matches(layout("IPKE", arm9Size = 0xBA314)))   // retail HeartGold
        assertFalse(HeartfeltGold.matches(layout("IPKE", arm9Size = 0xBA148)))   // Sacred Gold's
        assertFalse(HeartfeltGold.matches(layout("IPKE", rev = 1)))
        assertFalse(HeartfeltGold.matches(layout("IPGE")))
        assertFalse(HeartfeltGold.matches(File(dir, "missing.nds")))
    }

    /** Two species (one past 493), two moves, a chart with Fairy's rows, map 5's encounter bank 1 (walking 30, surfing 10). */
    private fun cart(extra: Map<String, ByteArray> = emptyMap()): File {
        val personal = List(800) { id -> ByteArray(44).also { if (id == 1) { it[6] = 12; it[7] = 3 }; if (id == 700) { it[6] = 9; it[7] = 9 } } }
        val moves = List(40) { id ->
            ByteArray(16).also {
                if (id == 33) { it[2] = 0; it[3] = 40; it[4] = 0 }                   // physical, 40, Normal
                if (id == 34) { it[2] = 1; it[3] = 95; it[4] = 9 }                   // special, 95, Fairy
            }
        }
        val arm9 = ByteArray((HeartfeltGold.MAP_HEADERS_OFFSET - 0x4000).toInt() + HeartfeltGold.MAP_HEADER_COUNT * 24)
        val base = (HeartfeltGold.MAP_HEADERS_OFFSET - 0x4000).toInt()
        for (m in 0 until HeartfeltGold.MAP_HEADER_COUNT) arm9[base + m * 24] = 0xFF.toByte()
        arm9[base + 5 * 24] = 1
        val sets = listOf(ByteArray(196), ByteArray(196).also { it[0] = 30; it[1] = 10 })
        // Overlay 130: some code, then the chart's triples from Normal on Rock, Fairy (9) on Dragon (16) x2, the end mark.
        val chart = byteArrayOf(1, 2, 3, 4) + HeartfeltGold.CHART_START + byteArrayOf(9, 16, 20, 0xFE.toByte(), 0xFE.toByte(), 0, 0xFF.toByte(), 0, 0)
        val overlays = List(HeartfeltGold.CHART_OVERLAY + 1) { id -> if (id == HeartfeltGold.CHART_OVERLAY) chart else ByteArray(16) }
        return NdsTestCart("IPKE", arm9 = arm9, arm9SizeField = HeartfeltGold.SIG.toInt(), files = mapOf(
            "/a/0/0/2" to NdsTestCart.narc(personal),
            "/a/0/1/1" to NdsTestCart.narc(moves),
            "/a/0/3/7" to NdsTestCart.narc(sets),
        ) + extra, overlays = overlays).write(dir, "heartfelt.nds")
    }

    private fun ByteArray.u16(at: Int, v: Int) { this[at] = v.toByte(); this[at + 1] = (v shr 8).toByte() }

    @Test
    fun `a team in hg-engine's format - the mon's size the party's over the count, species past 1023`() {
        // Type 3 (moves and items) with a further bit: 0x13; 2 mons of 22 bytes (the count's top bit set, a flag).
        val p = ByteArray(44).also { d ->
            d.u16(2, 15); d.u16(4, 1100); d.u16(6, 80); d.u16(8, 33); d.u16(10, 34)
            d.u16(22 + 2, 17); d.u16(22 + 4, 700 or (1 shl 11)); d.u16(22 + 6, 0)
        }
        assertEquals(listOf("15 1100 80 33,34", "17 700 0 "), HgCartGuide.engineTeam(byteArrayOf(0x13, 0, 0, 0x82.toByte()), p))
        assertEquals(emptyList<String>(), HgCartGuide.engineTeam(byteArrayOf(0, 0, 0, 3), ByteArray(20)))   // 20 isn't 3 mons
        assertEquals(emptyList<String>(), HgCartGuide.engineTeam(byteArrayOf(0, 0, 0, 0), ByteArray(0)))
    }

    @Test
    fun `the GUIDE - map 5's set, the bosses' own teams, evolutions past 493, HEARTFELT_GOLD once read`() {
        val trainers = 1000
        val rom = cart(mapOf(
            "/a/0/5/5" to NdsTestCart.narc(List(trainers) { byteArrayOf(0, 0, 0, 1) }),
            "/a/0/5/6" to NdsTestCart.narc(List(trainers) { id -> ByteArray(8).also { it.u16(2, 10 + id % 50); it.u16(4, 700) } }),
            "/a/0/3/4" to NdsTestCart.narc(List(800) { id -> ByteArray(54).also { if (id == 1) { it.u16(0, 4); it.u16(2, 16); it.u16(4, 700) } } }),
        ))
        val data = NdsArt.readHeartfelt(rom)!!
        val guide = data.guide!!
        assertEquals("M|5|1", guide.wild.first())
        assertEquals(hgBossKeys.size, guide.bosses.size)
        assertEquals(emptyList<CartItem>(), guide.items)
        assertEquals(listOf(EvoLink(1, 700, listOf(EvoReq.Level(16)))), guide.evolutions)
        try {
            activeGame = GameKind.HEARTGOLD
            heartfeltGold = true
            assertNull(guideId(GameKind.HEARTGOLD, null))                            // not read yet
            HeartfeltGold.data = data
            assertEquals(GuideId.HEARTFELT_GOLD, guideId(GameKind.HEARTGOLD, null))
            val g = gameGuide(GuideId.HEARTFELT_GOLD)!!
            assertEquals(listOf(TrainerMon(700, 30, 0, emptyList())), g.world!!.party(20, null))
            assertTrue(g.pages.isEmpty())                                             // no items, so no WHERE IS
            heartfeltGold = false
            assertEquals(GuideId.HEARTGOLD, guideId(GameKind.HEARTGOLD, null))
        } finally {
            heartfeltGold = false
            HeartfeltGold.data = null
            activeGame = GameKind.FIRERED
        }
    }

    @Test
    fun `the tables - types past 493, moves, the chart and the maps' rates from the cart`() {
        val rom = cart()
        assertTrue(HeartfeltGold.matches(rom))
        val data = NdsArt.readHeartfelt(rom)!!
        assertEquals(SpeciesTypes(12, 3), data.speciesTypes[1])
        assertEquals(SpeciesTypes(9, 9), data.speciesTypes[700])
        assertEquals(MoveInfo(moveDataPlatinum.getValue(33).name, 0, 40), data.moveData[33])
        assertEquals(1, data.moveCategories[34])
        assertEquals(0, data.moveCategories[33])
        assertEquals(9, data.moveData.getValue(34).type)
        assertEquals(50, data.typeChart[0 * 100 + 5])                               // Normal on Rock: 1/2
        assertEquals(50, data.typeChart[0 * 100 + 8])                               // Normal on Steel
        assertEquals(200, data.typeChart[9 * 100 + 16])                             // Fairy on Dragon
        assertNull(data.typeChart[0xFE * 100 + 0xFE])                               // the Foresight mark is skipped
        assertArrayEquals(intArrayOf(5, 30, 10), data.wildRates)
    }
}

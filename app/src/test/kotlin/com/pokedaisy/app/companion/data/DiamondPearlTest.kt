package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertSame
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * Diamond / Pearl (USA rev 5, [GEN4_DIAMOND_US]): Platinum's reader on their own save. The platinum fixture's trainer,
 * party and bag moved to Diamond's offsets read the same (the desktop's test does the same move), the place from their
 * own map headers.
 */
class DiamondPearlTest {
    @After
    fun reset() {
        diamondPearl = false
        activeGame = GameKind.FIRERED
        romGameCode = ""
    }

    /** A 4 MB main RAM with the platinum fixture's save moved to Diamond's: its pointer, body and sections. */
    private fun diamondRam(mapHeader: Int): MemoryReader {
        val plat = FixtureMemoryReader.load("platinum")
        val platBody = u32le(plat.readCoreMemory(GEN4_PLATINUM_US.saveDataPtr, 4), 0) + GEN4_PLATINUM_US.bodyOff
        val ram = ByteArray(4 shl 20)
        val save = 0x02280000L
        val body = save + GEN4_DIAMOND_US.bodyOff
        fun put(at: Long, b: ByteArray) = b.copyInto(ram, (at - 0x02000000L).toInt())
        fun le32(v: Long) = ByteArray(4) { (v ushr (8 * it)).toByte() }
        put(GEN4_DIAMOND_US.saveDataPtr, le32(save))
        put(body + GEN4_DIAMOND_US.trainerOff, plat.readCoreMemory(platBody + GEN4_PLATINUM_US.trainerOff, 28))
        put(body + GEN4_DIAMOND_US.partyOff, plat.readCoreMemory(platBody + GEN4_PLATINUM_US.partyOff, 0x594))
        put(body + GEN4_DIAMOND_US.bagOff, plat.readCoreMemory(platBody + GEN4_PLATINUM_US.bagOff, 0x770))
        put(body + GEN4_DIAMOND_US.locationOff, le32(mapHeader.toLong()) + le32(0) + le32(12) + le32(30))
        // The Pokédex: Platinum's magic and flags (the same layout) in Diamond's chunk, its national flag at 0x139.
        put(body + 0x12DC, plat.readCoreMemory(platBody + GEN4_PLATINUM_US.pokedexOff!!, 0x104))
        put(body + 0x12DC + 0x139, byteArrayOf(1))
        return object : MemoryReader {
            override fun readCoreMemory(addr: Long, size: Int) = ram.copyOfRange((addr - 0x02000000L).toInt(), (addr - 0x02000000L).toInt() + size)
        }
    }

    private fun read(code: String, mapHeader: Int = 3): Telemetry {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        romLanguage = 'E'
        romGameCode = code
        return readGen4Telemetry(diamondRam(mapHeader), gen4ConfigFor(GameKind.PLATINUM)!!)
    }

    @Test
    fun `the config - Diamond and Pearl by their code, Platinum unchanged`() {
        assertSame(GEN4_DIAMOND_US, gen4ConfigFor(GameKind.PLATINUM, "ADAE"))
        assertSame(GEN4_PEARL_US, gen4ConfigFor(GameKind.PLATINUM, "APAE"))
        assertSame(GEN4_PLATINUM_US, gen4ConfigFor(GameKind.PLATINUM, "CPUE"))
        assertEquals(0x12DC, GEN4_DIAMOND_US.pokedexOff)
        assertEquals(0x139, GEN4_DIAMOND_US.nationalDexOff)
        assertSame(POKEDEX_DIAMOND, GEN4_DIAMOND_US.pokedexTables)
        assertEquals(151, POKEDEX_DIAMOND.regionalCount)
        assertEquals(NdsArt.DIAMOND_DEX, POKEDEX_DIAMOND.gen4!!.pages)
        assertNull(GEN4_DIAMOND_US.battle)
        assertNull(GEN4_DIAMOND_US.townMap)
        assertTrue(GEN4_DIAMOND_US.flySpots.isEmpty())
    }

    @Test
    fun `party, trainer and bag at their own offsets`() {
        for (code in listOf("ADAE", "APAE")) {
            val t = read(code)
            assertEquals(code, listOf(387 to 6), t.party.map { it.species to it.level })
            assertEquals(code, 24 to 24, t.party[0].hp to t.party[0].maxHp)
            assertEquals(code, listOf(Triple(17, 3, POCKET_ITEMS), Triple(4, 5, POCKET_POKE_BALLS)),
                t.items.map { Triple(it.itemId, it.quantity, it.pocket) })
            assertEquals(code, 0, t.playerGender)
            val dex = t.pokedex!!
            assertTrue(code, dex.national)
            assertSame(code, POKEDEX_DIAMOND, dex.tables)
            assertNull(code, t.repelSteps)
        }
    }

    @Test
    fun `the Pokedex reads the same flags as Platinum's`() {
        val plat = FixtureMemoryReader.load("platinum")
        val platBody = u32le(plat.readCoreMemory(GEN4_PLATINUM_US.saveDataPtr, 4), 0) + GEN4_PLATINUM_US.bodyOff
        val want = readGen4PokedexState(plat, GEN4_PLATINUM_US, platBody)!!
        val got = read("ADAE").pokedex!!
        assertTrue(want.seen.isNotEmpty())
        assertEquals(want.seen, got.seen)
        assertEquals(want.caught, got.caught)
    }

    @Test
    fun `their pictures unscramble from the last word back`() {
        // pokediamond's sub_02008A74 takes the last word as the seed and XORs from it back to the first (the last word
        // itself to 0): scramble a picture that way with a seed of 0x1234, then undo it.
        val plain = ByteArray(6400) { (it * 7 + 3).toByte() }
        val scrambled = plain.copyOf()
        val stored = 0x1234L
        var seed = stored
        for (n in 0 until 3200) {
            val i = 3199 - n
            val v = ((plain[i * 2].toInt() and 0xFF) or ((plain[i * 2 + 1].toInt() and 0xFF) shl 8)) xor (seed and 0xFFFF).toInt()
            scrambled[i * 2] = v.toByte()
            scrambled[i * 2 + 1] = (v shr 8).toByte()
            seed = (seed * 1103515245L + 24691L) and 0xFFFFFFFFL
        }
        scrambled[6398] = stored.toByte()
        scrambled[6399] = (stored shr 8).toByte()
        val out = NdsArt.unscanPokepic(scrambled, backwards = true)
        assertEquals(0, (out[6398].toInt() and 0xFF) or ((out[6399].toInt() and 0xFF) shl 8))
        assertTrue(plain.copyOfRange(0, 6398).contentEquals(out.copyOfRange(0, 6398)))
    }

    @Test
    fun `the place from their own map headers`() {
        val t = read("ADAE")
        assertEquals(3, t.mapNum)
        assertEquals(12 to 30, t.x to t.y)
        assertEquals("Jubilife City", t.mapSecName)
        assertEquals("Twinleaf Town", read("APAE", mapHeader = 415).mapSecName)
    }

    @Test
    fun `no retail guide for them`() {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        assertNull(guideId(GameKind.PLATINUM, null))
        diamondPearl = false
        assertEquals(GuideId.PLATINUM, guideId(GameKind.PLATINUM, null))
    }
}

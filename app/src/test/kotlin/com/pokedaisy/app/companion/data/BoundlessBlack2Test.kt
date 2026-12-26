package com.pokedaisy.app.companion.data

import com.pokedaisy.app.companion.ui.evolutionHow
import java.io.File
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertSame
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

/**
 * Boundless Black 2 ([Gen5Hack.Kind.BOUNDLESS]): its header and ARM9 checksum check, on a made-up cart read through a
 * lambda (no game's bytes: the ARM9 is filler whose last four bytes are chosen to give each build's CRC32), the config
 * it reads with, its DEX's own block, its flag banks, its Town Map's places and its own evolution methods, all on
 * made-up bytes (the desktop's test.cpp cases). The last test reads a real cart only when POCKET_TEST_BOUNDLESS_ROM
 * names one: nothing of the game is in the repository.
 */
class BoundlessBlack2Test {
    @get:Rule val tmp = TemporaryFolder()

    @After
    fun reset() {
        gen5Hack = false
        Gen5Hack.data = null
        Gen5Hack.running = null
        NdsArt.names = null
        romGameCode = ""
        activeGame = GameKind.FIRERED
    }

    private fun header(title: String = "POKEMON B2", code: String = "IMWE", rev: Int = 0,
                       arm9Off: Long = Gen5Hack.BOUNDLESS_ARM9_OFFSET, arm9Size: Long = Gen5Hack.BOUNDLESS_ARM9_SIZE) =
        ByteArray(0x40).also { h ->
            title.toByteArray(Charsets.US_ASCII).copyInto(h, 0)
            code.toByteArray(Charsets.US_ASCII).copyInto(h, 0x0C)
            h[0x1E] = rev.toByte()
            for (i in 0 until 4) { h[0x20 + i] = (arm9Off ushr (8 * i)).toByte(); h[0x2C + i] = (arm9Size ushr (8 * i)).toByte() }
        }

    private fun header(b: Gen5Hack.BoundlessBuild) = header(arm9Off = b.arm9Offset, arm9Size = b.arm9Size)

    /** An ARM9 of [size] bytes of filler whose CRC32 from [from] on is [crc]: its last four bytes worked back from it
     * (CRC32 is linear). */
    private fun arm9With(crc: Long, size: Int = Gen5Hack.BOUNDLESS_ARM9_SIZE.toInt(), from: Int = 0): ByteArray {
        val a = ByteArray(size) { (it * 31 + 7).toByte() }
        val table = LongArray(256) { i -> var c = i.toLong(); repeat(8) { c = if (c and 1L != 0L) (c ushr 1) xor 0xEDB88320L else c ushr 1 }; c }
        val s = java.util.zip.CRC32().apply { update(a, from, size - 4 - from) }.value xor 0xFFFFFFFFL
        var f = crc xor 0xFFFFFFFFL
        repeat(4) {
            val idx = (0 until 256).first { table[it] ushr 24 == f ushr 24 }
            f = (((f xor table[idx]) shl 8) or idx.toLong()) and 0xFFFFFFFFL
        }
        val x = f xor s
        for (i in 0 until 4) a[size - 4 + i] = (x ushr (8 * i)).toByte()
        return a
    }

    private fun arm9Of(b: Gen5Hack.BoundlessBuild) = arm9With(b.arm9Crc, b.arm9Size.toInt(), b.crcFrom)

    private fun reader(h: ByteArray, arm9: ByteArray?, at: Long = Gen5Hack.BOUNDLESS_ARM9_OFFSET): (Long, Int) -> ByteArray? = { off, len ->
        when {
            off == 0L -> h.copyOf(len)
            off == at && arm9 != null && len <= arm9.size -> arm9.copyOf(len)
            else -> null
        }
    }

    private fun reader(b: Gen5Hack.BoundlessBuild) = reader(header(b), arm9Of(b), b.arm9Offset)

    @Test
    fun `the check - each build by its ARM9's place, size and checksum`() {
        val v10 = arm9With(Gen5Hack.BOUNDLESS_V1_0.arm9Crc)
        assertEquals(Gen5Hack.BOUNDLESS_V1_0.arm9Crc, java.util.zip.CRC32().apply { update(v10) }.value)
        assertSame(Gen5Hack.BOUNDLESS_V1_0, Gen5Hack.boundlessBuild(reader(header(), v10)))
        assertSame(Gen5Hack.BOUNDLESS_V1_0_8, Gen5Hack.boundlessBuild(reader(header(), arm9With(Gen5Hack.BOUNDLESS_V1_0_8.arm9Crc))))
        assertEquals(Gen5Hack.Kind.BOUNDLESS, Gen5Hack.kindOf(reader(header(), v10)))
        // Every build, 1.1.0 (its ARM9 moved to 0x1D176000) and the Definitive Edition over 1.0.9 (its CRC32 from 0x4000) too.
        for (b in Gen5Hack.BOUNDLESS_BUILDS) assertSame(b.version, b, Gen5Hack.boundlessBuild(reader(b)))
        assertEquals(0x1D176000L, Gen5Hack.BOUNDLESS_V1_1_0.arm9Offset)
        assertTrue(Gen5Hack.BOUNDLESS_V1_1_0.checked)
        assertEquals(listOf("1.1.0"), Gen5Hack.BOUNDLESS_BUILDS.filter { it.checked }.map { it.version })
        assertTrue(Gen5Hack.BOUNDLESS_V1_1_0_SHA1 in Gen5Hack.BOUNDLESS_SHA1S)
    }

    @Test
    fun `the check - another build, header or game is not Boundless`() {
        val v10 = arm9With(Gen5Hack.BOUNDLESS_V1_0.arm9Crc)
        assertNull(Gen5Hack.boundlessBuild(reader(header(), arm9With(0x12345678L))))      // a build whose code moved
        assertNull(Gen5Hack.boundlessBuild(reader(header(), null)))                        // a header alone
        assertNull(Gen5Hack.boundlessBuild(reader(header(code = "IREO"), v10)))
        assertNull(Gen5Hack.boundlessBuild(reader(header(rev = 1), v10)))
        assertNull(Gen5Hack.boundlessBuild(reader(header(title = "POKEMON W2"), v10)))
        assertNull(Gen5Hack.boundlessBuild(reader(header(arm9Size = 0x900A4L + 0x200), v10)))
        assertNull(Gen5Hack.boundlessBuild(reader(header(arm9Off = 0x4000), v10)))
        assertNull(Gen5Hack.kindOf(reader(header(), null)))
        // 1.1.0's ARM9 at 1.0's place, or 1.0's checksum at 1.1.0's place and size: neither.
        val v110 = Gen5Hack.BOUNDLESS_V1_1_0
        assertNull(Gen5Hack.boundlessBuild(reader(header(arm9Size = v110.arm9Size), arm9Of(v110))))
        assertNull(Gen5Hack.boundlessBuild(reader(header(v110), arm9With(Gen5Hack.BOUNDLESS_V1_0.arm9Crc, v110.arm9Size.toInt()), v110.arm9Offset)))
    }

    @Test
    fun `its config - Black 2's layout to 1085 species, each build's buffers, places from its cart`() {
        assertSame(GEN5_BLACK2_BOUNDLESS, gen5ConfigFor(GameKind.BLACK2, "IMWE"))
        assertSame(GEN5_BLACK2, gen5ConfigFor(GameKind.BLACK2, "IREO"))
        val c = GEN5_BLACK2_BOUNDLESS
        assertEquals(1085, c.maxSpecies)
        assertEquals(649, c.pokedexSpecies)
        assertEquals(GEN5_BLACK2.partyOff to GEN5_BLACK2.bagOff, c.partyOff to c.bagOff)
        assertEquals(GEN5_BLACK2.gameSystemPtr, c.gameSystemPtr)
        assertSame(POKEDEX_BOUNDLESS, c.pokedexTables)
        assertEquals(1025, POKEDEX_BOUNDLESS.nationalCount)
        assertEquals(GEN5_BLACK2.battle, c.battle)   // its battles are Black 2's, so ONE SCREEN's buttons follow them
        assertNull(c.repelStepsOff)
        // 1.0's buffers, then 1.1.0's 0xD34 on: the running build's config.
        assertEquals(0x02208804L to 0x02208904L, c.extraDex!!.header to c.extraDex!!.data)
        Gen5Hack.running = Gen5Hack.BOUNDLESS_V1_1_0
        val v110 = gen5ConfigFor(GameKind.BLACK2, "IMWE")!!
        assertEquals(0x02208804L + 0xD34 to 0x02208904L + 0xD34, v110.extraDex!!.header to v110.extraDex!!.data)
        assertEquals(listOf(0x0220B680L + 0xD34, 0x0220B3E8L + 0xD34), v110.flagBanks.map { it.addr })
        assertSame(v110, gen5BoundlessConfig(Gen5Hack.BOUNDLESS_DEFINITIVE_V1_1_0))
        // Without its tables read no place is named (Black 2's names would be wrong); with them, the cart's line.
        assertNull(c.placeName(5))
        gen5Hack = true
        Gen5Hack.data = Gen5Hack.Data(Gen5Hack.Kind.BOUNDLESS, emptyMap(), emptyMap(), emptyMap(), emptyMap(), emptyList(), mapOf(5 to 2))
        NdsArt.names = NdsArt.Names(emptyList(), emptyList(), emptyList(), listOf("", "Aspertia City", "Floccesy Ranch"), 'E', gen5 = true, bw2 = true)
        assertEquals("Floccesy Ranch", c.placeName(5))
        assertNull(c.placeName(6))
        assertFalse(GEN5_BLACK2.cartZonePlaces)
    }

    /** Main RAM (0x02000000 .. 0x02400000) with the save image at [IMG], found through the SaveControl pointer. */
    private class Ram : MemoryReader {
        val b = ByteArray(0x400000)
        fun put32(addr: Long, v: Long) { for (i in 0 until 4) b[(addr - 0x02000000L).toInt() + i] = (v ushr (8 * i)).toByte() }
        fun bit(addr: Long, n: Int) { val o = (addr - 0x02000000L).toInt() + n / 8; b[o] = (b[o].toInt() or (1 shl (n % 8))).toByte() }
        fun put(addr: Long, bytes: ByteArray) = bytes.copyInto(b, (addr - 0x02000000L).toInt())
        override fun readCoreMemory(addr: Long, size: Int): ByteArray {
            val o = (addr - 0x02000000L).toInt()
            return if (o < 0 || o + size > b.size) ByteArray(size) else b.copyOfRange(o, o + size)
        }
    }

    private val IMG = 0x02300000L

    /** The desktop's synthetic Boundless save: No. 25 caught and No. 1 seen in the save, species 712 (No. 660) caught and
     * 900 (No. 1000) seen in the hack's own block, flag 15803 (FLY to New Bark Town) set in its second bank, the player in
     * zone 2 (a place of Johto's). [magic]: the block's "B2DEXEXT" there. */
    private fun ram(cfg: Gen5Config, build: Gen5Hack.BoundlessBuild, magic: Boolean = true) = Ram().apply {
        put32(cfg.saveControlPtr, 0x02100000L)
        put32(0x02100000L + cfg.offBackupSystem, 0x02100100L)
        put32(0x02100100L + cfg.offImage, IMG)
        put32(IMG + cfg.pokedexOff, 0xBEEFCAFEL)
        bit(IMG + cfg.pokedexOff + 8, 24)                // No. 25 caught
        bit(IMG + cfg.pokedexOff + 8 + 0x54, 0)          // No. 1 seen
        b[(IMG + cfg.locationOff + 4 - 0x02000000L).toInt()] = 2   // zone 2
        if (magic) put(build.dexHeader, "B2DEXEXT".toByteArray(Charsets.US_ASCII))
        bit(build.dexData, 712)                                   // caught: bit n is species id n
        bit(build.dexData + 2 * Gen5Hack.BOUNDLESS_DEX_SET_BYTES, 900)   // seen (the female set)
        bit(build.flagBanks[1].addr, 15803 - 0x3400)
    }

    private val townPlaces = listOf(
        Gen5TownMapPlace(1, 1, 232, 158, 0, 2472), Gen5TownMapPlace(2, 2, 400, 80, 0, 15803),
    )

    private fun boundlessData(build: Gen5Hack.BoundlessBuild) = Gen5Hack.Data(
        Gen5Hack.Kind.BOUNDLESS, emptyMap(), emptyMap(), emptyMap(), emptyMap(), emptyList(), mapOf(1 to 1, 2 to 2),
        build = build, national = mapOf(712 to 660, 900 to 1000),
        townMapPlaces = townPlaces, townMapZones = intArrayOf(-1, 0, 1, 1),
    )

    @Test
    fun `its DEX - the save's species and its own block's, by National Dex number`() {
        val build = Gen5Hack.BOUNDLESS_V1_1_0
        val cfg = gen5BoundlessConfig(build)
        gen5Hack = true
        Gen5Hack.data = boundlessData(build)
        val dex = readGen5PokedexState(ram(cfg, build), cfg, IMG)!!
        assertEquals(setOf(1, 25, 660, 1000), dex.seen)
        assertEquals(setOf(25, 660), dex.caught)
        // Before the game has loaded its block (no magic): retail's species only.
        val retail = readGen5PokedexState(ram(cfg, build, magic = false), cfg, IMG)!!
        assertEquals(setOf(25), retail.caught)
        assertEquals(setOf(1, 25), retail.seen)
        // Species ids and Dex numbers both ways.
        assertEquals(712 to 660, Gen5Hack.boundlessSpeciesOf(660) to Gen5Hack.boundlessNationalOf(712))
        assertEquals(25 to 25, Gen5Hack.boundlessSpeciesOf(25) to Gen5Hack.boundlessNationalOf(25))
        assertEquals(0 to 0, Gen5Hack.boundlessSpeciesOf(661) to Gen5Hack.boundlessNationalOf(700))   // none, a retail form
    }

    @Test
    fun `its flags past the save's, its Town Map's place and marks`() {
        val build = Gen5Hack.BOUNDLESS_V1_1_0
        val cfg = gen5BoundlessConfig(build)
        gen5Hack = true
        Gen5Hack.data = boundlessData(build)
        val t = readGen5Telemetry(ram(cfg, build), cfg)
        assertTrue(t.progress!!.flag(15803))
        assertFalse(t.progress!!.flag(15802))
        assertFalse(t.progress!!.flag(2472))
        assertEquals(2, t.mapNum)
        // Zone 2 is Johto's place, its point past Black 2's 256 pixels; its flag the marks' second bit.
        assertEquals(400 / GEN5_TOWN_MAP_TILE to 80 / GEN5_TOWN_MAP_TILE, t.regionMapTile)
        assertEquals(listOf(2472, 15803), Gen5Hack.boundlessMarkFlags(townPlaces))
        assertEquals(0b10L, t.townsVisited)
        assertEquals(2, t.regionMapSectionId)
        assertEquals(4, t.pokedex!!.seen.size)
        // The model: 512 wide, its own picture, a mark a place with the bit the telemetry sets.
        activeGame = GameKind.BLACK2
        val map = activeRegionMap()!!
        assertEquals(NdsArt.BOUNDLESS_MAP, map.images[0])
        assertEquals(listOf(0, 1), map.marks.map { it.visitedFlag })
        assertEquals(400 to 80, map.points[2])
    }

    @Test
    fun `its Town Map's places - a zone's own, its parent's, or one of the same name`() {
        // Three places (White Forest's record left out), zone 5's parent zone 7, zone 9 only sharing a place name.
        val town = ByteArray(54 * 4)
        fun rec(k: Int, zone: Int, x: Int, y: Int, kind: Int, flag: Int) {
            val o = k * 54
            fun w(at: Int, v: Int) { town[o + at] = v.toByte(); town[o + at + 1] = (v shr 8).toByte() }
            w(0, zone); w(4, x); w(6, y); w(0x16, kind); w(0x1E, flag); w(0x20, 0xFFFF)
        }
        rec(0, 7, 100, 50, 0, 2472); rec(1, 424, 0, 0, 0, 0xFFFF); rec(2, 8, 300, 60, 0, 15803); rec(3, 10, 450, 90, 1, 0xFFFF)
        val zones = ByteArray(48 * 11)
        zones[5 * 48 + 0x18] = 7
        val zonePlaces = mapOf(7 to 1, 8 to 300, 9 to 301, 10 to 4)
        val (places, byZone) = NdsArt.boundlessTownPlaces(town, zones, zonePlaces) { if (it == 301) "Ecruteak City" else if (it == 300) "Ecruteak City" else "$it" }
        assertEquals(listOf(7, 8, 10), places.map { it.zone })
        assertEquals(-1, places[2].flag)
        assertEquals(300, places[1].place)
        assertEquals(0, byZone[7])          // its own record
        assertEquals(0, byZone[5])          // its parent zone's
        assertEquals(1, byZone[9])          // the same place name
        assertEquals(-1, byZone[3])
    }

    @Test
    fun `its own evolution methods`() {
        assertEquals(listOf(EvoReq.Level(30), EvoReq.Time(EvoTime.DAY)), Gen4Dex.boundlessEvoReqs(32, 30))
        assertEquals("LV 30, by day", evolutionHow(Gen4Dex.boundlessEvoReqs(32, 30)))
        assertEquals(listOf(EvoReq.Level(32), EvoReq.DarkInParty), Gen4Dex.boundlessEvoReqs(34, 0x0120))
        // A friendship and a Fairy move (Gen 5's type 17, the app's 9).
        assertEquals(listOf(EvoReq.LevelUp, EvoReq.Friendship, EvoReq.KnowsMoveType(9)), Gen4Dex.boundlessEvoReqs(42, 17))
        assertEquals(listOf(EvoReq.LevelUp, EvoReq.Steps(1000)), Gen4Dex.boundlessEvoReqs(38, 1000))
        assertEquals(listOf(EvoReq.UseItem(1100)), Gen4Dex.boundlessEvoReqs(44, 1100))
        assertEquals(Gen4Dex.gen5EvoReqs(8, 82), Gen4Dex.boundlessEvoReqs(8, 82))   // Gen 5's methods kept
        assertEquals(listOf(EvoReq.Special), Gen4Dex.boundlessEvoReqs(60, 0))
        // Its DEX pages: an evolution to an added species kept, read with its methods.
        val line = listOf("495", "", "", "6", "81", "45", "45", "55", "63", "45", "55", "11", "11", "45", "31", "5", "5",
            "", "", "495", "32,30,712", "", "").joinToString("\t")
        val pages = Gen4Dex.parse(listOf(line), Gen5Hack.BOUNDLESS_LAST_SPECIES, gen5 = true, bySpecies = true, boundless = true)
        assertEquals(listOf(EvoLink(495, 712, listOf(EvoReq.Level(30), EvoReq.Time(EvoTime.DAY)))), pages.evolutions[495])
    }

    @Test
    fun `its GUIDE rows - an added species in the wild and in a boss's team`() {
        // Zone 0's wild set 3: one walking slot of species 712 at Lv5-7.
        val zones = ByteArray(Gen5CartGuide.ZONE_SIZE)
        zones[0x14] = 3
        val set = ByteArray(Gen5CartGuide.BLOCK)
        set[0] = 20
        set[0x08] = (712 and 0xFF).toByte(); set[0x09] = (712 shr 8).toByte(); set[0x0A] = 5; set[0x0B] = 7
        val rows = Gen5CartGuide.wildRows(zones, listOf(null, null, null, set))
        assertEquals("M|0|3", rows[0])
        assertTrue(rows[1], rows[1].startsWith("E|3|-1|20|5-7:712 "))
        // CHEREN's team (trainer 156): one Pokémon, species 712 at Lv12.
        val trdata = byteArrayOf(0, 0, 0, 1)
        val trpoke = ByteArray(8).also { it[2] = 12; it[4] = (712 and 0xFF).toByte(); it[5] = (712 shr 8).toByte() }
        assertEquals(listOf("CHEREN|156|12 712 0 "), Gen5CartGuide.bossRows(listOf("CHEREN" to 156), { trdata }, { trpoke }))
        // Its evolutions to its last species, its own methods.
        val evo = ByteArray(42).also { it[0] = 32; it[2] = 30; it[4] = (1085 and 0xFF).toByte(); it[5] = (1085 shr 8).toByte() }
        val links = HgCartGuide.evolutions(Gen5Hack.BOUNDLESS_LAST_SPECIES, 7, Gen4Dex::boundlessEvoReqs) { if (it == 1084) evo else null }
        assertEquals(listOf(EvoLink(1084, 1085, listOf(EvoReq.Level(30), EvoReq.Time(EvoTime.DAY)))), links)
    }

    /** Species 38's form 1 is id 1256 (Ice / Fairy), 712's form 1 id 1300, as its cart would give them. */
    private fun formData(build: Gen5Hack.BoundlessBuild) = Gen5Hack.Data(
        Gen5Hack.Kind.BOUNDLESS, mapOf(38 to SpeciesTypes(10, 10), 1256 to SpeciesTypes(15, 9)), emptyMap(), emptyMap(), emptyMap(),
        emptyList(), build = build, national = mapOf(712 to 660),
        forms = listOf(Gen5Hack.Form(1256, 38, 1, 1127, 0, 22585), Gen5Hack.Form(1300, 712, 1, 1130, 1, 22645)),
    )

    @Test
    fun `its forms - their own ids, their species' number and hunt`() {
        assertEquals(38, Gen5Hack.boundlessFormSpecies(38, 1))   // no cart read
        gen5Hack = true
        activeGame = GameKind.BLACK2
        Gen5Hack.data = formData(Gen5Hack.BOUNDLESS_V1_1_0)
        assertEquals(listOf(38, 1256, 38), listOf(0, 1, 9).map { Gen5Hack.boundlessFormSpecies(38, it) })
        assertEquals(201, Gen5Hack.boundlessFormSpecies(201, 5))   // it only looks different: no record of its own
        assertEquals(38 to 712, baseSpeciesOf(1256) to baseSpeciesOf(1300))
        assertEquals(38 to 660, Gen5Hack.boundlessNationalOf(1256) to Gen5Hack.boundlessNationalOf(1300))
        assertEquals(15 to 9, activeSpeciesTypeData[1256]!!.let { it.type1 to it.type2 })
        // A hunt for the species takes any form of it, one for a form that form alone.
        assertTrue(Hunt(0, target = 38).wants(1256))
        assertFalse(Hunt(0, target = 1256).wants(38))
        // Another game's ids are its own.
        activeGame = GameKind.HEARTGOLD
        assertEquals(1256, baseSpeciesOf(1256))
    }

    @Test
    fun `its forms' picture table - read where it should be, nothing when it isn't`() {
        val build = Gen5Hack.BOUNDLESS_V1_1_0
        val arm9 = ByteArray(build.newSpecies + 0x400)
        assertTrue(Gen5Hack.boundlessFormPictures(arm9, build).isEmpty())
        assertTrue(Gen5Hack.boundlessFormPictures(ByteArray(16), build).isEmpty())
        for (i in 0 until Gen5Hack.BOUNDLESS_FORM_ROWS) {
            for ((k, v) in listOf(38 + i, 1, 22585 + i * 20, 2262 + i * 2, i % 3).withIndex()) {
                val o = build.newSpecies - Gen5Hack.BOUNDLESS_FORMS_BEFORE + i * 14 + k * 2
                arm9[o] = v.toByte(); arm9[o + 1] = (v shr 8).toByte()
            }
        }
        val rows = Gen5Hack.boundlessFormPictures(arm9, build)
        assertEquals(Gen5Hack.BOUNDLESS_FORM_ROWS, rows.size)
        assertEquals(listOf(2264, 1, 22605), rows[(39 shl 8) or 1]!!.toList())
    }

    @Test
    fun `its GUIDE and battles - a form by its own id`() {
        val build = Gen5Hack.BOUNDLESS_V1_1_0
        gen5Hack = true
        activeGame = GameKind.BLACK2
        Gen5Hack.data = formData(build)
        val forms = Gen5Hack::boundlessFormSpecies
        // A wild slot's form is the top five bits of its species word, a trainer's Pokémon's the word after its species.
        val word = 712 or (1 shl 11)
        val zones = ByteArray(Gen5CartGuide.ZONE_SIZE)
        val set = ByteArray(Gen5CartGuide.BLOCK)
        set[0] = 20
        set[0x08] = word.toByte(); set[0x09] = (word shr 8).toByte(); set[0x0A] = 5; set[0x0B] = 7
        assertTrue(Gen5CartGuide.wildRows(zones, listOf(set), formSpecies = forms)[1].startsWith("E|0|-1|20|5-7:1300 "))
        assertTrue(Gen5CartGuide.wildRows(zones, listOf(set))[1].startsWith("E|0|-1|20|5-7:712 "))   // the other hacks'
        val trdata = byteArrayOf(0, 0, 0, 1)
        val trpoke = byteArrayOf(0, 0, 36, 0, 38, 0, 1, 0)
        assertEquals(listOf("CHEREN|156|36 1256 0 "), Gen5CartGuide.bossRows(listOf("CHEREN" to 156), { trdata }, { trpoke }, forms))
        // The battle's own record: its form byte.
        val cfg = gen5BoundlessConfig(build)
        val b = cfg.battle!!
        val ram = ram(cfg, build)
        val gs = 0x02110000L; val ps = 0x02111000L; val proc = 0x02112000L; val param = 0x02113000L; val main = 0x02114000L
        ram.put32(b.gameSystemPtr, gs); ram.put32(gs + b.offProcSys, ps); ram.put32(ps + b.offCurrentProc, proc)
        ram.put32(proc + b.offProcOverlay, b.battleOverlay.toLong())
        ram.put32(proc + b.offProcParam, param); ram.put32(proc + b.offProcWork, main)
        val foe = 0x02116000L
        ram.put32(main + b.offParties + b.partyStride, foe)
        ram.put32(foe + 0x0C, 38L); ram.put32(foe + 0x0E, 100L or (90L shl 16)); ram.put(foe + 0x18, byteArrayOf(36, 12))
        ram.put(foe + 0xF8, byteArrayOf(14, 17))
        ram.put(foe + 0x141, byteArrayOf(1))
        val mon = readGen5Telemetry(ram, cfg).battleMons[1]
        assertEquals(1256 to 36, mon.species to mon.level)
        ram.put(foe + 0x141, byteArrayOf(0))
        assertEquals(38, readGen5Telemetry(ram, cfg).battleMons[1].species)
    }

    @Test
    fun `an added item's icon by its own rule`() {
        val gaps = intArrayOf(640, 700)
        val base = Gen5Hack.BOUNDLESS_NEW_ITEM_ICONS
        assertEquals((base shl 16) or (base + 1), Gen5Hack.boundlessItemIcon(534, gaps))
        assertEquals(((base + 4) shl 16) or (base + 5), Gen5Hack.boundlessItemIcon(639, gaps))
        assertNull(Gen5Hack.boundlessItemIcon(640, gaps))
        assertEquals(((base + 6) shl 16) or (base + 7), Gen5Hack.boundlessItemIcon(641, gaps))
        assertNull(Gen5Hack.boundlessItemIcon(100, gaps))   // a retail item: Black 2's table
        assertEquals(751, Gen5Hack.boundlessIconNumber(710))
        assertEquals(15065 to 15085, Gen5Hack.boundlessFrontMember(710) to Gen5Hack.boundlessFrontMember(711))
        assertEquals(650 to 733, Gen5Hack.boundlessCategoryLine(710) to Gen5Hack.boundlessDescriptionLine(710))
    }

    /** The art, DEX and Town Map from a real cart, only when POCKET_TEST_BOUNDLESS_ROM names one (1.1.0 checked). */
    @Test
    fun `a real cart - its art, DEX, Town Map and GUIDE`() {
        val rom = System.getenv("POCKET_TEST_BOUNDLESS_ROM")?.let(::File)?.takeIf { it.isFile }
        assumeTrue("POCKET_TEST_BOUNDLESS_ROM not set", rom != null)
        val out = tmp.newFolder("art")
        assertTrue(NdsArt.extractTo(rom!!, out))
        assertTrue(File(out, "${NdsArt.BOUNDLESS_ICONS}/1085.png").length() > 100)
        assertTrue(File(out, "${NdsArt.BOUNDLESS_ICONS}/710.png").length() > 100)
        assertFalse(File(out, NdsArt.BLACK2_ICONS).exists())
        // The PNG's IHDR: width and height, big-endian, at 16 and 20.
        val png = File(out, "regionmap/${NdsArt.BOUNDLESS_MAP}.png").readBytes()
        fun be(o: Int) = (0 until 4).fold(0) { v, i -> (v shl 8) or (png[o + i].toInt() and 0xFF) }
        assertEquals(512 to 168, be(16) to be(20))
        val lines = File(out, NdsArt.BOUNDLESS_DEX).readLines()
        assertEquals(649 + 376, lines.count { Gen5Hack.boundlessIsForm(it.substringBefore('\t').toInt()).not() })
        assertTrue(File(out, "${NdsArt.BOUNDLESS_ICONS}/1256.png").length() > 100)
        assertTrue(File(out, "${NdsArt.BOUNDLESS_FRONT}/1256.png").length() > 100)
        assertTrue(File(out, "${NdsArt.BOUNDLESS_FRONT}/1085.png").length() > 100)
        val saved = NdsArt.dir
        try {
            NdsArt.dir = out
            NdsArt.names = NdsArt.readNames(rom)
            gen5Hack = true
            val data = NdsArt.readGen5Hack(rom)!!
            Gen5Hack.data = data
            println("build ${data.build?.version} places ${data.townMapPlaces.size} machines ${data.machines.size} guide ${data.guide?.wild?.size}/${data.guide?.bosses?.size}/${data.guide?.items?.size}/${data.guide?.evolutions?.size}")
            assertEquals(376, data.national.size)
            assertEquals((650..1025).toSet(), data.national.values.toSet())
            assertEquals(101, data.machines.size)
            assertTrue(data.townMapPlaces.size > 85)
            assertNotNull(data.guide)
            val entry = Gen4Dex.entry(GEN5_DEX_BOUNDLESS, 656)!!
            assertEquals(656, entry.national)
            assertEquals(1025, Gen4Dex.regionalOrder(GEN5_DEX_BOUNDLESS)!!.size)
            activeGame = GameKind.BLACK2
            assertEquals(512 / GEN5_TOWN_MAP_TILE, activeRegionMap()!!.layouts[0]!!.w)
        } finally {
            NdsArt.dir = saved
        }
    }
}

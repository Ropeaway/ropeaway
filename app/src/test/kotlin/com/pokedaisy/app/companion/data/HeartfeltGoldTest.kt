package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test
import java.io.File

/**
 * HeartFelt Gold (HeartfeltGold): HeartGold's reader over its grown bag on a new game played headless (the
 * heartfelt_gold fixture's README, the same the desktop's test reads), the check on its header, and its tables and DEX
 * read from a made-up cart ([NdsTestCart]: no game's bytes) the way the real one keeps them.
 */
class HeartfeltGoldTest {
    private val dir = kotlin.io.path.createTempDirectory("heartfelt-gold").toFile()

    @After
    fun reset() {
        heartfeltGold = false
        HeartfeltGold.data = null
        PokedexSource.romChanged()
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

    /** A DS message file ([Gen4Text]'s format, key 0x1234) of [lines], each character by the game's charmap. */
    private fun textBank(lines: List<String>): ByteArray {
        val codes = HashMap<String, Int>()
        val values = GEN4_CHAR_VALUES.split('\u0000')
        for ((i, c) in GEN4_CHAR_CODES.withIndex()) values.getOrNull(i)?.takeIf { it.length == 1 }?.let { codes.putIfAbsent(it, c.code) }
        val key = 0x1234
        val encoded = lines.map { line -> line.map { ch -> codes[ch.toString()] ?: error("no code for $ch") } + 0xFFFF }
        val out = java.io.ByteArrayOutputStream()
        fun le16(v: Int) { out.write(v and 0xFF); out.write((v shr 8) and 0xFF) }
        fun le32(v: Int) { le16(v and 0xFFFF); le16(v ushr 16) }
        le16(lines.size); le16(key)
        var at = 4 + lines.size * 8
        for ((i, codesOf) in encoded.withIndex()) {
            var k = (765 * (i + 1) * key) and 0xFFFF
            k = k or (k shl 16)
            le32(at xor k); le32(codesOf.size xor k)
            at += codesOf.size * 2
        }
        for ((i, codesOf) in encoded.withIndex()) {
            var seed = ((i + 1) * 596947) and 0xFFFF
            for (c in codesOf) { le16(c xor seed); seed = (seed + 18749) and 0xFFFF }
        }
        return out.toByteArray()
    }

    /** No.1 (species 1) and No.700 (species 750, past the egg and blanks): their pages, sizes, moves and machines as
     * HeartFelt's cart keeps them ([NdsArt.HEARTFELT_DEX]). */
    private fun dexCart(): File {
        val personal = List(1100) { id ->
            ByteArray(44).also {
                for (s in 0 until 6) it[s] = (10 * id + s).toByte()
                when (id) {
                    1 -> { it[6] = 12; it[7] = 3; it.u16(0x16, 65) }
                    750 -> { it[6] = 9; it[7] = 9; it[8] = 45; it[0x10] = 0x1F; it.u16(0x16, 300); it[0x18] = 7; it[0x19] = 9; it.u16(0x1A, 56) }
                }
            }
        }
        val abilities = List(301) { when (it) { 65 -> "LEAFY"; 56 -> "CHARMED"; 300 -> "FAR PAST"; else -> "" } }
        val bank = { lines: Map<Int, String> -> textBank(List(800) { lines[it] ?: "" }) }
        val messages = List(817) { b ->
            when (b) {
                720 -> textBank(abilities)
                803 -> bank(mapOf(1 to "A small seed.", 750 to "A ribbon wrapper."))
                816 -> bank(mapOf(1 to "Seed Pokémon", 750 to "Intertwining Pokémon"))
                814 -> bank(mapOf(1 to "9’09”", 750 to "3’03”"))
                812 -> bank(mapOf(1 to "999.9 lbs.", 750 to "51.8 lbs."))
                else -> ByteArray(0)
            }
        }
        val heights = ByteArray(494 * 4).also { it.u16(4, 7) }
        val weights = ByteArray(494 * 4).also { it.u16(4, 69) }
        // 41 { move, level } a species id (the 1.0.15 build's), 0xFFFF last.
        val learnsets = ByteArray(1100 * 164).also { l ->
            for (id in 0 until 1100) l.u16(id * 164, 0xFFFF)
            l.u16(164, 33); l.u16(164 + 2, 1); l.u16(164 + 4, 45); l.u16(164 + 6, 3); l.u16(164 + 8, 0xFFFF)
            l.u16(750 * 164, 34); l.u16(750 * 164 + 2, 1); l.u16(750 * 164 + 4, 0xFFFF)
        }
        // 112 machines (16 bytes of bits a species): species 1 fits TM06 (index 5), HM01 (92), Dive (100), TM00 (101), TM93 (102).
        val machineMoves = ByteArray(112 * 2).also { m -> for (i in 0 until 112) m.u16(i * 2, 1000 + i) }
        val machineBits = ByteArray(1100 * 16).also { b -> for (i in listOf(5, 92, 100, 101, 102)) b[16 + i / 8] = (b[16 + i / 8].toInt() or (1 shl (i % 8))).toByte() }
        val addons = List(21) { when (it) { 14 -> machineBits; 20 -> machineMoves; else -> ByteArray(0) } }
        // Species 1 to species 2 at 16; to a form (Raichu's ids with a form in the top bits: past the last id, dropped).
        val evolutions = List(1100) { id -> ByteArray(56).also { if (id == 1) { it.u16(0, 4); it.u16(2, 16); it.u16(4, 2); it.u16(6, 7); it.u16(8, 80); it.u16(10, 2074) } } }
        return cart(mapOf(
            "/a/0/0/2" to NdsTestCart.narc(personal),
            "/a/0/2/7" to NdsTestCart.narc(messages),
            "/a/0/7/4" to NdsTestCart.narc(listOf(heights, weights)),
            "/a/0/3/3" to NdsTestCart.narc(listOf(learnsets)),
            "/a/0/3/4" to NdsTestCart.narc(evolutions),
            "/a/0/2/8" to NdsTestCart.narc(addons),
            "/a/0/2/0" to NdsTestCart.narc(List(8) { ByteArray(0) }),
        ))
    }

    @Test
    fun `the DEX - pages by species id under national numbers, sizes from the text past 493, flat learnsets, machines reordered`() {
        val rom = dexCart()
        val art = File(dir, "art")
        assertTrue(NdsArt.extractTo(rom, art))
        val saved = NdsArt.dir
        try {
            NdsArt.dir = art
            HeartfeltGold.data = NdsArt.readHeartfelt(rom)
            val t = POKEDEX_HEARTFELT
            val g = GEN4_DEX_HEARTFELT
            // National numbers over its ids: 1..493 as they are, 494 on at +50.
            assertEquals(750, PokedexSource.speciesFor(t, 700))
            assertEquals(544, PokedexSource.speciesFor(t, 494))
            assertEquals(700, PokedexSource.nationalOf(t, 750))
            assertEquals(0, PokedexSource.nationalOf(t, 520))
            assertEquals(0, PokedexSource.nationalOf(t, 1100))
            assertEquals((1..1025).toList(), Gen4Dex.regionalOrder(g)!!.toList())
            val sylvan = Gen4Dex.entry(g, 700)!!
            assertEquals(700, sylvan.national)
            assertEquals(750, sylvan.species)
            assertEquals("Intertwining", sylvan.category)
            assertEquals("A ribbon wrapper.", sylvan.description)
            assertEquals(10, sylvan.heightDm)                                          // 3'03"
            assertEquals(235, sylvan.weightHg)                                         // 51.8 lbs.
            assertEquals(listOf("FAR PAST", "CHARMED"), sylvan.abilities)              // u16s at 0x16 and 0x1A
            assertEquals(listOf(7500, 7501, 7502, 7504, 7505, 7503).map { it and 0xFF }, sylvan.baseStats)
            assertEquals(9, sylvan.type1)
            assertEquals(45, sylvan.catchRate)
            assertEquals(listOf(LevelMove(1, 34)), Gen4Dex.levelUp(g, 750))
            val first = Gen4Dex.entry(g, 1)!!
            assertEquals(7, first.heightDm)                                            // to 493: the zukan's, not the text
            assertEquals(69, first.weightHg)
            assertEquals(listOf("LEAFY"), first.abilities)
            assertEquals(listOf(LevelMove(1, 33), LevelMove(3, 45)), Gen4Dex.levelUp(g, 1))
            // TM01..TM100 then HM01..HM08: hg-engine's index 102 is TM93, 92 HM01; Dive and TM00 aren't listed.
            assertEquals(listOf(TeachMove("TM06", 1005), TeachMove("TM93", 1102), TeachMove("HM01", 1092)), Gen4Dex.machines(g, 1))
            assertEquals(mapOf(1 to listOf(EvoLink(1, 2, listOf(EvoReq.Level(16))))), Gen4Dex.evolutions(g)!!.filterKeys { it == 1 })
        } finally {
            NdsArt.dir = saved
        }
    }

    @Test
    fun `the level-up table's stride - 41 moves a species in the 1_0_15 build, 34 in the earlier one`() {
        fun table(stride: Int, count: Int) = ByteArray(stride * count).also { l ->
            for (id in 0 until count) l.u16(id * stride, 0xFFFF)
            for (id in 1 until count) { l.u16(id * stride, 33); l.u16(id * stride + 2, 1) }
        }
        assertEquals(164, NdsArt.heartfeltLearnsetStride(table(164, 1561)))
        assertEquals(136, NdsArt.heartfeltLearnsetStride(table(136, 1600)))
        assertEquals(136, NdsArt.heartfeltLearnsetStride(ByteArray(0)))
    }

    @Test
    fun `the text's sizes - feet and inches, pounds with a thousands comma`() {
        assertEquals(7, NdsArt.heartfeltHeight("2’04”"))
        assertEquals(69, NdsArt.heartfeltWeight("15.2 lbs."))
        assertEquals(10000, NdsArt.heartfeltWeight("2,204.6 lbs."))
        assertEquals(0, NdsArt.heartfeltHeight("???"))
        assertEquals(0, NdsArt.heartfeltWeight(""))
    }

    @Test
    fun `the Pokedex - a bit per species id, seen at +0x400, listed by national number`() {
        // The fixture's six given creatures (species 750 and 937 past the egg: national 700 and 887), caught and seen.
        val dex = read().pokedex!!
        assertEquals(POKEDEX_HEARTFELT, dex.tables)
        assertEquals(setOf(6, 25, 155, 445, 700, 887), dex.caught)
        assertTrue(dex.seen.containsAll(dex.caught))
        assertTrue(dex.national)
        // A made-up body: species 750 caught and seen, 544 (national 494) only seen, 520 (a blank) seen but not listed.
        val body = 0x02100000L
        val ram = ByteArray(0x3000)
        val dexAt = 0x14A8
        byteArrayOf(0xFE.toByte(), 0xCA.toByte(), 0xEF.toByte(), 0xBE.toByte()).copyInto(ram, dexAt)
        fun set(base: Int, id: Int) { ram[dexAt + base + (id - 1) / 8] = (ram[dexAt + base + (id - 1) / 8].toInt() or (1 shl ((id - 1) % 8))).toByte() }
        set(4, 750); set(0x400, 750); set(0x400, 544); set(0x400, 520)
        val r = object : MemoryReader {
            override fun readCoreMemory(addr: Long, size: Int) = ram.copyOfRange((addr - body).toInt(), (addr - body).toInt() + size)
        }
        val state = readGen4PokedexState(r, GEN4_HEARTFELT_GOLD, body)!!
        assertEquals(setOf(494, 700), state.seen)
        assertEquals(setOf(700), state.caught)
    }

    /** The DEX read from a real cart, only when POCKET_TEST_HEARTFELT_ROM names one (nothing of the game is in the
     * repository): what the desktop's ds_dex_art / ds_dex_page give its 1.0.15 build, but for the level-up moves, read
     * at this build's own stride ([NdsArt.heartfeltLearnsetStride]). Each page is printed in the desktop's order too, to
     * set beside a dump of the desktop's. */
    @Test
    fun `the DEX from a real cart - the desktop's pages`() {
        val rom = System.getenv("POCKET_TEST_HEARTFELT_ROM")?.let(::File)?.takeIf { it.isFile }
        assumeTrue("POCKET_TEST_HEARTFELT_ROM not set", rom != null)
        val art = File(dir, "real")
        assertTrue(NdsArt.extractTo(rom!!, art))
        val saved = NdsArt.dir
        try {
            NdsArt.dir = art
            HeartfeltGold.data = NdsArt.readHeartfelt(rom)
            val g = GEN4_DEX_HEARTFELT
            for (n in listOf(1, 155, 236, 445, 700, 744, 887)) {
                val e = Gen4Dex.entry(g, n)!!
                val s = e.species
                val st = e.baseStats
                println("ID $s No.$n cat=${e.category} h=${e.heightDm} w=${e.weightHg} stats=${st[0]},${st[1]},${st[2]},${st[5]},${st[3]},${st[4]} types=${e.type1}/${e.type2} abilities=${e.abilities}")
                println("DESC ${e.description}")
                println("MOVES" + Gen4Dex.levelUp(g, s).orEmpty().joinToString("") { " ${it.level}:${it.move}" })
                println("MACH" + Gen4Dex.machines(g, s).orEmpty().joinToString("") { " ${it.label}=${it.move}" })
                println("EVO" + Gen4Dex.evolutions(g)!!.values.flatten().filter { it.from == s || it.to == s }.joinToString("") { " ${it.from}>${it.to} ${it.reqs}" })
                println("FRONT ${File(art, "${NdsArt.HEARTFELT_FRONT}/$s.png").isFile}")
            }
            val first = Gen4Dex.entry(g, 1)!!
            assertEquals(listOf(7, 69, 1), listOf(first.heightDm, first.weightHg, first.species))
            assertEquals(listOf(LevelMove(1, 33), LevelMove(1, 45)), Gen4Dex.levelUp(g, 1)!!.take(2))
            val machines = Gen4Dex.machines(g, 1)!!
            assertTrue(TeachMove("TM06", 92) in machines && TeachMove("TM22", 76) in machines && TeachMove("HM01", 15) in machines)
            assertTrue(machines.none { it.label == "TM01" })
            val past = Gen4Dex.entry(g, 700)!!
            assertEquals(listOf(750, 10, 235, 95), listOf(past.species, past.heightDm, past.weightHg, past.baseStats[0]))
            assertEquals(887, Gen4Dex.entry(g, 887)!!.national)
            assertTrue(listOf(1, 750, 937).all { File(art, "${NdsArt.HEARTFELT_FRONT}/$it.png").isFile })
        } finally {
            NdsArt.dir = saved
        }
    }
}

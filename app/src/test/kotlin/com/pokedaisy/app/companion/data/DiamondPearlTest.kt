package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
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
        assertEquals(0x021C5A08L, GEN4_DIAMOND_US.battle!!.fieldSystemPtr)
        assertEquals(0x020F2D94L, GEN4_DIAMOND_US.battle!!.battleTemplate)
        assertEquals(0x4CC, GEN4_DIAMOND_US.battle!!.offPanelShown)
        assertEquals(0x4D0, GEN4_PLATINUM_US.battle!!.offPanelShown)
        val map = GEN4_DIAMOND_US.townMap!!
        assertEquals(0x021C5A08L, map.fieldSystemPtr)
        assertEquals(0x38 to 0x2C, map.offPlayerAvatar to map.offAvatarMapObject)
        assertEquals(0xD94, map.varsOff)
        assertSame(mapPlaceIdsDiamond, map.headerPlaces)
        assertSame(GEN4_DIAMOND_US, GEN4_PEARL_US)
        assertTrue(GEN4_DIAMOND_US.flySpots.isEmpty())
    }

    /** The diamond_field fixture (Diamond walking on Route 201) with some bytes changed: address to byte. */
    private fun fieldRam(patch: Map<Long, Int> = emptyMap()): MemoryReader {
        val r = FixtureMemoryReader.load("diamond_field")
        return object : MemoryReader {
            override fun readCoreMemory(addr: Long, size: Int): ByteArray {
                val out = r.readCoreMemory(addr, size)
                for ((at, v) in patch) if (at in addr until addr + size) out[(at - addr).toInt()] = v.toByte()
                return out
            }
        }
    }

    private fun readField(patch: Map<Long, Int> = emptyMap()): Telemetry {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        romLanguage = 'E'
        romGameCode = "ADAE"
        return readGen4Telemetry(fieldRam(patch), gen4ConfigFor(GameKind.PLATINUM, "ADAE")!!)
    }

    private fun word(r: MemoryReader, at: Long) = u32le(r.readCoreMemory(at, 4), 0)

    @Test
    fun `MAP - the player's block live from the field, Route 201`() {
        val t = readField()
        assertEquals(342, t.mapNum)
        assertEquals(4 to 26, t.regionMapTile)
        assertEquals(16, t.regionMapSectionId)   // Route 201, Platinum's place id
        assertEquals("Route 201", placeNamesPlatinum[t.regionMapSectionId])
        assertEquals(0L, t.townsVisited)
        // Live, not the save's: the MapObject a block west, the save's Location where it was.
        val r = fieldRam()
        val obj = word(r, word(r, word(r, 0x021C5A08) + 0x38) + 0x2C)
        val x = word(r, obj + 0x64) - 32
        val moved = readField((0 until 4).associate { obj + 0x64 + it to ((x ushr (8 * it)) and 0xFF).toInt() })
        assertEquals(3 to 26, moved.regionMapTile)
    }

    @Test
    fun `MAP - indoors, the door they went in by, and the first arrivals`() {
        val r = fieldRam()
        val location = word(r, word(r, 0x021C5A08) + 0x1C)
        // The player's house (header 414): the special spawn's block, Twinleaf Town.
        val home = readField(mapOf(location to (414 and 0xFF), (location + 1) to (414 shr 8)))
        assertEquals(414, home.mapNum)
        assertEquals(3 to 27, home.regionMapTile)
        assertEquals("Twinleaf Town", placeNamesPlatinum[home.regionMapSectionId])
        // First arrivals 0 (Twinleaf), 1 (Sandgem) and 7 (Jubilife): flag 0x9B0 on, after the 288 vars.
        val flags = word(r, GEN4_DIAMOND_US.saveDataPtr) + GEN4_DIAMOND_US.bodyOff + 0xD94 + 288 * 2
        assertEquals(0x83L, readField(mapOf(flags + 0x9B0 / 8 to 0x83)).townsVisited)
    }

    @Test
    fun `MAP - Diamond's own picture on Platinum's grid and fly blocks`() {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        val model = activeRegionMap()!!
        assertEquals(NdsArt.DIAMOND_MAP, model.images.single())
        assertEquals(20, model.marks.size)
        assertEquals(NdsArt.diamondBlock(0, 0), model.marks[0].asset)
        diamondPearl = false
        assertEquals(NdsArt.PLATINUM_MAP, activeRegionMap()!!.images.single())
    }

    /** The diamond_battle fixture (a wild battle at the command panel) with battler 0's selection step set to [step]. */
    private fun battleRam(step: Int? = null): MemoryReader {
        val r = FixtureMemoryReader.load("diamond_battle")
        if (step == null) return r
        val b = GEN4_DIAMOND_US.battle!!
        val fs = u32le(r.readCoreMemory(b.fieldSystemPtr, 4), 0)
        val child = u32le(r.readCoreMemory(u32le(r.readCoreMemory(fs, 4), 0) + b.offChild, 4), 0)
        val bs = u32le(r.readCoreMemory(child + b.offAppData, 4), 0)
        val ctx = u32le(r.readCoreMemory(bs + b.offBattleCtx, 4), 0)
        return object : MemoryReader {
            override fun readCoreMemory(addr: Long, size: Int): ByteArray {
                val out = r.readCoreMemory(addr, size)
                if (ctx in addr until addr + size) out[(ctx - addr).toInt()] = step.toByte()
                return out
            }
        }
    }

    private fun readBattle(code: String, step: Int? = null): Telemetry {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        romLanguage = 'E'
        romGameCode = code
        return readGen4Telemetry(battleRam(step), gen4ConfigFor(GameKind.PLATINUM, code)!!)
    }

    @Test
    fun `a wild battle - both battlers, the foe's side and the panel the battle buttons press`() {
        for (code in listOf("ADAE", "APAE")) {
            val t = readBattle(code)
            assertTrue(code, t.inBattle)
            assertFalse(code, t.isDoubleBattle)
            assertEquals(code, listOf(387 to 5), t.party.map { it.species to it.level })
            val me = t.battleMons[BATTLE_POS_PLAYER_LEFT]
            val foe = t.battleMons[BATTLE_POS_OPPONENT_LEFT]
            assertEquals(code, 387 to 5, me.species to me.level)
            assertEquals(code, 21 to 21, me.hp to me.maxHp)
            assertEquals(code, 12 to 12, me.type1 to me.type2)                         // Grass
            assertEquals(code, listOf(33, 110, 0, 0), me.moves.toList())
            assertEquals(code, listOf(35, 40, 0, 0), me.pp.toList())
            assertEquals(code, listOf(12, 12, 8, 9, 11), me.stats!!.toList())
            assertEquals(code, List(7) { 6 }, me.statStages!!.toList())
            assertEquals(code, 396 to 2, foe.species to foe.level)
            assertEquals(code, 14 to 14, foe.hp to foe.maxHp)
            assertEquals(code, 0 to 2, foe.type1 to foe.type2)                         // Normal / Flying
            assertEquals(code, listOf(33, 45, 0, 0), foe.moves.toList())
            // The foe's side (BattleSystem.parties[1]): the wild one alone, decoded as a party record.
            assertEquals(code, listOf(396 to 2), t.battleFoes.map { it.species to it.level })
            assertEquals(code, emptyList<Mon>(), t.enemyParty)                         // a wild one: no FOE TEAM
            assertEquals(code, BATTLE_INPUT_ACTION_SELECT, t.battleInputState)
        }
    }

    @Test
    fun `the battle's panels by battler 0's step, as Platinum's`() {
        val b = GEN4_DIAMOND_US.battle!!
        assertEquals(BATTLE_INPUT_ACTION_SELECT, readGen4BattleInput(battleRam(), b))
        assertEquals(BATTLE_INPUT_MOVE_SELECT, readGen4BattleInput(battleRam(3), b))
        assertEquals(BATTLE_INPUT_BAG_OPEN, readGen4BattleInput(battleRam(7), b))
        assertEquals(BATTLE_INPUT_PARTY_OPEN, readGen4BattleInput(battleRam(9), b))
        assertEquals(BATTLE_INPUT_BUSY, readGen4BattleInput(battleRam(13), b))
        // Platinum's panel word (4 bytes on) isn't Diamond's: read there, the commands never count as drawn.
        assertEquals(BATTLE_INPUT_BUSY, readGen4BattleInput(battleRam(), b.copy(offPanelShown = 0x4D0)))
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
    fun `their own guide - Diamond's or Pearl's by the cart, Platinum's unchanged`() {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        romGameCode = "ADAE"
        assertEquals(GuideId.DIAMOND, guideId(GameKind.PLATINUM, null))
        assertTrue(gameGuide(GuideId.DIAMOND)!!.world === DIAMOND_WORLD)
        romGameCode = "APAE"
        assertEquals(GuideId.PEARL, guideId(GameKind.PLATINUM, null))
        assertTrue(gameGuide(GuideId.PEARL)!!.world === PEARL_WORLD)
        assertFalse(gameGuide(GuideId.PEARL)!!.verified)
        diamondPearl = false
        romGameCode = "CPUE"
        assertEquals(GuideId.PLATINUM, guideId(GameKind.PLATINUM, null))
        assertTrue(gameGuide(GuideId.PLATINUM)!!.world === PLATINUM_WORLD)
    }

    /** The diamond_battle fixture's save (a new game: TURTWIG, no badges), as the GUIDE reads it; [badges] and
     * [cleared] written over its TrainerInfo (+0x1A, bit 0 of +0x1D) when given. */
    private fun progress(hour: Int = 12, badges: Int? = null, cleared: Boolean = false): SaveProgress {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        val fixture = FixtureMemoryReader.load("diamond_battle")
        val body = u32le(fixture.readCoreMemory(GEN4_DIAMOND_US.saveDataPtr, 4), 0) + GEN4_DIAMOND_US.bodyOff
        val trainer = body + GEN4_DIAMOND_US.trainerOff
        val r = object : MemoryReader {
            override fun readCoreMemory(addr: Long, size: Int): ByteArray {
                val b = fixture.readCoreMemory(addr, size)
                fun put(at: Long, v: Int) { if (at in addr until addr + b.size) b[(at - addr).toInt()] = v.toByte() }
                badges?.let { put(trainer + 0x1A, it) }
                if (cleared) put(trainer + 0x1D, 1)
                return b
            }
        }
        return readGen4Progress(r, GEN4_DIAMOND_US, body, hour)!!
    }

    private fun MapEncounters.grassNames() = grass.map { speciesName(it.species) to it.percent }

    @Test
    fun `GUIDE - the save's vars, flags and badges at Diamond's offset`() {
        val p = progress()
        assertEquals(387, p.variable(0x4034))         // the starter: TURTWIG
        assertFalse((0 until 8).any { p.flag(GEN4_BADGE_FLAG + it) })
        assertFalse(p.flag(GEN4_GAME_CLEARED_FLAG))
        assertEquals(12, p.variable(GEN4_VAR_HOUR))
    }

    @Test
    fun `GUIDE - NEXT BOSS walks their gyms in their order, ROARK first`() {
        val p = progress()
        val bosses = gameGuide(GuideId.DIAMOND)!!.bosses
        assertEquals(13, bosses.size)
        assertEquals(listOf("LEADER ROARK", "LEADER GARDENIA", "LEADER MAYLENE", "LEADER CRASHER WAKE", "LEADER FANTINA"),
            bosses.take(5).map { it.title })
        val next = bosses.first { !it.isDone(p) }
        assertEquals("LEADER ROARK", next.title)
        val team = DIAMOND_WORLD.party(next.trainer(p), p)
        assertEquals(listOf("GEODUDE" to 12, "ONIX" to 12, "CRANIDOS" to 14), team.map { speciesName(it.species) to it.level })
        assertEquals(listOf("Stealth Rock", "Rock Throw"), team[0].moves.map { lookupMove(it).name })
        for (b in bosses) {
            val t = DIAMOND_WORLD.party(b.trainer(p), p)
            assertTrue(b.title, t.size in 2..6 && t.all { it.moves.isNotEmpty() && it.level in 2..100 })
        }
        assertEquals(66, DIAMOND_WORLD.party(bosses.last().trainer(p), p).maxOf { it.level })   // GARCHOMP
        // Every badge: the League. The game cleared: all of it, the champion by TrainerInfo's gameCleared.
        assertEquals("LEADER GARDENIA", bosses.first { !it.isDone(progress(badges = 1)) }.title)
        assertEquals("ELITE FOUR AARON", bosses.first { !it.isDone(progress(badges = 0xFF)) }.title)
        assertTrue(bosses.all { it.isDone(progress(badges = 0xFF, cleared = true)) })
    }

    @Test
    fun `GUIDE - ROUTE 201's grass by the clock, and each game's own forest`() {
        val day = DIAMOND_WORLD.encounters(0, 342, progress(hour = 12))
        assertEquals(setOf("STARLY" to 50, "BIDOOF" to 50), day.grassNames().toSet())
        assertEquals(2 to 3, day.grass.first().minLevel to day.grass.first().maxLevel)
        val night = DIAMOND_WORLD.encounters(0, 342, progress(hour = 22))
        assertEquals(setOf("BIDOOF" to 60, "STARLY" to 40), night.grassNames().toSet())
        // ETERNA FOREST: SILCOON in Diamond's grass, CASCOON in Pearl's.
        val forest = 203   // MAP_ETERNA_FOREST
        val di = DIAMOND_WORLD.encounters(0, forest, progress()).grassNames().toMap()
        val pe = PEARL_WORLD.encounters(0, forest, progress()).grassNames().toMap()
        assertTrue("SILCOON" in di && "CASCOON" !in di)
        assertTrue("CASCOON" in pe && "SILCOON" !in pe)
        // A house in Twinleaf Town: none.
        assertTrue(DIAMOND_WORLD.encounters(0, 414, progress()).isEmpty)
    }

    @Test
    fun `GUIDE - HERE's item balls by Diamond's places, with the save's flags`() {
        activeGame = GameKind.PLATINUM
        diamondPearl = true
        // ROUTE 217's HM08 ball, outdoors; ROUTE 202's POTION, not picked up yet.
        val route217 = areaThings(GuideId.DIAMOND, areaSection(GameKind.PLATINUM, 385, -1))
        val hm08 = route217.single { it.kind == AreaKind.ITEM && it.id == 427 }
        assertEquals("", hm08.where)
        val route202 = areaThings(GuideId.DIAMOND, areaSection(GameKind.PLATINUM, 343, -1))
        val potion = route202.first { it.kind == AreaKind.ITEM && it.id == 17 }
        assertFalse(progress().flag(potion.flag))
        assertTrue(allAreaThings(GuideId.PEARL).values.flatten().any { it.where.isNotEmpty() })
        assertTrue(allAreaThings(GuideId.DIAMOND).values.flatten().none { it.kind == AreaKind.HIDDEN })
    }
}

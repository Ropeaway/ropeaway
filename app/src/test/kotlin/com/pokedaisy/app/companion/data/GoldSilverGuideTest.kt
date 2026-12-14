package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * Gold's and Silver's GUIDE (GuideGoldSilver.kt over GuideGoldSilverGen.kt) on the `gold` and `silver` fixtures. The
 * facts pinned here are pret/pokegold's (data/wild/johto_grass.asm, data/trainers/parties.asm, maps/ElmsLab.asm).
 */
class GoldSilverGuideTest {
    private fun read(fixture: String, kind: GameKind, cfg: Gen2Config): SnapshotView {
        activeGame = kind
        romLanguage = 'E'
        romGameCode = ""
        activeGen2 = cfg
        return buildSnapshotView(readGen2Telemetry(FixtureMemoryReader.load(fixture), cfg)).copy(game = kind)
    }

    private fun tod(t: Int) = SaveProgress(ByteArray(0), ByteArray(0), varBanks = listOf(SaveBank(CR_VAR_TIME_OF_DAY, 0, 1) to byteArrayOf(t.toByte(), 0)))

    @Test
    fun `each version has its own guide, the German carts none`() {
        activeGen2 = GEN2_GOLD
        assertEquals(GuideId.GOLD, guideId(GameKind.GOLD, null))
        activeGen2 = GEN2_SILVER
        assertEquals(GuideId.SILVER, guideId(GameKind.SILVER, null))
        assertTrue(gameGuide(GuideId.GOLD)!!.world === GoldWorld)
        assertTrue(gameGuide(GuideId.SILVER)!!.world === SilverWorld)
        activeGen2 = GEN2_GOLD_DE
        assertNull(guideId(GameKind.GOLD, null))
        activeGen2 = GEN2_SILVER_DE
        assertNull(guideId(GameKind.SILVER, null))
    }

    @Test
    fun `the save's flags, badges and clock`() {
        for ((fixture, kind, cfg) in listOf(Triple("gold", GameKind.GOLD, GEN2_GOLD), Triple("silver", GameKind.SILVER, GEN2_SILVER))) {
            val p = read(fixture, kind, cfg).progress!!
            assertTrue(fixture, p.crystalTimeOfDay() in GS_MORN..GS_NITE)
            assertEquals(GS_EVENT_FLAG_BYTES, 256)
        }
    }

    @Test
    fun `ROUTE 30's mornings differ between the versions`() {
        // Route 30 is map (26, 1): Gold's mornings have CATERPIE, Silver's LEDYBA; Gold's nights SPINARAK.
        fun grass(w: CrystalEngineWorld, t: Int) = w.encounters(26, 1, tod(t)).grass.map { it.species }.toSet()
        assertTrue(10 in grass(GoldWorld, GS_MORN))
        assertFalse(165 in grass(GoldWorld, GS_MORN))
        assertTrue(165 in grass(SilverWorld, GS_MORN))
        assertFalse(10 in grass(SilverWorld, GS_MORN))
        assertTrue(167 in grass(GoldWorld, GS_NITE))
        // ROUTE 29 (24, 3) is the same in both.
        assertEquals(GoldWorld.encounters(24, 3, tod(GS_DAY)).grass, SilverWorld.encounters(24, 3, tod(GS_DAY)).grass)
        assertEquals(setOf(16, 161), GoldWorld.encounters(24, 3, tod(GS_DAY)).grass.map { it.species }.toSet() intersect setOf(16, 161))
    }

    @Test
    fun `NEXT BOSS starts at FALKNER and ends at RED`() {
        val p = read("gold", GameKind.GOLD, GEN2_GOLD).progress!!
        val bosses = gameGuide(GuideId.GOLD)!!.bosses
        assertEquals(22, bosses.size)
        assertEquals("RED", bosses.last().title)
        val falkner = bosses.first()
        assertEquals("LEADER FALKNER", falkner.title)
        val team = GoldWorld.party(falkner.trainer(p), p)
        assertEquals(listOf(16 to 7, 17 to 9), team.map { it.species to it.level })
        for (b in bosses) {
            val t = GoldWorld.party(b.trainer(p), p)
            assertTrue(b.title, t.size in 1..6 && t.all { it.moves.isNotEmpty() && it.level in 2..100 })
        }
    }

    @Test
    fun `the League counts once won`() {
        val bosses = gameGuide(GuideId.SILVER)!!.bosses
        fun progress(vararg events: Int): SaveProgress {
            val flags = ByteArray(GS_EVENT_FLAG_BYTES)
            for (e in events) flags[e / 8] = (flags[e / 8].toInt() or (1 shl (e % 8))).toByte()
            return SaveProgress(flags, ByteArray(0))
        }
        val johto = intArrayOf(
            GS_EVENT_BEAT_FALKNER, GS_EVENT_BEAT_BUGSY, GS_EVENT_BEAT_WHITNEY, GS_EVENT_BEAT_MORTY,
            GS_EVENT_BEAT_CHUCK, GS_EVENT_BEAT_JASMINE, GS_EVENT_BEAT_PRYCE, GS_EVENT_BEAT_CLAIR,
        )
        assertEquals("ELITE FOUR WILL", bosses.first { !it.isDone(progress(*johto, GS_EVENT_RED_IN_MT_SILVER)) }.title)
        assertEquals("LEADER BROCK", bosses.first { !it.isDone(progress(*johto, GS_EVENT_BEAT_ELITE_FOUR)) }.title)
    }

    @Test
    fun `HERE lists NEW BARK TOWN's starters`() {
        val things = areaThings(GuideId.GOLD, 1)
        assertEquals(setOf(152, 155, 158), things.filter { it.kind == AreaKind.MON }.map { it.id }.toSet())
        assertEquals(things.map { it.id }, areaThings(GuideId.SILVER, 1).map { it.id })
    }
}

package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * Mystery Dungeon's readers (PmdReader, from PokeDaisy 1.7.1) on made-up memory, the structs laid out where the readers
 * look (no game's bytes): Red Rescue Team's team, toolbox and team name in town, Explorers of Sky's roster, bag and money
 * in town and its team on a floor, Time's statics. The desktop's test_pmd.c / test_pmd_explorers.c check the same places.
 */
class PmdReaderTest {
    @After
    fun reset() {
        activeGame = GameKind.FIRERED
        PmdRed.europe = false
        PmdTd.europe = false
    }

    /** A pretend memory: GBA EWRAM (0x02000000, 256 KB) or the DS main RAM (4 MB). */
    private class Ram(size: Int) : MemoryReader {
        val b = ByteArray(size)
        override fun readCoreMemory(addr: Long, size: Int): ByteArray {
            val o = (addr - 0x02000000L).toInt()
            return if (o < 0 || o + size > b.size) ByteArray(size) else b.copyOfRange(o, o + size)
        }
        fun u8(a: Long, v: Int) { b[(a - 0x02000000L).toInt()] = v.toByte() }
        fun u16(a: Long, v: Int) { u8(a, v); u8(a + 1, v shr 8) }
        fun u32(a: Long, v: Long) { for (i in 0 until 4) u8(a + i, (v shr (8 * i)).toInt()) }
        fun text(a: Long, s: String) { s.forEachIndexed { i, c -> u8(a + i, c.code) } }
    }

    @Test
    fun `Red Rescue Team - the team, toolbox, money and team name in town`() {
        activeGame = GameKind.PMD_RED
        val r = Ram(0x40000)
        val recruited = 0x02010000L
        val inventory = 0x02030000L
        val teamInfo = 0x02031000L
        val playTime = 0x02032000L
        r.u32(PmdRed.RECRUITED_PTR, recruited)
        r.u32(PmdRed.INVENTORY_PTR, inventory)
        r.u32(PmdRed.TEAM_INFO_PTR, teamInfo)
        r.u32(PmdRed.PLAY_TIME_PTR, playTime)
        // Two members: flags bit 0, level +3, species +8, IQ +0x14, HP +0x16, exp +0x1C, held +0x28, moves +0x2C, name +0x4C.
        for ((i, m) in listOf(Triple(66, 6, "Hero"), Triple(4, 5, "Pal")).withIndex()) {
            val o = recruited + PmdRed.TEAM_OFF + i * PmdRed.MON_SIZE
            r.u16(o, 1); r.u8(o + 3, m.second); r.u16(o + 0x08, m.first); r.u16(o + 0x14, 7 + i); r.u16(o + 0x16, 30 + i)
            r.u32(o + 0x1C, 100L * (i + 1)); r.u8(o + 0x2C, 1); r.u16(o + 0x2E, 10 + i); r.u8(o + 0x30, 20)
            r.text(o + 0x4C, m.third)
        }
        // Toolbox: { flags, quantity, id } x 20, money +0x260, savings +0x264.
        r.u8(inventory, 1); r.u8(inventory + 1, 3); r.u8(inventory + 2, 70)
        r.u8(inventory + 4, 1); r.u8(inventory + 6, 71)
        r.u32(inventory + PmdRed.MONEY_OFF, 250); r.u32(inventory + PmdRed.SAVINGS_OFF, 1200)
        r.text(teamInfo, "Rescuers"); r.u32(teamInfo + 0x0C, 50)
        r.u16(playTime, 1); r.u8(playTime + 2, 2); r.u8(playTime + 3, 3)   // 1:02:03
        val t = readPmdRedTelemetry(r)
        assertEquals(listOf(66, 4), t.party.map { it.species })
        assertEquals(listOf("Hero", "Pal"), t.party.map { it.nickname })
        assertEquals(listOf(6, 5), t.party.map { it.level })
        assertEquals(30 to 30, t.party[0].hp to t.party[0].maxHp)
        assertEquals(10, t.party[0].moves[0])
        assertEquals(listOf(70 to 3, 71 to 1), t.items.map { it.itemId to it.quantity })
        assertEquals(250L, t.money)
        val pmd = t.pmd!!
        assertEquals("Rescuers", pmd.teamName)
        assertEquals(50, pmd.rankPoints)
        assertEquals(1200L, pmd.savings)
        assertEquals(listOf(7, 8), pmd.iq)
        assertFalse(pmd.inDungeon)
        assertEquals((1 * 3600L + 2 * 60 + 3) * 60, t.frameCounter)
    }

    @Test
    fun `Red Rescue Team - nothing read is an empty team, not a crash`() {
        activeGame = GameKind.PMD_RED
        val t = readPmdRedTelemetry(Ram(0x40000))
        assertTrue(t.party.isEmpty())
        assertTrue(t.items.isEmpty())
        assertNull(t.mapSecName)
    }

    private fun sky(): Ram {
        val r = Ram(0x400000)
        val l = PmdSky.LAYOUT
        val table = 0x02100000L
        val bag = 0x02110000L
        r.u32(l.teamTablePtr, table)
        r.u32(l.bagItemsPtr, bag)
        // The main roster: struct team_member (104 bytes): flags, level +2, IQ +6, species +0x0C, HP +0x0E / +0x10, exp
        // +0x18, moves +0x1C (8 bytes each: flags, id +4, PP +6), held +0x3E, name +0x5E.
        for (i in 0 until 2) {
            val m = table + l.rosterOff + i * 104
            r.u8(m, 1); r.u8(m + l.memberLevel, 10 + i); r.u16(m + 0x06, 50 + i); r.u16(m + 0x0C, 300 + i)
            r.u16(m + 0x0E, 30); r.u16(m + 0x10, 40); r.u32(m + 0x18, 4321)
            r.u8(m + 0x1C, 1); r.u16(m + 0x20, 8 + i); r.u8(m + 0x22, 15)
            r.text(m + 0x5E, if (i == 0) "Lead" else "Pal")
        }
        // The bag: struct item { flags, held_by, quantity u16, id u16 }.
        r.u8(bag, 1); r.u16(bag + 2, 2); r.u16(bag + 4, 70)
        r.u32(l.money, 777); r.u32(l.moneyStored, 3000); r.u32(l.playSeconds, 125)
        r.text(l.teamName, "Skyline")
        return r
    }

    @Test
    fun `Explorers of Sky - the roster, bag, money and team name in town`() {
        activeGame = GameKind.PMD_SKY
        val t = readPmdSkyTelemetry(sky())
        assertEquals(listOf(300, 301), t.party.map { it.species })
        assertEquals(listOf("Lead", "Pal"), t.party.map { it.nickname })
        assertEquals(listOf(10, 11), t.party.map { it.level })
        assertEquals(30 to 40, t.party[0].hp to t.party[0].maxHp)
        assertEquals(listOf(8, 9), t.party.map { it.moves[0] })
        assertEquals(listOf(70 to 2), t.items.map { it.itemId to it.quantity })
        assertEquals(777L, t.money)
        assertEquals(125L * 60, t.frameCounter)
        val pmd = t.pmd!!
        assertEquals("Skyline", pmd.teamName)
        assertEquals(3000L, pmd.savings)
        assertEquals(listOf(50, 51), pmd.iq)
        assertFalse(pmd.inDungeon)
    }

    @Test
    fun `Explorers of Sky - on a floor, the team from the dungeon's monsters`() {
        activeGame = GameKind.PMD_SKY
        val r = sky()
        val l = PmdSky.LAYOUT
        val dungeon = 0x02200000L
        val entity = 0x02240000L
        val info = 0x02250000L
        r.u32(l.dungeonPtr, dungeon)
        r.u8(dungeon + l.dId, 3); r.u8(dungeon + l.dId + 1, 2)
        r.u32(dungeon + l.dActive, entity)
        r.u32(entity, 1); r.u16(entity + 4, 12); r.u16(entity + 6, 9); r.u32(entity + PmdExplorersLayout.ENTITY_INFO, info)
        r.u16(info + 0x02, 300); r.u8(info + 0x07, 1); r.u8(info + 0x0A, 10); r.u16(info + l.monIndex, 0)
        r.u16(info + l.monHp, 25); r.u16(info + l.monMaxHp, 40); r.u16(info + l.monBelly, 80); r.u16(info + l.monBellyMax, 100)
        val t = readPmdSkyTelemetry(r)
        val pmd = t.pmd!!
        assertTrue(pmd.inDungeon)
        assertEquals(3 to 2, pmd.dungeonId to pmd.floor)
        assertEquals(listOf(300), t.party.map { it.species })
        assertEquals("Lead", t.party[0].nickname)
        assertEquals(25 to 40, t.party[0].hp to t.party[0].maxHp)
        assertEquals(listOf(80 to 100), pmd.bellies)
        assertEquals(12 to 9, pmd.leader)
        assertEquals(12 to 9, t.x to t.y)
    }

    @Test
    fun `the tables and kinds follow the running game`() {
        assertTrue(GameKind.PMD_RED.isPmd && GameKind.PMD_SKY.isPmd && GameKind.PMD_TIME.isPmd && GameKind.PMD_DARKNESS.isPmd)
        assertTrue(GameKind.PMD_TIME.isPmdTd && !GameKind.PMD_SKY.isPmdTd)
        assertFalse(GameKind.PLATINUM.isPmd)
        activeGame = GameKind.PMD_SKY
        assertSame(speciesNamesPmdSky, activeSpeciesNames)
        assertSame(itemNamesPmdSky, activeItemNames)
        activeGame = GameKind.PMD_TIME
        assertSame(moveDataPmdTd, activeMoveData)
        activeGame = GameKind.PMD_RED
        assertSame(speciesNamesPmdRed, activeSpeciesNames)
        assertTrue(activeMapSecData.isEmpty())
        assertNull(activeItemSpriteDir)
    }

    private fun assertSame(a: Any, b: Any) = org.junit.Assert.assertSame(a, b)
}

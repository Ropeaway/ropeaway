package com.pokedaisy.app.companion.data

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.util.Random

/** SHINY ODDS in Gold, Silver and Crystal: real wild foes (the crystal_battle and gold_battle captures) made shiny. */
class Gen2ShinyOddsTest {

    // Base HP, Atk, Def, Spd, SpAtk, SpDef and gender ratio, as pret's pokecrystal data has them.
    private val pidgey = intArrayOf(40, 45, 40, 56, 35, 35, 127)
    private val sentret = intArrayOf(35, 46, 34, 20, 35, 45, 127)

    /** A ROM-shaped base data table: species i at entry i, these two filled in. */
    private fun rom(): ByteArray {
        val r = ByteArray(0x60000)
        val at = 0x51424
        for (s in 1..Gen2ShinyOdds.SPECIES) r[at + (s - 1) * 32] = s.toByte()
        for ((s, b) in listOf(16 to pidgey, 161 to sentret)) {
            for (i in 0 until 6) r[at + (s - 1) * 32 + 1 + i] = b[i].toByte()
            r[at + (s - 1) * 32 + 13] = b[6].toByte()
        }
        return r
    }

    private class Ram(fixture: String, val mode: Long, val enemy: Long) {
        val src = FixtureMemoryReader.load(fixture)
        val mem = HashMap<Long, Byte>()
        var writes = 0
        fun read(addr: Long, len: Int): ByteArray {
            val base = src.readCoreMemory(addr, len)
            return ByteArray(len) { mem[addr + it] ?: base[it] }
        }
        fun write(addr: Long, bytes: ByteArray): Boolean { bytes.forEachIndexed { i, b -> mem[addr + i] = b }; writes++; return true }
        fun setMode(v: Int) { mem[mode] = v.toByte() }
    }

    private fun be16(b: ByteArray, o: Int) = ((b[o].toInt() and 0xFF) shl 8) or (b[o + 1].toInt() and 0xFF)

    @Test fun statsAreTheGames() {
        for ((fx, cfg, base) in listOf(Triple("gold_battle", GEN2_GOLD, pidgey), Triple("crystal_battle", GEN2_CRYSTAL, sentret))) {
            val mon = FixtureMemoryReader.load(fx).readCoreMemory(cfg.enemyMon, 32)
            val st = Gen2ShinyOdds.stats(base, mon[6].toInt() and 0xFF, mon[7].toInt() and 0xFF, mon[13].toInt())
            for (i in 0 until 6) assertEquals("$fx stat $i", be16(mon, 18 + 2 * i), st[i])
        }
    }

    @Test fun genderKeptAndFemaleStarterLeft() {
        val r = Random(3)
        for (dv0 in listOf(0xF3, 0x2A)) {
            val (n0, n1) = Gen2ShinyOdds.shinyDvs(dv0, 0x31, 127, r)!!
            assertTrue(Gen2ShinyOdds.isShiny(n0, n1))
            assertEquals(Gen2ShinyOdds.gender(dv0, 0x31, 127), Gen2ShinyOdds.gender(n0, n1, 127))
        }
        assertNull(Gen2ShinyOdds.shinyDvs(0x10, 0x00, 31, r))
        assertTrue(Gen2ShinyOdds.isShiny(0xEA, 0xAA))
    }

    @Test fun realFoesMadeShiny() {
        for ((fx, cfg, base) in listOf(Triple("gold_battle", GEN2_GOLD, pidgey), Triple("crystal_battle", GEN2_CRYSTAL, sentret))) {
            val t = Gen2ShinyOdds.make(rom(), 0x51424, cfg.battleMode, cfg.enemyMon)
            assertNotNull(t)
            val ram = Ram(fx, cfg.battleMode, cfg.enemyMon)
            val before = ram.read(cfg.enemyMon, 32)
            val roller = Gen2ShinyOdds.Roller(t!!, Random(1))
            ram.setMode(0)
            assertEquals(0, roller.tick(1, ram::read, ram::write))
            ram.setMode(1)
            var n = 0
            repeat(60) { n += roller.tick(1, ram::read, ram::write) }
            assertEquals(fx, 1, n)
            val after = ram.read(cfg.enemyMon, 32)
            val d0 = after[6].toInt() and 0xFF
            val d1 = after[7].toInt() and 0xFF
            assertTrue(Gen2ShinyOdds.isShiny(d0, d1))
            assertEquals(Gen2ShinyOdds.gender(before[6].toInt() and 0xFF, before[7].toInt() and 0xFF, 127), Gen2ShinyOdds.gender(d0, d1, 127))
            val st = Gen2ShinyOdds.stats(base, d0, d1, before[13].toInt())
            assertEquals(st[0], be16(after, 16))
            for (i in 0 until 6) assertEquals(st[i], be16(after, 18 + 2 * i))
            assertArrayEquals(before.copyOfRange(0, 6), after.copyOfRange(0, 6))
            assertArrayEquals(before.copyOfRange(8, 16), after.copyOfRange(8, 16))
        }
    }

    @Test fun neverAtNormalOrOnABattleAlreadyOn() {
        val cfg = GEN2_CRYSTAL
        val t = Gen2ShinyOdds.make(rom(), 0x51424, cfg.battleMode, cfg.enemyMon)!!
        // The game's own odds.
        Ram("crystal_battle", cfg.battleMode, cfg.enemyMon).let { ram ->
            val r = Gen2ShinyOdds.Roller(t, Random(1))
            ram.setMode(0); r.tick(ShinyOdds.NORMAL, ram::read, ram::write); ram.setMode(1)
            repeat(60) { r.tick(ShinyOdds.NORMAL, ram::read, ram::write) }
            assertEquals(0, ram.writes)
        }
        // A battle that was on when the game was loaded (the capture as it is: mode 1 from the start).
        Ram("crystal_battle", cfg.battleMode, cfg.enemyMon).let { ram ->
            val r = Gen2ShinyOdds.Roller(t, Random(1))
            repeat(60) { r.tick(1, ram::read, ram::write) }
            assertEquals(0, ram.writes)
        }
    }

    @Test fun wrongTableRefused() {
        assertNull(Gen2ShinyOdds.make(ByteArray(0x60000), 0x51424, GEN2_CRYSTAL.battleMode, GEN2_CRYSTAL.enemyMon))
        assertNull(Gen2ShinyOdds.targetFor(GEN2_PRISM, rom()))
    }
}

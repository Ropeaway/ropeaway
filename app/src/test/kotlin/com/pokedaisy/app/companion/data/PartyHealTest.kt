package com.pokedaisy.app.companion.data

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** HEAL: the whole party's HP, PP and status, or nothing written at all. */
class PartyHealTest {
    private class Memory(val rom: ByteArray = ByteArray(0x200000)) : GameCalls {
        val cells = HashMap<Long, Byte>()
        var failAt = -1L
        operator fun get(a: Long) = (cells[a] ?: 0).toInt() and 0xFF
        operator fun set(a: Long, v: Int) { cells[a] = v.toByte() }
        override fun call(fn: Long, a0: Int, a1: Int, a2: Int, a3: Int) = 0L
        override fun read(addr: Long, len: Int) = ByteArray(len) { cells[addr + it] ?: 0 }
        override fun write(addr: Long, bytes: ByteArray): Boolean {
            if (addr == failAt) { failAt = -1; return false }
            bytes.forEachIndexed { i, b -> cells[addr + i] = b }
            return true
        }
        override fun rom(off: Long, len: Int) = rom.copyOfRange(off.toInt(), off.toInt() + len)
    }

    private fun hex(s: String) = s.chunked(2).map { it.toInt(16).toByte() }.toByteArray()

    private fun cart(gen2: Boolean) = Memory().apply {
        hex(if (gen2) "01002800ff2300020032" else "01002800ff2302003200ff19").copyInto(rom, if (gen2) 0x41AFB else 0x38000)
        rom[(if (gen2) 0x41AFB + 7 else 0x38000 + 6) + 5] = 25 // move 2
    }

    @Test fun `Game Boy - HP, status and PP with its PP Ups, both generations`() {
        for (gen2 in listOf(false, true)) {
            val m = cart(gen2)
            val (hp, max, status) = if (gen2) Triple(0x22, 0x24, 0x20) else Triple(1, 0x22, 4)
            val (moves, pp) = if (gen2) 2 to 0x17 else 8 to 0x1D
            val mons = 0xD000L
            m[0xC000] = 1
            m[mons + max + 1] = 40
            m[mons + status] = 8
            m[mons + moves] = 1; m[mons + pp] = 0xC0       // three PP Ups, none left
            m[mons + moves + 1] = 2; m[mons + pp + 1] = 3
            val out = healGbParty(m, gen2, 0xC000, mons)
            assertEquals(ItemUseResult.USED, out.result)
            assertEquals(listOf(0), out.fainted)
            assertEquals(listOf(40, 0, 0xC0 or 56, 25, 0), listOf(m[mons + hp + 1], m[mons + status], m[mons + pp], m[mons + pp + 1], m[mons + pp + 2]))
        }
    }

    @Test fun `Game Boy - a write that fails puts every record back, and no table is no heal`() {
        val m = cart(false)
        m[0xC000] = 2
        for (i in 0..1) { m[0xD000L + i * 44 + 0x23] = 30; m[0xD000L + i * 44 + 2] = 5; m[0xD000L + i * 44 + 8] = 1 }
        val before = m.read(0xD000, 88)
        m.failAt = 0xD000L + 44
        assertEquals(ItemUseResult.FAILED, healGbParty(m, false, 0xC000, 0xD000).result)
        assertArrayEquals(before, m.read(0xD000, 88))
        assertEquals(ItemUseResult.FAILED, healGbParty(Memory(), false, 0xC000, 0xD000).result)
    }

    @Test fun `GBA - the first special must be the nurse's routine`() {
        val code = hex("f0b557464e464546e0b481b0002080462a480078804549d229498a466e466420444644435444201c")
        val m = Memory()
        val pc = PcFns(0x08000101L, 60, 0x08000200L, 0x08000301L, listOf(0L, 0L))
        m.write(0x08000200, hex("01040008"))
        assertFalse(healSupported(pc, m::read))
        assertTrue(healSupported(pc.copy(healSong = 368), m::read))
        m.write(0x08000400, code)
        assertTrue(healSupported(pc, m::read))
        m.write(0x08000200, hex("00040008")) // no thumb bit
        assertFalse(healSupported(pc.copy(healSong = 368), m::read))
    }

    // ---- DS

    private fun w16(b: ByteArray, o: Int, v: Int) { b[o] = v.toByte(); b[o + 1] = (v shr 8).toByte() }
    private fun r16(b: ByteArray, o: Int) = (b[o].toInt() and 0xFF) or ((b[o + 1].toInt() and 0xFF) shl 8)
    private fun crypt(b: ByteArray, off: Int, len: Int, seed: Long) {
        var s = seed
        for (i in 0 until len step 2) {
            s = (s * 0x41C64E6DL + 0x6073L) and 0xFFFFFFFFL
            w16(b, off + i, r16(b, off + i) xor (s ushr 16).toInt())
        }
    }

    private fun mon(size: Int, egg: Boolean = false): ByteArray {
        val raw = ByteArray(size)
        w16(raw, 2, 0x1234)
        w16(raw, 8, 25)
        w16(raw, 0x28, 33)
        raw[0x30] = 1; raw[0x34] = 2 // one PP left, two PP Ups
        if (egg) raw[0x3B] = 0x40
        val sum = (8 until 0x88 step 2).sumOf { r16(raw, it) } and 0xFFFF
        w16(raw, 6, sum)
        raw[0x88] = 8; raw[0x8C] = 20
        w16(raw, 0x8E, 0); w16(raw, 0x90, 44)
        crypt(raw, 8, 0x80, sum.toLong()); crypt(raw, 0x88, size - 0x88, 0x12340000L)
        return raw
    }

    private fun ds(size: Int, party: Long, heal: (Memory, Boolean, (Int) -> Int) -> ItemUseResult, m: Memory) {
        val mons = listOf(mon(size), mon(size, egg = true))
        m[party + 4] = 2
        mons.forEachIndexed { i, b -> m.write(party + 8 + i * size, b) }
        assertEquals(ItemUseResult.NOT_NOW, heal(m, false) { 35 })
        assertEquals(ItemUseResult.FAILED, heal(m, true) { 0 })
        assertArrayEquals(mons[0], m.read(party + 8, size))
        assertEquals(ItemUseResult.USED, heal(m, true) { 35 })
        val rec = Gen4Record.decode(m.read(party + 8, size), size = size)!!
        assertEquals(listOf(44, 0, 49), listOf(rec.hp, rec.status, rec.pp(0)))
        assertArrayEquals(mons[1], m.read(party + 8 + size, size)) // the Egg
    }

    @Test fun `DS - Gen 4's and Gen 5's records, an Egg left alone`() {
        val g4 = gen4ConfigFor(GameKind.PLATINUM)!!
        val m = Memory()
        m.write(g4.saveDataPtr, hex("00002702"))
        ds(0xEC, 0x02270000L + g4.bodyOff + g4.partyOff, { mem, free, pp -> healGen4Party(g4, mem, free, pp) }, m)
        val g5 = gen5ConfigFor(GameKind.BLACK)!!
        val n = Memory()
        n.write(g5.saveControlPtr, hex("00002602"))
        n.write(0x02260000L + g5.offBackupSystem, hex("00102602"))
        n.write(0x02261000L + g5.offImage, hex("00002702"))
        ds(0xDC, 0x02270000L + g5.partyOff, { mem, free, pp -> healGen5Party(g5, mem, free, pp) }, n)
    }
}

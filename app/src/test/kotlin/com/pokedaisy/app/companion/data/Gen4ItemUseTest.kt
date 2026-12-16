package com.pokedaisy.app.companion.data

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** BAG USE on a Gen 4 party record: opened, healed and written back the way the game keeps it. */
class Gen4ItemUseTest {
    private fun w16(b: ByteArray, o: Int, v: Int) { b[o] = v.toByte(); b[o + 1] = (v shr 8).toByte() }
    private fun r16(b: ByteArray, o: Int) = (b[o].toInt() and 0xFF) or ((b[o + 1].toInt() and 0xFF) shl 8)
    private fun crypt(b: ByteArray, off: Int, len: Int, seed: Long) {
        var s = seed
        for (i in 0 until len step 2) {
            s = (s * 0x41C64E6DL + 0x6073L) and 0xFFFFFFFFL
            w16(b, off + i, r16(b, off + i) xor (s ushr 16).toInt())
        }
    }

    // Personality 0x12340000 keeps the blocks in order ABCD: species at 0, block B's moves at 0x20, its PP at 0x28.
    private val pid = 0x12340000L

    /** A party record: [hp]/[maxHp], [status], one move (33, PP [pp]); encrypted unless [plain]. */
    private fun record(hp: Int, maxHp: Int = 40, status: Int = 0, pp: Int = 35, egg: Boolean = false, plain: Boolean = false): ByteArray {
        val raw = ByteArray(0xEC)
        w16(raw, 0, (pid and 0xFFFF).toInt()); w16(raw, 2, (pid ushr 16).toInt())
        val blocks = ByteArray(0x80)
        w16(blocks, 0, 25)
        w16(blocks, 0x20, 33)
        blocks[0x28] = pp.toByte()
        if (egg) blocks[0x33] = 0x40
        var sum = 0
        for (i in 0 until 0x80 step 2) sum = (sum + r16(blocks, i)) and 0xFFFF
        w16(raw, 6, sum)
        System.arraycopy(blocks, 0, raw, 8, 0x80)
        raw[0x88] = status.toByte()
        raw[0x88 + 4] = 20
        w16(raw, 0x88 + 6, hp); w16(raw, 0x88 + 8, maxHp)
        if (!plain) { crypt(raw, 8, 0x80, sum.toLong()); crypt(raw, 0x88, 0x64, pid) }
        return raw
    }

    private val basePp: (Int) -> Int = { 35 }
    private fun heal(id: Int) = GEN4_HEALS.getValue(id)

    @Test fun decodeEncodeRoundTripsBothWays() {
        for (plain in listOf(false, true)) {
            val raw = record(10, status = 0x08, plain = plain)
            val rec = Gen4Record.decode(raw)!!
            assertEquals(25, rec.species); assertEquals(10, rec.hp); assertEquals(40, rec.maxHp); assertEquals(0x08, rec.status)
            assertArrayEquals(raw, rec.encode())
        }
        assertNull(Gen4Record.decode(ByteArray(0xEC)))
    }

    @Test fun potionHealsAndKeepsTheRecordEncrypted() {
        val raw = record(10)
        val rec = Gen4Record.decode(raw)!!
        assertTrue(gen4Helps(heal(17), rec, 0, basePp))
        gen4Apply(heal(17), rec, 0, basePp)
        val out = rec.encode()
        val again = Gen4Record.decode(out)!!
        assertEquals(30, again.hp)
        // Still encrypted: the stored HP bytes are not the plain 30.
        assertFalse(r16(out, 0x88 + 6) == 30 && r16(out, 0x88 + 8) == 40)
        gen4Apply(heal(17), again, 0, basePp)
        assertEquals(40, Gen4Record.decode(again.encode())!!.hp)
        assertFalse(gen4Helps(heal(17), Gen4Record.decode(record(40))!!, 0, basePp))
    }

    @Test fun curesReviveAndEggs() {
        val poisoned = Gen4Record.decode(record(40, status = 0x08))!!
        assertTrue(gen4Helps(heal(18), poisoned, 0, basePp))
        assertFalse(gen4Helps(heal(19), poisoned, 0, basePp))
        gen4Apply(heal(18), poisoned, 0, basePp)
        assertEquals(0, poisoned.status)

        val fainted = Gen4Record.decode(record(0))!!
        assertFalse(gen4Helps(heal(17), fainted, 0, basePp))
        assertTrue(gen4Helps(heal(28), fainted, 0, basePp))
        gen4Apply(heal(28), fainted, 0, basePp)
        assertEquals(20, fainted.hp)
        assertFalse(gen4Helps(heal(28), Gen4Record.decode(record(5))!!, 0, basePp))

        assertFalse(gen4Helps(heal(17), Gen4Record.decode(record(5, egg = true))!!, 0, basePp))
    }

    @Test fun etherFillsTheMoveUpToItsMax() {
        val ether = GEN4_HEALS.entries.first { it.value.pp > 0 && !it.value.allMoves }
        val low = Gen4Record.decode(record(40, pp = 2))!!
        assertTrue(gen4PicksMove(ether.key))
        assertTrue(gen4Helps(ether.value, low, 0, basePp))
        assertFalse(gen4Helps(ether.value, low, 1, basePp)) // no second move
        gen4Apply(ether.value, low, 0, basePp)
        assertEquals(minOf(35, 2 + ether.value.pp), Gen4Record.decode(low.encode())!!.pp(0))
        assertFalse(gen4Helps(ether.value, Gen4Record.decode(record(40, pp = 35))!!, 0, basePp))
    }
}

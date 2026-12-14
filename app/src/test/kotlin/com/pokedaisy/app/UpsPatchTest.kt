package com.pokedaisy.app

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

/** [UpsPatch]: XOR runs past the source's end, the base checked by size and CRC32, and a damaged patch. The bytes and
 * the result CRC are the desktop's `linux/test_rom_patch.c`, so both apps patch alike. */
class UpsPatchTest {
    private val source = ByteArray(64) { (it * 7 + 3).toByte() }

    /** Source 64 bytes, target 66: 0x11 0x22 XORed at 3, then 0x5A x4 at 62 (the last two source bytes and two new). */
    private val ups = intArrayOf(
        0x55, 0x50, 0x53, 0x31, 0xC0, 0xC2, 0x83, 0x11, 0x22, 0x00, 0xB8, 0x5A, 0x5A, 0x5A, 0x5A, 0x00,
        0xF0, 0xEC, 0xD9, 0xCB, 0xF9, 0x86, 0x8F, 0xB1, 0x4E, 0x0E, 0x8D, 0xF2,
    ).map { it.toByte() }.toByteArray()

    private fun reason(block: () -> Unit) = runCatching(block).exceptionOrNull().let { (it as BpsPatch.Error).reason }

    @Test fun applies() {
        val p = RomPatch.parse(ups) as UpsPatch
        assertEquals(RomPatch.Format.UPS, p.format)
        assertEquals(64L, p.sourceSize)
        assertEquals(66L, p.targetSize)
        assertEquals(BpsPatch.crc32(source, 64), p.sourceCrc)
        assertTrue(p.fits(64))
        val want = source.copyOf(66)
        want[3] = (want[3].toInt() xor 0x11).toByte()
        want[4] = (want[4].toInt() xor 0x22).toByte()
        for (i in 62 until 66) want[i] = (want[i].toInt() xor 0x5A).toByte()
        val out = p.apply(source)
        assertArrayEquals(want, out)
        assertEquals(0xB18F86F9L, BpsPatch.crc32(out, out.size))
    }

    @Test fun wrongBase() {
        val other = source.copyOf().also { it[0] = (it[0].toInt() xor 1).toByte() }
        assertEquals(BpsPatch.Reason.WRONG_SOURCE, reason { UpsPatch.parse(ups).apply(other) })
        assertEquals(BpsPatch.Reason.WRONG_SOURCE, reason { UpsPatch.parse(ups).apply(source.copyOf(63)) })
    }

    @Test fun damaged() {
        val flipped = ups.copyOf().also { it[8] = (it[8].toInt() xor 0xFF).toByte() }
        assertEquals(BpsPatch.Reason.DAMAGED, reason { UpsPatch.parse(flipped) })
        assertEquals(BpsPatch.Reason.DAMAGED, reason { UpsPatch.parse(ups.copyOf(ups.size - 1)) })
    }
}

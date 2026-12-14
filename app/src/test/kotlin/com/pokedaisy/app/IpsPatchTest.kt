package com.pokedaisy.app

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** [IpsPatch]: every record kind, growing and cutting, IPS32, a damaged patch and which games it fits. The bytes and
 * the result CRCs are the desktop's `linux/test_rom_patch.c`, so both apps patch alike. */
class IpsPatchTest {
    private val source = ByteArray(64) { (it * 7 + 3).toByte() }

    private fun bytes(vararg v: Any): ByteArray = v.flatMap { x ->
        when (x) {
            is String -> x.toByteArray(Charsets.ISO_8859_1).toList()
            is Int -> listOf(x.toByte())
            else -> error("bad")
        }
    }.toByteArray()

    /** "ABC" at 2, a run of five 'Z' at 10, "XY" at 70 (past the end: the result grows to 72), EOF. */
    private val ips = bytes("PATCH", 0, 0, 2, 0, 3, "ABC", 0, 0, 10, 0, 0, 0, 5, "Z", 0, 0, 70, 0, 2, "XY", "EOF")
    private val ipsCut = bytes("PATCH", 0, 0, 2, 0, 3, "ABC", 0, 0, 10, 0, 0, 0, 5, "Z", "EOF", 0, 0, 48)
    private val ips32 = bytes("IPS32", 1, 0, 0, 5, 0, 1, "Q", "EEOF")

    private fun want(): ByteArray {
        val w = source.copyOf(72)
        "ABC".toByteArray().copyInto(w, 2)
        w.fill('Z'.code.toByte(), 10, 15)
        "XY".toByteArray().copyInto(w, 70)
        return w
    }

    @Test fun recordsRunsAndGrowing() {
        val p = RomPatch.parse(ips) as IpsPatch
        assertEquals(RomPatch.Format.IPS, p.format)
        assertEquals(3, p.records)
        assertEquals(2L, p.lowest)
        assertEquals(72L, p.end)
        assertNull(p.sourceCrc)
        assertNull(p.targetCrc)
        assertEquals(72L, p.resultSize(64))
        val out = p.apply(source)
        assertArrayEquals(want(), out)
        assertEquals(0xDACA60F5L, BpsPatch.crc32(out, out.size))
    }

    @Test fun cutAfterTheEnd() {
        val p = IpsPatch.parse(ipsCut)
        assertEquals(48L, p.truncateTo)
        val out = p.apply(source)
        assertArrayEquals(want().copyOf(48), out)
        assertEquals(0x00EE424DL, BpsPatch.crc32(out, out.size))
    }

    @Test fun ips32() {
        val p = IpsPatch.parse(ips32)
        assertEquals(RomPatch.Format.IPS32, p.format)
        assertEquals(0x01000005L, p.lowest)
        assertTrue(p.fits((16L shl 20) or 0x10))
        assertFalse(p.fits(64))
        assertEquals(0x01000006L, p.resultSize(64))
    }

    @Test fun whichGamesItFits() {
        val p = IpsPatch.parse(ips)
        assertTrue(p.fits(64))
        assertTrue(p.fits(40))
        assertFalse(p.fits(2))
        assertFalse(p.fits(32))
        assertFalse(p.fits(0))
    }

    @Test fun damaged() {
        fun reason(b: ByteArray) = runCatching { IpsPatch.parse(b) }.exceptionOrNull().let { (it as BpsPatch.Error).reason }
        assertEquals(BpsPatch.Reason.DAMAGED, reason(ips.copyOf(ips.size - 6)))
        assertEquals(BpsPatch.Reason.DAMAGED, reason(ips.copyOf(ips.size - 3)))
        assertEquals(BpsPatch.Reason.DAMAGED, reason(bytes("PATCH", "EOF")))
        assertEquals(BpsPatch.Reason.NOT_BPS, runCatching { RomPatch.parse("HELLO".toByteArray()) }.exceptionOrNull().let { (it as BpsPatch.Error).reason })
        assertTrue(RomPatch.looksLikePatch(ips))
        assertTrue(RomPatch.looksLikePatch(ips32))
        assertFalse(RomPatch.looksLikePatch("HELLO".toByteArray()))
    }
}

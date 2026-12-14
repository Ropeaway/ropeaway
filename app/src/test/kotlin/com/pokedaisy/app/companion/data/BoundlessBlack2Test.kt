package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertSame
import org.junit.Test

/**
 * Boundless Black 2 ([Gen5Hack.Kind.BOUNDLESS]): its header and ARM9 checksum check, on a made-up cart read through a
 * lambda (no game's bytes: the ARM9 is filler whose last four bytes are chosen to give each build's CRC32), and the
 * config it reads with.
 */
class BoundlessBlack2Test {
    @After
    fun reset() {
        gen5Hack = false
        Gen5Hack.data = null
        NdsArt.names = null
        romGameCode = ""
    }

    private fun header(title: String = "POKEMON B2", code: String = "IMWE", rev: Int = 0,
                       arm9Off: Long = Gen5Hack.BOUNDLESS_ARM9_OFFSET, arm9Size: Long = Gen5Hack.BOUNDLESS_ARM9_SIZE) =
        ByteArray(0x40).also { h ->
            title.toByteArray(Charsets.US_ASCII).copyInto(h, 0)
            code.toByteArray(Charsets.US_ASCII).copyInto(h, 0x0C)
            h[0x1E] = rev.toByte()
            for (i in 0 until 4) { h[0x20 + i] = (arm9Off ushr (8 * i)).toByte(); h[0x2C + i] = (arm9Size ushr (8 * i)).toByte() }
        }

    /** An ARM9 of filler whose CRC32 is [crc]: its last four bytes worked back from it (CRC32 is linear). */
    private fun arm9With(crc: Long): ByteArray {
        val size = Gen5Hack.BOUNDLESS_ARM9_SIZE.toInt()
        val a = ByteArray(size) { (it * 31 + 7).toByte() }
        val table = LongArray(256) { i -> var c = i.toLong(); repeat(8) { c = if (c and 1L != 0L) (c ushr 1) xor 0xEDB88320L else c ushr 1 }; c }
        val s = java.util.zip.CRC32().apply { update(a, 0, size - 4) }.value xor 0xFFFFFFFFL
        var f = crc xor 0xFFFFFFFFL
        repeat(4) {
            val idx = (0 until 256).first { table[it] ushr 24 == f ushr 24 }
            f = (((f xor table[idx]) shl 8) or idx.toLong()) and 0xFFFFFFFFL
        }
        val x = f xor s
        for (i in 0 until 4) a[size - 4 + i] = (x ushr (8 * i)).toByte()
        return a
    }

    private fun reader(h: ByteArray, arm9: ByteArray?): (Long, Int) -> ByteArray? = { off, len ->
        when {
            off == 0L -> h.copyOf(len)
            off == Gen5Hack.BOUNDLESS_ARM9_OFFSET && arm9 != null && len <= arm9.size -> arm9.copyOf(len)
            else -> null
        }
    }

    @Test
    fun `the check - each build by its ARM9's checksum`() {
        val v10 = arm9With(Gen5Hack.BOUNDLESS_V1_0.arm9Crc)
        assertEquals(Gen5Hack.BOUNDLESS_V1_0.arm9Crc, java.util.zip.CRC32().apply { update(v10) }.value)
        assertSame(Gen5Hack.BOUNDLESS_V1_0, Gen5Hack.boundlessBuild(reader(header(), v10)))
        assertSame(Gen5Hack.BOUNDLESS_V1_0_8, Gen5Hack.boundlessBuild(reader(header(), arm9With(Gen5Hack.BOUNDLESS_V1_0_8.arm9Crc))))
        assertEquals(Gen5Hack.Kind.BOUNDLESS, Gen5Hack.kindOf(reader(header(), v10)))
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
    }

    @Test
    fun `its config - Black 2's layout to 1085 species, PARTY and BAG only, places from its cart`() {
        assertSame(GEN5_BLACK2_BOUNDLESS, gen5ConfigFor(GameKind.BLACK2, "IMWE"))
        assertSame(GEN5_BLACK2, gen5ConfigFor(GameKind.BLACK2, "IREO"))
        val c = GEN5_BLACK2_BOUNDLESS
        assertEquals(1085, c.maxSpecies)
        assertEquals(GEN5_BLACK2.partyOff to GEN5_BLACK2.bagOff, c.partyOff to c.bagOff)
        assertEquals(GEN5_BLACK2.gameSystemPtr, c.gameSystemPtr)
        assertNull(c.pokedexTables)
        assertNull(c.battle)
        assertNull(c.repelStepsOff)
        // Without its tables read no place is named (Black 2's names would be wrong); with them, the cart's line.
        assertNull(c.placeName(5))
        gen5Hack = true
        Gen5Hack.data = Gen5Hack.Data(Gen5Hack.Kind.BOUNDLESS, emptyMap(), emptyMap(), emptyMap(), emptyMap(), emptyList(), mapOf(5 to 2))
        NdsArt.names = NdsArt.Names(emptyList(), emptyList(), emptyList(), listOf("", "Aspertia City", "Floccesy Ranch"), 'E', gen5 = true, bw2 = true)
        assertEquals("Floccesy Ranch", c.placeName(5))
        assertNull(c.placeName(6))
        assertFalse(GEN5_BLACK2.cartZonePlaces)
    }
}

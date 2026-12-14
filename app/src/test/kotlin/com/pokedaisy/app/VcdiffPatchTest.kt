package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Assert.fail
import org.junit.Test
import java.io.File

/** [VcdiffPatch]: a patch built by hand from the default code table, with every instruction kind (ADD, RUN, COPY from
 * the base and from the result, overlapping), every address mode kind (SELF, HERE, NEAR, SAME), three windows (from the
 * base with a checksum, from the result, from nothing without one) and xdelta3's application header. The bytes and the
 * result CRC are the desktop's `linux/test_vcdiff.c`, so both apps patch alike. */
class VcdiffPatchTest {
    private val source = ByteArray(64) { (it * 7 + 3).toByte() }

    private fun hex(s: String) = ByteArray(s.length / 2) { s.substring(it * 2, it * 2 + 2).toInt(16).toByte() }

    private val patch = hex(
        "d6c3c40004126f75742e6e64732f2f626173652e6e64732f0520081a2d000607047b2f103c48454c4c4f5a061a0006284c7404" +
            "15120406140010170003030166fd08af454e4413140400000a06000203000021000502",
    )
    /** Secondary compression (LZMA) in the header. */
    private val compressed = hex("d6c3c4000102000a06000203000021000502")

    private fun crc(b: ByteArray) = BpsPatch.crc32(b, b.size)

    private fun reason(block: () -> Unit): BpsPatch.Reason? = try {
        block(); null
    } catch (e: BpsPatch.Error) {
        e.reason
    }

    @Test fun readsTheHeaderAndWindows() {
        assertEquals(0xCBD9ECF0L, crc(source))
        val p = RomPatch.parse(patch) as VcdiffPatch
        assertEquals(RomPatch.Format.XDELTA, p.format)
        assertEquals("base.nds", p.sourceName)
        assertEquals("out.nds", p.targetName)
        assertEquals(3, p.windows)
        assertEquals(74L, p.targetSize)
        assertEquals(40L, p.sourceReach)
        assertFalse(p.checksums) // the last window has none
        assertNull(p.sourceSize)
        assertNull(p.sourceCrc)
        assertTrue(p.fits(40) && p.fits(64))
        assertFalse(p.fits(39))
        assertTrue(RomPatch.looksLikePatch(patch))
    }

    @Test fun appliesEveryInstruction() {
        val out = VcdiffPatch.parse(patch).apply(source)
        assertEquals(74, out.size)
        assertEquals(0xBA13F807L, crc(out))
        assertEquals("HELLO", String(out, 0, 5, Charsets.ISO_8859_1))
        assertEquals("END", String(out, 65, 3, Charsets.ISO_8859_1))
    }

    @Test fun streamsAndCancels() {
        val p = VcdiffPatch.parse(patch)
        val out = java.io.ByteArrayOutputStream()
        var calls = 0
        val r = reason {
            p.stream(object : VcdiffPatch.Io {
                override fun readSource(at: Long, buf: ByteArray, len: Int): Boolean {
                    source.copyInto(buf, 0, at.toInt(), at.toInt() + len); return true
                }
                override fun readTarget(at: Long, buf: ByteArray, len: Int): Boolean {
                    out.toByteArray().copyInto(buf, 0, at.toInt(), at.toInt() + len); return true
                }
                override fun write(buf: ByteArray, len: Int) = out.write(buf, 0, len)
                override fun progress(done: Long, total: Long) = ++calls > 1 // stop after the first window
            })
        }
        assertEquals(BpsPatch.Reason.CANCELLED, r)
        assertEquals(45, out.size())
    }

    @Test fun checksumsCatchAnotherVersion() {
        val other = source.copyOf().also { it[20] = (it[20].toInt() xor 0x55).toByte() }
        assertEquals(BpsPatch.Reason.CHECK_FAILED, reason { VcdiffPatch.parse(patch).apply(other) })
        assertEquals(BpsPatch.Reason.WRONG_SOURCE, reason { VcdiffPatch.parse(patch).apply(source.copyOf(30)) })
        val bad = patch.copyOf().also { it[33] = (it[33].toInt() xor 1).toByte() } // the first window's Adler-32
        assertEquals(BpsPatch.Reason.CHECK_FAILED, reason { VcdiffPatch.parse(bad).apply(source) })
    }

    @Test fun cutOffAndCompressedAreRefused() {
        // A cut right between two windows can't be told from a shorter patch (VCDIFF has no end marker).
        for (n in 5 until patch.size) {
            try {
                assertTrue(VcdiffPatch.parse(patch.copyOf(n)).windows < 3)
            } catch (e: BpsPatch.Error) {
                // refused: good
            }
        }
        assertEquals(BpsPatch.Reason.COMPRESSED, reason { VcdiffPatch.parse(compressed) })
        try {
            RomPatch.parse(byteArrayOf(1, 2, 3, 4, 5)); fail()
        } catch (e: BpsPatch.Error) {
            assertEquals(BpsPatch.Reason.NOT_BPS, e.reason)
        }
    }

    @Test fun romPatcherStreamsFromTheFiles() {
        val dir = kotlin.io.path.createTempDirectory("vcdiff").toFile()
        try {
            val base = File(dir, "Daisy Base.nds").apply { writeBytes(source) }
            val p = VcdiffPatch.parse(patch)
            val first = RomPatcher.apply(p, base, dir, "Daisy Quest.nds")
            assertFalse(first.existed)
            assertEquals(0xBA13F807L, crc(first.file.readBytes()))
            assertTrue(base.readBytes().contentEquals(source)) // the base ROM is never touched
            assertTrue(RomPatcher.apply(p, base, dir, "Daisy Quest.nds").existed)
            // Cancelled: nothing is left behind.
            assertEquals(BpsPatch.Reason.CANCELLED, reason { RomPatcher.apply(p, base, dir, "Other.nds", cancelled = { true }) })
            assertFalse(File(dir, "Other.nds").exists())
            // Another version: the checksum stops it, nothing is left behind.
            val other = File(dir, "Other base.nds").apply { writeBytes(source.copyOf().also { it[20] = 0 }) }
            assertEquals(BpsPatch.Reason.CHECK_FAILED, reason { RomPatcher.apply(p, other, dir, "Third.nds") })
            assertTrue(dir.listFiles()!!.none { it.name.endsWith(".part") || it.name == "Third.nds" })
        } finally {
            dir.deleteRecursively()
        }
    }
}

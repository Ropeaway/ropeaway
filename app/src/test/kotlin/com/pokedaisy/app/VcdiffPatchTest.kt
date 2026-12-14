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
 * result CRC are the desktop's `linux/test_vcdiff.c`, so both apps patch alike. Then xdelta3's own patches of two
 * generated files (scripts/gen_vcdiff_fixtures.py), plain and packed by its LZMA and DJW secondary compressors, the
 * desktop test's too. */
class VcdiffPatchTest {
    private val source = ByteArray(64) { (it * 7 + 3).toByte() }

    private fun hex(s: String) = ByteArray(s.length / 2) { s.substring(it * 2, it * 2 + 2).toInt(16).toByte() }

    private val patch = hex(
        "d6c3c40004126f75742e6e64732f2f626173652e6e64732f0520081a2d000607047b2f103c48454c4c4f5a061a0006284c7404" +
            "15120406140010170003030166fd08af454e4413140400000a06000203000021000502",
    )
    /** A secondary compressor in the header (byte 5: 2 is LZMA), though no section is packed: RUN 5 zeros, ADD "!". */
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
        try {
            RomPatch.parse(byteArrayOf(1, 2, 3, 4, 5)); fail()
        } catch (e: BpsPatch.Error) {
            assertEquals(BpsPatch.Reason.NOT_BPS, e.reason)
        }
    }

    @Test fun secondaryCompressorNamed() {
        // Named, nothing packed: read as usual.
        val p = VcdiffPatch.parse(compressed)
        assertEquals(VcdiffUnpacker.LZMA, p.secondary)
        assertTrue(p.apply(source).contentEquals(byteArrayOf(0, 0, 0, 0, 0, '!'.code.toByte())))
        // FGK (16): refused.
        val fgk = compressed.copyOf().also { it[5] = 16 }
        assertEquals(BpsPatch.Reason.COMPRESSED, reason { VcdiffPatch.parse(fgk) })
        // A packed section with no compressor named: damaged.
        val unnamed = hex("d6c3c40000000a06010203000021000502")
        assertEquals(BpsPatch.Reason.DAMAGED, reason { VcdiffPatch.parse(unnamed) })
    }

    /** scripts/gen_vcdiff_fixtures.py's base and target, made the same way: a 32-bit LCG's bits 16 to 23. */
    private fun lcg(seed: Int, n: Int): ByteArray {
        var x = seed
        return ByteArray(n) {
            x = x * 1103515245 + 12345
            (x ushr 16).toByte()
        }
    }

    private fun letters(seed: Int, n: Int) = lcg(seed, n).map { "PATCHDSY"[it.toInt() and 7].code.toByte() }.toByteArray()
    private val fixBase = lcg(1, 40000)
    private val fixTarget = run {
        val edited = fixBase.copyOfRange(5000, 15000)
        for (i in edited.indices step 97) edited[i] = (edited[i].toInt() xor 0x5A).toByte()
        fixBase.copyOfRange(0, 5000) + letters(2, 600) + edited + ByteArray(3000) + fixBase.copyOfRange(20000, 40000) +
            letters(3, 1500) + fixBase.copyOfRange(100, 2000)
    }

    private fun fixture(name: String) = javaClass.classLoader!!.getResourceAsStream("vcdiff/$name")!!.readBytes()

    /** xdelta3's patches of the fixture files, plain and packed by each secondary compressor (DJW twice: djw9 codes a
     * section with more than one table): byte for byte the target. */
    @Test fun secondaryCompressionUnpacks() {
        for ((name, id) in listOf("none" to 0, "lzma" to VcdiffUnpacker.LZMA, "djw" to VcdiffUnpacker.DJW, "djw9" to VcdiffUnpacker.DJW)) {
            val bytes = fixture("$name.xdelta")
            val p = RomPatch.parse(bytes) as VcdiffPatch
            assertEquals(name, id, p.secondary)
            assertEquals(3, p.windows)
            assertTrue(p.checksums)
            assertEquals("base.bin", p.sourceName)
            assertEquals("target.bin", p.targetName)
            assertEquals(fixTarget.size.toLong(), p.targetSize)
            // Every kind of section packed somewhere (the LZMA streams run on through all three windows).
            if (id != 0) assertTrue(name, p.unpacked.all { it > 0 })
            assertTrue(name, p.apply(fixBase).contentEquals(fixTarget))

            // Another version of the game: the checksum stops it. Too short a base: refused.
            val other = fixBase.copyOf().also { it[7000] = (it[7000].toInt() xor 1).toByte() }
            assertEquals(BpsPatch.Reason.CHECK_FAILED, reason { p.apply(other) })
            assertEquals(BpsPatch.Reason.WRONG_SOURCE, reason { p.apply(fixBase.copyOf(1000)) })

            // Damaged: any byte of the last window changed is caught, by its checksum or by the unpacking.
            for (at in bytes.size - 300 until bytes.size step 7) {
                val bad = bytes.copyOf().also { it[at] = (it[at].toInt() xor 0x24).toByte() }
                val r = reason { VcdiffPatch.parse(bad).apply(fixBase) }
                assertTrue("$name at $at: $r", r != null)
            }
            // Cut off: refused, or (cut between two windows) fewer windows.
            for (cut in 5 until bytes.size step 3) {
                try {
                    assertTrue(VcdiffPatch.parse(bytes.copyOf(cut)).windows < 3)
                } catch (e: BpsPatch.Error) {
                    // refused: good
                }
            }
        }
    }

    @Test fun secondaryCompressionStreams() {
        // The LZMA patch streamed window by window, as RomPatcher does for a big DS game.
        val p = VcdiffPatch.parse(fixture("lzma.xdelta"))
        val out = java.io.ByteArrayOutputStream()
        var windows = 0
        p.stream(object : VcdiffPatch.Io {
            override fun readSource(at: Long, buf: ByteArray, len: Int): Boolean {
                if (at + len > fixBase.size) return false
                fixBase.copyInto(buf, 0, at.toInt(), at.toInt() + len); return true
            }
            override fun readTarget(at: Long, buf: ByteArray, len: Int): Boolean {
                out.toByteArray().copyInto(buf, 0, at.toInt(), at.toInt() + len); return true
            }
            override fun write(buf: ByteArray, len: Int) = out.write(buf, 0, len)
            override fun progress(done: Long, total: Long) = true.also { windows++ }
        })
        assertEquals(3, windows)
        assertTrue(out.toByteArray().contentEquals(fixTarget))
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

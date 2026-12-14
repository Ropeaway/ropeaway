package com.pokedaisy.app.native3ds

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** PLAYER: NATIVE 3DS on Android: X found by its cart header, only a phone's build of it taken, and the save's
 * hand-over as the desktop's (linux/native3ds.c): every overwrite backed up, nothing written when both sides changed,
 * a blank or short save never brought back. */
class Native3dsTest {
    @get:Rule val tmp = TemporaryFolder()

    /** A cart dump's first 0x200 bytes: NCSD at 0x100, the title id (little-endian) at 0x108. */
    private fun cart(id: Long, ext: String = "3ds", magic: String = "NCSD"): File =
        File(tmp.root, "Game-${java.lang.Long.toHexString(id)}-$magic.$ext").apply {
            val h = ByteArray(0x200)
            magic.toByteArray().copyInto(h, 0x100)
            for (i in 0 until 8) h[0x108 + i] = (id ushr (8 * i)).toByte()
            writeBytes(h)
        }

    private fun save(seed: Int, size: Int = 0x65600) = ByteArray(size) { (it * 31 + seed).toByte() }

    private fun handOff(ours: ByteArray?, theirs: ByteArray?): Native3ds.HandOff {
        val root = tmp.newFolder()
        val o = File(root, "saves/Pokemon - X.sav").apply { parentFile!!.mkdirs() }
        val t = Native3ds.zakuroSave(Native3ds.dataDir(root), Native3ds.TITLE_X)
        ours?.let { o.writeBytes(it) }
        theirs?.let { t.parentFile!!.mkdirs(); t.writeBytes(it) }
        return Native3ds.HandOff(o, t, Native3ds.backupsDir(root), "Pokemon - X")
    }

    private fun backups(h: Native3ds.HandOff) = h.backups.listFiles().orEmpty().map { it.name }.sorted()

    @Test
    fun findsXByItsCartHeader() {
        assertEquals(Native3ds.TITLE_X, Native3ds.titleId(cart(Native3ds.TITLE_X)))
        assertTrue(Native3ds.plays(cart(Native3ds.TITLE_X)))
        assertTrue(Native3ds.plays(cart(Native3ds.TITLE_X, "cci")))
        // Y is a 3DS cart NATIVE 3DS doesn't play inside the app yet
        assertEquals(0x0004000000055E00L, Native3ds.titleId(cart(0x0004000000055E00L)))
        assertFalse(Native3ds.plays(cart(0x0004000000055E00L)))
        assertNull(Native3ds.titleId(cart(Native3ds.TITLE_X, magic = "NCCH")))
        assertNull(Native3ds.titleId(cart(Native3ds.TITLE_X, "gba")))
        assertEquals("0004000000055D00", Native3ds.hex(Native3ds.TITLE_X))
    }

    @Test
    fun keepsZakurosFilesWhereTheDesktopDoes() {
        val root = File("/data/files")
        assertEquals(File(root, "native3ds/recompiled/0004000000055D00.so"), Native3ds.libraryFile(root, Native3ds.TITLE_X))
        assertEquals(File(root, "native3ds/zakuro/user/savedata/0004000000055D00/main"),
            Native3ds.zakuroSave(Native3ds.dataDir(root), Native3ds.TITLE_X))
    }

    private fun elf(machine: Int, type: Int = 3, cls: Int = 2): File = File(tmp.newFolder(), "built.so").apply {
        val h = ByteArray(64)
        byteArrayOf(0x7F, 'E'.code.toByte(), 'L'.code.toByte(), 'F'.code.toByte()).copyInto(h)
        h[4] = cls.toByte(); h[5] = 1
        h[16] = type.toByte(); h[18] = (machine and 0xFF).toByte(); h[19] = (machine ushr 8).toByte()
        writeBytes(h)
    }

    @Test
    fun takesOnlyAPhonesBuild() {
        assertTrue(Native3ds.isBuiltGame(elf(183)))           // AArch64 shared object
        assertFalse(Native3ds.isBuiltGame(elf(62)))           // a Linux PC's (x86-64)
        assertFalse(Native3ds.isBuiltGame(elf(183, type = 2))) // a program, not a library
        assertFalse(Native3ds.isBuiltGame(elf(40, cls = 1)))  // 32-bit ARM
        val dll = File(tmp.newFolder(), "0004000000055D00.dll").apply { writeBytes("MZ".toByteArray() + ByteArray(100)) }
        assertFalse(Native3ds.isBuiltGame(dll))
        assertFalse(Native3ds.isBuiltGame(File(tmp.root, "missing.so")))
    }

    @Test
    fun oursGoesOverBackedUpAndComesBack() {
        val h = handOff(save(1), save(2))
        assertEquals(Native3ds.In.COPIED, Native3ds.handIn(h))
        assertArrayEquals(save(1), h.theirs.readBytes())
        assertEquals(2, backups(h).size)
        assertTrue(backups(h).any { it.startsWith("Pokemon - X-ropeaway-") })
        assertTrue(backups(h).any { it.startsWith("Pokemon - X-native-") })
        h.theirs.writeBytes(save(3))
        assertEquals(Native3ds.Out.COPIED, Native3ds.handBack(h))
        assertArrayEquals(save(3), h.ours.readBytes())
        assertTrue(backups(h).all { it.endsWith(".sav") })
    }

    @Test
    fun theSameSaveIsntCopied() {
        val h = handOff(save(1), save(1))
        assertEquals(Native3ds.In.SAME, Native3ds.handIn(h))
        assertTrue(backups(h).isEmpty())
        assertEquals(Native3ds.Out.NONE, Native3ds.handBack(h))
    }

    @Test
    fun aNewGameComesBackAsOurSave() {
        val h = handOff(null, null)
        assertEquals(Native3ds.In.NONE, Native3ds.handIn(h))
        assertFalse(h.ours.exists())
        h.theirs.parentFile!!.mkdirs()
        h.theirs.writeBytes(save(5))
        assertEquals(Native3ds.Out.COPIED, Native3ds.handBack(h))
        assertArrayEquals(save(5), h.ours.readBytes())
    }

    @Test
    fun anUnplayedGameWritesNothing() {
        val h = handOff(save(1), null)
        assertEquals(Native3ds.In.COPIED, Native3ds.handIn(h))
        assertEquals(Native3ds.Out.NONE, Native3ds.handBack(h))
        assertArrayEquals(save(1), h.ours.readBytes())
    }

    @Test
    fun bothChangedWritesNeither() {
        val h = handOff(save(1), save(2))
        Native3ds.handIn(h)
        h.ours.writeBytes(save(7))   // the app's save changed meanwhile (another player, a restore)
        h.theirs.writeBytes(save(8))
        assertEquals(Native3ds.Out.BOTH_CHANGED, Native3ds.handBack(h))
        assertArrayEquals(save(7), h.ours.readBytes())
        assertTrue(backups(h).count { "-native-" in it } >= 1)
    }

    @Test
    fun aBlankOrShortSaveNeverComesBack() {
        val blank = handOff(save(1), save(2))
        Native3ds.handIn(blank)
        blank.theirs.writeBytes(ByteArray(0x65600) { 0xFF.toByte() })
        assertEquals(Native3ds.Out.TOO_SMALL, Native3ds.handBack(blank))
        assertArrayEquals(save(1), blank.ours.readBytes())

        val short = handOff(save(1), save(2))
        Native3ds.handIn(short)
        short.theirs.writeBytes(save(9, size = 0x1000))
        assertEquals(Native3ds.Out.TOO_SMALL, Native3ds.handBack(short))
        assertArrayEquals(save(1), short.ours.readBytes())
    }
}

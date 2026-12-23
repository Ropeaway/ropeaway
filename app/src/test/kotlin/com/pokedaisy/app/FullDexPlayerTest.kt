package com.pokedaisy.app

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** PLAYER: FULLDEX's save hand-off never loses a save: every overwrite is backed up, nothing is written when both
 * sides changed, and an empty file never comes back. */
class FullDexPlayerTest {
    @get:Rule val tmp = TemporaryFolder()

    private fun rom(code: String, ext: String = "nds"): File =
        File(tmp.root, "game-$code.$ext").apply { writeBytes(ByteArray(0x200).also { code.toByteArray().copyInto(it, 0x0C) }) }

    private fun handOff(ours: ByteArray?, theirs: ByteArray?, theirsOlder: Boolean = true): FullDexPlayer.HandOff {
        val o = File(tmp.newFolder(), "Game.sav")
        val t = File(tmp.newFolder("fulldex-saves"), "heartgold.sav")
        ours?.let { o.writeBytes(it) }
        theirs?.let { t.writeBytes(it) }
        if (theirs != null) t.setLastModified(o.lastModified() + if (theirsOlder) -60_000 else 60_000)
        return FullDexPlayer.HandOff(o, t, tmp.newFolder("backups"))
    }

    private fun backups(h: FullDexPlayer.HandOff) = h.backups.listFiles()!!.map { it.name }.sorted()

    @Test
    fun knowsItsGamesByHeaderCode() {
        assertTrue(FullDexPlayer.plays(rom("IPKE")))
        assertEquals("heartgold.sav", FullDexPlayer.saveName(rom("IPKE")))
        assertEquals("black2-es.sav", FullDexPlayer.saveName(rom("IRES")))
        assertFalse(FullDexPlayer.plays(rom("ABCD")))
        assertFalse(FullDexPlayer.plays(rom("IPKE", "gba")))
        assertNull(FullDexPlayer.saveName(rom("ZZZZ")))
    }

    @Test
    fun oursGoesOverBackedUpAndComesBack() {
        val h = handOff(byteArrayOf(1, 2, 3), byteArrayOf(9))
        assertEquals(FullDexPlayer.In.COPIED, FullDexPlayer.handIn(h))
        assertArrayEquals(byteArrayOf(1, 2, 3), h.theirs!!.readBytes())
        assertEquals(2, backups(h).size)
        h.theirs!!.writeBytes(byteArrayOf(4, 5, 6, 7))
        assertEquals(FullDexPlayer.Out.COPIED, FullDexPlayer.handBack(h))
        assertArrayEquals(byteArrayOf(4, 5, 6, 7), h.ours.readBytes())
        assertTrue(backups(h).any { it.startsWith("Game-ropeaway-") })
    }

    @Test
    fun aNewerFullDexSaveIsKept() {
        val h = handOff(byteArrayOf(1), byteArrayOf(2), theirsOlder = false)
        assertEquals(FullDexPlayer.In.THEIRS_NEWER, FullDexPlayer.handIn(h))
        assertArrayEquals(byteArrayOf(2), h.theirs!!.readBytes())
        assertArrayEquals(byteArrayOf(1), h.ours.readBytes())
    }

    @Test
    fun sameSaveMeansNothingWritten() {
        val h = handOff(byteArrayOf(5), byteArrayOf(5))
        assertEquals(FullDexPlayer.In.SAME, FullDexPlayer.handIn(h))
        assertEquals(FullDexPlayer.Out.NONE, FullDexPlayer.handBack(h))
        assertTrue(backups(h).isEmpty())
    }

    @Test
    fun bothChangedWritesNothing() {
        val h = handOff(byteArrayOf(1), null)
        assertEquals(FullDexPlayer.In.COPIED, FullDexPlayer.handIn(h))
        h.ours.writeBytes(byteArrayOf(7))
        h.theirs!!.writeBytes(byteArrayOf(8))
        assertEquals(FullDexPlayer.Out.BOTH_CHANGED, FullDexPlayer.handBack(h))
        assertArrayEquals(byteArrayOf(7), h.ours.readBytes())
        assertTrue(backups(h).any { it.startsWith("Game-fulldex-") })
    }

    @Test
    fun anEmptyFileNeverComesBack() {
        val h = handOff(byteArrayOf(1), byteArrayOf(1))
        FullDexPlayer.handIn(h)
        h.theirs!!.writeBytes(ByteArray(0))
        assertEquals(FullDexPlayer.Out.TOO_SMALL, FullDexPlayer.handBack(h))
        assertArrayEquals(byteArrayOf(1), h.ours.readBytes())
    }

    @Test
    fun noSavesFolderMeansNoHandOff() {
        val o = File(tmp.newFolder(), "Game.sav").apply { writeBytes(byteArrayOf(1)) }
        val h = FullDexPlayer.HandOff(o, null, tmp.newFolder("b"))
        assertEquals(FullDexPlayer.In.NONE, FullDexPlayer.handIn(h))
        assertEquals(FullDexPlayer.Out.NONE, FullDexPlayer.handBack(h))
    }

    @Test
    fun onlyFullDexsOwn3dsGamesAreListed() {
        assertTrue(FullDexPlayer.lists(com.pokedaisy.app.n3ds.N3dsCart.POKEMON_X_USA))
        assertTrue(FullDexPlayer.lists(com.pokedaisy.app.n3ds.N3dsCart.POKEMON_UM_USA))
        assertTrue(!FullDexPlayer.lists(com.pokedaisy.app.n3ds.N3dsCart.POKEMON_SUN_USA))
        assertTrue(!FullDexPlayer.lists(com.pokedaisy.app.n3ds.N3dsCart.POKEMON_X_LEGACY))
        assertTrue(!FullDexPlayer.lists(File(tmp.root, "Game.gba").apply { writeBytes(ByteArray(0x400)) }))
    }

    @Test
    fun keepsTheNewestTenBackups() {
        val f = File(tmp.root, "s.sav")
        val dir = tmp.newFolder("keep")
        for (i in 0 until 14) {
            f.writeBytes(byteArrayOf(i.toByte()))
            assertTrue(FullDexPlayer.backup(f, dir, "t", now = 1_700_000_000_000L + i * 1000L))
        }
        assertEquals(10, dir.listFiles()!!.size)
    }
}

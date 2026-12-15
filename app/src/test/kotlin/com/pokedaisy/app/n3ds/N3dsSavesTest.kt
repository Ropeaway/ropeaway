package com.pokedaisy.app.n3ds

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** A 3DS game's save goes to Azahar and back without ever being lost: the save beside the game is only overwritten by
 * a real save of the game, only when nothing else changed it meanwhile, and Azahar's copy is backed up before it's
 * cleared. */
class N3dsSavesTest {
    @get:Rule val tmp = TemporaryFolder()

    private val x = N3dsCart.POKEMON_X_USA
    private val size = N3dsCart.mainSize(x)

    private fun save(fill: Int): ByteArray = ByteArray(size) { (it * 7 + fill).toByte() }

    private fun setup(beside: ByteArray?): Triple<File, File, File> {
        val root = tmp.newFolder("n3ds")
        val games = tmp.newFolder("games")
        val rom = File(games, "Pokemon X.3ds").apply { writeBytes(ByteArray(0x200)) }
        val sav = File(games, "Pokemon X.sav")
        beside?.let { sav.writeBytes(it) }
        return Triple(root, rom, sav)
    }

    private fun ready(r: N3dsSaves.In): N3dsSaves.HandOff {
        assertTrue("expected Ready, got $r", r is N3dsSaves.In.Ready)
        val h = (r as N3dsSaves.In.Ready).handOff
        assertNotNull(h)
        return h!!
    }

    @Test fun handsTheSaveInWithItsFormat() {
        val (root, rom, sav) = setup(save(1))
        val h = ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        assertArrayEquals(save(1), N3dsSaves.mainFile(root, x).readBytes())
        assertEquals(16L, N3dsSaves.metadata(root, x).length())
        assertEquals(h, N3dsSaves.current(root, x))
    }

    @Test fun aNewGameStartsWithNoSave() {
        val (root, rom, sav) = setup(null)
        val h = ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        assertNull(h.handed)
        // No archive at all: Azahar tells the game it isn't formatted, and the game makes a new save. An empty folder
        // would read as a formatted save with no file in it, which the game calls corrupted.
        assertFalse(N3dsSaves.saveFolder(root, x).exists())
        assertFalse(N3dsSaves.metadata(root, x).exists())
        // The game saves for the first time: it comes back beside the game.
        N3dsSaves.mainFile(root, x).apply { parentFile!!.mkdirs(); writeBytes(save(2)) }
        assertEquals(N3dsSaves.Out.COPIED, N3dsSaves.takeBack(root, h, final = true, stamp = "s2"))
        assertArrayEquals(save(2), sav.readBytes())
        assertNull(N3dsSaves.current(root, x))
    }

    @Test fun aNewGameAfterAnUnsavedOneStartsUnformattedAgain() {
        // An earlier boot left the format file and an empty folder (the game formatted, then quit before saving).
        val (root, rom, sav) = setup(null)
        N3dsSaves.saveFolder(root, x).mkdirs()
        N3dsSaves.metadata(root, x).writeBytes(ByteArray(16))
        ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        assertFalse(N3dsSaves.saveFolder(root, x).exists())
        assertFalse(N3dsSaves.metadata(root, x).exists())
    }

    @Test fun aBlankCopyLeftInAzaharIsBackedUpThenCleared() {
        val (root, rom, sav) = setup(null)
        N3dsSaves.mainFile(root, x).apply { parentFile!!.mkdirs(); writeBytes(ByteArray(size)) }
        N3dsSaves.metadata(root, x).writeBytes(ByteArray(16))
        ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        assertEquals(size.toLong(), File(N3dsSaves.backups(root, x).first(), "main").length())
        assertFalse(N3dsSaves.saveFolder(root, x).exists())
    }

    @Test fun refusesAFileOfTheWrongSize() {
        val (root, rom, sav) = setup(ByteArray(0x20000) { 1 })
        assertEquals(N3dsSaves.In.Refused(N3dsSaves.Reason.NOT_THIS_GAME), N3dsSaves.handIn(root, x, sav, rom, "s1"))
        assertEquals(0x20000L, sav.length())
    }

    @Test fun takesTheGamesSaveBack() {
        val (root, rom, sav) = setup(save(1))
        val h = ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        N3dsSaves.mainFile(root, x).writeBytes(save(3))
        assertEquals(N3dsSaves.Out.COPIED, N3dsSaves.takeBack(root, h, final = false, stamp = "s2"))
        assertArrayEquals(save(3), sav.readBytes())
        // Still running: the note now holds what's beside the game, so a second take-back has nothing to do.
        val now = N3dsSaves.current(root, x)!!
        assertEquals(N3dsSaves.Out.NONE, N3dsSaves.takeBack(root, now, final = true, stamp = "s3"))
        assertNull(N3dsSaves.current(root, x))
    }

    @Test fun unchangedLeavesTheSaveAlone() {
        val (root, rom, sav) = setup(save(1))
        val h = ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        val before = sav.lastModified()
        assertEquals(N3dsSaves.Out.NONE, N3dsSaves.takeBack(root, h, final = true, stamp = "s2"))
        assertArrayEquals(save(1), sav.readBytes())
        assertEquals(before, sav.lastModified())
    }

    @Test fun keepsASaveThatChangedBesideTheGame() {
        val (root, rom, sav) = setup(save(1))
        val h = ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        sav.writeBytes(save(5))
        N3dsSaves.mainFile(root, x).writeBytes(save(3))
        assertEquals(N3dsSaves.Out.BOTH_CHANGED, N3dsSaves.takeBack(root, h, final = true, stamp = "s2"))
        assertArrayEquals(save(5), sav.readBytes())
        // The game's own is in the 3DS backups.
        val kept = N3dsSaves.backups(root, x).first()
        assertArrayEquals(save(3), File(kept, "main").readBytes())
    }

    @Test fun neverCopiesBackABlankOrWrongSizedFile() {
        for (bad in listOf(ByteArray(size), ByteArray(size) { -1 }, ByteArray(0x100) { 3 })) {
            val (root, rom, sav) = setup(save(1))
            val h = ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
            N3dsSaves.mainFile(root, x).writeBytes(bad)
            assertEquals(N3dsSaves.Out.NOT_A_SAVE, N3dsSaves.takeBack(root, h, final = true, stamp = "s2"))
            assertArrayEquals(save(1), sav.readBytes())
            tmp.root.listFiles()!!.forEach { it.deleteRecursively() }
        }
    }

    @Test fun aGameLeftRunningIsTakenBackAtTheNextStart() {
        val (root, rom, sav) = setup(save(1))
        ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        // The app was closed under the game after it saved.
        N3dsSaves.mainFile(root, x).writeBytes(save(4))
        val again = N3dsSaves.handIn(root, x, sav, rom, "s2")
        assertEquals(N3dsSaves.Out.COPIED, (again as N3dsSaves.In.Ready).earlier)
        assertArrayEquals(save(4), sav.readBytes())
        assertArrayEquals(save(4), N3dsSaves.mainFile(root, x).readBytes())
    }

    @Test fun azaharsCopyIsBackedUpBeforeItIsCleared() {
        val (root, rom, sav) = setup(save(1))
        N3dsSaves.mainFile(root, x).apply { parentFile!!.mkdirs(); writeBytes(save(9)) }
        ready(N3dsSaves.handIn(root, x, sav, rom, "s1"))
        assertArrayEquals(save(9), File(N3dsSaves.backups(root, x).first(), "main").readBytes())
        assertArrayEquals(save(1), N3dsSaves.mainFile(root, x).readBytes())
    }

    @Test fun mysteryDungeonKeepsItsSaveInAzaharsFolder() {
        val (root, rom, sav) = setup(null)
        val pmd = N3dsCart.PMD_GATES_USA
        val r = N3dsSaves.handIn(root, pmd, sav, rom, "s1")
        assertEquals(N3dsSaves.In.Ready(null, null), r)
        // Files there without the format file: refused rather than started on a broken archive.
        N3dsSaves.saveFolder(root, pmd).apply { mkdirs() }.resolve("game.bin").writeBytes(ByteArray(64) { 1 })
        assertEquals(N3dsSaves.In.Refused(N3dsSaves.Reason.NO_FORMAT), N3dsSaves.handIn(root, pmd, sav, rom, "s2"))
        assertFalse(sav.exists())
    }
}

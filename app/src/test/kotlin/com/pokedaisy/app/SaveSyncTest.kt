package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/**
 * SYNC FOLDER ([SaveSync]): the cases the desktop's linux/test_save_sync.c pins, the same way: the folder's copy newer,
 * older, the same, a conflict, no copy, no save here, a copy that can't be read or doesn't match its note, a blank chip;
 * USE SYNCED SAVE / KEEP THIS ONE / LATER; and what a close sends, between two "devices" (two data folders) and one
 * shared folder. Synthetic saves only.
 */
class SaveSyncTest {

    @get:Rule
    val tmp = TemporaryFolder()

    private val game = "Pokemon Emerald"
    private val now = 1_765_700_000L   // seconds
    private lateinit var shared: File
    private lateinit var saveA: File
    private lateinit var saveB: File
    private lateinit var recordsA: File
    private lateinit var recordsB: File

    @Before
    fun folders() {
        SaveBackups.settings = SaveBackups.Settings()
        shared = tmp.newFolder("shared")
        val a = tmp.newFolder("deviceA")
        val b = tmp.newFolder("deviceB")
        saveA = File(a, "$game.sav")
        saveB = File(b, "$game.sav")
        recordsA = File(a, "save-sync")
        recordsB = File(b, "save-sync")
    }

    /** A 128 KB save of [fill] (byte 0 is fill xor 0x5A, so it's never a blank chip), written at [time] seconds. */
    private fun write(f: File, fill: Int, time: Long) {
        f.writeBytes(ByteArray(128 * 1024) { fill.toByte() }.also { it[0] = (fill xor 0x5A).toByte() })
        f.setLastModified(time * 1000)
    }

    private fun fill(f: File): Int = if (f.isFile) f.readBytes()[2].toInt() and 0xFF else -1
    private val sav get() = SaveSync.savFile(shared, game)
    private val json get() = SaveSync.jsonFile(shared, game)

    private fun checkA() = SaveSync.check(shared, recordsA, game, saveA)
    private fun checkB() = SaveSync.check(shared, recordsB, game, saveB)
    private fun pushA(at: Long = now) = SaveSync.push(shared, recordsA, game, saveA, "A", "t", at * 1000)
    private fun pushB(at: Long = now) = SaveSync.push(shared, recordsB, game, saveB, "B", "t", at * 1000)

    @Test
    fun decides() {
        val l = "1".repeat(40)
        val r = "2".repeat(40)
        val b = "3".repeat(40)
        val remote = SaveSync.Meta(r, time = 200)
        assertEquals(SaveSync.State.NO_COPY, SaveSync.decide(l, 100, null, false, ""))
        assertEquals(SaveSync.State.NO_COPY, SaveSync.decide("", 0, null, false, ""))
        assertEquals(SaveSync.State.UNREADABLE, SaveSync.decide(l, 100, remote, false, ""))
        assertEquals(SaveSync.State.THEIRS_NEWER, SaveSync.decide("", 0, remote, true, ""))
        assertEquals(SaveSync.State.SAME, SaveSync.decide(r, 100, remote, true, ""))
        assertEquals(SaveSync.State.SAME, SaveSync.decide(r, 900, remote, true, b))
        // Before a first sync the times decide: newer asks, older (and a tie) keeps this one.
        assertEquals(SaveSync.State.THEIRS_NEWER, SaveSync.decide(l, 100, remote, true, ""))
        assertEquals(SaveSync.State.MINE_NEWER, SaveSync.decide(l, 300, remote, true, ""))
        assertEquals(SaveSync.State.MINE_NEWER, SaveSync.decide(l, 200, remote, true, ""))
        // After one the record decides, whatever the clocks say.
        assertEquals(SaveSync.State.THEIRS_NEWER, SaveSync.decide(l, 900, remote, true, l))
        assertEquals(SaveSync.State.MINE_NEWER, SaveSync.decide(l, 100, remote, true, r))
        assertEquals(SaveSync.State.CONFLICT, SaveSync.decide(l, 100, remote, true, b))
        assertEquals(SaveSync.State.CONFLICT, SaveSync.decide(l, 900, remote, true, b))
    }

    @Test
    fun notesReadAsTheDesktopWritesThem() {
        val m = SaveSync.Meta("0123456789abcdef0123456789abcdef01234567", 1_765_700_000, "Ayn \"Thor\"\\", "Ropeaway 0.4.39", 131088)
        val back = SaveSync.parse(SaveSync.format(m))!!
        assertEquals(m.copy(device = "Ayn Thor"), back)
        // The desktop's note, as save_sync.c's ss_meta_format writes it.
        val desktop = "{\n  \"sha1\": \"6d4d9a913a5fd77885b7b38974eb595723e3cba7\",\n  \"time\": 1765690000,\n" +
            "  \"device\": \"PC\",\n  \"app\": \"Ropeaway dev\",\n  \"size\": 131088\n}\n"
        assertEquals(SaveSync.Meta("6d4d9a913a5fd77885b7b38974eb595723e3cba7", 1765690000, "PC", "Ropeaway dev", 131088), SaveSync.parse(desktop))
        assertEquals(desktop.replace("PC", "A"), SaveSync.format(SaveSync.Meta("6d4d9a913a5fd77885b7b38974eb595723e3cba7", 1765690000, "A", "Ropeaway dev", 131088)))
        assertEquals("0123456789abcdef0123456789abcdef01234567",
            SaveSync.parse("{\"time\":5,\"sha1\" : \"0123456789ABCDEF0123456789ABCDEF01234567\"}")!!.sha1)
        assertNull(SaveSync.parse("{\"time\": 5}"))
        assertNull(SaveSync.parse("{\"sha1\": \"0123\"}"))
        assertNull(SaveSync.parse("{\"sha1\": \"0123456789abcdef0123456789abcdef0123456z\"}"))
        assertNull(SaveSync.parse("garbage"))
    }

    @Test
    fun missingThenANewDevice() {
        write(saveA, 0x11, now - 600)
        assertEquals(SaveSync.State.NO_COPY, checkA().state)
        assertEquals(SaveSync.Push.PUSHED, pushA())
        assertEquals(0x11, fill(sav))
        assertTrue(json.isFile)
        assertEquals(SaveSync.State.SAME, checkA().state)
        assertEquals(SaveSync.Push.SAME, pushA())
        // B has no save: offered, and taken.
        val c = checkB()
        assertEquals(SaveSync.State.THEIRS_NEWER, c.state)
        assertFalse(c.local)
        assertEquals("A", c.remote!!.device)
        assertEquals(now - 600, c.remote!!.time)
        assertNull(SaveSync.useSynced(c, shared, recordsB, game, saveB, now * 1000))
        assertEquals(0x11, fill(saveB))
        assertEquals(SaveSync.State.SAME, checkB().state)
        assertEquals(SaveSync.Push.NONE, SaveSync.push(shared, recordsB, "none", File(saveB.parentFile, "none.sav"), "B", "t"))
    }

    @Test
    fun newer() {
        write(saveA, 0x11, now - 3600)
        assertEquals(SaveSync.Push.PUSHED, pushA(now - 3500))
        assertNull(SaveSync.useSynced(checkB(), shared, recordsB, game, saveB, (now - 3400) * 1000))
        write(saveB, 0x22, now - 1000)   // B plays on
        assertEquals(SaveSync.Push.PUSHED, pushB(now - 900))
        // A: asked. LATER changes nothing, and A's close doesn't send its old save over B's.
        var c = checkA()
        assertEquals(SaveSync.State.THEIRS_NEWER, c.state)
        assertEquals("B", c.remote!!.device)
        assertEquals(SaveSync.Push.HELD, pushA(now - 800))
        assertEquals(0x22, fill(sav))
        assertEquals(0x11, fill(saveA))
        // Asked again: USE SYNCED SAVE. A's own is backed up first.
        c = checkA()
        assertEquals(SaveSync.State.THEIRS_NEWER, c.state)
        val before = SaveBackups.list(saveA).size
        assertNull(SaveSync.useSynced(c, shared, recordsA, game, saveA, now * 1000))
        assertEquals(0x22, fill(saveA))
        assertEquals(before + 1, SaveBackups.list(saveA).size)
        assertEquals(0x11, fill(SaveBackups.list(saveA).first()))
        assertEquals(SaveSync.State.SAME, checkA().state)
    }

    @Test
    fun older() {
        write(saveB, 0x33, now - 7200)
        assertEquals(SaveSync.Push.PUSHED, pushB(now - 7000))
        // A never synced; its save is newer than the folder's: nothing asked, the close sends it (B's kept in A's backups).
        write(saveA, 0x44, now - 60)
        assertEquals(SaveSync.State.MINE_NEWER, checkA().state)
        assertEquals(SaveSync.Push.PUSHED, pushA())
        assertEquals(0x44, fill(sav))
        assertEquals(listOf(0x33), SaveBackups.list(saveA).map(::fill))
        // After a sync the record decides: A plays on (its clock behind B's, even): MINE NEWER.
        write(saveA, 0x45, now - 99_999)
        assertEquals(SaveSync.State.MINE_NEWER, checkA().state)
        assertEquals(SaveSync.Push.PUSHED, pushA(now + 10))
        assertEquals(0x45, fill(sav))
    }

    @Test
    fun conflict() {
        write(saveA, 0x10, now - 9000)
        assertEquals(SaveSync.Push.PUSHED, pushA(now - 9000))
        assertNull(SaveSync.useSynced(checkB(), shared, recordsB, game, saveB, (now - 8900) * 1000))
        write(saveB, 0x20, now - 5000)
        assertEquals(SaveSync.Push.PUSHED, pushB(now - 5000))
        write(saveA, 0x30, now - 100)   // A played too, offline
        var c = checkA()
        assertEquals(SaveSync.State.CONFLICT, c.state)
        assertEquals(now - 100, c.localTime)
        assertEquals(now - 5000, c.remote!!.time)
        // An older folder copy in a conflict still asks: the clocks don't decide it.
        write(saveA, 0x31, now + 50_000)
        c = checkA()
        assertEquals(SaveSync.State.CONFLICT, c.state)
        // LATER: the close leaves the folder alone.
        assertEquals(SaveSync.Push.HELD, pushA())
        assertEquals(0x20, fill(sav))
        // KEEP THIS ONE: the close sends A's, B's copy kept in A's backups.
        assertTrue(SaveSync.keepMine(c, recordsA, game))
        assertEquals(SaveSync.State.MINE_NEWER, checkA().state)
        assertEquals(SaveSync.Push.PUSHED, pushA(now + 60))
        assertEquals(0x31, fill(sav))
        assertEquals(0x20, fill(SaveBackups.list(saveA).first()))
        // B played again meanwhile: a conflict for it too; it takes A's, its own backed up.
        write(saveB, 0x21, now + 70)
        c = checkB()
        assertEquals(SaveSync.State.CONFLICT, c.state)
        assertNull(SaveSync.useSynced(c, shared, recordsB, game, saveB, (now + 80) * 1000))
        assertEquals(0x31, fill(saveB))
        assertEquals(0x21, fill(SaveBackups.list(saveB).first()))
    }

    @Test
    fun unreadable() {
        write(saveA, 0x50, now - 100)
        json.writeText("{\"sha1\": \"0123456789abcdef0123456789abcdef01234567\", \"time\": 1}")
        assertEquals(SaveSync.State.UNREADABLE, checkA().state)   // a note, no save
        write(sav, 0x60, now - 50)
        assertEquals(SaveSync.State.UNREADABLE, checkA().state)   // a save that isn't the note's
        assertEquals(SaveSync.Push.HELD, pushA())
        assertEquals(0x60, fill(sav))
        json.writeText("not a note")
        assertEquals(SaveSync.State.UNREADABLE, checkA().state)
        json.delete()
        assertEquals(SaveSync.State.UNREADABLE, checkA().state)   // a save, no note
        assertEquals(SaveSync.Push.HELD, pushA())
        assertEquals(0x60, fill(sav))
        assertEquals(0x50, fill(saveA))
        // An empty save in the folder is no copy to take.
        sav.writeBytes(ByteArray(0))
        json.writeText("{\"sha1\": \"da39a3ee5e6b4b0d3255bfef95601890afd80709\"}")
        assertEquals(SaveSync.State.UNREADABLE, checkA().state)
        // The folder itself gone (a card taken out).
        val gone = File(shared, "not-there")
        assertEquals(SaveSync.State.NO_FOLDER, SaveSync.check(gone, recordsA, game, saveA).state)
        assertEquals(SaveSync.Push.FAILED, SaveSync.push(gone, recordsA, game, saveA, "A", "t"))
        assertEquals(SaveSync.State.NO_FOLDER, SaveSync.check(null, recordsA, game, saveA).state)
    }

    @Test
    fun refusesWhenEitherSideChangedAfterTheQuestion() {
        write(saveB, 0x70, now - 50)
        assertEquals(SaveSync.Push.PUSHED, pushB())
        write(saveA, 0x71, now - 5000)
        var c = checkA()
        assertEquals(SaveSync.State.THEIRS_NEWER, c.state)
        write(saveA, 0x72, now - 4000)   // another app wrote it after the question
        assertNotNull(SaveSync.useSynced(c, shared, recordsA, game, saveA, now * 1000))
        assertEquals(0x72, fill(saveA))
        c = checkA()
        assertEquals(SaveSync.State.THEIRS_NEWER, c.state)
        write(saveB, 0x73, now + 10)     // B sent another after the question
        assertEquals(SaveSync.Push.PUSHED, pushB(now + 10))
        assertNotNull(SaveSync.useSynced(c, shared, recordsA, game, saveA, (now + 20) * 1000))
        assertEquals(0x72, fill(saveA))
        // A copy that changed while the game ran is held at the close, not written over.
        c = checkA()
        assertNull(SaveSync.useSynced(c, shared, recordsA, game, saveA, (now + 30) * 1000))
        write(saveB, 0x74, now + 40)
        assertEquals(SaveSync.Push.PUSHED, pushB(now + 40))   // B, while A plays
        write(saveA, 0x75, now + 50)                           // A saves in game
        assertEquals(SaveSync.Push.HELD, pushA(now + 60))
        assertEquals(0x74, fill(sav))
        assertEquals(SaveSync.State.CONFLICT, checkA().state)
    }

    @Test
    fun aBlankChipIsNoSave() {
        write(saveA, 0x11, now - 600)
        assertEquals(SaveSync.Push.PUSHED, pushA())
        // All 0xFF, as an emulator makes for a game with no save, plus mGBA's 16-byte clock footer.
        saveB.writeBytes(ByteArray(128 * 1024) { 0xFF.toByte() } + ByteArray(16) { 7 })
        var c = checkB()
        assertEquals(SaveSync.State.THEIRS_NEWER, c.state)
        assertFalse(c.local)
        assertEquals(SaveSync.Push.NONE, pushB(now + 60))
        assertEquals(0x11, fill(sav))
        c = checkB()
        assertNull(SaveSync.useSynced(c, shared, recordsB, game, saveB, (now + 70) * 1000))
        assertEquals(0x11, fill(saveB))
    }

    @Test
    fun timesForThePlayer() {
        assertEquals("?", SaveSync.whenText(0, now))
        assertFalse(SaveSync.whenText(now, now).contains("2025"))
        assertTrue(SaveSync.whenText(now - 400L * 86400, now).contains("2024"))
    }
}

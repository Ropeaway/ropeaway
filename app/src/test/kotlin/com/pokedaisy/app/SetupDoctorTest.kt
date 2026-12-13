package com.pokedaisy.app

import com.pokedaisy.app.SetupDoctor.Facts
import com.pokedaisy.app.SetupDoctor.Fix
import com.pokedaisy.app.SetupDoctor.Folder
import com.pokedaisy.app.SetupDoctor.Game
import com.pokedaisy.app.SetupDoctor.Group
import com.pokedaisy.app.SetupDoctor.Status
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** SETUP DOCTOR's rows, summary and report (worded as the desktop's linux/setup_doctor.c, test_setup_doctor.c). */
class SetupDoctorTest {
    private val good = Facts(
        folders = listOf(Folder("~/ROMs", exists = true, readable = true)),
        games = 3, gba = 2, gb = 1, fullySupported = 3, savesWritable = true, freeMb = 50_000,
        controllers = listOf("Xbox Wireless Controller"), glEs = "OpenGL ES 3.2", version = "0.4.9", android = "Android 14",
    )

    @Test
    fun `a good setup is all clear`() {
        val checks = SetupDoctor.checks(good)
        assertEquals("All clear: everything Ropeaway needs is in place.", SetupDoctor.summary(checks))
        assertTrue(checks.none { it.status == Status.BAD || it.status == Status.WARN })
        assertEquals("1 folder, all found", checks.first { it.label == "Game folders" }.value)
        assertEquals("3: 2 GBA, 1 GB", checks.first { it.label == "Games found" }.value)
        assertNull(SetupDoctor.worst(checks, Group.APP)?.takeIf { it != Status.OK })
    }

    @Test
    fun `problems get fixes and the summary counts them`() {
        val f = good.copy(
            folders = good.folders + Folder("/storage/sdcard/ROMs", exists = false, readable = false),
            playOnly = listOf(Game("Some Hack.gba", "~/ROMs")),
        )
        val checks = SetupDoctor.checks(f)
        val folders = checks.first { it.label == "Game folders" }
        assertEquals(Status.BAD, folders.status)
        assertEquals(Fix.FOLDERS, folders.fix)
        assertEquals("1 of 2 missing", folders.value)
        assertEquals(Fix.PLAY_ONLY, checks.first { it.label == "Play only" }.fix)
        assertEquals("1 problem and 1 thing to look at. 2 can be fixed here: pick the row.", SetupDoctor.summary(checks))
        assertEquals(Status.BAD, SetupDoctor.worst(checks, Group.GAMES))
    }

    @Test
    fun `no file access is the problem before missing folders`() {
        val f = good.copy(folders = listOf(Folder("~/ROMs", exists = true, readable = false)), allFilesAccess = false)
        val row = SetupDoctor.checks(f).first { it.group == Group.GAMES }
        assertEquals("File access", row.label)
        assertEquals(Fix.ALL_FILES, row.fix)
    }

    @Test
    fun `no games and no folders is a problem with a fix`() {
        val checks = SetupDoctor.checks(Facts(version = "0.4.9", android = "Android 14"))
        assertEquals(Status.BAD, checks.first { it.label == "Games found" }.status)
        assertFalse(checks.any { it.label == "Cover art" })
    }

    @Test
    fun `covers without a key point to the keys`() {
        val f = good.copy(withoutCover = 2)
        assertEquals(Fix.COVER_KEYS, SetupDoctor.checks(f).first { it.label == "Cover art" }.fix)
        assertEquals(Fix.COVERS, SetupDoctor.checks(f.copy(coverKeySaved = true)).first { it.label == "Cover art" }.fix)
    }

    @Test
    fun `the report reads as the desktop's`() {
        val f = good.copy(playOnly = listOf(Game("Some Hack.gba", "~/ROMs", "0123456789abcdef0123456789abcdef01234567")))
        val text = SetupDoctor.report(SetupDoctor.checks(f), "Ropeaway 0.4.9 on Android 14", f.playOnly)
        assertTrue(text.startsWith("```\nRopeaway setup report\nRopeaway 0.4.9 on Android 14\n1 thing to look at."))
        assertTrue(text.contains("\nGames\n[ok] Game folders: 1 folder, all found\n"))
        assertTrue(text.contains("[!!] Play only: 1 game\n"))
        assertTrue(text.contains("\nApp\n[--] Version: 0.4.9 on Android 14\n"))
        assertTrue(text.contains("  Some Hack.gba  0123456789abcdef0123456789abcdef01234567  ~/ROMs\n"))
        assertTrue(text.endsWith("```\n"))
        assertTrue(text.indexOf("\nGames\n") < text.indexOf("\nControls\n"))
    }

    @Test
    fun `home folders become a tilde`() {
        assertEquals("~/ROMs/GBA", SetupDoctor.tilde("/storage/emulated/0/ROMs/GBA", "/storage/emulated/0"))
        assertEquals("~", SetupDoctor.tilde("/storage/emulated/0", "/storage/emulated/0/"))
        assertEquals("/storage/emulated/01/x", SetupDoctor.tilde("/storage/emulated/01/x", "/storage/emulated/0"))
        assertEquals("/x", SetupDoctor.tilde("/x", null))
        assertEquals("12.4 GB", SetupDoctor.sizeWords(12_698))
        assertEquals("850 MB", SetupDoctor.sizeWords(850))
    }
}

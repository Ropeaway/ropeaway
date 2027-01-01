package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** REPORT A BUG (BugReport): the steps, the settings, the report's layout (the desktop's test_bug_report.c). */
class BugReportTest {
    @Test fun steps() {
        val s = BugReport.Steps("/storage/emulated/0/")
        s.note(1000, "Opened Settings")
        s.note(2000, "Opened Settings")
        s.note(3000, "\u0001Picked\tSETUP DOCTOR")
        s.note(4000, "Started /storage/emulated/0/roms/Emerald.gba")
        s.note(5000, "   ")
        assertEquals(3, s.count)
        val t = s.text()
        assertTrue(t, t.contains("  00:02  Opened Settings (x2)\n"))
        assertTrue(t, t.contains("  00:03  Picked - SETUP DOCTOR\n"))
        assertTrue(t, t.contains("Started ~/roms/Emerald.gba"))
        val ring = BugReport.Steps()
        repeat(BugReport.MAX_STEPS + 5) { ring.note(3_725_000L + it * 1000L, "Step $it") }
        assertEquals(BugReport.MAX_STEPS, ring.count)
        assertTrue(ring.text().startsWith("  1:02:10  Step 5\n"))
    }

    @Test fun settingsLeaveOutPrivateAndBookkeeping() {
        val prefs = mapOf(
            "speed" to 2, "ra_token" to "abc", "sgdb_api_key" to "k", "last_played_x" to 5L, "recent_roms" to "a",
            "battle_moved" to true, "folder" to "/storage/emulated/0/roms", "long" to "x".repeat(100),
        )
        val out = BugReport.settings(prefs, "/storage/emulated/0")
        assertEquals(listOf("folder=~/roms", "long=" + "x".repeat(77) + "...", "speed=2"), out)
        assertNull(BugReport.settingStep("ra_token", "abc", null))
        assertFalse(BugReport.reportable("ra_token"))
        assertEquals("Started Emerald.gba", BugReport.settingStep("last_rom", "/x/Emerald.gba", null))
        assertEquals("Setting speed=3", BugReport.settingStep("speed", 3, null))
    }

    @Test fun report() {
        val steps = BugReport.Steps().apply { note(5000, "Started Emerald.gba") }
        val checks = listOf(
            SetupDoctor.Check(SetupDoctor.Group.GAMES, SetupDoctor.Status.OK, "Game folders", "1 folder"),
            SetupDoctor.Check(SetupDoctor.Group.CONTROLS, SetupDoctor.Status.WARN, "Controller", "Touch only"),
        )
        val game = BugReport.gameLine("Emerald.gba", "~/roms", 16, "abc")
        assertEquals("Emerald.gba (GBA), 16 MB, in ~/roms, SHA-1 abc", game)
        val r = BugReport.report("Ropeaway 0.4.97 on Android 14", game, checks, listOf("speed=2"), steps)
        assertTrue(r.startsWith("What happened:"))
        assertTrue(r, r.contains("```\nRopeaway bug report\nRopeaway 0.4.97 on Android 14\nLast game: Emerald.gba (GBA)"))
        assertTrue(r, r.contains("  [!!] Controller: Touch only\n") && !r.contains("Game folders"))
        assertTrue(r, r.contains("Settings set (1)\n  speed=2\n"))
        assertTrue(r, r.contains("  00:05  Started Emerald.gba\n"))
        assertTrue(r.endsWith("```\n"))
        val none = BugReport.report("h", "", null, emptyList(), BugReport.Steps())
        assertTrue(none.contains("Game: none played yet") && none.contains("Settings: all at the defaults") && !none.contains("Setup:"))
        assertEquals(
            "https://github.com/otherwurld/ropeaway/issues/new?template=bug_report.yml&title=%5BEmerald.gba%5D%20&app_version=0.4.97",
            BugReport.issueUrl("[Emerald.gba] ", "0.4.97"),
        )
    }
}

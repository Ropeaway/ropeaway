package com.pokedaisy.app

import com.pokedaisy.app.Autosave.Kind
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.nio.file.Files

/**
 * AUTOSAVE ([Autosave]): which moments keep one and when (back on the field, the gaps), the game's own save clearing
 * what waits, the summary file's round trip, when the start asks, the card's facts and the files beside the slots - the
 * same cases as the desktop's linux/test_autosave.c.
 */
class AutosaveTest {
    private fun fieldAt(now: Long) = Autosave.Seen(
        now = now, valid = true, field = true, partyAlive = true, badges = 2, caught = 10,
        mapsec = 5, place = "ROUTE 4", newest = "GLIMMOTH",
    )

    /** Runs the watch from [from] to [to] in steps of a quarter second with [s]: the first kind kept and when. */
    private fun run(w: Autosave.Watch, s: Autosave.Seen, from: Long, to: Long): Triple<Kind, Long, String> {
        var t = from
        while (t <= to) {
            val k = Autosave.check(w, s.copy(now = t))
            if (k.kind != Kind.NONE) {
                Autosave.kept(w, t)
                return Triple(k.kind, t, k.arg)
            }
            t += 250
        }
        return Triple(Kind.NONE, 0L, "")
    }

    @Test fun moments() {
        val w = Autosave.Watch()
        // Nothing happens: nothing kept for minutes (until the ten minutes of play).
        var s = fieldAt(1000)
        assertEquals(Kind.NONE, run(w, s, 1000, 300000).first)
        // A badge (won in a gym leader's script: locked, then free on the field) keeps one once settled.
        s = s.copy(badges = 3, field = false)
        assertEquals(Kind.NONE, run(w, s, 300250, 310000).first)
        s = s.copy(field = true)
        var r = run(w, s, 310250, 320000)
        assertEquals(Kind.BADGE, r.first)
        assertTrue(r.second >= 310250 + Autosave.SETTLE_MS)
        val badgeAt = r.second
        // A trainer's battle won: kept after it, back on the field, past the gap since the last.
        var b = s.copy(battle = true, trainer = true, field = false)
        assertEquals(Kind.NONE, run(w, b, 320250, 330000).first)
        r = run(w, s, 330250, 360000)
        assertEquals(Kind.TRAINER, r.first)
        assertTrue(r.second >= badgeAt + Autosave.GAP_MS)
        // A wild battle (no trainer) or a lost one keeps none.
        b = b.copy(trainer = false)
        run(w, b, 400000, 401000)
        assertEquals(Kind.NONE, run(w, s, 401250, 440000).first)
        b = b.copy(trainer = true)
        run(w, b, 440250, 441000)
        val lost = s.copy(partyAlive = false)
        assertEquals(Kind.NONE, run(w, lost, 441250, 480000).first)
        // A new Pokemon: its name in arg.
        s = s.copy(caught = 11)
        r = run(w, s, 480250, 520000)
        assertEquals(Kind.CAUGHT, r.first)
        assertEquals("GLIMMOTH", r.third)
        val caughtAt = r.second
        // A new area: two minutes apart at most.
        s = s.copy(mapsec = 6, place = "MOSSDEW TOWN")
        r = run(w, s, caughtAt + 250, caughtAt + 200000)
        assertEquals(Kind.AREA, r.first)
        assertEquals("MOSSDEW TOWN", r.third)
        assertTrue(r.second >= caughtAt + Autosave.AREA_GAP_MS)
        var at = r.second
        // A badge and an area together: the badge names it.
        s = s.copy(mapsec = 7, place = "ROUTE 9", badges = 4)
        r = run(w, s, at + 250, at + 100000)
        assertEquals(Kind.BADGE, r.first)
        at = r.second
        // The game saving by itself clears what waits.
        s = s.copy(caught = 12, field = false) // caught in the battle's end, not yet free
        assertEquals(Kind.NONE, run(w, s, at + 250, at + 2000).first)
        s = s.copy(field = true, saves = 1) // ... then saved in the game's menu
        val savedAt = at + 2250
        assertEquals(Kind.NONE, run(w, s, savedAt, savedAt + 100000).first)
        // Ten minutes of play without a save or an autosave keeps one anyway.
        r = run(w, s, savedAt + 100250, savedAt + Autosave.PLAY_MS + 2000)
        assertEquals(Kind.PLAYED, r.first)
        at = r.second
        // The Hall of Fame.
        s = s.copy(champion = true)
        assertEquals(Kind.CHAMPION, run(w, s, at + 250, at + 60000).first)
        // Not valid (the title screen): nothing primed, nothing kept.
        val w2 = Autosave.Watch()
        assertEquals(Kind.NONE, run(w2, Autosave.Seen(now = 1000), 1000, 900000).first)
        assertFalse(w2.primed)
    }

    /** The app samples once a second (every 2 s on HALF redraw): with its cap, ten minutes of play still take ten
     * minutes, where the desktop's 1 s cap would count half. A long gap (the game paused) still counts a second. */
    @Test fun appSampleGap() {
        val w = Autosave.Watch(tickCapMs = 2500L)
        val s = fieldAt(0)
        var t = 1000L
        var kept = Kind.NONE
        while (t <= Autosave.PLAY_MS + 10_000L && kept == Kind.NONE) {
            kept = Autosave.check(w, s.copy(now = t)).kind
            t += 2000L
        }
        assertEquals(Kind.PLAYED, kept)
        assertTrue(t in Autosave.PLAY_MS..Autosave.PLAY_MS + 10_000L)
        val w2 = Autosave.Watch(tickCapMs = 2500L)
        Autosave.check(w2, s.copy(now = 1000L))
        Autosave.check(w2, s.copy(now = 61_000L))
        assertEquals(1000L, w2.playMs)
    }

    private fun sample() = Autosave.Info(
        `when` = 2000000000L, hours = 12, minutes = 4, badges = 3, party = 2, topLevel = 31, dex = 40, champion = 0,
        place = "MOSSDEW TOWN", trainer = "AYA", partyLines = listOf("GLIMMOTH\tLV 31", "EGG\t"),
        kind = Kind.AREA, arg = "MOSS\nDEW", saveTime = 1999990000L,
    )

    @Test fun infoAndAsk() {
        val dir = Files.createTempDirectory("autosave").toFile()
        try {
            val file = File(dir, "autosave.ini")
            var a = sample()
            assertTrue(Autosave.write(file, a))
            assertFalse(File(dir, "autosave.ini.tmp").exists())
            val b = Autosave.read(file)!!
            assertEquals(a.`when`, b.`when`)
            assertEquals(a.saveTime, b.saveTime)
            assertEquals(12, b.hours)
            assertEquals(4, b.minutes)
            assertEquals(3, b.badges)
            assertEquals(31, b.topLevel)
            assertEquals(40, b.dex)
            assertEquals(0, b.champion)
            assertEquals("MOSSDEW TOWN", b.place)
            assertEquals("AYA", b.trainer)
            assertEquals(Kind.AREA, b.kind)
            assertEquals("MOSS DEW", b.arg) // one line
            assertEquals(listOf("GLIMMOTH\tLV 31", "EGG\t"), b.partyLines)
            assertFalse(b.declined)
            file.delete()
            assertNull(Autosave.read(file))

            var save = Autosave.Info(hours = 11, minutes = 30)
            // Asked: newer than the save, a state there.
            assertTrue(Autosave.ask(a, true, a.`when` - 600, 0, save))
            assertFalse(Autosave.ask(a, false, a.`when` - 600, 0, save))                 // no state
            assertFalse(Autosave.ask(a, true, a.`when` - 5, 0, save))                    // saved in the game since (within the slack)
            assertFalse(Autosave.ask(a, true, a.`when` + 100, 0, save))                  // saved after it
            assertFalse(Autosave.ask(a, true, a.`when` - 600, a.`when` + 30, save))      // left properly since: the resume is newer
            assertTrue(Autosave.ask(a, true, a.`when` - 600, a.`when` - 300, save))      // an older resume state
            assertTrue(Autosave.ask(a, true, 0, 0, null))                                // no save at all yet
            save = save.copy(hours = 13)
            assertFalse(Autosave.ask(a, true, a.`when` - 600, 0, save))                  // behind the save in play time
            save = save.copy(hours = -1)
            assertTrue(Autosave.ask(a, true, a.`when` - 600, 0, save))                   // the save's time not known
            a = a.copy(declined = true)
            assertFalse(Autosave.ask(a, true, a.`when` - 600, 0, save))                  // PLAY FROM SAVE picked over it
            assertFalse(Autosave.ask(null, true, 0, 0, null))
            // PLAY FROM SAVE's mark round trips.
            assertTrue(Autosave.write(file, a))
            assertTrue(Autosave.read(file)!!.declined)

            // The card's facts and which is further on.
            assertEquals(Autosave.Side("3", "12 H 04 M", "2, TOP LV 31", "MOSSDEW TOWN"), Autosave.side(b))
            val unknown = Autosave.Info()
            assertEquals(Autosave.Side("?", "?", "?", "?"), Autosave.side(unknown))
            save = save.copy(badges = 2, hours = 11)
            assertEquals(1, Autosave.further(b, save))
            save = save.copy(badges = 3)
            assertEquals(1, Autosave.further(b, save)) // same badges, more play time
            save = save.copy(hours = 14)
            assertEquals(-1, Autosave.further(b, save))
            assertEquals(0, Autosave.further(unknown, unknown))
            for (k in Kind.entries) if (k != Kind.NONE) assertEquals(k, Kind.of(k.key))
            assertEquals(Kind.NONE, Kind.of("NOPE"))
            assertEquals(Kind.NONE, Kind.of(""))
        } finally {
            dir.deleteRecursively()
        }
    }

    @Test fun desktopFile() {
        // The desktop's .autosave.ini as autosave_info_write writes it reads the same here (one format for both).
        val text = "when=2000000000\nsavetime=1999990000\nhours=12\nminutes=4\nbadges=3\nparty=2\ntoplevel=31\ndex=40\n" +
            "champion=0\nkind=CAUGHT\narg=GLIMMOTH\ntrainer=AYA\nplace=ROUTE 4\nboss=\nmon0=GLIMMOTH\tLV 31\nmon1=EGG\t\ndeclined=1\n"
        val a = Autosave.parse(text)!!
        assertEquals(Kind.CAUGHT, a.kind)
        assertEquals("GLIMMOTH", a.arg)
        assertEquals(listOf("GLIMMOTH\tLV 31", "EGG\t"), a.partyLines)
        assertTrue(a.declined)
        assertEquals(text, Autosave.format(a))
        assertNull(Autosave.parse("hours=3\n")) // no date: nothing there
    }

    @Test fun agoWords() {
        val now = 2_000_000_000L
        assertNull(Autosave.agoKey(0, now))
        assertEquals("JUST NOW", Autosave.agoKey(now - 30, now)!!.first)
        assertEquals("{0} MIN AGO" to 5L, Autosave.agoKey(now - 300, now))
        assertEquals("{0} H AGO" to 2L, Autosave.agoKey(now - 7200, now))
        assertEquals("YESTERDAY", Autosave.agoKey(now - 90000, now)!!.first)
        assertEquals("{0} DAYS AGO" to 3L, Autosave.agoKey(now - 3 * 86400, now))
        assertEquals("{0} WEEKS AGO" to 3L, Autosave.agoKey(now - 21 * 86400, now))
        assertEquals("LONG AGO", Autosave.agoKey(now - 100 * 86400, now)!!.first)
    }

    @Test fun gate() {
        assertTrue(Autosave.on(setting = true, hardcore = false, linked = false))
        assertFalse(Autosave.on(setting = false, hardcore = false, linked = false))
        assertFalse(Autosave.on(setting = true, hardcore = true, linked = false))
        assertFalse(Autosave.on(setting = true, hardcore = false, linked = true))
    }

    @Test fun filesBesideTheSlots() {
        val dir = Files.createTempDirectory("autosave-states").toFile()
        try {
            val st = SaveStates(dir, "0badc0de")
            val root = File(File(dir, "states"), "0badc0de")
            assertEquals(File(root, "autosave"), st.autosaveFile)
            assertEquals(File(root, "autosave.png"), st.autosaveThumbFile)
            assertEquals(File(root, "autosave.ini"), st.autosaveInfoFile)
            assertEquals(File(root, "saved.ini"), st.savedInfoFile)
            // Never a resume source, however new.
            st.autosaveFile.writeBytes(ByteArray(16) { 1 })
            assertNull(st.latestResumeSource())
        } finally {
            dir.deleteRecursively()
        }
    }
}

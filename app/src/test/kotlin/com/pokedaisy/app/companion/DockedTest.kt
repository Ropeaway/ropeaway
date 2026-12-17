package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** DOCKED ([Docked], [DockedSetting], [UiSizeTv]) and the controller stylus ([Stylus]): the desktop's test_docked cases
 * (linux/test_docked.c), plus R3's split between the stylus and the layout. */
class DockedTest {
    private val tv = DockSignals(external = true, controller = true)
    private val deskMouse = DockSignals(external = true, controller = false)
    private val handheldPad = DockSignals(external = false, controller = true)
    private val handheld = DockSignals()

    @Test fun autoIsATvOrMonitorWithAController() {
        assertTrue(Docked.resolve(DockedSetting.AUTO, tv))
        assertFalse(Docked.resolve(DockedSetting.AUTO, deskMouse))
        assertFalse(Docked.resolve(DockedSetting.AUTO, handheldPad))
        assertFalse(Docked.resolve(DockedSetting.AUTO, handheld))
    }

    @Test fun onAndOffHoldIt() {
        assertTrue(Docked.resolve(DockedSetting.ON, handheld))
        assertFalse(Docked.resolve(DockedSetting.OFF, tv))
    }

    @Test fun idsAndWordsAreTheDesktops() {
        // settings.ini docked=N: 0 AUTO, 1 ON, 2 OFF; one from a newer version reads as AUTO.
        assertEquals(listOf(0, 1, 2), DockedSetting.entries.map { it.id })
        assertEquals(DockedSetting.AUTO, DockedSetting.of(7))
        assertEquals("AUTO, ON A TV", Docked.rowValue(DockedSetting.AUTO, true))
        assertEquals("AUTO, HANDHELD", Docked.rowValue(DockedSetting.AUTO, false))
        assertEquals("ON", Docked.rowValue(DockedSetting.ON, false))
        assertEquals("DOCKED: WINGS", Docked.notice(true, "WINGS"))
        assertEquals("HANDHELD: ONE SCREEN", Docked.notice(false, "ONE SCREEN"))
        // UI SIZE ON TV: 0 SMALL, 1 MEDIUM, 2 LARGE (the default), as uisizedocked.
        assertEquals(listOf(0, 1, 2), UiSizeTv.entries.map { it.id })
        assertEquals(UiSizeTv.LARGE, UiSizeTv.of(9))
    }

    @Test fun uiSizeOnTvOnlyWhileDocked() {
        Docked.uiSizeTv = UiSizeTv.LARGE
        Docked.now = false
        assertEquals(1f, Docked.uiScale)
        Docked.now = true
        assertTrue(Docked.uiScale > 1f)
        Docked.uiSizeTv = UiSizeTv.SMALL
        assertTrue(Docked.uiScale < 1f)
        Docked.now = false
        Docked.uiSizeTv = UiSizeTv.LARGE
    }

    @Test fun theStylusAsTheDesktops() {
        val s = Stylus(256, 192)
        var now = 1000L
        // Hidden at first: R3 stays the layout's.
        assertFalse(s.shown(now))
        assertFalse(s.press(true, now))
        // A stick at rest (inside the dead zone) doesn't wake it.
        assertFalse(s.move(0.1f, -0.15f, 16, now))
        assertFalse(s.shown(now))
        // The first push starts it in the middle and moves it the push's way.
        assertTrue(s.move(1f, 0f, 16, now))
        assertTrue(s.x > 127.5f && s.x < 140f)
        assertEquals(95.5f, s.y)
        assertTrue(s.shown(now))
        // Full right for a second crosses the screen and stops on its edge.
        repeat(70) { now += 16; s.move(1f, 0f, 16, now) }
        assertEquals(255f, s.x)
        // A small push moves it far slower than a full one (the curve).
        var x0 = s.x
        now += 16; s.move(-0.35f, 0f, 16, now)
        val small = x0 - s.x
        x0 = s.x
        now += 16; s.move(-1f, 0f, 16, now)
        assertTrue(small > 0 && small * 8 < x0 - s.x)
        // A stall doesn't fling it.
        x0 = s.x
        now += 5000; s.move(-1f, 0f, 5000, now)
        assertTrue(x0 - s.x < 30)
        // R3 presses while it shows, and keeps it showing while held, however long.
        assertTrue(s.press(true, now))
        assertTrue(s.shown(now + 60_000))
        now += 60_000
        assertTrue(s.press(false, now))
        assertTrue(s.shown(now + Stylus.SHOW_MS))
        // It fades after a while, and R3 is the layout's again; the next push picks up where it was left.
        assertFalse(s.shown(now + Stylus.SHOW_MS + 1))
        val lx = s.x
        val ly = s.y
        now += Stylus.SHOW_MS + 500
        assertFalse(s.press(true, now))
        s.move(0f, 0.5f, 16, now)
        assertEquals(lx, s.x)
        assertTrue(s.y > ly && s.y < ly + 3)
    }

    @Test fun aThreeDsTouchScreenTakesTheSameTime() {
        val t = Stylus(320, 240)
        repeat(70) { i -> t.move(1f, 1f, 16, 2000L + 16 * i) }
        assertEquals(319f, t.x)
        assertEquals(239f, t.y)
        t.hide()
        assertFalse(t.shown(3200))
        assertFalse(t.down)
    }

    /** R3 after BATTLE (41): a tap switches the layout and a hold opens its picker. The stylus takes only a press made
     * on its showing pointer, with that press's repeats and let-go, so a long stylus press is never also the hold. */
    @Test fun r3IsTheStylussOnlyOnItsShowingPointer() {
        val s = Stylus(256, 192)
        var now = 1000L
        // No pointer: R3's press and let-go are the layout's.
        assertFalse(s.r3(pressed = true, repeat = false, now = now))
        assertFalse(s.r3(pressed = true, repeat = true, now = now + 500))
        assertFalse(s.r3(pressed = false, repeat = false, now = now + 600))
        // The pointer showing: the press is the stylus's, and so is everything up to its let-go, however long.
        s.move(1f, 0f, 16, now)
        assertTrue(s.r3(pressed = true, repeat = false, now = now))
        assertTrue(s.down)
        assertTrue(s.r3(pressed = true, repeat = true, now = now + 450))
        assertTrue(s.r3(pressed = true, repeat = true, now = now + 5000))
        assertTrue(s.r3(pressed = false, repeat = false, now = now + 5000))
        assertFalse(s.down)
        // R3 held from before the pointer showed stays the layout's to its let-go.
        now += 10_000
        assertFalse(s.r3(pressed = true, repeat = false, now = now))
        s.move(0f, 1f, 16, now + 100)
        assertFalse(s.r3(pressed = true, repeat = true, now = now + 200))
        assertFalse(s.r3(pressed = false, repeat = false, now = now + 300))
        // Hidden at once (docking ended): the next R3 is the layout's.
        assertTrue(s.r3(pressed = true, repeat = false, now = now + 400))
        s.hide()
        assertFalse(s.r3(pressed = false, repeat = false, now = now + 500))
        assertFalse(s.r3(pressed = true, repeat = false, now = now + 600))
    }
}

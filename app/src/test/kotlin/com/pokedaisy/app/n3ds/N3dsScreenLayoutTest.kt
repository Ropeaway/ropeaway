package com.pokedaisy.app.n3ds

import com.pokedaisy.app.n3ds.N3dsPlacer.TOP_H
import com.pokedaisy.app.n3ds.N3dsPlacer.TOP_W
import com.pokedaisy.app.n3ds.N3dsPlacer.TOUCH_H
import com.pokedaisy.app.n3ds.N3dsPlacer.TOUCH_W
import com.pokedaisy.app.n3ds.N3dsScreenLayout.BOTH_SCREENS
import com.pokedaisy.app.n3ds.N3dsScreenLayout.LARGE_SMALL
import com.pokedaisy.app.n3ds.N3dsScreenLayout.ONE_SCREEN
import com.pokedaisy.app.n3ds.N3dsScreenLayout.PICTURE_IN_PICTURE
import com.pokedaisy.app.n3ds.N3dsScreenLayout.SIDE_BY_SIDE
import com.pokedaisy.app.n3ds.N3dsScreenLayout.STACKED
import com.pokedaisy.app.n3ds.N3dsScreenLayout.TOUCH_IN_WING
import com.pokedaisy.app.n3ds.N3dsScreenLayout.WINGS
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import kotlin.math.abs

/**
 * Every 3DS LAYOUT on every screen shape: inside the screen, each screen at its own shape (5:3 top, 4:3 touch), no
 * overlaps but the ones meant, the touch screen's pixels mapped both ways. The desktop's test_layout.cpp, case for case,
 * so the two stay the same.
 */
class N3dsScreenLayoutTest {
    private val sizes = listOf(
        1920 to 1080, 1280 to 800, 1024 to 768, 800 to 1280, 640 to 480,
        2560 to 1080, 1280 to 720, 400 to 480, 3840 to 2160, 1920 to 1200,
        // Android's own: the Thor's and the Odin's sideways, a phone sideways and upright.
        1920 to 1080, 2400 to 1080, 1080 to 2400,
    )

    private fun inside(b: N3dsBox, ow: Int, oh: Int, sw: Int, sh: Int, what: String) {
        if (!b.shown) return
        assertTrue("$what $b in $ow x $oh", b.x >= 0 && b.y >= 0 && b.right <= ow && b.bottom <= oh)
        assertTrue("$what $b keeps its shape", abs(b.w * sh - b.h * sw) <= 2 * (sw + sh))
    }

    @Test
    fun `every layout on every shape`() {
        for ((ow, oh) in sizes) for (layout in N3dsScreenLayout.entries) for (swapped in listOf(false, true))
            for (want in listOf(false, true)) for (beside in listOf(false, true)) for (room in N3dsWingRoom.entries) {
                val p = N3dsPlacer.place(layout, ow, oh, swapped, want, beside, room)
                val at = "$layout $ow x $oh swapped=$swapped want=$want beside=$beside $room -> ${p.used}"
                val besideNow = p.used == TOUCH_IN_WING && want && !swapped && beside && !p.touchFloats
                inside(p.top, ow, oh, TOP_W, TOP_H, "$at top")
                inside(p.touch, ow, oh, TOUCH_W, TOUCH_H, "$at touch")
                assertTrue(at, p.used != BOTH_SCREENS)
                assertTrue(at, p.top.shown || p.touch.shown)
                if (!p.inset && !p.touchFloats) assertFalse(at, p.top.overlaps(p.touch))
                if (p.inset) assertTrue(at, p.top.overlaps(p.touch))
                if (p.touchFloats) assertTrue(at, p.top.shown && p.touch.shown && (if (p.used == WINGS) swapped || want else !swapped && want))
                if (p.used.winged) {
                    val middle = if (p.used == TOUCH_IN_WING && swapped) p.touch else p.top
                    if (!besideNow) assertTrue(at, abs(middle.x * 2 + middle.w - ow) <= 1)
                    assertTrue(at, p.party.shown)
                    if (p.used == WINGS) assertTrue(at, p.facts.shown)
                    if (p.used == TOUCH_IN_WING) assertTrue(at, p.top.shown && p.touch.shown && p.touchFloats == (want && !swapped && !besideNow))
                    if (besideNow) assertTrue(at, !p.top.overlaps(p.touch) && p.touch.x >= p.top.right)
                    for (panel in listOf(p.party, p.facts)) {
                        if (!panel.shown) continue
                        assertTrue(at, panel.x >= 0 && panel.y >= 0 && panel.right <= ow && panel.bottom <= oh)
                        assertFalse(at, panel.overlaps(p.top))
                        if (!p.touchFloats) assertFalse(at, panel.overlaps(p.touch))
                    }
                } else {
                    assertTrue(at, !p.party.shown && !p.facts.shown)
                }
                if (p.used in listOf(STACKED, SIDE_BY_SIDE, LARGE_SMALL, PICTURE_IN_PICTURE)) assertTrue(at, p.top.shown && p.touch.shown)
                // ONE SCREEN: one screen unless the touch screen is wanted over the top one.
                if (p.used == ONE_SCREEN) assertTrue(at, if (swapped) !p.top.shown && p.touch.shown else p.top.shown && p.touch.shown == want)
                // SIDE BY SIDE never on a tall screen.
                if (oh > ow) assertTrue(at, p.used != SIDE_BY_SIDE)
                // The large screen is the one asked for.
                if (p.used == LARGE_SMALL || (p.used == PICTURE_IN_PICTURE && !p.touchFloats))
                    assertTrue(at, if (swapped) p.touch.w > p.top.w else p.top.w > p.touch.w)
                // Touch points: every corner of the drawn screen maps inside 320 x 240, and back near where it was.
                if (p.touch.shown) {
                    val t = p.touch
                    assertEquals(at, 0 to 0, N3dsPlacer.touchAt(t, t.x, t.y, false))
                    val (x, y) = N3dsPlacer.touchAt(t, t.right - 1, t.bottom - 1, false)!!
                    assertTrue(at, x >= TOUCH_W - 1 - (TOUCH_W + t.w - 1) / t.w)
                    assertTrue(at, y >= TOUCH_H - 1 - (TOUCH_H + t.h - 1) / t.h)
                    assertNull(at, N3dsPlacer.touchAt(t, t.x - 1, t.y, false))
                    assertEquals(at, 0 to TOUCH_H - 1, N3dsPlacer.touchAt(t, t.x - 50, t.bottom + 50, true))
                    val (wx, wy) = N3dsPlacer.touchToScreen(t, 160, 120)
                    val (bx, by) = N3dsPlacer.touchAt(t, wx, wy, false)!!
                    assertTrue(at, abs(bx - 160) <= 1 + TOUCH_W / t.w && abs(by - 120) <= 1 + TOUCH_H / t.h)
                }
            }
    }

    @Test
    fun `both screens stacks on a 4 by 3 or tall screen, side by side on an ultrawide one`() {
        assertEquals(STACKED, N3dsPlacer.place(BOTH_SCREENS, 1024, 768, false, false).used)
        assertEquals(STACKED, N3dsPlacer.place(BOTH_SCREENS, 800, 1280, false, false).used)
        assertEquals(SIDE_BY_SIDE, N3dsPlacer.place(BOTH_SCREENS, 2560, 1080, false, false).used)
    }

    @Test
    fun `whole scales from 3x up`() {
        val big = N3dsPlacer.place(STACKED, 3840, 2160, false, false)
        assertEquals(1600, big.top.w)
        assertEquals(960, big.top.h)
        assertEquals(1280, big.touch.w)
    }

    @Test
    fun `wings and touch in wing on 16 by 9 and 16 by 10`() {
        for (oh in listOf(1080, 1200)) {
            val wings = N3dsPlacer.place(WINGS, 1920, oh, false, false)
            assertEquals(WINGS, wings.used)
            assertEquals(1600, wings.top.w)
            assertEquals(160, wings.top.x)
            assertEquals(160, wings.facts.w)
            val wing = N3dsPlacer.place(TOUCH_IN_WING, 1920, oh, false, false)
            assertEquals(TOUCH_IN_WING, wing.used)
            assertEquals(1200, wing.top.w)
            assertEquals(360, wing.touch.w)
            assertEquals(1560, wing.touch.x)
            assertEquals(wing.top.bottom, wing.touch.bottom)
            assertEquals(wing.touch.y, wing.facts.h)
        }
    }

    @Test
    fun `touch in wing grows over the dimmed game when wanted`() {
        val grown = N3dsPlacer.place(TOUCH_IN_WING, 1920, 1200, false, true)
        assertTrue(grown.touchFloats && grown.touch.w > 360 && abs(grown.touch.x * 2 + grown.touch.w - 1920) <= 1)
        assertEquals(1200, grown.top.w)
        assertTrue(grown.party.shown)
    }

    @Test
    fun `beside the game on 1920 x 1200`() {
        val b = N3dsPlacer.place(TOUCH_IN_WING, 1920, 1200, false, true, growBeside = true)
        assertFalse(b.touchFloats)
        assertEquals(N3dsBox(160, b.top.y, 1080, b.top.h), b.top)
        assertEquals(1240, b.touch.x)
        assertEquals(680, b.touch.w)
        assertEquals(510, b.touch.h)
        assertTrue(abs((b.top.y + b.top.h / 2) - (b.touch.y + b.touch.h / 2)) <= 1)
        assertFalse(b.facts.shown)
    }

    @Test
    fun `wing room`() {
        for (oh in listOf(1080, 1200)) {
            for (room in listOf(N3dsWingRoom.GAME_FIRST, N3dsWingRoom.AUTO)) {
                val g = N3dsPlacer.place(TOUCH_IN_WING, 1920, oh, false, false, room = room)
                assertEquals(TOUCH_IN_WING, g.used)
                assertEquals(1600, g.top.w)
                assertEquals(160, g.top.x)
                assertEquals(160, g.touch.w)
                assertEquals(1760, g.touch.x)
                val grown = N3dsPlacer.place(TOUCH_IN_WING, 1920, oh, false, true, growBeside = true, room = room)
                assertTrue(!grown.touchFloats && grown.touch.w > 160 && !grown.top.overlaps(grown.touch))
            }
            assertEquals(1200, N3dsPlacer.place(TOUCH_IN_WING, 1920, oh, false, false, room = N3dsWingRoom.BALANCED).top.w)
        }
        // AUTO on a 4:3 screen: GAME FIRST's top screen would be short of four fifths of the height, so BALANCED.
        assertEquals(
            N3dsPlacer.place(TOUCH_IN_WING, 1024, 768, false, false, room = N3dsWingRoom.BALANCED).top.w,
            N3dsPlacer.place(TOUCH_IN_WING, 1024, 768, false, false, room = N3dsWingRoom.AUTO).top.w,
        )
    }

    @Test
    fun `no room for wings falls back`() {
        assertEquals(PICTURE_IN_PICTURE, N3dsPlacer.place(TOUCH_IN_WING, 800, 1280, false, false).used)
        assertEquals(ONE_SCREEN, N3dsPlacer.place(WINGS, 800, 1280, false, false).used)
        val none = N3dsPlacer.place(BOTH_SCREENS, 0, 0, false, false)
        assertFalse(none.top.shown || none.touch.shown)
    }

    @Test
    fun `the layouts step round both ways and keep the desktop's numbers`() {
        assertEquals(BOTH_SCREENS, WINGS.step(1))
        assertEquals(WINGS, BOTH_SCREENS.step(-1))
        assertEquals(ONE_SCREEN, BOTH_SCREENS.step(1))
        assertEquals((0..7).toList(), N3dsScreenLayout.entries.map { it.id })
        assertEquals(N3dsScreenLayout.DEFAULT, N3dsScreenLayout.of(99))
        assertEquals(WINGS, N3dsScreenLayout.of(7))
    }

    @Test
    fun `one screen's side panel in a TV's bars`() {
        val tv = N3dsPlacer.place(ONE_SCREEN, 1920, 1080, false, false)
        assertTrue(tv.side.shown && tv.side.x >= tv.top.right && tv.side.right <= 1920)
        assertTrue(tv.side.w >= TOUCH_W / 2 && abs(tv.side.w * 3 - tv.side.h * 4) <= 4)
        assertTrue(tv.side.bottom == tv.top.bottom && !tv.touch.shown)
        assertTrue(N3dsPlacer.place(ONE_SCREEN, 1920, 1200, false, false).side.shown)
        assertTrue(N3dsPlacer.place(ONE_SCREEN, 2560, 1080, false, false).side.w > tv.side.w)
        assertFalse(N3dsPlacer.place(ONE_SCREEN, 1920, 1080, false, true).side.shown)
        assertFalse(N3dsPlacer.place(ONE_SCREEN, 1920, 1080, true, false).side.shown)
        assertFalse(N3dsPlacer.place(ONE_SCREEN, 1600, 960, false, false).side.shown)
        assertFalse(N3dsPlacer.place(PICTURE_IN_PICTURE, 1920, 1080, false, false).side.shown)
    }

    @Test
    fun `touch screen a tap toggles, a hold peeks`() {
        val k = N3dsTouchPeek()
        var isIn = k.press(1000, false)
        assertTrue(isIn && k.release(1050, isIn))
        isIn = k.press(2000, isIn)
        assertTrue(!isIn && !k.release(2030, isIn))
        isIn = k.press(3000, false)
        assertTrue(isIn && !k.release(3000 + N3dsTouchPeek.HOLD_MS, isIn))
        isIn = k.press(4000, true)
        assertTrue(!isIn && !k.release(4000 + 2 * N3dsTouchPeek.HOLD_MS, isIn))
        assertTrue(k.release(5000, true))
    }

    @Test
    fun `side by side on a TV keeps both readable`() {
        val both = N3dsPlacer.place(SIDE_BY_SIDE, 1920, 1080, false, false)
        assertTrue(both.top.shown && both.touch.shown && both.top.y == both.touch.y && both.top.h == both.touch.h)
        assertTrue(both.top.right <= both.touch.x && both.touch.right <= 1920 && both.top.h >= 600)
        assertNotNull(N3dsPlacer.touchAt(both.touch, both.touch.x, both.touch.y, false))
    }
}

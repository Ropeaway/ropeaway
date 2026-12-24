package com.pokedaisy.app.companion

import kotlin.math.abs
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** DS LAYOUT's geometry on the screens it meets: inside the area, at 4:3, the two-screen ones never overlapping. */
class DsLayoutsTest {

    /** Sideways screens: the RP6 / Thor's 16:9, a 20:9 phone, the RG DS's 4:3, a 3:2 tablet, and a tiny miniature. */
    private val areas = listOf(1920 to 1080, 2400 to 1080, 640 to 480, 1800 to 1200, 46 to 25)

    private fun near43(b: DsBox) = abs(b.width * 3 - b.height * 4) <= 8   // each edge rounded to a whole pixel

    private fun inside(b: DsBox, w: Int, h: Int) = b.left >= 0 && b.top >= 0 && b.right <= w && b.bottom <= h

    private fun overlap(a: DsBox, b: DsBox) = a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom

    @Test
    fun everyLayoutFitsAndKeepsItsShape() {
        for ((w, h) in areas) for (layout in DsLayout.entries) for (fill in listOf(false, true)) {
            val a = DsLayouts.arrange(layout, w, h, fill)
            val what = "$layout ${w}x$h fill=$fill"
            assertTrue("$what: game outside", inside(a.top, w, h))
            a.touch?.let { assertTrue("$what: touch screen outside", inside(it, w, h)) }
            val gameAlone = layout == DsLayout.ONE_SCREEN || layout == DsLayout.PICTURE_IN_PICTURE ||
                (layout == DsLayout.WINGS && a.panels.isEmpty())
            if (!gameAlone || !fill) assertTrue("$what: game not 4:3 (${a.top})", near43(a.top))
            a.touch?.let { assertTrue("$what: touch screen not 4:3 ($it)", near43(it)) }
            if (!gameAlone && a.touch != null) assertTrue("$what: the screens overlap", !overlap(a.top, a.touch!!))
            // The companion's panels and the touch screen's halves: inside, clear of the game and the touch screen.
            for (b in a.panels + a.halves) {
                assertTrue("$what: wing $b outside", inside(b, w, h))
                assertTrue("$what: wing $b over the game", !overlap(b, a.top))
                a.touch?.let { assertTrue("$what: wing $b over the touch screen", !overlap(b, it)) }
            }
        }
    }

    @Test
    fun oneScreenFillsOrFitsAndFloatsTheTouchScreen() {
        val full = DsLayouts.arrange(DsLayout.ONE_SCREEN, 1920, 1080, fill = true)
        assertEquals(DsBox(0, 0, 1920, 1080), full.top)
        assertNull(full.touch)
        // ORIGINAL: the DS's 4:3 at the full height, centred - the backdrop beside it.
        assertEquals(DsBox(240, 0, 1680, 1080), DsLayouts.arrange(DsLayout.ONE_SCREEN, 1920, 1080, fill = false).top)
        assertTrue(DsLayout.ONE_SCREEN.floats && DsLayout.PICTURE_IN_PICTURE.floats && DsLayout.WINGS.floats)
        assertTrue(DsLayout.entries.filter { it.floats }.size == 3)
    }

    @Test
    fun largeAndSmallSitAsADs() {
        // 16:9: the game at the full height, the touch screen a third of its width beside it, level with its bottom.
        val a = DsLayouts.arrange(DsLayout.LARGE_SMALL, 1920, 1080, fill = false)
        assertEquals(1080, a.top.height)
        val t = a.touch!!
        assertEquals(a.top.right, t.left)
        assertEquals(a.top.bottom, t.bottom)
        assertEquals(480, t.width)
    }

    @Test
    fun sideBySideMeetsAndPipSitsBottomRight() {
        // Edge to edge (the user's call: no gap between them).
        val s = DsLayouts.arrange(DsLayout.SIDE_BY_SIDE, 1920, 1080, fill = false)
        assertEquals(s.top.right, s.touch!!.left)
        // The games put a new area's name top left: the inset is bottom right, a margin in.
        val p = DsLayouts.arrange(DsLayout.PICTURE_IN_PICTURE, 1920, 1080, fill = true).touch!!
        assertEquals(1920 - p.right, 1080 - p.bottom)
        assertTrue(p.left > 960 && p.top > 540)
    }

    @Test
    fun touchInWingCentresTheGameAndGrowsBesideIt() {
        // The Y700's 2560 x 1600 and a 16:9 screen: the game centred with a quarter of its width each side, the touch
        // screen filling the right wing, level with the game's bottom.
        for ((w, h) in listOf(2560 to 1600, 1920 to 1080, 2400 to 1080)) {
            val a = DsLayouts.arrange(DsLayout.TOUCH_IN_WING, w, h, fill = false)
            val t = a.touch!!
            assertTrue("${w}x$h: not centred", kotlin.math.abs(a.top.left + a.top.right - w) <= 1)
            assertTrue("${w}x$h: wings too narrow", a.top.left * 4 >= a.top.width - 4)
            assertEquals(a.top.right, t.left)
            assertEquals(a.top.bottom, t.bottom)
            assertTrue(t.right <= w)
            // Grown beside: the game a tenth smaller, the touch screen larger beside it, both in view, one middle line.
            val g = DsLayouts.arrange(DsLayout.TOUCH_IN_WING, w, h, fill = false, grownBeside = true)
            val gt = g.touch!!
            assertTrue("${w}x$h: game ${g.top}", kotlin.math.abs(g.top.width - a.top.width * 9 / 10) <= 2)
            assertTrue("${w}x$h: touch not larger", gt.width > t.width)
            assertTrue(g.top.right <= gt.left && g.top.left >= 0 && gt.right <= w && gt.top >= 0 && gt.bottom <= h)
            assertTrue(kotlin.math.abs((g.top.top + g.top.bottom) - (gt.top + gt.bottom)) <= 2)
        }
        val y700 = DsLayouts.arrange(DsLayout.TOUCH_IN_WING, 2560, 1600, fill = false)
        assertTrue(kotlin.math.abs(y700.top.width - 1707) <= 1)
        assertTrue(!DsLayout.TOUCH_IN_WING.floats)
    }

    @Test
    fun unfollowedGamesKeepTheTouchScreenInSight() {
        assertEquals(DsLayout.PICTURE_IN_PICTURE, DsLayout.ONE_SCREEN.forGame(followed = false))
        assertEquals(DsLayout.ONE_SCREEN, DsLayout.ONE_SCREEN.forGame(followed = true))
        assertEquals(DsLayout.STACKED, DsLayout.STACKED.forGame(followed = false))
        for (code in listOf("IPKE", "IPGE", "CPUE", "IRBO", "IRAO", "IREO", "IRDO", "IMWE", "IPKF", "IPGF", "CPUF", "IRBF", "IRAF")) {
            assertTrue(code, DsLayout.followed(code))
        }
        // German HeartGold / SoulSilver are followed since their menu functions were found (2026-11-07).
        for (code in listOf("IPKD", "IPGD")) assertTrue(code, DsLayout.followed(code))
    }

    /** ONE SCREEN in a game that isn't followed: the small screen beside the picture where there's room, covering none of
     * it (the desktop's test_layout.cpp). */
    @Test
    fun theSmallScreenStandsBesideThePicture() {
        for ((w, h) in listOf(1920 to 1080, 1920 to 1200, 1280 to 720, 1280 to 800, 2400 to 1080)) for (left in listOf(false, true)) {
            val a = DsLayouts.beside(DsLayouts.arrange(DsLayout.PICTURE_IN_PICTURE, w, h, fill = false), w, left)
            val t = a.touch!!
            assertTrue("${w}x$h", if (left) t.right <= a.top.left else t.left >= a.top.right)
            assertTrue("${w}x$h", t.left >= 0 && t.right <= w && a.top.left >= 0 && a.top.right <= w && t.bottom == a.top.bottom)
            // (On 16:10 it's a fiftieth smaller at most.)
            val alone = DsLayouts.arrange(DsLayout.ONE_SCREEN, w, h, fill = false).top.width
            assertTrue("${w}x$h", a.top.width <= alone && a.top.width >= alone * 98 / 100 && t.width >= a.top.width * 15 / 100)
        }
        val narrow = DsLayouts.arrange(DsLayout.PICTURE_IN_PICTURE, 1024, 768, fill = false)
        assertEquals(narrow, DsLayouts.beside(narrow, 1024, false))
        assertTrue(DsLayout.battlesFollowed("ADAE") && DsLayout.battlesFollowed("APAE") && !DsLayout.battlesFollowed("IPKE"))
    }
}

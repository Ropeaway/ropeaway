package com.pokedaisy.app.n3ds

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import kotlin.math.abs

/**
 * ONE SCREEN's 3DS battle strip and X menu ([N3dsStrip]): the desktop's test_strip.cpp, case for case. Each screen found
 * by its own dots and no other's, a battle's strip inside the top screen's foot and clear of the HP box, a menu's column
 * at its right edge, every piece its own shape, a tap on each landing on its button; X / Y's pages by their grey bar.
 */
class N3dsStripTest {
    private val sizes = listOf(1920 to 1080, 1280 to 720, 1920 to 1200, 1280 to 800, 2560 to 1600, 1024 to 768, 800 to 480, 2400 to 1080)

    private fun painted(sc: N3dsStrip.Screen, scale: Int): IntArray {
        val w = N3dsPlacer.TOUCH_W * scale
        val px = IntArray(w * N3dsPlacer.TOUCH_H * scale) { 0xFF404040.toInt() }
        for (d in sc.dots) px[d.y * scale * w + d.x * scale] = 0xFF000000.toInt() or d.rgb
        return px
    }

    private fun overlaps(a: N3dsBox, b: N3dsBox) = a.x < b.right && b.x < a.right && a.y < b.bottom && b.y < a.bottom

    private fun check(g: N3dsStrip.Game) {
        for (scale in 1..3) for ((s, sc) in g.screens.withIndex()) {
            assertEquals(s, N3dsStrip.detect(g, painted(sc, scale), N3dsPlacer.TOUCH_W * scale, N3dsPlacer.TOUCH_H * scale))
        }
        val grey = IntArray(N3dsPlacer.TOUCH_W * N3dsPlacer.TOUCH_H) { 0xFF404040.toInt() }
        assertEquals(-1, N3dsStrip.detect(g, grey, N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H))
        assertEquals(-1, N3dsStrip.detect(null, grey, N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H))
        for ((ow, oh) in sizes) for ((s, sc) in g.screens.withIndex()) {
            val top = N3dsPlacer.place(N3dsScreenLayout.ONE_SCREEN, ow, oh, swapped = false, touchWanted = false).top
            val l = N3dsStrip.place(g, s, top, ow)
            assertTrue("${sc.name} at $ow x $oh", l.shown)
            assertEquals(!sc.menu, N3dsStrip.battle(g, s))
            if (sc.menu) checkMenu(g, s, l, top) else {
                assertTrue(l.band.x >= top.x + (top.w * N3dsStrip.CLEAR_LEFT).toInt() && l.band.right <= top.right)
                if (sc.cluster) {  // cut to shape: one cluster at the bottom right, inside the top screen
                    assertTrue(l.band.y >= top.y && l.band.bottom <= top.bottom)
                    assertTrue(l.band.w <= top.w * N3dsStrip.CLUSTER_W + 2 && l.band.h <= top.h * N3dsStrip.CLUSTER_H + 2)
                } else {
                    assertTrue(l.band.bottom == top.bottom && l.band.h <= top.h * N3dsStrip.MAX_H / N3dsPlacer.TOP_H + 2)
                }
                for ((i, b) in l.placed.withIndex()) {
                    val p = sc.pieces[i]
                    assertTrue(b.shown && b.x >= l.band.x && b.right <= l.band.right && b.y >= l.band.y && b.bottom <= l.band.bottom)
                    assertTrue("keeps its shape", abs(b.w * p.h - b.h * p.w) <= p.w + p.h)
                    for (j in 0 until i) assertFalse(overlaps(b, l.placed[j]))
                    val t = N3dsStrip.tap(g, l, b.x + b.w / 2, b.y + b.h / 2)
                    assertNotNull(t)
                    assertEquals(p.opensTouch, t!!.opensTouch)
                    assertTrue(t.x >= p.x && t.x < p.x + p.w && t.y >= p.y && t.y < p.y + p.h)
                }
            }
            assertNull(N3dsStrip.tap(g, l, 1, 1))
        }
        assertFalse(N3dsStrip.place(g, 0, N3dsBox.NONE, 1920).shown)
        // BAG and POKEMON open touch-screen pages; FIGHT, RUN, the moves and the X menu don't.
        val cmd = g.screens[0].pieces
        assertTrue(cmd[1].opensTouch && cmd[3].opensTouch && !cmd[0].opensTouch)
        for (s in 1 until g.screens.size) assertTrue(g.screens[s].pieces.none { it.opensTouch })
    }

    private fun checkMenu(g: N3dsStrip.Game, s: Int, l: N3dsStrip.Layout, top: N3dsBox) {
        val sc = g.screens[s]
        assertTrue(l.band.x >= top.x && l.band.right <= top.right && l.band.y >= top.y && l.band.bottom <= top.bottom)
        assertTrue(top.right - l.band.right <= top.h / 20 + 1)
        assertTrue(l.band.h <= top.h * N3dsStrip.MENU_H + 2 && l.band.w <= top.w * N3dsStrip.MENU_W + 2)
        val k = l.placed[0].h.toDouble() / sc.pieces[0].h
        for ((i, b) in l.placed.withIndex()) {
            val p = sc.pieces[i]
            assertTrue(b.shown && b.x >= l.band.x && b.right <= l.band.right && b.y >= l.band.y && b.bottom <= l.band.bottom)
            assertTrue(abs(b.w - p.w * k) <= 2 && abs(b.h - p.h * k) <= 2)
            for (j in 0 until i) {
                assertFalse(overlaps(b, l.placed[j]))
                if (sc.pieces[j].row < p.row) assertTrue(l.placed[j].y < b.y)
            }
            val t = N3dsStrip.tap(g, l, b.x + b.w / 2, b.y + b.h / 2)!!
            assertFalse(t.opensTouch)
            assertTrue(t.x >= p.x && t.x < p.x + p.w && t.y >= p.y && t.y < p.y + p.h)
        }
    }

    @Test
    fun gamesAndScreens() {
        val oras = N3dsStrip.gameFor(N3dsCart.POKEMON_AS_USA)
        assertTrue(oras != null && N3dsStrip.gameFor(N3dsCart.POKEMON_OR_USA) === oras)
        val xy = N3dsStrip.gameFor(N3dsCart.POKEMON_X_USA)
        assertTrue(xy != null && N3dsStrip.gameFor(N3dsCart.POKEMON_Y_USA) === xy && xy !== oras)
        assertNull(N3dsStrip.gameFor(N3dsCart.POKEMON_UM_USA))
        assertTrue(N3dsStrip.gameFor(N3dsCart.POKEMON_RISING_RUBY) === oras && N3dsStrip.gameFor(N3dsCart.POKEMON_SINKING_SAPPHIRE) === oras)
        assertTrue(N3dsStrip.gameFor(N3dsCart.POKEMON_X_LEGACY) === xy && N3dsStrip.gameFor(N3dsCart.POKEMON_Y_LEGACY) === xy)
        check(oras!!)
        check(xy!!)
        // Each game's screens are its own.
        for (sc in xy.screens) assertEquals(-1, N3dsStrip.detect(oras, painted(sc, 1), N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H))
        for (sc in oras.screens) assertEquals(-1, N3dsStrip.detect(xy, painted(sc, 1), N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H))
    }

    @Test
    fun pages() {
        val xy = N3dsStrip.XY
        for (scale in 1..2) {
            val w = N3dsPlacer.TOUCH_W * scale
            val h = N3dsPlacer.TOUCH_H * scale
            fun foot(bar: Int, fromX: Int = 0) = IntArray(w * h) { 0xFF0B1F4D.toInt() }.also { px ->
                for (y in 230 * scale until h) for (x in fromX * scale until w) px[y * w + x] = bar
            }
            // Lit, a little lighter, or dimmed under a question.
            for (bar in listOf(0xFFC9C9C9, 0xFFE6E6E8, 0xFF525254)) {
                assertTrue(N3dsStrip.page(xy, foot(bar.toInt()), w, h))
                assertFalse(N3dsStrip.page(null, foot(bar.toInt()), w, h))
            }
            assertFalse(N3dsStrip.page(xy, IntArray(w * h) { 0xFF0B1F4D.toInt() }, w, h))  // the field's dark foot
            assertFalse(N3dsStrip.page(xy, foot(0xFFC9C9C9.toInt(), 310), w, h))  // grey only at the corner: a button
        }
        // The bar's twelve points as read on X (2026-12-24): the party and the bag are pages; the CONTINUE screen's warm
        // floor, the title's art and that art dimmed as it fades aren't.
        val xs = intArrayOf(4, 30, 60, 90, 120, 150, 180, 210, 240, 270, 300, 316)
        for ((at, page) in listOf(
            intArrayOf(0xD0D0D0, 0x686868, 0x868686, 0x7A7A7A, 0x686868, 0xD0D0D0,
                0xD0D0D0, 0xD0D0D0, 0xD0D0D0, 0xCECECE, 0xA1A1A1, 0xCBCBCB) to true,
            intArrayOf(0x9F9F77, 0x91916B, 0x7C7C5C, 0x6E6E4F, 0x626247, 0x5F5F40,
                0x8D8D8D, 0xD0D0D0, 0xD0D0D0, 0xCECECE, 0x747474, 0xCBCBCB) to true,
            intArrayOf(0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1,
                0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1, 0xE8E5E1) to false,
            intArrayOf(0xD2D9CB, 0xD3DCC4, 0xDDE6D1, 0xDFE7D0, 0xECF4D1, 0xD6ECD9,
                0xABBDE2, 0xC8D0C0, 0xC6D0BC, 0xC9CDB7, 0xCCD2C2, 0xD1D6C7) to false,
            intArrayOf(0x697160, 0x626A58, 0x656B5B, 0x1F1F22, 0x4E4A47, 0x161718,
                0x6A6F6D, 0x6C6B63, 0x5B634B, 0x505A40, 0x505746, 0x5A6151) to false,
        )) {
            val px = IntArray(N3dsPlacer.TOUCH_W * N3dsPlacer.TOUCH_H) { 0xFF0B1F4D.toInt() }
            for (i in xs.indices) px[238 * N3dsPlacer.TOUCH_W + xs[i]] = 0xFF000000.toInt() or at[i]
            assertEquals(page, N3dsStrip.page(xy, px, N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H))
        }
        // Omega Ruby / Alpha Sapphire's: the dark teal bar, or the pale one under a question; not X / Y's grey, nor the
        // field's grey foot (AreaNav's).
        for (scale in 1..2) {
            val w = N3dsPlacer.TOUCH_W * scale
            val h = N3dsPlacer.TOUCH_H * scale
            fun foot(bar: Long) = IntArray(w * h) { 0xFF5C5C5C.toInt() }.also { px ->
                for (y in 230 * scale until h) for (x in 0 until w) px[y * w + x] = bar.toInt()
            }
            for (bar in listOf(0xFF224F44, 0xFFA6B6B3)) {
                assertTrue(N3dsStrip.page(N3dsStrip.ORAS, foot(bar), w, h))
                assertFalse(N3dsStrip.page(xy, foot(bar), w, h))
            }
            for (bar in listOf(0xFF5E5E60, 0xFFC9C9C9, 0xFF0B1F4D)) assertFalse(N3dsStrip.page(N3dsStrip.ORAS, foot(bar), w, h))
        }
        val grey = IntArray(N3dsPlacer.TOUCH_W * N3dsPlacer.TOUCH_H) { 0xFFC9C9C9.toInt() }
        assertTrue(N3dsStrip.page(xy, grey, N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H))
        assertFalse(N3dsStrip.page(xy, grey, N3dsPlacer.TOUCH_W - 1, N3dsPlacer.TOUCH_H))
    }

    /** The same numbers as the desktop's strip at 1920 x 1200 (test_strip.cpp prints them). */
    @Test
    fun sameAsDesktop() {
        val top = N3dsPlacer.place(N3dsScreenLayout.ONE_SCREEN, 1920, 1200, swapped = false, touchWanted = false).top
        assertEquals(N3dsBox(160, 120, 1600, 960), top)
        val xm = N3dsStrip.place(N3dsStrip.XY, 2, top, 1920)
        assertEquals(N3dsBox(1322, 193, 422, 814), xm.band)
        assertEquals(N3dsBox(1322, 193, 422, 108), xm.placed[0])
        assertEquals(N3dsBox(1484, 937, 97, 70), xm.placed[6])
        val cmd = N3dsStrip.place(N3dsStrip.ORAS, 0, top, 1920)
        assertEquals(N3dsBox(1248, 724, 480, 324), cmd.band)
        assertEquals(N3dsBox(1248, 733, 480, 315), N3dsStrip.place(N3dsStrip.XY, 0, top, 1920).band)
        assertEquals(N3dsBox(704, 824, 1056, 256), N3dsStrip.place(N3dsStrip.XY, 1, top, 1920).band)
    }

    /** Exact outlines: the same cut whatever is behind the buttons, light or dark; the corners go. */
    @Test
    fun cutOnAnyBackground() {
        val w = N3dsPlacer.TOUCH_W
        val h = N3dsPlacer.TOUCH_H
        for (sc in N3dsStrip.XY.screens + N3dsStrip.ORAS.screens) {
            assertEquals(if (sc.menu) 0 else sc.pieces.size, sc.shapes.size)
            for ((i, e) in sc.shapes.withIndex()) {
                val p = sc.pieces[i]
                assertTrue(e.holds(p.x + p.w / 2, p.y + p.h / 2))
                if (!sc.cluster) for (y in 0 until h) for (x in 0 until w)
                    assertTrue(!e.holds(x, y) || (x >= p.x && x < p.x + p.w && y >= p.y && y < p.y + p.h))
            }
            if (sc.menu) assertNull(N3dsStrip.mask(sc, IntArray(w * h), w, h))
            if (sc.menu || sc.shapes[0].loose) continue
            val a = N3dsStrip.mask(sc, IntArray(w * h) { 0xFFE9E9E9.toInt() }, w, h)!!
            assertTrue(a.contentEquals(N3dsStrip.mask(sc, IntArray(w * h) { 0xFF4C4C4C.toInt() }, w, h)))
            val p = sc.pieces[0]
            assertTrue(a[(p.y + p.h / 2) * w + p.x + p.w / 2])
            assertFalse(a[p.y * w + p.x + p.w - 1])
        }
    }

    /** What was left round BAG, RUN and POKEMON in Alpha Sapphire (2026-12-24): coloured bricks and the black bar. */
    @Test
    fun noBricksRoundOrasButtons() {
        val w = N3dsPlacer.TOUCH_W
        val sc = N3dsStrip.ORAS.screens[0]
        val px = IntArray(w * N3dsPlacer.TOUCH_H) { if (it < 228 * w) 0xFFE4A998.toInt() else 0xFF020404.toInt() }
        val m = N3dsStrip.mask(sc, px, w, N3dsPlacer.TOUCH_H)!!
        for ((x, y) in listOf(69 to 187, 105 to 212, 192 to 204, 201 to 208, 98 to 231, 125 to 237, 215 to 235)) assertFalse(m[y * w + x])
        for (p in sc.pieces.drop(1)) assertTrue(m[(p.y + p.h / 2) * w + p.x + p.w / 2])
    }

    /** A loose cut: a button drawn on the light grey background, ringed dark, comes out whole; the grey round it doesn't. */
    @Test
    fun cutToShape() {
        for (g in listOf(N3dsStrip.ORAS)) {
            val sc = g.screens[0]
            val e = sc.shapes[0]
            val w = N3dsPlacer.TOUCH_W
            val px = IntArray(w * N3dsPlacer.TOUCH_H) { 0xFFC8C8C8.toInt() }
            for (y in 0 until N3dsPlacer.TOUCH_H) for (x in 0 until w) {
                val dx = (x + 0.5 - e.cx) / (e.rx - 12.0)
                val dy = (y + 0.5 - e.cy) / (e.ry - 12.0)
                val d = dx * dx + dy * dy
                if (d <= 1) px[y * w + x] = if (d <= 0.8) 0xFFE03020.toInt() else 0xFF303030.toInt()
            }
            val m = N3dsStrip.mask(sc, px, w, N3dsPlacer.TOUCH_H)!!
            assertTrue(m[e.cy * w + e.cx])
            assertFalse(m[e.cy * w + e.cx + e.rx - 4])
            assertFalse(m[2 * w + 2])
            px[e.cy * w + e.cx + e.rx - 5] = 0xFF202020.toInt()  // a dark speck apart from the button goes too
            assertTrue(m.contentEquals(N3dsStrip.mask(sc, px, w, N3dsPlacer.TOUCH_H)))
        }
    }
}

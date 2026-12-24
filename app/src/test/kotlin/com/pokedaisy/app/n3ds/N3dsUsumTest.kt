package com.pokedaisy.app.n3ds

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import kotlin.math.abs

/**
 * Ultra Sun / Ultra Moon's ONE SCREEN pieces ([N3dsUsum]): the desktop's test_usum.cpp cases on drawn touch screens,
 * and the pieces of each scene where the desktop puts them (numbers from n3ds_usum.h at a 1600 x 960 top screen).
 */
class N3dsUsumTest {
    private class Canvas(val scale: Int) {
        val w = N3dsPlacer.TOUCH_W * scale
        val h = N3dsPlacer.TOUCH_H * scale
        val px = IntArray(w * h) { 0xFF101010.toInt() }
        fun put(x: Int, y: Int, r: Int, g: Int, b: Int) {
            for (dy in 0 until scale) for (dx in 0 until scale) px[(y * scale + dy) * w + x * scale + dx] = 0xFF000000.toInt() or (r shl 16) or (g shl 8) or b
        }
        fun pts(p: List<N3dsUsum.Pt>, dy: Int = 0) = p.forEach { put(it.x, it.y + dy, it.r, it.g, it.b) }
        fun rect(x0: Int, y0: Int, x1: Int, y1: Int, r: Int, g: Int, b: Int) { for (y in y0 until y1) for (x in x0 until x1) put(x, y, r, g, b) }
        val frame get() = N3dsUsum.Frame(px, w, h)
        fun read(sm: Boolean = false) = N3dsUsum.readScene(frame, sm)
    }

    @Test fun titles() {
        assertTrue(N3dsUsum.isUsum(0x00040000001B5000L))
        assertTrue(N3dsUsum.isUsum(0x00040000001B5100L))
        assertFalse(N3dsUsum.isUsum(0x000400000011C500L))
        assertTrue(N3dsUsum.isUsum(N3dsCart.POKEMON_PRISMATIC_MOON))
        assertTrue(N3dsUsum.isSm(N3dsCart.POKEMON_SUN_USA) && N3dsUsum.isSm(N3dsCart.POKEMON_MOON_USA))
        assertFalse(N3dsUsum.isSm(N3dsCart.POKEMON_UM_USA))
    }

    @Test fun scenes() {
        for (sc in 1..3) {
            assertFalse(Canvas(sc).read().battle)
            val c = Canvas(sc)
            c.pts(N3dsUsum.PT_ARENA)
            c.rect(262, 36, 316, 76, 234, 63, 5)
            c.rect(262, 130, 316, 200, 234, 63, 5)
            c.rect(5, 135, 55, 175, 246, 200, 54)
            c.pts(N3dsUsum.PT_RUN)
            var s = c.read()
            assertEquals(N3dsUsum.State.CMD, s.state)
            assertTrue(s.bag && s.run && !s.back)
            val m = Canvas(sc)
            m.pts(N3dsUsum.PT_ARENA_DIM)
            m.pts(N3dsUsum.PT_BACK)
            for (b in 0 until 3) m.pts(N3dsUsum.PT_ICIRC, 50 * (b - 1))
            s = m.read()
            assertEquals(N3dsUsum.State.MOVES, s.state)
            assertTrue(s.bars[0] && s.bars[2] && !s.bars[3])
            val z = Canvas(sc)
            z.pts(N3dsUsum.PT_ARENA_DIM)
            z.pts(N3dsUsum.PT_BACK)
            for (i in 0 until 4) z.pts(N3dsUsum.PT_HEX[i])
            z.rect(100, 182, 300, 214, 240, 200, 60)
            s = z.read()
            assertEquals(N3dsUsum.State.ZMOVE, s.state)
            assertTrue(s.gold[3] && !s.gold[0])
            // It stands in its own move's place, not always the last one's.
            val z2 = Canvas(sc)
            z2.pts(N3dsUsum.PT_ARENA_DIM)
            z2.pts(N3dsUsum.PT_BACK)
            for (i in 0 until 4) z2.pts(N3dsUsum.PT_HEX[i])
            z2.rect(60, 75, 320, 123, 240, 200, 60)
            s = z2.read()
            assertEquals(N3dsUsum.State.ZMOVE, s.state)
            assertTrue(s.gold[1] && !s.gold[3])
            assertEquals(1, s.sel)
            // Ultra Sun and Ultra Moon's cursor: the command under it pulses brighter. BAG at its palest is still BAG.
            assertEquals(-1, c.read().sel)
            c.rect(5, 135, 55, 175, 250, 240, 150)
            s = c.read()
            assertTrue(s.bag && s.run)
            assertEquals(2, s.sel)
            c.rect(5, 135, 55, 175, 246, 200, 54)
            c.rect(262, 130, 316, 160, 240, 110, 30)
            assertEquals(0, c.read().sel)
            c.rect(262, 130, 316, 160, 234, 63, 5)
            // Sun and Moon's: the red arrow at POKEMON's inner end.
            c.rect(64, 63, 78, 75, 238, 0, 0)
            assertEquals(1, c.read().sel)
            val y = Canvas(sc)
            y.pts(N3dsUsum.PT_ARENA_DIM)
            y.pts(N3dsUsum.PT_YESNO)
            assertEquals(N3dsUsum.State.YESNO, y.read().state)
            // A page: the back button alone.
            val p = Canvas(sc)
            p.pts(N3dsUsum.PT_BACK)
            assertEquals(N3dsUsum.Page.PAGE, N3dsUsum.readPage(p.frame))
            assertEquals(N3dsUsum.Page.NONE, N3dsUsum.readPage(Canvas(sc).frame))
        }
    }

    /** Sun / Moon: its own arena and olive BAG, and a save question that isn't a move's details. */
    @Test fun sunScenes() {
        val c = Canvas(1)
        c.pts(N3dsUsum.PT_ARENA_SM)
        c.rect(262, 36, 316, 76, 230, 40, 40)
        c.rect(262, 160, 316, 200, 230, 40, 40)
        c.rect(5, 135, 55, 175, 222, 210, 60)
        c.pts(N3dsUsum.PT_RUN)
        var s = c.read(true)
        assertEquals(N3dsUsum.State.CMD, s.state)
        assertTrue(s.sm && s.bag && s.run)
        assertFalse(c.read().battle)
        val m = Canvas(1)
        m.pts(N3dsUsum.PT_ARENA_DIM_SM)
        m.pts(N3dsUsum.PT_BACK)
        m.pts(N3dsUsum.PT_ICIRC, -50)
        s = m.read(true)
        assertEquals(N3dsUsum.State.MOVES, s.state)
        assertTrue(s.bars[0] && !s.bars[1])
        val q = Canvas(1)
        q.rect(0, 60, 320, 200, 255, 255, 255)
        assertEquals(N3dsUsum.State.MOVEINFO, q.read(true).state)
        q.rect(0, 5, 320, 40, 51, 43, 36)
        q.rect(0, 0, 320, 5, 163, 139, 106)
        assertFalse(q.read(true).battle)
        assertEquals(N3dsUsum.Page.MESSAGE, N3dsUsum.readPage(q.frame))
        val l = N3dsUsum.place(N3dsUsum.Scene(true).apply { state = N3dsUsum.State.CMD; bag = true; run = true }, top)
        near(1449.87f, l.pieces[0].x); near(681.67f, l.pieces[0].y)
        near(1449.87f, l.pieces[1].x); near(829.00f, l.pieces[1].y)
        near(1595.47f, l.pieces[2].x); near(679.07f, l.pieces[2].y)
        near(1451.60f, l.pieces[3].x); near(977.20f, l.pieces[3].y)
    }

    /** An X menu drawn the way the game draws it (test_usum.cpp's xmenu_canvas). */
    private fun xmenu(sc: Int, moon: Boolean, page: Int, sel: Int): Canvas {
        val c = Canvas(sc)
        c.rect(0, 0, 320, 240, if (moon) 90 else 235, 190, if (moon) 235 else 80)
        for (s in 0 until 6) {
            val x0 = N3dsUsum.XM_COLS[s % 2][0] + 20; val x1 = N3dsUsum.XM_COLS[s % 2][1] - 12
            val y0 = N3dsUsum.XM_ROWS[s / 2][0] + 6; val y1 = N3dsUsum.XM_ROWS[s / 2][1] - 6
            c.rect(x0, y0, x1, y1, 20, 30, 20)
            c.rect(x0 + 2, y0 + 2, x1 - 2, y1 - 2, 40, 200, 90)
            c.rect(x0 + 40, y0 + 8, x0 + 60, y1 - 8, 250, 250, 250)
            for (k in 0 until 6) c.rect(x0 + 10 + 12 * k, N3dsUsum.XM_ROWS[s / 2][2] + 4, x0 + 17 + 12 * k, N3dsUsum.XM_ROWS[s / 2][3] - 4, 40, 40, 50)
        }
        c.rect(136, 10, 152, 20, if (page != 0) 0 else 240, if (page != 0) 99 else 250, if (page != 0) 108 else 255)
        c.rect(164, 10, 180, 20, if (page != 0) 240 else 0, if (page != 0) 250 else 99, if (page != 0) 255 else 108)
        val ax = N3dsUsum.XM_COLS[sel % 2][0] + 14; val ay = N3dsUsum.XM_ROWS[sel / 2][0] + 16
        c.rect(ax, ay, ax + 12, ay + 12, 255, 120, 120)
        return c
    }

    @Test fun xMenu() {
        for (sc in 1..2) for (moon in listOf(true, false)) {
            val c = xmenu(sc, moon, 1, 3)
            val m = N3dsUsum.readXMenu(c.frame)
            assertTrue(m.up)
            assertEquals(1, m.page)
            assertEquals(3, m.sel)
            assertEquals(N3dsUsum.Page.NONE, N3dsUsum.readPage(c.frame))  // the menu isn't a page
            val art = N3dsUsum.xmenuArt(c.px, c.w, c.h, m)
            assertTrue(m.clean)
            assertTrue(art.any { it ushr 24 != 0 })
        }
        assertFalse(N3dsUsum.readXMenu(Canvas(1).frame).up)
    }

    /** Sun's X menu (test_usum.cpp's xmenu_canvas_sm): indigo edges, teal between the options, white letters. */
    @Test fun sunXMenu() {
        for (sc in 1..2) for (page in 0..1) {
            val c = Canvas(sc)
            c.rect(0, 0, 320, 240, 84, 101, 241)
            c.rect(0, 34, 320, 208, 7, 178, 204)
            c.rect(300, 34, 320, 208, 133, 244, 236)
            for (s in 0 until 6) {
                val rows = N3dsUsum.XM_ROWS_SM[s / 2]
                val x0 = if (s % 2 != 0) 179 else 33; val x1 = if (s % 2 != 0) 286 else 143
                val y0 = rows[0] + 5; val y1 = y0 + 28
                c.rect(x0, y0, x1, y1, 57, 57, 57)
                c.rect(x0 + 2, y0 + 2, x1 - 2, y1 - 2, 40, 200, 90)
                c.rect(x0 + 40, y0 - 2, x0 + 60, y1 - 4, 250, 250, 250)
                c.rect(x0 + 70, y0 + 8, x0 + 80, y0 + 18, 110, 192, 200)
                for (k in 0 until 6) c.rect(x0 + 10 + 12 * k, rows[2] + 4, x0 + 17 + 12 * k, rows[3] - 4, 255, 255, 255)
            }
            val a = if (page != 0) 20 else 255
            val b = 275 - a
            c.rect(140, 18, 149, 27, a, a, if (page != 0) 78 else 255)
            c.rect(168, 18, 177, 27, b, b, if (page != 0) 255 else 78)
            c.rect(150, 18, 156, 27, 40, 190, 60)
            val ay = N3dsUsum.XM_ROWS_SM[page * 2][0] + 14
            c.rect(35, ay, 45, ay + 8, 238, 0, 0)
            c.pts(N3dsUsum.PT_BACK)
            val m = N3dsUsum.readXMenu(c.frame, true)
            assertTrue(m.up)
            assertEquals(page, m.page)
            assertEquals(page * 4, m.sel)
            assertEquals(page == 1, m.news)
            assertFalse(N3dsUsum.readXMenu(c.frame).up)
            assertEquals(N3dsUsum.Page.NONE, N3dsUsum.readPage(c.frame, true))
            c.rect(86, 95, 88, 96, 43, 108, 100)
            val iy = N3dsUsum.XM_ROWS_SM[1][0] + 5 - 2  // darker teal joined to an icon's top edge
            c.rect(33 + 44, iy - 1, 33 + 48, iy, 48, 89, 76)
            val art = N3dsUsum.xmenuArt(c.px, c.w, c.h, m)
            assertTrue(m.clean)
            assertEquals(0, art[95 * sc * c.w + 86 * sc] ushr 24)  // a speck beside an icon goes
            assertEquals(0, art[(iy - 1) * sc * c.w + 78 * sc] ushr 24)  // and one on its edge
            assertEquals(0xFFFAFAFA.toInt(), art[iy * sc * c.w + 78 * sc])  // the icon under it stays
            fun at(x: Int, y: Int) = art[y * sc * c.w + x * sc]
            assertEquals(255, at(225, 42) ushr 24)
            assertEquals(255, at(254, 56) ushr 24)
            assertEquals(0, at(303, 56) ushr 24)
            assertEquals(0, at(303, 84) ushr 24)
            assertEquals(-1, at(46, 84))
            val l = N3dsUsum.placeXMenu(m, top)
            assertEquals(9, l.pieces.size)  // SAVE is an option, not a bar
            val p = l.pieces[0]  // a press on a label presses its pill
            assertEquals(56, N3dsUsum.tapXMenu(l, (p.x + p.w / 2).toInt(), (p.y + p.h - 3).toInt())!!.y)
        }
    }

    private val top = N3dsBox(160, 120, 1600, 960)

    private fun near(e: Float, a: Float) = assertTrue("$e vs $a", abs(e - a) < 0.02f)

    @Test fun sameAsDesktop() {
        val c = N3dsUsum.Scene().apply { state = N3dsUsum.State.CMD; bag = true; run = true; ball = true; info[0] = true }
        val l = N3dsUsum.place(c, top)
        val want = listOf(floatArrayOf(1449.87f, 731.07f, 1.7333f), floatArrayOf(1449.87f, 829.87f, 1.7333f),
            floatArrayOf(1595.47f, 740.60f, 1.7333f), floatArrayOf(1460.27f, 984.13f, 1.7333f),
            floatArrayOf(1357.65f, 992.11f, 2.08f), floatArrayOf(1281.52f, 1004.67f, 1.2f))
        assertEquals(want.size, l.pieces.size)
        for ((i, wv) in want.withIndex()) { near(wv[0], l.pieces[i].x); near(wv[1], l.pieces[i].y); near(wv[2], l.pieces[i].k) }
        val mv = N3dsUsum.Scene().apply { state = N3dsUsum.State.MOVES; bars.fill(true); big = true; sel = 2 }
        val ml = N3dsUsum.place(mv, top)
        assertEquals(6, ml.pieces.size)
        near(1453.33f, ml.pieces[3].x); near(963.33f, ml.pieces[3].y)
        near(1293.33f, ml.pieces[4].x); near(1.1429f, ml.pieces[4].k)
        near(1199.53f, ml.pieces[5].x); near(990.87f, ml.pieces[5].y)
        assertTrue(ml.pieces[2].lit)
        val tl = N3dsUsum.place(N3dsUsum.Scene().apply { state = N3dsUsum.State.TARGETS }, top)
        near(1525.07f, tl.pieces[3].x); near(953.07f, tl.pieces[3].y); near(1206.99f, tl.pieces[4].x)
        val xl = N3dsUsum.placeXMenu(N3dsUsum.XMenu().apply { up = true }, top)
        assertEquals(10, xl.pieces.size)
        near(1408.50f, xl.pieces[5].x); near(661.92f, xl.pieces[5].y); near(314.17f, xl.pieces[5].w); near(125.67f, xl.pieces[5].h)
        near(1313.00f, xl.pieces[6].x); near(324.42f, xl.pieces[6].y)
        near(1425.83f, xl.pieces[9].x); near(296.83f, xl.pieces[9].w)
        // Taps: POKEMON's press as on the desktop; nothing at the top screen's corner; the dimmed L key does nothing.
        val f = l.pieces[0]
        val b = f.poly.box
        val t = N3dsUsum.tap(l, (f.x + (40 - b[0]) * f.k).toInt(), (f.y + (90 - b[1]) * f.k).toInt())
        assertNotNull(t)
        assertEquals(39, t!!.x); assertEquals(89, t.y); assertTrue(t.opensTouch)
        assertNull(N3dsUsum.tap(l, top.x + 2, top.y + 2))
        assertNull(N3dsUsum.tapXMenu(xl, 1313 + 10, 330))
        val r = N3dsUsum.tapXMenu(xl, 1433 + 10, 330)
        assertEquals(N3dsUsum.XM_PAGE_TAP[1][0], r!!.x)
        assertFalse(r.opensTouch)
    }
}

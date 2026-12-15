package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * DS LAYOUT's wings (WINGS, TOUCH PIECES, TOUCH IN WING's panels), the desktop's linux/dsperate/test_layout.cpp check
 * for check where Android lays them out the same (its R2 swap and WING SIDE are the desktop's own, not here).
 */
class DsWingsTest {

    private fun overlap(a: DsBox, b: DsBox) = a.shown && b.shown && a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom

    private fun within(b: DsBox, w: Int, h: Int) = !b.shown || (b.left >= 0 && b.top >= 0 && b.right <= w && b.bottom <= h)

    private val sizes = listOf(1920 to 1080, 1280 to 800, 1024 to 768, 640 to 480, 2560 to 1080, 1280 to 720, 512 to 384, 2400 to 1080)

    @Test
    fun wingsAndPiecesStayInTheirPlaces() {
        for ((w, h) in sizes) for (layout in listOf(DsLayout.WINGS, DsLayout.TOUCH_PIECES, DsLayout.TOUCH_IN_WING)) {
            for (pieces in listOf(null, DsPieces.HGSS, DsPieces.PLATINUM)) for (room in WingRoom.entries) {
                val a = DsLayouts.arrange(layout, w, h, fill = false, room = room, pieces = pieces)
                val what = "$layout ${w}x$h $room"
                assertTrue(what, within(a.top, w, h))
                for (p in a.panels) {
                    assertTrue("$what: panel $p", within(p, w, h))
                    assertFalse("$what: panel over the game", overlap(p, a.top))
                    a.touch?.let { assertFalse("$what: panel over the touch screen", overlap(p, it)) }
                }
                if (a.panels.size == 2) assertFalse(what, overlap(a.panels[0], a.panels[1]))
                for (b in a.halves) {
                    assertTrue("$what: half $b", within(b, w, h))
                    assertFalse("$what: half over the game", overlap(b, a.top))
                }
                if (a.halves.isNotEmpty()) {
                    assertEquals(what, DsLayout.TOUCH_PIECES, layout)
                    assertNull(what, a.touch)
                    assertFalse(what, overlap(a.halves[0], a.halves[1]))
                    assertEquals(what, a.halves[0].width, a.halves[1].width)
                    assertEquals(what, a.halves[0].height, a.halves[1].height)
                }
                if (layout == DsLayout.WINGS && a.panels.isNotEmpty()) assertNull(what, a.touch)
                if (a.halves.isNotEmpty()) assertTrue(what, a.panels.isEmpty())
            }
        }
    }

    @Test
    fun wingsFallBackToOneScreenWithoutRoom() {
        val wings = DsLayouts.arrange(DsLayout.WINGS, 1920, 1080, fill = false)
        assertEquals(1280, wings.top.width)
        assertEquals(2, wings.panels.size)
        assertNull(wings.touch)
        assertEquals(2, DsLayouts.arrange(DsLayout.WINGS, 1024, 768, fill = false).panels.size)
        val narrow = DsLayouts.arrange(DsLayout.WINGS, 640, 480, fill = false)
        assertTrue(narrow.panels.isEmpty())
        assertEquals(DsLayouts.arrange(DsLayout.ONE_SCREEN, 640, 480, fill = false), narrow)
    }

    @Test
    fun wingRoomSizesTheGame() {
        fun top(w: Int, h: Int, room: WingRoom) = DsWings.wingedTop(w, h, 1, room)!!.width
        assertEquals(1440, top(1920, 1080, WingRoom.GAME_FIRST))
        assertEquals(1024, top(1920, 1080, WingRoom.WINGS_FIRST))
        assertEquals(1280, top(1920, 1080, WingRoom.BALANCED))
        assertEquals(1280, top(1920, 1080, WingRoom.AUTO))   // 16:9: WINGS FIRST is 71%
        assertEquals(1280, top(1920, 1200, WingRoom.AUTO))   // 16:10: 5x, 80%
        assertEquals(1792, top(2560, 1600, WingRoom.AUTO))   // 7x, wings 3/20 of the width each, not 8x's slivers
        assertEquals(top(1280, 800, WingRoom.BALANCED), top(1280, 800, WingRoom.AUTO))
        assertNotNull(DsWings.wingedTop(1280, 720, 1, WingRoom.WINGS_FIRST))
        // TOUCH IN WING's wing (two eighths) on the desktop: 3x on 1280 x 720 and 1280 x 800, 6x on 2560 x 1600.
        assertEquals(768, DsWings.wingedTop(1280, 720, 2)!!.width)
        assertEquals(768, DsWings.wingedTop(1280, 800, 2)!!.width)
        assertEquals(1536, DsWings.wingedTop(2560, 1600, 2)!!.width)
        assertNull(DsWings.wingedTop(1024, 768, 2))
    }

    /** SPLIT TOUCH (TOUCH PIECES with no pieces): the top screen as WINGS places it, a half of the touch screen filling
     * each wing, level with the top screen's bottom, the left half (DS x 0-127) on the left. */
    @Test
    fun halvesFillTheWings() {
        data class Split(val w: Int, val h: Int, val top: Int, val half: Int, val halfH: Int)
        for (c in listOf(
            Split(1920, 1080, 1280, 320, 480),   // 5x, halves at 2.5x
            Split(1920, 1200, 1536, 192, 288),   // 6x, halves at 1.5x
            Split(1280, 800, 1024, 128, 192),    // 4x, halves at 1x
            Split(1280, 720, 768, 256, 384),     // 3x, halves at 2x
        )) {
            val sp = DsLayouts.arrange(DsLayout.TOUCH_PIECES, c.w, c.h, fill = false)
            val (l, r) = sp.halves
            assertEquals(c.top, sp.top.width)
            assertEquals((c.w - c.top) / 2, sp.top.left)
            assertEquals(c.half, l.width)
            assertEquals(c.halfH, l.height)
            assertEquals(sp.top.left, l.right)
            assertEquals(sp.top.right, r.left)
            assertEquals(sp.top.bottom, l.bottom)
            // Taps map back to their half; a stroke crossing the top screen stays on the nearer half's edge.
            assertEquals(0 to 0, DsWings.touchAt(sp.halves, l.left, l.top, false))
            assertEquals(255 to 191, DsWings.touchAt(sp.halves, r.right - 1, r.bottom - 1, false))
            assertEquals(128, DsWings.touchAt(sp.halves, r.left, r.top, false)!!.first)
            assertNull(DsWings.touchAt(sp.halves, c.w / 2, c.h / 2, false))
            assertEquals(127, DsWings.touchAt(sp.halves, sp.top.left + 10, l.top, true)!!.first)
            assertEquals(128, DsWings.touchAt(sp.halves, sp.top.right - 10, l.top, true)!!.first)
        }
        assertEquals(128, DsLayouts.arrange(DsLayout.TOUCH_PIECES, 1024, 768, fill = false).halves[0].width)
        // Too narrow for halves at 1x: TOUCH IN WING.
        for ((w, h) in listOf(620 to 300, 640 to 480)) {
            val a = DsLayouts.arrange(DsLayout.TOUCH_PIECES, w, h, fill = false)
            assertTrue(a.halves.isEmpty())
            assertEquals(DsLayouts.arrange(DsLayout.TOUCH_IN_WING, w, h, fill = false), a)
        }
    }

    @Test
    fun touchInWingGetsThePartyAndTheFacts() {
        val a = DsLayouts.arrange(DsLayout.TOUCH_IN_WING, 1920, 1080, fill = false)
        val t = a.touch!!
        assertEquals(DsBox(0, 0, a.top.left, 1080), a.panels[0])
        assertEquals(DsBox(t.left, 0, t.right, t.top), a.panels[1])
        // Grown beside the game: no panels (the touch screen takes the room).
        assertTrue(DsLayouts.arrange(DsLayout.TOUCH_IN_WING, 1920, 1080, fill = false, grownBeside = true).panels.isEmpty())
    }

    @Test
    fun piecesLayOutEveryScreenInTheWings() {
        for (game in listOf(DsPieces.HGSS, DsPieces.PLATINUM)) for ((w, h) in listOf(1920 to 1080, 1920 to 1200, 2400 to 1080, 1280 to 720)) {
            val a = DsLayouts.arrange(DsLayout.TOUCH_PIECES, w, h, fill = false, pieces = game)
            assertTrue("${w}x$h", a.pieces)
            assertEquals(0, a.top.width % 256)   // a whole scale
            val wings = DsPieces.wings(w, h, a.top)
            game.screens.forEachIndexed { s, sc ->
                val l = DsPieces.arrange(game, s, wings)!!
                assertTrue(l.scale > 0)
                l.placed.forEachIndexed { i, pl ->
                    val what = "${sc.name} piece $i ${w}x$h"
                    assertTrue(what, within(pl.card, w, h))
                    assertFalse(what, overlap(pl.card, a.top))
                    val wing = wings[sc.pieces[i].wing]
                    assertTrue(what, pl.card.left >= wing.left && pl.card.right <= wing.right)
                    for (j in 0 until i) assertFalse("$what over $j", overlap(pl.card, l.placed[j].card))
                }
            }
        }
        // Scales: whole from 2 up, quarter steps from 1 to 2.
        val wings = DsPieces.wings(1920, 1080, dsRect(320, 60, 1280, 960))
        for (sc in DsPieces.HGSS.screens) {
            val s = DsPieces.scale(sc, wings)
            assertTrue("${sc.name} $s", if (s >= 2) s == Math.floor(s) else s >= 1 && s * 4 == Math.floor(s * 4))
        }
    }

    @Test
    fun screensAreKnownByTheirOutlinesAndTapsPressTheirButtons() {
        val game = DsPieces.HGSS
        val px = IntArray(256 * 192) { 0xFFF0F0E0.toInt() }
        assertEquals(-1, DsPieces.detect(game, px))
        // The command menu's outlines.
        for (c in game.screens[0].checks) {
            for (x in c.left until c.right) { px[c.top * 256 + x] = 0xFF404040.toInt(); px[(c.bottom - 1) * 256 + x] = 0xFF404040.toInt() }
            for (y in c.top until c.bottom) { px[y * 256 + c.left] = 0xFF404040.toInt(); px[y * 256 + c.right - 1] = 0xFF404040.toInt() }
        }
        assertEquals(0, DsPieces.detect(game, px))
        val wings = DsPieces.wings(1920, 1080, dsRect(320, 60, 1280, 960))
        val l = DsPieces.arrange(game, 0, wings)!!
        val art = l.placed[0].art
        val (piece, x, y) = DsPieces.hit(game, l, art.left, art.top)!!
        assertEquals(0, piece)
        assertEquals(game.screens[0].pieces[0].x, x)
        assertEquals(game.screens[0].pieces[0].y, y)
        assertNull(DsPieces.hit(game, l, 960, 540))
        // A drag off the piece stays on its edge.
        val p = game.screens[0].pieces[0]
        assertEquals((p.x + p.w - 1) to (p.y + p.h - 1), DsPieces.drag(game, l, 0, 5000, 5000))
        // An own piece (CANCEL) presses its button's middle.
        val moves = DsPieces.arrange(game, 1, wings)!!
        val cancel = moves.placed[4].card
        val own = game.screens[1].pieces[4]
        assertEquals(Triple(4, own.x + own.w / 2, own.y + own.h / 2), DsPieces.hit(game, moves, cancel.left + 1, cancel.top + 1))
        // The rounded corners' background goes see-through, a few pixels in; an outline stops it.
        val blank = IntArray(256 * 192) { 0xFFF0F0E0.toInt() }
        val cut = DsPieces.art(game, p, blank)
        assertEquals(0, cut[0] ushr 24)
        assertEquals(0, cut[1 * p.w + 1] ushr 24)
        assertEquals(0xFF, cut[7 * p.w + 7] ushr 24)
        assertEquals(0xFF, DsPieces.art(game, p, px)[0] ushr 24)
    }

    @Test
    fun piecesByGameCode() {
        assertEquals(DsPieces.HGSS, DsPieces.game("IPKE"))
        assertEquals(DsPieces.HGSS, DsPieces.game("IPGD"))
        assertEquals(DsPieces.PLATINUM, DsPieces.game("CPUF"))
        assertNull(DsPieces.game("IRBO"))
        assertNull(DsPieces.game(null))
    }

    /** R3's cycle: every layout it lands on is its own (drawn unlike any before it), it reaches all of those, and from
     * any layout it comes back to WINGS within one round. */
    @Test
    fun theHotkeySkipsLayoutsThatLookTheSame() {
        for ((w, h) in listOf(1920 to 1080, 1920 to 1200, 1280 to 720, 1280 to 800, 640 to 480, 2400 to 1080)) for (followed in listOf(true, false)) {
            val all = DsLayout.entries.filter { followed || it != DsLayout.ONE_SCREEN }
            val seen = mutableSetOf<DsLayout>()
            var at = all.first()
            repeat(all.size * 2) { at = DsLayouts.cycle(at, w, h, followed); seen += at }
            val looks = seen.map { DsLayouts.arrange(it, w, h, fill = false) to it.floats }
            assertEquals("${w}x$h: two alike in $seen", looks.size, looks.toSet().size)
            for (l in all) {
                var x = l
                var taps = 0
                while (DsLayouts.arrange(x, w, h, false) != DsLayouts.arrange(DsLayout.WINGS, w, h, false) && taps <= all.size) {
                    x = DsLayouts.cycle(x, w, h, followed)
                    taps++
                }
                assertTrue("${w}x$h from $l never reaches WINGS", taps <= all.size)
            }
        }
        // No room for wings: WINGS is ONE SCREEN there, so the hotkey goes by it.
        assertFalse(generateSequence(DsLayout.ONE_SCREEN) { DsLayouts.cycle(it, 640, 480, true) }.take(10).any { it == DsLayout.WINGS })
        assertTrue(generateSequence(DsLayout.ONE_SCREEN) { DsLayouts.cycle(it, 1920, 1080, true) }.take(10).any { it == DsLayout.WINGS })
    }

    @Test
    fun idsAreSavedByNumber() {
        assertEquals(6, DsLayout.WINGS.id)
        assertEquals(7, DsLayout.TOUCH_PIECES.id)
        assertEquals(DsLayout.TOUCH_PIECES, DsLayout.of(7))
        assertEquals(DsLayout.entries.size, DsLayout.entries.map { it.id }.toSet().size)
        assertTrue(DsLayout.WINGS.floats && !DsLayout.WINGS.touchPlaced && !DsLayout.TOUCH_PIECES.touchPlaced)
    }
}

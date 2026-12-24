package com.pokedaisy.app.n3ds

import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

/**
 * ONE SCREEN's battle strip and X menu for X / Y and Omega Ruby / Alpha Sapphire: the desktop's linux/n3ds/n3ds_strip.h
 * in Kotlin, the same tables and the same placement, so both apps lay a 3DS game out alike. While the touch screen waits
 * on a battle menu its buttons are cut out of it and laid along the foot of the top screen, clear of the player's HP box;
 * X / Y's X menu stands in a column at the top screen's right edge (FullDex's "Menus: Laid out"), and their touch-screen
 * pages (party, bag, summary...) are told by the grey bar along their foot, so they can show beside the game.
 *
 * A screen is recognised by a few touch-screen pixels (colour dots measured on the owner's frames), never by game memory.
 * Each piece is a button's rectangle on the 320 x 240 touch screen: its picture is cut from there and a tap on it presses
 * the button's middle (or its own point). Pure, so N3dsStripTest checks it.
 */
object N3dsStrip {
    class Piece(
        val x: Int, val y: Int, val w: Int, val h: Int,
        /** Rows in the strip, top down (a menu's column: one per row). */
        val row: Int,
        /** Where a tap goes when not the middle (FIGHT's burst). */
        val tapX: Int = -1, val tapY: Int = -1,
        /** The game's answer is a touch-screen page (BAG, POKEMON): the touch screen floats in. */
        val opensTouch: Boolean = false,
    )
    class Dot(val x: Int, val y: Int, val rgb: Int)
    /** A button's outline, which [mask] keeps the inside of: an ellipse, a box with round corners ([round] > 0), or a
     * polygon ([poly]: x, y, x, y...; the rest unused). */
    class Shape(val cx: Int, val cy: Int, val rx: Int, val ry: Int, val round: Int = 0, val poly: IntArray? = null,
        /** A little larger than the button: the light background joined to its outside goes too. */
        val loose: Boolean = false) {
        constructor(vararg poly: Int) : this(0, 0, 0, 0, 0, poly)

        /** A touch-screen pixel's middle inside it. */
        fun holds(px: Int, py: Int): Boolean {
            val x = px + 0.5
            val y = py + 0.5
            if (poly != null) {
                var inside = false
                val n = poly.size / 2
                var j = n - 1
                for (i in 0 until n) {
                    val xi = poly[2 * i].toDouble(); val yi = poly[2 * i + 1].toDouble()
                    val xj = poly[2 * j].toDouble(); val yj = poly[2 * j + 1].toDouble()
                    if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) inside = !inside
                    j = i
                }
                return inside
            }
            if (round > 0) {
                val dx = abs(x - cx) - (rx - round)
                val dy = abs(y - cy) - (ry - round)
                if (dx <= 0 || dy <= 0) return dx <= round && dy <= round
                return dx * dx + dy * dy <= round.toDouble() * round
            }
            val dx = (x - cx) / rx
            val dy = (y - cy) / ry
            return dx * dx + dy * dy <= 1
        }
    }
    class Screen(
        val name: String, val pieces: List<Piece>, val dots: List<Dot>,
        /** A field menu (the X menu), not a battle: its pieces go in one column at the top screen's right edge. */
        val menu: Boolean = false,
        /** A battle menu cut to shape: each button cut along its own edge ([mask]) instead of as a box. */
        val shapes: List<Shape> = emptyList(),
        /** Its buttons stay where the touch screen has them, in one cluster at the top screen's bottom right. */
        val cluster: Boolean = false,
    ) {
        /** The touch-screen rows a cut-to-shape screen shows: from its highest button to the foot. */
        val clusterTop get() = pieces.minOf { it.y }
    }
    /** How a game's touch-screen pages are told apart: by the bar along the touch screen's foot ([page]). */
    enum class Pages { NONE, GREY_BAR, TEAL_BAR }
    class Game(val screens: List<Screen>, val pages: Pages = Pages.NONE)

    private fun P(x: Int, y: Int, w: Int, h: Int, row: Int, tapX: Int = -1, tapY: Int = -1, opensTouch: Boolean = false) =
        Piece(x, y, w, h, row, tapX, tapY, opensTouch)
    private fun D(x: Int, y: Int, rgb: Int) = Dot(x, y, rgb)

    // ---- Omega Ruby / Alpha Sapphire (measured on Alpha Sapphire, 2026-12-13) ----
    /** The command menu: FIGHT's red burst, BAG, RUN and POKEMON, in one row. */
    private val ORAS_COMMAND = listOf(
        P(56, 24, 208, 156, 0, 160, 100), P(0, 184, 90, 56, 0, -1, -1, opensTouch = true), P(116, 202, 88, 38, 0),
        P(234, 180, 86, 60, 0, -1, -1, opensTouch = true),
    )
    /** FIGHT's burst, a little larger than it is, on plain grey; BAG's case, RUN's tab and POKEMON's disc along their
     * dark rims, since the coloured bricks and the black bar behind them don't tell themselves apart from the buttons. */
    private val ORAS_COMMAND_SHAPES = listOf(
        Shape(160, 104, 112, 82, loose = true),
        Shape(0, 188, 10, 190, 13, 181, 17, 178, 58, 186, 63, 190, 62, 201, 86, 206, 91, 210, 93, 215, 89, 240, 0, 240),
        Shape(113, 214, 115, 209, 124, 201, 183, 201, 186, 203, 192, 214, 205, 219, 207, 223, 207, 233, 205, 240, 153, 240, 118, 229),
        Shape(289, 234, 56, 57, 0),
    )
    /** On the buttons alone: the background behind them can change (X / Y's BATTLE BG option does). */
    private val ORAS_COMMAND_DOTS = listOf(
        D(314, 210, 0x81D483), D(24, 212, 0xEEC460), D(206, 144, 0xF03500), D(90, 116, 0xED0000), D(138, 216, 0x59B5E6),
    )
    /** Picking a move: two moves and MEGA EVOLUTION above, two moves and the back arrow below (Mega on or off). */
    private val ORAS_MOVES = listOf(
        P(0, 44, 155, 54, 0), P(165, 44, 155, 54, 0), P(100, 162, 120, 78, 0), P(0, 104, 155, 54, 1),
        P(165, 104, 155, 54, 1), P(258, 198, 62, 42, 1),
    )
    private val ORAS_MOVES_SHAPES = listOf(
        Shape(0, 45, 83, 45, 88, 48, 148, 48, 155, 98, 50, 98, 45, 95, 0, 95),
        Shape(320, 45, 239, 45, 234, 48, 172, 48, 165, 98, 270, 98, 275, 95, 320, 95),
        Shape(160, 226, 59, 59, 0),
        Shape(0, 105, 83, 105, 88, 108, 148, 108, 155, 158, 50, 158, 45, 155, 0, 155),
        Shape(320, 105, 239, 105, 234, 108, 172, 108, 165, 158, 270, 158, 275, 155, 320, 155),
        Shape(258, 240, 258, 214, 264, 214, 264, 206, 272, 206, 272, 200, 320, 200, 320, 240),
    )
    private val ORAS_MOVES_DOTS = listOf(
        D(156, 26, 0x9D9494), D(12, 228, 0xBBA652), D(310, 192, 0x3AB65B), D(208, 104, 0xE90A02),
        D(238, 234, 0x54A976), D(156, 142, 0xF8600D), D(80, 212, 0xA98754), D(92, 44, 0xBEB3B3),
    )
    private val ORAS_MEGA_DOTS = listOf(
        D(46, 22, 0x676767), D(314, 194, 0x286C3A), D(4, 234, 0x8F8530), D(266, 22, 0x6A6A6A), D(156, 124, 0x900D09),
        D(64, 164, 0x636863), D(4, 100, 0x8E8E8E), D(240, 232, 0x2C7242),
    )
    /** The X menu (measured on Alpha Sapphire, 2026-12-23): as X / Y's, on a pale grey with dark grey bands. */
    private val ORAS_XMENU = listOf(
        P(4, 40, 152, 40, 0), P(164, 40, 152, 40, 1), P(4, 100, 152, 40, 2), P(164, 100, 152, 40, 3),
        P(4, 160, 152, 40, 4), P(164, 160, 152, 40, 5), P(286, 214, 34, 26, 6, 303, 226),
    )
    private val ORAS_XMENU_DOTS = listOf(
        D(80, 88, 0xECECF0), D(240, 88, 0xEBECF2), D(80, 148, 0xDCDCE7), D(240, 148, 0xDCDCE7),
        D(160, 120, 0xE3E3EE), D(160, 180, 0xD5D4E8), D(303, 226, 0xEBF2FF), D(160, 10, 0x5C5C5C),
    )
    val ORAS = Game(listOf(
        Screen("COMMAND", ORAS_COMMAND, ORAS_COMMAND_DOTS,
            shapes = ORAS_COMMAND_SHAPES, cluster = true),
        Screen("MOVES", ORAS_MOVES, ORAS_MOVES_DOTS, shapes = ORAS_MOVES_SHAPES),
        Screen("MOVES", ORAS_MOVES, ORAS_MEGA_DOTS, shapes = ORAS_MOVES_SHAPES),
        Screen("X MENU", ORAS_XMENU, ORAS_XMENU_DOTS, menu = true),
    ), Pages.TEAL_BAR)

    // ---- X / Y (measured on X, 2026-12-13; the X menu 2026-12-23) ----
    /** The command menu: FIGHT's red oval, BAG, RUN and POKEMON, in one row. */
    private val XY_COMMAND = listOf(
        P(48, 30, 224, 140, 0, 160, 100), P(0, 178, 88, 62, 0, 42, 212, opensTouch = true),
        P(112, 190, 96, 50, 0, 160, 218), P(232, 178, 88, 62, 0, 278, 212, opensTouch = true),
    )
    /** On the buttons alone: the background is light grey or dark by the BATTLE BG option (CARBON). */
    private val XY_COMMAND_DOTS = listOf(
        D(234, 232, 0x2DAC28), D(212, 58, 0xF54645), D(112, 150, 0xFA3F2E),
        D(264, 118, 0xC33025), D(84, 234, 0xF2A605), D(160, 204, 0x1FCCEF), D(118, 54, 0xF84A49),
    )
    /** Picking a move: two moves above, two moves and the back arrow below. */
    private val XY_MOVES = listOf(
        P(0, 42, 157, 56, 0), P(162, 42, 158, 56, 0), P(0, 102, 157, 56, 1), P(162, 102, 158, 56, 1),
        P(255, 195, 65, 45, 1, 290, 218),
    )
    /** The moves run off the touch screen's sides, round at their inner ends; back is a disc. */
    private val XY_MOVES_SHAPES = listOf(
        Shape(48, 70, 109, 28, 28), Shape(271, 70, 109, 28, 28), Shape(48, 130, 109, 28, 28), Shape(271, 130, 109, 28, 28),
        Shape(300, 240, 45, 45, 0),
    )
    private val XY_MOVES_DOTS = listOf(
        D(160, 78, 0xBF7070), D(4, 234, 0xC09960), D(314, 188, 0x769676), D(182, 232, 0x698EB2),
        D(92, 160, 0x877777), D(216, 164, 0x847575), D(256, 218, 0x79AB7D), D(100, 234, 0x67716E),
    )
    /** The X menu: POKEMON, POKEDEX, BAG, the trainer, SAVE and OPTIONS (each cut with the game's red cursor round it),
     * then the close button. Y's menu has another colour round it, so only its grey and the close button's white count. */
    private val XY_XMENU = listOf(
        P(2, 40, 156, 40, 0), P(162, 40, 156, 40, 1), P(2, 100, 156, 40, 2), P(162, 100, 156, 40, 3),
        P(2, 160, 156, 40, 4), P(162, 160, 156, 40, 5), P(284, 214, 36, 26, 6, 297, 225),
    )
    private val XY_XMENU_DOTS = listOf(
        D(80, 88, 0xCFCCC4), D(240, 88, 0xD1CBC4), D(80, 148, 0xCCC6BF), D(240, 148, 0xCCC6BF),
        D(160, 120, 0xD2CACF), D(160, 60, 0xD4D1C6), D(160, 180, 0xCDCDC4), D(297, 225, 0xEBF7FF),
    )
    val XY = Game(listOf(
        Screen("COMMAND", XY_COMMAND, XY_COMMAND_DOTS,
            shapes = listOf(Shape(160, 104, 113, 69, 0), Shape(28, 228, 60, 49, 0), Shape(160, 239, 48, 48, 0), Shape(292, 228, 60, 49, 0)),
            cluster = true),
        Screen("MOVES", XY_MOVES, XY_MOVES_DOTS, shapes = XY_MOVES_SHAPES),
        Screen("X MENU", XY_XMENU, XY_XMENU_DOTS, menu = true),
    ), Pages.GREY_BAR)

    /** The strip's game by the cart's title id (low 32 bits); null where none is mapped yet. */
    fun gameFor(titleId: Long): Game? = when ((titleId and 0xFFFFFFFFL).toInt()) {
        0x0011C400, 0x0011C500, 0x0FF5C400, 0x0FF5C500 -> ORAS  // Omega Ruby, Alpha Sapphire, Rising Ruby, Sinking Sapphire
        0x00055D00, 0x00055E00, 0x0E4C3100, 0x0E4C3200 -> XY  // X, Y, X Legacy, Y Legacy
        else -> null
    }

    const val TOLERANCE = 24  // per channel

    /** The touch screen (ARGB, [w] x [h], 320 x 240 or a whole multiple) against each screen's dots: the first screen
     * whose every dot matches, or -1. */
    fun detect(game: Game?, px: IntArray?, w: Int, h: Int): Int {
        if (game == null || px == null || w < N3dsPlacer.TOUCH_W || h < N3dsPlacer.TOUCH_H || px.size < w * h) return -1
        val sx = w / N3dsPlacer.TOUCH_W
        val sy = h / N3dsPlacer.TOUCH_H
        for ((s, sc) in game.screens.withIndex()) {
            val all = sc.dots.isNotEmpty() && sc.dots.all { d ->
                val p = px[d.y * sy * w + d.x * sx]
                (0..16 step 8).all { c -> abs((p shr c and 255) - (d.rgb shr c and 255)) <= TOLERANCE }
            }
            if (all) return s
        }
        return -1
    }

    /** Screen [s] is one of the game's battle menus (not its X menu). */
    fun battle(game: Game?, s: Int) = game != null && s >= 0 && s < game.screens.size && !game.screens[s].menu

    /** A page's grey: its channels no further apart. */
    private const val GREY = 5
    private val BAR_XS = intArrayOf(4, 30, 60, 90, 120, 150, 180, 210, 240, 270, 300, 316)

    /** A touch-screen page (party, bag, summary, Pokedex, map, trainer card, save question), by the bar along its foot at
     * twelve points across it. X / Y: light grey, lit or dimmed under a question, on three or more, the last at its right
     * end; a true grey ([GREY]: the CONTINUE screen's floor and the title's dimmed art are warm ones). Omega Ruby / Alpha Sapphire: dark teal on three or more, or a pale grey-green on four or more under a question. */
    fun page(game: Game?, px: IntArray?, w: Int, h: Int): Boolean {
        if (game == null || game.pages == Pages.NONE || px == null || w < N3dsPlacer.TOUCH_W || h < N3dsPlacer.TOUCH_H || px.size < w * h) return false
        val sx = w / N3dsPlacer.TOUCH_W
        val row = 238 * (h / N3dsPlacer.TOUCH_H) * w
        if (game.pages == Pages.TEAL_BAR) {
            var teal = 0
            var pale = 0
            for (x in BAR_XS) {
                val p = px[row + x * sx]
                val r = p shr 16 and 255
                val g = p shr 8 and 255
                val b = p and 255
                if (r in 0x10..0x30 && g in 0x3C..0x5A && b in 0x30..0x50 && g - r >= 24) teal++
                if (r in 150..185 && g - r in 5..25 && b - r in 0..20) pale++
            }
            return teal >= 3 || pale >= 4
        }
        fun grey(x: Int, lo: Int, hi: Int): Boolean {
            val p = px[row + x * sx]
            val r = p shr 16 and 255
            val g = p shr 8 and 255
            val b = p and 255
            return r in lo..hi && abs(r - g) <= GREY && abs(r - b) <= GREY
        }
        val lit = grey(316, 180, 245)
        if (!lit && !grey(316, 70, 95)) return false
        return BAR_XS.count { grey(it, if (lit) 150 else 60, if (lit) 245 else 100) } >= 3
    }

    // The band's share of the top screen's height at most, its margins and the gap between pieces (top-screen pixels),
    // and the share of the top screen's width on its left that the strip keeps clear: the player's HP box.
    const val MAX_H = 64
    const val MARGIN = 4
    const val GAP = 4
    const val CLEAR_LEFT = 0.34f
    /** A cut-to-shape menu's cluster: its share of the top screen's width, and of its height at most. */
    const val CLUSTER_W = 0.30f
    const val CLUSTER_H = 0.45f

    /** The cut for a cut-to-shape screen at the touch screen's own 320 x 240 (true: kept): inside one of its shapes
     * and, where one is loose, not the background: every light grey-white pixel that joins up with the outside of the
     * shapes (strip_mask). */
    fun mask(sc: Screen, px: IntArray, w: Int, h: Int): BooleanArray? {
        val W = N3dsPlacer.TOUCH_W
        val H = N3dsPlacer.TOUCH_H
        if (sc.shapes.isEmpty() || w < W || h < H || px.size < w * h) return null
        val sx = w / W
        val sy = h / H
        val inside = BooleanArray(W * H)
        val bg = BooleanArray(W * H)
        val exactly = BooleanArray(W * H)
        val seen = IntArray(W * H)
        val q = IntArray(W * H)
        var qn = 0
        val loose = sc.shapes.any { it.loose }
        for (y in 0 until H) for (x in 0 until W) {
            val i = y * W + x
            var exact = false  // in a button's own outline: kept whatever its colour
            for (s in sc.shapes) if (s.holds(x, y)) { inside[i] = true; if (!s.loose) { exact = true; break } }
            exactly[i] = exact
            if (exact || !loose) continue
            val p = px[y * sy * w + x * sx]
            val r = p shr 16 and 255; val g = p shr 8 and 255; val b = p and 255
            bg[i] = maxOf(r, g, b) - minOf(r, g, b) <= 60 && (299 * r + 587 * g + 114 * b) / 1000 >= 90
            if (!inside[i] && bg[i]) { seen[i] = 1; q[qn++] = i }
        }
        fun spread(mark: Int, through: BooleanArray) {
            var n = 0
            while (n < qn) {
                val x = q[n] % W
                val y = q[n] / W
                n++
                for ((dx, dy) in DIRS) {
                    val xx = x + dx; val yy = y + dy
                    if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue
                    val k = yy * W + xx
                    if (seen[k] != 0 || !through[k]) continue
                    seen[k] = mark; q[qn++] = k
                }
            }
        }
        spread(1, bg)
        // What joins up with a loose button's middle is the button; stray specks of the background round it aren't.
        qn = 0
        for (s in sc.shapes) if (s.loose && seen[s.cy * W + s.cx] == 0) { seen[s.cy * W + s.cx] = 2; q[qn++] = s.cy * W + s.cx }
        spread(2, inside)
        return BooleanArray(W * H) { exactly[it] || (inside[it] && seen[it] == 2) }
    }

    private val DIRS = arrayOf(1 to 0, -1 to 0, 0 to 1, 0 to -1)

    /** A menu's column: its share of the top screen's height at most, and of its width. */
    const val MENU_H = 0.85f
    const val MENU_W = 0.34f

    class Layout(val screen: Int = -1, val band: N3dsBox = N3dsBox.NONE, val placed: List<N3dsBox> = emptyList()) {
        val shown get() = screen >= 0 && band.shown
    }

    /** The strip for screen [s] of [game] over a top screen at [top] in an [ow] wide screen (n3ds_strip.h's strip_place):
     * a battle's pieces all one height along the top screen's foot, right of the HP box; a menu's in one column at the
     * right edge, all one scale. */
    fun place(game: Game?, s: Int, top: N3dsBox, ow: Int): Layout {
        if (game == null || s < 0 || s >= game.screens.size || !top.shown || ow <= 0) return Layout()
        val sc = game.screens[s]
        val u = top.h.toDouble() / N3dsPlacer.TOP_H
        fun px(n: Int) = max(1, (n * u).roundToInt())
        val margin = px(MARGIN)
        val gap = px(GAP)
        val maxH = px(MAX_H)
        val rows = (sc.pieces.maxOfOrNull { it.row } ?: -1) + 1
        if (rows <= 0) return Layout()
        val placed = MutableList(sc.pieces.size) { N3dsBox.NONE }
        if (sc.menu) {
            val rowH = IntArray(rows)
            val rowW = IntArray(rows)
            for (p in sc.pieces) { rowH[p.row] = max(rowH[p.row], p.h); rowW[p.row] += p.w }
            val sumH = rowH.sum()
            val maxW = rowW.max()
            if (sumH <= 0 || maxW <= 0) return Layout()
            val right = min(ow, top.x + top.w) - margin
            val k = min((top.h * MENU_H.toDouble() - (rows - 1) * gap) / sumH, top.w * MENU_W.toDouble() / maxW)
            if (k * rowH[0] < 12) return Layout()
            var colW = 0
            var colH = (rows - 1) * gap
            for (r in 0 until rows) { colW = max(colW, (rowW[r] * k).roundToInt()); colH += (rowH[r] * k).roundToInt() }
            val band = N3dsBox(right - colW, top.y + (top.h - colH) / 2, colW, colH)
            var y = band.y
            for (r in 0 until rows) {
                var x = band.x + (colW - (rowW[r] * k).roundToInt()) / 2
                for ((i, p) in sc.pieces.withIndex()) {
                    if (p.row != r) continue
                    val w = (p.w * k).roundToInt()
                    placed[i] = N3dsBox(x, y, w, (p.h * k).roundToInt())
                    x += w
                }
                y += (rowH[r] * k).roundToInt() + gap
            }
            return Layout(s, band, placed)
        }
        if (sc.cluster) {
            // One cluster at the bottom right, the buttons where the touch screen has them, at one scale.
            val y0 = sc.clusterTop
            val rh = N3dsPlacer.TOUCH_H - y0
            val k = min(top.w * CLUSTER_W.toDouble() / N3dsPlacer.TOUCH_W, top.h * CLUSTER_H.toDouble() / rh)
            val cw = (N3dsPlacer.TOUCH_W * k).roundToInt()
            val ch = (rh * k).roundToInt()
            if (ch < 24 || rh <= 0) return Layout()
            val edge = px(8)
            val band = N3dsBox(min(ow, top.x + top.w) - edge - cw, top.y + top.h - edge - ch, cw, ch)
            for ((i, p) in sc.pieces.withIndex()) {
                val x0 = (p.x * k).roundToInt()
                val y = ((p.y - y0) * k).roundToInt()
                placed[i] = N3dsBox(band.x + x0, band.y + y, ((p.x + p.w) * k).roundToInt() - x0, ((p.y + p.h - y0) * k).roundToInt() - y)
            }
            return Layout(s, band, placed)
        }
        val left = top.x + (top.w * CLEAR_LEFT).toInt()
        val right = min(ow, top.x + top.w)
        val room = right - left - 2 * margin
        if (room <= 0) return Layout()
        // The height every row can take: the widest row fits the room, and all rows fit maxH.
        var h = (maxH - 2 * margin - (rows - 1) * gap).toDouble() / rows
        for (r in 0 until rows) {
            var perH = 0.0
            var n = 0
            for (p in sc.pieces) if (p.row == r) { perH += p.w.toDouble() / p.h; n++ }
            if (n > 0) h = min(h, (room - (n - 1) * gap) / perH)
        }
        val ih = h.toInt()
        if (ih < 12) return Layout()
        val bandH = rows * ih + (rows - 1) * gap + 2 * margin
        val band = N3dsBox(left, top.y + top.h - bandH, right - left, bandH)
        for (r in 0 until rows) {
            var total = 0
            var n = 0
            for (p in sc.pieces) if (p.row == r) { total += (p.w.toDouble() / p.h * ih).roundToInt(); n++ }
            total += max(0, n - 1) * gap
            var x = left + margin + (room - total) / 2
            val y = band.y + margin + r * (ih + gap)
            for ((i, p) in sc.pieces.withIndex()) {
                if (p.row != r) continue
                val w = (p.w.toDouble() / p.h * ih).roundToInt()
                placed[i] = N3dsBox(x, y, w, ih)
                x += w + gap
            }
        }
        return Layout(s, band, placed)
    }

    /** A tap on the strip: the touch-screen point to press and whether its answer is a touch-screen page; null: not on it. */
    class Tap(val x: Int, val y: Int, val opensTouch: Boolean)

    fun tap(game: Game?, l: Layout, px: Int, py: Int): Tap? {
        if (game == null || !l.shown) return null
        val sc = game.screens[l.screen]
        for ((i, b) in l.placed.withIndex()) {
            if (i >= sc.pieces.size || !b.contains(px, py)) continue
            val p = sc.pieces[i]
            return Tap(if (p.tapX >= 0) p.tapX else p.x + p.w / 2, if (p.tapY >= 0) p.tapY else p.y + p.h / 2, p.opensTouch)
        }
        return null
    }
}

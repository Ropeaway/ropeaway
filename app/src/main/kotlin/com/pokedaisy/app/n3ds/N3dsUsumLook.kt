package com.pokedaisy.app.n3ds

import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min
import kotlin.math.sqrt

/**
 * ONE SCREEN's battle button looks for Sun, Moon, Ultra Sun and Ultra Moon (BATTLE BUTTON LOOK), over what [N3dsUsum]
 * reads from the touch screen; the desktop's linux/n3ds/n3ds_usum_look.h, number for number:
 * - [N3dsButtonLook.ART]: the game's pieces cut out of the touch screen, a third larger, with a thick rounded rim
 * - [N3dsButtonLook.REDRAWN]: the commands and the moves drawn anew as slanted plates in the game's colours, FIGHT the largest, the
 *   moves stacked, each move's name, type, PP and effect lifted from the touch screen
 * - [N3dsButtonLook.ROW]: the same plates along the bottom, the commands in one row and the moves two by two
 *
 * What the redrawn looks don't draw (targets, yes / no, a move's details, the Z-move, the big Z-Power / Mega button, the
 * quick ball, the weather and the info buttons) they show as GAME ART does. A look is a list of shapes under and over
 * those pieces and the texts to lift; N3dsUsumView draws it. Pure (no Android). Sizes are in a 1600 x 960 top screen.
 */
object N3dsUsumLook {
    // ---- the drawings' tables: icons round (0, 0), about 70 across (even-odd), and the labels' letters as pen strokes,
    // a capital 1 high; loops apart by "|"
    private const val ICON_FIGHT =
        "0,-34 5.41,-27.49 8.47,-21.62 10.02,-16.26 10.92,-11.33 11.98,-6.71 14.06,-2.3 18,2 20.11,-0.66 " +
            "21.42,-3.4 22.09,-6.03 22.31,-8.38 22.26,-10.27 22.09,-11.54 22,-12 27.81,-1.04 30.06,9.28 " +
            "29.08,18.59 25.24,26.51 18.88,32.64 10.35,36.59 0,38 -10.24,36.6 -18.53,32.68 -24.61,26.66 " +
            "-28.24,18.97 -29.18,10.01 -27.18,0.22 -22,-10 -20.92,-6.19 -19.49,-3.25 -17.85,-1.08 -16.15,0.43 " +
            "-14.51,1.37 -13.08,1.86 -12,2 -13.01,-4.61 -12.77,-10.73 -11.48,-16.37 -9.34,-21.51 -6.58,-26.16 " +
            "-3.39,-30.33 0,-34"
    private const val ICON_MON =
        "-32,0 -31.61,-5.01 -30.43,-9.89 -28.51,-14.53 -25.89,-18.81 -22.63,-22.63 -18.81,-25.89 " +
            "-14.53,-28.51 -9.89,-30.43 -5.01,-31.61 0,-32 5.01,-31.61 9.89,-30.43 14.53,-28.51 18.81,-25.89 " +
            "22.63,-22.63 25.89,-18.81 28.51,-14.53 30.43,-9.89 31.61,-5.01 32,0 13,0 12.36,-4.02 10.52,-7.64 " +
            "7.64,-10.52 4.02,-12.36 0,-13 -4.02,-12.36 -7.64,-10.52 -10.52,-7.64 -12.36,-4.02 -13,0 | 32,7.07 " +
            "30.81,12.01 28.87,16.71 26.21,21.04 22.91,24.91 19.04,28.21 14.71,30.87 10.01,32.81 5.07,34 0,34.4 " +
            "-5.07,34 -10.01,32.81 -14.71,30.87 -19.04,28.21 -22.91,24.91 -26.21,21.04 -28.87,16.71 -30.81,12.01 " +
            "-32,7.07 -11,7 -10.97,7.11 -9.1,9.98 -6.5,12.21 -3.39,13.62 0,14.1 3.39,13.62 6.5,12.21 9.1,9.98 " +
            "10.97,7.11 11,7 | 7,1 6.36,3.92 4.57,6.31 1.94,7.73 -1.04,7.92 -3.83,6.86 -5.93,4.72 -6.94,1.91 " +
            "-6.69,-1.06 -5.22,-3.66 -2.8,-5.42 0.13,-6 3.04,-5.31 5.39,-3.47 6.76,-0.81"
    private const val ICON_BAG =
        "23,-16 25.68,-15.47 27.95,-13.95 29.47,-11.68 30,-9 30,25 29.47,27.68 27.95,29.95 25.68,31.47 23,32 " +
            "-23,32 -25.68,31.47 -27.95,29.95 -29.47,27.68 -30,25 -30,-9 -29.47,-11.68 -27.95,-13.95 " +
            "-25.68,-15.47 -23,-16 | -14,-15 -14,-22 -13.52,-25.62 -12.12,-29 -9.9,-31.9 -7,-34.12 -3.62,-35.52 " +
            "0,-36 3.62,-35.52 7,-34.12 9.9,-31.9 12.12,-29 13.52,-25.62 14,-22 14,-15 7,-15 7,-21 6.47,-23.68 " +
            "4.95,-25.95 2.68,-27.47 0,-28 -2.68,-27.47 -4.95,-25.95 -6.47,-23.68 -7,-21 -7,-15 | -18,4 -18,11 " +
            "18,11 18,4"
    private const val ICON_RUN =
        "-30,-22 -2,0 -30,22 -30,9 -18,0 -30,-9 | 0,-22 28,0 0,22 0,9 12,0 0,-9"
    private const val ICON_BACK =
        "-14,-12 3,-12 7.14,-11.45 11,-9.86 14.31,-7.31 16.86,-4 18.45,-0.14 19,4 18.45,8.14 16.86,12 " +
            "14.31,15.31 11,17.86 7.14,19.45 3,20 -8,20 | -4,-24 -16,-12 -4,0"
    private class Glyph(val w: Float, val lines: String)
    private val GLYPHS = mapOf(
        'F' to Glyph(0.55f, "0,1 0,0 0.55,0 | 0,0.48 0.45,0.48"),
        'I' to Glyph(0.0f, "0,0 0,1"),
        'G' to Glyph(0.64f, "0.62,0.18 0.5,0.04 0.34,0 0.14,0.08 0.02,0.3 0,0.5 0.02,0.7 0.14,0.92 0.34,1 " +
            "0.52,0.95 0.64,0.82 0.64,0.55 0.38,0.55"),
        'H' to Glyph(0.6f, "0,0 0,1 | 0.6,0 0.6,1 | 0,0.5 0.6,0.5"),
        'T' to Glyph(0.64f, "0,0 0.64,0 | 0.32,0 0.32,1"),
        'B' to Glyph(0.6f, "0,0.47 0,0 0.34,0 0.5,0.07 0.54,0.24 0.48,0.4 0.34,0.47 0,0.47 | 0.34,0.47 0.54,0.55 " +
            "0.6,0.74 0.53,0.92 0.36,1 0,1 0,0.47"),
        'A' to Glyph(0.64f, "0,1 0.32,0 0.64,1 | 0.13,0.66 0.51,0.66"),
        'R' to Glyph(0.6f, "0,1 0,0 0.36,0 0.53,0.08 0.58,0.27 0.52,0.46 0.36,0.54 0,0.54 | 0.32,0.54 0.6,1"),
        'U' to Glyph(0.6f, "0,0 0,0.66 0.06,0.87 0.2,0.99 0.3,1 0.4,0.99 0.54,0.87 0.6,0.66 0.6,0"),
        'N' to Glyph(0.6f, "0,1 0,0 0.6,1 0.6,0"),
        'P' to Glyph(0.58f, "0,1 0,0 0.36,0 0.53,0.08 0.58,0.27 0.52,0.46 0.36,0.54 0,0.54"),
        'O' to Glyph(0.7f, "0.7,0.5 0.67,0.69 0.6,0.85 0.48,0.96 0.35,1 0.22,0.96 0.1,0.85 0.03,0.69 0,0.5 " +
            "0.03,0.31 0.1,0.15 0.22,0.04 0.35,0 0.48,0.04 0.6,0.15 0.67,0.31 0.7,0.5"),
        'K' to Glyph(0.62f, "0,0 0,1 | 0.58,0 0,0.56 | 0.2,0.38 0.62,1"),
        'E' to Glyph(0.52f, "0.52,0 0,0 0,1 0.52,1 | 0,0.48 0.44,0.48"),
        'M' to Glyph(0.76f, "0,1 0,0 0.38,0.62 0.76,0 0.76,1"),
    )

    /** A loop: x, y, x, y... */
    private fun loopsOf(s: String): List<FloatArray> = s.split("|").map { l ->
        l.trim().split(" ", ",").map { it.toFloat() }.toFloatArray()
    }

    // ---- where everything goes
    enum class PlateKind(val word: String, val c0: Int, val c1: Int, icon: String) {
        FIGHT("FIGHT", 0xFFFF4FC3.toInt(), 0xFFF0304A.toInt(), ICON_FIGHT),
        MON("POKEMON", 0xFF4ED35F.toInt(), 0xFF0B7F45.toInt(), ICON_MON),
        BAG("BAG", 0xFFFFC53A.toInt(), 0xFFEE7A10.toInt(), ICON_BAG),
        RUN("RUN", 0xFF35A2FF.toInt(), 0xFF1546C8.toInt(), ICON_RUN),
        BACK("", 0xFF7CC8FF.toInt(), 0xFF2F7FE0.toInt(), ICON_BACK),
        MOVE("", 0, 0, "");

        internal val icon by lazy { loopsOf(icon) }
    }

    /** A drawn button (view pixels). lean: how far its top's left end leans in; z: the label's size; row: its icon beside
     * the label, not over it; tx, ty: where a press on it lands. */
    class Plate(
        val kind: PlateKind, val x: Float, val y: Float, val w: Float, val h: Float, val lean: Float, val z: Float,
        val row: Boolean, val tx: Int, val ty: Int, val lit: Boolean = false, val bar: Int = 0,
    ) {
        val opensTouch get() = kind == PlateKind.MON || kind == PlateKind.BAG
    }

    /** u: view pixels per 1600 x 960 unit; art: the game's own pieces, with GAME ART's rim. */
    class LookLayout(
        val state: N3dsUsum.State = N3dsUsum.State.NONE, val u: Float = 1f,
        val art: List<N3dsUsum.Piece> = emptyList(), val plates: List<Plate> = emptyList(),
    ) {
        val empty get() = art.isEmpty() && plates.isEmpty()
    }

    /** GAME ART: the pieces [by] times larger, growing up and left from their own bottom right corner, that corner kept
     * where the thicker rim still fits. */
    private fun bigger(pieces: List<N3dsUsum.Piece>, top: N3dsBox, by: Float): List<N3dsUsum.Piece> {
        if (pieces.isEmpty()) return pieces
        val u = top.h / 960f
        val x1 = pieces.maxOf { it.x + it.w }
        val y1 = pieces.maxOf { it.y + it.h }
        val right = min(x1, top.x + top.w - 20 * u)
        val foot = min(y1, top.y + top.h - 24 * u)
        return pieces.map { c ->
            N3dsUsum.Piece(c.poly, right - (x1 - c.x) * by, foot - (y1 - c.y) * by, c.k * by, c.frame, c.hit).also {
                it.lit = c.lit; it.on = c.on; it.opensTouch = c.opensTouch; it.alpha = c.alpha; it.fx = c.fx; it.fy = c.fy
            }
        }
    }

    fun place(s: N3dsUsum.Scene, top: N3dsBox, look: N3dsButtonLook): LookLayout {
        val now = N3dsUsum.place(s, top)
        if (!top.shown || now.pieces.isEmpty()) return LookLayout(now.state)
        val u = top.h / 960f
        if (look == N3dsButtonLook.ART || (s.state != N3dsUsum.State.CMD && s.state != N3dsUsum.State.MOVES))
            return LookLayout(now.state, u, bigger(now.pieces, top, 1.33f))
        val row = look == N3dsButtonLook.ROW
        val art = ArrayList<N3dsUsum.Piece>()
        val plates = ArrayList<Plate>()
        fun plate(kind: PlateKind, x: Float, y: Float, w: Float, h: Float, lean: Float, z: Float, side: Boolean, tx: Int, ty: Int, lit: Boolean, bar: Int = 0) {
            plates += Plate(kind, top.x + x * u, top.y + y * u, w * u, h * u, lean * u, z * u, side, tx, ty, lit, bar)
        }
        // A piece of the game's own, its bottom right corner at x, y.
        fun piece(poly: N3dsUsum.Poly, k: Float, x: Float, y: Float) =
            N3dsUsum.Piece(poly, 0f, 0f, k * u, N3dsUsum.F_DARK or N3dsUsum.F_LIGHT, true).also {
                it.x = top.x + x * u - it.w; it.y = top.y + y * u - it.h
                art += it
            }
        if (s.state == N3dsUsum.State.CMD) {
            val back = s.back && !s.run  // a second Pokemon's turn: back in RUN's place
            val last = if (back) PlateKind.BACK else PlateKind.RUN
            val lx = if (back) 13 else 160
            val ly = if (back) 224 else 222
            var left: Float
            val over: Float
            val mid: Float
            if (row) {
                plate(PlateKind.FIGHT, 752f, 836f, 220f, 86f, 20f, 42f, true, 290, 120, s.sel == 0)
                plate(PlateKind.MON, 988f, 836f, 234f, 86f, 20f, 27f, true, 30, 95, s.sel == 1)
                if (s.bag) plate(PlateKind.BAG, 1238f, 836f, 160f, 86f, 20f, 30f, true, 30, 150, s.sel == 2)
                plate(last, 1414f, 836f, 164f, 86f, 20f, 28f, true, lx, ly, !back && s.sel == 3)
                left = 730f; over = 812f; mid = 1165f
            } else {
                plate(PlateKind.MON, 1106f, if (s.bag) 640f else 688f, 210f, 132f, 26f, 31f, false, 30, 95, s.sel == 1)
                if (s.bag) plate(PlateKind.BAG, 1080f, 790f, 210f, 132f, 26f, 38f, false, 30, 150, s.sel == 2)
                plate(PlateKind.FIGHT, 1336f, 640f, 236f, 180f, 34f, 58f, false, 290, 120, s.sel == 0)
                plate(last, 1310f, 838f, 262f, 84f, 16f, 40f, true, lx, ly, !back && s.sel == 3)
                left = 1056f; over = 614f; mid = 1330f
            }
            if (s.ball) {
                piece(N3dsUsum.POLY_BALL, 2.2f, left, 922f).apply { opensTouch = true; fx = 13f; fy = 13f }
                left -= 2.2f * 42 + 24
            }
            if (s.weather) piece(N3dsUsum.POLY_WEATHER, 1.6f, mid + 62, over).opensTouch = true
            // The info buttons in a column, the foes' over ours, as N3dsUsum lays them.
            var y = 922f
            for (i in 3 downTo 0) {
                if (!s.info[i]) continue
                piece(N3dsUsum.infoChip(i), 1.5f, left, y).apply { fx = N3dsUsum.INFO_AT[i][0]; fy = N3dsUsum.INFO_AT[i][1]; opensTouch = true }
                y -= 1.5f * 45 + 22
                if (i == 2 && (s.info[0] || s.info[1])) y -= 14
            }
            return LookLayout(now.state, u, art, plates)
        }
        // The moves, from the bottom up; the back button and the big button at their left.
        val n = s.bars.count { it }
        var at = 0
        for (b in 0 until 4) {
            if (!s.bars[b]) continue
            if (row) plate(PlateKind.MOVE, 700 + 446f * (at and 1), (if (n > 2) 730 else 832) + 102f * (at shr 1), 430f, 84f, 22f, 0f, false, 250, 40 + 50 * b, s.sel == b, b)
            else plate(PlateKind.MOVE, 1032f, 520 + 106f * (at + 4 - n), 540f, 90f, 23.6f, 0f, false, 250, 40 + 50 * b, s.sel == b, b)
            at++
        }
        val z = if (row) 72f else 76f
        var backY = if (row) 844f else 852f
        if (s.big) {
            val g = if (row) piece(N3dsUsum.POLY_BIG, 0.72f, 686f, 820f) else piece(N3dsUsum.POLY_BIG, 1.25f, 1008f, 922f)
            g.fx = 50f; g.fy = 110f; g.lit = s.sel == 4 && !s.bigOn; g.on = s.bigOn
            if (!row) backY = 922 - 1.25f * 196 - 20 - z
        }
        plate(PlateKind.BACK, if (row) 610f else if (s.big) 876f else 930f, backY, z, z, 0f, 0f, false, 13, 224, false)
        return LookLayout(now.state, u, art, plates)
    }

    /** A plate's outline: rounded corners, the left side leaning. */
    private fun plateLoop(p: Plate, u: Float): FloatArray {
        val out = FloatArray(4 * 7 * 2)
        var n = 0
        val r = 14 * u
        val x = p.x; val y = p.y; val w = p.w; val h = p.h; val s = p.lean
        val e = if (s > 0) 4 * u else 0f
        fun curve(ax: Float, ay: Float, cx: Float, cy: Float, bx: Float, by: Float) {
            for (i in 0..6) {
                val t = i / 6f
                val v = 1 - t
                out[n++] = v * v * ax + 2 * t * v * cx + t * t * bx
                out[n++] = v * v * ay + 2 * t * v * cy + t * t * by
            }
        }
        curve(x + s - e, y + r, x + s, y, x + s + r, y)
        curve(x + w - r, y, x + w, y, x + w, y + r)
        curve(x + w, y + h - r, x + w, y + h, x + w - r, y + h)
        curve(x + r, y + h, x, y + h, x + e, y + h - r)
        return out
    }

    private fun loopHas(l: FloatArray, x: Float, y: Float): Boolean {
        var inside = false
        var j = l.size - 2
        for (i in l.indices step 2) {
            if ((l[i + 1] > y) != (l[j + 1] > y) && x < (l[j] - l[i]) * (y - l[i + 1]) / (l[j + 1] - l[i + 1]) + l[i]) inside = !inside
            j = i
        }
        return inside
    }

    /** A press on a drawn button or a piece: the touch-screen point to press. */
    fun tap(l: LookLayout, px: Int, py: Int): N3dsStrip.Tap? {
        for (p in l.plates) if (loopHas(plateLoop(p, l.u), px + 0.5f, py + 0.5f)) return N3dsStrip.Tap(p.tx, p.ty, p.opensTouch)
        return N3dsUsum.tap(N3dsUsum.Layout(l.state, l.art), px, py)
    }

    // ---- the shapes
    /**
     * Outlines, flattened. pen: a stroke this wide with round ends and corners, 0 filled (even-odd); closed: a stroke's
     * loops close; coloured from c0 at (g[0], g[1]) to c1 at (g[2], g[3]), c0 alone without g; clip: drawn only inside
     * that shape's fill, an earlier one in the same list.
     */
    class Shape(
        val loops: List<FloatArray>, val pen: Float, val c0: Int, val c1: Int = c0, val g: FloatArray? = null,
        val closed: Boolean = true, val clip: Int = -1,
    )

    enum class LiftKind { NAME, PP, EFFECT, CHIP }

    /** A text or a picture lifted from the touch screen (its x, y, w, h there) to dx, dy, dw, dh in the view. */
    class Lift(
        val kind: LiftKind, val bar: Int, val x: Float, val y: Float, val w: Float, val h: Float,
        val dx: Float, val dy: Float, val dw: Float, val dh: Float,
    )

    /** under and over the pieces of the touch screen; the lifts go on under. */
    class Drawing(val under: List<Shape> = emptyList(), val over: List<Shape> = emptyList(), val lifts: List<Lift> = emptyList())

    /** A move's colours on the touch screen: its bar's light top and dark foot. */
    class BarColors(val top: Int = 0xFF5A6478.toInt(), val foot: Int = 0xFF232838.toInt())

    private fun r(p: Int) = p shr 16 and 255
    private fun g(p: Int) = p shr 8 and 255
    private fun b(p: Int) = p and 255

    private fun meanOf(f: N3dsUsum.Frame, x0: Int, y0: Int, x1: Int, y1: Int): Int {
        var rr = 0; var gg = 0; var bb = 0
        for (y in y0 until y1) for (x in x0 until x1) { val c = f.at(x, y); rr += r(c); gg += g(c); bb += b(c) }
        val n = (y1 - y0) * (x1 - x0)
        return 0xFF000000.toInt() or (rr / n shl 16) or (gg / n shl 8) or (bb / n)
    }

    /**
     * Which way a move's text runs: light letters on a darker bar (Ultra Sun and Ultra Moon, and every game's PP), or dark
     * letters on a light bar (Sun and Moon's names). bar: the bar there without the letters, its brightest channel. Told
     * where every name, or the PP, begins: the letters are the few pixels far from the box's median brightness.
     */
    class Polarity(val dark: Boolean = false, val bar: Float = 255f)

    private val LIGHT = Polarity()

    fun polarity(f: N3dsUsum.Frame, kind: LiftKind, bar: Int): Polarity {
        if (kind != LiftKind.NAME && kind != LiftKind.PP) return LIGHT
        val name = kind == LiftKind.NAME
        val x0 = if (name) 166 else 206
        val y0 = (if (name) 32 else 51) + 50 * bar
        val w = (if (name) 220 else 276) - x0
        val h = if (name) 12 else 13
        val px = IntArray(w * h) { f.at(x0 + it % w, y0 + it / w) }
        val lum = FloatArray(px.size) { 0.299f * r(px[it]) + 0.587f * g(px[it]) + 0.114f * b(px[it]) }
        val mid = lum.sortedArray()[lum.size / 2]
        var below = 0; var above = 0; var n = 0
        var sum = 0f
        for (i in px.indices) {
            if (lum[i] < mid - 60) below++ else { sum += maxOf(r(px[i]), g(px[i]), b(px[i])); n++ }
            if (lum[i] > mid + 60) above++
        }
        return Polarity(below > above, if (n > 0) sum / n else 255f)
    }

    private fun darker(c: Int, k: Float) =
        (c and 0xFF000000.toInt()) or ((r(c) * k).toInt() shl 16) or ((g(c) * k).toInt() shl 8) or (b(c) * k).toInt()

    /** A light bar with dark letters (Sun and Moon) is darkened, so its letters, drawn white, read as well as on the others. */
    fun barColors(f: N3dsUsum.Frame, bar: Int): BarColors {
        val top = meanOf(f, 304, 27 + 50 * bar, 318, 31 + 50 * bar)
        val foot = meanOf(f, 304, 51 + 50 * bar, 318, 57 + 50 * bar)
        return if (polarity(f, LiftKind.NAME, bar).dark) BarColors(darker(top, 0.5f), darker(foot, 0.6f)) else BarColors(top, foot)
    }

    /** How much a pixel is one of the text's letters, 0 to 255, whichever way the text runs. */
    private fun ink(kind: LiftKind, f: N3dsUsum.Frame, bar: Int, x: Int, y: Int, p: Polarity = LIGHT): Float {
        val c = f.at(x, y)
        if (kind == LiftKind.EFFECT) {  // inside the tab alone: white or coloured words on black
            val cx = (x + 0.5f).coerceIn(247f, 314f) - x - 0.5f
            val cy = 70.2f + 50 * bar - y - 0.5f
            return if (cx * cx + cy * cy > 5.6f * 5.6f) 0f else maxOf(r(c), g(c), b(c)).toFloat()
        }
        val ix = x + 0.5f - 154.7f
        val iy = y + 0.5f - 32 - 50 * bar
        if (kind == LiftKind.NAME && ix * ix + iy * iy < 10.6f * 10.6f) return 0f  // the "i" beside it
        if (!p.dark) return minOf(r(c), g(c), b(c)).toFloat()
        // Dark letters: how far below the bar they are, the bar itself 0 and near black 255.
        return (255 * (p.bar - maxOf(r(c), g(c), b(c))) / max(p.bar - 20, 40f)).coerceIn(0f, 255f)
    }

    /** Every move's name reads as letters on its bar, either way: enough of them, and not a lit screen. */
    fun readable(f: N3dsUsum.Frame, s: N3dsUsum.Scene): Boolean {
        if (s.state != N3dsUsum.State.MOVES) return true
        if (!f.ok) return false
        for (bar in 0 until 4) {
            if (!s.bars[bar]) continue
            val p = polarity(f, LiftKind.NAME, bar)
            var n = 0
            for (y in 29 + 50 * bar until 49 + 50 * bar) for (x in 164 until 300) if (ink(LiftKind.NAME, f, bar, x, y, p) > 180) n++
            if (n < 12 || n > 1100) return false
        }
        return true
    }

    fun hasEffect(f: N3dsUsum.Frame, bar: Int): Boolean {
        var n = 0
        for (y in 64 + 50 * bar until 77 + 50 * bar) for (x in 242 until 320) if (ink(LiftKind.EFFECT, f, bar, x, y) > 150) n++
        return n >= 12
    }

    /**
     * The commands, shown once they have settled: as they slide in, BAG, the quick ball, RUN and the rest come in one after
     * another, and drawing every half-read screen makes the buttons jump. Fed each reading with its time in ms, it gives the
     * scene to draw: a new set of commands once the same set has been read for [WAIT] ms ([BARE] while it has neither RUN
     * nor back, which every finished command screen has); until then the last settled commands, or nothing when coming from
     * another screen. The cursor alone moving is never held back, and every other screen passes straight through.
     */
    class Settle {
        private var shown = N3dsUsum.Scene()
        private var seen = N3dsUsum.Scene()
        private var since = 0L

        private fun same(a: N3dsUsum.Scene, b: N3dsUsum.Scene) = a.state == b.state && a.sm == b.sm && a.bag == b.bag && a.ball == b.ball &&
            a.weather == b.weather && a.run == b.run && a.back == b.back && a.info.contentEquals(b.info)

        fun feed(s: N3dsUsum.Scene, ms: Long): N3dsUsum.Scene {
            if (s.state != N3dsUsum.State.CMD) { seen = s; shown = s; return s }
            if (!same(seen, s)) since = ms
            seen = s
            if (same(shown, s) || ms - since >= (if (s.run || s.back) WAIT else BARE)) { shown = s; return s }
            return if (shown.state == N3dsUsum.State.CMD) shown else N3dsUsum.Scene()
        }

        companion object {
            const val WAIT = 50L
            const val BARE = 400L
        }
    }

    /** Changes when a look has to be drawn again: the scene, where it goes, and the moves' texts and colours. */
    fun key(f: N3dsUsum.Frame, s: N3dsUsum.Scene, top: N3dsBox, look: N3dsButtonLook): Long {
        var h = 1469598103934665603L
        fun mix(v: Int) { h = (h xor v.toLong()) * 1099511628211L }
        fun mix(v: Boolean) = mix(if (v) 1 else 0)
        mix(look.ordinal); mix(s.state.ordinal); mix(s.sm); mix(s.sel); mix(s.bag); mix(s.ball); mix(s.weather); mix(s.run); mix(s.back)
        mix(s.big); mix(s.bigOn); mix(top.x); mix(top.y); mix(top.w); mix(top.h)
        for (i in 0 until 4) { mix(s.info[i]); mix(s.bars[i]); mix(s.gold[i]) }
        if (look != N3dsButtonLook.ART && s.state == N3dsUsum.State.MOVES && f.ok)
            for (y in 24 until 230) for (x in 159 until N3dsPlacer.TOUCH_W) mix(f.at(x, y) and 0xFFFFFF)
        return h
    }

    /** The look's shapes and lifts for [l], the moves' colours and effects read from [f]. */
    fun draw(l: LookLayout, f: N3dsUsum.Frame): Drawing {
        val none = BarColors()
        val moves = l.plates.any { it.kind == PlateKind.MOVE }
        return draw(l, List(4) { if (moves) barColors(f, it) else none }, BooleanArray(4) { moves && hasEffect(f, it) })
    }

    fun draw(l: LookLayout, bars: List<BarColors>, effect: BooleanArray): Drawing {
        val under = ArrayList<Shape>()
        val over = ArrayList<Shape>()
        val lifts = ArrayList<Lift>()
        val u = l.u
        val dark = 0xFF10142A.toInt()
        val gold = 0xFFFFD23A.toInt()
        val white = 0xFFFFFFFF.toInt()
        fun moved(a: FloatArray, k: Float, dx: Float, dy: Float) = FloatArray(a.size) { a[it] * k + if (it and 1 == 0) dx else dy }
        // GAME ART's rim round each piece: a shadow, a dark edge and a light one, rounded at every corner. The light one is
        // drawn again thin over the art, so the art's own edge is smooth.
        for (c in l.art) {
            val b = c.poly.box
            val o = FloatArray(c.poly.n * 2) {
                val q = c.poly.p[it / 2]
                if (it and 1 == 0) c.x + (q[0].coerceIn(b[0], b[2]) - b[0]) * c.k else c.y + (q[1].coerceIn(b[1], b[3]) - b[1]) * c.k
            }
            val rim = if (c.on) 0xFFDC40FF.toInt() else if (c.lit) gold else 0xFFF2FAFF.toInt()
            val wide = if (c.on || c.lit) 15 else 11
            under += Shape(listOf(moved(o, 1f, 5 * u, 8 * u)), 14 * u, 0x66000000)
            under += Shape(listOf(o), (wide + 9) * u, 0xFF0D1226.toInt())
            under += Shape(listOf(o), wide * u, rim)
            over += Shape(listOf(o), 2.5f * u, rim)
        }
        for (p in l.plates) {
            val o = plateLoop(p, u)
            val move = p.kind == PlateKind.MOVE
            under += Shape(listOf(moved(o, 1f, 4 * u, 9 * u)), 0f, 0x6B000000)
            under += Shape(listOf(o), 15 * u, dark)
            under += Shape(listOf(o), 0f, if (move) bars[p.bar].top else p.kind.c0, if (move) bars[p.bar].foot else p.kind.c1,
                floatArrayOf(p.x, p.y, p.x + p.w * 0.04f, p.y + p.h))
            val clip = under.size - 1
            // the light across its top
            val shine = FloatArray(26)
            shine[0] = p.x; shine[1] = p.y; shine[2] = p.x + p.w; shine[3] = p.y
            for (i in 0..10) {
                val t = i / 10f
                val v = 1 - t
                shine[4 + 2 * i] = p.x + p.w * v
                shine[5 + 2 * i] = p.y + p.h * (v * v * 0.40f + 2 * t * v * 0.58f + t * t * 0.38f)
            }
            under += Shape(listOf(shine), 0f, if (move) 0x24FFFFFF else 0x2CFFFFFF, clip = clip)
            if (move) {
                val k = p.h / 84
                val q = if (p.w < 500 * u) 0.8f else 1f
                val x = p.x + p.lean
                val y = p.y
                val by = 50 * p.bar
                if (effect[p.bar]) {  // the effect's dark tab
                    val r = 14.5f * k
                    val tx = p.x + p.w - (10 + 150 * q) * k + r
                    val ty = y + 47 * k + r
                    under += Shape(listOf(floatArrayOf(tx, ty, tx + 150 * k * q - 2 * r, ty)), 2 * r, 0xB80C0A14.toInt(), closed = false)
                    lifts += Lift(LiftKind.EFFECT, p.bar, 242f, 64f + by, 77f, 12f, p.x + p.w - (10 + 152 * q) * k, y + (49 + (1 - q) * 12) * k, 154 * k * q, 24 * k * q)
                }
                lifts += Lift(LiftKind.NAME, p.bar, 164f, 29f + by, 136f, 20f, x + 12 * k, y - 2 * k, 340 * k, 50 * k)
                lifts += Lift(LiftKind.PP, p.bar, 206f, 49f + by, 70f, 17f, x + 118 * k, y + (43 + (1 - q) * 16) * k, 136.5f * k * q, 33.15f * k * q)
                lifts += Lift(LiftKind.CHIP, p.bar, 159f, 49f + by, 48f, 18f, x + 12 * k, y + 44 * k, 96 * k, 36 * k)
            } else {
                val back = p.kind == PlateKind.BACK
                val cx = p.x + p.w / 2 + p.lean / 2
                val ix = if (!back && p.row) p.x + p.lean + p.h * 0.42f else cx
                val iy = if (back || p.row) p.y + p.h / 2 else p.y + p.h * 0.34f
                val ik = if (back) p.h / 84 else if (p.row) p.h / 105 else p.h / 118
                under += Shape(p.kind.icon.map { moved(it, ik, ix, iy) }, if (back) 9 * ik else 0f, if (back) white else 0xEDFFFFFF.toInt(),
                    closed = !back, clip = clip)
            }
            under += Shape(listOf(o), (if (p.lit) 9 else 6) * u, if (p.lit) gold else white)
            if (p.kind.word.isEmpty()) continue
            // the label: pen strokes, leaning, white on a dark edge
            val cap = p.z * 0.70f
            val pen = 0.25f
            val step = pen + 0.13f
            val letters = p.kind.word.map { GLYPHS.getValue(it) }
            val w = letters.sumOf { (it.w + step).toDouble() }.toFloat() - step
            val mid = if (p.row) (p.x + p.lean + p.h * 0.42f + p.h * 0.34f + p.x + p.w) / 2 else p.x + p.w / 2 + p.lean * 0.3f
            val base = if (p.row) p.y + p.h / 2 + cap / 2 else p.y + p.h - 17 * u - cap * 0.125f
            var at = mid - (w + 0.2f) * cap / 2
            val lines = ArrayList<FloatArray>()
            for (gl in letters) {
                for (a in loopsOf(gl.lines)) lines += FloatArray(a.size) {
                    val up = 1 - a[it or 1]
                    if (it and 1 == 0) at + (a[it] + up * 0.2f) * cap else base - up * cap
                }
                at += (gl.w + step) * cap
            }
            under += Shape(lines, pen * cap + p.z * 0.17f, 0xFF1A1430.toInt(), closed = false)
            under += Shape(lines, pen * cap, white, closed = false)
        }
        return Drawing(under, over, lifts)
    }

    private fun weights(t: Float, v: FloatArray) {
        v[0] = ((-t + 2) * t - 1) * t / 2; v[1] = ((3 * t - 5) * t * t + 2) / 2
        v[2] = ((-3 * t + 4) * t + 1) * t / 2; v[3] = (t - 1) * t * t / 2
    }

    /** One lifted text or type chip at its size in the view (w x h, ARGB, straight alpha): sampled smoothly (Catmull-Rom),
     * then the letters cut sharp at that size. */
    fun liftArt(f: N3dsUsum.Frame, l: Lift, w: Int, h: Int): IntArray {
        val out = IntArray(w * h)
        val x0 = l.x.toInt() - 2; val y0 = l.y.toInt() - 2
        val sw = l.w.toInt() + 5; val sh = l.h.toInt() + 5
        // the source, once: ink for a text, and its colours
        val src = FloatArray(sw * sh * 4)
        val pol = polarity(f, l.kind, l.bar)
        for (y in 0 until sh) for (x in 0 until sw) {
            val xx = (x0 + x).coerceIn(0, N3dsPlacer.TOUCH_W - 1)
            val yy = (y0 + y).coerceIn(0, N3dsPlacer.TOUCH_H - 1)
            val c = f.at(xx, yy)
            val at = (y * sw + x) * 4
            src[at] = if (l.kind == LiftKind.CHIP) 0f else ink(l.kind, f, l.bar, xx, yy, pol)
            src[at + 1] = r(c).toFloat(); src[at + 2] = g(c).toFloat(); src[at + 3] = b(c).toFloat()
        }
        val wx = FloatArray(4); val wy = FloatArray(4); val v = FloatArray(4)
        fun ch(c: Float) = (c.coerceIn(0f, 255f) + 0.5f).toInt()
        for (y in 0 until h) {
            val sy = (y + 0.5f) / h * l.h + (l.y - y0) - 0.5f
            val iy = sy.toInt()
            weights(sy - iy, wy)
            for (x in 0 until w) {
                val sx = (x + 0.5f) / w * l.w + (l.x - x0) - 0.5f
                val ix = sx.toInt()
                weights(sx - ix, wx)
                v.fill(0f)
                for (j in 0 until 4) for (i in 0 until 4) {
                    val at = ((iy - 1 + j).coerceIn(0, sh - 1) * sw + (ix - 1 + i).coerceIn(0, sw - 1)) * 4
                    val k = wx[i] * wy[j]
                    for (c in 0 until 4) v[c] += src[at + c] * k
                }
                var a: Float
                var rr = 255f; var gg = 255f; var bb = 255f
                if (l.kind == LiftKind.CHIP) {  // the type's own chip, inside its rounded end
                    val hw = w * 0.474f; val hh = h * 0.43f
                    val qx = max(abs(x + 0.5f - w * 0.495f) - (hw - hh), 0f)
                    val qy = y + 0.5f - h * 0.485f
                    a = (hh - sqrt(qx * qx + qy * qy) + 0.5f).coerceIn(0f, 1f)
                    rr = v[1]; gg = v[2]; bb = v[3]
                } else {
                    val lo = if (l.kind == LiftKind.EFFECT) 100f else 112f
                    val hi = if (l.kind == LiftKind.EFFECT) 180f else 205f
                    a = ((v[0] - lo) / (hi - lo)).coerceIn(0f, 1f)
                    a = a * a * (3 - 2 * a)
                    if (l.kind == LiftKind.EFFECT) {
                        val mx = maxOf(v[1], v[2], max(v[3], 1f))
                        rr = v[1] * 255 / mx; gg = v[2] * 255 / mx; bb = v[3] * 255 / mx
                    }
                }
                if (a <= 0.003f) continue
                out[y * w + x] = ((a * 255 + 0.5f).toInt() shl 24) or (ch(rr) shl 16) or (ch(gg) shl 8) or ch(bb)
            }
        }
        return out
    }
}

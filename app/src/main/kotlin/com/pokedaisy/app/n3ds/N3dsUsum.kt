package com.pokedaisy.app.n3ds

import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min

/**
 * ONE SCREEN's battle buttons, X menu and touch-screen pages for Ultra Sun and Ultra Moon: a port of the desktop's
 * linux/n3ds/n3ds_usum.h, n3ds_usum_xmenu.h and n3ds_usum_page.h, which follow FullDex's Ultra Sun / Ultra Moon add-on
 * (tools/pc/usum-addon/usumfix.c, github.com/mamesj/fulldex, GPL-3.0, by mamesj): see docs/CREDITS.md.
 *
 * The touch screen is read (320 x 240 or a whole multiple, ARGB), its battle screen told apart by a few of its pixels
 * ([readScene]), and the buttons redrawn as pieces cut out of it along their own outlines at the bottom right of the top
 * screen ([place]); a press on a piece presses the same spot ([tap]). The X menu ([readXMenu]) is drawn anew at the
 * right of the top screen ([placeXMenu]); a page ([readPage]) shows the touch screen alone. Pure (no Android), so
 * N3dsUsumTest checks it against the desktop's numbers.
 */
object N3dsUsum {
    private const val TW = N3dsPlacer.TOUCH_W
    private const val TH = N3dsPlacer.TOUCH_H

    fun isUsum(titleId: Long): Boolean {
        val lo = titleId and 0xFFFFFFFFL
        return lo == 0x001B5000L || lo == 0x001B5100L || lo == 0x0FF5B100L  // Ultra Sun, Ultra Moon, Prismatic Moon
    }

    /** Sun and Moon: the same battle screens in the same places with other art, and an X menu of their own (measured on
     * the English Sun); the readers take sm for them. */
    fun isSm(titleId: Long): Boolean {
        val lo = titleId and 0xFFFFFFFFL
        return lo == 0x00164800L || lo == 0x00175E00L
    }

    // ---- the touch screen, as read
    class Frame(val px: IntArray, val w: Int, val h: Int) {
        val ok = px.size >= w * h && w >= TW && h >= TH
        val sx = if (ok) w / TW else 1
        val sy = if (ok) h / TH else 1
        fun at(x: Int, y: Int): Int = px[y * sy * w + x * sx]
    }

    private fun r(p: Int) = p shr 16 and 255
    private fun g(p: Int) = p shr 8 and 255
    private fun b(p: Int) = p and 255

    class Pt(val x: Int, val y: Int, val r: Int, val g: Int, val b: Int)
    private fun pts(vararg v: Int) = List(v.size / 5) { Pt(v[it * 5], v[it * 5 + 1], v[it * 5 + 2], v[it * 5 + 3], v[it * 5 + 4]) }
    private fun xy(vararg v: Int) = List(v.size / 2) { intArrayOf(v[it * 2], v[it * 2 + 1]) }

    // (usumfix.c PT_*)
    val PT_ARENA = pts(37, 1, 8, 109, 149, 33, 9, 49, 193, 221, 25, 2, 34, 190, 222, 38, 13, 16, 157, 197,
        286, 9, 49, 193, 221, 280, 0, 8, 106, 149, 293, 3, 65, 205, 230, 281, 23, 126, 219, 255)
    val PT_ARENA_DIM = pts(38, 0, 2, 31, 44, 4, 10, 29, 46, 75, 12, 2, 32, 45, 72, 12, 10, 30, 47, 71,
        289, 3, 2, 33, 44, 280, 3, 2, 32, 46, 296, 3, 63, 75, 75, 317, 20, 75, 74, 75)
    /** Sun's own, at the same points. */
    val PT_ARENA_SM = pts(37, 1, 111, 145, 163, 33, 9, 41, 166, 255, 25, 2, 41, 199, 214, 38, 13, 109, 144, 163,
        286, 9, 148, 189, 251, 280, 0, 180, 227, 252, 293, 3, 150, 189, 252, 281, 23, 170, 224, 252)
    val PT_ARENA_DIM_SM = pts(38, 0, 2, 31, 44, 4, 10, 29, 46, 75, 12, 2, 32, 45, 72, 12, 10, 30, 47, 71,
        289, 3, 44, 56, 74, 280, 3, 44, 56, 74, 296, 3, 63, 75, 75, 317, 20, 75, 74, 75)
    val PT_WAIT = pts(59, 0, 160, 168, 250, 53, 1, 163, 154, 253, 275, 1, 158, 158, 255, 260, 2, 173, 189, 255,
        56, 238, 134, 150, 241, 50, 238, 124, 132, 239, 277, 239, 123, 164, 247, 268, 239, 140, 165, 255,
        131, 135, 222, 246, 197, 186, 101, 231, 239, 222)
    val PT_RUN = pts(128, 221, 79, 236, 236, 194, 212, 72, 236, 236, 133, 221, 71, 233, 236, 125, 224, 71, 232, 230,
        137, 223, 71, 232, 230, 121, 222, 79, 236, 229, 198, 213, 79, 242, 229, 130, 225, 71, 229, 230)
    val PT_BACK = pts(11, 222, 255, 255, 255, 4, 221, 107, 190, 255, 17, 222, 189, 227, 255, 23, 222, 107, 190, 255,
        32, 221, 254, 247, 240, 35, 230, 255, 255, 255, 15, 231, 231, 247, 255, 0, 231, 74, 182, 255)
    val PT_ICIRC = pts(159, 77, 34, 153, 255, 147, 82, 85, 187, 255, 153, 82, 85, 187, 255, 161, 83, 85, 187, 255)
    val PT_HEX = listOf(
        pts(68, 42, 255, 255, 255, 74, 42, 255, 255, 255, 106, 43, 255, 255, 255, 46, 42, 255, 255, 255, 84, 43, 255, 255, 255),
        pts(233, 42, 255, 255, 255, 239, 42, 255, 255, 255, 252, 43, 255, 255, 255, 218, 43, 255, 255, 255, 246, 42, 255, 255, 255),
        pts(84, 128, 25, 127, 93, 124, 128, 25, 127, 93, 118, 128, 25, 127, 93, 76, 128, 25, 127, 93, 99, 128, 25, 127, 93),
        pts(274, 130, 13, 115, 81, 268, 130, 13, 115, 81, 209, 130, 15, 117, 83, 186, 130, 15, 117, 83, 180, 130, 15, 114, 81),
    )
    val PT_YESNO = pts(230, 98, 0, 76, 164, 257, 98, 0, 76, 164, 302, 82, 0, 255, 162, 212, 98, 0, 76, 164,
        218, 98, 0, 76, 164, 74, 165, 120, 232, 255, 182, 165, 120, 232, 255, 165, 165, 120, 232, 255,
        80, 165, 120, 232, 255, 148, 165, 120, 232, 255)
    /** A move's details: white on its labels (MZ_PT for a Z-move's). */
    private val MI_PT = xy(210, 65, 185, 64, 189, 65, 209, 69, 199, 91, 192, 90, 180, 88, 197, 87, 221, 105, 170, 102,
        197, 107, 206, 107, 23, 88, 28, 88, 26, 83, 21, 82)
    private val MZ_PT = xy(35, 73, 31, 73, 27, 73, 37, 75, 24, 75, 43, 78, 51, 68, 54, 71, 192, 69, 165, 69, 160, 70,
        186, 68, 232, 171, 236, 171, 240, 171, 244, 171)
    /** FIGHT's lettering: points on its dark plate and on its light letters. */
    private val FIGHT_PLATE = xy(267, 114, 277, 116, 267, 117, 255, 118, 296, 118, 276, 119, 260, 120, 283, 121, 282, 123, 265, 127)
    private val FIGHT_FILL = xy(286, 113, 304, 114, 282, 115, 309, 116, 250, 119, 249, 121, 248, 122, 281, 123, 284, 126, 296, 129)

    fun ptsFrac(f: Frame, p: List<Pt>, dx: Int, dy: Int, tol: Int): Float {
        var ok = 0
        for (q in p) {
            val x = q.x + dx
            val y = q.y + dy
            if (x < 0 || y < 0 || x >= TW || y >= TH) continue
            val c = f.at(x, y)
            if (abs(r(c) - q.r) <= tol && abs(g(c) - q.g) <= tol && abs(b(c) - q.b) <= tol) ok++
        }
        return if (p.isEmpty()) 0f else ok.toFloat() / p.size
    }

    private enum class Kind { FIGHT, FIGHT2, GOLD, BAG, BRIGHT, RED, RUN, TABBLUE, PURPLE, ORANGE, ORANGE2, BAG_SM }

    private fun pxIs(k: Kind, R: Int, G: Int, B: Int) = when (k) {
        Kind.FIGHT -> R > 150 && G < R - 60
        Kind.FIGHT2 -> R > 150 && G < R - 40
        Kind.GOLD -> R > 200 && G > 160 && B < 120
        Kind.BAG -> R > 220 && G > 120 && B < 160 && G > B + 60  // orange, pulsing to a pale yellow under the cursor
        Kind.BAG_SM -> R > 150 && G > 120 && B < 90 && R >= G - 10  // olive yellow
        Kind.ORANGE -> R > 230 && G > 120 && G < 190 && B < 90
        Kind.ORANGE2 -> R > 220 && G > 60 && G < 160 && B < 100
        Kind.BRIGHT -> R + G + B > 450
        Kind.RED -> R > 190 && G < 90 && B < 90
        Kind.RUN -> B > 180 && R < 130 && B > G
        Kind.TABBLUE -> B > 150 && R < 60 && G < 150
        Kind.PURPLE -> R > 110 && B > 140 && G < 100 && R > G + 40
    }

    private fun regionFrac(f: Frame, x0: Int, y0: Int, x1: Int, y1: Int, k: Kind): Float {
        var n = 0
        var ok = 0
        var y = y0
        while (y < y1) {
            var x = x0
            while (x < x1) {
                val c = f.at(x, y)
                n++
                if (pxIs(k, r(c), g(c), b(c))) ok++
                x += 2
            }
            y += 2
        }
        return if (n == 0) 0f else ok.toFloat() / n
    }

    private fun redIn(f: Frame, x0: Int, y0: Int, x1: Int, y1: Int): Boolean {
        var n = 0
        for (y in y0 until y1) for (x in x0 until x1) {
            if (x < 0 || y < 0 || x >= TW || y >= TH) continue
            val c = f.at(x, y)
            if (pxIs(Kind.RED, r(c), g(c), b(c))) n++
        }
        return n >= 8
    }

    // ---- outlines on the touch screen (usumfix.c POLY_*)
    class Poly(val p: List<FloatArray>) {
        val n get() = p.size
        /** Its bounds, kept inside the touch screen: x0, y0, x1, y1. */
        val box: FloatArray by lazy {
            val b = floatArrayOf(1e9f, 1e9f, -1e9f, -1e9f)
            for (q in p) {
                b[0] = min(b[0], q[0]); b[1] = min(b[1], q[1]); b[2] = max(b[2], q[0]); b[3] = max(b[3], q[1])
            }
            b[0] = max(b[0], 0f); b[1] = max(b[1], 0f); b[2] = min(b[2], TW.toFloat()); b[3] = min(b[3], TH.toFloat())
            b
        }

        /** Inside it, or within gap of its edge. */
        fun has(x: Float, y: Float, gap: Float): Boolean {
            var inside = false
            var j = n - 1
            for (i in 0 until n) {
                val xi = p[i][0]; val yi = p[i][1]; val xj = p[j][0]; val yj = p[j][1]
                if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) inside = !inside
                j = i
            }
            if (inside || gap <= 0) return inside
            j = n - 1
            for (i in 0 until n) {
                val ax = p[j][0]; val ay = p[j][1]; val bx = p[i][0]; val by = p[i][1]
                val dx = bx - ax; val dy = by - ay; val l = dx * dx + dy * dy
                val t = (if (l > 0) ((x - ax) * dx + (y - ay) * dy) / l else 0f).coerceIn(0f, 1f)
                val ex = ax + t * dx - x; val ey = ay + t * dy - y
                if (ex * ex + ey * ey <= gap * gap) return true
                j = i
            }
            return false
        }
    }

    fun poly(vararg v: Float) = Poly(List(v.size / 2) { floatArrayOf(v[it * 2], v[it * 2 + 1]) })

    val POLY_MON = poly(-1f, 84f, 68f, 84f, 81f, 120f, 68f, 156f, -1f, 156f)
    val POLY_FIGHT = poly(321f, 84f, 251f, 84f, 239f, 120f, 251f, 156f, 321f, 156f)
    val POLY_RUN = poly(85f, 241f, 105f, 197f, 215f, 197f, 235f, 241f)
    val POLY_MON_W = poly(-1f, 62f, 56f, 62f, 66f, 72f, 77f, 114f, -1f, 114f)
    val POLY_BAG_W = poly(-1f, 128f, 79f, 128f, 71f, 166f, 59f, 179f, -1f, 212f)
    val POLY_FIGHT_T = poly(321f, 60f, 263f, 60f, 256f, 66f, 242f, 120f, 256f, 172f, 278f, 190f, 321f, 190f)
    /** Sun and Moon's: the three plates and RUN a little larger, with rounder ends. */
    val POLY_MON_SM = poly(-1f, 38f, 62f, 38f, 71f, 42f, 79f, 64f, 79f, 74f, 73f, 102f, 67f, 114f, 58f, 118f, -1f, 118f)
    val POLY_BAG_SM = poly(-1f, 122f, 62f, 122f, 71f, 126f, 79f, 148f, 79f, 158f, 73f, 186f, 71f, 194f, 62f, 201f, -1f, 201f)
    val POLY_FIGHT_SM = poly(321f, 34f, 270f, 34f, 262f, 37f, 258f, 43f, 242f, 104f, 242f, 133f, 257f, 190f, 262f, 197f, 270f, 201f, 321f, 201f)
    val POLY_RUN_SM = poly(80f, 241f, 88f, 203f, 96f, 193f, 224f, 193f, 232f, 203f, 240f, 241f)
    /** The quick ball's corner, with its Y badge standing out at the foot right. */
    val POLY_BALL = poly(-1f, -1f, 36f, -1f, 37f, 14f, 41f, 19f, 41f, 27f, 36f, 32f, 28f, 32f, 24f, 30f, -1f, 30f)
    val POLY_WEATHER = poly(121f, -1f, 199f, -1f, 196f, 21f, 185f, 33f, 135f, 33f, 124f, 21f)
    val POLY_BIG = poly(-1f, 16f, 80f, 50f, 126f, 120f, 80f, 190f, -1f, 212f)
    val POLY_BACK = poly(-1f, 211.5f, 35.5f, 211.5f, 35.5f, 241f, -1f, 241f)
    val POLY_YES = poly(8f, 73f, 306f, 73f, 306f, 104f, 8f, 104f)
    val POLY_NO = poly(10f, 139f, 304f, 139f, 304f, 169f, 10f, 169f)
    val POLY_MOVEINFO = poly(-1f, 36f, 321f, 36f, 321f, 205f, -1f, 205f)

    /**
     * A move's bar. The effectiveness tab at its foot right hangs 4 below it, over the next bar's top: each bar takes
     * its own tab and leaves the one above it behind.
     */
    fun polyBar(bar: Int): Poly {
        val t = 22f + 50 * bar
        val u = if (bar > 0) t + 4 else t
        return poly(144f, t, 234f, t, 238f, u, 321f, u, 321f, t + 54, 238f, t + 54, 234f, t + 50, 161f, t + 50, 145f, t + 28)
    }

    /** A Z-move's gold bar, over its own move's. */
    fun polyZbar(bar: Int): Poly {
        val t = 23f + 50 * bar
        return poly(53f, t, 321f, t, 321f, t + 53, 68f, t + 53, 53f, t + 31)
    }

    fun polyHex(i: Int): Poly {
        val x0 = if (i and 1 != 0) 165f else 12f
        val y0 = if (i < 2) 42f else 126f
        return poly(x0, y0 + 36, x0 + 16, y0, x0 + 126, y0, x0 + 142, y0 + 36, x0 + 126, y0 + 72, x0 + 16, y0 + 72)
    }

    private val HEXES = List(4) { polyHex(it) }

    // ---- the scene (usumfix.c read_scene)
    enum class State { NONE, IDLE, CMD, MOVES, ZMOVE, TARGETS, YESNO, MOVEINFO }

    /** The arena's info buttons: the foes' and ours, left and right as in a double battle. */
    val INFO_AT = listOf(floatArrayOf(130.5f, 52.5f), floatArrayOf(182.5f, 60.5f), floatArrayOf(98.5f, 122.5f), floatArrayOf(150.5f, 130.5f))

    /** One with the Pokemon beside it. */
    fun infoChip(i: Int): Poly {
        val cx = INFO_AT[i][0]
        val cy = INFO_AT[i][1]
        return poly(cx - 9, cy - 3, cx - 3, cy - 9, cx + 36, cy - 9, cx + 40, cy - 5, cx + 40, cy + 36, cx - 9, cy + 36)
    }

    /** The commands' cursor, a red arrow at each one's inner end: FIGHT, POKEMON, BAG, RUN. */
    private val ARROW = listOf(intArrayOf(228, 95, 243, 135), intArrayOf(55, 45, 86, 115), intArrayOf(55, 128, 86, 195), intArrayOf(145, 185, 175, 210))

    /** Ultra Sun and Ultra Moon's: a patch of each command, and its colour there without the cursor (FIGHT: green + blue,
     * the others: green). */
    private val PULSE = listOf(intArrayOf(262, 130, 316, 160, 68), intArrayOf(5, 92, 55, 120, 130), intArrayOf(5, 135, 55, 175, 200), intArrayOf(110, 222, 200, 238, 131))

    /** sm: Sun / Moon's art. */
    class Scene(val sm: Boolean = false) {
        var state = State.NONE
        var bag = false; var ball = false; var weather = false; var run = false; var back = false
        val info = BooleanArray(4)
        val bars = BooleanArray(4)
        /** Z-moves: the bars that turned gold, the rest darkened behind them. */
        val gold = BooleanArray(4)
        var big = false; var bigOn = false
        /** The game's cursor: move 0-3 or 4 the big button; target 0-3; command 0 FIGHT, 1 POKEMON, 2 BAG, 3 RUN. */
        var sel = -1
        var zinfo = false
        val battle get() = state != State.NONE
    }

    private val BOX = xy(60, 10, 150, 10, 250, 10, 60, 30, 150, 30, 250, 30, 100, 3, 200, 3)

    /** The message box across the top (dark brown, its lighter rim above): the save question and the other pages'
     * questions, never a battle's screens. */
    private fun messageBox(f: Frame): Boolean {
        var box = 0
        for ((i, q) in BOX.withIndex()) {
            val c = f.at(q[0], q[1])
            val R = if (i < 6) 51 else 163; val G = if (i < 6) 43 else 139; val B = if (i < 6) 36 else 106
            if (abs(r(c) - R) <= 20 && abs(g(c) - G) <= 20 && abs(b(c) - B) <= 20) box++
        }
        return box >= 7
    }

    fun readScene(f: Frame, sm: Boolean = false): Scene {
        val s = Scene(sm)
        if (!f.ok || messageBox(f)) return s  // (Sun's save question has a move's details' white points)
        fun white(p: List<IntArray>) = p.count { val c = f.at(it[0], it[1]); r(c) >= 200 && g(c) >= 200 && b(c) >= 200 }
        if (white(MI_PT) * 8 >= 16 * 7) return s.also { it.state = State.MOVEINFO }
        if (white(MZ_PT) * 16 >= 16 * 15) return s.also { it.state = State.MOVEINFO; it.zinfo = true }
        val lit = ptsFrac(f, if (sm) PT_ARENA_SM else PT_ARENA, 0, 0, 36)
        val dim = ptsFrac(f, if (sm) PT_ARENA_DIM_SM else PT_ARENA_DIM, 0, 0, 36)
        val back = ptsFrac(f, PT_BACK, 0, 0, 36)
        if (dim >= 0.75f && back >= 0.75f) {
            var nb = 0
            var hexes = 0
            for (bar in 0 until 4) { s.bars[bar] = ptsFrac(f, PT_ICIRC, 0, 50 * (bar - 1), 36) >= 0.75f; if (s.bars[bar]) nb++ }
            for (i in 0 until 4) if (ptsFrac(f, PT_HEX[i], 0, 0, 36) >= 0.6f) hexes++
            // The Z-move's gold bar first: behind it the plates' edges can read as targets (seen on Ultra Moon).
            // Each stands in its own move's place, the arrow at its left end.
            for (bar in 0 until 4) {
                s.gold[bar] = !s.bars[bar] && regionFrac(f, 100, 32 + 50 * bar, 300, 64 + 50 * bar, Kind.GOLD) > 0.5f
                if (s.gold[bar] && (s.sel < 0 || redIn(f, 46, 36 + 50 * bar, 72, 60 + 50 * bar))) s.sel = bar
            }
            if (s.gold.any { it }) {
                s.state = State.ZMOVE
                s.bars.fill(true)
            } else if (hexes > 0 && nb == 0) {
                s.state = State.TARGETS
                // The arrow left of a target's tip: its red outside the plates (inside, the foes' own red would count).
                var best = 0
                for (i in 0 until 4) {
                    val tx = if (i and 1 != 0) 165f else 13f
                    val ty = if (i < 2) 78.5f else 162.5f
                    var n = 0
                    for (y in ty.toInt() - 14..ty.toInt() + 14) for (x in tx.toInt() - 14..tx.toInt() + 10) {
                        if (x < 0 || y < 0 || x >= TW || y >= TH) continue
                        val c = f.at(x, y)
                        if (!pxIs(Kind.RED, r(c), g(c), b(c))) continue
                        if (HEXES.none { it.has(x + 0.5f, y + 0.5f, 0.5f) }) n++
                    }
                    if (n > best) { best = n; s.sel = i }
                }
            } else if (s.bars[0]) {
                s.state = State.MOVES
                s.big = regionFrac(f, 10, 60, 90, 170, Kind.BRIGHT) > 0.3f
                s.bigOn = s.big && regionFrac(f, 84, 20, 140, 60, Kind.PURPLE) + regionFrac(f, 126, 60, 142, 180, Kind.PURPLE) +
                    regionFrac(f, 84, 180, 140, 215, Kind.PURPLE) > 0.12f
                for (bar in 0 until 4) if (s.bars[bar] && redIn(f, 142, 38 + 50 * bar, 160, 56 + 50 * bar)) s.sel = bar
                if (s.big && redIn(f, 8, 92, 30, 112)) s.sel = 4
            }
        } else if (dim >= 0.75f) {
            if (ptsFrac(f, PT_YESNO, 0, 0, 36) >= 0.8f) {
                s.state = State.YESNO
            } else {
                // The commands, darkened on the way in or out: FIGHT's lettering still lighter than its plate.
                var d = 0f
                var l = 0f
                for (i in 0 until 10) {
                    var c = f.at(FIGHT_PLATE[i][0], FIGHT_PLATE[i][1])
                    d += (0.299f * r(c) + 0.587f * g(c) + 0.114f * b(c)) / 255
                    c = f.at(FIGHT_FILL[i][0], FIGHT_FILL[i][1])
                    l += (0.299f * r(c) + 0.587f * g(c) + 0.114f * b(c)) / 255
                }
                if (l / 10 - d / 10 >= 0.12f) s.state = State.CMD
            }
        } else if (ptsFrac(f, PT_WAIT, 0, 0, 30) >= 0.8f) {
            s.state = State.IDLE
        } else if (lit >= 0.75f) {
            s.state = if (regionFrac(f, 262, 36, 316, 76, Kind.FIGHT) >= 0.2f && regionFrac(f, 262, 160, 316, 200, Kind.FIGHT2) >= 0.2f)
                State.CMD else State.IDLE
        }
        if (s.state == State.CMD) {
            // (no arrow while the touch screen is used)
            var best = 12
            for ((i, a) in ARROW.withIndex()) {
                var n = 0
                for (y in a[1] until a[3]) for (x in a[0] until a[2]) { val c = f.at(x, y); if (pxIs(Kind.RED, r(c), g(c), b(c))) n++ }
                if (n >= best) { best = n + 1; s.sel = i }
            }
            s.bag = regionFrac(f, 5, 135, 55, 175, if (sm) Kind.BAG_SM else Kind.BAG) >= 0.5f
            // Ultra Sun and Ultra Moon draw no arrow: the command under the cursor pulses brighter than it rests.
            if (s.sel < 0 && !sm && s.bag) {
                var most = 6f  // the pulse's faintest is 12 or more above rest; resting, each is within 1
                for ((i, a) in PULSE.withIndex()) {
                    var gg = 0
                    var bb = 0
                    for (y in a[1] until a[3]) for (x in a[0] until a[2]) { val c = f.at(x, y); gg += g(c); bb += b(c) }
                    val up = (if (i == 0) gg + bb else gg).toFloat() / ((a[2] - a[0]) * (a[3] - a[1])) - a[4]
                    if (up >= most) { most = up; s.sel = i }
                }
            }
            s.ball = regionFrac(f, 27, 19, 38, 30, Kind.ORANGE) >= 0.3f
            s.weather = regionFrac(f, 128, 8, 191, 18, Kind.TABBLUE) >= 0.5f
            s.run = ptsFrac(f, PT_RUN, 0, 0, 36) >= 0.5f
            s.back = ptsFrac(f, PT_BACK, 0, 0, 36) >= 0.75f
            for (i in 0 until 4) {
                val cx = INFO_AT[i][0].toInt()
                val cy = INFO_AT[i][1].toInt()
                val c = f.at(cx, cy)
                s.info[i] = regionFrac(f, cx - 7, cy - 7, cx + 8, cy + 8, Kind.ORANGE2) >= 0.3f && r(c) > 200 && g(c) > 200 && b(c) > 200
            }
        }
        return s
    }

    // ---- the layout (usumfix.c lay_*): pieces placed over the top screen, in window pixels
    const val F_NONE = 0
    const val F_DARK = 1
    const val F_LIGHT = 2

    class Piece(val poly: Poly, var x: Float, var y: Float, val k: Float, val frame: Int, val hit: Boolean) {
        var lit = false; var on = false; var opensTouch = false
        var alpha = 1f; var fx = -1f; var fy = -1f
        val w get() = (poly.box[2] - poly.box[0]) * k
        val h get() = (poly.box[3] - poly.box[1]) * k
    }

    class Layout(val state: State = State.NONE, val pieces: List<Piece> = emptyList()) {
        /** A battle screen: the touch screen stays put away. */
        val shown get() = state != State.NONE
    }

    private class Placer(val lw: Float, val lh: Float) {
        val out = ArrayList<Piece>()
        fun add(p: Poly, x: Float, y: Float, k: Float, frame: Int, hit: Boolean) = Piece(p, x, y, k, frame, hit).also { out += it }
        fun w(p: Poly, k: Float) = (p.box[2] - p.box[0]) * k
        fun h(p: Poly, k: Float) = (p.box[3] - p.box[1]) * k

        fun runPoly(s: Scene) = if (s.sm) POLY_RUN_SM else POLY_RUN

        fun bottomRow(s: Scene, k: Float, mid: Float, bottom: Float, wr: Float, hr: Float) {
            if (s.run || !s.back) {
                add(runPoly(s), mid - wr / 2, bottom - hr, k, F_DARK or F_LIGHT, true)
            } else {  // a second Pokemon's turn: back in RUN's place
                val kb = 1.35f * k
                add(POLY_BACK, mid - w(POLY_BACK, kb) / 2, bottom - h(POLY_BACK, kb), kb, F_DARK or F_LIGHT, true).apply { fx = 13.5f; fy = 224.5f }
            }
        }

        fun weather(s: Scene, k: Float, mid: Float, top: Float) {
            if (!s.weather) return
            val kw = 0.8f * k
            add(POLY_WEATHER, mid - w(POLY_WEATHER, kw) / 2, top - h(POLY_WEATHER, kw), kw, F_DARK or F_LIGHT, true).opensTouch = true
        }

        fun info(s: Scene, k: Float, right: Float, bottom: Float) {
            val gap = 4 * k
            var y = bottom
            for (i in 3 downTo 0) {
                if (!s.info[i]) continue
                val cx = INFO_AT[i][0]
                val cy = INFO_AT[i][1]
                val chip = infoChip(i)
                val cw = w(chip, k)
                val ch = h(chip, k)
                add(chip, right - cw, y - ch, k, F_DARK or F_LIGHT, true).apply { fx = cx; fy = cy; opensTouch = true }
                y -= ch + gap
                if (i == 2 && (s.info[0] || s.info[1])) y -= 2 * gap
            }
        }

        fun commands(s: Scene, u: Float) {
            val right = lw - 22 * u
            val bottom = lh - 16 * u
            if (!s.bag) {  // the Battle Tree: POKEMON and FIGHT side by side, RUN (or back) under them
                val k = 1.5f * u
                val gap = 6 * k
                val wm = w(POLY_MON, k); val wf = w(POLY_FIGHT, k); val hf = h(POLY_FIGHT, k)
                val wr = w(runPoly(s), k); val hr = h(runPoly(s), k)
                val rowy = bottom - hr - gap - hf
                val mid = right - wf - gap / 2
                add(POLY_MON, right - wf - gap - wm, rowy, k, F_DARK or F_LIGHT, true).opensTouch = true
                add(POLY_FIGHT, right - wf, rowy, k, F_DARK or F_LIGHT, true)
                bottomRow(s, k, mid, bottom, wr, hr)
                weather(s, k, mid, rowy - gap)
                info(s, 0.9f * u, right - wf - gap - wm - 2 * gap, bottom)
                return
            }
            // With BAG: POKEMON over BAG as in the game, FIGHT beside them, RUN (or back) under, the quick ball by RUN.
            val mon = if (s.sm) POLY_MON_SM else POLY_MON_W
            val bag = if (s.sm) POLY_BAG_SM else POLY_BAG_W
            val fight = if (s.sm) POLY_FIGHT_SM else POLY_FIGHT_T
            val k = 1.3f * u
            val gap = 5 * k
            val wm = w(mon, k); val hm = h(mon, k); val wb = w(bag, k); val hb = h(bag, k)
            val wf = w(fight, k); val hf = h(fight, k); val wr = w(runPoly(s), k); val hr = h(runPoly(s), k)
            val lh2 = hm + gap + hb
            val colh = max(lh2, hf)
            val top = bottom - hr - gap - colh
            val lwid = max(wm, wb)
            val lx = right - wf - gap - lwid
            add(mon, lx, top + (colh - lh2) / 2, k, F_DARK or F_LIGHT, true).opensTouch = true
            add(bag, lx, top + (colh - lh2) / 2 + hm + gap, k, F_DARK or F_LIGHT, true).opensTouch = true
            add(fight, right - wf, top + (colh - hf) / 2, k, F_DARK or F_LIGHT, true)
            val mid = (lx + right) / 2
            bottomRow(s, k, mid, bottom, wr, hr)
            var left = lx
            if (s.ball) {
                val kb = 1.2f * k
                val wl = w(POLY_BALL, kb)
                add(POLY_BALL, mid - wr / 2 - gap * 2 - wl, bottom - h(POLY_BALL, kb), kb, F_DARK or F_LIGHT, true).opensTouch = true  // its picker
                left = min(left, mid - wr / 2 - gap * 2 - wl)
            }
            weather(s, k, mid, top - gap)
            info(s, 0.9f * u, left - 2 * gap, bottom)
        }

        /** A clean back button (the game's own, bottom left of the touch screen). */
        fun backButton(x: Float, bottom: Float, u: Float) {
            val kb = 60 * u / 36.5f
            add(POLY_BACK, x - w(POLY_BACK, kb), bottom - h(POLY_BACK, kb), kb, F_DARK or F_LIGHT, true).apply { fx = 13.5f; fy = 224.5f }
        }

        fun moves(s: Scene, u: Float) {
            val k = 1.25f * u
            // Apart by more than the gold ring round the choice, and in from the picture's edges by more than ring and shadow.
            val gap = 7 * k
            val bottom = lh - 20 * u
            val right = lw - 10 * u
            val wbar = w(polyBar(0), k)
            val hbar = h(polyBar(0), k)
            val n = s.bars.count { it }
            val top = bottom - n * hbar - (n - 1) * gap
            val stackLeft = right - wbar
            var y = top
            var leftEdge = stackLeft
            for (bar in 0 until 4) {
                if (!s.bars[bar]) continue
                val zb = s.state == State.ZMOVE
                if (zb && s.gold[bar]) {  // a Z-move in its own move's place
                    val wz = w(polyZbar(bar), k)
                    add(polyZbar(bar), right - wz, y + k, k, F_DARK, true).lit = s.sel == bar
                    leftEdge = right - wz
                    y += hbar + gap
                    continue
                }
                add(polyBar(bar), stackLeft, y, k, F_DARK, !zb).apply { lit = s.sel == bar; if (zb) alpha = 0.55f }
                y += hbar + gap
            }
            if (s.big && s.state == State.MOVES) {  // Z-Power / Mega Evolution / Ultra Burst, a column beside the moves
                val kg = min((bottom - top) / h(POLY_BIG, 1f), 108 * u / w(POLY_BIG, 1f))
                val g = add(POLY_BIG, stackLeft - 12 * u - w(POLY_BIG, kg), bottom - h(POLY_BIG, kg), kg, F_DARK or F_LIGHT, true)
                g.fx = 50f; g.fy = 110f; g.lit = s.sel == 4 && !s.bigOn; g.on = s.bigOn
                leftEdge = g.x
            }
            backButton(leftEdge - 12 * u, bottom, u)
        }

        fun targets(s: Scene, u: Float) {
            val k = 1.1f * u
            val gx = 10 * u
            val gy = 8 * u
            val right = lw - 20 * u
            val bottom = lh - 16 * u
            val wh = w(HEXES[0], k)
            val hh = h(HEXES[0], k)
            val gl = right - 2 * wh - gx
            val gt = bottom - 2 * hh - gy
            for (i in 0 until 4) add(HEXES[i], gl + (i and 1) * (wh + gx), gt + (i shr 1) * (hh + gy), k, F_DARK, true).lit = s.sel == i
            backButton(gl - 14 * u, bottom, u)
        }

        fun moveinfo(u: Float) {
            val k = 1.25f * u
            val x0 = lw - w(POLY_MOVEINFO, k)
            val y0 = lh - 14 * u - h(POLY_MOVEINFO, k)
            add(POLY_MOVEINFO, x0, y0, k, F_DARK, false)
            backButton(x0 - 14 * u, lh - 14 * u, u)
        }

        fun yesno(u: Float) {  // above the message box, at the right, like a choice box
            val k = 1.0f * u
            val gap = 8 * u
            val right = lw - 22 * u
            val bottom = lh - 142 * u
            val hn = h(POLY_NO, k)
            add(POLY_NO, right - w(POLY_NO, k), bottom - hn, k, F_NONE, true)
            add(POLY_YES, right - w(POLY_YES, k), bottom - hn - gap - h(POLY_YES, k), k, F_NONE, true)
        }
    }

    /** The pieces for scene s over a top screen at top (view pixels); scale multiplies FullDex's sizes. */
    fun place(s: Scene, top: N3dsBox, scale: Float = 1f): Layout {
        if (!top.shown || s.state == State.NONE) return Layout(s.state)
        val p = Placer(top.w.toFloat(), top.h.toFloat())
        val u = top.h / 720f * scale
        when (s.state) {
            State.CMD -> p.commands(s, u)
            State.MOVES, State.ZMOVE -> p.moves(s, u)
            State.TARGETS -> p.targets(s, u)
            State.YESNO -> p.yesno(u)
            State.MOVEINFO -> p.moveinfo(u)
            else -> {}  // between turns: nothing on screen
        }
        for (c in p.out) { c.x += top.x; c.y += top.y }
        return Layout(s.state, p.out)
    }

    /** A press on a piece: the touch-screen point to press; opensTouch: its answer is a touch-screen page. */
    fun tap(l: Layout, px: Int, py: Int): N3dsStrip.Tap? {
        for (i in l.pieces.indices.reversed()) {
            val c = l.pieces[i]
            if (!c.hit) continue
            val b = c.poly.box
            val sx = b[0] + (px - c.x) / c.k
            val sy = b[1] + (py - c.y) / c.k
            if (!c.poly.has(sx, sy, if (c.frame != 0) 2.5f else 1.0f)) continue
            val tx = if (c.fx >= 0) c.fx else sx.coerceIn(0f, (TW - 1).toFloat())
            val ty = if (c.fy >= 0) c.fy else sy.coerceIn(0f, (TH - 1).toFloat())
            return N3dsStrip.Tap(tx.toInt(), ty.toInt(), c.opensTouch)
        }
        return null
    }

    // ---- the X menu (n3ds_usum_xmenu.h)
    /** The options' bands: each row's pill (y0, y1) and label (y0, y1), each column's x. */
    val XM_ROWS = arrayOf(intArrayOf(27, 69, 69, 88), intArrayOf(88, 131, 131, 148), intArrayOf(148, 191, 191, 206))
    /** Sun and Moon's (measured on the English Sun): their columns, back and page arrows are the Ultra games', and SAVE is
     * one of the six options, not a bar. */
    val XM_ROWS_SM = arrayOf(intArrayOf(38, 74, 74, 94), intArrayOf(94, 130, 130, 150), intArrayOf(150, 186, 186, 207))
    fun xmRows(sm: Boolean) = if (sm) XM_ROWS_SM else XM_ROWS
    val XM_COLS = arrayOf(intArrayOf(14, 159), intArrayOf(161, 306))
    val XM_BACK = intArrayOf(0, 208, 36, 32)
    val XM_SAVE = intArrayOf(183, 208, 137, 32)
    val XM_BACK_TAP = intArrayOf(13, 224)
    val XM_SAVE_TAP = intArrayOf(250, 224)
    val XM_PAGE_TAP = arrayOf(intArrayOf(15, 15), intArrayOf(303, 15))
    private val XM_BG = xy(60, 12, 100, 12, 220, 12, 250, 12, 100, 22, 250, 22, 80, 225, 150, 225, 60, 232, 120, 212)
    private val XM_GAP = xy(160, 50, 160, 110, 160, 170)

    /** The background: Ultra Sun's yellow or Ultra Moon's blue. */
    fun xmBg(R: Int, G: Int, B: Int) = (R >= 200 && G >= 160 && R - B >= 25) || (B >= 200 && G >= 150 && B - R >= 60)
    /** Sun and Moon's: a frame of indigo round the edges, teal between the options. */
    fun smFrame(R: Int, G: Int, B: Int) = B >= 140 && B - R >= 95 && B - G >= 85
    fun smTeal(R: Int, G: Int, B: Int) = B >= 120 && B - R >= 60 && G - R >= 50 && R <= 145 && abs(G - B) <= 90
    private fun bgAt(f: Frame, x: Int, y: Int) = f.at(x, y).let { xmBg(r(it), g(it), b(it)) }

    class XMenu(val sm: Boolean = false) {
        var up = false
        var page = 0
        /** The other page has something new (its dot's green "!"). */
        var news = false
        /** The option under the game's cursor (0-5), -1 not seen. */
        var sel = -1
        val pill = BooleanArray(6)
        val label = BooleanArray(6)
        val clean get() = (0 until 6).all { pill[it] && label[it] }
    }

    private fun xmUp(f: Frame, sm: Boolean) = if (sm) {
        XM_BG.count { p -> f.at(p[0], p[1]).let { smFrame(r(it), g(it), b(it)) } } >= 9 &&
            XM_GAP.count { p -> f.at(p[0], p[1]).let { smTeal(r(it), g(it), b(it)) } } >= 2
    } else XM_BG.count { bgAt(f, it[0], it[1]) } >= 9 && XM_GAP.count { bgAt(f, it[0], it[1]) } >= 2

    fun readXMenu(f: Frame, sm: Boolean = false): XMenu {
        val m = XMenu(sm)
        if (!f.ok || !xmUp(f, sm)) return m
        m.up = true
        fun lum(x: Int, y: Int) = f.at(x, y).let { 299 * r(it) + 587 * g(it) + 114 * b(it) }
        val dot = if (sm) 22 else 15
        m.page = if (lum(144, dot) > lum(172, dot)) 0 else 1
        val oc = if (m.page != 0) 144 else 172
        var green = 0
        for (y in dot - 10 until dot + 8) for (x in oc + 4..oc + 18) {
            val c = f.at(x, y)
            if (g(c) > 120 && r(c) < 90 && b(c) < 120) green++
        }
        m.news = green >= 6
        // Sun and Moon's cursor is a full red, looked for in a smaller box clear of most of the pills' own red rings.
        val inset = if (sm) 21 else 13
        val side = if (sm) 10 else 16
        var best = 0
        for (s in 0 until 6) {
            val x0 = XM_COLS[s % 2][0] + inset
            val y0 = xmRows(sm)[s / 2][0] + 14
            var c = 0
            for (y in y0 until y0 + side) for (x in x0 until x0 + side) {
                val p = f.at(x, y)
                if (r(p) > 200 && r(p) - g(p) > 80 && r(p) - b(p) > 80) c++
            }
            if (c > best) { best = c; m.sel = s }
        }
        if (best < if (sm) 25 else 12) m.sel = -1
        return m
    }

    private fun lum(p: Int) = (299 * r(p) + 587 * g(p) + 114 * b(p)) / 1000

    /** The menu's art at the touch screen's own resolution (ARGB, straight alpha): each option's pill and icon as the
     * game draws them, its label white on a dark edge, nothing else. Sets m.pill / m.label. */
    fun xmenuArt(px: IntArray, w: Int, h: Int, m: XMenu): IntArray {
        val out = IntArray(w * h)
        val f = Frame(px, w, h)
        if (!f.ok) return out
        val rows = xmRows(m.sm)
        for (s in 0 until 6) {
            val col = s % 2
            val row = s / 2
            run {  // the pill and its icon: what a flood from the band's bright, coloured top and bottom rows can't reach
                val x0 = XM_COLS[col][0] * f.sx; val x1 = XM_COLS[col][1] * f.sx
                val y0 = rows[row][0] * f.sy; val y1 = rows[row][1] * f.sy
                val W = x1 - x0; val H = y1 - y0
                val pass = BooleanArray(W * H) {
                    val p = px[(y0 + it / W) * w + x0 + it % W]
                    if (m.sm) smTeal(r(p), g(p), b(p)) else lum(p) > 110  // Sun and Moon's teal: as dark as some pills
                }
                val reach = BooleanArray(W * H)
                val q = IntArray(W * H)
                var qn = 0
                if (m.sm) for (y in 0 until H) for (x in intArrayOf(0, W - 1))  // from the sides too
                    if (pass[y * W + x] && !reach[y * W + x]) { reach[y * W + x] = true; q[qn++] = y * W + x }
                for (y in intArrayOf(0, H - 1)) for (x in 0 until W) {
                    if (!pass[y * W + x]) continue
                    val p = px[(y0 + y) * w + x0 + x]
                    val mx = maxOf(r(p), g(p), b(p)); val mn = minOf(r(p), g(p), b(p))
                    if (mx > 1 && (mx - mn).toFloat() / mx > 0.25f && !reach[y * W + x]) { reach[y * W + x] = true; q[qn++] = y * W + x }
                }
                var i = 0
                while (i < qn) {
                    val y = q[i] / W; val x = q[i] % W
                    i++
                    for ((dx, dy) in arrayOf(1 to 0, -1 to 0, 0 to 1, 0 to -1)) {
                        val xx = x + dx; val yy = y + dy
                        if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue
                        val k = yy * W + xx
                        if (reach[k] || !pass[k]) continue
                        reach[k] = true; q[qn++] = k
                    }
                }
                if (m.sm) {  // Sun's teal, darkened beside an icon: loose specks of a few pixels, not part of the art
                    val seen = reach.copyOf()
                    for (from in seen.indices) {
                        if (seen[from]) continue
                        seen[from] = true
                        q[0] = from
                        qn = 1
                        var j = 0
                        while (j < qn) {
                            val y = q[j] / W; val x = q[j] % W
                            j++
                            for (dy in -1..1) for (dx in -1..1) {
                                val xx = x + dx; val yy = y + dy
                                if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue
                                val k = yy * W + xx
                                if (!seen[k]) { seen[k] = true; q[qn++] = k }
                            }
                        }
                        if (qn < 20 * f.sx * f.sy) for (j2 in 0 until qn) reach[q[j2]] = true
                    }
                }
                // Teal too dark for the flood, but still teal (green and blue well above a red of 30 or more), on an icon's
                // edge: peeled off a pixel at a time, two deep. The icons' own outlines are dark grey or brown, and the
                // pill's own rim has no red.
                if (m.sm) repeat(2 * max(f.sx, f.sy)) {
                    qn = 0
                    for (y in 0 until H) for (x in 0 until W) {
                        val k = y * W + x
                        if (reach[k]) continue
                        val edge = (x > 0 && reach[k - 1]) || (x + 1 < W && reach[k + 1]) || (y > 0 && reach[k - W]) || (y + 1 < H && reach[k + W])
                        val p = px[(y0 + y) * w + x0 + x]
                        if (edge && r(p) > 30 && g(p) > r(p) + 25 && b(p) > r(p) + 10 && max(g(p), b(p)) < 130) q[qn++] = k
                    }
                    for (j in 0 until qn) reach[q[j]] = true
                }
                val n = reach.count { !it }
                m.pill[s] = n > W * H / 30 && n < W * H * 85 / 100
                if (m.pill[s]) for (y in 0 until H) for (x in 0 until W)
                    if (!reach[y * W + x]) out[(y0 + y) * w + x0 + x] = px[(y0 + y) * w + x0 + x] or 0xFF000000.toInt()
            }
            run {  // the label: its dark letters as coverage, white, over that grown by a pixel and a quarter as a dark edge
                val x0 = XM_COLS[col][0] * f.sx; val x1 = XM_COLS[col][1] * f.sx
                val y0 = rows[row][2] * f.sy; val y1 = rows[row][3] * f.sy
                val W = x1 - x0; val H = y1 - y0
                val ink = FloatArray(W * H) {
                    val p = px[(y0 + it / W) * w + x0 + it % W]
                    // Sun and Moon's letters are white already: their red, which the teal lacks
                    (if (m.sm) (r(p) - 150f) / 90f else (125f - lum(p)) / 65f).coerceIn(0f, 1f)
                }
                val total = ink.sum()
                m.label[s] = total / (f.sx * f.sy) > 15 && total < W * H * 0.6f
                if (!m.label[s]) return@run
                val rad = max(1, f.sx)
                for (y in 0 until H) for (x in 0 until W) {
                    var e = 0f
                    for (dy in -rad..rad) for (dx in -rad..rad) {
                        val xx = x + dx; val yy = y + dy
                        if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue
                        val d = (abs(dx) + abs(dy)).toFloat() / rad
                        val wgt = if (d == 0f) 1f else if (d <= 1) 0.75f else 0.336f
                        e = max(e, ink[yy * W + xx] * wgt)
                    }
                    val a = ink[y * W + x]
                    val oa = a + e * (1 - a)
                    if (oa <= 0.004f) continue
                    val k = a / oa
                    val R = (255 * k + 13 * (1 - k) + 0.5f).toInt()
                    val G = (255 * k + 18 * (1 - k) + 0.5f).toInt()
                    val B = (255 * k + 38 * (1 - k) + 0.5f).toInt()
                    out[(y0 + y) * w + x0 + x] = ((oa * 255 + 0.5f).toInt() shl 24) or (R shl 16) or (G shl 8) or B
                }
            }
        }
        return out
    }

    enum class XPart { OPTION, BACK, SAVE, KEY_L, KEY_R }

    class XPiece(val part: XPart, val option: Int = -1) {
        /** The touch screen's part it shows (options and panels). */
        var sx = 0f; var sy = 0f; var sw = 0f; var sh = 0f
        var x = 0f; var y = 0f; var w = 0f; var h = 0f
        var tx = 0; var ty = 0
        var lit = false; var dim = false; var news = false
    }

    class XLayout(val pieces: List<XPiece> = emptyList(), val sm: Boolean = false) {
        val shown get() = pieces.isNotEmpty()
    }

    /** The six options at the right of the top screen, L and R over them, back and SAVE under them. */
    fun placeXMenu(m: XMenu, top: N3dsBox, scale: Float = 1f): XLayout {
        if (!m.up || !top.shown) return XLayout()
        val out = ArrayList<XPiece>()
        val rows = xmRows(m.sm)
        val u = top.h / 720f * scale
        val k = 1.3f * u * 1.25f
        val gx0 = XM_COLS[0][0].toFloat(); val gx1 = XM_COLS[1][1].toFloat()
        val gy0 = rows[0][0].toFloat(); val gy1 = rows[2][3].toFloat()
        val gw = (gx1 - gx0) * k; val gh = (gy1 - gy0) * k
        val keyW = 40 * u * 1.25f; val keyH = 34 * u * 1.25f; val gap = 14 * u; val panelH = 32 * k
        val total = keyH + gap + gh + gap + panelH
        val left = top.x + top.w - 28 * u - gw
        val y0 = top.y + (top.h - total) / 2 + keyH + gap
        for (s in 0 until 6) out += XPiece(XPart.OPTION, s).apply {
            sx = XM_COLS[s % 2][0].toFloat(); sw = (XM_COLS[s % 2][1] - XM_COLS[s % 2][0]).toFloat()
            sy = rows[s / 2][0].toFloat(); sh = (rows[s / 2][3] - rows[s / 2][0]).toFloat()
            x = left + (sx - gx0) * k; y = y0 + (sy - gy0) * k; w = sw * k; h = sh * k
            tx = (sx + sw / 2).toInt(); ty = (rows[s / 2][0] + rows[s / 2][1]) / 2
            lit = m.sel == s
        }
        val mid = left + gw / 2
        val ky = y0 - gap - keyH
        for (i in 0 until 2) out += XPiece(if (i != 0) XPart.KEY_R else XPart.KEY_L).apply {
            x = if (i != 0) mid + 20 * u else mid - 20 * u - keyW; y = ky; w = keyW; h = keyH
            tx = XM_PAGE_TAP[i][0]; ty = XM_PAGE_TAP[i][1]
            dim = m.page == i
            news = m.news && !dim
        }
        val py = y0 + gh + gap
        val pk = panelH / 32
        out += XPiece(XPart.BACK).apply {
            sx = XM_BACK[0].toFloat(); sy = XM_BACK[1].toFloat(); sw = XM_BACK[2].toFloat(); sh = XM_BACK[3].toFloat()
            x = left; y = py; w = sw * pk; h = panelH; tx = XM_BACK_TAP[0]; ty = XM_BACK_TAP[1]
        }
        if (!m.sm) out += XPiece(XPart.SAVE).apply {
            sx = XM_SAVE[0].toFloat(); sy = XM_SAVE[1].toFloat(); sw = XM_SAVE[2].toFloat(); sh = XM_SAVE[3].toFloat()
            w = sw * pk; h = panelH; x = left + gw - w; y = py; tx = XM_SAVE_TAP[0]; ty = XM_SAVE_TAP[1]
        }
        return XLayout(out, m.sm)
    }

    /** A press on an X menu piece; opensTouch: an option or SAVE (a page opens), not back or a page key. */
    fun tapXMenu(l: XLayout, px: Int, py: Int): N3dsStrip.Tap? {
        for (p in l.pieces) {
            if (px < p.x || py < p.y || px >= p.x + p.w || py >= p.y + p.h) continue
            if (p.dim) return null
            var tx = p.tx
            var ty = p.ty
            if (p.part == XPart.OPTION) {
                tx = (p.sx + (px - p.x) / p.w * p.sw).toInt().coerceIn(0, TW - 1)
                ty = (p.sy + (py - p.y) / p.h * p.sh).toInt().coerceIn(0, TH - 1)
                // a press on a label presses its pill (the label isn't a button)
                val row = p.option / 2
                val rows = xmRows(l.sm)
                if (ty >= rows[row][1]) ty = (rows[row][0] + rows[row][1]) / 2
            }
            return N3dsStrip.Tap(tx, ty, p.part == XPart.OPTION || p.part == XPart.SAVE)
        }
        return null
    }

    // ---- the touch-screen pages (n3ds_usum_page.h): shown alone on ONE SCREEN and WINGS while one is up
    enum class Page { NONE, PAGE, QUESTION, MESSAGE }

    fun readPage(f: Frame, sm: Boolean = false): Page {
        if (!f.ok || xmUp(f, sm)) return Page.NONE
        if (ptsFrac(f, PT_BACK, 0, 0, 36) >= 0.85f) return Page.PAGE
        // darkened: each point at 75/255 of itself
        val dim = PT_BACK.count { p ->
            val c = f.at(p.x, p.y)
            abs(r(c) - p.r * 75 / 255) <= 12 && abs(g(c) - p.g * 75 / 255) <= 12 && abs(b(c) - p.b * 75 / 255) <= 12
        }
        if (dim >= 7) return Page.QUESTION
        return if (messageBox(f)) Page.MESSAGE else Page.NONE
    }
}

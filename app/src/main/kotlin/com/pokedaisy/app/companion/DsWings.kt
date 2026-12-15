package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.i18n.tk
import kotlin.math.floor
import kotlin.math.max
import kotlin.math.min

/*
 * DS LAYOUT's wings (WINGS, TOUCH PIECES, and TOUCH IN WING's companion panels), ported from the desktop's
 * linux/dsperate/ds_layout.h and touch_pieces.h so both lay them out the same; DsWingsTest mirrors test_layout.cpp.
 * Pure: everything is in pixels of the stage's area, DsBox (left, top, right, bottom).
 */

/** A box from its corner and size. */
internal fun dsRect(x: Int, y: Int, w: Int, h: Int) = DsBox(x, y, x + w, y + h)

/** The box has room (a box of no size is not drawn). */
val DsBox.shown get() = width > 0 && height > 0

/** Whether the point is inside the box. */
fun DsBox.contains(px: Int, py: Int) = shown && px >= left && py >= top && px < right && py < bottom

object DsWings {
    const val DS_W = 256
    const val DS_H = 192

    /**
     * The top screen centred with a wing each side at least [minWing] / 8 of its width: the largest whole scale that
     * leaves them (down to 3x), or under 3x the full height; null when there's no room. WING ROOM: GAME FIRST fills the
     * height when that still leaves the wings, WINGS FIRST wants two eighths more (or one) when there's room, AUTO is
     * WINGS FIRST when its top screen still fills 80% of the height, else (6x and up) the largest whole scale whose wings
     * are 3/20 of the width each, else BALANCED. (ds_winged_top)
     */
    fun wingedTop(ow: Int, oh: Int, minWing: Int, room: WingRoom = WingRoom.BALANCED): DsBox? {
        if (ow <= 0 || oh <= 0) return null
        var r = room
        if (r == WingRoom.AUTO) {
            val wide = wingedTop(ow, oh, minWing, WingRoom.WINGS_FIRST)
            val balancedW = wingedTop(ow, oh, minWing, WingRoom.BALANCED)?.width ?: 0
            if (wide != null && wide.height * 5 >= oh * 4 && wide.width != balancedW) return wide
            var s = min(ow / DS_W, oh / DS_H)
            while (s >= 6) {
                val w = DS_W * s
                val h = DS_H * s
                val side = (ow - w) / 2
                if (side * 8 >= w * minWing && side * 20 >= ow * 3) return dsRect(side, (oh - h) / 2, w, h)
                s--
            }
            r = WingRoom.BALANCED
        }
        if (r == WingRoom.WINGS_FIRST) {
            // Wider wings only for one whole scale off the largest, at most.
            val most = min(ow / DS_W, oh / DS_H)
            for (more in 2 downTo 1) {
                val wide = wingedTop(ow, oh, minWing + more)
                if (wide != null && (most < 3 || wide.width >= DS_W * (most - 1))) return wide
            }
        }
        if (r == WingRoom.GAME_FIRST) {
            val w = oh * 4 / 3
            if (w < ow && (ow - w) / 2 * 8 >= w * minWing) return dsRect((ow - w) / 2, 0, w, oh)
        }
        val most = min(ow / DS_W, oh / DS_H)
        if (most >= 3) {
            for (s in most downTo 3) {
                val w = DS_W * s
                val h = DS_H * s
                if ((ow - w) / 2 * 8 >= w * minWing) return dsRect((ow - w) / 2, (oh - h) / 2, w, h)
            }
            return null
        }
        val w = oh * 4 / 3
        if ((ow - w) / 2 * 8 < w * minWing) return null
        return dsRect((ow - w) / 2, 0, w, oh)
    }

    /** The touch screen's two halves (128 x 192 each) beside [top], level with its bottom, as large as the narrower
     * wing takes (whole from 3x up); the left half (DS x 0-127) on the left. Null: under [minW] x [minH] fits. */
    fun halvesBeside(ow: Int, top: DsBox, minW: Int, minH: Int): List<DsBox>? {
        val wing = min(top.left, ow - top.right)
        val bottom = top.bottom
        if (wing < minW || bottom < minH) return null
        var scale = min(wing / 128.0, bottom / 192.0)
        if (scale >= 3.0) scale = floor(scale)
        val w = (128 * scale).toInt()
        val h = (192 * scale).toInt()
        return listOf(dsRect(top.left - w, bottom - h, w, h), dsRect(top.right, bottom - h, w, h))
    }

    /** SPLIT TOUCH (TOUCH PIECES on a screen it doesn't know): the top screen as WINGS places it, a half of the touch
     * screen in each wing; null when a wing is narrower than a half at 1x. (ds_split_halves) */
    fun splitHalves(ow: Int, oh: Int, room: WingRoom = WingRoom.BALANCED): DsArrangement? {
        val top = wingedTop(ow, oh, 1, room) ?: return null
        val halves = halvesBeside(ow, top, 128, 192) ?: return null
        return DsArrangement(top, null, halves = halves)
    }

    /** WINGS: the top screen alone in the middle, the party in the left wing and the trainer's facts in the right; the
     * touch screen floats in over the game when it's wanted. Null: no room for wings (ONE SCREEN then). */
    fun wings(ow: Int, oh: Int, room: WingRoom): DsArrangement? {
        val top = wingedTop(ow, oh, 1, room) ?: return null
        return DsArrangement(top, null, panels = listOf(DsBox(0, 0, top.left, oh), DsBox(top.right, 0, ow, oh)))
    }

    /** TOUCH IN WING's companion panels round [a] (the touch screen in the right wing): the party filling the left wing,
     * the trainer's facts in the room over the touch screen when that's a quarter of the height at least. */
    fun wingPanels(a: DsArrangement, oh: Int): DsArrangement {
        val t = a.touch ?: return a
        if (t.left < a.top.right) return a
        val party = DsBox(0, 0, a.top.left, oh)
        val facts = if (t.top >= oh / 4) DsBox(t.left, 0, t.right, t.top) else null
        return a.copy(panels = listOfNotNull(party.takeIf { it.shown }, facts))
    }

    /** TOUCH PIECES: a game with pieces gets the top screen [DsPieces.top] picks, the halves beside it as the fallback,
     * and its whole sides as the wings; else SPLIT TOUCH; null when neither fits (TOUCH IN WING then). */
    fun pieces(game: DsPieceGame?, ow: Int, oh: Int, room: WingRoom): DsArrangement? {
        val split = splitHalves(ow, oh, room) ?: return null
        if (game == null) return split
        val top = DsPieces.top(game, ow, oh) ?: return split
        val halves = halvesBeside(ow, top, 64, 96) ?: return split
        return DsArrangement(top, null, halves = halves, pieces = true)
    }

    /** A point on the halves, as the DS touch point; with [clamp] a stroke over the top screen between them stays on
     * the nearer half's edge, so a drag crossing from wing to wing goes on. Null: on neither. (ds_touch_at) */
    fun touchAt(halves: List<DsBox>, px: Int, py: Int, clamp: Boolean): Pair<Int, Int>? {
        if (halves.size != 2) return null
        var pick = halves.indexOfFirst { it.contains(px, py) }
        if (pick < 0) {
            if (!clamp) return null
            fun gap(b: DsBox) = if (px < b.left) b.left - px else if (px >= b.right) px - (b.right - 1) else 0
            pick = if (gap(halves[0]) <= gap(halves[1])) 0 else 1
        }
        val b = halves[pick]
        val x = pick * 128 + ((px - b.left) * 128 / b.width).coerceIn(0, 127)
        val y = ((py - b.top) * DS_H / b.height).coerceIn(0, DS_H - 1)
        return x to y
    }
}

/** A button lifted from the game's touch screen: where it is there (DS pixels), the wing (0 left, 1 right) and row it
 * goes in, a label under its art, or for an [own] piece no art but a card of [lw] x [lh] with the label, a tap
 * pressing the button's middle. [corners]: rounded corners to clear (1 top left, 2 top right, 4 bottom left, 8 bottom
 * right). */
data class DsPiece(
    val x: Int, val y: Int, val w: Int, val h: Int, val wing: Int, val row: Int,
    val label: String? = null, val own: Boolean = false, val lw: Int = 0, val lh: Int = 0, val corners: Int = 0,
) {
    val layoutW get() = if (own) lw else w
    val layoutH get() = (if (own) lh else h) + (if (!own && label != null) DsPieces.LABEL else 0)
}

/** A touch screen [DsPieces.detect] knows by its buttons' outlines ([checks], in DS pixels). */
class DsPieceScreen(val name: String, val pieces: List<DsPiece>, val checks: List<DsBox>)

/** A game's touch screens and the colour of its buttons' outline ([edge], ARGB). */
class DsPieceGame(val screens: List<DsPieceScreen>, val edge: (Int) -> Boolean)

/** Where a piece went: its art (or an own piece's face), the card round it, the label's line (null: none). */
data class DsPiecePlaced(val art: DsBox, val card: DsBox, val label: DsBox?)

/** A screen's pieces laid out: [scale] output pixels per DS pixel, [placed] in the screen's piece order. */
class DsPieceLayout(val screen: Int, val scale: Double, val placed: List<DsPiecePlaced>)

/**
 * TOUCH PIECES (touch_pieces.h): a game's touch screen lifted out button by button and laid out in the two wings
 * beside the top screen. A screen is known by its buttons' outlines, so nothing is read from game memory; a screen it
 * doesn't know shows the touch screen's two halves instead.
 */
object DsPieces {
    const val PAD = 3
    const val GAP = 4
    const val MARGIN = 4
    const val LABEL = 10
    private const val ALL = 15
    private const val TOP = 3

    private fun hgssEdge(p: Int): Boolean {
        val r = p shr 16 and 255
        val g = p shr 8 and 255
        val b = p and 255
        return maxOf(r, g, b) < 100 && maxOf(r, g, b) - minOf(r, g, b) < 20
    }

    private fun c(x: Int, y: Int, w: Int, h: Int) = dsRect(x, y, w, h)

    /** HeartGold / SoulSilver, every language: the buttons sit in the same places. */
    val HGSS = DsPieceGame(
        listOf(
            // The battle's command menu: FIGHT alone in one wing, BAG / POKEMON / RUN in the other.
            DsPieceScreen(
                "COMMAND",
                listOf(
                    DsPiece(24, 40, 208, 88, 0, 0, corners = ALL), DsPiece(1, 145, 78, 46, 1, 0, corners = ALL),
                    DsPiece(177, 145, 78, 46, 1, 0, corners = ALL), DsPiece(89, 153, 78, 39, 1, 1, corners = TOP),
                ),
                listOf(c(24, 40, 208, 88), c(1, 145, 78, 46), c(177, 145, 78, 46)),
            ),
            // Picking a move: two moves in each wing, CANCEL under the right ones (the game's bar is too wide).
            DsPieceScreen(
                "MOVES",
                listOf(
                    DsPiece(2, 25, 124, 54, 0, 0, corners = ALL), DsPiece(130, 25, 124, 54, 1, 0, corners = ALL),
                    DsPiece(2, 89, 124, 54, 0, 1, corners = ALL), DsPiece(130, 89, 124, 54, 1, 1, corners = ALL),
                    DsPiece(9, 153, 238, 39, 1, 2, tk("CANCEL"), own = true, lw = 124, lh = 24),
                ),
                listOf(c(2, 25, 124, 54), c(130, 25, 124, 54), c(2, 89, 124, 54), c(130, 89, 124, 54)),
            ),
            // The battle bag's pockets.
            DsPieceScreen(
                "BAG",
                listOf(
                    DsPiece(1, 9, 126, 70, 0, 0, corners = ALL), DsPiece(129, 9, 126, 70, 1, 0, corners = ALL),
                    DsPiece(1, 81, 126, 70, 0, 1, corners = ALL), DsPiece(129, 81, 126, 70, 1, 1, corners = ALL),
                    DsPiece(217, 153, 38, 38, 1, 2, tk("BACK"), own = true, lw = 126, lh = 24),
                ),
                listOf(c(1, 9, 126, 70), c(129, 9, 126, 70), c(1, 81, 126, 70), c(129, 81, 126, 70), c(217, 153, 38, 38)),
            ),
            // The party: the left column's slots in the left wing, the right column's in the right.
            DsPieceScreen(
                "PARTY",
                listOf(
                    DsPiece(1, 1, 126, 46, 0, 0, corners = ALL), DsPiece(129, 9, 126, 46, 1, 0, corners = ALL),
                    DsPiece(1, 49, 126, 46, 0, 1, corners = ALL), DsPiece(129, 57, 126, 46, 1, 1, corners = ALL),
                    DsPiece(1, 97, 126, 46, 0, 2, corners = ALL), DsPiece(129, 105, 126, 46, 1, 2, corners = ALL),
                    DsPiece(217, 153, 38, 38, 1, 3, tk("BACK"), own = true, lw = 126, lh = 24),
                ),
                listOf(c(1, 1, 126, 46), c(129, 9, 126, 46), c(1, 49, 126, 46), c(129, 57, 126, 46), c(217, 153, 38, 38)),
            ),
        ),
        ::hgssEdge,
    )

    /** Platinum: HeartGold's buttons a pixel or so up, with a larger FIGHT and taller moves; the same dark outline. */
    val PLATINUM = DsPieceGame(
        listOf(
            DsPieceScreen(
                "COMMAND",
                listOf(
                    DsPiece(20, 34, 216, 93, 0, 0, corners = ALL), DsPiece(1, 144, 78, 47, 1, 0, corners = ALL),
                    DsPiece(177, 144, 78, 47, 1, 0, corners = ALL), DsPiece(89, 152, 78, 40, 1, 1, corners = TOP),
                ),
                listOf(c(20, 34, 216, 93), c(1, 144, 78, 47), c(177, 144, 78, 47)),
            ),
            DsPieceScreen(
                "MOVES",
                listOf(
                    DsPiece(2, 24, 124, 55, 0, 0, corners = ALL), DsPiece(130, 24, 124, 55, 1, 0, corners = ALL),
                    DsPiece(2, 88, 124, 55, 0, 1, corners = ALL), DsPiece(130, 88, 124, 55, 1, 1, corners = ALL),
                    DsPiece(9, 152, 238, 40, 1, 2, tk("CANCEL"), own = true, lw = 124, lh = 24),
                ),
                listOf(c(2, 24, 124, 55), c(130, 24, 124, 55), c(2, 88, 124, 55), c(130, 88, 124, 55)),
            ),
            DsPieceScreen(
                "BAG",
                listOf(
                    DsPiece(1, 8, 126, 71, 0, 0, corners = ALL), DsPiece(129, 8, 126, 71, 1, 0, corners = ALL),
                    DsPiece(1, 80, 126, 71, 0, 1, corners = ALL), DsPiece(129, 80, 126, 71, 1, 1, corners = ALL),
                    DsPiece(217, 152, 38, 39, 1, 2, tk("BACK"), own = true, lw = 126, lh = 24),
                ),
                listOf(c(1, 8, 126, 71), c(129, 8, 126, 71), c(1, 80, 126, 71), c(129, 80, 126, 71), c(217, 152, 38, 39)),
            ),
            DsPieceScreen(
                "PARTY",
                listOf(
                    DsPiece(1, 1, 126, 46, 0, 0, corners = ALL), DsPiece(129, 9, 126, 46, 1, 0, corners = ALL),
                    DsPiece(1, 49, 126, 46, 0, 1, corners = ALL), DsPiece(129, 57, 126, 46, 1, 1, corners = ALL),
                    DsPiece(1, 97, 126, 46, 0, 2, corners = ALL), DsPiece(129, 105, 126, 46, 1, 2, corners = ALL),
                    DsPiece(217, 152, 38, 39, 1, 3, tk("BACK"), own = true, lw = 126, lh = 24),
                ),
                listOf(c(1, 1, 126, 46), c(129, 9, 126, 46), c(1, 49, 126, 46), c(129, 57, 126, 46), c(217, 152, 38, 39)),
            ),
        ),
        ::hgssEdge,
    )

    /** The game's pieces by its header's code (IPKx HeartGold, IPGx SoulSilver, CPUx Platinum), else none. */
    fun game(code: String?): DsPieceGame? = when {
        code == null -> null
        code.startsWith("IPK") || code.startsWith("IPG") -> HGSS
        code.startsWith("CPU") -> PLATINUM
        else -> null
    }

    /** The screen a 256 x 192 touch screen ([px], ARGB) shows, or -1: every check box's outline is there at the middle
     * of its top, left and right sides. */
    fun detect(game: DsPieceGame, px: IntArray): Int {
        fun at(x: Int, y: Int) = game.edge(px[y.coerceIn(0, 191) * 256 + x.coerceIn(0, 255)])
        game.screens.forEachIndexed { s, sc ->
            val all = sc.checks.all { c ->
                at(c.left + c.width / 2, c.top) && at(c.left, c.top + c.height / 2) && at(c.right - 1, c.top + c.height / 2)
            }
            if (all) return s
        }
        return -1
    }

    /** One wing's size in DS pixels at scale 1: rows side by side, stacked, with padding, gaps and the margin. */
    fun wingSize(sc: DsPieceScreen, wing: Int): Pair<Int, Int> {
        var w = 0
        var h = 0
        var rows = 0
        for (row in 0 until 16) {
            var rw = 0
            var rh = 0
            var n = 0
            for (p in sc.pieces) {
                if (p.wing != wing || p.row != row) continue
                rw += p.layoutW + 2 * PAD + (if (n > 0) GAP else 0)
                rh = max(rh, p.layoutH + 2 * PAD)
                n++
            }
            if (n == 0) continue
            w = max(w, rw)
            h += rh + (if (rows > 0) GAP else 0)
            rows++
        }
        if (rows > 0) { w += 2 * MARGIN; h += 2 * MARGIN }
        return w to h
    }

    /** The largest scale the screen's pieces take in these wings: whole from 2 up, quarter steps from 1 to 2, below 1
     * whatever fits (the set made smaller, never cut). 0: a wing with pieces has no room. */
    fun scale(sc: DsPieceScreen, wing: List<DsBox>): Double {
        var s = 1e9
        for (i in 0 until 2) {
            val (w, h) = wingSize(sc, i)
            if (w == 0) continue
            if (!wing[i].shown) return 0.0
            s = min(s, min(wing[i].width.toDouble() / w, wing[i].height.toDouble() / h))
        }
        if (s >= 1e9) return 0.0
        return if (s >= 2) floor(s) else if (s >= 1) floor(s * 4) / 4 else s
    }

    /** The pieces laid out in the wings: each wing's rows centred across it and the stack centred down it. */
    fun arrange(game: DsPieceGame, screen: Int, wing: List<DsBox>): DsPieceLayout? {
        val sc = game.screens.getOrNull(screen) ?: return null
        val s = scale(sc, wing)
        if (s <= 0) return null
        fun px(ds: Int) = Math.round(ds * s).toInt()
        val placed = arrayOfNulls<DsPiecePlaced>(sc.pieces.size)
        for (wi in 0 until 2) {
            val (_, h) = wingSize(sc, wi)
            if (h == 0) continue
            val room = wing[wi]
            var y = room.top + (room.height - px(h)) / 2 + px(MARGIN)
            for (row in 0 until 16) {
                var rw = 0
                var rh = 0
                var n = 0
                for (p in sc.pieces) {
                    if (p.wing != wi || p.row != row) continue
                    rw += px(p.layoutW + 2 * PAD) + (if (n > 0) px(GAP) else 0)
                    rh = max(rh, px(p.layoutH + 2 * PAD))
                    n++
                }
                if (n == 0) continue
                var x = room.left + (room.width - rw) / 2
                sc.pieces.forEachIndexed { i, p ->
                    if (p.wing != wi || p.row != row) return@forEachIndexed
                    val cw = px(p.layoutW + 2 * PAD)
                    val ch = px(p.layoutH + 2 * PAD)
                    val card = dsRect(x, y + (rh - ch) / 2, cw, ch)
                    val pad = px(PAD)
                    val art = dsRect(card.left + pad, card.top + pad, px(p.layoutW), px(if (p.own) p.lh else p.h))
                    val label = if (!p.own && p.label != null) dsRect(art.left, art.bottom, art.width, px(LABEL)) else null
                    placed[i] = DsPiecePlaced(art, card, label)
                    x += cw + px(GAP)
                }
                y += rh + px(GAP)
            }
        }
        val none = DsBox(0, 0, 0, 0)
        return DsPieceLayout(screen, s, placed.map { it ?: DsPiecePlaced(none, none, null) })
    }

    /** The wings beside a top screen: everything left and right of it, the area's full height. */
    fun wings(ow: Int, oh: Int, top: DsBox) = listOf(DsBox(0, 0, top.left, oh), DsBox(top.right, 0, ow, oh))

    /** TOUCH PIECES' top screen: centred at a whole scale, picked from the largest that fits and the two under it (never
     * under 3x) as the one giving the game's smallest screen of pieces the largest scale (a tie keeps the larger top
     * screen). The same for every screen of the game, so the top screen never jumps when the touch screen changes. */
    fun top(game: DsPieceGame, ow: Int, oh: Int): DsBox? {
        val most = min(ow / DsWings.DS_W, oh / DsWings.DS_H)
        var best: DsBox? = null
        var bestScale = -1.0
        var s = most
        while (s >= max(min(most, 3), most - 2)) {
            val top = dsRect((ow - DsWings.DS_W * s) / 2, (oh - DsWings.DS_H * s) / 2, DsWings.DS_W * s, DsWings.DS_H * s)
            val wing = wings(ow, oh, top)
            val least = game.screens.minOf { scale(it, wing) }
            if (least > bestScale + 1e-9) { bestScale = least; best = top }
            s--
        }
        return if (bestScale > 0) best else null
    }

    /** A point on a laid out piece, as (piece, DS x, DS y); null when it's on none. An own piece presses its button's
     * middle. */
    fun hit(game: DsPieceGame, layout: DsPieceLayout, px: Int, py: Int): Triple<Int, Int, Int>? {
        val sc = game.screens[layout.screen]
        for (i in sc.pieces.indices) {
            if (!layout.placed[i].card.contains(px, py)) continue
            val (x, y) = drag(game, layout, i, px, py)
            return Triple(i, x, y)
        }
        return null
    }

    /** The DS point for a press on [piece] that goes on: it stays on the piece it began on (its nearest edge). */
    fun drag(game: DsPieceGame, layout: DsPieceLayout, piece: Int, px: Int, py: Int): Pair<Int, Int> {
        val p = game.screens[layout.screen].pieces[piece]
        if (p.own) return (p.x + p.w / 2) to (p.y + p.h / 2)
        val art = layout.placed[piece].art
        val x = p.x + ((px - art.left) * p.w / max(1, art.width)).coerceIn(0, p.w - 1)
        val y = p.y + ((py - art.top) * p.h / max(1, art.height)).coerceIn(0, p.h - 1)
        return x to y
    }

    /** A piece's art from the touch screen ([px], ARGB) with its rounded corners see-through: from each rounded corner,
     * the background reached without crossing the outline (a few pixels in) is cleared. */
    fun art(game: DsPieceGame, p: DsPiece, px: IntArray): IntArray {
        val out = IntArray(p.w * p.h)
        for (y in 0 until p.h) for (x in 0 until p.w) out[y * p.w + x] = px[(p.y + y) * 256 + p.x + x] or OPAQUE
        val r = 6
        for (c in 0 until 4) {
            if (p.corners and (1 shl c) == 0) continue
            val cx = if (c and 1 != 0) p.w - 1 else 0
            val cy = if (c and 2 != 0) p.h - 1 else 0
            val x0 = if (c and 1 != 0) p.w - r else 0
            val y0 = if (c and 2 != 0) p.h - r else 0
            val stack = ArrayDeque<Int>().apply { addLast(cy * p.w + cx) }
            while (stack.isNotEmpty()) {
                val i = stack.removeLast()
                val x = i % p.w
                val y = i / p.w
                if (x < x0 || x >= x0 + r || y < y0 || y >= y0 + r) continue
                val v = out[i]
                if (v ushr 24 == 0 || game.edge(v)) continue
                out[i] = 0
                if (x > 0) stack.addLast(i - 1)
                if (x < p.w - 1) stack.addLast(i + 1)
                if (y > 0) stack.addLast(i - p.w)
                if (y < p.h - 1) stack.addLast(i + p.w)
            }
        }
        return out
    }

    private const val OPAQUE = -0x1000000
}

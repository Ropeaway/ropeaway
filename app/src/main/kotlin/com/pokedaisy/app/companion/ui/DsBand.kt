package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.size
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.IntRect
import androidx.compose.ui.unit.IntSize

/** What ONE SCREEN's band is asked for: [what] (one of the constants), the DS's top screen's place in the window (px), the
 * window's width, the picture's right edge (the window's with EXPAND) and the button the controller is on (-1: none). */
data class DsBandAsk(
    val what: Int, val x: Int, val y: Int, val w: Int, val h: Int, val windowW: Int, val right: Int, val chosen: Int = -1,
) {
    companion object {
        const val COMMANDS = 1
        const val MOVES = 2
        const val MENU = 3
        const val EDGE = 4
    }
}

/**
 * ONE SCREEN's battle band or X menu panel for a DS game: the game's own buttons lifted off its touch screen and laid out
 * on the picture, as FullDex's one-screen view does. The core makes it with the desktop's own code (nds/pk_nds_band.h,
 * whose list of numbers [read] takes), so both apps show the same.
 */
class DsBand(val what: Int, val places: List<Place>, val panel: IntRect?, val panelColor: Int, val border: Boolean, val faces: List<Face>) {
    /** A button: where it is in the window ([box]; empty: not there) and on the DS's touch screen ([touch]). */
    class Place(val box: IntRect, val touch: IntRect)

    /** A picture: the [place] it shows (-1: none), where it goes, its pixels (ARGB) and how it's outlined. */
    class Face(val place: Int, val box: IntRect, val w: Int, val h: Int, val bits: Int, val ring: Int, val pixels: IntArray) {
        /** [pixels] enlarged by whole pixels to at least the size they're shown at, so the game's art stays sharp. */
        val image: ImageBitmap by lazy {
            val k = ((box.width + w - 1) / w).coerceAtMost(minOf(MAX_W / w, MAX_H / h)).coerceAtLeast(1)
            val big = if (k == 1) pixels else IntArray(w * k * h * k).also { out ->
                for (y in 0 until h) {
                    val row = y * k * w * k
                    for (x in 0 until w * k) out[row + x] = pixels[y * w + x / k]
                    for (r in 1 until k) System.arraycopy(out, row, out, row + r * w * k, w * k)
                }
            }
            android.graphics.Bitmap.createBitmap(big, w * k, h * k, android.graphics.Bitmap.Config.ARGB_8888).asImageBitmap()
        }
    }

    /** The place at a window point, -1 for none. */
    fun placeAt(x: Int, y: Int) = places.indexOfFirst { !it.box.isEmpty && it.box.contains(IntOffset(x, y)) }

    /** The DS touch-screen point under a window point, kept on [place] (where the press began). */
    fun touchAt(place: Int, x: Int, y: Int): IntOffset {
        val p = places[place]
        return IntOffset(
            p.touch.left + ((x - p.box.left) * p.touch.width / p.box.width.coerceAtLeast(1)).coerceIn(0, p.touch.width - 1),
            p.touch.top + ((y - p.box.top) * p.touch.height / p.box.height.coerceAtLeast(1)).coerceIn(0, p.touch.height - 1),
        )
    }

    /** What a press can land in: the panel, else all the places. */
    val area: IntRect = panel ?: places.map { it.box }.filter { !it.isEmpty }.let { b ->
        if (b.isEmpty()) IntRect.Zero
        else IntRect(b.minOf { it.left }, b.minOf { it.top }, b.maxOf { it.right }, b.maxOf { it.bottom })
    }

    companion object {
        // The bits of a face (pk_nds_band.h's PK_NDS_BAND_*).
        const val SHADED = 1
        const val RING = 2
        const val BRACKETS = 4
        const val CARD = 8
        private const val MAX_W = 1024
        private const val MAX_H = 512

        /** The band in [n], the core's list; null when it's empty (no buttons to lift now) or cut short. */
        fun read(what: Int, n: IntArray): DsBand? {
            var at = 0
            fun next() = n[at++]
            fun box(): IntRect {
                val x = next()
                val y = next()
                return IntRect(x, y, x + next(), y + next())
            }
            if (n.isEmpty()) return null
            return try {
                val places = List(next()) { Place(box(), box()) }
                val panel = box().takeIf { !it.isEmpty }
                val color = next()
                val border = next() != 0
                val faces = List(next()) {
                    val place = next()
                    val b = box()
                    val w = next()
                    val h = next()
                    val bits = next()
                    val ring = next()
                    Face(place, b, w, h, bits, ring, n.copyOfRange(at, at + w * h).also { at += w * h })
                }
                DsBand(what, places, panel, color, border, faces.filter { !it.box.isEmpty && it.w > 0 && it.h > 0 })
            } catch (e: IndexOutOfBoundsException) {
                null
            }
        }
    }
}

/** The band drawn in window pixels ([ds]: window pixels a DS pixel), as the desktop's draw_band does. */
@Composable
fun DsBandPicture(band: DsBand, ds: Float) {
    Canvas(Modifier.fillMaxSize()) {
        band.panel?.let { p ->
            drawRect(opaque(band.panelColor), Offset(p.left.toFloat(), p.top.toFloat()), Size(p.width.toFloat(), p.height.toFloat()))
            if (band.border) outline(p, maxOf(1, Math.round(ds * 0.75f)), PANEL_EDGE)
        }
        for (f in band.faces) {
            val shaded = f.bits and DsBand.SHADED != 0
            val brackets = f.bits and DsBand.BRACKETS != 0
            if (f.bits and DsBand.CARD != 0) card(f.box, ds)
            if (f.bits and DsBand.RING != 0 && !brackets) {
                outline(f.box, maxOf(1, Math.round(ds * if (shaded || f.ring != -1) 0.75f else 2f)), opaque(f.ring))
            }
            drawImage(
                f.image, dstOffset = f.box.topLeft, dstSize = f.box.size, filterQuality = FilterQuality.Low,
            )
            if (shaded) drawRect(SHADE, Offset(f.box.left.toFloat(), f.box.top.toFloat()), Size(f.box.width.toFloat(), f.box.height.toFloat()))
            if (brackets) outline(f.box, maxOf(2, Math.round(ds * 1.2f)), opaque(f.ring), corner = Math.round(ds * 6))
        }
    }
}

/**
 * The X menu's panel ([band]) over the world: a press on a button is the stylus on the game's own ([touch], held as long as
 * the finger is); anywhere else goes to the game.
 */
@Composable
fun DsMenuBand(band: DsBand, ds: Float, touch: (down: Boolean, x: Int, y: Int) -> Unit) {
    DsBandPicture(band, ds)
    val now by rememberUpdatedState(band)
    DsBandPresses(band) { place, x, y, down ->
        if (!down) touch(false, 0, 0)
        else if (place in now.places.indices) now.touchAt(place, x, y).let { touch(true, it.x, it.y) }
    }
}

/** MENU AT THE EDGE ([band]): the game's menu buttons one under the other at the right edge. A press picks one at once
 * ([pick]); the finger then stays off the page it opens. */
@Composable
fun DsEdgeBand(band: DsBand, ds: Float, pick: (place: Int) -> Unit) {
    DsBandPicture(band, ds)
    val held = androidx.compose.runtime.remember { booleanArrayOf(false) }
    DsBandPresses(band) { place, _, _, down ->
        if (down && !held[0]) pick(place)
        held[0] = down
    }
}

/** Fingers on [band]'s buttons: [press] gets the place it began on, the window point, and whether it's still down. */
@Composable
internal fun DsBandPresses(band: DsBand, press: (place: Int, x: Int, y: Int, down: Boolean) -> Unit) {
    val now by rememberUpdatedState(band)
    val on by rememberUpdatedState(press)
    val a = band.area
    with(LocalDensity.current) {
        Box(
            Modifier.offset(a.left.toDp(), a.top.toDp()).size(a.width.toDp(), a.height.toDp()).pointerInput(Unit) {
                awaitEachGesture {
                    val first = awaitFirstDown()
                    first.consume()
                    // (The panel's own corner: it moves with the window, not with the press.)
                    val origin = now.area.topLeft
                    var x = origin.x + first.position.x.toInt()
                    var y = origin.y + first.position.y.toInt()
                    val place = now.placeAt(x, y)
                    if (place < 0) return@awaitEachGesture
                    on(place, x, y, true)
                    try {
                        while (true) {
                            val change = awaitPointerEvent().changes.firstOrNull { it.id == first.id } ?: break
                            change.consume()
                            if (!change.pressed) break
                            x = origin.x + change.position.x.toInt()
                            y = origin.y + change.position.y.toInt()
                            on(place, x, y, true)
                        }
                    } finally {
                        on(place, x, y, false)
                    }
                }
            },
        )
    }
}

private fun opaque(rgb: Int) = Color(rgb or 0xFF000000.toInt())
private val PANEL_EDGE = Color(0xFF101218)
private val SHADE = Color(0x78000000)
private val CARD_FACE = Color(0xFFF8F8F8)
private val CARD_EDGE = Color(0xFF283040)
private val CARD_SHADOW = Color(0x46000000)

/** A line [t] px thick outside [b]; [corner] > 0: only its four corners, that long, as Gen 5's cursor. */
private fun DrawScope.outline(b: IntRect, t: Int, color: Color, corner: Int = 0) {
    fun rect(x: Int, y: Int, w: Int, h: Int) = drawRect(color, Offset(x.toFloat(), y.toFloat()), Size(w.toFloat(), h.toFloat()))
    if (corner <= 0) {
        rect(b.left - t, b.top - t, b.width + 2 * t, t)
        rect(b.left - t, b.bottom, b.width + 2 * t, t)
        rect(b.left - t, b.top, t, b.height)
        rect(b.right, b.top, t, b.height)
        return
    }
    val c = minOf(corner, b.width / 3, b.height / 2)
    for (k in 0..3) {
        val right = k and 1 != 0
        val low = k and 2 != 0
        rect(if (right) b.right + t - c else b.left - t, if (low) b.bottom else b.top - t, c, t)
        rect(if (right) b.right else b.left - t, if (low) b.bottom + t - c else b.top - t, t, c)
    }
}

/** The card behind a piece of HeartGold's X menu: its shadow, its edge and its face, in whole-pixel rounded steps. */
private fun DrawScope.card(art: IntRect, ds: Float) {
    val pad = maxOf(1, Math.round(ds))
    val step = maxOf(1, Math.round(ds * 2))
    val b = IntRect(art.left - pad, art.top - pad, art.right + pad, art.bottom + pad)
    fun fill(r: IntRect, color: Color) {
        fun rect(x: Int, y: Int, w: Int, h: Int) = drawRect(color, Offset(x.toFloat(), y.toFloat()), Size(w.toFloat(), h.toFloat()))
        rect(r.left + 2 * step, r.top, r.width - 4 * step, r.height)
        rect(r.left + step, r.top + step, r.width - 2 * step, r.height - 2 * step)
        rect(r.left, r.top + 2 * step, r.width, r.height - 4 * step)
    }
    fill(IntRect(b.left + step, b.top + step, b.right + step, b.bottom + step), CARD_SHADOW)
    fill(b, CARD_EDGE)
    val t = maxOf(1, step / 2)
    fill(IntRect(b.left + t, b.top + t, b.right - t, b.bottom - t), CARD_FACE)
}

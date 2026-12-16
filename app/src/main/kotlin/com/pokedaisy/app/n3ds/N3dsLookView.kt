package com.pokedaisy.app.n3ds

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RadialGradient
import android.graphics.Shader
import android.view.View

/**
 * SHADERS > FILTER over a 3DS game's surfaces ([N3dsLook.patternFor]): the grid, the scanlines or CRT's stripes laid on
 * each screen's picture, a line per 3DS pixel. Drawn only when the pattern or the screens move (the picture under it is
 * the surfaces', composited by the system), so it costs nothing per frame. Over the surfaces in the window; it takes no
 * touches.
 */
class N3dsLookView(context: Context) : View(context) {
    /** A screen's picture and how many 3DS pixels it is across. */
    data class Screen(val box: N3dsBox, val cols: Int)

    private var pattern = N3dsLook.Pattern()
    private var screens: List<Screen> = emptyList()
    private val line = Paint()
    private val fill = Paint()
    private val corner = Paint()

    init {
        isClickable = false
        isFocusable = false
    }

    fun show(p: N3dsLook.Pattern, on: List<Screen>) {
        if (p == pattern && on == screens) return
        pattern = p
        screens = on
        visibility = if (p.none || on.none { it.box.shown }) GONE else VISIBLE
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val p = pattern
        for (s in screens) if (s.box.shown) draw(canvas, p, s)
    }

    private fun draw(canvas: Canvas, p: N3dsLook.Pattern, s: Screen) {
        val b = s.box
        val xs = N3dsLook.edges(b.x, b.w, s.cols)
        val ys = N3dsLook.edges(b.y, b.h, N3dsLook.H)
        val cell = b.h.toFloat() / N3dsLook.H
        if (p.tint != 0) {
            fill.color = p.tint
            canvas.drawRect(b.x.toFloat(), b.y.toFloat(), b.right.toFloat(), b.bottom.toFloat(), fill)
        }
        if (p.mask > 0f) {
            // Red, green, blue thirds of each column.
            val a = (p.mask * 255).toInt()
            val rgb = intArrayOf(Color.argb(a, 255, 0, 0), Color.argb(a, 0, 255, 0), Color.argb(a, 0, 0, 255))
            for (i in 0 until s.cols) {
                val l = xs[i].toFloat()
                val w = (xs[i + 1] - xs[i]) / 3f
                for (k in 0..2) {
                    fill.color = rgb[k]
                    canvas.drawRect(l + w * k, b.y.toFloat(), l + w * (k + 1), b.bottom.toFloat(), fill)
                }
            }
        }
        if (p.scanAlpha > 0f) {
            line.color = Color.argb((p.scanAlpha * 255).toInt(), 0, 0, 0)
            val band = N3dsLook.lineWidth(cell, p.scanWidth)
            for (i in 0 until N3dsLook.H) canvas.drawRect(b.x.toFloat(), (ys[i + 1] - band).toFloat(), b.right.toFloat(), ys[i + 1].toFloat(), line)
        }
        if (p.gridAlpha > 0f) {
            line.color = Color.argb((p.gridAlpha * 255).toInt(), 0, 0, 0)
            // Whole screen pixels, starting on the edge: a line half a pixel off would grey two (a darker cell than line).
            val w = N3dsLook.lineWidth(cell, p.gridWidth)
            for (i in 1 until s.cols) canvas.drawRect((xs[i] - w / 2).toFloat(), b.y.toFloat(), (xs[i] - w / 2 + w).toFloat(), b.bottom.toFloat(), line)
            for (i in 1 until N3dsLook.H) canvas.drawRect(b.x.toFloat(), (ys[i] - w / 2).toFloat(), b.right.toFloat(), (ys[i] - w / 2 + w).toFloat(), line)
        }
        if (p.vignette > 0f) {
            val cx = b.x + b.w / 2f
            val cy = b.y + b.h / 2f
            val r = maxOf(b.w, b.h) * 0.75f
            corner.shader = RadialGradient(cx, cy, r, intArrayOf(0, 0, Color.argb((p.vignette * 255).toInt(), 0, 0, 0)),
                floatArrayOf(0f, 0.6f, 1f), Shader.TileMode.CLAMP)
            canvas.drawRect(b.x.toFloat(), b.y.toFloat(), b.right.toFloat(), b.bottom.toFloat(), corner)
        }
    }
}

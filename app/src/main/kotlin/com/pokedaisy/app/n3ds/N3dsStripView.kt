package com.pokedaisy.app.n3ds

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.PorterDuff
import android.graphics.PorterDuffColorFilter
import android.graphics.Rect
import android.view.MotionEvent
import android.view.View

/**
 * ONE SCREEN's battle strip and X / Y's X menu column ([N3dsStrip]) over the top screen ([N3dsActivity]): each piece cut
 * out of the touch screen as last read and drawn where [N3dsStrip.place] puts it, on a dark rim, as the desktop draws
 * them (n3ds_frontend.cpp). A press on a piece goes to [onTap]; anywhere else falls through to the views under it.
 */
class N3dsStripView(context: Context) : View(context) {
    /** A press on a piece: the touch-screen point it presses. */
    var onTap: (N3dsStrip.Tap) -> Unit = {}

    private var game: N3dsStrip.Game? = null
    private var lay = N3dsStrip.Layout()
    private var art: Bitmap? = null
    /** A cut-to-shape screen's buttons, cut along their edges (alpha 0 elsewhere), at the touch screen's size. */
    private var cut: Bitmap? = null
    private val shadow = Paint(Paint.FILTER_BITMAP_FLAG).apply {
        colorFilter = PorterDuffColorFilter(0xFF000000.toInt(), PorterDuff.Mode.SRC_IN)
        alpha = 110
    }
    private val back = Paint().apply { color = 0xD714141C.toInt() }
    private val pic = Paint(Paint.FILTER_BITMAP_FLAG)
    private val src = Rect()
    private val dst = Rect()

    init {
        isFocusable = false
    }

    /** The strip for [layout] of [game], its pieces cut from [touch] (the touch screen, 320 x 240 or a whole multiple);
     * a layout not shown hides it. */
    fun show(game: N3dsStrip.Game?, layout: N3dsStrip.Layout, touch: Bitmap?, cutPic: Bitmap? = null) {
        this.game = game
        lay = layout
        if (touch != null) { art = touch; cut = cutPic }
        invalidate()
    }

    fun hide() {
        if (!lay.shown) return
        lay = N3dsStrip.Layout()
        invalidate()
    }

    val shown get() = lay.shown

    override fun onDraw(canvas: Canvas) {
        val g = game ?: return
        val a = art ?: return
        if (!lay.shown) return
        val sc = g.screens[lay.screen]
        val sx = a.width / N3dsPlacer.TOUCH_W
        val sy = a.height / N3dsPlacer.TOUCH_H
        val c = cut
        if (sc.shapes.isNotEmpty() && c != null) {
            // Cut to shape: each button along its own edge over a soft shadow, all of them where the touch screen has
            // them (a cluster) or each in its place in the strip.
            val csx = c.width / N3dsPlacer.TOUCH_W
            val csy = c.height / N3dsPlacer.TOUCH_H
            if (sc.cluster) {
                src.set(0, sc.clusterTop * csy, c.width, c.height)
                drawCut(canvas, c, lay.band)
            } else for ((i, b) in lay.placed.withIndex()) {
                val p = sc.pieces.getOrNull(i) ?: continue
                src.set(p.x * csx, p.y * csy, (p.x + p.w) * csx, (p.y + p.h) * csy)
                drawCut(canvas, c, b)
            }
            return
        }
        for ((i, b) in lay.placed.withIndex()) {
            if (i >= sc.pieces.size || !b.shown) continue
            val p = sc.pieces[i]
            val f = maxOf(2, b.h / 28)
            canvas.drawRect((b.x - f).toFloat(), (b.y - f).toFloat(), (b.right + f).toFloat(), (b.bottom + f).toFloat(), back)
            src.set(p.x * sx, p.y * sy, (p.x + p.w) * sx, (p.y + p.h) * sy)
            dst.set(b.x, b.y, b.right, b.bottom)
            canvas.drawBitmap(a, src, dst, pic)
        }
    }

    /** [src] of the cut picture in [b], over its shadow. */
    private fun drawCut(canvas: Canvas, c: Bitmap, b: N3dsBox) {
        val off = maxOf(2, lay.band.h / 50)
        dst.set(b.x + off, b.y + 3 * off / 2, b.right + off, b.bottom + 3 * off / 2)
        canvas.drawBitmap(c, src, dst, shadow)
        dst.set(b.x, b.y, b.right, b.bottom)
        canvas.drawBitmap(c, src, dst, pic)
    }

    override fun onTouchEvent(e: MotionEvent): Boolean {
        if (e.actionMasked != MotionEvent.ACTION_DOWN) return false
        val t = N3dsStrip.tap(game, lay, e.x.toInt(), e.y.toInt()) ?: return false
        onTap(t)
        return true
    }
}

package com.pokedaisy.app.n3ds

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Paint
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
    private val back = Paint().apply { color = 0xD714141C.toInt() }
    private val pic = Paint(Paint.FILTER_BITMAP_FLAG)
    private val src = Rect()
    private val dst = Rect()

    init {
        isFocusable = false
    }

    /** The strip for [layout] of [game], its pieces cut from [touch] (the touch screen, 320 x 240 or a whole multiple);
     * a layout not shown hides it. */
    fun show(game: N3dsStrip.Game?, layout: N3dsStrip.Layout, touch: Bitmap?) {
        this.game = game
        lay = layout
        if (touch != null) art = touch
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

    override fun onTouchEvent(e: MotionEvent): Boolean {
        if (e.actionMasked != MotionEvent.ACTION_DOWN) return false
        val t = N3dsStrip.tap(game, lay, e.x.toInt(), e.y.toInt()) ?: return false
        onTap(t)
        return true
    }
}

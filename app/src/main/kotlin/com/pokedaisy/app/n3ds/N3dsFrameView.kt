package com.pokedaisy.app.n3ds

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.view.View

/**
 * What 3DS LAYOUT draws around the game's surfaces ([N3dsActivity]): the game dimmed under a floating touch screen (all
 * but the touch screen's own box), and a white frame around a screen that sits on the other (the floating touch screen,
 * PICTURE IN PICTURE's small one), as the desktop draws them. Over the surfaces in the window; it takes no touches.
 */
class N3dsFrameView(context: Context) : View(context) {
    private var p = N3dsPlacement()
    private val dim = Paint().apply { color = 0x73000000 }
    private val edge = Paint().apply { color = 0xFFFFFFFF.toInt() }

    init {
        isClickable = false
        isFocusable = false
    }

    fun show(placement: N3dsPlacement) {
        if (placement == p) return
        p = placement
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val t = p.touch
        if (p.touchFloats && t.shown) {
            val w = width.toFloat()
            val h = height.toFloat()
            canvas.drawRect(0f, 0f, w, t.y.toFloat(), dim)
            canvas.drawRect(0f, t.bottom.toFloat(), w, h, dim)
            canvas.drawRect(0f, t.y.toFloat(), t.x.toFloat(), t.bottom.toFloat(), dim)
            canvas.drawRect(t.right.toFloat(), t.y.toFloat(), w, t.bottom.toFloat(), dim)
        }
        val framed = when {
            p.touchFloats -> t
            p.inset -> if (p.top.w < p.touch.w) p.top else p.touch
            else -> null
        }
        if (framed != null && framed.shown) {
            val e = maxOf(2, framed.w / 160).toFloat()
            val l = framed.x.toFloat()
            val tp = framed.y.toFloat()
            val r = framed.right.toFloat()
            val b = framed.bottom.toFloat()
            canvas.drawRect(l - e, tp - e, r + e, tp, edge)
            canvas.drawRect(l - e, b, r + e, b + e, edge)
            canvas.drawRect(l - e, tp, l, b, edge)
            canvas.drawRect(r, tp, r + e, b, edge)
        }
    }
}

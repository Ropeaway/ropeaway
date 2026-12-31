package com.pokedaisy.app

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.view.Gravity
import android.view.View
import android.widget.FrameLayout
import com.pokedaisy.app.companion.i18n.tr

/**
 * The bottom screen's edge tab: a slim, see-through handle halfway down its left side that flips it between the game's
 * touch screen and the companion ([com.pokedaisy.app.companion.BottomSwap]). On a DS game's 4:3 display ([NdsBottomHost]) and a 3DS
 * game's ([com.pokedaisy.app.n3ds.N3dsActivity]), where the touch screen fills the display and leaves a button no room.
 */
@SuppressLint("ViewConstructor")
class BottomFlipTab(context: Context, private val onFlip: () -> Unit) : View(context) {
    private val d = resources.displayMetrics.density
    private val back = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0x8C101418.toInt() }
    private val mark = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xE6FFFFFF.toInt() }
    private val arrow = Path()

    init {
        isClickable = true
        contentDescription = tr("COMPANION") + " / " + tr("GAME SCREEN")
        setOnClickListener { onFlip() }
    }

    fun place() = FrameLayout.LayoutParams((WIDTH * d).toInt(), (HEIGHT * d).toInt(), Gravity.START or Gravity.CENTER_VERTICAL)

    override fun onDraw(canvas: Canvas) {
        // The handle takes the outer part; the rest is room for the finger.
        val w = SHOWN * d
        val r = 7 * d
        canvas.drawRoundRect(-r, 0f, w, height.toFloat(), r, r, back)
        val cx = w / 2
        val cy = height / 2f
        for (up in listOf(true, false)) {
            val s = if (up) -1 else 1
            arrow.rewind()
            arrow.moveTo(cx - 4 * d, cy + s * 4 * d)
            arrow.lineTo(cx + 4 * d, cy + s * 4 * d)
            arrow.lineTo(cx, cy + s * 11 * d)
            arrow.close()
            canvas.drawPath(arrow, mark)
        }
    }

    private companion object {
        const val WIDTH = 24
        const val SHOWN = 14
        const val HEIGHT = 64
    }
}

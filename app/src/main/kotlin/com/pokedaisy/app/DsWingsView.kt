package com.pokedaisy.app

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Rect
import android.graphics.RectF
import android.graphics.Typeface
import android.view.MotionEvent
import android.view.View
import android.widget.FrameLayout
import androidx.compose.runtime.Composable
import androidx.compose.ui.platform.ComposeView
import com.pokedaisy.app.companion.DsArrangement
import com.pokedaisy.app.companion.DsBox
import com.pokedaisy.app.companion.DsPieceGame
import com.pokedaisy.app.companion.DsPieceLayout
import com.pokedaisy.app.companion.DsPieces
import com.pokedaisy.app.companion.DsWings
import com.pokedaisy.app.companion.shown

/**
 * DS LAYOUT's wings (GameStageLayout.dsWings, over the stage's area under the status bar, beside the game): the
 * companion's panels where the arrangement puts them (TOUCH IN WING, WINGS: [panel] draws each), and TOUCH PIECES' touch
 * screen - the game's buttons lifted out into the wings when [game] knows the screen showing, else its two halves.
 * Taps on a piece or a half are the stylus; anywhere else they fall through.
 */
@SuppressLint("ViewConstructor")
class DsWingsView(
    context: Context,
    private val arrangement: () -> DsArrangement?,
    panel: @Composable (Int) -> Unit,
) : FrameLayout(context) {
    /** The game's pieces (DsPieces.game of its code), or null: the halves only. */
    var game: DsPieceGame? = null
        set(v) { field = v; invalidate() }

    private val panels = List(2) { i ->
        CompanionColors.track(ComposeView(context)).apply {
            visibility = GONE
            setContent { panel(i) }
        }
    }
    private val frame = Bitmap.createBitmap(NdsBottomFrame.W, NdsBottomFrame.H, Bitmap.Config.ARGB_8888)
    private val pixels = IntArray(NdsBottomFrame.W * NdsBottomFrame.H)
    private val sharp = Paint().apply { isFilterBitmap = false }
    private val smooth = Paint().apply { isFilterBitmap = true }
    private val cardFill = Paint().apply { color = Color.argb(200, 16, 24, 32); isAntiAlias = true }
    private val cardEdge = Paint().apply { color = Color.argb(230, 248, 248, 240); style = Paint.Style.STROKE; isAntiAlias = true }
    private val text = Paint().apply {
        color = Color.WHITE; isAntiAlias = true; typeface = Typeface.DEFAULT_BOLD; textAlign = Paint.Align.CENTER
        setShadowLayer(2f, 1f, 1f, Color.BLACK)
    }
    private val src = Rect()
    private val dst = Rect()

    /** The pieces laid out for the screen showing (null: the halves), and each piece's art, as last drawn. */
    private var laid: DsPieceLayout? = null
    private var laidFor: Pair<Int, List<DsBox>>? = null
    private var art: List<Bitmap?> = emptyList()

    /** The piece a press began on (-1: a half, -2: none). */
    private var pressed = -2

    init {
        setWillNotDraw(false)
        panels.forEach { addView(it, LayoutParams(0, 0)) }
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        NdsBottomFrame.attach(this)
    }

    override fun onDetachedFromWindow() {
        NdsBottomFrame.detach(this)
        if (pressed != -2) MgbaCore.pkNdsTouch(false, 0, 0)
        pressed = -2
        super.onDetachedFromWindow()
    }

    override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
        setMeasuredDimension(MeasureSpec.getSize(widthMeasureSpec), MeasureSpec.getSize(heightMeasureSpec))
        val a = arrangement()
        panels.forEachIndexed { i, v ->
            val b = a?.panels?.getOrNull(i)?.takeIf { it.shown }
            v.visibility = if (b != null) VISIBLE else GONE
            if (b != null) v.measure(exactly(b.width), exactly(b.height))
        }
    }

    override fun onLayout(changed: Boolean, left: Int, top: Int, right: Int, bottom: Int) {
        val a = arrangement()
        panels.forEachIndexed { i, v ->
            val b = a?.panels?.getOrNull(i) ?: return@forEachIndexed
            if (v.visibility != GONE) v.layout(b.left, b.top, b.right, b.bottom)
        }
    }

    override fun onDraw(canvas: Canvas) {
        val a = arrangement() ?: return
        if (a.halves.size != 2) return
        NdsBottomFrame.copyInto(frame)
        val g = game
        val pieces = if (a.pieces && g != null) piecesFor(g, a) else null
        if (pieces == null) {
            laid = null
            // The touch screen's halves: its left half (DS x 0-127) in the left wing, its right in the right.
            a.halves.forEachIndexed { i, b ->
                src.set(i * 128, 0, i * 128 + 128, NdsBottomFrame.H)
                dst.set(b.left, b.top, b.right, b.bottom)
                canvas.drawBitmap(frame, src, dst, sharp)
            }
            return
        }
        // The game's buttons, each on its card: the art (whole pixels, smoothed to size below 2x) with its label under
        // it, or an own piece's card with its label.
        val sc = g!!.screens[pieces.screen]
        val r = (4 * pieces.scale).toFloat()
        cardEdge.strokeWidth = maxOf(1f, pieces.scale.toFloat())
        text.textSize = (DsPieces.LABEL * 0.9 * pieces.scale).toFloat()
        sc.pieces.forEachIndexed { i, p ->
            val pl = pieces.placed[i]
            if (!pl.card.shown) return@forEachIndexed
            val card = RectF(pl.card.left.toFloat(), pl.card.top.toFloat(), pl.card.right.toFloat(), pl.card.bottom.toFloat())
            canvas.drawRoundRect(card, r, r, cardFill)
            canvas.drawRoundRect(card, r, r, cardEdge)
            if (p.own) {
                text.textSize = (pl.art.height * 0.55f)
                canvas.drawText(p.label ?: "", pl.art.left + pl.art.width / 2f, pl.art.top + pl.art.height * 0.7f, text)
                text.textSize = (DsPieces.LABEL * 0.9 * pieces.scale).toFloat()
                return@forEachIndexed
            }
            art.getOrNull(i)?.let { bmp ->
                dst.set(pl.art.left, pl.art.top, pl.art.right, pl.art.bottom)
                canvas.drawBitmap(bmp, null, dst, if (pieces.scale >= 2) sharp else smooth)
            }
            pl.label?.let { l -> canvas.drawText(p.label ?: "", l.left + l.width / 2f, l.bottom - l.height * 0.15f, text) }
        }
    }

    /** The screen showing, if [g] knows it, laid out in the wings beside the top screen, its art cut from this frame. */
    private fun piecesFor(g: DsPieceGame, a: DsArrangement): DsPieceLayout? {
        frame.getPixels(pixels, 0, NdsBottomFrame.W, 0, 0, NdsBottomFrame.W, NdsBottomFrame.H)
        val screen = DsPieces.detect(g, pixels)
        if (screen < 0) return null
        val wings = DsPieces.wings(width, height, a.top)
        val key = screen to wings
        val same = laidFor == key
        val l = if (same) laid else DsPieces.arrange(g, screen, wings)
        laidFor = key
        laid = l ?: return null
        // Each piece's art from this frame, into bitmaps kept while the screen stays the same.
        val sc = g.screens[screen]
        if (!same || art.size != sc.pieces.size) {
            art = sc.pieces.map { p -> if (p.own) null else Bitmap.createBitmap(p.w, p.h, Bitmap.Config.ARGB_8888) }
        }
        sc.pieces.forEachIndexed { i, p -> art[i]?.setPixels(DsPieces.art(g, p, pixels), 0, p.w, 0, 0, p.w, p.h) }
        return l
    }

    @SuppressLint("ClickableViewAccessibility")
    override fun onTouchEvent(event: MotionEvent): Boolean {
        val a = arrangement() ?: return false
        if (a.halves.size != 2) return false
        if (NdsBottomFrame.held) { MgbaCore.pkNdsTouch(false, 0, 0); return pressed != -2 }
        val x = event.x.toInt()
        val y = event.y.toInt()
        val g = game
        val l = laid
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                if (g != null && l != null) {
                    val hit = DsPieces.hit(g, l, x, y) ?: return false
                    pressed = hit.first
                    MgbaCore.pkNdsTouch(true, hit.second, hit.third)
                } else {
                    val (tx, ty) = DsWings.touchAt(a.halves, x, y, clamp = false) ?: return false
                    pressed = -1
                    MgbaCore.pkNdsTouch(true, tx, ty)
                }
            }
            MotionEvent.ACTION_MOVE -> when {
                pressed >= 0 && g != null && l != null && pressed < l.placed.size -> {
                    val (tx, ty) = DsPieces.drag(g, l, pressed, x, y)
                    MgbaCore.pkNdsTouch(true, tx, ty)
                }
                pressed == -1 -> DsWings.touchAt(a.halves, x, y, clamp = true)?.let { (tx, ty) -> MgbaCore.pkNdsTouch(true, tx, ty) }
                else -> return false
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                if (pressed == -2) return false
                pressed = -2
                MgbaCore.pkNdsTouch(false, 0, 0)
            }
        }
        return true
    }

    private fun exactly(px: Int) = MeasureSpec.makeMeasureSpec(px.coerceAtLeast(0), MeasureSpec.EXACTLY)
}

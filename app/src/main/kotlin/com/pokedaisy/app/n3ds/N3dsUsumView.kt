package com.pokedaisy.app.n3ds

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Matrix
import android.graphics.Paint
import android.graphics.Path
import android.graphics.PorterDuff
import android.graphics.PorterDuffColorFilter
import android.graphics.Rect
import android.graphics.RectF
import android.graphics.Typeface
import android.view.MotionEvent
import android.view.View
import kotlin.math.sqrt

/**
 * Ultra Sun and Ultra Moon's ONE SCREEN pieces ([N3dsUsum]) over the top screen: the battle buttons cut out of the touch
 * screen along their own outlines, on a soft shadow and a dark rim (and a light one inside it), gold round the game's
 * choice, purple when on; and the X menu drawn anew at the right, as the desktop draws them (n3ds_frontend.cpp's
 * draw_usum_piece and draw_xmenu). A press on a piece goes to [onTap]; anywhere else falls through.
 */
class N3dsUsumView(context: Context) : View(context) {
    var onTap: (N3dsStrip.Tap) -> Unit = {}

    private var lay = N3dsUsum.Layout()
    private var xlay = N3dsUsum.XLayout()
    private var touch: Bitmap? = null
    private var xmArt: Bitmap? = null
    private var xmMask: Bitmap? = null
    private var xmRaw: Bitmap? = null
    private var unit = 1f
    private val fill = Paint(Paint.ANTI_ALIAS_FLAG)
    private val pic = Paint(Paint.FILTER_BITMAP_FLAG or Paint.ANTI_ALIAS_FLAG)
    private val tint = Paint(Paint.FILTER_BITMAP_FLAG)
    private val letter = Paint(Paint.ANTI_ALIAS_FLAG).apply { typeface = Typeface.DEFAULT_BOLD; textAlign = Paint.Align.CENTER }
    private val path = Path()
    private val m = Matrix()
    private val src = Rect()
    private val dst = RectF()

    init {
        isFocusable = false
    }

    val shown get() = lay.pieces.isNotEmpty() || xlay.shown

    /** The battle pieces, cut from [touchPic] (the touch screen as last read in a battle). */
    fun showBattle(layout: N3dsUsum.Layout, touchPic: Bitmap?) {
        lay = layout
        if (touchPic != null) touch = touchPic
        invalidate()
    }

    /** The X menu's pieces; its art, mask and picture from the last clean read. */
    fun showMenu(layout: N3dsUsum.XLayout, art: Bitmap?, mask: Bitmap?, raw: Bitmap?, u: Float) {
        xlay = layout
        if (art != null) { xmArt = art; xmMask = mask; xmRaw = raw }
        unit = u
        invalidate()
    }

    fun hide() {
        if (!shown) return
        lay = N3dsUsum.Layout()
        xlay = N3dsUsum.XLayout()
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        touch?.let { t -> for (c in lay.pieces) drawPiece(canvas, t, c) }
        if (xlay.shown) drawMenu(canvas)
    }

    /** The outline of [c], grown by [grow] from its middle and moved by dx, dy, in view pixels. */
    private fun outline(c: N3dsUsum.Piece, grow: Float, dx: Float, dy: Float): Path {
        val b = c.poly.box
        var cx = 0f
        var cy = 0f
        for (q in c.poly.p) { cx += q[0] / c.poly.n; cy += q[1] / c.poly.n }
        path.reset()
        for ((i, q) in c.poly.p.withIndex()) {
            val x = q[0].coerceIn(0f, N3dsPlacer.TOUCH_W.toFloat())
            val y = q[1].coerceIn(0f, N3dsPlacer.TOUCH_H.toFloat())
            val ox = x - cx
            val oy = y - cy
            val l = sqrt(ox * ox + oy * oy)
            val gx = if (l > 0) ox / l * grow else 0f
            val gy = if (l > 0) oy / l * grow else 0f
            val px = c.x + (x - b[0]) * c.k + gx + dx
            val py = c.y + (y - b[1]) * c.k + gy + dy
            if (i == 0) path.moveTo(px, py) else path.lineTo(px, py)
        }
        path.close()
        return path
    }

    private fun drawPiece(canvas: Canvas, t: Bitmap, c: N3dsUsum.Piece) {
        if (c.poly.n < 3) return
        val a = (255 * c.alpha).toInt()
        val k = c.k
        fun solid(grow: Float, dx: Float, dy: Float, rgb: Int, alpha: Int) {
            fill.color = rgb or 0xFF000000.toInt()
            fill.alpha = alpha
            canvas.drawPath(outline(c, grow, dx, dy), fill)
        }
        solid(2 * k, 2 * k, 3 * k, 0x000000, (110 * c.alpha).toInt())
        if (c.on) solid(6 * k, 0f, 0f, 0xDC40FF, a) else if (c.lit) solid(5 * k, 0f, 0f, 0xFFD652, a)
        if (c.frame and N3dsUsum.F_DARK != 0) solid((if (c.frame and N3dsUsum.F_LIGHT != 0) 3f else 2f) * k, 0f, 0f, 0x0D1226, a)
        if (c.frame and N3dsUsum.F_LIGHT != 0) solid(1.3f * k, 0f, 0f, 0xF2FAFF, a)
        // the touch screen's own picture inside the outline
        val b = c.poly.box
        val sx = t.width.toFloat() / N3dsPlacer.TOUCH_W
        canvas.save()
        canvas.clipPath(outline(c, 0f, 0f, 0f))
        m.setScale(k / sx, k / sx)
        m.postTranslate(c.x - b[0] * k, c.y - b[1] * k)
        pic.alpha = a
        canvas.drawBitmap(t, m, pic)
        canvas.restore()
    }

    private fun drawMenu(canvas: Canvas) {
        val art = xmArt ?: return
        val mask = xmMask ?: return
        val u = unit
        val sx = art.width.toFloat() / N3dsPlacer.TOUCH_W
        val sy = art.height.toFloat() / N3dsPlacer.TOUCH_H
        fun srcOf(x: Float, y: Float, w: Float, h: Float) = src.set((x * sx).toInt(), (y * sy).toInt(), ((x + w) * sx).toInt(), ((y + h) * sy).toInt())
        fun tinted(rgb: Int, alpha: Int) {
            tint.colorFilter = PorterDuffColorFilter(rgb or 0xFF000000.toInt(), PorterDuff.Mode.SRC_IN)
            tint.alpha = alpha
        }
        for (p in xlay.pieces) {
            if (p.part != N3dsUsum.XPart.OPTION) continue
            srcOf(p.sx, p.sy, p.sw, p.sh)
            val k = p.w / p.sw
            tinted(0x000000, 95)
            dst.set(p.x + 3 * u, p.y + 4 * u, p.x + 3 * u + p.w, p.y + 4 * u + p.h)
            canvas.drawBitmap(mask, src, dst, tint)
            if (p.lit) {  // the game's cursor: the pill a size larger in gold under it
                val row = p.option / 2
                val py0 = N3dsUsum.xmRows(xlay.sm)[row][0].toFloat()
                val ph = N3dsUsum.xmRows(xlay.sm)[row][1] - py0
                val g = 5 * u
                srcOf(p.sx, py0, p.sw, ph)
                val l = p.x - g
                val t = p.y + (py0 - p.sy) * k - g
                val r = l + p.w + 2 * g
                val bt = t + ph * k + 2 * g
                tinted(0x0D1226, 255)
                dst.set(l - 2 * u, t - 2 * u, r + 2 * u, bt + 2 * u)
                canvas.drawBitmap(mask, src, dst, tint)
                tinted(0xFFD652, 255)
                dst.set(l, t, r, bt)
                canvas.drawBitmap(mask, src, dst, tint)
                srcOf(p.sx, p.sy, p.sw, p.sh)
            }
            dst.set(p.x, p.y, p.x + p.w, p.y + p.h)
            canvas.drawBitmap(art, src, dst, pic.apply { alpha = 255 })
        }
        for (p in xlay.pieces) when (p.part) {
            N3dsUsum.XPart.BACK, N3dsUsum.XPart.SAVE -> xmRaw?.let { raw ->
                // a framed panel of the game's own picture, as the battle's back button
                val c = N3dsUsum.Piece(
                    N3dsUsum.poly(p.sx, p.sy, p.sx + p.sw, p.sy, p.sx + p.sw, p.sy + p.sh, p.sx, p.sy + p.sh),
                    p.x, p.y, p.w / p.sw, N3dsUsum.F_DARK or N3dsUsum.F_LIGHT, true,
                )
                drawPiece(canvas, raw, c)
            }
            N3dsUsum.XPart.KEY_L, N3dsUsum.XPart.KEY_R -> {
                // a key: a grey edge, a light cap, its letter
                val a = if (p.dim) 90 else 255
                fill.color = 0xFF000000.toInt(); fill.alpha = a * 3 / 10
                canvas.drawRect(p.x + 2 * u, p.y + 3 * u, p.x + 2 * u + p.w, p.y + 3 * u + p.h, fill)
                fill.color = 0xFF686A6C.toInt(); fill.alpha = a
                canvas.drawRect(p.x, p.y, p.x + p.w, p.y + p.h, fill)
                fill.color = 0xFFD5D9DC.toInt(); fill.alpha = a
                val capT = p.y + 3 * u
                val capH = p.h - 9 * u
                canvas.drawRect(p.x + 3 * u, capT, p.x + p.w - 3 * u, capT + capH, fill)
                letter.color = 0xFF282A2F.toInt(); letter.alpha = a
                letter.textSize = capH * 0.75f
                canvas.drawText(if (p.part == N3dsUsum.XPart.KEY_L) "L" else "R", p.x + p.w / 2, capT + capH / 2 + letter.textSize * 0.36f, letter)
                if (p.news) {  // the green "!" of the page with something new
                    fill.color = 0xFF102814.toInt()
                    canvas.drawCircle(p.x + p.w - 3 * u, p.y + 3 * u, 9 * u, fill)
                    fill.color = 0xFF3CC846.toInt()
                    canvas.drawCircle(p.x + p.w - 3 * u, p.y + 3 * u, 7 * u, fill)
                }
            }
            else -> {}
        }
    }

    override fun onTouchEvent(e: MotionEvent): Boolean {
        if (e.actionMasked != MotionEvent.ACTION_DOWN) return false
        val x = e.x.toInt()
        val y = e.y.toInt()
        val t = N3dsUsum.tapXMenu(xlay, x, y) ?: N3dsUsum.tap(lay, x, y) ?: return false
        onTap(t)
        return true
    }
}

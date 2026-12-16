package com.pokedaisy.app.n3ds

import com.pokedaisy.app.companion.GridStrength
import com.pokedaisy.app.companion.ScreenFilter
import com.pokedaisy.app.companion.Smoothing

/**
 * SHADERS and the STATUS BAR on a 3DS game (the GBA / DS player's prefs: `screen_filter`, `grid_strength`, `smoothing`,
 * `status_bar`). Azahar presents with Vulkan and has no hook for a shader on the finished picture, so FILTER is drawn
 * over the screens' surfaces ([N3dsLookView]): lines and a tint laid on the picture, which can darken and tint it but
 * can't read it (no colour bleed, no glow, no GBA COLORS, no UNLIT SCREEN). SMOOTHING is Azahar's own texture filter,
 * run on the textures the game draws from as they're upscaled, not on the finished picture.
 */
object N3dsLook {
    /** The 3DS's own screens, in its pixels: the grid and the lines follow them. */
    const val TOP_W = 400
    const val TOUCH_W = 320
    const val H = 240

    /** Azahar's Settings::TextureFilter for [s]: xBRZ as is, xBR's rounder look as MMPX (Azahar has no xBR), ScaleFX's
     * even outlines as ScaleForce (no ScaleFX either). */
    fun textureFilterFor(s: Smoothing): Int = when (s) {
        Smoothing.OFF -> 0
        Smoothing.XBRZ -> 4
        Smoothing.XBR -> 5
        Smoothing.SCALEFX -> 3
    }

    /** What [N3dsLookView] draws for [filter] at [strength] ([com.pokedaisy.app.ScreenShaders.gridFor]'s strengths).
     * Alphas 0..1 of black lines, as a fraction of a 3DS pixel for their widths. */
    data class Pattern(
        /** Lines between the pixels' columns and rows (LCD, LCD PAPER). */
        val gridAlpha: Float = 0f,
        val gridWidth: Float = 0f,
        /** A dark band across the lower part of each row (SCANLINES, CRT). */
        val scanAlpha: Float = 0f,
        val scanWidth: Float = 0f,
        /** CRT's red / green / blue stripes, one set per pixel column, and its darkened corners. */
        val mask: Float = 0f,
        val vignette: Float = 0f,
        /** LCD PAPER's paper: a light warm wash over the picture (ARGB), 0 for none. */
        val tint: Int = 0,
    ) {
        val none get() = gridAlpha == 0f && scanAlpha == 0f && mask == 0f && vignette == 0f && tint == 0
    }

    fun patternFor(filter: ScreenFilter, strength: GridStrength): Pattern = when (filter) {
        ScreenFilter.NONE -> Pattern()
        ScreenFilter.LCD -> Pattern(gridAlpha = grid(strength, 0.2f, 0.35f, 0.5f), gridWidth = 0.2f)
        ScreenFilter.LCD_PAPER -> Pattern(
            gridAlpha = grid(strength, 0.15f, 0.22f, 0.3f),
            gridWidth = grid(strength, 0.12f, 0.2f, 0.3f),
            tint = 0x1AF4ECD6,
        )
        ScreenFilter.SCANLINES -> Pattern(scanAlpha = 0.35f, scanWidth = 0.5f)
        ScreenFilter.CRT -> Pattern(scanAlpha = 0.25f, scanWidth = 0.4f, mask = 0.08f, vignette = 0.35f)
    }

    private fun grid(s: GridStrength, soft: Float, medium: Float, strong: Float) = when (s) {
        GridStrength.SOFT -> soft
        GridStrength.MEDIUM -> medium
        GridStrength.STRONG -> strong
    }

    /** The picture of a [w] x [h] screen as Azahar draws it in [box]: as large as fits, centred. */
    fun fit(box: N3dsBox, w: Int, h: Int): N3dsBox {
        if (!box.shown || w <= 0 || h <= 0) return N3dsBox.NONE
        return if (box.w.toLong() * h <= box.h.toLong() * w) {
            val ph = (box.w.toLong() * h / w).toInt()
            N3dsBox(box.x, box.y + (box.h - ph) / 2, box.w, ph)
        } else {
            val pw = (box.h.toLong() * w / h).toInt()
            N3dsBox(box.x + (box.w - pw) / 2, box.y, pw, box.h)
        }
    }

    /** Where each of [cells] pixels starts along [length] screen pixels from [start] (so a 4.5x scale's cells come out
     * 4, 5, 4, 5 wide, never drifting): [cells] + 1 edges, the last at the far end. */
    fun edges(start: Int, length: Int, cells: Int): IntArray =
        IntArray(cells + 1) { i -> start + ((i.toLong() * length + cells / 2) / cells).toInt() }

    /** A line [fraction] of a 3DS pixel wide on a screen of [cell] screen pixels to one, in whole screen pixels: at
     * least one, and never the whole cell. */
    fun lineWidth(cell: Float, fraction: Float): Int =
        (cell * fraction).let { Math.round(it) }.coerceIn(1, maxOf(1, cell.toInt() - 1))

    /** The status bar's top for a top screen at [topY] and a bar [barH] tall: above the screen when there's room for it,
     * else over the screen's top edge. */
    fun statusBarY(topY: Int, barH: Int): Int = if (topY >= barH) topY - barH else topY
}

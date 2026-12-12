package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.focusable
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.size
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.runtime.withFrameMillis
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.scale
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ColorFilter
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.key.onKeyEvent
import androidx.compose.ui.input.pointer.pointerInput

/** The launch splash's timings, the desktop's (linux/launch_splash.h). */
object SplashTiming {
    const val MS = 1600L
    const val STILL_MS = 700L
    const val RING_FROM = 100f
    const val RING_TO = 900f
    const val LOGO_FROM = 650f
    const val LOGO_TO = 1050f

    private fun clamp01(x: Float) = x.coerceIn(0f, 1f)
    private fun easeOut(x: Float) = 1 - (1 - x) * (1 - x) * (1 - x)

    /** How much of the ring is drawn at [ms], 0..1. */
    fun ringAt(ms: Long): Float = easeOut(clamp01((ms - RING_FROM) / (RING_TO - RING_FROM)))

    /** The logo's scale and alpha at [ms]: 0.7 up past 1.05, then back to 1 (a small pop). */
    fun logoAt(ms: Long): Pair<Float, Float> {
        val p = clamp01((ms - LOGO_FROM) / (LOGO_TO - LOGO_FROM))
        val alpha = clamp01(p * 2.5f)
        val scale = if (p < 0.6f) 0.7f + 0.35f * easeOut(p / 0.6f) else 1.05f - 0.05f * easeOut((p - 0.6f) / 0.4f)
        return scale to alpha
    }
}

/** The splash's colours: the page's two, the ring's red top and white bottom on a dark rim; NIGHT TRAIL dims them. */
data class SplashColors(val page: Color, val pageLow: Color, val red: Color, val white: Color, val outline: Color, val logoLight: Float)

fun splashColors(look: RopeLook?, dark: Boolean, page: Color, pageLow: Color): SplashColors {
    val (p, pl) = look?.let { lookColors(it, dark).let { c -> c.page to c.pageLow } } ?: (page to pageLow)
    return if (look == RopeLook.NIGHT) SplashColors(p, pl, Color(0xFF9A4036), Color(0xFFBFB39C), Color(0xFF0D0B09), 200f / 255f)
    else SplashColors(p, pl, Color(0xFFD94B3D), Color(0xFFF6F1E6), Color(0xFF1F1A17), 1f)
}

/**
 * The launch splash, as on the desktop: the logo inside a rope ring that draws itself (red over the top from the left,
 * white round the bottom), the logo popping in. Any tap or key skips it; [still] (animations off) shows the finished
 * picture for a moment. [atMs] pins the time (ui-preview's shots).
 */
@Composable
fun RopeSplash(colors: SplashColors, logo: ImageBitmap?, still: Boolean, onDone: () -> Unit, atMs: Long? = null) {
    var ms by remember { mutableLongStateOf(atMs ?: 0L) }
    val length = if (still) SplashTiming.STILL_MS else SplashTiming.MS
    if (atMs == null) LaunchedEffect(Unit) {
        val start = withFrameMillis { it }
        while (true) {
            val now = withFrameMillis { it } - start
            ms = now
            if (now >= length) break
        }
        onDone()
    }
    val shown = if (still) SplashTiming.MS else ms
    val focus = remember { FocusRequester() }
    LaunchedEffect(Unit) { runCatching { focus.requestFocus() } }
    BoxWithConstraints(
        Modifier.fillMaxSize()
            .background(Brush.verticalGradient(listOf(colors.page, colors.pageLow)))
            .pointerInput(Unit) { detectTapGestures { onDone() } }
            .focusRequester(focus).focusable()
            .onKeyEvent { onDone(); true },
        contentAlignment = Alignment.Center,
    ) {
        val side = minOf(maxWidth, maxHeight)
        val r = side * 0.30f
        Canvas(Modifier.fillMaxSize()) {
            val s = minOf(size.width, size.height)
            val rr = s * 0.30f
            val thick = s * 0.035f
            val rim = s * 0.008f
            val sweep = 360f * SplashTiming.ringAt(shown)
            if (sweep > 0f) {
                val c = Offset(size.width / 2, size.height / 2)
                val tl = Offset(c.x - rr, c.y - rr)
                val box = Size(rr * 2, rr * 2)
                drawArc(colors.outline, 180f, sweep, false, tl, box, style = Stroke(thick + rim * 2))
                drawArc(colors.red, 180f, minOf(sweep, 180f), false, tl, box, style = Stroke(thick))
                if (sweep > 180f) drawArc(colors.white, 0f, sweep - 180f, false, tl, box, style = Stroke(thick))
            }
        }
        val (scale, alpha) = SplashTiming.logoAt(shown)
        if (logo != null && alpha > 0f) {
            val light = colors.logoLight
            Image(
                logo, null,
                Modifier.size(r * 2 * 0.98f).scale(scale).alpha(alpha),
                colorFilter = if (light < 1f) ColorFilter.tint(Color(light, light, light), androidx.compose.ui.graphics.BlendMode.Modulate) else null,
            )
        }
    }
}

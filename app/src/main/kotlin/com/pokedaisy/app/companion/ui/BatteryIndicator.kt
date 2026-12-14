package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import com.pokedaisy.app.companion.BatteryStatus
import com.pokedaisy.app.companion.DeviceBattery
import com.pokedaisy.app.companion.PowerNow

private const val BODY_W = 15
private const val BODY_H = 9
private const val INNER_W = BODY_W - 4

/** Charging fill: a green that reads on the white title window. */
private val BatteryCharging = Color(0xFF20A040)

/**
 * The device battery as pixel art in the title window's text colours (with
 * its shadow, like [GbaText]), then its percentage. The fill steps in whole
 * pixels; red at 15% or less, green while charging. Nothing until the first
 * reading ([DeviceBattery]). A small leaf before it while POWER PROFILE's
 * BATTERY is in use ([PowerNow.leaf]; [leaf] sets it for previews), as on the desktop.
 */
@Composable
fun BatteryIndicator(m: GbaTextMetrics, modifier: Modifier = Modifier, status: BatteryStatus? = null, leaf: Boolean? = null) {
    val live by DeviceBattery.status.collectAsState()
    val b = status ?: live ?: return
    val saving = leaf ?: PowerNow.leaf
    val fill = when {
        b.charging -> BatteryCharging
        b.percent <= 15 -> OptionColors.value
        else -> OptionColors.titleText
    }
    val art = batteryBitmap(b.percent)
    // One font pixel, so the body is as tall as the capitals (~9 font pixels).
    val cell = m.lineHeight / 16
    Row(modifier, verticalAlignment = Alignment.CenterVertically) {
        if (saving) {
            PixelArt(
                LEAF,
                mapOf('o' to OptionColors.titleText, 'v' to OptionColors.titleFill, 's' to OptionColors.titleShadow),
                Modifier.size(cell * LEAF[0].length, cell * LEAF.size),
            )
            Spacer(Modifier.width(cell * 4))
        }
        PixelArt(
            art,
            mapOf('o' to OptionColors.titleText, 'f' to fill, 's' to OptionColors.titleShadow),
            Modifier.size(cell * art[0].length, cell * art.size),
        )
        Spacer(Modifier.width(cell * 3))
        GbaText("${b.percent}%", OptionColors.titleText, OptionColors.titleShadow, m)
    }
}

/**
 * POWER PROFILE's leaf (the desktop's pd_leaf, 8x8, its vein in the window's fill), with the text's shadow one pixel
 * right / down: 'o' leaf, 'v' vein, 's' shadow.
 */
internal val LEAF: List<String> = listOf(
    ".....ooos",
    "...ooooos",
    "..oooovos",
    ".ooovooss",
    ".oovooss.",
    ".ovooss..",
    ".oosss...",
    "osss.....",
    "ss.......",
)

/**
 * The battery as rows of 'o' (outline), 'f' (fill), 's' (shadow, one pixel
 * right / down / diagonal like the text's) and '.': a 15x9 body with a 2x3
 * nub, and [percent] of its 11 inner columns filled (at least one while any
 * charge is left).
 */
internal fun batteryBitmap(percent: Int): List<String> {
    val w = BODY_W + 2 + 1
    val h = BODY_H + 1
    val g = Array(h) { CharArray(w) { '.' } }
    for (y in 0 until BODY_H) for (x in 0 until BODY_W) {
        if (y == 0 || y == BODY_H - 1 || x == 0 || x == BODY_W - 1) g[y][x] = 'o'
    }
    for (y in 3..5) for (x in BODY_W until BODY_W + 2) g[y][x] = 'o'
    val filled = if (percent <= 0) 0 else ((percent.coerceAtMost(100) * INNER_W + 50) / 100).coerceIn(1, INNER_W)
    for (y in 2..BODY_H - 3) for (x in 2 until 2 + filled) g[y][x] = 'f'
    val drawn = (0 until h).flatMap { y -> (0 until w).filter { x -> g[y][x] != '.' }.map { x -> x to y } }
    for ((x, y) in drawn) for ((dx, dy) in listOf(1 to 0, 0 to 1, 1 to 1)) {
        val nx = x + dx
        val ny = y + dy
        if (nx < w && ny < h && g[ny][nx] == '.') g[ny][nx] = 's'
    }
    return g.map { String(it) }
}

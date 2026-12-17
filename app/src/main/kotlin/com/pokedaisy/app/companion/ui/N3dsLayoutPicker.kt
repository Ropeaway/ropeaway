package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.n3ds.N3dsBox
import com.pokedaisy.app.n3ds.N3dsPlacer
import com.pokedaisy.app.n3ds.N3dsScreenLayout

/*
 * SETTINGS > 3DS LAYOUT's pick-list (Settings, and the 3DS game's own menu): each layout's name and what it does beside
 * a miniature of a sideways 16:9 screen laid out that way, as DS LAYOUT's pick-list draws its own. The miniatures come
 * from the same [N3dsPlacer.place] the game screen uses (on a 1280 x 720 screen, as the desktop's picker), ONE SCREEN and
 * WINGS with the touch screen floated in over the dimmed game, as they show when it's asked for.
 */

/** The 3DS LAYOUT pick-list over the screen; [onPick] with the layout tapped. */
@Composable
fun N3dsLayoutPicker(current: N3dsScreenLayout, m: GbaTextMetrics, onPick: (N3dsScreenLayout) -> Unit, onDismiss: () -> Unit,
    /** The AUTO layout's pick here: an AUTO line first, lit while [autoOn] (the setting follows AUTO); null: no line. */
    auto: N3dsScreenLayout? = null,
    autoOn: Boolean = false,
    onAuto: () -> Unit = {},
) {
    OptionOverlay(onDismiss, Modifier.widthIn(max = 560.dp)) {
        var focusedRow by remember { mutableStateOf(-1) }
        val rowH = maxOf(m.u * (MINI_H + 10), m.lineHeight + subtitleMetrics(m).lineHeight + m.u * 12)
        Column {
            OptionTitleWindow(tk("3DS LAYOUT"), m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.verticalScroll(rememberScrollState())) {
                    auto?.let { a ->
                        // AUTO: the AUTO layout picks by the game and the screen (FOLLOW AUTO AGAIN).
                        OptionLine(
                            tr("AUTO") + ": " + tr(a.label), if (autoOn) "◀" else null, selected = autoOn && focusedRow < 0 || focusedRow == AUTO_ROW, m,
                            height = rowH, labelWeight = 0.88f, divider = true, subtitle = tk("Picked by the game and the screen"),
                            onFocus = { focusedRow = AUTO_ROW },
                            leading = { N3dsLayoutMiniature(a, Modifier.size(m.u * MINI_W, m.u * MINI_H)) },
                        ) { onAuto() }
                    }
                    N3dsScreenLayout.entries.forEachIndexed { i, layout ->
                        val on = !autoOn && layout == current
                        OptionLine(
                            layout.label, if (on) "◀" else null, selected = on && (focusedRow < 0 || focusedRow == i), m,
                            height = rowH, labelWeight = 0.88f, divider = true, subtitle = layout.subtitle,
                            onFocus = { focusedRow = i },
                            leading = { N3dsLayoutMiniature(layout, Modifier.size(m.u * MINI_W, m.u * MINI_H)) },
                        ) { onPick(layout) }
                    }
                    OptionLine(tk("CANCEL"), null, selected = false, m, onFocus = { focusedRow = N3dsScreenLayout.entries.size }, onClick = onDismiss)
                }
            }
        }
    }
}

/** A miniature's size, in its own pixels (each one GBA pixel on screen): a sideways screen, about 16:9. */
private const val MINI_W = 56
private const val MINI_H = 32

/** The screen the miniatures are placed on (the desktop picker's). */
private const val SHOW_W = 1280
private const val SHOW_H = 720

/** [layout] on a sideways 16:9 screen, stretched over [modifier]'s box. */
@Composable
fun N3dsLayoutMiniature(layout: N3dsScreenLayout, modifier: Modifier = Modifier) {
    val placed = remember(layout) {
        N3dsPlacer.place(layout, SHOW_W, SHOW_H, swapped = false,
            touchWanted = layout == N3dsScreenLayout.ONE_SCREEN || layout == N3dsScreenLayout.WINGS)
    }
    Canvas(modifier) {
        val p = size.width / MINI_W
        val sx = (MINI_W - 2) * p / SHOW_W
        val sy = (MINI_H - 2) * p / SHOW_H
        fun box(b: N3dsBox, c: Color) {
            if (b.shown) drawRect(c, Offset(p + b.x * sx, p + b.y * sy), Size(b.w * sx, b.h * sy))
        }
        drawRect(BEZEL, Offset.Zero, Size(MINI_W * p, MINI_H * p))
        drawRect(BACKDROP, Offset(p, p), Size((MINI_W - 2) * p, (MINI_H - 2) * p))
        box(placed.party, PANEL)
        box(placed.facts, PANEL)
        if (placed.top.shown) {
            box(placed.top, GRASS)
            // A path across the field, a house beside it.
            val t = placed.top
            box(N3dsBox(t.x, t.y + t.h * 5 / 8, t.w, t.h / 6), PATH)
            box(N3dsBox(t.x + t.w / 6, t.y + t.h / 4, t.w / 4, t.h * 3 / 8), ROOF)
            if (placed.touchFloats) drawRect(Color.Black.copy(alpha = 0.45f), Offset(p, p), Size((MINI_W - 2) * p, (MINI_H - 2) * p))
        }
        if (placed.touch.shown) {
            val t = placed.touch
            if (placed.touchFloats || placed.inset) box(N3dsBox(t.x - 12, t.y - 12, t.w + 24, t.h + 24), Color.White)
            box(t, MENU_FRAME)
            box(N3dsBox(t.x + t.w / 12, t.y + t.h / 10, t.w * 5 / 6, t.h * 4 / 5), MENU_FILL)
            box(N3dsBox(t.x + t.w / 6, t.y + t.h / 5, t.w / 4, t.h / 4), BUTTON_A)
            box(N3dsBox(t.x + t.w * 7 / 12, t.y + t.h / 5, t.w / 4, t.h / 4), BUTTON_B)
        }
    }
}

private val BEZEL = Color(0xFF2A2A33)
private val BACKDROP = Color(0xFF15151C)
private val PANEL = Color(0xFF4A5A78)
private val GRASS = Color(0xFF60B850)
private val PATH = Color(0xFFD8C890)
private val ROOF = Color(0xFFD05038)
private val MENU_FRAME = Color(0xFF1E6E3A)
private val MENU_FILL = Color(0xFFD8F0DC)
private val BUTTON_A = Color(0xFF3CB060)
private val BUTTON_B = Color(0xFF58A8E0)

/** The AUTO line's focus row (the layouts' are their indexes). */
private const val AUTO_ROW = -2

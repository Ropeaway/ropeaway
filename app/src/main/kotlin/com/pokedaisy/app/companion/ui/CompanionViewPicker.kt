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
import com.pokedaisy.app.companion.CompanionView
import com.pokedaisy.app.companion.CompanionViewLayout
import com.pokedaisy.app.companion.OpensAs
import com.pokedaisy.app.companion.ViewRect
import com.pokedaisy.app.companion.ViewState
import com.pokedaisy.app.companion.i18n.tk

/*
 * SETTINGS > COMPANION VIEW's and COMPANION OPENS AS' pick-lists (both screens): each choice's name and what it does,
 * beside a miniature of a sideways screen laid out that way by the same CompanionViewLayout the game uses - the game,
 * the party and map wings, the strips, the open companion's panel or window - as DS LAYOUT's picker does for a DS game.
 */

/** The COMPANION VIEW pick-list over the screen; [onPick] with the view tapped (then it closes, as [OptionSelector] does). */
@Composable
fun CompanionViewPicker(current: CompanionView, m: GbaTextMetrics, onPick: (CompanionView) -> Unit, onDismiss: () -> Unit) {
    OptionOverlay(onDismiss, Modifier.widthIn(max = 560.dp)) {
        var focusedRow by remember { mutableStateOf(-1) }
        val rowH = maxOf(m.u * (MINI_H + 10), m.lineHeight + subtitleMetrics(m).lineHeight + m.u * 12)
        Column {
            OptionTitleWindow(tk("COMPANION VIEW"), m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.verticalScroll(rememberScrollState())) {
                    CompanionView.LISTED.forEachIndexed { i, v ->
                        val on = v == current
                        OptionLine(
                            v.label, if (on) "◀" else null, selected = on && (focusedRow < 0 || focusedRow == i), m,
                            height = rowH, labelWeight = 0.88f, divider = true, subtitle = v.subtitle,
                            onFocus = { focusedRow = i },
                            leading = { CompanionViewMiniature(v, Modifier.size(m.u * MINI_W, m.u * MINI_H)) },
                        ) { onPick(v) }
                    }
                    OptionLine(tk("CANCEL"), null, selected = false, m, onFocus = { focusedRow = CompanionView.LISTED.size }, onClick = onDismiss)
                }
            }
        }
    }
}

/**
 * The COMPANION OPENS AS pick-list over the screen: [offered] (SECOND SCREEN only with a second screen), [current]
 * marked (null: AUTO, nothing marked); [onPick] with the choice tapped, then it closes.
 */
@Composable
fun OpensAsPicker(current: OpensAs?, offered: List<OpensAs>, m: GbaTextMetrics, onPick: (OpensAs) -> Unit, onDismiss: () -> Unit) {
    OptionOverlay(onDismiss, Modifier.widthIn(max = 560.dp)) {
        var focusedRow by remember { mutableStateOf(-1) }
        val rowH = maxOf(m.u * (MINI_H + 10), m.lineHeight + subtitleMetrics(m).lineHeight + m.u * 12)
        Column {
            OptionTitleWindow(tk("COMPANION OPENS AS"), m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.verticalScroll(rememberScrollState())) {
                    offered.forEachIndexed { i, o ->
                        val on = o == current
                        OptionLine(
                            o.label, if (on) "◀" else null, selected = on && (focusedRow < 0 || focusedRow == i), m,
                            height = rowH, labelWeight = 0.88f, divider = true, subtitle = o.subtitle,
                            onFocus = { focusedRow = i },
                            leading = { OpensAsMiniature(o, Modifier.size(m.u * MINI_W, m.u * MINI_H)) },
                        ) { onPick(o) }
                    }
                    OptionLine(tk("CANCEL"), null, selected = false, m, onFocus = { focusedRow = offered.size }, onClick = onDismiss)
                }
            }
        }
    }
}

private const val MINI_W = 56
private const val MINI_H = 32

/** The screen the miniatures lay out (a 16:9 handheld's), drawn at the miniature's size. */
private const val SCREEN_W = 1920
private const val SCREEN_H = 1080

/** [view] on a sideways 16:9 screen, in the moment that shows it best (a battle for BATTLE WINGS and FULL SCREEN, the
 * companion open for the views it changes). */
@Composable
fun CompanionViewMiniature(view: CompanionView, modifier: Modifier = Modifier) {
    Canvas(modifier) {
        val k = size.width / SCREEN_W
        fun rect(r: ViewRect, c: Color) {
            if (!r.empty) drawRect(c, Offset(r.x * k, r.y * k), Size(r.w * k, r.h * k))
        }
        val battle = view == CompanionView.BATTLE_WINGS || view == CompanionView.FULL_SCREEN
        // What shows while you play: the companion closed (where it opens is COMPANION OPENS AS').
        val open = false
        val p = CompanionViewLayout.layout(view, ViewState(SCREEN_W, SCREEN_H, companionOpen = open, battle = battle, wingRoom = com.pokedaisy.app.companion.WingRoom.BALANCED))
        rect(ViewRect(0, 0, SCREEN_W, SCREEN_H), BEZEL)
        rect(ViewRect(20, 20, SCREEN_W - 40, SCREEN_H - 40), BACKDROP)
        // The game: grass, a path, a house.
        val g = p.game
        rect(g, if (battle) BATTLE else GRASS)
        rect(ViewRect(g.x, g.y + g.h * 5 / 8, g.w, g.h / 6), if (battle) BATTLE_GROUND else PATH)
        rect(ViewRect(g.x + g.w / 6, g.y + g.h / 4, g.w / 4, g.h * 3 / 8), if (battle) FOE else ROOF)
        // The wings: the party's rows, the map; the strips.
        if (!p.left.empty) {
            rect(p.left.inset(40), PANEL)
            for (i in 0 until 6) rect(ViewRect(p.left.x + 70, p.left.y + 120 + i * 140, p.left.w - 140, 70), PARTY_ROW)
        }
        if (!p.right.empty && p.companion.empty && !open) {
            rect(p.right.inset(40), PANEL)
            rect(p.right.inset(90), if (battle) FOE else MAP)
        }
        rect(p.top.inset(12), STRIP)
        rect(p.bottom.inset(12), STRIP)
        if (p.dim) rect(ViewRect(20, 20, SCREEN_W - 40, SCREEN_H - 40), DIM)
        // The companion where this view opens it.
        val c = p.companionPlace.takeIf { open }
        if (c != null && !c.empty) {
            rect(c, if (p.companionGlass) GLASS_FRAME else Color.White)
            rect(c.inset(40), if (p.companionGlass) GLASS_FILL else MENU_FILL)
            rect(ViewRect(c.x + 80, c.y + 80, c.w / 3, 90), MENU_TAB)
        }
        // FULL SCREEN's battle cards over the game's edges.
        if (p.cards) {
            rect(ViewRect(g.x + 40, g.y + g.h * 2 / 5, g.w / 4, g.h / 5), CARD)
            rect(ViewRect(g.x + g.w * 3 / 4 - 40, g.y + 40, g.w / 4, g.h / 3), CARD)
        }
    }
}

/** [opens] on a sideways 16:9 screen with the companion open: the game moved aside for a side panel, the window over
 * the dimmed game, the whole screen; SECOND SCREEN as two screens side by side. */
@Composable
fun OpensAsMiniature(opens: OpensAs, modifier: Modifier = Modifier) {
    Canvas(modifier) {
        val k = size.width / SCREEN_W
        fun rect(r: ViewRect, c: Color) {
            if (!r.empty) drawRect(c, Offset(r.x * k, r.y * k), Size(r.w * k, r.h * k))
        }
        fun game(g: ViewRect) {
            rect(g, GRASS)
            rect(ViewRect(g.x, g.y + g.h * 5 / 8, g.w, g.h / 6), PATH)
            rect(ViewRect(g.x + g.w / 6, g.y + g.h / 4, g.w / 4, g.h * 3 / 8), ROOF)
        }
        fun companion(c: ViewRect) {
            rect(c, Color.White)
            rect(c.inset(40), MENU_FILL)
            rect(ViewRect(c.x + 80, c.y + 80, c.w / 3, 90), MENU_TAB)
        }
        if (opens == OpensAs.SECOND_SCREEN) {
            // The game's screen on the left, the companion's on the right.
            rect(ViewRect(0, 150, 1100, 780), BEZEL)
            rect(ViewRect(30, 180, 1040, 720), BACKDROP)
            game(ViewRect(70, 210, 960, 640))
            rect(ViewRect(1200, 250, 720, 580), BEZEL)
            companion(ViewRect(1230, 280, 660, 520))
            return@Canvas
        }
        val p = CompanionViewLayout.layout(CompanionView.WINDOW, ViewState(SCREEN_W, SCREEN_H, companionOpen = true, opensAs = opens))
        rect(ViewRect(0, 0, SCREEN_W, SCREEN_H), BEZEL)
        rect(ViewRect(20, 20, SCREEN_W - 40, SCREEN_H - 40), BACKDROP)
        game(p.game)
        if (p.dim) rect(ViewRect(20, 20, SCREEN_W - 40, SCREEN_H - 40), DIM)
        companion(p.companion)
    }
}

private fun ViewRect.inset(d: Int) = ViewRect(x + d, y + d, (w - 2 * d).coerceAtLeast(0), (h - 2 * d).coerceAtLeast(0))

private val BEZEL = Color(0xFF2A2A33)
private val BACKDROP = Color(0xFF8ADBDB)
private val GRASS = Color(0xFF60B850)
private val PATH = Color(0xFFD8C890)
private val ROOF = Color(0xFFD05038)
private val BATTLE = Color(0xFFE8E0C0)
private val BATTLE_GROUND = Color(0xFFB8D088)
private val FOE = Color(0xFF5878C8)
private val PANEL = Color(0xFFFFFFFF)
private val PARTY_ROW = Color(0xFF58B868)
private val MAP = Color(0xFF78C0E8)
private val STRIP = Color(0xFFF0F0F0)
private val DIM = Color(0x73000000)
private val MENU_FILL = Color(0xFFD8F0DC)
private val MENU_TAB = Color(0xFF3CB060)
private val GLASS_FRAME = Color(0xCCFFFFFF)
private val GLASS_FILL = Color(0x99D8F0DC)
private val CARD = Color(0xF0FFFFFF)

/**
 * R3 held (DISPLAY LAYOUT, [com.pokedaisy.app.companion.R3]): BATTLE's looks in a battle, OVERWORLD's off one, over the
 * game; [onPick] with the index tapped (then it closes). [items] are each look's name and what it does.
 */
@Composable
fun LayoutPickList(title: String, items: List<Pair<String, String>>, current: Int, m: GbaTextMetrics, onPick: (Int) -> Unit, onDismiss: () -> Unit) {
    OptionOverlay(onDismiss, Modifier.widthIn(max = 560.dp)) {
        var focusedRow by remember { mutableStateOf(-1) }
        val rowH = m.lineHeight + subtitleMetrics(m).lineHeight + m.u * 12
        Column {
            OptionTitleWindow(title, m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.verticalScroll(rememberScrollState())) {
                    items.forEachIndexed { i, (label, subtitle) ->
                        val on = i == current
                        OptionLine(
                            label, if (on) "◀" else null, selected = on && (focusedRow < 0 || focusedRow == i), m,
                            height = rowH, labelWeight = 0.88f, divider = true, subtitle = subtitle,
                            onFocus = { focusedRow = i },
                        ) { onPick(i) }
                    }
                    OptionLine(tk("CANCEL"), null, selected = false, m, onFocus = { focusedRow = items.size }, onClick = onDismiss)
                }
            }
        }
    }
}

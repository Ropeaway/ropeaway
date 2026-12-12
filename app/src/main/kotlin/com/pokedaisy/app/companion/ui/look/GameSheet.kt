package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp

/** The in-game menu's items, as the desktop's side sheet has them (linux/game_sheet.h), less what Android lacks
 * (Full screen, Switch game: the library is Back to games). */
enum class SheetItem { RESUME, PARTY, SAVE, LOAD, FAST, QUIT }

/** What the sheet shows: the game, where you are, the state's age under Save / Load, fast-forward, a question. */
data class GameSheetModel(
    val title: String,
    val where: String = "",
    val saveSub: String = "None yet",
    val loadSub: String = "None yet",
    val fast: Boolean = false,
    /** The D-pad's item (focus ring), null with touch only. */
    val selected: SheetItem? = null,
    /** A question over the sheet (save over / load / leave), null: none. */
    val ask: String? = null,
    /** The question's picked answer: 0 Cancel, 1 Yes. */
    val askSelected: Int = 0,
)

/** The question each item asks first, as on the desktop (null: none). */
fun sheetAsk(item: SheetItem, stateExists: Boolean): String? = when (item) {
    SheetItem.SAVE -> if (stateExists) "Save a state over the last one?" else null
    SheetItem.LOAD -> if (stateExists) "Load the state? Play since then is undone." else null
    SheetItem.QUIT -> "Back to your games? Save in the game first."
    else -> null
}

private val LIST = listOf(SheetItem.FAST, SheetItem.QUIT)

/** The item after [sel] going [dx] across / [dy] down: the tiles two a row, then the list (game_sheet_move). */
fun sheetMove(sel: SheetItem, dx: Int, dy: Int): SheetItem {
    val tiles = listOf(SheetItem.RESUME, SheetItem.PARTY, SheetItem.SAVE, SheetItem.LOAD)
    val ti = tiles.indexOf(sel)
    if (ti >= 0) {
        val col = ti % 2
        val row = ti / 2
        if (dx != 0) return tiles[row * 2 + (col + dx).coerceIn(0, 1)]
        if (dy < 0) return if (row == 0) sel else tiles[col]
        if (dy > 0) return if (row == 0) tiles[2 + col] else LIST[0]
        return sel
    }
    val li = LIST.indexOf(sel)
    if (dy < 0) return if (li == 0) SheetItem.SAVE else LIST[li - 1]
    if (dy > 0) return if (li + 1 < LIST.size) LIST[li + 1] else sel
    return sel
}

/**
 * The GAME menu as a side sheet over the game, in a Ropeaway look (the desktop's in-game menu A): "Paused", the game
 * and where you are, four big tiles (Resume, Party, Save state, Load state) and a list of the rest; its questions are
 * a small card in the middle of the sheet with Cancel first. A tap beside the sheet resumes.
 */
@Composable
fun GameSheet(
    look: RopeLook, dark: Boolean, model: GameSheetModel,
    onItem: (SheetItem) -> Unit, onAnswer: (Boolean) -> Unit, onDismiss: () -> Unit,
) {
    val context = LocalContext.current
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val t = LookTheme(lookColors(look, dark), lookFont(context, look), ropeEm(maxWidth, maxHeight))
        val c = t.c
        val em = t.em
        val none = remember { MutableInteractionSource() }
        // The game dimmed a little behind the sheet (NIGHT TRAIL more: it's a dark room); a tap there resumes.
        Box(
            Modifier.fillMaxSize().background(Color.Black.copy(alpha = if (look == RopeLook.NIGHT) 0.47f else 0.27f))
                .clickable(interactionSource = none, indication = null, onClick = onDismiss),
        )
        val margin = em * 0.8f
        val w = minOf(maxOf(maxWidth * 0.4f, em * 19f), maxWidth - margin * 2)
        val pad = em * 1.1f
        Box(Modifier.align(Alignment.CenterEnd).padding(margin).width(w).fillMaxHeight()) {
            val body: @Composable () -> Unit = {
                Column(Modifier.fillMaxSize().padding(pad)) {
                    LookText(t, "Paused", 1.4f, bold = true)
                    LookText(t, listOf(model.title, model.where).filter { it.isNotEmpty() }.joinToString(" · "), 0.85f, color = c.muted)
                    Spacer(Modifier.height(em * 0.7f))
                    val tiles = listOf(
                        Triple(SheetItem.RESUME, "Resume", "Back to the game"),
                        Triple(SheetItem.PARTY, "Party", "Your team and bag"),
                        Triple(SheetItem.SAVE, "Save state", model.saveSub),
                        Triple(SheetItem.LOAD, "Load state", model.loadSub),
                    )
                    for (row in 0..1) {
                        Row(horizontalArrangement = Arrangement.spacedBy(em * 0.6f)) {
                            for (col in 0..1) {
                                val (item, label, sub) = tiles[row * 2 + col]
                                Tile(t, label, sub, first = item == SheetItem.RESUME, on = model.selected == item && model.ask == null,
                                    modifier = Modifier.weight(1f)) { onItem(item) }
                            }
                        }
                        Spacer(Modifier.height(em * 0.6f))
                    }
                    Spacer(Modifier.height(em * 0.3f))
                    ListRow(t, "Fast-forward", if (model.fast) "On" else "Off", on = model.selected == SheetItem.FAST && model.ask == null) { onItem(SheetItem.FAST) }
                    Spacer(Modifier.height(em * 0.55f))
                    ListRow(t, "Back to games", null, on = model.selected == SheetItem.QUIT && model.ask == null, danger = true) { onItem(SheetItem.QUIT) }
                }
            }
            if (c.panel != null) {
                LookCard(t, Modifier.fillMaxSize(), fill = c.page, radius = em * 0.5f) {
                    LookCard(t, Modifier.fillMaxSize().padding(em * 0.5f), fill = c.panel, radius = em * 0.35f, shadow = false) { body() }
                }
            } else LookCard(t, Modifier.fillMaxSize()) { body() }
            model.ask?.let { ask ->
                Box(Modifier.matchParentSize().clip(RoundedCornerShape(em * c.radius)).background(Color.Black.copy(alpha = 0.35f)))
                LookCard(t, Modifier.align(Alignment.Center).padding(horizontal = em).fillMaxWidth()) {
                    Column(Modifier.padding(em), verticalArrangement = Arrangement.spacedBy(em * 0.9f)) {
                        LookText(t, ask, 1.0f, bold = true, maxLines = 3)
                        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                            Ringed(t, model.askSelected == 0) { LookButton(t, "Cancel", false) { onAnswer(false) } }
                            Spacer(Modifier.weight(1f))
                            Ringed(t, model.askSelected == 1) { LookButton(t, "Yes", true) { onAnswer(true) } }
                        }
                    }
                }
            }
        }
    }
}

/** The D-pad's focus: the accent round [content]. */
@Composable
private fun Ringed(t: LookTheme, on: Boolean, content: @Composable () -> Unit) {
    Box(if (on) Modifier.border(t.em * 0.2f, t.c.accent, RoundedCornerShape(t.em * 1.2f)).padding(t.em * 0.15f) else Modifier.padding(t.em * 0.35f)) {
        content()
    }
}

@Composable
private fun Tile(t: LookTheme, label: String, sub: String, first: Boolean, on: Boolean, modifier: Modifier, onClick: () -> Unit) {
    val c = t.c
    val rad = t.em * c.radius * 0.8f
    val fill = if (first) c.sel else c.card
    val ink = if (first) c.onSel else c.ink
    Box(
        modifier.then(if (on) Modifier.border(t.em * 0.2f, c.accent, RoundedCornerShape(rad + t.em * 0.3f)).padding(t.em * 0.3f) else Modifier.padding(t.em * 0.3f)),
    ) {
        LookCard(t, Modifier.fillMaxWidth().height(t.em * 3.5f).clickable(onClick = onClick), fill = fill, radius = rad, shadow = false) {
            Column(Modifier.padding(horizontal = t.em * 0.7f, vertical = t.em * 0.4f)) {
                LookText(t, label, 1.05f, color = ink, bold = true)
                LookText(t, sub, 0.75f, color = ink, alpha = 0.8f)
            }
        }
    }
}

@Composable
private fun ListRow(t: LookTheme, label: String, value: String?, on: Boolean, danger: Boolean = false, onClick: () -> Unit) {
    val c = t.c
    val h = t.em * 2.1f
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.25f else h / 2)
    val fill = if (on) (if (c.look == RopeLook.NIGHT) c.accent else c.sel) else Color.Transparent
    val ink = when {
        on -> if (c.look == RopeLook.NIGHT) c.onAccent else c.onSel
        danger -> if (c.look == RopeLook.HANDHELD) Color(0xFFB02A22) else c.accent
        else -> c.ink
    }
    Row(
        Modifier.fillMaxWidth().height(h).clip(shape).background(fill).clickable(onClick = onClick).padding(horizontal = t.em * 0.65f),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        LookText(t, label, 0.95f, color = ink, bold = true)
        Spacer(Modifier.weight(1f))
        if (value != null) LookText(t, value, 0.85f, color = ink, alpha = 0.82f)
    }
}

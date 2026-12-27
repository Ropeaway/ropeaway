package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.BattleInput
import com.pokedaisy.app.companion.data.BATTLE_INPUT_ACTION_SELECT
import com.pokedaisy.app.companion.data.BATTLE_INPUT_MOVE_SELECT
import com.pokedaisy.app.companion.data.SnapshotView

/**
 * BATTLE BOXES (FULL SCREEN CARDS in a GBA battle), the desktop's linux/battle_box.c drawn the same way: while the game
 * waits on its action or move menu, a panel exactly over the game's own text box (its bottom 48 of 160 lines): "What
 * will X do?" and FIGHT / BAG / POKéMON / RUN as four two-tone buttons, then Back and your moves as boxes tinted by
 * their kind, each with the newer games' word for what it does to the foe, its PP, and the damage range on the box the
 * game's cursor is on (a white ring there, so a controller steers the game as usual and the panel follows). A tag
 * under the game's foe box carries the foe's kinds and a wild one's catch chance, only while the
 * foe is on screen. The panel hides while the game talks.
 */
enum class BoxMenu { NONE, ACTIONS, MOVES }

data class BoxMove(val name: String, val kind: String, val pct: Int, val pp: Int, val range: String)

data class BattleBoxInfo(
    val card: BattleCardInfo,
    val menu: BoxMenu,
    val moves: List<BoxMove>,
)

/** The panel's facts from a battle's snapshot; null outside a battle or before the foe is read. */
fun battleBoxInfo(snap: SnapshotView): BattleBoxInfo? {
    val card = battleCardInfo(snap) ?: return null
    val mine = snap.battlePlayer.firstOrNull()?.takeIf { it.species > 0 }
    val menu = when (snap.battleInputState) {
        BATTLE_INPUT_ACTION_SELECT -> BoxMenu.ACTIONS
        BATTLE_INPUT_MOVE_SELECT -> BoxMenu.MOVES
        else -> BoxMenu.NONE
    }
    val moves = mine?.moves.orEmpty().filter { it.name.isNotBlank() }.take(4).map { m ->
        val vs = m.vs.firstOrNull()
        BoxMove(
            nameCase(m.name), nameCase(m.type),
            // A move that does no damage gets no word: its kind's matchup says nothing about it.
            if (m.power <= 0) -1 else vs?.pct ?: -1,
            m.pp, vs?.damage?.label.orEmpty(),
        )
    }
    return BattleBoxInfo(card, menu, moves)
}

/** Whether the foe's tag shows: it has something to say and the foe is still up (a fainted foe's box is gone, so its tag
 * goes too; HP not read yet, 0 of 0, keeps it). The desktop's battle_box_place. */
fun foeTagShown(card: BattleCardInfo): Boolean =
    (card.kinds.isNotEmpty() || card.hint.isNotEmpty()) && !(card.maxHp > 0 && card.hp <= 0)

/** A kind's colour by its name (the desktop's battle_box_kind_rgb), null for one it doesn't know (drawn as Normal). */
fun battleBoxKindColor(kind: String): Color? = KINDS[kind.lowercase()]?.let { Color(0xFF000000 or it) }

/** The word for a move's percent: the desktop's battle_box_word. */
fun battleBoxWord(pct: Int): String = when {
    pct < 0 -> ""
    pct == 0 -> "No effect"
    pct >= 200 -> "Super effective"
    pct < 100 -> "Not very effective"
    else -> "Effective"
}

private val KINDS = mapOf(
    "normal" to 0xd8d6ccL, "fire" to 0xee8130L, "water" to 0x6390f0L, "electric" to 0xf7d02cL, "grass" to 0x7ac74cL,
    "ice" to 0x96d9d6L, "fighting" to 0xb0653aL, "poison" to 0xa33ea1L, "ground" to 0xe2bf65L, "flying" to 0xa98ff3L,
    "psychic" to 0xf95587L, "bug" to 0xa6b91aL, "rock" to 0xb6a136L, "ghost" to 0x735797L, "dragon" to 0x6f35fcL,
    "dark" to 0x705746L, "steel" to 0xb7b7ceL, "fairy" to 0xd685adL, "sound" to 0x5fb8c9L, "light" to 0xf3e9a6L,
)

private val BOX_FILL = Color(0xFF15120F)
private val BOX_INK = Color(0xFFF3ECE0)
private val BOX_MUTED = Color(0xFFB9AD9A)
private val BOX_DARK = Color(0xFF1C1B19)
private val BOX_BACK = Color(0xFF2B2620)
private val NORMAL = Color(0xFFD8D6CC)
private val ACT_TOP = listOf(Color(0xFFFF6A5A), Color(0xFFFFC35A), Color(0xFF7AD66A), Color(0xFF6AA8FF))
private val ACT_LOW = listOf(Color(0xFFE2412F), Color(0xFFEAA12A), Color(0xFF4CB43C), Color(0xFF3F7DE6))
private val ACT_NAME = listOf("FIGHT", "BAG", "POKéMON", "RUN")
private val ACT_SUB = listOf("Your moves", "Items", "Switch", "Escape")

private fun lightKind(c: Color) = c.red * 0.299f + c.green * 0.587f + c.blue * 0.114f > 0.588f

/** The game's own picture inside the box (a GBA's 3:2, a Game Boy's 10:9): [core] where the game says it is (px),
 * else the middle at the box's height (EXPAND's wide battle). */
private fun corePx(core: Rect?, boxW: Float, boxH: Float, aspect: Float = 1.5f): Rect {
    if (core != null && core.width > 0 && core.height > 0) {
        val w = core.height * aspect
        return if (w < core.width) Rect(core.center.x - w / 2, core.top, core.center.x + w / 2, core.bottom) else core
    }
    val h = minOf(boxH, boxW / aspect)
    val w = h * aspect
    return Rect((boxW - w) / 2, (boxH - h) / 2, (boxW + w) / 2, (boxH + h) / 2)
}

/** The game's cursor in the open battle menu, every frame (-1 unknown). */
@Composable
private fun rememberGameCursor(battleInput: BattleInput?): Int {
    var now by remember(battleInput) { mutableIntStateOf(-1) }
    LaunchedEffect(battleInput) {
        while (battleInput != null) {
            androidx.compose.runtime.withFrameMillis { }
            now = battleInput.menuCursor
        }
    }
    return now
}

/** The foe is on screen just now, every frame (no game behind the panel: it is). */
@Composable
private fun rememberFoeShown(battleInput: BattleInput?): Boolean {
    var now by remember(battleInput) { mutableStateOf(battleInput == null) }
    LaunchedEffect(battleInput) {
        while (battleInput != null) {
            androidx.compose.runtime.withFrameMillis { }
            now = battleInput.foeShown
        }
    }
    return now
}

@Composable
fun LookBattleBox(
    look: RopeLook, info: BattleBoxInfo, core: Rect?, battleInput: BattleInput?,
    /** FIGHT / BAG / POKéMON / RUN pressed (0..3); null: the panel is only to read. */
    onAction: ((Int) -> Unit)?,
    /** A move pressed (0..3). */
    onMove: ((Int) -> Unit)?,
    onBack: (() -> Unit)?,
    /** A Game Boy game: its text box is the bottom 48 of 144 lines and its foe box sits higher. */
    gb: Boolean = false,
) {
    val ctx = LocalContext.current
    val font = remember(look) { lookFont(ctx, look) }
    val busy = com.pokedaisy.app.companion.ui.rememberBattleInputBusy(battleInput)
    val cursor = rememberGameCursor(battleInput)
    val foeShown = rememberFoeShown(battleInput)
    val density = LocalDensity.current
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val boxW = with(density) { maxWidth.toPx() }
        val boxH = with(density) { maxHeight.toPx() }
        val c = corePx(core, boxW, boxH, if (gb) 10f / 9f else 1.5f)
        fun dp(px: Float): Dp = with(density) { px.toDp() }
        // The foe's tag: under the game's foe box, at the picture's left.
        val card = info.card
        if (foeShown && foeTagShown(card)) {
            val tem = dp(c.height / 26f)
            Row(
                Modifier.offset(dp(c.left + c.width * 0.06f), dp(c.top + c.height * (if (gb) 0.25f else 0.305f))).clip(RoundedCornerShape(tem * 0.5f))
                    .background(BOX_FILL.copy(alpha = 0.94f)).padding(horizontal = tem * 0.45f, vertical = tem * 0.3f),
                verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(tem * 0.3f),
            ) {
                card.kinds.forEach { KindChip(it, tem, font) }
                if (!card.trainer && card.hint.isNotEmpty()) Txt(card.hint, tem * 0.7f, font, Color(0xFFFFCF5A), bold = true)
            }
        }
        val menu = if (busy) BoxMenu.NONE else info.menu
        if (menu == BoxMenu.NONE) return@BoxWithConstraints
        // The panel: the game's text box, its bottom 48 of 160 lines (a Game Boy's 48 of 144), in from its edges a little.
        val inset = c.height * 0.012f
        val lines = if (gb) 144f else 160f
        val top = c.top + c.height * ((lines - 48f) / lines) + inset
        val h = c.height * (48f / lines) - 2 * inset
        val em = dp(h / 6.4f)
        val shape = RoundedCornerShape(em * 0.6f)
        Box(
            Modifier.offset(dp(c.left + inset), dp(top)).size(dp(c.width - 2 * inset), dp(h))
                .clip(RoundedCornerShape(em * 0.8f)).background(BOX_FILL).padding(em * 0.55f),
        ) {
            if (menu == BoxMenu.ACTIONS) Row(Modifier.fillMaxSize(), horizontalArrangement = Arrangement.spacedBy(em * 0.45f)) {
                Column(Modifier.weight(0.45f).fillMaxHeight().padding(start = em * 0.3f), verticalArrangement = Arrangement.Center) {
                    Txt("What will ${card.you.ifEmpty { "you" }} do?", em, font, BOX_INK, bold = true)
                    Spacer(Modifier.height(em * 0.35f))
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(em * 0.25f)) {
                        Txt("vs ${card.foe}", em * 0.7f, font, BOX_MUTED)
                        card.kinds.forEach { KindChip(it, em * 0.9f, font) }
                    }
                }
                Grid(Modifier.weight(0.55f).fillMaxHeight(), em) { k, mod ->
                    val off = k == 3 && card.trainer
                    val ink = if (k == 1 || k == 2) BOX_DARK else Color.White
                    Box(
                        mod.then(if (cursor == k) Modifier.border(em * 0.16f, Color.White, shape) else Modifier)
                            .clip(shape).background(Brush.verticalGradient(0f to ACT_TOP[k], 0.55f to ACT_TOP[k], 0.55f to ACT_LOW[k]), alpha = if (off) 0.35f else 1f)
                            .then(if (onAction != null && !off) Modifier.clickable(remember { MutableInteractionSource() }, null) { onAction(k) } else Modifier),
                        contentAlignment = Alignment.Center,
                    ) {
                        Column(horizontalAlignment = Alignment.CenterHorizontally) {
                            Txt(ACT_NAME[k], em * 1.05f, font, ink.copy(alpha = if (off) 0.5f else 1f), bold = true)
                            Txt(if (off) "Not in trainer battles" else ACT_SUB[k], em * 0.6f, font, ink.copy(alpha = if (off) 0.6f else 0.8f))
                        }
                    }
                }
            } else Row(Modifier.fillMaxSize(), horizontalArrangement = Arrangement.spacedBy(em * 0.45f)) {
                Box(
                    Modifier.width(em * 2.6f).fillMaxHeight().clip(shape).background(BOX_BACK)
                        .then(if (onBack != null) Modifier.clickable(remember { MutableInteractionSource() }, null) { onBack() } else Modifier),
                    contentAlignment = Alignment.Center,
                ) { Txt("Back", em * 0.75f, font, BOX_INK, bold = true) }
                val n = info.moves.size.coerceIn(1, 4)
                Column(Modifier.weight(1f).fillMaxHeight(), verticalArrangement = Arrangement.spacedBy(em * 0.45f)) {
                    // Fewer than four moves: the ones there take the room (one alone, the whole box; a third, its row).
                    val rows = if (n <= 1) listOf(listOf(0)) else if (n == 2) listOf(listOf(0, 1)) else if (n == 3) listOf(listOf(0, 1), listOf(2)) else listOf(listOf(0, 1), listOf(2, 3))
                    for (row in rows) Row(Modifier.weight(1f).fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(em * 0.45f)) {
                        for (k in row) {
                            val m = info.moves.getOrNull(k)
                            if (m == null) { Spacer(Modifier.weight(1f)); continue }
                            MoveBox(m, cursor == k, em, font, Modifier.weight(1f).fillMaxHeight(), shape,
                                if (onMove != null) ({ onMove(k) }) else null)
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun Grid(modifier: Modifier, em: Dp, cell: @Composable (Int, Modifier) -> Unit) {
    Column(modifier, verticalArrangement = Arrangement.spacedBy(em * 0.45f)) {
        for (r in 0 until 2) Row(Modifier.weight(1f).fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(em * 0.45f)) {
            for (col in 0 until 2) cell(r * 2 + col, Modifier.weight(1f).fillMaxHeight())
        }
    }
}

@Composable
private fun MoveBox(m: BoxMove, focus: Boolean, em: Dp, font: FontFamily, modifier: Modifier, shape: RoundedCornerShape, onPress: (() -> Unit)?) {
    val kc = battleBoxKindColor(m.kind) ?: NORMAL
    val word = battleBoxWord(m.pct)
    val wc = when {
        m.pct >= 200 -> Color(0xFF0B7A2E)
        m.pct == 0 -> Color(0xFF6A6A6A)
        m.pct in 1..99 -> Color(0xFFA3462A)
        else -> Color(0xFF444444)
    }
    Box(
        modifier.then(if (focus) Modifier.border(em * 0.16f, Color.White, shape) else Modifier).padding(if (focus) em * 0.18f else 0.dp)
            .clip(shape).background(lerp(kc, Color.Black, 0.3f)).padding(em * 0.1f)
            .clip(shape).background(Brush.horizontalGradient(0f to kc, 0.04f to kc, 0.04f to lerp(Color.White, kc, 0.26f)))
            .then(if (onPress != null) Modifier.clickable(remember { MutableInteractionSource() }, null) { onPress() } else Modifier)
            .padding(start = em * 0.75f, end = em * 0.45f),
        contentAlignment = Alignment.CenterStart,
    ) {
        Column(Modifier.fillMaxWidth()) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Txt(m.name, em * 0.95f, font, BOX_DARK, bold = true, modifier = Modifier.weight(1f))
                if (m.kind.isNotEmpty()) KindChip(m.kind, em, font)
            }
            Row(verticalAlignment = Alignment.CenterVertically) {
                Txt(word, em * 0.62f, font, wc, bold = true, modifier = Modifier.weight(1f))
                Txt((if (focus && m.range.isNotEmpty()) m.range + "  " else "") + "PP ${m.pp}", em * 0.62f, font, Color(0xFF3A3A36))
            }
        }
    }
}

@Composable
private fun KindChip(kind: String, em: Dp, font: FontFamily) {
    val c = battleBoxKindColor(kind) ?: NORMAL
    Box(Modifier.clip(RoundedCornerShape(em * 0.25f)).background(c).padding(horizontal = em * 0.35f, vertical = em * 0.06f)) {
        Txt(kind, em * 0.62f, font, if (lightKind(c)) Color(0xFF222222) else Color.White, bold = true)
    }
}

@Composable
private fun Txt(text: String, size: Dp, font: FontFamily, color: Color, bold: Boolean = false, modifier: Modifier = Modifier) {
    val sp: TextUnit = with(LocalDensity.current) { size.toSp() }
    androidx.compose.foundation.text.BasicText(
        text, modifier,
        style = TextStyle(color = color, fontFamily = font, fontWeight = if (bold) FontWeight.SemiBold else FontWeight.Normal, fontSize = sp, lineHeight = sp * 1.15f),
        maxLines = 1, overflow = TextOverflow.Ellipsis,
    )
}

/**
 * BATTLE WINGS' MOVES as battle boxes, the desktop's pd_ui_bt_wing: each move a box washed with its kind (a plain kind
 * white) with the newer games' word in capitals. With [battleInput] (a GBA game whose menu can be pressed): while the
 * game asks what to do, FIGHT / BAG / POKéMON / RUN instead; while it asks for a move, a tap on a box picks it. The
 * game's cursor is ringed in the theme's accent, so a controller steers the game as usual.
 */
@Composable
fun WingBattleBoxes(
    info: BattleBoxInfo,
    battleInput: BattleInput?,
    text: @Composable (String, Color, Modifier) -> Unit,
    ink: Color, muted: Color, strong: Color, fill: Color, ring: Color,
    onAction: (Int) -> Unit, onMove: (Int) -> Unit,
) {
    val cursor = rememberGameCursor(battleInput)
    val gap = 4.dp
    val shape = RoundedCornerShape(3.dp)
    if (battleInput != null && info.menu == BoxMenu.ACTIONS) {
        Column(verticalArrangement = Arrangement.spacedBy(gap)) {
            for (row in 0..1) Row(horizontalArrangement = Arrangement.spacedBy(gap)) {
                for (col in 0..1) {
                    val i = row * 2 + col
                    val off = i == 3 && info.card.trainer
                    val top = if (off) Color(0xFF8C8C94) else ACT_TOP[i]
                    val low = if (off) Color(0xFF6C6C74) else ACT_LOW[i]
                    Box(
                        Modifier.weight(1f).height(40.dp)
                            .then(if (cursor == i) Modifier.border(2.dp, ring, shape) else Modifier)
                            .padding(if (cursor == i) 3.dp else 0.dp)
                            .clip(shape).background(Brush.verticalGradient(0f to top, 0.5f to top, 0.5f to low, 1f to low))
                            .then(if (off) Modifier else Modifier.clickable { onAction(i) }),
                        contentAlignment = Alignment.Center,
                    ) { text(ACT_NAME[i], Color.White, Modifier) }
                }
            }
        }
        return
    }
    val picking = battleInput != null && info.menu == BoxMenu.MOVES
    Column(verticalArrangement = Arrangement.spacedBy(gap)) {
        info.moves.forEachIndexed { i, mv ->
            val kind = if (mv.kind.equals("normal", true)) Color(0xFFF4F2EA) else battleBoxKindColor(mv.kind) ?: Color(0xFFF4F2EA)
            Row(
                Modifier.fillMaxWidth().height(IntrinsicSize.Min)
                    .then(if (picking && cursor == i) Modifier.border(2.dp, ring, shape).padding(3.dp) else Modifier)
                    .clip(shape).background(lerp(fill, kind, 0.28f))
                    .then(if (picking) Modifier.clickable { onMove(i) } else Modifier),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(Modifier.width(3.dp).fillMaxHeight().background(kind))
                Column(Modifier.weight(1f).padding(horizontal = 5.dp, vertical = 3.dp)) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        text(mv.name, ink, Modifier.weight(1f))
                        text("PP ${mv.pp}", muted, Modifier)
                    }
                    val word = battleBoxWord(mv.pct).uppercase()
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        text(word, if (mv.pct >= 200) strong else if (mv.pct in 0..99) muted else ink, Modifier.weight(1f))
                        if (mv.range.isNotEmpty()) text(mv.range, strong, Modifier)
                    }
                }
            }
        }
    }
}

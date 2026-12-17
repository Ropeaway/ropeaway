package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.dp
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.onPlaced
import androidx.compose.ui.layout.positionInParent
import com.pokedaisy.app.companion.data.SnapshotView
import com.pokedaisy.app.companion.i18n.tk

/**
 * BATTLE > FULL SCREEN CARDS, the desktop's linux/battle_cards.c drawn the same way: four cards over the game, each in
 * one of six places ([com.pokedaisy.app.companion.BtCards]): the foe (name, level, HP rope, kinds, a wild one's catch
 * chance), your side (name, level, HP rope), FIGHT / BAG / PARTY / RUN and your moves (each tagged Strong, Weak or No
 * effect against the foe). The commands and moves press the game's battle menu; a card dragged onto another place goes
 * there, swapping with a card already in it.
 */
data class BattleCardInfo(
    val foe: String,
    val level: Int,
    val hp: Int,
    val maxHp: Int,
    val kinds: List<String>,
    val hint: String,
    /** Your moves and what each does to the foe, percent (-1 unknown, 0 nothing, 200 double). */
    val moves: List<Pair<String, Int>>,
    /** Your side: your battler's name, level and HP ("" before it's read). */
    val you: String = "",
    val youLevel: Int = 0,
    val youHp: Int = 0,
    val youMaxHp: Int = 0,
    /** A trainer's battle: RUN does nothing there. */
    val trainer: Boolean = false,
)

/** The cards' facts from a battle's snapshot; null outside a battle or before the foe is read. */
fun battleCardInfo(snap: SnapshotView): BattleCardInfo? {
    if (!snap.inBattle) return null
    val foe = snap.battleOpponent.firstOrNull()?.takeIf { it.species > 0 } ?: return null
    val mine = snap.battlePlayer.firstOrNull()?.takeIf { it.species > 0 }
    val wild = snap.isTrainerBattle == false
    return BattleCardInfo(
        foe = nameCase(foe.name), level = foe.level, hp = foe.hp, maxHp = foe.maxHp,
        kinds = foe.types.filter { it.isNotBlank() }.distinct().map(::nameCase),
        hint = if (wild) catchHint(foe.hp, foe.maxHp, foe.status) else "",
        moves = mine?.moves.orEmpty().filter { it.name.isNotBlank() }.take(4).map { m ->
            // A move that does no damage gets no tag: its kind's matchup says nothing about it.
            nameCase(m.name) to (if (m.power <= 0) -1 else m.vs.firstOrNull()?.pct ?: -1)
        },
        you = mine?.let { nameCase(it.shownName) }.orEmpty(), youLevel = mine?.level ?: 0,
        youHp = mine?.hp ?: 0, youMaxHp = mine?.maxHp ?: 0, trainer = snap.isTrainerBattle == true,
    )
}

/** The desktop's bezel_catch_hint: the Gen 3 catch formula's two levers, the foe's HP and its status. */
fun catchHint(hp: Int, maxHp: Int, status: String): String {
    if (maxHp <= 0) return ""
    val pct = hp * 100 / maxHp
    val deep = status == "SLP" || status == "FRZ"
    val other = status.isNotBlank() && !deep && status != "FNT"
    return sentenceCase(
        tk(
            when {
                deep && pct <= 50 -> "CATCH: GREAT CHANCE"
                pct <= 20 || (pct <= 50 && (deep || other)) -> "CATCH: GOOD CHANCE"
                pct <= 50 || deep -> "CATCH: FAIR CHANCE"
                else -> "CATCH: WEAKEN IT FIRST"
            },
        ),
    )
}

/** A move's tag: battle_cards_word's rule. */
fun battleCardWord(pct: Int): String = when {
    pct < 0 -> ""
    pct == 0 -> sentenceCase(tk("NO EFFECT"))
    pct >= 200 -> sentenceCase(tk("STRONG"))
    pct < 100 -> sentenceCase(tk("WEAK"))
    else -> ""
}

/** "WATER JET" -> "Water Jet"; a name already in mixed case is kept. */
internal fun nameCase(s: String): String =
    if (s.any { it.isLowerCase() }) s
    else s.lowercase().split(' ').joinToString(" ") { w -> w.replaceFirstChar { it.titlecase() } }

/** A card's width, a big button's height and the gap between buttons, em (the desktop's SLOT_*_EM). */
private const val SLOT_CARD_EM = 12f
private const val SLOT_BUTTON_EM = 2.1f
private const val SLOT_GAP_EM = 0.4f

/** The em of the cards on a [sw] x [sh] screen (dp): the desktop's card_em. */
fun battleCardsEm(sw: Float, sh: Float) = minOf(sw / 50f, sh / 31f).coerceAtLeast(8f)

/** The place a card let go with its middle at ([x], [y]) goes to: the top or bottom half, the left, middle or right third
 * (battle_cards_slot_at). */
fun battleSlotAt(sw: Float, sh: Float, x: Float, y: Float): com.pokedaisy.app.companion.BtSlot {
    val col = if (x < sw / 3f) 0 else if (x < 2 * sw / 3f) 1 else 2
    return com.pokedaisy.app.companion.BtSlot.entries[(if (y < sh / 2f) 0 else 3) + col]
}

/** Whether [card] has something to show (battle_cards_slots' show[]). */
fun battleCardShown(info: BattleCardInfo, card: com.pokedaisy.app.companion.BtCard) = when (card) {
    com.pokedaisy.app.companion.BtCard.FOE, com.pokedaisy.app.companion.BtCard.COMMANDS -> info.foe.isNotEmpty()
    com.pokedaisy.app.companion.BtCard.SIDE -> info.you.isNotEmpty()
    com.pokedaisy.app.companion.BtCard.MOVES -> info.moves.isNotEmpty()
}

@Composable
fun LookBattleSlots(
    look: RopeLook, dark: Boolean, info: BattleCardInfo,
    /** The places ([com.pokedaisy.app.companion.BtCards]'s value). */
    cards: Int,
    /** FIGHT / BAG / PARTY / RUN pressed (0..3); null: the cards are only to read. */
    onAction: ((Int) -> Unit)?,
    /** A move pressed (0..3). */
    onMove: ((Int) -> Unit)?,
    /** A card dropped on another place. */
    onPut: (com.pokedaisy.app.companion.BtCard, com.pokedaisy.app.companion.BtSlot) -> Unit,
) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val sw = maxWidth.value
        val sh = maxHeight.value
        val em = battleCardsEm(sw, sh)
        val pad = 0.8f * em
        val w = minOf(SLOT_CARD_EM * em, (sw - 4 * pad) / 3f)
        val t = LookTheme(lookColors(look, dark), rememberLookFont(look), em.dp)
        val density = LocalDensity.current.density
        for (card in com.pokedaisy.app.companion.BtCard.entries.filter { battleCardShown(info, it) }) androidx.compose.runtime.key(card) {
            val slot = com.pokedaisy.app.companion.BtCards.slotOf(cards, card)
            val align = when (slot) {
                com.pokedaisy.app.companion.BtSlot.TOP_LEFT -> Alignment.TopStart
                com.pokedaisy.app.companion.BtSlot.TOP_MIDDLE -> Alignment.TopCenter
                com.pokedaisy.app.companion.BtSlot.TOP_RIGHT -> Alignment.TopEnd
                com.pokedaisy.app.companion.BtSlot.BOTTOM_LEFT -> Alignment.BottomStart
                com.pokedaisy.app.companion.BtSlot.BOTTOM_MIDDLE -> Alignment.BottomCenter
                com.pokedaisy.app.companion.BtSlot.BOTTOM_RIGHT -> Alignment.BottomEnd
            }
            // Dragged: drawn where the finger has it, dropped on the place its middle is over.
            val drag = remember(card, slot) { androidx.compose.runtime.mutableStateOf(androidx.compose.ui.geometry.Offset.Zero) }
            val middle = remember(card, slot) { floatArrayOf(0f, 0f) }
            val modifier = Modifier.align(alignment = align).padding(pad.dp).width(w.dp)
                .onPlaced { c ->
                    val p = c.positionInParent()
                    middle[0] = (p.x + c.size.width / 2f) / density
                    middle[1] = (p.y + c.size.height / 2f) / density
                }
                .graphicsLayer { translationX = drag.value.x; translationY = drag.value.y }
                .pointerInput(card, slot) {
                    detectDragGestures(
                        onDragStart = { drag.value = androidx.compose.ui.geometry.Offset.Zero },
                        onDragCancel = { drag.value = androidx.compose.ui.geometry.Offset.Zero },
                        onDragEnd = {
                            val to = battleSlotAt(sw, sh, middle[0] + drag.value.x / density, middle[1] + drag.value.y / density)
                            drag.value = androidx.compose.ui.geometry.Offset.Zero
                            if (to != slot) onPut(card, to)
                        },
                        onDrag = { change, by -> change.consume(); drag.value += by },
                    )
                }
            when (card) {
                com.pokedaisy.app.companion.BtCard.FOE -> FoeCard(t, info, false, modifier)
                com.pokedaisy.app.companion.BtCard.SIDE -> SideCard(t, info, modifier)
                com.pokedaisy.app.companion.BtCard.COMMANDS -> GridCard(
                    t, modifier,
                    listOf(tk("FIGHT"), tk("BAG"), tk("PARTY"), tk("RUN")).map { com.pokedaisy.app.companion.i18n.tr(it) to "" },
                    primary = 0,
                    off = { it == 3 && info.trainer },
                    onPress = onAction,
                )
                com.pokedaisy.app.companion.BtCard.MOVES -> GridCard(
                    t, modifier, info.moves.map { (name, pct) -> name to battleCardWord(pct) }, primary = -1,
                    strong = { info.moves.getOrNull(it)?.second?.let { p -> p >= 200 } == true },
                    onPress = onMove,
                )
            }
        }
    }
}

/** Your side: your battler's name and level over its HP rope. */
@Composable
private fun SideCard(t: LookTheme, info: BattleCardInfo, modifier: Modifier) {
    LookCard(t, modifier) {
        Column(Modifier.fillMaxWidth().padding(t.em * 0.7f), verticalArrangement = Arrangement.spacedBy(t.em * 0.35f)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                LookText(t, info.you, 0.82f, Modifier.weight(1f), bold = true)
                if (info.youLevel > 0) LookText(t, "Lv ${info.youLevel}", 0.62f, color = t.c.muted)
            }
            if (info.youMaxHp > 0) Rope(t, info.youHp.toFloat() / info.youMaxHp, Modifier.fillMaxWidth())
        }
    }
}

/** Two by two buttons (FIGHT / BAG / PARTY / RUN, or the moves with their tags); [onPress] null: only to read. */
@Composable
private fun GridCard(
    t: LookTheme, modifier: Modifier, items: List<Pair<String, String>>, primary: Int,
    off: (Int) -> Boolean = { false }, strong: (Int) -> Boolean = { false }, onPress: ((Int) -> Unit)?,
) {
    LookCard(t, modifier) {
        Column(Modifier.fillMaxWidth().padding(t.em * 0.7f), verticalArrangement = Arrangement.spacedBy(t.em * SLOT_GAP_EM)) {
            for (row in 0 until 2) Row(horizontalArrangement = Arrangement.spacedBy(t.em * SLOT_GAP_EM)) {
                for (col in 0 until 2) {
                    val k = row * 2 + col
                    val item = items.getOrNull(k)
                    if (item == null) {
                        Spacer(Modifier.weight(1f).height(t.em * SLOT_BUTTON_EM))
                        continue
                    }
                    val shape = RoundedCornerShape(if (t.c.look == RopeLook.HANDHELD) t.em * 0.3f else t.em * SLOT_BUTTON_EM / 2)
                    val hot = k == primary
                    val dim = off(k)
                    val tap = remember { MutableInteractionSource() }
                    // The tag sits on the button's top edge, outside its clip (the desktop's).
                    Box(Modifier.weight(1f)) {
                        Box(
                            Modifier.fillMaxWidth().height(t.em * SLOT_BUTTON_EM).clip(shape).background(if (hot) t.c.accent else t.c.sel)
                                .border(maxOf(1f, t.em.value * t.c.edgeW).dp, t.c.edge, shape)
                                .then(if (onPress != null && !dim) Modifier.clickable(tap, null) { onPress(k) } else Modifier),
                            contentAlignment = Alignment.Center,
                        ) {
                            LookText(t, item.first, 0.72f, color = if (hot) t.c.onAccent else t.c.onSel, bold = true, alpha = if (dim) 0.45f else 1f)
                        }
                        if (item.second.isNotEmpty()) Box(Modifier.align(Alignment.TopEnd).offset(x = -t.em * 0.3f, y = -t.em * 0.45f)) {
                            CardTag(t, item.second, if (strong(k)) t.c.accent else t.c.ink, if (strong(k)) t.c.onAccent else t.c.card)
                        }
                    }
                }
            }
        }
    }
}

/**
 * A DS battle in FULL SCREEN: the foe's card in the battle strip's message room (the strip's left end, as the desktop's
 * battle_cards_draw_ds puts it), as large as that room lets it be; the strip's move cards carry the tags themselves.
 */
@Composable
fun LookFoeCardFit(look: RopeLook, dark: Boolean, info: BattleCardInfo, modifier: Modifier = Modifier) {
    BoxWithConstraints(modifier, contentAlignment = Alignment.CenterStart) {
        val em = minOf(maxHeight.value / 6.2f, maxWidth.value / 8.5f).coerceAtLeast(6f)
        val t = LookTheme(lookColors(look, dark), rememberLookFont(look), em.dp)
        FoeCard(t, info, false, Modifier.width(minOf(maxWidth.value, em * 9.5f).dp))
    }
}

@Composable
private fun rememberLookFont(look: RopeLook) = androidx.compose.ui.platform.LocalContext.current.let { ctx ->
    remember(look) { lookFont(ctx, look) }
}

@Composable
internal fun FoeCard(t: LookTheme, info: BattleCardInfo, compact: Boolean, modifier: Modifier) {
    LookCard(t, modifier) {
        Column(Modifier.fillMaxWidth().padding(t.em * 0.7f), verticalArrangement = Arrangement.spacedBy(t.em * 0.35f)) {
            if (!compact) Row(verticalAlignment = Alignment.CenterVertically) {
                LookText(t, info.foe, 0.82f, Modifier.weight(1f), bold = true)
                if (info.level > 0) LookText(t, "Lv ${info.level}", 0.62f, color = t.c.muted)
            }
            if (!compact && info.maxHp > 0) Rope(t, info.hp.toFloat() / info.maxHp, Modifier.fillMaxWidth())
            if (info.kinds.isNotEmpty()) Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.35f)) {
                info.kinds.forEach { CardTag(t, it, t.c.card, t.c.ink) }
            }
            if (info.hint.isNotEmpty()) LookText(t, info.hint, 0.62f, color = t.c.muted)
        }
    }
}

@Composable
internal fun MovesCard(t: LookTheme, info: BattleCardInfo, modifier: Modifier) {
    LookCard(t, modifier) {
        Column(Modifier.fillMaxWidth().padding(t.em * 0.7f), verticalArrangement = Arrangement.spacedBy(t.em * 0.3f)) {
            LookText(t, sentenceCase(tk("YOUR MOVES")), 0.62f, color = t.c.muted)
            info.moves.forEach { (name, pct) ->
                Row(Modifier.height(t.em * 1.0f), verticalAlignment = Alignment.CenterVertically) {
                    LookText(t, name, 0.72f, Modifier.weight(1f))
                    val word = battleCardWord(pct)
                    if (word.isNotEmpty()) {
                        Spacer(Modifier.width(t.em * 0.4f))
                        val strong = pct >= 200
                        CardTag(t, word, if (strong) t.c.accent else t.c.card, if (strong) t.c.onAccent else t.c.muted)
                    }
                }
            }
        }
    }
}

@Composable
internal fun CardTag(t: LookTheme, label: String, fill: Color, text: Color) {
    val shape = RoundedCornerShape(if (t.c.look == RopeLook.HANDHELD) t.em * 0.15f else t.em * 0.5f)
    Box(
        Modifier.clip(shape).background(fill).border(maxOf(1f, t.em.value * 0.1f).dp, t.c.edge, shape)
            .padding(horizontal = t.em * 0.36f, vertical = t.em * 0.04f),
    ) { LookText(t, label, 0.62f, color = text, bold = true) }
}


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
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.data.SnapshotView
import com.pokedaisy.app.companion.i18n.tk

/**
 * COMPANION VIEW > FULL SCREEN's battle cards, the desktop's linux/battle_cards.c drawn the same way: the foe's card
 * (name, level, HP rope, kinds, a wild one's catch chance) on the left, your moves on the right (each tagged Strong,
 * Weak or No effect against the foe), in the side bars when they're wide enough, else over the game's edges below
 * its foe box. A tap on either card puts both away for that battle.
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

/** Where the cards go: battle_cards_place's rule, in dp. */
data class BattleCardsPlace(
    val em: Float, val x0: Float, val x1: Float, val y0: Float, val y1: Float, val w: Float, val side: Boolean,
) {
    /** Over the game: the foe's card shows only its kinds and catch hint (the game shows its name, level and HP). */
    val compact get() = !side
}

fun battleCardsPlace(sw: Float, sh: Float, game: Rect): BattleCardsPlace {
    val em = minOf(sw / 50f, sh / 31f).coerceAtLeast(11f)
    val pad = 0.8f * em
    val left = game.left
    val right = sw - game.right
    val bar = minOf(left, right)
    return if (bar - 2 * pad >= 8 * em) {
        val w = minOf(bar - 2 * pad, 12 * em)
        val y = maxOf(pad, game.top + game.height * 0.22f)
        BattleCardsPlace(em, (left - w) / 2, game.right + (right - w) / 2, y, y, w, true)
    } else {
        // Over the game, clear of its own boxes: the foe's card under the foe's box (two in a double) and above the
        // text box, the moves' card in the top right corner above your box.
        val w = 9.5f * em
        BattleCardsPlace(em, pad, sw - pad - w, maxOf(pad, game.top + game.height * 0.40f), maxOf(pad, game.top + game.height * 0.02f), w, false)
    }
}

@Composable
fun LookBattleCards(
    look: RopeLook, dark: Boolean, info: BattleCardInfo,
    /** The game's own picture, in this view's pixels; null = the whole view. */
    gamePx: Rect?,
    showMoves: Boolean = true,
    onHide: () -> Unit,
) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val density = LocalDensity.current.density
        val sw = maxWidth.value
        val sh = maxHeight.value
        val game = gamePx?.let { Rect(it.left / density, it.top / density, it.right / density, it.bottom / density) }
            ?: Rect(0f, 0f, sw, sh)
        val p = battleCardsPlace(sw, sh, game)
        val t = LookTheme(lookColors(look, dark), rememberLookFont(look), p.em.dp)
        val tap = remember { MutableInteractionSource() }
        val hide = Modifier.clickable(tap, null, onClick = onHide)
        if (!p.compact || info.kinds.isNotEmpty() || info.hint.isNotEmpty())
            FoeCard(t, info, p.compact, Modifier.offset(p.x0.dp, p.y0.dp).width(p.w.dp).then(hide))
        if (showMoves && info.moves.isNotEmpty()) MovesCard(t, info, Modifier.offset(p.x1.dp, p.y1.dp).width(p.w.dp).then(hide))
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


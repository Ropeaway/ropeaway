package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.layout.size
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.graphics.Color
import com.pokedaisy.app.companion.data.POCKET_BATTLE_ITEMS
import com.pokedaisy.app.companion.data.POCKET_BERRIES
import com.pokedaisy.app.companion.data.POCKET_KEY_ITEMS
import com.pokedaisy.app.companion.data.POCKET_MEDICINE
import com.pokedaisy.app.companion.data.POCKET_POKE_BALLS
import com.pokedaisy.app.companion.data.POCKET_TM_HM
import com.pokedaisy.app.companion.data.activePocketOrder
import com.pokedaisy.app.companion.data.spriteAsset
import com.pokedaisy.app.companion.data.typeIdOf
import com.pokedaisy.app.companion.data.typeMatchups
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.gestures.detectHorizontalDragGestures
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.remember
import androidx.compose.runtime.getValue
import androidx.compose.runtime.setValue
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.dp
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import com.pokedaisy.app.companion.BtDetail
import com.pokedaisy.app.companion.OwDetail
import com.pokedaisy.app.companion.OwSide
import com.pokedaisy.app.companion.data.GuideRomSource
import com.pokedaisy.app.companion.data.wildSetOf
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.Density
import com.pokedaisy.app.companion.data.MonView
import com.pokedaisy.app.companion.data.SnapshotView
import com.pokedaisy.app.companion.data.dsDayPeriod
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.look.battleCardInfo
import com.pokedaisy.app.companion.ui.look.battleCardWord

/*
 * COMPANION VIEW's wings and strips (BATTLE WINGS, WINGS, STEP BACK; CompanionWings places them): the desktop's side
 * panels, made of the companion's own pieces - the party as the HUD draws it, the MAP tab's map, the battle cards'
 * facts in OPTION windows - over the game's backdrop. They show; the companion is where things are done.
 */

/** Which wing or strip ([CompanionWingPane]). */
enum class WingPane { LEFT, RIGHT, TOP, BOTTOM }

/** A wing's least width in dp at its own density: narrower wings draw the pixel font smaller, never under 1x. */
private const val WING_MIN_DP = 132f

/**
 * OVERWORLD's WINGS draw finer still: about twenty letters a line, so a full name, its level, both types and the HP
 * numbers fit (a 320 px wing on a 2560 x 1600 tablet drew the pixel font at 3x and cut names at ten letters).
 */
private const val OW_WING_MIN_DP = 176f

/**
 * Screen pixels of wing width a font pixel may take, at most ([LocalWingFontPixel]): a 320 px wing keeps its two, a
 * 240 px one (a 16:10 screen) draws at 1.5 and a narrower one (a Steam Deck's 160) finer still, down to [WING_FONT_PIXEL_MIN], so whole
 * names fit at any screen shape.
 */
private const val WING_PX_PER_FONT_PIXEL = 160f
private const val WING_FONT_PIXEL_MIN = 1f

/** A strip's least height in dp at its own density. */
private const val STRIP_MIN_DP = 22f

/**
 * One wing or strip: the party (left), the battle in a battle or else the map (right), or a line of facts (top: the
 * place, or the foe; bottom: money, badges and time, or what your moves do). The panes draw at a density that gives
 * them room ([WING_MIN_DP]), like the side panel's companion.
 */
@Composable
fun CompanionWingPane(
    pane: WingPane, snapshot: SnapshotView, onOpen: () -> Unit,
    /** OVERWORLD's WINGS off a battle: this wing's details, top to bottom (null: the party, or the map, as before). */
    details: List<OwDetail>? = null,
    /** A detail dragged across toward the other wing: it stays there. */
    onMove: (OwDetail, OwSide) -> Unit = { _, _ -> },
    /** BATTLE WINGS in a battle: this wing's details, top to bottom (null: the party, or the battle, as before). */
    battleDetails: List<BtDetail>? = null,
    onBattleMove: (BtDetail, OwSide) -> Unit = { _, _ -> },
    /** A GBA game's battle menu, worked from BATTLE WINGS' MOVES (null: the moves only show). */
    battleInput: com.pokedaisy.app.companion.BattleInput? = null,
) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val outer = LocalDensity.current
        val strip = pane == WingPane.TOP || pane == WingPane.BOTTOM
        // UI SIZE ON TV while docked (companion.Docked), as far as the wing has room.
        val ui = com.pokedaisy.app.companion.Docked.uiScale
        // A battle fills the wings with BATTLE WINGS' details whatever the field's wings show (SAME AS OVERWORLD kept the
        // old party and battle panes there, which cut names short and left the right wing nearly empty).
        val side = pane == WingPane.LEFT || pane == WingPane.RIGHT
        val bt = battleDetails ?: if (snapshot.inBattle && side) com.pokedaisy.app.companion.BtSplit.split(BtDetail.DEFAULT, 0)
            .let { if (pane == WingPane.LEFT) it.left else it.right } else null
        // The wings' details draw finer (about twenty letters a line), in a battle too, so whole names and both kinds fit.
        val fine = details != null || (bt != null && snapshot.inBattle)
        val d = if (strip) minOf(outer.density * ui, constraints.maxHeight / STRIP_MIN_DP)
        else minOf(outer.density * ui, constraints.maxWidth / if (fine) OW_WING_MIN_DP else WING_MIN_DP)
        val game = snapshot.game
        if (game != null && !strip) GameBackdrop(game)
        val fit = if (fine && side) (constraints.maxWidth / WING_PX_PER_FONT_PIXEL).coerceAtLeast(WING_FONT_PIXEL_MIN) else null
        CompositionLocalProvider(
            LocalDensity provides Density(d.coerceAtLeast(1f), outer.fontScale),
            LocalWingFontPixel provides fit,
        ) {
            if (bt != null && snapshot.inBattle && side) {
                BtWing(bt, snapshot, if (pane == WingPane.LEFT) OwSide.RIGHT else OwSide.LEFT, onOpen, onBattleMove, battleInput)
            } else if (details != null && (pane == WingPane.LEFT || pane == WingPane.RIGHT)) {
                OwWing(details, snapshot, if (pane == WingPane.LEFT) OwSide.RIGHT else OwSide.LEFT, onOpen, onMove)
            } else when (pane) {
                WingPane.LEFT -> WingParty(snapshot.party, onOpen)
                WingPane.RIGHT -> if (snapshot.inBattle) WingBattle(snapshot, onOpen) else WingMap(snapshot)
                WingPane.TOP, WingPane.BOTTOM -> WingStrip(stripText(pane, snapshot))
            }
        }
    }
}

/** How far (dp) a detail is dragged toward the other wing before it goes there. */
private const val OW_DRAG_DP = 48f

/** Dragging this toward the other wing ([toward] +1 right, -1 left) far enough calls [onMove]. */
@Composable
private fun Modifier.dragAcross(key: Any, toward: Float, onMove: () -> Unit): Modifier {
    val far = with(LocalDensity.current) { OW_DRAG_DP.dp.toPx() }
    val moved = remember { floatArrayOf(0f) }
    return pointerInput(key, toward) {
        detectHorizontalDragGestures(
            onDragStart = { moved[0] = 0f },
            onDragEnd = { if (moved[0] * toward >= far) onMove() },
            onHorizontalDrag = { _, dx -> moved[0] += dx },
        )
    }
}

/**
 * OVERWORLD's WINGS: one wing's details, as the desktop's pd_ui_ow_wing stacks them: the party in its share of the
 * height, the minimap in what's left, the rest a card each under them. Dragging a detail toward the game (to [other],
 * the other wing) moves it there and keeps it there.
 */
@Composable
private fun OwWing(details: List<OwDetail>, snapshot: SnapshotView, other: OwSide, onOpen: () -> Unit, onMove: (OwDetail, OwSide) -> Unit) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    val toward = if (other == OwSide.RIGHT) 1f else -1f
    val cards = details.filter { it != OwDetail.PARTY && it != OwDetail.MINIMAP }
    val map = OwDetail.MINIMAP in details
    Column(Modifier.fillMaxSize().padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 3)) {
        if (OwDetail.PARTY in details) {
            // The party takes the room its rows need (no gaps between them); the map, or the space at the foot, the rest.
            Box(Modifier.fillMaxWidth().dragAcross(OwDetail.PARTY, toward) { onMove(OwDetail.PARTY, other) }) {
                WingPartyCard(snapshot.party, m, onOpen)
            }
        }
        if (map) {
            Box(Modifier.fillMaxWidth().weight(1f).dragAcross(OwDetail.MINIMAP, toward) { onMove(OwDetail.MINIMAP, other) }) {
                WingMap(snapshot, padded = false)
            }
        }
        for (d in cards) {
            val body = owCard(d, snapshot, m) ?: continue
            OptionListWindow(m, Modifier.fillMaxWidth().dragAcross(d, toward) { onMove(d, other) }.soundClickable(onClick = onOpen)) {
                Column(Modifier.padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) { body() }
            }
        }
        if (!map) Spacer(Modifier.weight(1f))
    }
}

/**
 * BATTLE WINGS: one wing's details, as the desktop's pd_ui_bt_wing stacks them, each under its name: the foe, your
 * moves, your side, the party's HP, whether you have the foe (CAUGHT) and the field (who moves first). Dragging a detail
 * toward the game moves it to the other wing and keeps it there; the wing scrolls when they don't all fit.
 */
@Composable
private fun BtWing(
    details: List<BtDetail>, snapshot: SnapshotView, other: OwSide, onOpen: () -> Unit, onMove: (BtDetail, OwSide) -> Unit,
    battleInput: com.pokedaisy.app.companion.BattleInput? = null,
) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    val toward = if (other == OwSide.RIGHT) 1f else -1f
    val info = battleCardInfo(snapshot)
    val foe = snapshot.battleOpponent.firstOrNull()?.takeIf { it.species > 0 }
    val you = snapshot.battlePlayer.firstOrNull()?.takeIf { it.species > 0 }
    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(u * 4).soundClickable(onClick = onOpen),
        verticalArrangement = Arrangement.spacedBy(u * 3),
    ) {
        val boxes = com.pokedaisy.app.companion.ui.look.battleBoxInfo(snapshot)?.takeIf { it.moves.isNotEmpty() }
        val menu = boxes?.menu ?: com.pokedaisy.app.companion.ui.look.BoxMenu.NONE
        for (d in details) {
            val asBoxes = d == BtDetail.MOVES && boxes != null
            val body = if (asBoxes) null else btBody(d, snapshot, info, foe, you) ?: continue
            val asks = asBoxes && battleInput != null && menu == com.pokedaisy.app.companion.ui.look.BoxMenu.ACTIONS
            val picking = asBoxes && battleInput != null && menu == com.pokedaisy.app.companion.ui.look.BoxMenu.MOVES
            OptionListWindow(m, Modifier.fillMaxWidth().dragAcross(d, toward) { onMove(d, other) }) {
                Column(Modifier.padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        GbaText(tr(if (asks) "YOUR TURN" else d.label), OptionColors.value, OptionColors.valueShadow, m, Modifier.weight(1f))
                        if (picking) Box(
                            Modifier.background(Color(0xFF6C6C74), RoundedCornerShape(u * 2))
                                .soundClickable { battleInput?.back() }.padding(horizontal = u * 3),
                        ) { GbaText(tr("BACK"), Color.White, Color.Transparent, m) }
                    }
                    if (boxes != null && asBoxes) com.pokedaisy.app.companion.ui.look.WingBattleBoxes(
                        boxes, battleInput,
                        text = { t, color, mod -> GbaText(t, color, Color.Transparent, m, mod) },
                        ink = OptionColors.label, muted = OptionColors.muted, strong = OptionColors.value,
                        fill = OptionColors.listFill, ring = OptionColors.value,
                        onAction = { k -> if (!(k == 3 && boxes.card.trainer)) battleInput?.selectAction(k) },
                        onMove = { k -> battleInput?.selectMove(k) },
                    ) else body?.invoke()
                }
            }
        }
    }
}

/** The speed a battler has now (the desktop's battle_speed): its stage on it, a quarter when paralysed; -1 unknown. */
fun battleSpeed(b: MonView?): Int {
    val stats = b?.battleStats ?: return -1
    var v = stats.getOrNull(2)?.takeIf { it > 0 } ?: return -1
    val st = b.statStages?.getOrNull(2) ?: 0
    v = if (st >= 0) v * (2 + st) / 2 else v * 2 / (2 - st)
    if (b.status == "PAR") v /= 4
    return v
}

/** Who moves first, the desktop's draw_speed line (null: a speed isn't known). */
fun speedLine(you: MonView?, foe: MonView?): String? {
    val a = battleSpeed(you)
    val b = battleSpeed(foe)
    if (a < 0 || b < 0) return null
    return tr(if (a > b) "YOU MOVE FIRST" else if (a < b) "FOE MOVES FIRST" else "SPEED TIE") + "  $a/$b"
}

/** A detail's lines under its name (null: nothing to show now, so it's left out). */
private fun btBody(
    d: BtDetail, snapshot: SnapshotView, info: com.pokedaisy.app.companion.ui.look.BattleCardInfo?, foe: MonView?, you: MonView?,
): (@Composable () -> Unit)? = when (d) {
    BtDetail.FOE -> {
        {
            val m = rememberGbaTextMetrics(1f)
            val u = m.u
            if (info == null) GbaText(tr("NO FOE ON THE FIELD"), OptionColors.muted, OptionColors.mutedShadow, m)
            else {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    GbaText(info.foe, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f))
                    if (info.level > 0) GbaText("${info.level}", OptionColors.muted, OptionColors.mutedShadow, m)
                }
                if (info.maxHp > 0) HudHpBar(info.hp, info.maxHp, Modifier.fillMaxWidth().height(u * 5))
                if (foe != null && foe.types.isNotEmpty()) Row(horizontalArrangement = Arrangement.spacedBy(u * 2)) {
                    foe.types.take(2).forEach { TypeBadge(it, tagPixel = m.fontPixel * 0.75f) }
                } else if (info.kinds.isNotEmpty()) GbaText(info.kinds.joinToString(" / "), OptionColors.fieldMove, OptionColors.fieldMoveShadow, m)
                // What hurts it (4x first), what it shrugs off and what does nothing, as the kinds' own tags.
                if (foe != null) {
                    MatchupTags(tr("WEAK TO"), foe.weaknesses.sortedByDescending { it.pct }, m)
                    MatchupTags(tr("RESISTS"), foe.resistances, m)
                    MatchupTags(tr("NO EFFECT"), foe.immunities, m)
                }
            }
        }
    }
    BtDetail.MOVES -> info?.moves?.takeIf { it.isNotEmpty() }?.let { moves ->
        {
            val m = rememberGbaTextMetrics(1f)
            val u = m.u
            moves.forEach { (name, pct) ->
                Row(verticalAlignment = Alignment.CenterVertically) {
                    GbaText(name, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f))
                    val word = battleCardWord(pct)
                    if (word.isNotEmpty()) {
                        Spacer(Modifier.width(u * 3))
                        val strong = pct >= 200
                        GbaText(word, if (strong) OptionColors.value else OptionColors.muted, if (strong) OptionColors.valueShadow else OptionColors.mutedShadow, m)
                    }
                }
            }
        }
    }
    BtDetail.SIDE -> you?.let { mon ->
        {
            val m = rememberGbaTextMetrics(1f)
            val u = m.u
            Row(verticalAlignment = Alignment.CenterVertically) {
                HudMonIcon(mon, hudIconSize(m), u)
                Column(Modifier.padding(start = u * 3).weight(1f), verticalArrangement = Arrangement.spacedBy(u)) {
                    // The name has its line to itself (a ten-letter name in full); the level leads the HP line.
                    GbaText(com.pokedaisy.app.companion.ui.look.nameCase(mon.shownName), OptionColors.label, OptionColors.labelShadow, m)
                    if (mon.types.isNotEmpty()) Row(horizontalArrangement = Arrangement.spacedBy(u * 2)) {
                        mon.types.take(2).forEach { TypeBadge(it, tagPixel = m.fontPixel * 0.75f) }
                    }
                }
            }
            if (mon.maxHp > 0) Row(verticalAlignment = Alignment.CenterVertically) {
                if (mon.level > 0) {
                    GbaText(tr("Lv{0}", mon.level), OptionColors.muted, OptionColors.mutedShadow, m)
                    Spacer(Modifier.width(u * 3))
                }
                HudHpBar(mon.hp, mon.maxHp, Modifier.weight(1f).height(u * 5))
                Spacer(Modifier.width(u * 3))
                GbaText("${mon.hp}/${mon.maxHp}", OptionColors.muted, OptionColors.mutedShadow, m)
            }
            // The ability and the held item, then the stat changes as green (up) and red (down) tags.
            val ability = mon.abilityName.orEmpty()
            val item = mon.heldItem?.ifEmpty { tr("NO ITEM") }.orEmpty()
            // A line each, so a long ability and a long item both read whole.
            if (ability.isNotEmpty()) GbaText(ability, OptionColors.label, OptionColors.labelShadow, m)
            if (item.isNotEmpty()) GbaText(item, OptionColors.muted, OptionColors.mutedShadow, m)
            StageTags(mon.statStages, m)
        }
    }
    // The party as the overworld's wing lists it (a row a member: its name, level, kinds and HP), the one out framed.
    BtDetail.PARTY_HP -> snapshot.party.takeIf { it.isNotEmpty() }?.let { party ->
        {
            val m = rememberGbaTextMetrics(1f)
            val u = m.u
            Column(verticalArrangement = Arrangement.spacedBy(u)) {
                party.take(6).forEach { mon ->
                    val out = you != null && !mon.isEgg && mon.species == you.species && mon.personality == you.personality
                    Box(
                        if (out) Modifier.fillMaxWidth().border(u, OptionColors.value, RoundedCornerShape(u * 2)).padding(horizontal = u * 2)
                        else Modifier.fillMaxWidth().padding(horizontal = u * 2),
                    ) { WingPartyRow(mon, m) }
                }
            }
        }
    }
    BtDetail.CAUGHT -> {
        val dex = snapshot.pokedex
        val have = if (foe == null || dex == null) null
        else com.pokedaisy.app.companion.data.PokedexSource.nationalOf(dex.tables, foe.species) in dex.caught
        val hint = info?.hint.orEmpty()
        if (have == null && hint.isEmpty()) null else {
            {
                val m = rememberGbaTextMetrics(1f)
                if (have != null) GbaText(tr(if (have) "CAUGHT" else "NOT CAUGHT"), if (have) OptionColors.value else OptionColors.muted, if (have) OptionColors.valueShadow else OptionColors.mutedShadow, m)
                // A wild one's chance as four steps (weaken it first, fair, good, great), then the words.
                if (hint.isNotEmpty() && foe != null) CatchSteps(catchStep(foe.hp, foe.maxHp, foe.status), m)
                if (hint.isNotEmpty()) GbaText(hint, OptionColors.label, OptionColors.labelShadow, m, maxLines = 2)
            }
        }
    }
    BtDetail.FIELD -> if (foe == null) null else {
        {
            val m = rememberGbaTextMetrics(1f)
            val a = battleSpeed(you)
            val b = battleSpeed(foe)
            if (a < 0 || b < 0) GbaText(tr("NOTHING ON THE FIELD"), OptionColors.muted, OptionColors.mutedShadow, m)
            else {
                // Who moves first, then both speeds as bars against the faster one (the desktop's bt_speed).
                GbaText(tr(if (a > b) "YOU FIRST" else if (a < b) "FOE FIRST" else "SPEED TIE"), OptionColors.label, OptionColors.labelShadow, m)
                SpeedBar(tr("YOU"), a, maxOf(a, b), Color(0xFF4AA0E8), m)
                SpeedBar(tr("FOE"), b, maxOf(a, b), Color(0xFFE8742C), m)
            }
        }
    }
}

/** A row of kinds' tags under a name (nothing when [list] is empty); 4x ones carry their 4x. */
@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun MatchupTags(label: String, list: List<com.pokedaisy.app.companion.data.TypeMatchup>, m: GbaTextMetrics) {
    if (list.isEmpty()) return
    val u = m.u
    GbaText(label, OptionColors.muted, OptionColors.mutedShadow, m)
    androidx.compose.foundation.layout.FlowRow(
        horizontalArrangement = Arrangement.spacedBy(u * 2), verticalArrangement = Arrangement.spacedBy(u * 2),
    ) {
        list.forEach { t ->
            Row(verticalAlignment = Alignment.CenterVertically) {
                TypeBadge(t.type, tagPixel = m.fontPixel * 0.75f)
                if (t.pct >= 400) GbaText("4x", OptionColors.value, OptionColors.valueShadow, m)
            }
        }
    }
}

private val STAGE_NAMES = listOf("ATK", "DEF", "SPE", "SPA", "SPD", "ACC", "EVA")

/** The stat changes as tags, green up and red down (the desktop's focus_extras pills); nothing when none. */
@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun StageTags(stages: List<Int>?, m: GbaTextMetrics) {
    val on = stages.orEmpty().withIndex().filter { it.value != 0 && it.index < STAGE_NAMES.size }
    if (on.isEmpty()) return
    val u = m.u
    androidx.compose.foundation.layout.FlowRow(
        horizontalArrangement = Arrangement.spacedBy(u * 2), verticalArrangement = Arrangement.spacedBy(u * 2),
    ) {
        on.forEach { (i, v) ->
            Box(Modifier.background(if (v > 0) Color(0xFF48A858) else Color(0xFFD84838), RoundedCornerShape(u * 2)).padding(horizontal = u * 2)) {
                GbaText(STAGE_NAMES[i] + (if (v > 0) "+$v" else "$v"), Color.White, Color.Transparent, m)
            }
        }
    }
}

/** A wild foe's catch step, 0 (weaken it first) to 3 (great), as [com.pokedaisy.app.companion.ui.look.catchHint] words it. */
internal fun catchStep(hp: Int, maxHp: Int, status: String): Int {
    if (maxHp <= 0) return 0
    val pct = hp * 100 / maxHp
    val deep = status == "SLP" || status == "FRZ"
    val other = status.isNotBlank() && !deep && status != "FNT"
    return when {
        deep && pct <= 50 -> 3
        pct <= 20 || (pct <= 50 && (deep || other)) -> 2
        pct <= 50 || deep -> 1
        else -> 0
    }
}

/** Four steps lit up to [step]: red, yellow, green, bright green. */
@Composable
private fun CatchSteps(step: Int, m: GbaTextMetrics) {
    val u = m.u
    val lit = listOf(Color(0xFFD84838), Color(0xFFE8B830), Color(0xFF48A858), Color(0xFF6CE07C))
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(u * 2)) {
        for (i in 0..3) Box(Modifier.weight(1f).height(u * 4).background(if (i <= step) lit[step] else OptionColors.listFill, RoundedCornerShape(u)))
    }
}

/** A speed as a bar against [top] with its number. */
@Composable
private fun SpeedBar(who: String, v: Int, top: Int, color: Color, m: GbaTextMetrics) {
    val u = m.u
    Row(verticalAlignment = Alignment.CenterVertically) {
        GbaText(who, OptionColors.muted, OptionColors.mutedShadow, m, Modifier.width(u * 22))
        Box(Modifier.weight(1f).height(u * 4).background(OptionColors.listFill, RoundedCornerShape(u))) {
            Box(Modifier.fillMaxWidth(if (top > 0) (v.toFloat() / top).coerceIn(0.05f, 1f) else 0f).height(u * 4).background(color, RoundedCornerShape(u)))
        }
        Spacer(Modifier.width(u * 3))
        GbaText("$v", OptionColors.label, OptionColors.labelShadow, m)
    }
}

/** A card's heading: its name, and a word or count at its right. */
@Composable
private fun CardHead(label: String, right: String?, m: GbaTextMetrics) {
    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
        GbaText(tr(label), OptionColors.value, OptionColors.valueShadow, m, Modifier.weight(1f))
        if (right != null) GbaText(right, OptionColors.muted, OptionColors.mutedShadow, m)
    }
}

/** A detail's one-line card: its name and its value. */
private fun factCard(label: String, value: String, m: GbaTextMetrics): @Composable () -> Unit = {
    Row(verticalAlignment = Alignment.CenterVertically) {
        GbaText(tr(label), OptionColors.muted, OptionColors.mutedShadow, m)
        Spacer(Modifier.width(m.u * 4))
        GbaText(value, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f), maxLines = 3)
    }
}

/** The bag's pockets as the WINGS card counts them, in the bag's order, short names. */
private fun pocketShort(pocket: Int) = when (pocket) {
    POCKET_POKE_BALLS -> tk("BALLS")
    POCKET_TM_HM -> tk("TMs")
    POCKET_BERRIES -> tk("BERRIES")
    POCKET_KEY_ITEMS -> tk("KEY")
    POCKET_MEDICINE -> tk("MEDS")
    POCKET_BATTLE_ITEMS -> tk("BATTLE")
    else -> tk("ITEMS")
}

/**
 * A detail's card in the wing (null: nothing to say now, so it's left out): the steps left, the creatures here as
 * pictures (the ones you have faded, a dot on the rest), the bag by pocket, the PC's count, the money, the badges and
 * time played, the next leader with their team's top level, what your party is weak to, the dex.
 */
@Composable
private fun owCard(d: OwDetail, snapshot: SnapshotView, m: GbaTextMetrics): (@Composable () -> Unit)? {
    val u = m.u
    val card = snapshot.trainerCard
    return when (d) {
        OwDetail.REPEL -> snapshot.repelSteps?.takeIf { it > 0 }?.let { factCard("REPEL STEPS", tr("{0} steps", it), m) }
        OwDetail.WILD -> {
            val live = snapshot.guideTables
            val set = live?.wildSetOf(snapshot.mapGroup, snapshot.mapNum, snapshot.progress) ?: 0
            val enc = live?.let { GuideRomSource.cachedEncounters(it, snapshot.mapGroup, snapshot.mapNum, set) }
            val wild = hudWild(enc, snapshot.pokedex).distinctBy { it.species }
            if (wild.isEmpty()) null else {
                {
                    CardHead("WILD HERE", tr("{0} of {1} caught", wild.count { it.caught }, wild.size), m)
                    WildIcons(wild, m)
                }
            }
        }
        OwDetail.BAG -> snapshot.items.takeIf { it.isNotEmpty() }?.let { items ->
            val pockets = items.groupBy { it.pocket }.entries.sortedBy { activePocketOrder.indexOf(it.key).let { i -> if (i < 0) 99 else i } }.take(4)
            ({
                CardHead("BAG", tr("{0} items", items.size), m)
                // Two pockets a line, so each short name shows whole.
                pockets.chunked(2).forEach { line ->
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(u * 2)) {
                        line.forEach { (pocket, list) ->
                            Row(Modifier.weight(1f).background(OptionColors.muted.copy(alpha = 0.18f)).padding(horizontal = u * 2, vertical = u * 2), verticalAlignment = Alignment.CenterVertically) {
                                GbaText(tr(pocketShort(pocket)), OptionColors.muted, OptionColors.mutedShadow, m, Modifier.weight(1f))
                                GbaText("${list.size}", OptionColors.label, OptionColors.labelShadow, m)
                            }
                        }
                        if (line.size == 1) Spacer(Modifier.weight(1f))
                    }
                }
            })
        }
        OwDetail.PC -> snapshot.pcBoxes?.boxes?.sumOf { it.count }?.let { factCard("PC BOX", "$it ${tr("STORED")}", m) }
        OwDetail.MONEY -> (snapshot.money ?: card?.money)?.let { factCard("MONEY", "$it", m) }
        OwDetail.CARD -> card?.let { factCard("TRAINER CARD", "${Integer.bitCount(it.badges)} ${tr("BADGES")}  ${it.hours}:${it.minutes.toString().padStart(2, '0')}", m) }
        OwDetail.LEADER -> {
            // The leader and the level to reach (their team's top level); SHOW TEAM opens the team itself.
            val boss = rememberNextBossTeam(snapshot)
            if (boss == null && card == null) null else {
                {
                    var open by androidx.compose.runtime.saveable.rememberSaveable { androidx.compose.runtime.mutableStateOf(false) }
                    CardHead("NEXT LEADER", null, m)
                    if (boss != null) GbaText(boss.first, OptionColors.label, OptionColors.labelShadow, m, maxLines = 2)
                    if (boss != null && boss.second > 0) Row(verticalAlignment = Alignment.CenterVertically) {
                        GbaText(tr("LEVEL CAP"), OptionColors.muted, OptionColors.mutedShadow, m, Modifier.weight(1f))
                        GbaText(tr("Lv{0}", boss.second), OptionColors.label, OptionColors.labelShadow, m)
                    }
                    if (card != null) BadgeDots(card.badges, m)
                    if (boss != null && boss.third.isNotEmpty()) {
                        if (open) boss.third.forEach { (species, level) ->
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                HudSpecies(spriteAsset("pokemon", species), hudIconSize(m))
                                Spacer(Modifier.width(u * 3))
                                GbaText(tr("Lv{0}", level), OptionColors.label, OptionColors.labelShadow, m)
                            }
                        }
                        GbaText(
                            tr(if (open) "HIDE TEAM" else "SHOW TEAM"), OptionColors.value, OptionColors.valueShadow, m,
                            Modifier.soundClickable { open = !open },
                        )
                    }
                }
            }
        }
        OwDetail.WEAK -> {
            val weak = partyWeakTo(snapshot.party)
            if (weak.isEmpty()) null else {
                {
                    CardHead("WEAK TO", null, m)
                    @OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
                    androidx.compose.foundation.layout.FlowRow(
                        horizontalArrangement = Arrangement.spacedBy(u * 3), verticalArrangement = Arrangement.spacedBy(u * 2),
                    ) {
                        weak.forEach { (type, n) ->
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                TypeBadge(type, tagPixel = m.fontPixel * 0.75f)
                                Spacer(Modifier.width(u))
                                GbaText("$n", OptionColors.muted, OptionColors.mutedShadow, m)
                            }
                        }
                    }
                }
            }
        }
        OwDetail.DEX -> snapshot.pokedex?.let { dex ->
            val total = (if (dex.national) dex.tables.nationalCount else dex.tables.regionalCount).coerceAtLeast(1)
            ({
                CardHead("CAUGHT / SEEN", "${dex.caught.size} / ${dex.seen.size}", m)
                Box(Modifier.fillMaxWidth().height(u * 4).background(OptionColors.muted.copy(alpha = 0.25f))) {
                    Box(Modifier.fillMaxWidth(dex.seen.size.toFloat() / total).height(u * 4).background(Color(0xFF4C6A8C)))
                    Box(Modifier.fillMaxWidth(dex.caught.size.toFloat() / total).height(u * 4).background(Color(0xFF5FD08A)))
                }
            })
        }
        else -> null
    }
}

/** WILD HERE's creatures as pictures, most common first: the ones you have caught faded, a red dot on the rest. */
@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun WildIcons(wild: List<HudWild>, m: GbaTextMetrics) {
    val u = m.u
    val icon = hudIconSize(m)
    androidx.compose.foundation.layout.FlowRow(horizontalArrangement = Arrangement.spacedBy(u * 2), verticalArrangement = Arrangement.spacedBy(u * 2)) {
        wild.forEach { w ->
            Box(Modifier.size(icon)) {
                if (w.seen) HudSpecies(spriteAsset("pokemon", w.species), icon, Modifier.alpha(if (w.caught) 0.45f else 1f))
                else GbaText("?", OptionColors.muted, OptionColors.mutedShadow, m, Modifier.align(Alignment.Center))
                if (!w.caught) Box(Modifier.align(Alignment.TopEnd).size(u * 3).background(Color(0xFFFF5B5B), androidx.compose.foundation.shape.CircleShape))
            }
        }
    }
}

/** Eight badge places, the ones you have lit. */
@Composable
private fun BadgeDots(badges: Int, m: GbaTextMetrics) {
    val u = m.u
    Row(horizontalArrangement = Arrangement.spacedBy(u * 2), verticalAlignment = Alignment.CenterVertically) {
        for (i in 0 until 8) {
            val on = badges shr i and 1 != 0
            Box(
                Modifier.size(u * 5).background(if (on) Color(0xFFE9B83A) else OptionColors.muted.copy(alpha = 0.3f), androidx.compose.foundation.shape.CircleShape),
            )
        }
        Spacer(Modifier.width(u * 2))
        GbaText("${Integer.bitCount(badges and 0xFF)}/8", OptionColors.muted, OptionColors.mutedShadow, m)
    }
}

/**
 * The types that hit most of the party hard (the desktop's party_weak): each type and how many members it's
 * super effective on, most first, those hitting two or more (one, with a party under three), at most six.
 */
internal fun partyWeakTo(party: List<MonView>): List<Pair<String, Int>> {
    val members = party.filter { !it.isEgg && it.types.isNotEmpty() }
    if (members.isEmpty()) return emptyList()
    val need = if (members.size >= 3) 2 else 1
    val counts = LinkedHashMap<String, Int>()
    for (mon in members) {
        val t1 = typeIdOf(mon.types[0])
        val t2 = mon.types.getOrNull(1)?.let(::typeIdOf) ?: t1
        typeMatchups(t1, t2).weaknesses.forEach { counts[it.type] = (counts[it.type] ?: 0) + 1 }
    }
    return counts.entries.filter { it.value >= need }.sortedByDescending { it.value }.take(6).map { it.key to it.value }
}

/**
 * DS LAYOUT's companion panels (TOUCH IN WING, WINGS; DsWingsView places them), as the desktop's: [index] 0 the party,
 * 1 the trainer's facts, or in a battle with BATTLE WINGS the battle's details (the place, money, badges, the dex, the time played), over the game's backdrop.
 */
@Composable
fun DsWingPanel(
    index: Int, snapshot: SnapshotView, onOpen: () -> Unit,
    /** BATTLE WINGS in a battle: this panel's share of the battle's details (null: the party, or the trainer). */
    battleDetails: List<BtDetail>? = null,
    onBattleMove: (BtDetail, OwSide) -> Unit = { _, _ -> },
) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val outer = LocalDensity.current
        val d = minOf(outer.density * com.pokedaisy.app.companion.Docked.uiScale, constraints.maxWidth / WING_MIN_DP)
        snapshot.game?.let { GameBackdrop(it) }
        CompositionLocalProvider(LocalDensity provides Density(d.coerceAtLeast(1f), outer.fontScale)) {
            if (battleDetails != null) BtWing(battleDetails, snapshot, if (index == 0) OwSide.RIGHT else OwSide.LEFT, onOpen, onBattleMove)
            else if (index == 0) WingParty(snapshot.party, onOpen) else WingFacts(snapshot, onOpen)
        }
    }
}

/** The trainer's facts, one line each, those the game shows: the place, money, badges, the dex caught, time played;
 * then the time of day the game goes by (CLOCK: the device's clock, as the DS's is) and, in HeartGold / SoulSilver once
 * the BERRY POTS are in the bag, what grows in each pot (the desktop's DS wings). */
@Composable
private fun WingFacts(snapshot: SnapshotView, onOpen: () -> Unit) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    val card = snapshot.trainerCard
    val hour = java.util.Calendar.getInstance().get(java.util.Calendar.HOUR_OF_DAY)
    val facts = listOfNotNull(
        snapshot.location.mapSecName.takeIf { it.isNotBlank() }?.let { tr("PLACE") to it },
        (snapshot.money ?: card?.money)?.let { tr("MONEY") to "$it" },
        card?.let { tr("BADGES") to "${Integer.bitCount(it.badges)}" },
        (snapshot.pokedex?.caught?.size ?: card?.dexCaught)?.let { tr("DEX") to "$it" },
        card?.let { tr("TIME") to "${it.hours}:${it.minutes.toString().padStart(2, '0')}" },
        dsDayPeriod(snapshot.game, hour)?.let { tr("CLOCK") to tr(it) },
    ) + snapshot.berryPots.orEmpty().mapIndexed { i, (name, pot) ->
        "${tr("POT")} ${i + 1}" to if (name == null) tr("EMPTY") else "$name ${pot.text}"
    }
    Column(Modifier.fillMaxSize().padding(u * 4).soundClickable(onClick = onOpen), verticalArrangement = Arrangement.spacedBy(u * 3)) {
        OptionTitleWindow(tk("TRAINER"), m)
        if (facts.isEmpty()) return@Column
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                facts.forEach { (label, value) ->
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        GbaText(label, OptionColors.muted, OptionColors.mutedShadow, m)
                        Spacer(Modifier.width(u * 4))
                        GbaText(value, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f), maxLines = 3)
                    }
                }
            }
        }
    }
}

/** The party, one row each: the icon, the name and level over the HP bar. A tap opens the companion. */
@Composable
private fun WingParty(party: List<MonView>, onOpen: () -> Unit) {
    val m = rememberGbaTextMetrics(1f)
    Box(Modifier.fillMaxSize().padding(m.u * 4)) { WingPartyCard(party, m, onOpen) }
}

/**
 * The party as the wings show it: a row a member, its icon, its whole name and level, its types, then its HP bar with
 * the numbers; the rows share the card's height, so a short party has no gap under it.
 */
@Composable
private fun WingPartyCard(party: List<MonView>, m: GbaTextMetrics, onOpen: () -> Unit) {
    val u = m.u
    OptionListWindow(m, Modifier.fillMaxWidth()) {
        Column(Modifier.fillMaxWidth().padding(u * 4).soundClickable(onClick = onOpen)) {
            Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                GbaText(tr("PARTY"), OptionColors.value, OptionColors.valueShadow, m, Modifier.weight(1f))
                GbaText("${party.size}/6", OptionColors.muted, OptionColors.mutedShadow, m)
            }
            if (party.isEmpty()) {
                GbaText(tr("NO PARTY YET"), OptionColors.muted, OptionColors.mutedShadow, m, Modifier.padding(top = u * 3))
                return@Column
            }
            Column(Modifier.fillMaxWidth().padding(top = u * 2), verticalArrangement = Arrangement.spacedBy(u * 3)) {
                party.forEach { mon -> WingPartyRow(mon, m) }
            }
        }
    }
}

@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun WingPartyRow(mon: MonView, m: GbaTextMetrics) {
    val u = m.u
    Row(Modifier.fillMaxWidth().padding(vertical = u), verticalAlignment = Alignment.CenterVertically) {
        HudMonIcon(mon, hudIconSize(m), u)
        Column(Modifier.padding(start = u * 3).weight(1f), verticalArrangement = Arrangement.spacedBy(u)) {
            // The name and the kinds have a line each, so a ten-letter name and two kinds show in full; the level
            // leads the HP line.
            GbaText(mon.name, OptionColors.label, OptionColors.labelShadow, m)
            // Two kinds that don't fit side by side (a narrow wing) go a line each, never squeezed.
            if (!mon.isEgg && mon.types.isNotEmpty()) androidx.compose.foundation.layout.FlowRow(
                horizontalArrangement = Arrangement.spacedBy(u * 2), verticalArrangement = Arrangement.spacedBy(u),
            ) {
                mon.types.take(2).forEach { TypeBadge(it, tagPixel = m.fontPixel * 0.75f) }
            }
            if (!mon.isEgg && mon.maxHp > 0) Row(verticalAlignment = Alignment.CenterVertically) {
                if (mon.level > 0) {
                    GbaText(tr("Lv{0}", mon.level), OptionColors.muted, OptionColors.mutedShadow, m)
                    Spacer(Modifier.width(u * 3))
                }
                HudHpBar(mon.hp, mon.maxHp, Modifier.weight(1f).height(u * 4))
                Spacer(Modifier.width(u * 3))
                GbaText("${mon.hp}/${mon.maxHp}", OptionColors.muted, OptionColors.mutedShadow, m)
            }
        }
    }
}

/** The MAP tab's map, at its own shape, with the place's name over it. */
@Composable
private fun WingMap(snapshot: SnapshotView, padded: Boolean = true) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    // In OVERWORLD's wings ([padded] false) the strip over the game names the place already: the map alone.
    Column(Modifier.fillMaxSize().padding(if (padded) u * 4 else 0.dp), verticalArrangement = Arrangement.spacedBy(u * 3)) {
        if (padded) OptionTitleWindow(snapshot.location.mapSecName.ifBlank { tr("MAP") }, m)
        Box(Modifier.fillMaxWidth().weight(1f)) { MapScreen(snapshot, keepShape = true) }
    }
}

/** The battle: the foe (name, level, HP, kinds, a wild one's catch chance), then your moves and what each does to it. */
@Composable
private fun WingBattle(snapshot: SnapshotView, onOpen: () -> Unit) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    val info = battleCardInfo(snapshot)
    Column(Modifier.fillMaxSize().padding(u * 4).soundClickable(onClick = onOpen), verticalArrangement = Arrangement.spacedBy(u * 3)) {
        OptionTitleWindow(tk("FOE"), m)
        if (info == null) return@Column
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    GbaText(info.foe, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f))
                    if (info.level > 0) GbaText("${info.level}", OptionColors.muted, OptionColors.mutedShadow, m)
                }
                if (info.maxHp > 0) HudHpBar(info.hp, info.maxHp, Modifier.fillMaxWidth().height(u * 5))
                if (info.kinds.isNotEmpty()) GbaText(info.kinds.joinToString(" / "), OptionColors.fieldMove, OptionColors.fieldMoveShadow, m)
                if (info.hint.isNotEmpty()) GbaText(info.hint, OptionColors.muted, OptionColors.mutedShadow, m, maxLines = 2)
            }
        }
        if (info.moves.isNotEmpty()) OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                GbaText(tr("YOUR MOVES"), OptionColors.muted, OptionColors.mutedShadow, m)
                info.moves.forEach { (name, pct) ->
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        GbaText(name, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f))
                        val word = battleCardWord(pct)
                        if (word.isNotEmpty()) {
                            Spacer(Modifier.width(u * 3))
                            val strong = pct >= 200
                            GbaText(
                                word, if (strong) OptionColors.value else OptionColors.muted,
                                if (strong) OptionColors.valueShadow else OptionColors.mutedShadow, m,
                            )
                        }
                    }
                }
            }
        }
    }
}

/** A strip's one line, in a title window across it. */
@Composable
private fun WingStrip(text: String) {
    if (text.isBlank()) return
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    Box(Modifier.fillMaxSize().padding(horizontal = u * 2, vertical = u), contentAlignment = Alignment.Center) {
        Box(
            Modifier.fillMaxWidth()
                .drawBehind { drawLayeredBox(OptionColors.titleLayers.inPx(u.toPx()), OptionColors.titleFill, radius = 2 * u.toPx()) }
                .padding(horizontal = u * 8, vertical = u * 2),
            contentAlignment = Alignment.Center,
        ) { GbaText(text, OptionColors.titleText, OptionColors.titleShadow, m) }
    }
}

/** What a strip says (the desktop's bars, in short): over the game the place or the foe, under it the trainer's facts
 * or the lead's matchup. Empty = nothing worth a line. */
fun stripText(pane: WingPane, snapshot: SnapshotView): String {
    val info = battleCardInfo(snapshot)
    return when (pane) {
        WingPane.TOP -> if (info != null) "${tr("FOE")}  ${info.foe}" + (if (info.level > 0) "  Lv${info.level}" else "")
        else snapshot.location.mapSecName
        WingPane.BOTTOM -> if (info != null) info.hint.ifEmpty {
            info.moves.maxByOrNull { it.second }?.takeIf { it.second >= 0 }?.let { (move, pct) ->
                battleCardWord(pct).takeIf { it.isNotEmpty() }?.let { "$move  $it" }
            } ?: ""
        } else {
            val card = snapshot.trainerCard
            listOfNotNull(
                (snapshot.money ?: card?.money)?.let { "${tr("MONEY")} $it" },
                card?.let { "${tr("BADGES")} ${Integer.bitCount(it.badges)}" },
                card?.let { "${tr("TIME")} ${it.hours}:${it.minutes.toString().padStart(2, '0')}" },
            ).joinToString("   ")
        }
        else -> ""
    }
}

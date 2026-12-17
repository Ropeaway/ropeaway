package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.layout.Arrangement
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
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.dp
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
) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val outer = LocalDensity.current
        val strip = pane == WingPane.TOP || pane == WingPane.BOTTOM
        val d = if (strip) minOf(outer.density, constraints.maxHeight / STRIP_MIN_DP)
        else minOf(outer.density, constraints.maxWidth / WING_MIN_DP)
        val game = snapshot.game
        if (game != null && !strip) GameBackdrop(game)
        CompositionLocalProvider(LocalDensity provides Density(d.coerceAtLeast(1f), outer.fontScale)) {
            if (details != null && (pane == WingPane.LEFT || pane == WingPane.RIGHT)) {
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
 * height, the minimap in what's left, the rest a line each. Dragging a detail toward the game (to [other], the other
 * wing) moves it there and keeps it there.
 */
@Composable
private fun OwWing(details: List<OwDetail>, snapshot: SnapshotView, other: OwSide, onOpen: () -> Unit, onMove: (OwDetail, OwSide) -> Unit) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    val toward = if (other == OwSide.RIGHT) 1f else -1f
    val facts = details.filter { it != OwDetail.PARTY && it != OwDetail.MINIMAP }.mapNotNull { d -> owFact(d, snapshot)?.let { d to it } }
    Column(Modifier.fillMaxSize()) {
        if (OwDetail.PARTY in details) {
            Box(Modifier.fillMaxWidth().weight(OwDetail.PARTY.weight.toFloat()).dragAcross(OwDetail.PARTY, toward) { onMove(OwDetail.PARTY, other) }) {
                WingParty(snapshot.party, onOpen)
            }
        }
        if (OwDetail.MINIMAP in details) {
            Box(Modifier.fillMaxWidth().weight(OwDetail.MINIMAP.weight.toFloat()).dragAcross(OwDetail.MINIMAP, toward) { onMove(OwDetail.MINIMAP, other) }) {
                WingMap(snapshot)
            }
        }
        if (facts.isNotEmpty()) {
            Column(Modifier.fillMaxWidth().padding(u * 4).soundClickable(onClick = onOpen), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                facts.forEach { (d, value) ->
                    OptionListWindow(m, Modifier.fillMaxWidth().dragAcross(d, toward) { onMove(d, other) }) {
                        Row(Modifier.padding(u * 4), verticalAlignment = Alignment.CenterVertically) {
                            GbaText(tr(d.label), OptionColors.muted, OptionColors.mutedShadow, m)
                            Spacer(Modifier.width(u * 4))
                            GbaText(value, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f), maxLines = 2)
                        }
                    }
                }
            }
        }
        if (OwDetail.PARTY !in details && OwDetail.MINIMAP !in details) Spacer(Modifier.weight(1f))
    }
}

/** A detail's line in the wing (null: nothing to say now, so it's left out): the steps left, the kinds here, the bag's
 * items, the PC's count, the money, the badges and time played. */
@Composable
private fun owFact(d: OwDetail, snapshot: SnapshotView): String? {
    val card = snapshot.trainerCard
    return when (d) {
        OwDetail.REPEL -> snapshot.repelSteps?.takeIf { it > 0 }?.let { tr("{0} steps", it) }
        OwDetail.WILD -> {
            val live = snapshot.guideTables
            val set = live?.wildSetOf(snapshot.mapGroup, snapshot.mapNum, snapshot.progress) ?: 0
            val enc = live?.let { GuideRomSource.cachedEncounters(it, snapshot.mapGroup, snapshot.mapNum, set) }
            hudWild(enc, snapshot.pokedex).map { it.species }.distinct().size.takeIf { it > 0 }?.toString()
        }
        OwDetail.BAG -> snapshot.items.size.takeIf { it > 0 }?.toString()
        OwDetail.PC -> snapshot.pcBoxes?.boxes?.sumOf { it.count }?.let { "$it ${tr("STORED")}" }
        OwDetail.MONEY -> (snapshot.money ?: card?.money)?.let { "$it" }
        OwDetail.CARD -> card?.let { "${Integer.bitCount(it.badges)} ${tr("BADGES")}  ${it.hours}:${it.minutes.toString().padStart(2, '0')}" }
        else -> null
    }
}

/**
 * DS LAYOUT's companion panels (TOUCH IN WING, WINGS; DsWingsView places them), as the desktop's: [index] 0 the party,
 * 1 the trainer's facts (the place, money, badges, the dex, the time played), over the game's backdrop.
 */
@Composable
fun DsWingPanel(index: Int, snapshot: SnapshotView, onOpen: () -> Unit) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val outer = LocalDensity.current
        val d = minOf(outer.density, constraints.maxWidth / WING_MIN_DP)
        snapshot.game?.let { GameBackdrop(it) }
        CompositionLocalProvider(LocalDensity provides Density(d.coerceAtLeast(1f), outer.fontScale)) {
            if (index == 0) WingParty(snapshot.party, onOpen) else WingFacts(snapshot, onOpen)
        }
    }
}

/** The trainer's facts, one line each, those the game shows: the place, money, badges, the dex caught, time played. */
@Composable
private fun WingFacts(snapshot: SnapshotView, onOpen: () -> Unit) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    val card = snapshot.trainerCard
    val facts = listOfNotNull(
        snapshot.location.mapSecName.takeIf { it.isNotBlank() }?.let { tr("PLACE") to it },
        (snapshot.money ?: card?.money)?.let { tr("MONEY") to "$it" },
        card?.let { tr("BADGES") to "${Integer.bitCount(it.badges)}" },
        (snapshot.pokedex?.caught?.size ?: card?.dexCaught)?.let { tr("DEX") to "$it" },
        card?.let { tr("TIME") to "${it.hours}:${it.minutes.toString().padStart(2, '0')}" },
    )
    Column(Modifier.fillMaxSize().padding(u * 4).soundClickable(onClick = onOpen), verticalArrangement = Arrangement.spacedBy(u * 3)) {
        OptionTitleWindow(tk("TRAINER"), m)
        if (facts.isEmpty()) return@Column
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                facts.forEach { (label, value) ->
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        GbaText(label, OptionColors.muted, OptionColors.mutedShadow, m)
                        Spacer(Modifier.width(u * 4))
                        GbaText(value, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f), maxLines = 2)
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
    val u = m.u
    Column(Modifier.fillMaxSize().padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 3)) {
        OptionTitleWindow(tk("PARTY"), m)
        OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
            Column(Modifier.padding(u * 4).soundClickable(onClick = onOpen), verticalArrangement = Arrangement.spacedBy(u * 3)) {
                party.forEach { mon ->
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        HudMonIcon(mon, hudIconSize(m), u)
                        Column(Modifier.padding(start = u * 3).weight(1f), verticalArrangement = Arrangement.spacedBy(u)) {
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                GbaText(mon.name, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f))
                                if (!mon.isEgg && mon.level > 0) GbaText("${mon.level}", OptionColors.muted, OptionColors.mutedShadow, m)
                            }
                            if (!mon.isEgg) HudHpBar(mon.hp, mon.maxHp, Modifier.fillMaxWidth().height(u * 5))
                        }
                    }
                }
            }
        }
    }
}

/** The MAP tab's map, at its own shape, with the place's name over it. */
@Composable
private fun WingMap(snapshot: SnapshotView) {
    val m = rememberGbaTextMetrics(1f)
    val u = m.u
    Column(Modifier.fillMaxSize().padding(u * 4), verticalArrangement = Arrangement.spacedBy(u * 3)) {
        OptionTitleWindow(snapshot.location.mapSecName.ifBlank { tr("MAP") }, m)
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

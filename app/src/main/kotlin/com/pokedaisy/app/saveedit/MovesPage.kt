package com.pokedaisy.app.saveedit

import androidx.compose.foundation.background
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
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
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.LocalOverlayStack
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionOverlay
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.companion.ui.drawLayeredBox
import com.pokedaisy.app.companion.ui.inPx
import com.pokedaisy.app.companion.ui.soundClickable
import com.pokedaisy.app.companion.ui.focusStart
import com.pokedaisy.app.companion.ui.subtitleMetrics

/** Where the MOVES page stands: the slot being changed and the tab open (NOW, LATER). */
class MovesState {
    var slot by mutableIntStateOf(0)
    var later by mutableStateOf(false)
}

/** One row of the page's list. */
private sealed class MoveRow {
    data class Title(val text: String) : MoveRow()
    data class Do(val text: String, val onClick: () -> Unit) : MoveRow()
    data class Move(val id: Int, val name: String, val how: String, val known: Boolean, val later: Boolean) : MoveRow()
}

/**
 * EDIT SAVE's MOVES, the desktop's page (linux/moves_view.c): the four moves beside what the Pokemon can learn now, by
 * how it learns it, and later, by level; over it, two by two, on a narrow screen. [onMoves] takes the slot picked and
 * its new move (0 empties it); [search] opens the search over every move the game has.
 */
@Composable
internal fun MovesPage(
    st: MovesState, e: MoveSource, species: Int, level: Int, moves: List<Int>, m: GbaTextMetrics,
    onBoosts: (() -> Unit)?, search: ((Int) -> Unit) -> Unit, say: (String) -> Unit, onMove: (Int, Int) -> Unit,
) {
    val slot = st.slot
    val list = remember(e, species, level) { e.learnList(species, level) }
    val names = e.moveNames
    val known = list?.moves.orEmpty().filter { names.getOrNull(it.move) != null }
    val (now, later) = known.partition { it.level <= level }
    val onLater = st.later && list != null
    fun pick(id: Int) {
        when {
            id in moves -> say(tr("It knows that move already"))
            else -> { onMove(slot, id); st.slot = minOf(slot, moves.count { it != 0 }) }
        }
    }
    val rows = remember(list, moves, slot, onLater) {
        buildList {
            fun move(id: Int, how: String) = MoveRow.Move(id, names[id]!!, if (id in moves) tr("KNOWS IT") else how, id in moves, onLater)
            if (!onLater) {
                if (list == null || list.missing != 0) add(MoveRow.Do(tk("SEARCH ALL MOVES")) { search { pick(it) } })
                if (moves[slot] != 0 && moves.count { it != 0 } > 1) add(MoveRow.Do(tk("EMPTY THIS SLOT")) { onMove(slot, 0) })
            }
            if (list == null) names.forEachIndexed { id, n -> if (id > 0 && n != null) add(move(id, "")) }
            else if (onLater) later.sortedBy { it.level }.forEach { add(move(it.move, tr("NEEDS LV {0}", it.level))) }
            else for ((title, kinds) in GROUPS) {
                val group = now.filter { it.how in kinds }.sortedWith(compareBy({ it.how }, { it.level }, { it.number }, { it.move }))
                if (group.isNotEmpty()) add(MoveRow.Title(tr(title)))
                group.forEach { add(move(it.move, how(it))) }
            }
        }
    }
    val note = when {
        list == null -> tr("No list for this game: what this Pokemon learns can't be read here, so these are all the moves the game has.")
        onLater && later.isEmpty() -> tr("It learns nothing more by leveling up.")
        !onLater && list.missing != 0 -> tr(
            "It may learn others too. This game's list can't tell: {0} moves.",
            MoveList.MISS.filterIndexed { i, _ -> list.missing shr i and 1 != 0 }.joinToString(", ") { tr(it) },
        )
        else -> null
    }
    BoxWithConstraints(Modifier.fillMaxSize().padding(m.u * 4)) {
        val stacked = maxWidth < 560.dp
        val gap = m.u * 4
        val lines = if (stacked) 2 else 1  // half as wide: its facts wrap
        val slotHeight = m.rowHeight * if (stacked) 2.3f else 1.7f
        val card = @Composable { i: Int, mod: Modifier ->
            val id = moves[i]
            SlotCard(if (id == 0) "-" else names.getOrNull(id) ?: "?", info(e, id) ?: tr("MOVE {0}", i + 1), i == slot, lines, m, mod.height(slotHeight)) { st.slot = i }
        }
        val boosts = @Composable { onBoosts?.let { OptionButton(tk("PP BOOSTS"), m, it, Modifier.fillMaxWidth()) } }
        val picks = @Composable { mod: Modifier ->
            Column(mod) {
                Row(Modifier.fillMaxWidth(), Arrangement.spacedBy(m.u * 3), Alignment.CenterVertically) {
                    GbaText(
                        tr("MOVE {0}", slot + 1) + ": " + if (list == null) tr("ALL MOVES") else if (onLater) tr("NOT YET") else tr("CAN LEARN NOW"),
                        OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f), maxLines = 2,
                    )
                    if (list != null) {
                        OptionButton(tr("NOW {0}", now.size), m, { st.later = false }, emphasis = !onLater, rainbow = false, sidePadding = 6)
                        OptionButton(tr("LATER {0}", later.size), m, { st.later = true }, emphasis = onLater, rainbow = false, sidePadding = 6)
                    }
                }
                note?.let { GbaText(it, OptionColors.muted, OptionColors.mutedShadow, subtitleMetrics(m), Modifier.padding(top = m.u * 2), maxLines = 4) }
                Spacer(Modifier.height(m.u * 2))
                LazyColumn(Modifier.fillMaxWidth().weight(1f)) {
                    items(rows) { row ->
                        when (row) {
                            is MoveRow.Title -> GbaText(
                                row.text, OptionColors.muted, OptionColors.mutedShadow, subtitleMetrics(m),
                                Modifier.padding(start = m.u * 4, top = m.u * 6, bottom = m.u * 2),
                            )
                            is MoveRow.Do -> PickRow(row.text, null, "", false, m, row.onClick)
                            is MoveRow.Move -> PickRow(row.name, info(e, row.id), row.how, row.known || row.later, m) {
                                if (row.known) say(tr("It knows that move already"))
                                else if (row.later) say(tr("It can't learn that move yet"))
                                else pick(row.id)
                            }
                        }
                    }
                }
            }
        }
        if (stacked) Column(verticalArrangement = Arrangement.spacedBy(gap)) {
            for (r in 0..1) Row(horizontalArrangement = Arrangement.spacedBy(gap)) {
                card(2 * r, Modifier.weight(1f)); card(2 * r + 1, Modifier.weight(1f))
            }
            boosts()
            picks(Modifier.weight(1f))
        } else Row {
            Column(Modifier.weight(0.38f).verticalScroll(rememberScrollState()), Arrangement.spacedBy(gap)) {
                for (i in 0 until 4) card(i, Modifier.fillMaxWidth())
                boosts()
            }
            Spacer(Modifier.width(gap * 2))
            picks(Modifier.weight(0.62f).fillMaxHeight())
        }
    }
}

/** The groups NOW is read by, in order: a title and its kinds. */
private val GROUPS = listOf(
    "BY LEVEL UP" to listOf(MoveList.LEVEL), "FROM A TM OR HM" to listOf(MoveList.TM, MoveList.HM),
    "FROM A MOVE TUTOR" to listOf(MoveList.TUTOR), "EGG MOVES" to listOf(MoveList.EGG), "WITH SKETCH" to listOf(MoveList.SKETCH),
)

/** How a move is learnt, as the desktop's mp_how. */
private fun how(l: MoveList.Learn): String = when (l.how) {
    MoveList.LEVEL -> if (l.level > 0) tr("LV {0}", l.level) else tr("EVOLVING")
    MoveList.TM -> if (l.number > 0) "TM%02d".format(l.number) else tr("TM / TUTOR")
    MoveList.HM -> "HM%02d".format(l.number)
    MoveList.TUTOR -> tr("TUTOR")
    MoveList.EGG -> tr("EGG")
    else -> tr("SKETCH")
}

/** "Electric, power 95, PP 15", null when the game's table isn't known. */
private fun info(e: MoveSource, move: Int): String? {
    val i = (if (move > 0) e.moveInfo(move) else null) ?: return null
    val type = tr(i.type.ifEmpty { "?" })
    val hits = if (i.power > 1) tr("power {0}", i.power) else tr("no set damage")
    return if (i.pp > 0) "$type, $hits, PP ${i.pp}" else "$type, $hits"
}

/** One of the four moves: a card, the picked one in the cursor's colour with a red frame. */
@Composable
private fun SlotCard(name: String, info: String, picked: Boolean, lines: Int, m: GbaTextMetrics, modifier: Modifier, onClick: () -> Unit) {
    val interaction = remember { MutableInteractionSource() }
    val focused by interaction.collectIsFocusedAsState()
    val popups = LocalOverlayStack.current
    val self = remember { FocusRequester() }
    val u = m.u
    Column(
        modifier
            .focusStart(picked)
            .drawBehind {
                val frame = if (picked || focused) listOf(OptionColors.value to 2, OptionColors.titleFill to 1) else OptionColors.titleLayers
                drawLayeredBox(frame.inPx(u.toPx()), if (picked) OptionColors.rowSelected else OptionColors.titleFill, radius = 3 * u.toPx(), twoTone = !picked && !focused)
            }
            .focusRequester(self)
            .soundClickable(interactionSource = interaction, indication = null, onClick = { popups?.clicked(self, inPopup = false); onClick() })
            .padding(horizontal = u * 7),
        verticalArrangement = Arrangement.Center,
    ) {
        GbaText(name, OptionColors.label, OptionColors.labelShadow, m)
        GbaText(info, OptionColors.label, OptionColors.labelShadow, subtitleMetrics(m), maxLines = lines)
    }
}

/** A move of the list (or a command, [how] ""): its facts under its name, how it's learnt at the right. [quiet]: one it
 * knows or learns later, greyed but still a stop for the D-pad, so the list scrolls and the row can say why. */
@Composable
private fun PickRow(name: String, info: String?, how: String, quiet: Boolean, m: GbaTextMetrics, onClick: () -> Unit) {
    val interaction = remember { MutableInteractionSource() }
    val focused by interaction.collectIsFocusedAsState()
    val popups = LocalOverlayStack.current
    val self = remember { FocusRequester() }
    Row(
        Modifier.fillMaxWidth().heightIn(min = m.rowHeight * if (info != null) 1.5f else 1.2f)
            .background(if (focused) OptionColors.rowSelected else Color.Transparent)
            .focusRequester(self)
            .soundClickable(interactionSource = interaction, indication = null, onClick = { popups?.clicked(self, inPopup = false); onClick() })
            .padding(horizontal = m.u * 4, vertical = m.u),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(Modifier.weight(1f)) {
            if (quiet) GbaText(name, OptionColors.muted, OptionColors.mutedShadow, m) else GbaText(name, OptionColors.label, OptionColors.labelShadow, m)
            info?.let {
                if (quiet) GbaText(it, OptionColors.muted, OptionColors.mutedShadow, subtitleMetrics(m))
                else GbaText(it, OptionColors.label, OptionColors.labelShadow, subtitleMetrics(m))
            }
        }
        if (how.isNotEmpty()) {
            Spacer(Modifier.width(m.u * 4))
            if (quiet) GbaText(how, OptionColors.muted, OptionColors.mutedShadow, m) else GbaText(how, OptionColors.value, OptionColors.valueShadow, m)
        }
    }
}

/**
 * Every move that can't be used, by name and by what's wrong with it ([problems] of [total]), then [others] (what else a
 * set asked for that the game can't do): KEEP THE REST or PICK ANOTHER; BACK leaves the Pokemon as it is.
 */
@Composable
internal fun MoveProblems(
    problems: List<MoveProblem>, total: Int, others: List<String>, species: String, level: Int, m: GbaTextMetrics,
    onDismiss: () -> Unit, onKeepRest: () -> Unit, onPick: () -> Unit,
) {
    OptionOverlay(onDismiss, Modifier.widthIn(max = 560.dp)) {
        Column {
            OptionTitleWindow(tr("{0} OF {1} MOVES CAN'T BE USED", problems.size, total), m)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column {
                    Column(
                        Modifier.weight(1f, fill = false).verticalScroll(rememberScrollState()).fillMaxWidth().padding(horizontal = m.u * 8, vertical = m.u * 4),
                    ) {
                        for (why in listOf(MoveProblem.NOT_HERE, MoveProblem.LATER, MoveProblem.NEVER, MoveProblem.NO_PP)) {
                            val group = problems.filter { it.why == why }
                            if (group.isEmpty()) continue
                            Heading(
                                when (why) {
                                    MoveProblem.NOT_HERE -> tr("NOT IN THIS GAME")
                                    MoveProblem.LATER -> tr("{0} CAN'T LEARN IT YET", species.uppercase())
                                    MoveProblem.NEVER -> tr("{0} CAN'T LEARN IT IN THIS GAME", species.uppercase())
                                    else -> tr("THIS GAME'S PP FOR IT CAN'T BE READ")
                                }, m,
                            )
                            for (p in group) {
                                GbaText(p.name, OptionColors.value, OptionColors.valueShadow, m, Modifier.padding(start = m.u * 6, top = m.u * 2))
                                if (why == MoveProblem.LATER) GbaText(
                                    tr("learns it at level {0}, now {1}", p.level, level), OptionColors.muted, OptionColors.mutedShadow,
                                    subtitleMetrics(m), Modifier.padding(start = m.u * 6),
                                )
                            }
                        }
                        if (others.isNotEmpty()) Heading(tr("ALSO LEFT OUT"), m)
                        for (o in others) GbaText(o, OptionColors.label, OptionColors.labelShadow, m, Modifier.padding(start = m.u * 6, top = m.u * 2), maxLines = 3)
                    }
                    Row(Modifier.fillMaxWidth().padding(m.u * 4), Arrangement.spacedBy(m.u * 4)) {
                        OptionButton(tk("KEEP THE REST"), m, onKeepRest, Modifier.weight(1f).height(m.rowHeight * 1.4f), focusStart = true)
                        OptionButton(tk("PICK ANOTHER"), m, onPick, Modifier.weight(1f).height(m.rowHeight * 1.4f), emphasis = true)
                    }
                }
            }
        }
    }
}

@Composable
private fun Heading(text: String, m: GbaTextMetrics) =
    GbaText(text, OptionColors.muted, OptionColors.mutedShadow, m, Modifier.padding(top = m.u * 6), maxLines = 2)

package com.pokedaisy.app.n3ds

import androidx.activity.compose.BackHandler
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.AmountPicker
import com.pokedaisy.app.companion.ui.AppBackdrop
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.OptionConfirm
import com.pokedaisy.app.companion.ui.OptionLine
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionOverlay
import com.pokedaisy.app.companion.ui.OptionRows
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.ui.OptionTextField
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.saveedit.ContestPage
import com.pokedaisy.app.saveedit.MoveProblems
import com.pokedaisy.app.saveedit.MovesPage
import com.pokedaisy.app.saveedit.MovesState
import com.pokedaisy.app.saveedit.withMove

/**
 * The 3DS games' SAVE EDITOR page ([Save3dsEditor]): money, the bag's counts, and the party's and boxes' Pokemon. Each
 * change is the editor's own (refused with its reason, which [onRefused] shows); nothing is written until SAVE CHANGES.
 */
class Save3dsState(val editor: Save3dsEditor) {
    sealed class Page {
        object Main : Page()
        object Bag : Page()
        class Pocket(val pocket: Int) : Page()
        /** [box]: [Save3dsEditor.PARTY] or a PC box. */
        class Slots(val box: Int) : Page()
        class Mon(val box: Int, val slot: Int, val draft: Save3dsEditor.Mon) : Page()
    }

    var page by mutableStateOf<Page>(Page.Main)
    /** Bumped on each change, so the pages read the editor again. */
    var version by mutableIntStateOf(0)
    var changed by mutableStateOf(false)
    var confirmSave by mutableStateOf(false)
    var confirmDiscard by mutableStateOf(false)
    /** A Pokemon's MOVES page is open, and where it stands. */
    var onMoves by mutableStateOf(false)
    /** A Pokemon's CONTEST STATS page is open. */
    var onContest by mutableStateOf(false)
    val moves = MovesState()
    var pickBox by mutableStateOf(false)
    /** An open pop-up on the current page (an amount, a pick-list), drawn by its page. */
    var popup by mutableStateOf<(@Composable () -> Unit)?>(null)

    /** [result] of a change: null = done (the page reads again). */
    fun done(result: String?, onRefused: (String) -> Unit): Boolean {
        if (result != null) { onRefused(result); return false }
        changed = true
        version++
        return true
    }

    /** BACK: the open pop-up, then up a page; on the first page the edits are asked about. False = leave. */
    fun back(): Boolean {
        when {
            popup != null -> popup = null
            onMoves -> onMoves = false
            onContest -> onContest = false
            pickBox -> pickBox = false
            confirmSave -> confirmSave = false
            confirmDiscard -> confirmDiscard = false
            else -> when (val p = page) {
                is Page.Mon -> page = Page.Slots(p.box)
                is Page.Pocket -> page = Page.Bag
                Page.Bag, is Page.Slots -> page = Page.Main
                Page.Main -> if (changed) confirmDiscard = true else return false
            }
        }
        return true
    }
}

@Composable
fun Save3dsScreen(
    s: Save3dsState, gameName: String, m: GbaTextMetrics, saving: Boolean,
    onSave: () -> Unit, onLeave: () -> Unit, onRefused: (String) -> Unit,
) {
    BackHandler { if (!s.back()) onLeave() }
    val e = s.editor
    @Suppress("UNUSED_VARIABLE") val v = s.version
    Box(Modifier.fillMaxSize()) {
        AppBackdrop()
        Column(Modifier.fillMaxSize().padding(16.dp)) {
            val title = when (val p = s.page) {
                Save3dsState.Page.Main -> tk("SAVE EDITOR")
                Save3dsState.Page.Bag -> tk("BAG")
                is Save3dsState.Page.Pocket -> e.pockets[p.pocket].name
                is Save3dsState.Page.Slots -> boxName(p.box)
                is Save3dsState.Page.Mon -> p.draft.nick.ifEmpty { e.speciesNames.getOrNull(p.draft.species) ?: "?" } + (if (s.onMoves) ": " + tk("MOVES") else if (s.onContest) ": " + tk("CONTEST STATS") else "")
            }
            OptionTitleWindow(title, m, trailing = gameName, onBack = { if (!s.back()) onLeave() })
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
                when (val p = s.page) {
                    Save3dsState.Page.Main -> MainPage(s, m, saving, onRefused)
                    Save3dsState.Page.Bag -> OptionRows(e.pockets.mapIndexed { i, pk ->
                        Triple(pk.name, pk.locked?.let { tk("LOCKED") }, { s.page = Save3dsState.Page.Pocket(i) })
                    }, m, startAt = 0)
                    is Save3dsState.Page.Pocket -> PocketPage(s, p.pocket, m, onRefused)
                    is Save3dsState.Page.Slots -> SlotsPage(s, p.box, m, onRefused)
                    is Save3dsState.Page.Mon -> MonPage(s, p, m, onRefused)
                }
            }
        }
        s.popup?.invoke()
        if (s.pickBox) OptionSelector(
            tk("BOXES"), (0 until e.boxes).toList(), -1, { boxName(it) }, m,
            onPick = { s.pickBox = false; s.page = Save3dsState.Page.Slots(it) }, onDismiss = { s.pickBox = false },
        )
        if (s.confirmSave) OptionConfirm(
            tk("SAVE CHANGES?"), tr("Write the changes to the save? The save as it is now is backed up first."), tk("SAVE"), m,
            onConfirm = { s.confirmSave = false; onSave() }, onDismiss = { s.confirmSave = false },
        )
        if (s.confirmDiscard) OptionConfirm(
            tk("LEAVE"), tr("Your changes aren't saved. Leave without saving them?"), tk("LEAVE"), m,
            onConfirm = { s.confirmDiscard = false; onLeave() }, onDismiss = { s.confirmDiscard = false },
        )
    }
}

private fun boxName(box: Int) = if (box == Save3dsEditor.PARTY) tk("PARTY") else tr("BOX {0}", (box + 1).toString())

@Composable
private fun MainPage(s: Save3dsState, m: GbaTextMetrics, saving: Boolean, onRefused: (String) -> Unit) {
    val e = s.editor
    val close = { s.popup = null }
    OptionRows(listOf(
        Triple(tk("MONEY"), e.money.toString(), {
            s.popup = { AmountPicker(tk("MONEY"), e.money, 0, e.moneyMax, m, close) { v -> if (s.done(e.setMoney(v), onRefused)) close() } }
        }),
        Triple(tk("BAG"), null, { s.page = Save3dsState.Page.Bag }),
        Triple(tk("PARTY"), null, { s.page = Save3dsState.Page.Slots(Save3dsEditor.PARTY) }),
        Triple(tk("BOXES"), e.boxes.toString(), { s.pickBox = true }),
        Triple(tk("HEAL THE PARTY"), null, { if (e.heal() > 0) s.done(null, onRefused) }),
        Triple(tk("SAVE"), null, { if (!saving && s.changed) s.confirmSave = true }),
    ), m, enabled = { it != 5 || (s.changed && !saving) })
}

@Composable
private fun PocketPage(s: Save3dsState, pocket: Int, m: GbaTextMetrics, onRefused: (String) -> Unit) {
    val e = s.editor
    val locked = e.pockets[pocket].locked
    val stacks = e.items(pocket).withIndex().filter { it.value.id != 0 }
    if (stacks.isEmpty()) { OptionRows(listOf(Triple(tk("EMPTY"), null, {})), m, enabled = { false }); return }
    val close = { s.popup = null }
    OptionRows(stacks.map { (slot, st) ->
        val name = e.itemNames.getOrNull(st.id) ?: "#${st.id}"
        Triple(name, "×${st.count}", {
            if (locked != null) onRefused(locked)
            else s.popup = {
                AmountPicker(name, st.count.toLong(), 1, e.itemMaxCount(pocket, st.id).toLong(), m, close,
                    onRemove = { if (s.done(e.setItem(pocket, slot, 0, 0), onRefused)) close() }) { v ->
                    if (s.done(e.setItem(pocket, slot, st.id, v.toInt()), onRefused)) close()
                }
            }
        })
    }, m, enabled = { locked == null })
}

@Composable
private fun SlotsPage(s: Save3dsState, box: Int, m: GbaTextMetrics, onRefused: (String) -> Unit) {
    val e = s.editor
    val count = if (box == Save3dsEditor.PARTY) Save3dsEditor.PARTY_SLOTS else e.boxSlots
    val mons = (0 until count).map { e.mon(box, it) }
    OptionRows(mons.mapIndexed { slot, mon ->
        if (mon == null) Triple("-", null, {})
        else {
            val species = e.speciesNames.getOrNull(mon.species) ?: "?"
            Triple(if (mon.egg) tk("EGG") else mon.nick.ifEmpty { species }, if (mon.egg) null else species + " " + tr("Lv{0}", mon.level.toString()), {
                s.page = Save3dsState.Page.Mon(box, slot, mon)
            })
        }
    }, m, enabled = { mons[it]?.egg == false }, startAt = mons.indexOfFirst { it?.egg == false })
}

@Composable
private fun MonPage(s: Save3dsState, p: Save3dsState.Page.Mon, m: GbaTextMetrics, onRefused: (String) -> Unit) {
    val e = s.editor
    val d = p.draft
    val close = { s.popup = null }
    fun set(next: Save3dsEditor.Mon) { s.page = Save3dsState.Page.Mon(p.box, p.slot, next); close() }
    if (s.onMoves) {
        MovesPage(s.moves, e, d.species, d.level, d.moves, m, onBoosts = null, search = { then ->
            val all = e.moveNames.withIndex().filter { it.index > 0 && it.value != null }.map { it.index to it.value!! }
            s.popup = { SearchPicker(tk("WHICH MOVE?"), all, m, close) { close(); then(it) } }
        }, say = onRefused) { slot, id -> set(d.copy(moves = withMove(d.moves, List(4) { 0 }, slot, id).first)) }
        return
    }
    val contest = e.contest(p.box, p.slot, d)
    if (s.onContest) {
        ContestPage(d.contest, contest, m) { set(d.copy(contest = it)) }
        return
    }
    val (a1, a2) = e.abilities(d.species)
    val rows = mutableListOf<Triple<String, String?, () -> Unit>>()
    rows += Triple(tk("SPECIES"), e.speciesNames.getOrNull(d.species) ?: "?", {
        s.popup = { SearchPicker(tk("SPECIES"), e.speciesNames.withIndex().filter { it.index > 0 && it.value != null }.map { it.index to it.value!! }, m, close) { set(d.copy(species = it, ability = 0)) } }
    })
    rows += Triple(tk("LEVEL"), d.level.toString(), {
        s.popup = { AmountPicker(tk("LEVEL"), d.level.toLong(), 1, 100, m, close) { v -> set(d.copy(level = v.toInt())) } }
    })
    rows += Triple(tk("NATURE"), Save3dsEditor.NATURES.getOrElse(d.nature) { "?" }, {
        s.popup = { OptionSelector(tk("NATURE"), (0..24).toList(), d.nature, { Save3dsEditor.NATURES[it] }, m, onPick = { set(d.copy(nature = it)) }, onDismiss = close) }
    })
    rows += Triple(tk("ABILITY"), (if (d.ability == 1) a2 else a1) ?: "?", {
        val options = listOfNotNull(a1?.let { 0 to it }, a2?.let { 1 to it })
        s.popup = { OptionSelector(tk("ABILITY"), options, options.firstOrNull { it.first == d.ability } ?: options.first(), { it.second }, m, onPick = { set(d.copy(ability = it.first)) }, onDismiss = close) }
    })
    rows += Triple(tk("HELD ITEM"), if (d.held == 0) tk("NONE") else e.itemNames.getOrNull(d.held) ?: "#${d.held}", {
        // A Pokemon can hold what the bag holds (or keep what it has).
        val inBag = e.pockets.indices.flatMap { e.items(it) }.map { it.id }.filter { it != 0 }
        val ids = (listOf(d.held) + inBag).filter { it != 0 }.distinct()
        s.popup = { SearchPicker(tk("HELD ITEM"), listOf(0 to tk("NONE")) + ids.map { it to (e.itemNames.getOrNull(it) ?: "#$it") }, m, close) { set(d.copy(held = it)) } }
    })
    val known = d.moves.filter { it != 0 }.joinToString(", ") { e.moveNames.getOrNull(it) ?: "?" }
    rows += Triple(tk("MOVES"), known.ifEmpty { "-" }, { s.moves.slot = 0; s.moves.later = false; s.onMoves = true })
    rows += Triple(tk("CONTEST STATS"), contest.summary(d.contest), { s.onContest = true })
    for (i in 0 until 6) rows += Triple(tk("IV") + " " + Save3dsEditor.STATS[i], d.ivs[i].toString(), {
        s.popup = { AmountPicker(tk("IV") + " " + Save3dsEditor.STATS[i], d.ivs[i].toLong(), 0, 31, m, close) { v -> set(d.copy(ivs = d.ivs.toMutableList().also { it[i] = v.toInt() })) } }
    })
    for (i in 0 until 6) rows += Triple(tk("EV") + " " + Save3dsEditor.STATS[i], d.evs[i].toString(), {
        val room = Save3dsEditor.EV_TOTAL - d.evs.sum() + d.evs[i]
        s.popup = { AmountPicker(tk("EV") + " " + Save3dsEditor.STATS[i], d.evs[i].toLong(), 0, minOf(Save3dsEditor.EV_MAX, room).toLong(), m, close) { v -> set(d.copy(evs = d.evs.toMutableList().also { it[i] = v.toInt() })) } }
    })
    rows += Triple(tk("SHINY"), if (d.shiny) tk("YES") else tk("NO"), { set(d.copy(shiny = !d.shiny)) })
    rows += Triple(tk("KEEP"), null, {
        val bad = e.moveProblems(p.box, p.slot, d)
        if (bad.isNotEmpty()) s.popup = {
            MoveProblems(
                bad, d.moves.count { it != 0 }, emptyList(), e.speciesNames.getOrNull(d.species) ?: "?", d.level, m,
                onDismiss = close, onKeepRest = { set(e.keepRest(p.box, p.slot, d)) },
                onPick = { close(); s.moves.slot = bad.first().slot; s.moves.later = false; s.onMoves = true },
            )
        }
        else if (s.done(e.setMon(p.box, p.slot, d), onRefused)) s.page = Save3dsState.Page.Slots(p.box)
    })
    OptionRows(rows, m, startAt = 0)
}

/** A long pick-list (species, moves, items) with a search box over it. */
@Composable
private fun SearchPicker(title: String, options: List<Pair<Int, String>>, m: GbaTextMetrics, onDismiss: () -> Unit, onPick: (Int) -> Unit) {
    var query by remember { mutableStateOf("") }
    val shown = remember(query, options) { options.filter { query.isBlank() || it.second.contains(query.trim(), ignoreCase = true) } }
    OptionOverlay(onDismiss, Modifier.widthIn(max = 480.dp)) {
        Column {
            OptionTitleWindow(title, m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(m.u * 4)) {
                    OptionTextField(query, { query = it }, m, placeholder = tk("SEARCH"))
                    Spacer(Modifier.height(m.u * 4))
                    LazyColumn(Modifier.heightIn(max = 360.dp)) {
                        items(shown, key = { it.first }) { (id, name) ->
                            OptionLine(name, null, false, m, Modifier.fillMaxWidth(), onClick = { onPick(id) })
                        }
                    }
                }
            }
        }
    }
}

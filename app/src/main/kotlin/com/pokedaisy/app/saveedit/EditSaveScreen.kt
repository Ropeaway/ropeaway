package com.pokedaisy.app.saveedit

import android.os.Handler
import android.os.Looper
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.layout.Layout
import androidx.compose.ui.unit.Constraints
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.NewFeatures
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.AmountPicker
import com.pokedaisy.app.companion.ui.AppBackdrop
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionConfirm
import com.pokedaisy.app.companion.ui.OptionLine
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionOverlay
import com.pokedaisy.app.companion.ui.OptionRows
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.ui.OptionTextField
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.saveedit.SaveEditor.Companion.PARTY
import java.io.File
import kotlin.math.roundToInt

/**
 * A GBA or DS game's SAVE EDITOR, the desktop's EDIT SAVE (linux/main.c's save_editor_at and editor_*) row for row,
 * over the desktop's own engine ([SaveEditor]): MONEY, COINS, TRAINER, the BAG (ADD ANY ITEM), the PARTY and PC BOXES
 * (a Pokemon's every field by section, PRESETS, PASTE SET, QUICK SET, LEGALITY, MOVE IT, COPY IT, MAKE THE OTHER
 * STARTERS; MAKE AN EGG in an empty slot), PRESETS (GET SETS, IMPORT SETS), HEAL THE PARTY, UNDO ALL and SAVE CHANGES
 * (its CHANGES list first, each one able to go back). Each row is a touch target and a D-pad stop; a choice opens a
 * sheet over the page; B / BACK closes the sheet, then goes up a page. Nothing is written until SAVE THESE CHANGES.
 */
class EditSaveState(editor: SaveEditor, val presetsDir: File, val host: Host) {
    /** What the screen needs from the activity: the save read again (CHANGES; blocking) and the clipboard. */
    interface Host {
        fun reopen(): SaveEditor?
        fun clipboard(): String?
        fun copy(text: String)
    }

    var editor by mutableStateOf(editor)

    sealed class Page {
        object Main : Page()
        object Trainer : Page()
        object Presets : Page()
        object Bag : Page()
        class Pocket(val pocket: Int) : Page()
        object Boxes : Page()
        class Slots(val box: Int) : Page()
        /** A Pokemon: its sections ([section] -1) or one of them. */
        class Mon(val box: Int, val slot: Int, val section: Int) : Page()
        class Egg(val box: Int, val slot: Int) : Page()
        class Changes(val orig: SaveEditor) : Page()
    }

    val pages = mutableStateListOf<Page>(Page.Main)
    val page: Page get() = pages.last()
    /** Bumped on each change, so the pages read the editor again. */
    var version by mutableIntStateOf(0)
    var changed by mutableStateOf(false)
    /** The sheet over the page (a choice, an amount, a message). */
    var popup by mutableStateOf<(@Composable () -> Unit)?>(null)
    /** A long job running (GET SETS, the save read again for CHANGES): its words over the page. */
    var busy by mutableStateOf<String?>(null)

    /** The Pokemon being changed, as the save had it ([was]) and as it is now ([draft]). */
    var draft by mutableStateOf<SaveEditor.Mon?>(null)
    var was: SaveEditor.Mon? = null
    /** QUICK EVS' role picked last (tagged in NATURE), and a branching line's last form picked, for [formOf]. */
    var role = -1
    var form = 0
    var formOf = 0
    /** ADD AN ITEM's items added last, newest first. */
    val recent = mutableStateListOf<Int>()
    /** MAKE AN EGG's egg being made. */
    var egg by mutableStateOf(SaveEditor.Egg(0, 0, List(6) { 31 }, List(4) { 0 }, false))
    /** The MOVES page's slot and tab. */
    val moves = MovesState()
    /** COPY WHAT? remembers its parts for the next set. */
    var parts = Presets.PART_ALL

    private val main = Handler(Looper.getMainLooper())
    /** [work] off the UI thread with [words] over the page, then [then] with its result on it. */
    fun <T> run(words: String, work: () -> T, then: (T) -> Unit) {
        busy = words
        Thread {
            val r = runCatching(work)
            main.post { busy = null; r.onSuccess(then).onFailure { say(tk("SAVE EDITOR"), it.message ?: it.toString()) } }
        }.start()
    }

    fun open(p: Page) { popup = null; pages += p }
    fun up() { if (pages.size > 1) { (pages.last() as? Page.Changes)?.orig?.close(); pages.removeAt(pages.lastIndex) } }
    fun close() { popup = null }

    /** A change done: the pages read again. [result] non-null: refused, with why. */
    fun done(result: String?, title: String = tk("CAN'T CHANGE IT")): Boolean {
        if (result != null) { say(title, result); return false }
        changed = true
        version++
        return true
    }

    fun say(title: String, text: String, then: () -> Unit = {}) {
        popup = { OptionConfirm(title, text, tk("OK"), m(), onConfirm = { close(); then() }, onDismiss = { close(); then() }, cancelLabel = null) }
    }

    /** The metrics the page was drawn with, for sheets opened from code. */
    internal var metrics: GbaTextMetrics? = null
    private fun m() = metrics!!

    /** BACK: the sheet, then up a page; on the first page the edits are asked about. False = leave. */
    fun back(onLeave: () -> Unit) {
        when {
            busy != null -> Unit
            popup != null -> close()
            page is Page.Mon && (page as Page.Mon).section >= 0 -> {
                val p = page as Page.Mon
                pages[pages.lastIndex] = Page.Mon(p.box, p.slot, -1)
            }
            pages.size > 1 -> up()
            changed -> popup = {
                OptionSelector(
                    tk("THE CHANGES AREN'T SAVED"), listOf(0, 1), -1, { if (it == 0) tk("KEEP EDITING") else tk("LEAVE WITHOUT SAVING") }, m(),
                    onPick = { close(); if (it == 1) onLeave() }, onDismiss = ::close,
                )
            }
            else -> onLeave()
        }
    }
}

private fun place(box: Int, slot: Int) =
    if (box == PARTY) tr("PARTY {0}", slot + 1) else tr("BOX {0} SLOT {1}", box + 1, slot + 1)

/** One of a page's rows: [value] after the label (null: a command), [new] the NEW tag. */
private class Opt(val label: String, val value: String? = null, val new: Boolean = false, val enabled: Boolean = true, val onClick: () -> Unit)

@Composable
private fun Rows(rows: List<Opt>, m: GbaTextMetrics, labelWeight: Float = 0.58f) {
    OptionRows(
        rows.map { Triple(it.label, it.value, it.onClick) }, m, labelWeight = labelWeight,
        enabled = { rows[it].enabled }, labelBadge = { if (rows[it].new) NewFeatures.NEW_TAG else null },
        startAt = rows.indexOfFirst { it.enabled },
    )
}

@Composable
fun EditSaveScreen(
    s: EditSaveState, gameName: String, m: GbaTextMetrics, saving: Boolean,
    onSave: () -> Unit, onUndoAll: () -> Unit, onLeave: () -> Unit, onImportSets: () -> Unit, onTrade: (() -> Unit)?,
) {
    s.metrics = m
    BackHandler { s.back(onLeave) }
    s.version.let { }
    val e = s.editor
    Box(Modifier.fillMaxSize()) {
        AppBackdrop()
        Column(Modifier.fillMaxSize().padding(16.dp)) {
            OptionTitleWindow(title(s), m, trailing = if (s.page == EditSaveState.Page.Main) gameName else null, onBack = { s.back(onLeave) })
            Spacer(Modifier.height(m.u * 4))
            hint(s)?.let {
                GbaText(it, OptionColors.muted, OptionColors.mutedShadow, m, maxLines = 3, modifier = Modifier.padding(horizontal = m.u * 4))
                Spacer(Modifier.height(m.u * 2))
            }
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
                when (val p = s.page) {
                    EditSaveState.Page.Main -> MainPage(s, saving, onUndoAll, onTrade, m)
                    EditSaveState.Page.Trainer -> TrainerPage(s, m)
                    EditSaveState.Page.Presets -> PresetsPage(s, onImportSets, m)
                    EditSaveState.Page.Bag -> BagPage(s, m)
                    is EditSaveState.Page.Pocket -> PocketPage(s, p.pocket, m)
                    EditSaveState.Page.Boxes -> Rows((0 until e.boxes).map { b -> Opt(tr("BOX {0}", b + 1)) { s.open(EditSaveState.Page.Slots(b)) } }, m)
                    is EditSaveState.Page.Slots -> SlotsPage(s, p.box, m)
                    is EditSaveState.Page.Mon -> MonPage(s, p, m)
                    is EditSaveState.Page.Egg -> EggPage(s, p, m)
                    is EditSaveState.Page.Changes -> ChangesPage(s, p.orig, onSave, m)
                }
            }
        }
        s.popup?.invoke()
        s.busy?.let { words ->
            OptionOverlay({}, Modifier.widthIn(max = 480.dp)) {
                OptionListWindow(m, Modifier.fillMaxWidth()) {
                    GbaText(words, OptionColors.label, OptionColors.labelShadow, m, maxLines = Int.MAX_VALUE, modifier = Modifier.padding(m.u * 6))
                }
            }
        }
    }
}

private fun title(s: EditSaveState): String {
    val e = s.editor
    return when (val p = s.page) {
        EditSaveState.Page.Main -> tk("EDIT SAVE")
        EditSaveState.Page.Trainer -> tk("TRAINER")
        EditSaveState.Page.Presets -> tk("PRESETS")
        EditSaveState.Page.Bag -> tk("BAG")
        is EditSaveState.Page.Pocket -> e.pockets[p.pocket].name
        EditSaveState.Page.Boxes -> tk("PC BOXES")
        is EditSaveState.Page.Slots -> if (p.box == PARTY) tk("PARTY") else tr("BOX {0}", p.box + 1)
        is EditSaveState.Page.Mon -> {
            val nick = s.draft?.nick.orEmpty()
            if (p.section < 0) nick else "$nick: " + tr(sectionName(p.section, s.draft?.origin == true))
        }
        is EditSaveState.Page.Egg -> tk("MAKE AN EGG")
        is EditSaveState.Page.Changes -> tk("CHANGES")
    }
}

private fun hint(s: EditSaveState): String? = when (val p = s.page) {
    EditSaveState.Page.Main -> if (s.changed) tr("Changed: SAVE CHANGES writes it (the old save is kept as a backup).") else null
    EditSaveState.Page.Trainer -> if (s.editor.badges < 0) tr("This game's badges and Pokedex aren't known, so only the play time changes.") else tr("Nothing is written until SAVE CHANGES.")
    EditSaveState.Page.Presets -> tr("A Pokemon's PRESETS row fills a set in; PASTE SET there takes a copied one. GET SETS downloads Smogon's sets again.")
    is EditSaveState.Page.Mon -> if (p.section < 0) tr("B leaves this Pokemon as it was.") else tr("B goes back. Nothing is kept until KEEP THESE CHANGES.")
    is EditSaveState.Page.Egg -> tr("A level 5 egg, yours, as the day care gives it. B leaves without one.")
    is EditSaveState.Page.Changes -> null
    else -> null
}

// ---- the first page ------------------------------------------------------------------------------------------------

@Composable
private fun MainPage(s: EditSaveState, saving: Boolean, onUndoAll: () -> Unit, onTrade: (() -> Unit)?, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val rows = mutableListOf<Opt>()
    rows += Opt(tk("MONEY"), e.money.toString()) {
        s.popup = { AmountPicker(tk("MONEY"), e.money, 0, e.moneyMax, m, s::close) { v -> if (s.done(e.setMoney(v), tk("MONEY"))) s.close() } }
    }
    if (e.coins >= 0) rows += Opt(tk("COINS"), e.coins.toString()) {
        s.popup = { AmountPicker(tk("COINS"), e.coins, 0, 9999, m, s::close) { v -> if (s.done(e.setCoins(v), tk("COINS"))) s.close() } }
    }
    if (e.playTime != null) rows += Opt(tk("TRAINER"), tk("PLAY TIME, BADGES, POKEDEX")) { s.open(EditSaveState.Page.Trainer) }
    rows += Opt(tk("BAG")) { s.open(EditSaveState.Page.Bag) }
    rows += Opt(tk("PARTY")) { s.open(EditSaveState.Page.Slots(PARTY)) }
    rows += Opt(tk("PC BOXES")) { s.open(EditSaveState.Page.Boxes) }
    rows += Opt(tk("PRESETS")) { s.open(EditSaveState.Page.Presets) }
    rows += Opt(tk("HEAL THE PARTY")) {
        val healed = e.heal()
        if (healed > 0) { s.done(null); s.say(tk("HEAL THE PARTY"), tr("Healed: SAVE CHANGES writes it")) }
        else s.say(tk("HEAL THE PARTY"), tr("The party is already healthy"))
    }
    if (onTrade != null) rows += Opt(tk("TRADE"), tk("WITH ANOTHER GAME'S SAVE"), enabled = !s.changed) { onTrade() }
    if (s.changed) rows += Opt(tk("UNDO ALL"), tk("DROP THE CHANGES NOT SAVED")) {
        s.popup = {
            OptionSelector(
                tk("DROP EVERY CHANGE NOT SAVED?"), listOf(0, 1), -1, { if (it == 0) tk("KEEP THEM") else tk("UNDO ALL") }, m,
                onPick = { s.close(); if (it == 1) onUndoAll() }, onDismiss = s::close,
            )
        }
    }
    rows += Opt(tk("SAVE CHANGES"), enabled = !saving) {
        if (!s.changed) s.say(tk("SAVE CHANGES"), tr("Nothing to save"))
        else s.run(tr("Reading the save…"), { s.host.reopen() }) { orig ->
            if (orig == null) s.say(tk("NOT SAVED"), tr("The save couldn't be read again to compare."))
            else s.open(EditSaveState.Page.Changes(orig))
        }
    }
    Rows(rows, m)
}

// ---- TRAINER -------------------------------------------------------------------------------------------------------

@Composable
private fun TrainerPage(s: EditSaveState, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val (h, mi, _) = e.playTime ?: Triple(0, 0, 0)
    val badges = e.badges
    val caught = e.dexCount(true)
    val rows = mutableListOf<Opt>()
    rows += Opt(tk("PLAY TIME"), "%d:%02d".format(h, mi)) {
        s.popup = {
            AmountPicker(tk("HOURS"), h.toLong(), 0, 999, m, s::close) { hours ->
                s.popup = {
                    AmountPicker(tk("MINUTES"), mi.toLong(), 0, 59, m, s::close) { mins ->
                        s.close()
                        if (e.setPlayTime(hours.toInt(), mins.toInt(), 0)) s.done(null)
                    }
                }
            }
        }
    }
    if (badges >= 0) rows += Opt(tk("BADGES"), tr("{0} OF 8", (0 until 8).count { badges shr it and 1 != 0 })) { badgePicker(s, 0, m) }
    if (caught >= 0) rows += Opt(tk("POKEDEX"), tr("{0} SEEN, {1} CAUGHT", e.dexCount(false), caught)) {
        val national = e.dexNational
        s.popup = {
            OptionSelector(
                tk("POKEDEX"), if (national) listOf(0, 1) else listOf(0), -1,
                { if (it == 0) tk("FILL THE REGIONAL POKEDEX") else tk("FILL THE NATIONAL POKEDEX") }, m,
                note = if (national) tk("Each one is marked seen and caught.") else tk("The national Pokedex isn't on in this game yet: only the regional one fills."),
                onPick = {
                    val added = e.dexFill(it == 1)
                    if (added > 0) s.done(null)
                    s.say(tk("POKEDEX"), if (added > 0) tr("{0} more caught: SAVE CHANGES writes it", added) else tr("That Pokedex is full already"))
                },
                onDismiss = s::close,
            )
        }
    }
    Rows(rows, m)
}

private fun badgePicker(s: EditSaveState, at: Int, m: GbaTextMetrics) {
    val e = s.editor
    val now = e.badges
    s.popup = {
        OptionSelector(
            tk("BADGES"), (0 until 10).toList(), at,
            { if (it < 8) tr("BADGE {0}", it + 1) else if (it == 8) tk("ALL EIGHT") else tk("NONE") }, m,
            detail = { if (it < 8) (if (now shr it and 1 != 0) tk("GOT IT") else tk("NOT YET")) else null },
            note = tk("A switches a badge. A badge also lets its field moves work outside battle."),
            onPick = {
                if (e.setBadges(if (it == 8) 0xFF else if (it == 9) 0 else now xor (1 shl it))) s.done(null)
                badgePicker(s, it, m)
            },
            onDismiss = s::close,
        )
    }
}

// ---- PRESETS (the first page's) --------------------------------------------------------------------------------------

@Composable
private fun PresetsPage(s: EditSaveState, onImportSets: () -> Unit, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val gen = s.editor.generation
    val sets = Presets.loadedNow
    val here = sets?.count { it.gen == gen } ?: 0
    Rows(listOf(
        Opt(tk("GET SETS"), tk("SMOGON, GENERATIONS 1 TO 9")) { getSets(s) {} },
        Opt(tk("IMPORT SETS"), tk(".TXT .CSV .JSON .ZIP .RAR")) { onImportSets() },
        Opt(tk("SETS"), if (sets == null) "…" else tr("{0}, {1} FOR GEN {2}", sets.size, here, gen), enabled = false) {},
    ), m)
}

/** GET SETS: Smogon's sets downloaded, then [then]. */
private fun getSets(s: EditSaveState, then: () -> Unit) {
    s.run(tr("Getting Smogon's sets, as the pkmn project publishes them."), { Presets.fetch(s.presetsDir) }) { msg ->
        s.version++
        if (msg.isNotEmpty()) s.say(tk("GET SETS"), msg, then) else then()
    }
}

// ---- BAG -----------------------------------------------------------------------------------------------------------

@Composable
private fun BagPage(s: EditSaveState, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val rows = e.pockets.mapIndexed { i, pk -> Opt(pk.name, pk.locked?.let { tk("LOCKED") }) { s.open(EditSaveState.Page.Pocket(i)) } }.toMutableList()
    // ADD ANY ITEM: the game's whole list, each item put in its own pocket (not where the pockets aren't known).
    val sorts = remember(e) { (1 until e.itemNames.size).any { e.itemPocket(it) >= 0 } }
    if (sorts) rows += Opt(tk("ADD ANY ITEM"), tk("INTO ITS OWN POCKET")) {
        pickItem(s, -1, m) { id -> val into = e.itemPocket(id); if (into >= 0) addItem(s, into, id, m) }
    }
    Rows(rows, m)
}

@Composable
private fun PocketPage(s: EditSaveState, p: Int, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val pocket = e.pockets[p]
    val locked = pocket.locked
    val stacks = e.items(p).withIndex().filter { it.value.id != 0 }
    val title = pocket.name.uppercase()
    val tms = "TM" in title
    val berries = "BERR" in title
    if (locked != null) {
        GbaText(locked, OptionColors.label, OptionColors.labelShadow, m, maxLines = Int.MAX_VALUE, modifier = Modifier.padding(m.u * 4))
        if (stacks.isEmpty()) return
    }
    val rows = stacks.map { (slot, st) ->
        val name = e.itemNames.getOrNull(st.id) ?: "?"
        Opt(name, "×${st.count}", enabled = locked == null) {
            s.popup = {
                OptionSelector(
                    "$name ×${st.count}", listOf(0, 1), -1, { if (it == 0) tk("CHANGE HOW MANY") else tk("TAKE IT OUT") }, m,
                    onPick = {
                        if (it == 1) { if (s.done(e.setItem(p, slot, 0, 0), tk("CAN'T TAKE IT OUT"))) s.close() }
                        else s.popup = {
                            AmountPicker(tk("HOW MANY?"), st.count.toLong(), 1, e.itemMaxCount(p, st.id).toLong(), m, s::close) { v ->
                                if (s.done(e.setItem(p, slot, st.id, v.toInt()))) s.close()
                            }
                        }
                    },
                    onDismiss = s::close,
                )
            }
        }
    }.toMutableList()
    if (locked == null) {
        rows += Opt(tk("ADD AN ITEM"), tr("{0} of {1} slots used", stacks.size, pocket.slots)) { pickItem(s, p, m) { addItem(s, p, it, m) } }
        if (stacks.isNotEmpty()) rows += Opt(tk("MAX ALL"), tk("EVERY STACK AT ITS MOST")) {
            var changed = 0
            for ((slot, st) in stacks) {
                val full = e.itemMaxCount(p, st.id)
                if (st.count < full && e.setItem(p, slot, st.id, full) == null) changed++
            }
            if (changed > 0) s.done(null)
            s.say(tk("MAX ALL"), if (changed > 0) tr("Every stack at its most: SAVE CHANGES writes it") else tr("Every stack is full already"))
        }
        if (tms || berries) rows += Opt(if (tms) tk("ADD ALL TMS") else tk("ADD ALL BERRIES"), if (tms) tk("ONE EACH") else tk("A FULL STACK EACH")) {
            addAll(s, p, if (tms) 1 else 0)
        }
    }
    Rows(rows, m)
}

/** An item for pocket [p] (-1: any that goes in a pocket the editor changes): the ones added last first, then the
 *  game's own list for it, by name. */
private fun pickItem(s: EditSaveState, p: Int, m: GbaTextMetrics, onPick: (Int) -> Unit) {
    val e = s.editor
    val names = e.itemNames
    val ids = (1 until names.size).filter { id ->
        val ip = e.itemPocket(id)
        names[id] != null && when {
            ip == SaveEditor.ANY_POCKET -> p < 0
            ip < 0 -> false
            p >= 0 -> ip == p
            else -> e.pockets.getOrNull(ip)?.locked == null
        }
    }
    if (ids.isEmpty()) { s.say(tk("ADD WHICH ITEM?"), tr("This game has no items for that pocket.")); return }
    val recent = s.recent.filter { it in ids }
    val options = recent.map { it to names[it]!! } + ids.filter { it !in recent }.map { it to names[it]!! }
    s.popup = { SearchPicker(tk("ADD WHICH ITEM?"), options, m, s::close, detail = { if (it in recent) tk("ADDED LAST") else null }) { s.close(); onPick(it) } }
}

/** [id] into pocket [p]: onto its stack when the bag has one (up to a full stack), else into the first empty slot. */
private fun addItem(s: EditSaveState, p: Int, id: Int, m: GbaTextMetrics) {
    val e = s.editor
    val name = e.itemNames.getOrNull(id) ?: "?"
    val items = e.items(p)
    val have = items.indexOfFirst { it.id == id }
    val empty = items.indexOfFirst { it.id == 0 }
    val max = e.itemMaxCount(p, id)
    fun put(count: Int) {
        val slot = if (have >= 0) have else empty
        if (s.done(e.setItem(p, slot, id, count), tk("CAN'T ADD IT"))) {
            s.recent.remove(id); s.recent.add(0, id); while (s.recent.size > 8) s.recent.removeAt(s.recent.lastIndex)
            s.say(name, tr("{0} ×{1} in {2}: SAVE CHANGES writes it", name, count, e.pockets[p].name))
        }
    }
    when {
        have >= 0 && items[have].count >= max -> s.say(name, tr("That stack is full already."))
        have >= 0 -> s.popup = { AmountPicker(tk("ADD HOW MANY?"), 1, 1, (max - items[have].count).toLong(), m, s::close) { v -> s.close(); put(items[have].count + v.toInt()) } }
        empty < 0 -> s.say(tk("CAN'T ADD IT"), tr("That pocket is full: take something out first."))
        else -> s.popup = { AmountPicker(tk("HOW MANY?"), 1, 1, max.toLong(), m, s::close) { v -> s.close(); put(v.toInt()) } }
    }
}

/** ADD ALL: every item of pocket [p] the bag lacks, [count] each (0: a full stack), into its empty slots. */
private fun addAll(s: EditSaveState, p: Int, count: Int) {
    val e = s.editor
    val have = e.items(p).map { it.id }.toSet()
    var added = 0
    var left = 0
    for (id in 1 until e.itemNames.size) {
        if (id in have || e.itemPocket(id) != p) continue
        val slot = e.items(p).indexOfFirst { it.id == 0 }
        if (slot < 0) { left++; continue }
        val full = e.itemMaxCount(p, id)
        if (e.setItem(p, slot, id, if (count in 1 until full) count else full) == null) added++
    }
    if (added > 0) s.done(null)
    s.say(tk("ADD ALL"), when {
        left > 0 -> tr("{0} added; {1} more didn't fit: the pocket is full.", added, left)
        added > 0 -> tr("{0} added: SAVE CHANGES writes them.", added)
        else -> tr("The bag has all of them already.")
    })
}

// ---- PARTY and PC BOXES --------------------------------------------------------------------------------------------

/** A slot's row: its name, level and species, and LEGAL / CHECK / NOT LEGAL; null for an empty slot. */
private fun slotRow(e: SaveEditor, box: Int, slot: Int): Pair<String, String?>? {
    val mon = e.mon(box, slot) ?: return if (e.moveReady && e.slot(box, slot) < 0) "${slot + 1}  " + tk("BAD EGG") to null else null
    if (mon.egg) return "${slot + 1}  " + tk("EGG") to null
    val sp = e.speciesNames.getOrNull(mon.species)
    val issues = e.legality(box, slot, mon)
    val legal = when {
        issues.isEmpty() -> tk("LEGAL")
        issues.none { it.hard } -> tk("CHECK")
        else -> tk("NOT LEGAL")
    }
    val other = if (sp != null && sp != mon.nick) "  $sp" else ""
    return "${slot + 1}  ${mon.nick}  " + tr("Lv{0}", mon.level) + other to legal
}

@Composable
private fun SlotsPage(s: EditSaveState, box: Int, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val slots = if (box == PARTY) SaveEditor.PARTY_SLOTS else e.boxSlots
    val make = e.moveReady
    val party = if (box == PARTY) e.partyCount else -1
    val rows = mutableListOf<Opt>()
    for (slot in 0 until slots) {
        val row = slotRow(e, box, slot)
        if (row == null) {
            if (!make || (box == PARTY && slot != party)) continue
            rows += Opt("${slot + 1}  " + tk("(EMPTY)"), if (e.tablesReady) tk("MAKE AN EGG OR COPY ONE") else tk("COPY ONE HERE"), new = NewFeatures.isNew(NewFeatures.SAVE_EDITOR_FULL)) {
                emptySlot(s, box, slot, m)
            }
            continue
        }
        rows += Opt(row.first, row.second) {
            val mon = e.mon(box, slot)
            when {
                mon == null -> s.say(row.first, tr("A Bad Egg can't be changed or moved."))
                !mon.egg -> openMon(s, box, slot)
                !make -> s.say(tk("EGG"), tr("Eggs aren't changed: hatch it first."))
                else -> s.popup = {
                    OptionSelector(
                        tk("EGG"), listOf(0), -1, { tk("MOVE IT") }, m, detail = { tk("TO ANOTHER SLOT OR BOX") },
                        note = tk("Eggs aren't changed: hatch it first. You can move it."),
                        onPick = { s.close(); moveIt(s, box, slot, m) }, onDismiss = s::close,
                    )
                }
            }
        }
    }
    if (rows.isEmpty()) {
        GbaText(tr("No Pokemon here."), OptionColors.label, OptionColors.labelShadow, m, modifier = Modifier.padding(m.u * 4))
        return
    }
    Rows(rows, m, labelWeight = 0.72f)
}

private fun openMon(s: EditSaveState, box: Int, slot: Int) {
    val mon = s.editor.mon(box, slot) ?: return
    s.draft = mon
    s.was = mon
    s.role = -1
    s.form = 0
    s.open(EditSaveState.Page.Mon(box, slot, -1))
}

/** Where something new goes: the party (it goes last) or a box's empty slot. */
private fun pickEmpty(s: EditSaveState, title: String, m: GbaTextMetrics, then: (Int, Int) -> Unit) {
    val e = s.editor
    val count = e.partyCount
    s.popup = {
        OptionSelector(
            title, (-1 until e.boxes).toList(), -2, { if (it == PARTY) tk("PARTY") else tr("BOX {0}", it + 1) }, m,
            detail = { b -> if (b == PARTY) "$count/6" else "${(0 until e.boxSlots).count { e.slot(b, it) != 0 }}/${e.boxSlots}" },
            note = tk("It goes in an empty slot: last in the party, or one you pick in a box."),
            onPick = { b ->
                if (b == PARTY) {
                    if (count >= 6) s.say(title, tr("The party is full.")) else { s.close(); then(PARTY, count) }
                } else {
                    val free = (0 until e.boxSlots).filter { e.slot(b, it) == 0 }
                    if (free.isEmpty()) s.say(title, tr("This box is full."))
                    else s.popup = {
                        OptionSelector(
                            tr("BOX {0}", b + 1), free, -1, { "${it + 1}  " + tr("(EMPTY)") }, m,
                            onPick = { slot -> s.close(); then(b, slot) }, onDismiss = s::close,
                        )
                    }
                }
            },
            onDismiss = s::close,
        )
    }
}

/** A Pokemon (not an egg) to copy: where it is, then which. */
private fun pickSource(s: EditSaveState, m: GbaTextMetrics, then: (Int, Int) -> Unit) {
    val e = s.editor
    s.popup = {
        OptionSelector(
            tk("COPY WHICH POKEMON?"), (-1 until e.boxes).toList(), -2, { if (it == PARTY) tk("PARTY") else tr("BOX {0}", it + 1) }, m,
            detail = { b ->
                val n = if (b == PARTY) SaveEditor.PARTY_SLOTS else e.boxSlots
                "${(0 until n).count { e.slot(b, it) > 0 }}/${if (b == PARTY) 6 else e.boxSlots}"
            },
            note = tk("Pick where it is, then the Pokemon."),
            onPick = { b ->
                val n = if (b == PARTY) SaveEditor.PARTY_SLOTS else e.boxSlots
                val mons = (0 until n).filter { e.mon(b, it)?.egg == false }
                if (mons.isEmpty()) s.say(tk("COPY WHICH POKEMON?"), tr("No Pokemon here to copy."))
                else s.popup = {
                    OptionSelector(
                        if (b == PARTY) tk("PARTY") else tr("BOX {0}", b + 1), mons, -1, { slotRow(e, b, it)?.first.orEmpty() }, m,
                        onPick = { slot -> s.close(); then(b, slot) }, onDismiss = s::close,
                    )
                }
            },
            onDismiss = s::close,
        )
    }
}

/** COPY IT: the Pokemon at FROM into TO, then the copy open to change. */
private fun copyTo(s: EditSaveState, fromBox: Int, fromSlot: Int, toBox: Int, toSlot: Int) {
    val e = s.editor
    if (!s.done(e.copy(fromBox, fromSlot, toBox, toSlot), tk("CAN'T COPY IT"))) return
    val at = if (toBox == PARTY) e.partyCount - 1 else toSlot
    if (s.page is EditSaveState.Page.Mon) s.up()
    openMon(s, toBox, at)
    s.say(tk("COPY IT"), tr("Copied: change the copy here, SAVE CHANGES writes it"))
}

/** An empty slot's choices: MAKE AN EGG (the retail games) or COPY A POKEMON HERE. */
private fun emptySlot(s: EditSaveState, box: Int, slot: Int, m: GbaTextMetrics) {
    val e = s.editor
    val options = listOfNotNull(0.takeIf { e.tablesReady }, 1)
    s.popup = {
        OptionSelector(
            tk("EMPTY SLOT"), options, -1, { if (it == 0) tk("MAKE AN EGG") else tk("COPY A POKEMON HERE") }, m,
            detail = { if (it == 0) tk("SPECIES, NATURE, IVs, EGG MOVES") else tk("THEN CHANGE THE COPY") },
            note = tk("Something new goes here."),
            onPick = {
                if (it == 0) { s.close(); startEgg(s, box, slot, m) }
                else pickSource(s, m) { fb, fs -> copyTo(s, fb, fs, box, slot) }
            },
            onDismiss = s::close,
        )
    }
}

/** MOVE IT: the party or a box, then a slot there (a Pokemon in it swaps places), the game's PC rules applied. */
private fun moveIt(s: EditSaveState, box: Int, slot: Int, m: GbaTextMetrics) {
    val e = s.editor
    s.popup = {
        OptionSelector(
            tk("MOVE IT WHERE?"), (-1 until e.boxes).toList(), -2, { if (it == PARTY) tk("PARTY") else tr("BOX {0}", it + 1) }, m,
            detail = { b -> if (b == PARTY) "${e.partyCount}/6" else "${(0 until e.boxSlots).count { e.slot(b, it) != 0 }}/${e.boxSlots}" },
            note = tk("A Pokemon in the slot you pick swaps places with it."),
            onPick = { to ->
                val count = e.partyCount
                val n = if (to == PARTY) minOf(count + 1, 6) else e.boxSlots
                s.popup = {
                    OptionSelector(
                        if (to == PARTY) tk("PARTY") else tr("BOX {0}", to + 1), (0 until n).toList(), -1,
                        { at -> if (to == box && at == slot) "${at + 1}  " + tr("(THIS ONE)") else slotRow(e, to, at)?.first ?: ("${at + 1}  " + tr("(EMPTY)")) }, m,
                        onPick = { at ->
                            if (s.done(e.move(box, slot, to, at), tk("CAN'T MOVE IT"))) {
                                if (s.page is EditSaveState.Page.Mon) s.up()
                                s.say(tk("MOVE IT"), tr("Moved: SAVE CHANGES writes it"))
                            }
                        },
                        onDismiss = { moveIt(s, box, slot, m) },
                    )
                }
            },
            onDismiss = s::close,
        )
    }
}

// ---- a Pokemon -----------------------------------------------------------------------------------------------------

private const val S_SETS = 0
private const val S_BASICS = 1
private const val S_LEVEL = 2
private const val S_BATTLE = 3
private const val S_CONTEST = 4
private const val S_MOVES = 5
private const val S_ORIGIN = 6

private fun sectionName(section: Int, origin: Boolean) = when (section) {
    S_SETS -> tk("SETS")
    S_BASICS -> tk("BASICS")
    S_LEVEL -> tk("LEVEL")
    S_BATTLE -> tk("BATTLE STATS")
    S_CONTEST -> tk("CONTEST STATS")
    S_MOVES -> tk("MOVES")
    else -> if (origin) tk("ORIGIN AND LEGALITY") else tk("LEGALITY")
}

private fun legalWord(issues: List<SaveEditor.Issue>) = when {
    issues.isEmpty() -> tr("LEGAL")
    issues.none { it.hard } -> tr("CHECK: {0} TO LOOK AT", issues.size)
    else -> tr("NOT LEGAL: {0} TO LOOK AT", issues.size)
}

@Composable
private fun MonPage(s: EditSaveState, p: EditSaveState.Page.Mon, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val d = s.draft ?: return
    fun set(next: SaveEditor.Mon) { s.draft = next; s.version++ }
    val (a1, a2) = e.abilities(d.species)
    val species = e.speciesNames.getOrNull(d.species) ?: "?"
    val ability = (if (d.ability == 1) a2 else a1) ?: "?"
    val issues = e.legality(p.box, p.slot, d)
    val legal = legalWord(issues)
    val starters = e.starterOthers(d.species)
    val hasStats = e.baseStats(d.species) != null
    val fresh = NewFeatures.isNew(NewFeatures.SAVE_EDITOR_FULL)
    // KEEP THESE CHANGES first before a Pokemon is moved or copied: the save's own is what goes.
    fun unchanged(title: String, moving: Boolean, then: () -> Unit) {
        if (e.mon(p.box, p.slot) == d) then()
        else s.say(title, if (moving) tr("KEEP THESE CHANGES first, or press B to leave them, then move it.")
                          else tr("KEEP THESE CHANGES first, or press B to leave them, then make the new ones."))
    }
    if (p.section < 0) {
        val ivs = if (d.ivs.all { it == d.ivs[0] }) "${d.ivs[0]}x6" else d.ivs.joinToString("/")
        val moves = d.moves.filter { it != 0 }.map { e.moveNames.getOrNull(it) ?: "?" }.ifEmpty { listOf(tr("NONE")) }.joinToString(", ")
        val item = if (d.held == 0) tr("NO ITEM") else e.itemNames.getOrNull(d.held) ?: "?"
        val rows = listOfNotNull(
            Opt(tk("SETS"), tk("PRESETS, PASTE, QUICK SET"), new = fresh) { s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_SETS) },
            Opt(tk("BASICS"), "$species, $ability, $item" + if (d.shiny) ", " + tr("SHINY") else "") { s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_BASICS) },
            Opt(tk("LEVEL"), if (d.extras) tr("{0}, FRIENDSHIP {1}", d.level, d.friendship) else d.level.toString()) { s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_LEVEL) },
            Opt(tk("BATTLE STATS"), tr("{0}, IVS {1}, EVS {2}", SaveEdit.natureNames.getOrElse(d.nature) { "?" }, ivs, d.evs.sum())) { s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_BATTLE) },
            if (d.contest.isEmpty()) null
            else Opt(tk("CONTEST STATS"), e.contest(p.box, p.slot, d).summary(d.contest), new = NewFeatures.isNew(NewFeatures.SAVE_EDITOR_CONTEST)) {
                s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_CONTEST)
            },
            Opt(tk("MOVES"), moves, new = NewFeatures.isNew(NewFeatures.SAVE_EDITOR_MOVES)) { s.moves.slot = 0; s.moves.later = false; s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_MOVES) },
            Opt(sectionName(S_ORIGIN, d.origin), legal) { s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_ORIGIN) },
        ).toMutableList()
        rows += Opt(tk("KEEP THESE CHANGES")) {
            val bad = e.moveProblems(p.box, p.slot, d)
            if (bad.isNotEmpty()) moveProblems(s, p, bad, d.moves.count { it != 0 }, emptyList(), m) { set(e.keepRest(p.box, p.slot, d)) }
            else if (s.done(e.setMon(p.box, p.slot, d))) {
                s.up()
                s.say(tk("KEEP THESE CHANGES"), tr("Changed: SAVE CHANGES writes it"))
            }
        }
        if (e.moveReady) {
            rows += Opt(tk("MOVE IT"), tk("TO ANOTHER SLOT OR BOX")) { unchanged(tk("MOVE IT"), true) { moveIt(s, p.box, p.slot, m) } }
            rows += Opt(tk("COPY IT"), tk("INTO AN EMPTY SLOT, THEN CHANGE THE COPY"), new = fresh) {
                unchanged(tk("COPY IT"), false) { pickEmpty(s, tk("COPY IT WHERE?"), m) { tb, ts -> copyTo(s, p.box, p.slot, tb, ts) } }
            }
        }
        if (starters.size == 2) rows += Opt(tk("MAKE THE OTHER STARTERS"), tk("SAME EXP, BEST NATURES"), new = fresh) {
            unchanged(tk("MAKE THE OTHER STARTERS"), false) { makeStarters(s, p.box, p.slot, m) }
        }
        Rows(rows, m, labelWeight = 0.4f)
        return
    }
    if (p.section == S_CONTEST) {
        ContestPage(d.contest, e.contest(p.box, p.slot, d), m) { set(d.copy(contest = it)) }
        return
    }
    if (p.section == S_MOVES) {
        MovesPage(
            s.moves, e, d.species, d.level, d.moves, m,
            onBoosts = if (d.extras) ({ ppBoosts(s, 0, m) }) else null, search = { then -> searchMoves(s, m, then) },
            say = { s.say(tk("MOVES"), it) },
        ) { slot, id -> withMove(d.moves, d.ppUps, slot, id).let { (moves, ppUps) -> set(d.copy(moves = moves, ppUps = ppUps)) } }
        return
    }
    val close = s::close
    val rows = mutableListOf<Opt>()
    when (p.section) {
        S_SETS -> {
            rows += Opt(tk("PRESETS"), tk("FILL IN A SET"), new = fresh) { presetsFor(s, p, m) }
            rows += Opt(tk("PASTE SET"), tk("A COPIED SHOWDOWN SET"), new = fresh) { pasteSet(s, p, m) }
            rows += Opt(tk("QUICK SET"), tk("LEVEL, PERFECT, HIDDEN POWER, SHOWDOWN"), new = fresh) { quickSet(s, p, 0, m) }
            if (hasStats) rows += Opt(tk("QUICK EVS"), tk("BY ROLE")) { roles(s, m) }
        }
        S_BASICS -> {
            rows += Opt(tk("POKEMON"), species) {
                val options = e.speciesNames.withIndex().filter { it.index > 0 && it.value != null }.map { it.index to it.value!! }
                s.popup = { SearchPicker(tk("WHICH POKEMON?"), options, m, close) { id -> close(); set(d.copy(species = id, ability = 0)) } }
            }
            rows += Opt(tk("NAME"), d.nick) {
                s.popup = { TextPrompt(tk("NAME"), d.nick, 10, m, close) { name -> close(); if (name.isNotEmpty()) set(d.copy(nick = name)) } }
            }
            rows += Opt(tk("SHINY"), if (d.shiny) tk("YES") else tk("NO")) { set(d.copy(shiny = !d.shiny)) }
            rows += Opt(tk("ABILITY"), ability) {
                if (a2 == null) s.say(tk("ABILITY"), tr("This Pokemon has only one ability."))
                else s.popup = { OptionSelector(tk("ABILITY"), listOf(0, 1), d.ability, { if (it == 0) a1 ?: "?" else a2 }, m, onPick = { close(); set(d.copy(ability = it)) }, onDismiss = close) }
            }
            rows += Opt(tk("HOLDS"), if (d.held == 0) tr("NONE") else e.itemNames.getOrNull(d.held) ?: "?") {
                val options = listOf(0 to tr("(NONE)")) + e.itemNames.withIndex().filter { it.index > 0 && it.value != null }.map { it.index to it.value!! }
                s.popup = { SearchPicker(tk("HOLDS WHAT?"), options, m, close) { id -> close(); set(d.copy(held = id)) } }
            }
        }
        S_LEVEL -> {
            rows += Opt(tk("LEVEL"), d.level.toString()) {
                s.popup = { AmountPicker(tk("LEVEL"), d.level.toLong(), 1, 100, m, close) { v -> close(); set(d.copy(level = v.toInt())) } }
            }
            if (d.extras) {
                rows += Opt(tk("EXP"), d.exp.toString()) {
                    s.popup = { AmountPicker(tk("EXP"), d.exp, 0, 2_000_000, m, close) { v -> close(); set(d.copy(exp = v)) } }
                }
                rows += Opt(tk("FRIENDSHIP"), d.friendship.toString()) {
                    s.popup = { AmountPicker(tk("FRIENDSHIP"), d.friendship.toLong(), 0, 255, m, close) { v -> close(); set(d.copy(friendship = v.toInt())) } }
                }
            }
        }
        S_BATTLE -> {
            rows += Opt(tk("NATURE"), SaveEdit.natureNames.getOrElse(d.nature) { "?" } + "  " + StatTools.natureEffect(d.nature)) { natures(s, m) }
            rows += Opt(tk("IVs"), d.ivs.joinToString("/")) { s.popup = { Sliders(s, true, m) } }
            rows += Opt(tk("ALL IVs TO 31")) { set(d.copy(ivs = List(6) { 31 })) }
            rows += Opt(tk("EVs"), d.evs.joinToString("/")) { s.popup = { Sliders(s, false, m) } }
            if (hasStats) rows += Opt(tk("STATS"), tk("BASE, NOW, LEAST, MOST")) { s.popup = { StatsSheet(s, m) } }
        }
        S_ORIGIN -> {
            if (d.origin) {
                rows += Opt(tk("OT"), "${d.ot}  " + "%05d".format(d.tid), enabled = false) {}
                val game = SaveEdit.gameName(d.metGame) ?: tr("ANOTHER GAME")
                rows += Opt(tk("FROM"), if (d.metLevel > 0) tr("{0}, MET AT LEVEL {1}", game, d.metLevel) else tr("{0}, HATCHED", game), enabled = false) {}
            }
            if (d.ball > 0) rows += Opt(tk("BALL"), e.ballName(d.ball), new = NewFeatures.isNew(NewFeatures.SAVE_EDITOR_FULL)) {
                val balls = e.balls()
                if (balls.isEmpty()) s.say(tk("BALL"), tr("This game keeps its balls its own way, so the ball stays as it is."))
                else s.popup = { OptionSelector(tk("CAUGHT IN WHICH BALL?"), balls, d.ball, { e.ballName(it) }, m, onPick = { close(); set(d.copy(ball = it)) }, onDismiss = close) }
            }
            rows += Opt(tk("LEGALITY"), legal) { legality(s, p, m) }
        }
    }
    Rows(rows, m)
}

/** SEARCH ALL MOVES: any move the game has, by name. */
private fun searchMoves(s: EditSaveState, m: GbaTextMetrics, then: (Int) -> Unit) {
    val all = s.editor.moveNames.withIndex().filter { it.index > 0 && it.value != null }.map { it.index to it.value!! }
    s.popup = { SearchPicker(tk("WHICH MOVE?"), all, m, s::close) { id -> s.close(); then(id) } }
}

/** The message naming every move that can't be used; PICK ANOTHER opens the MOVES page on the first of them. */
private fun moveProblems(
    s: EditSaveState, p: EditSaveState.Page.Mon, problems: List<MoveProblem>, total: Int, others: List<String>, m: GbaTextMetrics, onKeepRest: () -> Unit,
) {
    val d = s.draft ?: return
    val species = s.editor.speciesNames.getOrNull(d.species) ?: "?"
    s.popup = {
        MoveProblems(problems, total, others, species, d.level, m, onDismiss = s::close, onKeepRest = { s.close(); onKeepRest() }, onPick = {
            s.close()
            s.moves.slot = problems.first().slot
            s.moves.later = false
            s.pages[s.pages.lastIndex] = EditSaveState.Page.Mon(p.box, p.slot, S_MOVES)
        })
    }
}

private fun ppBoosts(s: EditSaveState, at: Int, m: GbaTextMetrics) {
    val e = s.editor
    val d = s.draft ?: return
    val slots = (0 until 4).filter { d.moves[it] != 0 }
    s.popup = {
        OptionSelector(
            tk("PP BOOSTS"), slots, slots.getOrElse(at) { -1 }, { e.moveNames.getOrNull(d.moves[it]) ?: "?" }, m,
            detail = { tr("{0} BOOSTS", d.ppUps[it]) }, note = tk("A adds one, up to 3, then back to none."),
            onPick = { k ->
                s.draft = d.copy(ppUps = d.ppUps.toMutableList().also { it[k] = (it[k] + 1) % 4 })
                s.version++
                ppBoosts(s, slots.indexOf(k), m)
            },
            onDismiss = s::close,
        )
    }
}

/** The last form the suggestions (NATURE, QUICK EVS, PERFECT) go by: its line's, asked once when the line branches. */
private fun withForm(s: EditSaveState, m: GbaTextMetrics, then: (Int) -> Unit) {
    val e = s.editor
    val d = s.draft ?: return
    val finals = e.finalEvolutions(d.species)
    when {
        finals.size <= 1 -> then(finals.firstOrNull() ?: d.species)
        s.formOf == d.species && s.form != 0 -> then(s.form)
        else -> s.popup = {
            OptionSelector(
                tk("WHICH LAST FORM?"), finals, -1, { e.speciesNames.getOrNull(it) ?: "?" }, m,
                note = tk("It evolves into more than one: its suggestions go by the one picked."),
                onPick = { f -> s.form = f; s.formOf = d.species; s.close(); then(f) }, onDismiss = s::close,
            )
        }
    }
}

private fun formNote(s: EditSaveState, form: Int): String {
    val d = s.draft ?: return ""
    val name = if (form != d.species) s.editor.speciesNames.getOrNull(form) else null
    return if (name != null) tr("Its last form, {0}: ", name) else ""
}

/** How often each nature turns up in [species]' sets (this generation's, or any when it has none). */
private fun setNatures(s: EditSaveState, species: Int): List<Int> {
    val counts = MutableList(25) { 0 }
    val name = s.editor.speciesNames.getOrNull(species) ?: return counts
    if (Presets.loadedNow.isNullOrEmpty()) return counts
    val sets = Presets.forSpecies(s.presetsDir, name)
    val gen = s.editor.generation
    for (pass in 0..1) {
        var found = 0
        for (p in sets) {
            if (pass == 0 && p.gen != 0 && p.gen != gen) continue
            val k = SaveEdit.natureNames.indexOfFirst { it.equals(p.nature, ignoreCase = true) }
            if (k >= 0) { counts[k]++; found++ }
        }
        if (found > 0) return counts
    }
    return counts
}

/** The natures [form]'s sets use (a last form's), else [species]' own. */
private fun formNatures(s: EditSaveState, form: Int, species: Int): List<Int> {
    val c = setNatures(s, form)
    return if (c.any { it > 0 } || species == form) c else setNatures(s, species)
}

/** NATURE: the suggested ones first (its last form's sets, else that form's base stats), each with its +/-, then all 25. */
private fun natures(s: EditSaveState, m: GbaTextMetrics) = withForm(s, m) { form ->
    val e = s.editor
    val d = s.draft ?: return@withForm
    val base = e.baseStats(form)
    val rec = if (base != null) StatTools.recommend(base, formNatures(s, form, d.species)) else emptyList()
    val roleNature = if (base != null && s.role >= 0) StatTools.roleSpread(s.role, base).second else -1
    // Suggestions as 100 + index, so a nature can be offered twice (suggested, then among all 25).
    val options = rec.indices.map { 100 + it } + (0 until 25)
    val names = SaveEdit.natureNames
    s.popup = {
        OptionSelector(
            tk("NATURE"), options, if (rec.isEmpty()) d.nature else -1,
            { if (it >= 100) names.getOrElse(rec[it - 100].first) { "?" } else names.getOrElse(it) { "?" } + if (it == d.nature) " " + tr("(NOW)") else "" }, m,
            detail = {
                if (it >= 100) {
                    val (n, fromSets) = rec[it - 100]
                    StatTools.natureEffect(n) + "  " + (if (fromSets) tr("USED IN SETS") else tr("SUITS ITS STATS")) + if (n == roleNature) ", " + tr("FITS THE ROLE") else ""
                } else StatTools.natureEffect(it)
            },
            note = when { rec.isEmpty() -> null; form == d.species -> tr("The first ones suit it; all 25 follow."); else -> formNote(s, form) + tr("the first ones suit it; all 25 follow.") },
            onPick = { k -> s.close(); s.draft = d.copy(nature = if (k >= 100) rec[k - 100].first else k); s.version++ },
            onDismiss = s::close,
        )
    }
}

/** QUICK EVS: a spread by role, the best fit for its last form's base stats first; its nature offered after. */
private fun roles(s: EditSaveState, m: GbaTextMetrics) = withForm(s, m) { form ->
    val e = s.editor
    val base = e.baseStats(form) ?: run { s.say(tk("QUICK EVS"), tr("This game's base stats aren't known.")); return@withForm }
    val best = StatTools.bestRole(base)
    val names = StatTools.roleNames
    s.popup = {
        OptionSelector(
            tk("QUICK EVS"), names.indices.toList(), best, { names[it] + if (it == best) " " + tr("(BEST FIT)") else "" }, m,
            detail = { val (evs, n) = StatTools.roleSpread(it, base); StatTools.spreadText(evs) + ", " + SaveEdit.natureNames.getOrElse(n) { "?" } },
            note = formNote(s, form) + tr("A sets the EVs; the role's nature is offered next."),
            onPick = { r ->
                val d = s.draft ?: return@OptionSelector
                val (evs, nature) = StatTools.roleSpread(r, base)
                s.draft = d.copy(evs = evs)
                s.role = r
                s.version++
                if (d.nature == nature) s.close()
                else s.popup = {
                    OptionSelector(
                        tk("SET THE NATURE TOO?"), listOf(0, 1), -1, { if (it == 0) tk("YES") else tk("KEEP MINE") }, m,
                        note = SaveEdit.natureNames.getOrElse(nature) { "?" } + " (" + StatTools.natureEffect(nature) + ")",
                        onPick = { yes -> s.close(); if (yes == 0) { s.draft = s.draft?.copy(nature = nature); s.version++ } },
                        onDismiss = s::close,
                    )
                }
            },
            onDismiss = s::close,
        )
    }
}

/** QUICK SET: LEVEL 50 / 100, PERFECT (31 IVs, the best-fit role's EVs and nature), HIDDEN POWER and COPY AS SHOWDOWN. */
private fun quickSet(s: EditSaveState, p: EditSaveState.Page.Mon, at: Int, m: GbaTextMetrics) {
    val e = s.editor
    val d = s.draft ?: return
    val finals = e.finalEvolutions(d.species)
    val form = when {
        finals.size <= 1 -> finals.firstOrNull() ?: d.species
        s.formOf == d.species && s.form != 0 -> s.form
        else -> 0
    }
    val base = e.baseStats(if (form != 0) form else d.species)
    val role = if (base != null && form != 0) StatTools.bestRole(base) else -1
    val spread = if (role >= 0) StatTools.roleSpread(role, base!!) else null
    val hp = StatTools.hiddenPowerType(d.ivs)
    val options = listOfNotNull(0, 1, 2.takeIf { base != null }, 3, 4)
    s.popup = {
        OptionSelector(
            tk("QUICK SET"), options, options.getOrElse(at) { -1 },
            { when (it) { 0 -> tk("LEVEL 50"); 1 -> tk("LEVEL 100"); 2 -> tk("PERFECT"); 3 -> tk("HIDDEN POWER"); else -> tk("COPY AS SHOWDOWN") } }, m,
            detail = {
                when (it) {
                    2 -> if (spread != null) tr("31 IVS, {0} EVS, {1}", StatTools.roleNames.getOrElse(role) { "?" }, SaveEdit.natureNames.getOrElse(spread.second) { "?" })
                         else tr("31 IVS, BY THE LAST FORM PICKED")
                    3 -> tr("{0}, {1} POWER", StatTools.hiddenPowerName(hp), StatTools.hiddenPowerPower(d.ivs))
                    4 -> tr("FOR PASTE SET OR A TEAM BUILDER")
                    else -> null
                }
            },
            note = (if (form != 0 && form != d.species) formNote(s, form) + tr("PERFECT goes by its stats. ") else "") + tr("Nothing is kept until KEEP THESE CHANGES."),
            onPick = { k ->
                val again = { quickSet(s, p, options.indexOf(k), m) }
                when (k) {
                    0, 1 -> { s.draft = d.copy(level = if (k == 1) 100 else 50); s.version++; again() }
                    2 -> withForm(s, m) { f ->
                        val b = e.baseStats(f) ?: return@withForm
                        val r = StatTools.bestRole(b)
                        val (evs, nature) = StatTools.roleSpread(r, b)
                        val ivs = List(6) { if (r == StatTools.ROLE_TRICK_ROOM && it == 3) 0 else 31 }
                        s.draft = s.draft?.copy(ivs = ivs, evs = evs, nature = nature)
                        s.role = r
                        s.version++
                        s.say(tk("PERFECT"), tr("Perfect: KEEP THESE CHANGES keeps it"))
                    }
                    3 -> s.popup = {
                        OptionSelector(
                            tk("HIDDEN POWER TYPE"), (0 until 16).toList(), hp, { StatTools.hiddenPowerName(it) }, m,
                            detail = { tr("{0} POWER", StatTools.hiddenPowerPower(StatTools.hiddenPowerSet(d.ivs, it))) },
                            note = tk("Its IVs move by one point at most to give the type."),
                            onPick = { t -> s.draft = d.copy(ivs = StatTools.hiddenPowerSet(d.ivs, t)); s.version++; again() },
                            onDismiss = { again() },
                        )
                    }
                    else -> {
                        val text = e.showdown(p.box, p.slot, d)
                        s.host.copy(text)
                        s.popup = { ShowdownSheet(s, text, m) }
                    }
                }
            },
            onDismiss = s::close,
        )
    }
}

/** COPY AS SHOWDOWN: the set as it went to the clipboard. */
@Composable
private fun ShowdownSheet(s: EditSaveState, text: String, m: GbaTextMetrics) {
    OptionOverlay(s::close, Modifier.widthIn(max = 480.dp)) {
        Column {
            OptionTitleWindow(tk("COPIED TO THE CLIPBOARD"), m, onBack = s::close)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(m.u * 4)) {
                    GbaText(tr("PASTE SET or a team builder reads it back."), OptionColors.muted, OptionColors.mutedShadow, m, maxLines = 2)
                    Spacer(Modifier.height(m.u * 4))
                    GbaText(text.trimEnd(), OptionColors.label, OptionColors.labelShadow, m, maxLines = Int.MAX_VALUE)
                    Spacer(Modifier.height(m.u * 4))
                    OptionButton(tk("OK"), m, onClick = s::close, emphasis = true, modifier = Modifier.fillMaxWidth())
                }
            }
        }
    }
}

/** What of a set to copy: all of it, the stats only, or the parts picked (COPY or KEEP MINE each). */
private fun copyWhat(s: EditSaveState, at: Int, m: GbaTextMetrics, then: (Int) -> Unit) {
    val names = listOf(tk("NATURE"), tk("IVS"), tk("EVS"), tk("MOVES"), tk("HELD ITEM"), tk("ABILITY"))
    s.popup = {
        OptionSelector(
            tk("COPY WHAT?"), (0 until 9).toList(), at,
            { when (it) { 0 -> tk("COPY ALL OF IT"); 1 -> tk("STATS ONLY"); 8 -> tk("COPY THESE"); else -> names[it - 2] } }, m,
            detail = { when (it) { 1 -> tk("NATURE, IVS, EVS"); in 2..7 -> if (s.parts and (1 shl (it - 2)) != 0) tk("COPY") else tk("KEEP MINE"); else -> null } },
            note = tk("A switches a part between COPY and KEEP MINE."),
            onPick = {
                when (it) {
                    0 -> { s.close(); then(Presets.PART_ALL) }
                    1 -> { s.close(); then(Presets.PART_STATS) }
                    8 -> { s.close(); then(s.parts) }
                    else -> { s.parts = s.parts xor (1 shl (it - 2)); copyWhat(s, it, m, then) }
                }
            },
            onDismiss = s::close,
        )
    }
}

/** Set [which] (-1: the pasted one) filled in as far as the game allows, and what it couldn't. */
private fun fill(s: EditSaveState, p: EditSaveState.Page.Mon, which: Int, m: GbaTextMetrics) = copyWhat(s, 0, m) { parts ->
    val d = s.draft ?: return@copyWhat
    val f = s.editor.fillSet(p.box, p.slot, d, which, parts) ?: return@copyWhat
    if (f.filled > 0) { s.draft = f.mon; s.version++ }
    if (f.bad.isNotEmpty()) moveProblems(s, p, f.bad, f.moves, f.notes, m) {}
    else if (f.notes.isEmpty()) s.say(tk("PRESETS"), tr("Filled in: KEEP THESE CHANGES keeps it"))
    else s.popup = {
        OptionSelector(
            if (f.filled > 0) tk("WHAT THIS GAME CAN'T DO") else tk("NOTHING FILLED IN"), f.notes.indices.toList(), -1, { f.notes[it] }, m,
            note = if (f.filled > 0) tk("The rest is filled in. KEEP THESE CHANGES keeps it.") else null,
            onPick = { s.close() }, onDismiss = s::close,
        )
    }
}

/** PRESETS: the sets for this Pokemon's line's last forms, then its own; this generation's, OTHER GENERATIONS after. */
private fun presetsFor(s: EditSaveState, p: EditSaveState.Page.Mon, m: GbaTextMetrics, others: Boolean = false) {
    val sets = Presets.loadedNow
    if (sets == null) { s.run(tr("Reading the sets…"), { Presets.all(s.presetsDir) }) { presetsFor(s, p, m, others) }; return }
    if (sets.isEmpty()) { getSets(s) { if (!Presets.loadedNow.isNullOrEmpty()) presetsFor(s, p, m) }; return }
    val e = s.editor
    val d = s.draft ?: return
    val gen = e.generation
    val kinds = e.finalEvolutions(d.species).toMutableList()
    val later = kinds.any { it != d.species }
    if (later && d.species !in kinds) kinds += d.species
    // (set, the later form it's for or 0)
    val all = kinds.flatMap { k -> Presets.forSpecies(s.presetsDir, e.speciesNames.getOrNull(k).orEmpty()).map { it to (if (later && k != d.species) k else 0) } }
    val here = all.filter { it.first.gen == 0 || it.first.gen == gen }
    val elsewhere = all.filter { !(it.first.gen == 0 || it.first.gen == gen) }
    if (all.isEmpty()) { s.say(tk("PRESETS"), tr("No sets for this Pokemon yet. EDIT SAVE > PRESETS > IMPORT SETS adds more.")); return }
    if (!others && here.isEmpty()) { presetsFor(s, p, m, true); return }
    val shown = if (others) elsewhere else here
    val toggle = when {
        others && here.isNotEmpty() -> tr("BACK TO GEN {0}", gen) + "  " + tr("{0} SETS", here.size)
        others -> tr("NO GEN {0} SETS FOR IT", gen)
        elsewhere.isNotEmpty() -> tr("OTHER GENERATIONS") + "  " + tr("{0} SETS", elsewhere.size)
        else -> null
    }
    fun label(set: Presets.Set, form: Int): String {
        val fmt = set.format.replace(Regex("^Gen \\d+ *", RegexOption.IGNORE_CASE), "")
        val head = (if (others) "GEN ${set.gen} " else "") + (if (form != 0) (e.speciesNames.getOrNull(form) ?: "") + " " else "")
        return head + fmt + (if (fmt.isNotEmpty() && set.name.isNotEmpty()) ": " else "") + set.name
    }
    val options = (if (toggle != null) listOf(-1) else emptyList()) + shown.indices
    s.popup = {
        OptionSelector(
            if (others) tk("PRESETS: OTHER GENERATIONS") else tk("PRESETS"), options, -2,
            { if (it < 0) toggle!! else label(shown[it].first, shown[it].second) }, m,
            detail = { if (it < 0) null else shown[it].first.item.ifEmpty { null } },
            note = when {
                others -> tk("What this game can't do is listed after.")
                later -> tk("What it evolves into first, then its own. A fills the set in; nothing is kept until KEEP THESE CHANGES.")
                else -> tk("A fills the set in; nothing is kept until KEEP THESE CHANGES.")
            },
            onPick = { if (it < 0) { if (!others || here.isNotEmpty()) presetsFor(s, p, m, !others) } else fill(s, p, shown[it].first.index, m) },
            onDismiss = s::close,
        )
    }
}

/** PASTE SET: a set copied as Showdown exports it, from the clipboard. */
private fun pasteSet(s: EditSaveState, p: EditSaveState.Page.Mon, m: GbaTextMetrics) {
    val text = s.host.clipboard().orEmpty()
    if (text.isNotBlank() && Presets.paste(text, s.editor.generation)) fill(s, p, -1, m)
    else s.say(tk("PASTE SET"), tr("Copy a set first, as Showdown exports it: the Pokemon, then a line for each move starting with -."))
}

/** The Pokemon being changed's IVs or EVs on [Sliders]. */
@Composable
private fun Sliders(s: EditSaveState, ivs: Boolean, m: GbaTextMetrics) {
    val d = s.draft ?: return
    Sliders(if (ivs) d.ivs else d.evs, ivs, m, s::close) { list ->
        s.draft = s.draft?.let { if (ivs) it.copy(ivs = list) else it.copy(evs = list) }
        s.version++
    }
}

/** IVs or EVs: a row a stat, with steps of 1 and 10, its most and 0. EVs keep to 252 a stat and 510 in all. */
@Composable
private fun Sliders(values: List<Int>, ivs: Boolean, m: GbaTextMetrics, onDismiss: () -> Unit, onSet: (List<Int>) -> Unit) {
    fun put(stat: Int, v: Int) {
        val others = values.sum() - values[stat]
        val most = if (ivs) 31 else minOf(252, (510 - others).coerceAtLeast(0))
        var next = v.coerceAtLeast(0)
        if (next > most && next > values[stat]) next = maxOf(most, values[stat])
        onSet(values.toMutableList().also { it[stat] = next })
    }
    OptionOverlay(onDismiss, Modifier.widthIn(max = 720.dp)) {
        Column {
            OptionTitleWindow(if (ivs) tk("IVs") else tk("EVs"), m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(m.u * 4).verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
                    val total = values.sum()
                    GbaText(
                        if (ivs) tr("Each IV runs from 0 to 31.") else tr("TOTAL {0} / 510 ({1} left).", total, (510 - total).coerceAtLeast(0)),
                        OptionColors.muted, OptionColors.mutedShadow, m,
                    )
                    SliderRows(m) {
                        for (i in 0 until 6) {
                            GbaText(tr(STAT_NAMES[i]), OptionColors.label, OptionColors.labelShadow, m)
                            GbaText("${values[i]}", OptionColors.value, OptionColors.valueShadow, m)
                            OptionButton("0", m, onClick = { put(i, 0) }, sidePadding = 5)
                            OptionButton("-10", m, onClick = { put(i, values[i] - 10) }, sidePadding = 5)
                            OptionButton("-1", m, onClick = { put(i, values[i] - 1) }, sidePadding = 5)
                            OptionButton("+1", m, onClick = { put(i, values[i] + 1) }, sidePadding = 5, focusStart = i == 0)
                            OptionButton("+10", m, onClick = { put(i, values[i] + 10) }, sidePadding = 5)
                            OptionButton(if (ivs) "31" else tk("MOST"), m, onClick = { put(i, if (ivs) 31 else 252) }, sidePadding = 5)
                        }
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(m.u * 3)) {
                        OptionButton(if (ivs) tk("ALL TO 31") else tk("ALL TO 0"), m, onClick = { onSet(List(6) { if (ivs) 31 else 0 }) }, modifier = Modifier.weight(1f))
                        OptionButton(tk("DONE"), m, onClick = onDismiss, emphasis = true, modifier = Modifier.weight(1f))
                    }
                }
            }
        }
    }
}

/**
 * [Sliders]' rows: each stat's name, its value and its six buttons, eight children a row. The columns are as wide as their
 * widest words, so a name or a value is never cut. Where a row doesn't fit (a phone held upright, a long language) the
 * name and value go above its buttons, and the buttons in two lines of three where six are too wide.
 */
@Composable
private fun SliderRows(m: GbaTextMetrics, content: @Composable () -> Unit) {
    Layout(content) { cells, limits ->
        val gap = (m.u * 3).roundToPx()
        val rows = cells.chunked(8)
        val want = List(8) { c -> rows.maxOf { it[c].maxIntrinsicWidth(Constraints.Infinity) } }
        // A value's column keeps room for three digits, so the buttons don't move under the finger at 9 to 10 to 100.
        val value = maxOf(want[1], (m.fontPixel * 24).roundToInt())
        val words = want[0] + gap + value
        val buttons = want.drop(2)
        val width = if (limits.hasBoundedWidth) limits.maxWidth else words + buttons.sum() + gap * 8
        val beside = words + gap * 2 + buttons.sum() + gap * 5 <= width
        val left = if (beside) words + gap * 2 else 0
        val across = if (beside || buttons.sum() + gap * 5 <= width) 6 else 3
        // The room left over is shared out, so the buttons end at the window's edge.
        val columns = List(across) { c -> buttons.filterIndexed { i, _ -> i % across == c }.max() }
        val spare = width - left - gap * (across - 1) - columns.sum()
        val sizes = columns.map { (it + spare / across).coerceAtLeast(1) }
        val placed = rows.map { row ->
            val name = row[0].measure(Constraints(maxWidth = (width - gap - value).coerceAtLeast(1)))
            val number = row[1].measure(Constraints(maxWidth = value))
            Triple(name, number, row.drop(2).mapIndexed { i, b -> b.measure(Constraints.fixedWidth(sizes[i % across])) })
        }
        val buttonHeight = placed.maxOf { r -> r.third.maxOf { it.height } }
        val wordHeight = placed.maxOf { maxOf(it.first.height, it.second.height) }
        val lines = 6 / across
        val rowHeight = (if (beside) 0 else wordHeight + gap / 2) + buttonHeight * lines + gap * (lines - 1)
        layout(width, rowHeight * rows.size + gap * (rows.size - 1)) {
            placed.forEachIndexed { r, (name, number, six) ->
                val y = r * (rowHeight + gap)
                val wordY = if (beside) y + (buttonHeight - wordHeight) / 2 else y
                name.placeRelative(0, wordY)
                number.placeRelative((if (beside) words else name.width + gap * 2 + number.width) - number.width, wordY)
                val top = if (beside) y else y + wordHeight + gap / 2
                six.forEachIndexed { i, b ->
                    val c = i % across
                    b.placeRelative(left + sizes.take(c).sum() + gap * c, top + (i / across) * (buttonHeight + gap))
                }
            }
        }
    }
}

private val STAT_NAMES = listOf(tk("HP"), tk("ATTACK"), tk("DEFENSE"), tk("SPEED"), tk("SP. ATK"), tk("SP. DEF"))

/** STATS: each stat's base, now (and what it was), and its least and most at this level and nature. */
@Composable
private fun StatsSheet(s: EditSaveState, m: GbaTextMetrics) {
    val e = s.editor
    val d = s.draft ?: return
    val was = s.was ?: d
    val base = e.baseStats(d.species) ?: return
    val now = StatTools.stats(base, d.ivs, d.evs, d.level, d.nature)
    val before = StatTools.stats(base, was.ivs, was.evs, was.level, was.nature)
    val up = StatTools.natureUp(d.nature)
    val down = StatTools.natureDown(d.nature)
    OptionOverlay(s::close, Modifier.widthIn(max = 720.dp)) {
        Column {
            OptionTitleWindow(tk("STATS: NOW, THEN LEAST TO MOST"), m, onBack = s::close)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(m.u * 4).verticalScroll(rememberScrollState())) {
                    GbaText(tr("Lv{0}. The range runs from 0 IVs and EVs to 31 and 252, with this nature.", d.level), OptionColors.muted, OptionColors.mutedShadow, m, maxLines = 3)
                    for (i in 0 until 6) {
                        val lo = now.least[i]
                        val hi = now.most[i]
                        val fill = if (hi > lo) (now.now[i] - lo) * 8 / (hi - lo) else 8
                        val bar = "#".repeat(fill.coerceIn(0, 8)) + ".".repeat(8 - fill.coerceIn(0, 8))
                        val mark = if (i == up) " +" else if (i == down) " -" else ""
                        val change = if (now.now[i] != before.now[i]) "  " + tr("WAS {0}", before.now[i]) else ""
                        OptionLine(
                            tr(STAT_NAMES[i]) + mark + "  " + tr("BASE {0}", base[i]), "${now.now[i]}$change  $bar  $lo-$hi", false, m,
                            labelWeight = 0.45f, divider = true, onClick = {},
                        )
                    }
                    OptionLine(tk("NATURE"), SaveEdit.natureNames.getOrElse(d.nature) { "?" } + "  " + StatTools.natureEffect(d.nature), false, m, onClick = { s.close(); natures(s, m) })
                    OptionLine(tk("QUICK EVS"), tk("BY ROLE"), false, m, onClick = { s.close(); roles(s, m) })
                    OptionLine(tk("IVs"), tk("A SLIDER EACH"), false, m, onClick = { s.popup = { Sliders(s, true, m) } })
                    OptionLine(tk("EVs"), tk("A SLIDER EACH"), false, m, onClick = { s.popup = { Sliders(s, false, m) } })
                }
            }
        }
    }
}

/** LEGALITY: each issue, FIX where that's safe, and FIX ALL. */
private fun legality(s: EditSaveState, p: EditSaveState.Page.Mon, m: GbaTextMetrics) {
    val e = s.editor
    val d = s.draft ?: return
    val issues = e.legality(p.box, p.slot, d)
    if (issues.isEmpty()) { s.say(tk("LEGAL"), tr("Nothing here the game couldn't have made.")); return }
    val fixable = issues.any { it.fixable }
    val options = issues.indices.toList() + if (fixable) listOf(-1) else emptyList()
    s.popup = {
        OptionSelector(
            if (issues.none { it.hard }) tk("CHECK") else tk("NOT LEGAL"), options, -2, { if (it < 0) tk("FIX ALL") else issues[it].text }, m,
            detail = { if (it < 0) null else if (issues[it].fixable) tk("FIX") else if (!issues[it].hard) tk("CHECK") else null },
            note = tk("A on FIX puts it right (KEEP THESE CHANGES keeps it). CHECK may be fine: an event's move."),
            onPick = {
                if (it < 0 || issues[it].fixable) {
                    s.draft = e.legalFix(p.box, p.slot, d, it)
                    s.version++
                    legality(s, p, m)
                }
            },
            onDismiss = s::close,
        )
    }
}

// ---- NEW POKEMON ---------------------------------------------------------------------------------------------------

/** The natures [species]' stats and moves suit, the best first; empty when its base stats aren't known. */
private fun statNatures(e: SaveEditor, species: Int): List<Int> =
    e.baseStats(species)?.let { StatTools.ingameNatures(it, e.mixedMoves(species)) }.orEmpty()

/** [species]' best nature: COMPETITIVE the one its last form's sets (or its own) use most, else the first its last
 *  form's stats suit. */
private fun bestNature(s: EditSaveState, species: Int, competitive: Boolean): Int {
    val e = s.editor
    val last = e.finalEvolutions(species).firstOrNull() ?: species
    if (competitive) for (k in listOf(last, species)) {
        val c = setNatures(s, k)
        val best = c.indices.filter { c[it] > 0 }.maxByOrNull { c[it] }
        if (best != null) return best
    }
    return statNatures(e, last).firstOrNull() ?: 3 // ADAMANT when the base stats aren't known
}

/** MAKE THE OTHER STARTERS: the other two of its generation, at its stage, from this one. */
private fun makeStarters(s: EditSaveState, box: Int, slot: Int, m: GbaTextMetrics) {
    val e = s.editor
    val mon = e.mon(box, slot) ?: return
    val others = e.starterOthers(mon.species)
    if (others.size != 2) return
    s.popup = {
        OptionSelector(
            tk("MAKE THE OTHER STARTERS"), listOf(0, 1), -1, { if (it == 0) tk("IN-GAME") else tk("COMPETITIVE") }, m,
            detail = { if (it == 0) tk("FROM ITS STATS: ITS BEST ATTACK RAISED") else tk("THE NATURE ITS SETS USE MOST") },
            note = tk("Each gets this one's EXP and IVs, its own moves for the level and the best nature: which kind?"),
            onPick = { k ->
                val natures = others.map { bestNature(s, it, k == 1) }
                e.makeStarters(box, slot, natures).fold(
                    onSuccess = { where ->
                        s.done(null)
                        val names = others.map { e.speciesNames.getOrNull(it) ?: "?" }
                        val nn = natures.map { SaveEdit.natureNames.getOrElse(it) { "?" } }
                        s.say(tk("MADE THE OTHER STARTERS"), tr("{0} ({1}) went to {2}, {3} ({4}) to {5}. SAVE CHANGES writes them.",
                            names[0], nn[0], place(where[0].first, where[0].second), names[1], nn[1], place(where[1].first, where[1].second)))
                    },
                    onFailure = { s.say(tk("CAN'T MAKE THEM"), it.message.orEmpty()) },
                )
            },
            onDismiss = s::close,
        )
    }
}

/** MAKE AN EGG: which Pokemon's, then its page. */
private fun startEgg(s: EditSaveState, box: Int, slot: Int, m: GbaTextMetrics) = eggSpecies(s, 0, m) { species ->
    s.egg = freshEgg(s, species)
    s.open(EditSaveState.Page.Egg(box, slot))
}

/** A new species' egg: its best nature, perfect IVs and the moves it would hatch with. */
private fun freshEgg(s: EditSaveState, species: Int): SaveEditor.Egg {
    val e = s.editor
    val moves = e.eggDefaultMoves(species).let { it + List(4) { 0 } }.take(4)
    return SaveEditor.Egg(species, bestNature(s, species, false), List(6) { 31 }, moves, s.egg.shiny)
}

private fun eggSpecies(s: EditSaveState, now: Int, m: GbaTextMetrics, then: (Int) -> Unit) {
    val e = s.editor
    val list = e.eggSpecies
    if (list.isEmpty()) { s.say(tk("MAKE AN EGG"), tr("No Pokemon in this game's Pokedex comes from an egg yet.")); return }
    s.popup = {
        SearchPicker(
            tk("WHICH POKEMON'S EGG?"), list.map { it to (e.speciesNames.getOrNull(it) ?: "?") }, m, s::close,
            detail = { "#%03d".format(e.national(it)) },
            note = if (e.dexNational) tk("The national Pokedex: any Pokemon that hatches from an egg.") else tk("This game's own Pokedex: the national one adds the rest."),
            selected = now,
        ) { s.close(); then(it) }
    }
}

@Composable
private fun EggPage(s: EditSaveState, p: EditSaveState.Page.Egg, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val g = s.egg
    val close = s::close
    val rows = mutableListOf<Opt>()
    rows += Opt(tk("POKEMON"), e.speciesNames.getOrNull(g.species) ?: "?") { eggSpecies(s, g.species, m) { if (it != g.species) s.egg = freshEgg(s, it) } }
    rows += Opt(tk("NATURE"), SaveEdit.natureNames.getOrElse(g.nature) { "?" } + "  " + StatTools.natureEffect(g.nature)) { eggNature(s, m) }
    rows += Opt(tk("IVs"), g.ivs.joinToString("/")) {
        s.popup = {
            OptionSelector(
                tk("IVs"), listOf(0, 1, 2), -1, { when (it) { 0 -> tk("PERFECT"); 1 -> tk("NEAR PERFECT"); else -> tk("EACH ONE") } }, m,
                detail = { when (it) { 0 -> tk("ALL 31"); 1 -> tk("31, THE STAT ITS NATURE LOWERS 30"); else -> tk("A SLIDER EACH") } },
                onPick = { k ->
                    if (k < 2) {
                        val down = StatTools.natureDown(g.nature)
                        s.egg = g.copy(ivs = List(6) { if (k == 1 && it == (if (down > 0) down else 5)) 30 else 31 })
                        close()
                    } else s.popup = { Sliders(s.egg.ivs, true, m, close) { list -> s.egg = s.egg.copy(ivs = list) } }
                },
                onDismiss = close,
            )
        }
    }
    rows += Opt(tk("SHINY"), if (g.shiny) tk("YES") else tk("NO")) { s.egg = g.copy(shiny = !g.shiny) }
    for (k in 0 until 4) rows += Opt(tr("MOVE {0}", k + 1), if (g.moves[k] == 0) "-" else e.moveNames.getOrNull(g.moves[k]) ?: "?") { eggMove(s, k, m) }
    rows += Opt(tk("MAKE THE EGG"), tk("IT HATCHES WITHIN 256 STEPS")) {
        if (s.done(e.makeEgg(p.box, p.slot, g), tk("CAN'T MAKE IT"))) {
            val at = if (p.box == PARTY) e.partyCount - 1 else p.slot
            s.up()
            s.say(tk("MAKE AN EGG"), tr("Egg made in {0}: SAVE CHANGES writes it", place(p.box, at)))
        }
    }
    Rows(rows, m)
}

/** An egg's NATURE: the ones what it grows into suits first, then all 25. */
private fun eggNature(s: EditSaveState, m: GbaTextMetrics) {
    val e = s.editor
    val g = s.egg
    val finals = e.finalEvolutions(g.species)
    // (nature, the forms it suits)
    val rec = mutableListOf<Pair<Int, MutableList<String>>>()
    for (f in finals) for (n in statNatures(e, f)) {
        val name = e.speciesNames.getOrNull(f) ?: "?"
        rec.firstOrNull { it.first == n }?.second?.add(name) ?: rec.add(n to mutableListOf(name))
    }
    val names = SaveEdit.natureNames
    val options = rec.indices.map { 100 + it } + (0 until 25)
    s.popup = {
        OptionSelector(
            tk("NATURE"), options, if (rec.isEmpty()) g.nature else -1,
            { if (it >= 100) names.getOrElse(rec[it - 100].first) { "?" } else names.getOrElse(it) { "?" } + if (it == g.nature) " " + tr("(NOW)") else "" }, m,
            detail = {
                if (it >= 100) {
                    val (n, forms) = rec[it - 100]
                    StatTools.natureEffect(n) + "  " + if (finals.size > 1) tr("SUITS {0}", forms.joinToString(", ")) else tr("SUITS ITS STATS")
                } else StatTools.natureEffect(it)
            },
            note = if (rec.isEmpty()) null else tk("The first ones suit what it grows into; all 25 follow."),
            onPick = { k -> s.close(); s.egg = g.copy(nature = if (k >= 100) rec[k - 100].first else k) },
            onDismiss = s::close,
        )
    }
}

/** One of the egg's moves: none, its egg moves, then its level-up moves. */
private fun eggMove(s: EditSaveState, which: Int, m: GbaTextMetrics) {
    val e = s.editor
    val g = s.egg
    val em = e.eggMoves(g.species)
    val moves = em.moves.withIndex().filter { (_, mv) -> e.moveNames.getOrNull(mv) != null && (0 until 4).none { it != which && g.moves[it] == mv } }
    val options = listOf(0) + moves.map { it.value }.distinct()
    s.popup = {
        OptionSelector(
            tk("WHICH MOVE?"), options, g.moves[which], { if (it == 0) tk("(NONE)") else e.moveNames[it]!! }, m,
            detail = { mv -> if (mv == 0) null else if (em.moves.indexOf(mv) < em.eggCount) tk("EGG MOVE") else tk("BY LEVEL") },
            note = tk("Egg moves first: a parent passes them on. Then the moves it learns by level."),
            onPick = { mv -> s.close(); s.egg = g.copy(moves = g.moves.toMutableList().also { it[which] = mv }) },
            onDismiss = s::close,
        )
    }
}

// ---- CHANGES (before SAVE) -----------------------------------------------------------------------------------------

/** What differs from the save on disk ([orig], read again), a row each. */
private class Change(val kind: Int, val a: Int, val b: Int, val label: String, val value: String)

private const val CH_MONEY = 0
private const val CH_COINS = 1
private const val CH_ITEM = 2
private const val CH_MON = 3
private const val CH_TIME = 4
private const val CH_BADGES = 5
private const val CH_DEX = 6

private fun monDiff(x: SaveEditor.Mon, y: SaveEditor.Mon): String = listOfNotNull(
    tk("SPECIES").takeIf { x.species != y.species },
    tk("NAME").takeIf { x.nick != y.nick },
    tk("LEVEL").takeIf { x.level != y.level || x.exp != y.exp },
    tk("NATURE").takeIf { x.nature != y.nature },
    tk("ABILITY").takeIf { x.ability != y.ability },
    tk("ITEM").takeIf { x.held != y.held },
    tk("MOVES").takeIf { x.moves != y.moves || x.ppUps != y.ppUps },
    tk("IVS").takeIf { x.ivs != y.ivs },
    tk("EVS").takeIf { x.evs != y.evs },
    tk("CONTEST STATS").takeIf { x.contest != y.contest },
    tk("SHINY").takeIf { x.shiny != y.shiny },
    tk("BALL").takeIf { x.ball != y.ball },
    tk("FRIENDSHIP").takeIf { x.friendship != y.friendship },
    tk("HP").takeIf { x.hp != y.hp || x.maxHp != y.maxHp },
    tk("ORIGIN").takeIf { x.egg != y.egg || x.ot != y.ot || x.tid != y.tid || x.metGame != y.metGame || x.metLevel != y.metLevel },
).joinToString(", ") { tr(it) }

private fun changes(e: SaveEditor, o: SaveEditor): List<Change> {
    val out = mutableListOf<Change>()
    val t1 = e.playTime
    val t2 = o.playTime
    if (t1 != null && t2 != null && (t1.first != t2.first || t1.second != t2.second))
        out += Change(CH_TIME, 0, 0, tr("PLAY TIME"), tr("{0} TO {1}", "%d:%02d".format(t2.first, t2.second), "%d:%02d".format(t1.first, t1.second)))
    if (e.badges != o.badges) out += Change(CH_BADGES, 0, 0, tr("BADGES"), tr("CHANGED"))
    if (e.dexCount(true) != o.dexCount(true)) out += Change(CH_DEX, 0, 0, tr("POKEDEX"), tr("{0} TO {1} CAUGHT", o.dexCount(true), e.dexCount(true)))
    if (e.money != o.money) out += Change(CH_MONEY, 0, 0, tr("MONEY"), tr("{0} TO {1}", o.money, e.money))
    if (e.coins != o.coins) out += Change(CH_COINS, 0, 0, tr("COINS"), tr("{0} TO {1}", o.coins, e.coins))
    for (p in e.pockets.indices) {
        val now = e.items(p)
        val was = o.items(p)
        for (i in now.indices) {
            val n = now[i]
            val w = was.getOrElse(i) { SaveEditor.Stack(0, 0) }
            if (n == w) continue
            val nn = e.itemNames.getOrNull(n.id) ?: "?"
            val wn = e.itemNames.getOrNull(w.id) ?: "?"
            out += when {
                w.id == 0 -> Change(CH_ITEM, p, i, nn, tr("ADDED ×{0}", n.count))
                n.id == 0 -> Change(CH_ITEM, p, i, wn, tr("TAKEN OUT"))
                n.id == w.id -> Change(CH_ITEM, p, i, nn, tr("×{0} TO ×{1}", w.count, n.count))
                else -> Change(CH_ITEM, p, i, wn, tr("NOW {0} ×{1}", nn, n.count))
            }
        }
    }
    for (b in -1 until e.boxes) {
        val slots = if (b == PARTY) SaveEditor.PARTY_SLOTS else e.boxSlots
        for (sl in 0 until slots) {
            val x = e.mon(b, sl)
            val y = o.mon(b, sl)
            if (x == null && y == null) continue
            val what = if (x == null || y == null) (if (x != null) tr("MOVED IN") else tr("MOVED OUT")) else monDiff(x, y)
            if (what.isEmpty()) continue
            val where = if (b == PARTY) tr("PARTY {0}", sl + 1) else tr("BOX {0}, {1}", b + 1, sl + 1)
            out += Change(CH_MON, b, sl, where + " " + (x ?: y)!!.nick, what)
        }
    }
    return out
}

/** The change [c] put back from [o]: null, or why it can't be on its own. */
private fun undoOne(e: SaveEditor, o: SaveEditor, c: Change): String? = when (c.kind) {
    CH_MONEY -> e.setMoney(o.money)
    CH_COINS -> e.setCoins(o.coins)
    CH_TIME -> o.playTime?.let { if (e.setPlayTime(it.first, it.second, it.third)) null else tr("CAN'T PUT IT BACK") }
    CH_BADGES -> if (e.setBadges(o.badges)) null else tr("CAN'T PUT IT BACK")
    CH_DEX -> tr("A filled Pokedex goes back only with UNDO ALL.")
    CH_ITEM -> o.items(c.a).getOrElse(c.b) { SaveEditor.Stack(0, 0) }.let { e.setItem(c.a, c.b, it.id, if (it.id != 0) it.count else 0) }
    else -> {
        val was = o.mon(c.a, c.b)
        if (was == null || e.mon(c.a, c.b) == null) tr("A Pokemon moved can only go back with UNDO ALL.")
        else e.setMon(c.a, c.b, was) ?: e.mon(c.a, c.b)?.let { if (monDiff(it, was).isNotEmpty()) tr("Part of it (such as healing) only goes back with UNDO ALL.") else null }
    }
}

@Composable
private fun ChangesPage(s: EditSaveState, orig: SaveEditor, onSave: () -> Unit, m: GbaTextMetrics) {
    s.version.let { } // the editor changed: read it again
    val e = s.editor
    val list = changes(e, orig).take(120)
    // The note and the rows stack in a Column: the list window is a Box, so loose they drew over each other.
    Column {
    GbaText(
        if (list.isEmpty()) tr("Nothing differs from the save now.") else tr("{0} changes. A on one puts it back as it was.", list.size),
        OptionColors.muted, OptionColors.mutedShadow, m, maxLines = 2, modifier = Modifier.padding(m.u * 4),
    )
    val rows = listOf(Opt(tk("SAVE THESE CHANGES")) { s.up(); onSave() }) + list.map { c ->
        Opt(c.label, c.value) {
            val why = undoOne(e, orig, c)
            if (why != null) s.say(tk("CAN'T PUT IT BACK"), why) else { s.version++; s.say(tk("CHANGES"), tr("Put back as it was")) }
        }
    }
    Rows(rows, m, labelWeight = 0.5f)
    }
}

// ---- sheets --------------------------------------------------------------------------------------------------------

/** A long pick-list (species, moves, items) with a search box over it. */
@Composable
private fun SearchPicker(
    title: String, options: List<Pair<Int, String>>, m: GbaTextMetrics, onDismiss: () -> Unit,
    detail: (Int) -> String? = { null }, note: String? = null, selected: Int = -1, onPick: (Int) -> Unit,
) {
    var query by remember { mutableStateOf("") }
    val shown = remember(query, options) { options.filter { query.isBlank() || it.second.contains(query.trim(), ignoreCase = true) } }
    OptionOverlay(onDismiss, Modifier.widthIn(max = 520.dp)) {
        Column {
            OptionTitleWindow(title, m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(m.u * 4)) {
                    note?.let { GbaText(tr(it), OptionColors.muted, OptionColors.mutedShadow, m, maxLines = 3); Spacer(Modifier.height(m.u * 3)) }
                    OptionTextField(query, { query = it }, m, placeholder = tk("SEARCH BY NAME"))
                    Spacer(Modifier.height(m.u * 4))
                    if (shown.isEmpty()) GbaText(tr("Nothing this game has goes by that name."), OptionColors.label, OptionColors.labelShadow, m)
                    LazyColumn(Modifier.heightIn(max = 380.dp)) {
                        items(shown, key = { it.first }) { (id, name) ->
                            OptionLine(name, detail(id) ?: if (id == selected) "◀" else null, id == selected, m, Modifier.fillMaxWidth(), height = m.rowHeight * 1.2f, onClick = { onPick(id) })
                        }
                    }
                }
            }
        }
    }
}

/** A name typed (NAME): up to [max] letters. */
@Composable
private fun TextPrompt(title: String, now: String, max: Int, m: GbaTextMetrics, onDismiss: () -> Unit, onDone: (String) -> Unit) {
    var text by remember { mutableStateOf(now) }
    OptionOverlay(onDismiss, Modifier.widthIn(max = 480.dp)) {
        Column {
            OptionTitleWindow(title, m, onBack = onDismiss)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(m.u * 4), verticalArrangement = Arrangement.spacedBy(m.u * 4)) {
                    OptionTextField(text, { text = it.take(max) }, m)
                    Row(horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                        OptionButton(tk("CANCEL"), m, onClick = onDismiss, modifier = Modifier.weight(1f))
                        OptionButton(tk("OK"), m, onClick = { onDone(text.trim()) }, emphasis = true, enabled = text.isNotBlank(), modifier = Modifier.weight(1f))
                    }
                }
            }
        }
    }
}

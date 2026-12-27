package com.pokedaisy.app

import android.content.ClipData
import android.content.ClipboardManager
import android.os.Bundle
import android.view.KeyEvent
import android.widget.Toast
import androidx.activity.result.contract.ActivityResultContracts
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.Box
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.data.save.Gen3SaveData
import com.pokedaisy.app.companion.data.save.Gen3SaveEditor
import com.pokedaisy.app.companion.data.save.Gen3SaveFile
import com.pokedaisy.app.companion.data.save.RomMonIcons
import com.pokedaisy.app.companion.data.save.TradeSide
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.AppBackdrop
import com.pokedaisy.app.companion.ui.CollectionScreen
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.MonIconLoader
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.companion.ui.PadFocus
import com.pokedaisy.app.companion.ui.PcBoxesScreen
import com.pokedaisy.app.companion.ui.PcBoxesState
import com.pokedaisy.app.companion.ui.TradeScreen
import com.pokedaisy.app.companion.ui.TradeState
import com.pokedaisy.app.companion.ui.rememberGbaTextMetrics
import com.pokedaisy.app.companion.ui.theme.AppTheme
import com.pokedaisy.app.n3ds.N3dsCart
import com.pokedaisy.app.n3ds.N3dsSaves
import com.pokedaisy.app.n3ds.Save3ds
import com.pokedaisy.app.n3ds.Save3dsOpen
import com.pokedaisy.app.n3ds.Save3dsScreen
import com.pokedaisy.app.n3ds.Save3dsState
import com.pokedaisy.app.saveedit.EditSaveScreen
import com.pokedaisy.app.saveedit.EditSaveState
import com.pokedaisy.app.saveedit.Presets
import com.pokedaisy.app.saveedit.SaveEdit
import com.pokedaisy.app.saveedit.SaveEditOpen
import com.pokedaisy.app.saveedit.SaveEditor
import java.io.File

/**
 * A game's SAVE EDITOR (its library menu, or TOOLS with the game picked first: [EXTRA_PICK]), and TRADE with another
 * game's save from there: the save files read and edited while the games are closed - the library is in front, so a
 * game's engine has stopped and written its save, and it reloads the file when it starts again. Reading and writing run
 * off the UI thread. TOOLS > TRADE SAVES opens the trade alone ([EXTRA_TRADE]): the two games picked, then the trade,
 * with no editor page before or after it (the user's call, 2026-11-03: it read as a page inside the editor).
 *
 * A GBA or DS game's save opens in the desktop's EDIT SAVE ([EditSaveScreen], its engine through [SaveEdit]), so both
 * apps edit a save the same way (the user's call, 2026-12-15: "Android and Windows save editor must be identical"). A
 * Gen 3 save the desktop's engine refuses still opens in PC BOXES, as before.
 */
class SaveEditorActivity : ComponentActivity() {

    /** A game's save as read: what the editor edits, and the bytes the file must still hold when it's written. */
    private class Opened(val rom: File, val name: String, val gameCode: String, val bytes: ByteArray, val file: Gen3SaveFile)

    private sealed class Page {
        object Loading : Page()
        /** A pick-list is up (the game, or the trade's two): the title alone behind it. */
        object Picking : Page()
        class Message(val text: String) : Page()
        class Ready(val state: PcBoxesState, val opened: Opened) : Page()
        /** EDIT SAVE ([EditSaveScreen]): [bytes] is the save file as read, [game] the game file its tables come from. */
        class ReadyEdit(val state: EditSaveState, val bytes: ByteArray, val save: File, val game: File) : Page()
        /** A 3DS game's save ([Save3dsEditor]); [bytes] is the file as read. */
        class Ready3ds(val state: Save3dsState, val bytes: ByteArray) : Page()
        class Trade(val state: TradeState, val a: Opened, val b: Opened) : Page()
        /** TOOLS > COLLECTION: every Pokemon in [games]' saves. */
        class Collection(val items: List<com.pokedaisy.app.companion.data.save.SaveCollection.Item>, val games: List<Pair<File, String>>) : Page()
    }

    private lateinit var prefs: Prefs
    private lateinit var rom: File
    private var gameName = ""
    private var page by mutableStateOf<Page>(Page.Loading)
    private var saving by mutableStateOf(false)
    /** TRADE's pick-list: the other games with a save it can read. */
    private var partners by mutableStateOf<List<Pair<File, String>>?>(null)
    /** TRADE SAVES: the first game's pick-list, before any game is open. */
    private var firstPick by mutableStateOf<List<Pair<File, String>>?>(null)
    /** TRADE SAVES (TOOLS): the trade alone - its first game is read for it, not opened in the editor. */
    private var tradeOnly = false
    /** TRADE SAVES' first game, read. */
    private var tradeFrom: Opened? = null
    /** SAVE EDITOR (TOOLS): the game's pick-list, before any game is open. */
    private var editPick by mutableStateOf<List<Pair<File, String>>?>(null)
    /** IMPORT SETS: the file of sets picked, copied in and read (EDIT SAVE > PRESETS). */
    private val pickSets = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        val ready = page as? Page.ReadyEdit ?: return@registerForActivityResult
        uri ?: return@registerForActivityResult
        val name = RomUris.sanitizeFileName(RomUris.displayName(this, uri) ?: "sets.txt")
        ready.state.run(tr("Reading the sets…"), {
            val dir = File(cacheDir, "presets-import").apply { deleteRecursively(); mkdirs() }
            val copy = File(dir, name)
            contentResolver.openInputStream(uri)?.use { input -> copy.outputStream().use { input.copyTo(it) } }
            Presets.import(copy, Presets.folder(filesDir)).also { dir.deleteRecursively() }
        }) { msg -> ready.state.version++; ready.state.say(tk("IMPORT SETS"), msg) }
    }
    /** TOOLS > COLLECTION: the list first; OPEN shows a game's save, and BACK from there comes back to the list. */
    private var collection: Page.Collection? = null
    /** COLLECTION's OPEN: the Pokemon (box, slot) EDIT SAVE opens on once the save is read. */
    private var openOn: Pair<Int, Int>? = null
    /** Icons per ROM path, once loaded (absent = none for that ROM). */
    private val icons = mutableStateMapOf<String, MonIconLoader>()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        prefs = Prefs(this)
        com.pokedaisy.app.companion.i18n.L10n.apply(prefs.appLanguage, null)
        val path = intent?.getStringExtra(EXTRA_ROM)
        tradeOnly = path == null && intent?.getBooleanExtra(EXTRA_TRADE, false) == true
        val pick = path == null && intent?.getBooleanExtra(EXTRA_PICK, false) == true
        val coll = path == null && intent?.getBooleanExtra(EXTRA_COLLECTION, false) == true
        if (path == null && !tradeOnly && !pick && !coll) { finish(); return }
        setContent { AppTheme { com.pokedaisy.app.companion.ui.CompactTextOnSmallWindows { pad.Host { Root() } } } }
        when {
            path != null -> openGame(File(path))
            tradeOnly -> pickFirst()
            coll -> gatherCollection()
            else -> pickToEdit()
        }
    }

    /** The D-pad: into a pop-up as it opens, onto a page's first row when nothing has the focus. */
    private val pad = PadFocus()

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        // A isn't here: Android sends it again as DPAD_CENTER when nothing takes it.
        val steers = when (event.keyCode) {
            KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT,
            KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER -> true
            else -> false
        }
        if (steers && event.action == KeyEvent.ACTION_DOWN) {
            // "Reading the save…" is up, with nothing on it to press: the page behind it stays out of reach.
            if ((page as? Page.ReadyEdit)?.state?.busy != null) return true
            if (pad.take()) return true
        }
        return super.dispatchKeyEvent(event)
    }

    /** SAVE EDITOR from TOOLS: which game's save to open. */
    private fun pickToEdit() {
        page = Page.Picking
        Thread {
            val list = readableGames(with3ds = true)
            runOnUiThread {
                if (list.isEmpty()) page = Page.Message(tr("SAVE EDITOR needs a game with a save it can read: FireRed, LeafGreen, Emerald, Ruby, Sapphire, or a 3DS game from X to Ultra Moon, saved once in the game."))
                else editPick = list
            }
        }.start()
    }

    /**
     * COLLECTION: every GBA or DS save the editor can read, opened read only, its party then each box's Pokemon taken
     * (Bad Eggs left out), the editor closed again. Off the UI thread.
     */
    private fun gatherCollection() {
        page = Page.Loading
        Thread {
            val games = readableGames().filter { !N3dsCart.isCartName(it.first) }
            val read = ArrayList<Pair<File, String>>()
            val items = ArrayList<com.pokedaisy.app.companion.data.save.SaveCollection.Item>()
            if (SaveEdit.available) for ((rom, name) in games) {
                if (RomIdentity.isGameBoy(rom)) continue
                val save = SavesLocation.saveFor(this, prefs, rom)
                val game = RomArchive.playable(rom, cacheDir) ?: continue
                val e = (runCatching { SaveEdit.open(save, game) }.getOrNull() as? SaveEditOpen.Ok)?.editor ?: continue
                val source = read.size
                read += rom to name
                runCatching {
                    val places = (0 until SaveEditor.PARTY_SLOTS).map { SaveEditor.PARTY to it } +
                        (0 until e.boxes).flatMap { b -> (0 until e.boxSlots).map { b to it } }
                    for ((box, slot) in places) {
                        val mon = e.mon(box, slot) ?: continue
                        if (mon.species <= 0) continue
                        val species = e.speciesNames.getOrNull(mon.species).orEmpty()
                        if (species.equals("BAD EGG", ignoreCase = true)) continue
                        items += com.pokedaisy.app.companion.data.save.SaveCollection.Item(
                            source, box, slot, mon.species, e.national(mon.species), mon.level, mon.shiny, mon.egg,
                            mon.nick, species,
                        )
                    }
                }
                e.close()
            }
            runOnUiThread {
                val c = Page.Collection(items, read)
                collection = c
                page = c
            }
        }.start()
    }

    /** COLLECTION's OPEN: [item]'s save in the editor, on that Pokemon. */
    private fun openFromCollection(item: com.pokedaisy.app.companion.data.save.SaveCollection.Item) {
        val c = collection ?: return
        val rom = c.games.getOrNull(item.source)?.first ?: return
        openOn = item.box to item.slot
        openGame(rom)
    }

    /** Leaving a page: COLLECTION's list again when it's under it, otherwise the activity closes. */
    private fun leave() {
        val c = collection
        if (c != null && page !== c) {
            (page as? Page.ReadyEdit)?.state?.editor?.close()
            gameName = ""
            page = c
        } else finish()
    }

    /** TRADE SAVES: [f]'s save read as the trade's first side, then the other game's pick-list. */
    private fun openTradeFrom(f: File) {
        rom = f
        gameName = GameTitles.label(this, prefs, rom)
        page = Page.Loading
        Thread {
            val o = open(f)
            runOnUiThread {
                if (o is Opened) { tradeFrom = o; page = Page.Picking; pickPartner() } else page = Page.Message(o as String)
            }
            loadIcons(f)
        }.start()
    }

    /** The trade's two saves read again (after it was saved): further trades start from the files as written. */
    private fun reopenTrade(aRom: File, bRom: File) {
        page = Page.Loading
        Thread {
            val a = open(aRom)
            val b = open(bRom)
            runOnUiThread {
                page = if (a is Opened && b is Opened) {
                    tradeFrom = a
                    Page.Trade(TradeState(TradeSide(a.name, Gen3SaveEditor(a.file), a.gameCode), TradeSide(b.name, Gen3SaveEditor(b.file), b.gameCode)), a, b)
                } else Page.Message((a as? String) ?: (b as String))
            }
        }.start()
    }

    /** Off the trade: TRADE SAVES' is the trade alone, so it leaves; a game's editor goes back to that game. */
    private fun leaveTrade() {
        if (tradeOnly) finish() else load()
    }

    private fun openGame(f: File) {
        rom = f
        gameName = GameTitles.label(this, prefs, rom)
        load()
    }

    /** The library's games with a save the editor can read ([with3ds]: 3DS games' too; TRADE is Gen 3's alone). Blocking. */
    private fun readableGames(except: File? = null, with3ds: Boolean = false): List<Pair<File, String>> =
        RomFolder.libraryRoms(this, prefs)
            .filter {
                it.absolutePath != except?.absolutePath && SavesLocation.saveFor(this, prefs, it).isFile &&
                    (if (N3dsCart.isCartName(it)) with3ds && Save3ds.editable(it)
                    else SaveFileEdits.formatFor(it) != null || (with3ds && SaveEdit.available && !RomIdentity.isGameBoy(it)))
            }
            .map { it to GameTitles.label(this, prefs, it) }

    /** TRADE SAVES: which game to trade from (then [pickPartner] for the other). */
    private fun pickFirst() {
        page = Page.Picking
        Thread {
            val list = readableGames()
            runOnUiThread {
                if (list.size < 2) page = Page.Message(tr("TRADE SAVES needs two games with a save it can read: FireRed, LeafGreen, Emerald, Ruby or Sapphire, saved once in the game."))
                else firstPick = list
            }
        }.start()
    }

    override fun onResume() {
        super.onResume()
        OptionColors.inGame = false
    }

    private fun load() {
        (page as? Page.ReadyEdit)?.state?.editor?.close()
        page = Page.Loading
        if (N3dsCart.isCartName(rom)) { load3ds(); return }
        Thread {
            val next = openEdit(rom) ?: when (val o = open(rom)) {
                is Opened -> Page.Ready(PcBoxesState(Gen3SaveEditor(o.file)), o)
                else -> Page.Message(o as String)
            }
            runOnUiThread {
                openOn?.let { (box, slot) ->
                    (next as? Page.ReadyEdit)?.state?.let { st ->
                        st.editor.mon(box, slot)?.let { mon -> st.draft = mon; st.was = mon; st.open(EditSaveState.Page.Mon(box, slot, -1)) }
                    }
                }
                openOn = null
                page = next
            }
            loadIcons(rom)
            // PRESETS' sets read once, off the UI thread, before a Pokemon asks for them.
            Presets.all(Presets.folder(filesDir))
        }.start()
    }

    /**
     * [rom]'s save in EDIT SAVE, or why not: null when the desktop's engine refuses it and the old Gen 3 editor reads the
     * game (PC BOXES then opens). Blocking.
     */
    private fun openEdit(rom: File): Page? {
        if (!SaveEdit.available || RomIdentity.isGameBoy(rom)) return null
        val save = SavesLocation.saveFor(this, prefs, rom)
        if (!save.isFile) return Page.Message(tr("No save yet - save once in the game first."))
        val game = RomArchive.playable(rom, cacheDir) ?: return Page.Message(tr("Can't read the game file {0}", rom.name))
        val bytes = runCatching { save.readBytes() }.getOrNull() ?: return Page.Message(tr("Can't read the save {0}", save.path))
        return when (val o = SaveEdit.open(save, game)) {
            is SaveEditOpen.Ok -> Page.ReadyEdit(EditSaveState(o.editor, Presets.folder(filesDir), host(save, game)), bytes, save, game)
            is SaveEditOpen.Refused -> if (SaveFileEdits.formatFor(rom) != null) null else Page.Message(o.reason)
        }
    }

    /** EDIT SAVE's ties to the app: [save] read again for CHANGES, and the clipboard (PASTE SET, COPY AS SHOWDOWN). */
    private fun host(save: File, game: File) = object : EditSaveState.Host {
        override fun reopen(): SaveEditor? = (SaveEdit.open(save, game) as? SaveEditOpen.Ok)?.editor
        override fun clipboard(): String? =
            (getSystemService(CLIPBOARD_SERVICE) as? ClipboardManager)?.primaryClip?.takeIf { it.itemCount > 0 }?.getItemAt(0)?.coerceToText(this@SaveEditorActivity)?.toString()
        override fun copy(text: String) {
            (getSystemService(CLIPBOARD_SERVICE) as? ClipboardManager)?.setPrimaryClip(ClipData.newPlainText("Showdown", text))
        }
    }

    /** EDIT SAVE's SAVE THESE CHANGES: the save built by the desktop's engine, written the app's checked way. */
    private fun saveEdit(ready: Page.ReadyEdit) {
        if (saving) return
        saving = true
        Thread {
            val e = ready.state.editor
            val result = runCatching {
                SaveFileEdits.commitEdit(this, prefs, rom, ready.bytes, e.build()) { e.verify(it) }
            }.getOrElse { SaveFileEdits.Result.Failed(it.message ?: it.toString()) }
            runOnUiThread { saved(result) }
        }.start()
    }

    /** A 3DS game's save, read with its cart's tables (the desktop's editor, [Save3ds]). */
    private fun load3ds() {
        (page as? Page.Ready3ds)?.state?.editor?.close()
        Thread {
            val next = runCatching { open3ds(rom) }.getOrElse { Page.Message(it.message ?: it.toString()) }
            runOnUiThread { page = next }
        }.start()
    }

    /** [rom]'s save in the 3DS editor, or why not. Blocking. */
    private fun open3ds(rom: File): Page {
        val header = N3dsCart.header(rom)
        if (header != null && !header.decrypted) return Page.Message(tr("This 3DS game is encrypted. Ropeaway plays decrypted dumps only."))
        if (header == null || !Save3ds.editable(rom))
            return Page.Message(tr("The save editor reads X, Y, Omega Ruby, Alpha Sapphire, Sun, Moon, Ultra Sun and Ultra Moon saves (and hacks that keep their save). This game's isn't one."))
        // A game that didn't hand its save back yet (it's open, or was stopped): its own copy may be newer.
        if (N3dsSaves.pending(N3dsSaves.root(this), header.titleId) != null)
            return Page.Message(tr("This game's save is still with the game: start it and leave it from its menu once, then edit the save."))
        val save = SavesLocation.saveFor(this, prefs, rom)
        if (!save.isFile) return Page.Message(tr("No save yet - save once in the game first."))
        val bytes = runCatching { save.readBytes() }.getOrNull() ?: return Page.Message(tr("Can't read the save {0}", save.path))
        return when (val o = Save3ds.open(bytes, rom)) {
            is Save3dsOpen.Ok -> Page.Ready3ds(Save3dsState(o.editor), bytes)
            is Save3dsOpen.Refused -> Page.Message(o.reason)
        }
    }

    private fun save3ds(ready: Page.Ready3ds) {
        if (saving) return
        saving = true
        Thread {
            val result = runCatching {
                val edited = ready.state.editor.build()
                SaveFileEdits.commit3ds(this, prefs, rom, ready.bytes, edited) { ready.state.editor.verify(it) }
            }.getOrElse { SaveFileEdits.Result.Failed(it.message ?: it.toString()) }
            runOnUiThread { saved(result) }
        }.start()
    }

    override fun onDestroy() {
        (page as? Page.Ready3ds)?.state?.editor?.close()
        (page as? Page.ReadyEdit)?.state?.editor?.close()
        super.onDestroy()
    }

    /** [rom]'s save as an [Opened], or why there's none (a String). Blocking. */
    private fun open(rom: File): Any {
        val format = SaveFileEdits.formatFor(rom)
            ?: return tr("The save editor reads FireRed, LeafGreen, Emerald, Ruby and Sapphire saves (and builds that keep their save layout). This game's isn't one yet.")
        val save = SavesLocation.saveFor(this, prefs, rom)
        if (!save.isFile) return tr("No save yet - save once in the game first.")
        val bytes = runCatching { save.readBytes() }.getOrNull() ?: return tr("Can't read the save {0}", save.path)
        return when (val parsed = Gen3SaveFile.parse(bytes, format)) {
            is Gen3SaveFile.Parsed.Failed -> parsed.reason
            is Gen3SaveFile.Parsed.Ok -> {
                val why = Gen3SaveData(parsed.save).mismatch()
                if (why != null) tr("This save doesn't look like a {0} save ({1}), so it's left alone.", format.label, why)
                else Opened(rom, GameTitles.label(this, prefs, rom), RomIdentity.gameCode(rom).orEmpty(), bytes, parsed.save)
            }
        }
    }

    /** [rom]'s party icons from the ROM file, when it's one whose icon tables are known. Blocking; once per ROM. */
    private fun loadIcons(rom: File) {
        if (rom.absolutePath in icons) return
        val tables = RomMonIcons.tablesFor(RomIdentity.sha1(rom), RomIdentity.gameCode(rom), RomIdentity.revision(rom)) ?: return
        val file = RomArchive.playable(rom, cacheDir) ?: rom
        val source = RomMonIcons.open(file, tables) ?: return
        runOnUiThread { icons[rom.absolutePath] = MonIconLoader { source.get(it) } }
    }

    private fun save(ready: Page.Ready) {
        if (saving) return
        saving = true
        Thread {
            val result = runCatching {
                SaveFileEdits.commit(this, prefs, rom, ready.opened.bytes, ready.state.editor.build())
            }.getOrElse { SaveFileEdits.Result.Failed(it.message ?: it.toString()) }
            runOnUiThread { saved(result) }
        }.start()
    }

    private fun saveTrade(t: Page.Trade) {
        if (saving) return
        saving = true
        Thread {
            val result = runCatching {
                SaveFileEdits.commitBoth(
                    this, prefs,
                    SaveFileEdits.Edit(t.a.rom, t.a.bytes, t.state.a.editor.build()),
                    SaveFileEdits.Edit(t.b.rom, t.b.bytes, t.state.b.editor.build()),
                )
            }.getOrElse { SaveFileEdits.Result.Failed(it.message ?: it.toString()) }
            runOnUiThread { saved(result) }
        }.start()
    }

    private fun saved(result: SaveFileEdits.Result) {
        saving = false
        when (result) {
            is SaveFileEdits.Result.Written -> {
                Toast.makeText(this, tr("Saved. The previous save is in {0}", result.backup.parentFile?.name ?: SaveBackups.DIR_NAME), Toast.LENGTH_LONG).show()
                // Further edits start from the files as written.
                val t = page as? Page.Trade
                if (tradeOnly && t != null) reopenTrade(t.a.rom, t.b.rom) else load()
            }
            is SaveFileEdits.Result.Failed -> Toast.makeText(this, result.reason, Toast.LENGTH_LONG).show()
        }
    }

    /** TRADE: the library's other games whose saves the editor can read. */
    private fun pickPartner() {
        Thread {
            val list = readableGames(except = rom)
            runOnUiThread {
                if (list.isEmpty()) Toast.makeText(this, tr("No other game here has a save the save editor can read"), Toast.LENGTH_LONG).show()
                else partners = list
            }
        }.start()
    }

    private fun startTrade(partner: File) {
        val before = page
        val known = tradeFrom ?: (before as? Page.Ready)?.opened
        if (known == null && before !is Page.ReadyEdit) return
        page = Page.Loading
        Thread {
            // From EDIT SAVE (nothing changed there: TRADE is off until it's saved): the save read as the trade's side.
            val a = known ?: (open(rom) as? Opened)
            val next = if (a == null) null.also { runOnUiThread { Toast.makeText(this, tr("No other game here has a save the save editor can read"), Toast.LENGTH_LONG).show() } }
            else when (val o = open(partner)) {
                is Opened -> {
                    Page.Trade(TradeState(TradeSide(a.name, Gen3SaveEditor(a.file), a.gameCode), TradeSide(o.name, Gen3SaveEditor(o.file), o.gameCode)), a, o)
                }
                else -> null.also { runOnUiThread { Toast.makeText(this, o as String, Toast.LENGTH_LONG).show() } }
            }
            runOnUiThread {
                // An unreadable partner: TRADE SAVES asks again, the editor goes back to its game.
                if (next != null) page = next else if (tradeOnly) { page = Page.Picking; pickPartner() } else page = before
            }
            loadIcons(partner)
        }.start()
    }

    @Composable
    private fun Root() {
        val m = rememberGbaTextMetrics()
        when (val p = page) {
            is Page.Ready -> {
                val s = p.state
                // BACK closes what's open first: a pick-list or amount, a confirm, then a pending MOVE, then asks before dropping edits.
                BackHandler {
                    when {
                        s.editing != null -> s.editing = null
                        s.confirmSave -> s.confirmSave = false
                        s.confirmDiscard -> s.confirmDiscard = false
                        s.moving != null -> s.moving = null
                        s.changed -> s.confirmDiscard = true
                        else -> finish()
                    }
                }
                PcBoxesScreen(
                    s, gameName, m, onBack = { finish() }, onSave = { save(p) }, saving = saving,
                    icons = icons[rom.absolutePath], onTrade = { pickPartner() },
                )
            }
            is Page.Trade -> {
                val s = p.state
                BackHandler {
                    when {
                        s.evolving != null -> s.evolving = null
                        s.confirmSave -> s.confirmSave = false
                        s.confirmDiscard -> s.confirmDiscard = false
                        s.changed -> s.confirmDiscard = true
                        else -> leaveTrade()
                    }
                }
                TradeScreen(
                    s, m, onBack = { leaveTrade() }, onSave = { saveTrade(p) }, saving = saving,
                    iconsA = icons[p.a.rom.absolutePath], iconsB = icons[p.b.rom.absolutePath],
                )
            }
            is Page.ReadyEdit -> EditSaveScreen(
                p.state, gameName, m, saving, onSave = { saveEdit(p) }, onUndoAll = { load() }, onLeave = { leave() },
                onImportSets = { pickSets.launch(arrayOf("*/*")) },
                onTrade = if (p.state.editor.generation == 3 && SaveFileEdits.formatFor(rom) != null) ({ pickPartner() }) else null,
            )
            is Page.Ready3ds -> Save3dsScreen(
                p.state, gameName, m, saving, onSave = { save3ds(p) }, onLeave = { finish() },
                onRefused = { Toast.makeText(this, it, Toast.LENGTH_LONG).show() },
            )
            is Page.Collection -> {
                BackHandler { finish() }
                Box(Modifier.fillMaxSize()) {
                    AppBackdrop()
                    CollectionScreen(p.items, p.games.map { it.second }, m, onBack = { finish() }, onOpen = { openFromCollection(it) }, modifier = Modifier.padding(16.dp))
                }
            }
            Page.Loading -> MessagePage(if (collection == null && intent?.getBooleanExtra(EXTRA_COLLECTION, false) == true) tr("Reading your saves…") else tr("Reading the save…"), m)
            Page.Picking -> MessagePage("", m)
            is Page.Message -> MessagePage(p.text, m)
        }
        firstPick?.let { list ->
            OptionSelector(
                tk("TRADE FROM"), list.indices.toList(), -1, { list[it].second }, m,
                onPick = { firstPick = null; openTradeFrom(list[it].first) },
                onDismiss = { finish() },
            )
        }
        editPick?.let { list ->
            OptionSelector(
                tk("PICK A GAME"), list.indices.toList(), -1, { list[it].second }, m,
                onPick = { editPick = null; openGame(list[it].first) },
                onDismiss = { finish() },
            )
        }
        // The trade's other game: from TRADE SAVES BACK picks the first one again; in the editor it just closes.
        partners?.let { list ->
            OptionSelector(
                tk("TRADE WITH"), list.indices.toList(), -1, { list[it].second }, m,
                onPick = { partners = null; startTrade(list[it].first) },
                onDismiss = { partners = null; if (tradeOnly) { tradeFrom = null; pickFirst() } },
            )
        }
    }

    @Composable
    private fun MessagePage(text: String, m: com.pokedaisy.app.companion.ui.GbaTextMetrics) {
        BackHandler { leave() }
        Box(Modifier.fillMaxSize()) {
            AppBackdrop()
            Column(Modifier.fillMaxSize().padding(16.dp)) {
                OptionTitleWindow(if (tradeOnly) tk("TRADE SAVES") else tk("SAVE EDITOR"), m, trailing = gameName, onBack = { leave() })
                Spacer(Modifier.height(m.u * 4))
                // A pick-list over it (Picking): the title alone.
                if (text.isNotEmpty()) OptionListWindow(m, Modifier.fillMaxWidth()) {
                    GbaText(text, OptionColors.label, OptionColors.labelShadow, m, maxLines = Int.MAX_VALUE, modifier = Modifier.padding(m.u * 4))
                }
            }
        }
    }

    companion object {
        const val EXTRA_ROM = "rom"
        /** TOOLS > TRADE SAVES: no [EXTRA_ROM], the two games picked first, then the trade alone. */
        const val EXTRA_TRADE = "trade"
        /** TOOLS > SAVE EDITOR: no [EXTRA_ROM], the game picked first. */
        const val EXTRA_PICK = "pick"
        /** TOOLS > COLLECTION: every Pokemon in the saves the editor reads, then a save opened from the list. */
        const val EXTRA_COLLECTION = "collection"
    }
}

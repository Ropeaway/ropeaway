package com.pokedaisy.app

import com.pokedaisy.app.companion.ui.produceKeyedState
import androidx.compose.foundation.lazy.grid.itemsIndexed as gridItemsIndexed
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.lazy.grid.rememberLazyGridState
import androidx.compose.ui.focus.focusProperties
import androidx.compose.ui.input.key.key
import androidx.compose.ui.input.key.Key
import kotlinx.coroutines.launch
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.foundation.relocation.bringIntoViewRequester
import androidx.compose.foundation.relocation.BringIntoViewRequester
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.ui.layout.layout
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.unit.DpSize
import android.content.Intent
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.net.Uri
import android.os.Bundle
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image as CoverImage
import androidx.compose.foundation.background
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.gestures.animateScrollBy
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.runtime.SideEffect
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items as gridItems
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.HelpOutline
import androidx.compose.material.icons.automirrored.filled.Sort
import androidx.compose.material.icons.automirrored.filled.ViewList
import androidx.compose.material.icons.filled.Add
import androidx.compose.material.icons.filled.Code
import androidx.compose.material.icons.filled.Delete
import androidx.compose.material.icons.filled.Flag
import androidx.compose.material.icons.filled.Edit
import androidx.compose.material.icons.filled.GridView
import androidx.compose.material.icons.filled.Link
import androidx.compose.material.icons.filled.History
import androidx.compose.material.icons.filled.Star
import androidx.compose.material.icons.filled.StarBorder
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.material.icons.filled.FileOpen
import androidx.compose.material.icons.filled.Folder
import androidx.compose.material.icons.filled.FolderOff
import androidx.compose.material.icons.filled.Image
import androidx.compose.material.icons.filled.Info
import androidx.compose.material.icons.filled.Inventory2
import androidx.compose.material.icons.filled.MoreVert
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material.icons.filled.Save
import androidx.compose.material.icons.filled.Search
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material.icons.filled.VideogameAsset
import androidx.compose.material.icons.filled.Home
import androidx.compose.material.icons.filled.VisibilityOff
import androidx.compose.material.icons.filled.SwapHoriz
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.composed
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.KeyCapture
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.LOGO_PALETTE
import com.pokedaisy.app.companion.ui.LOGO_ROWS
import com.pokedaisy.app.companion.ui.PixelArt
import com.pokedaisy.app.companion.ui.AppBackdrop
import com.pokedaisy.app.companion.ui.BackdropText
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.OptionBadge
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionConfirm
import com.pokedaisy.app.companion.ui.OptionLine
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionOverlay
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.ui.OptionTextField
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.companion.ui.drawLayeredFrame
import com.pokedaisy.app.companion.ui.rememberGbaTextMetrics
import com.pokedaisy.app.companion.ui.theme.AppTheme
import com.pokedaisy.app.companion.ui.theme.gbaFocusRing
import com.pokedaisy.app.companion.ui.theme.windowOn
import java.io.File
import com.pokedaisy.app.companion.ui.PixelRoundedShape

/** Square ratio matching SteamGridDB's icons (not its portrait "grid" box
 * art — those looked wrong stretched/cropped into a list row, and icons are
 * both simpler to fetch and a better fit for a compact list/grid of ROMs
 * anyway) — every cover, fetched or manually picked, is normalized to this. */
private const val ICON_ASPECT = com.pokedaisy.app.companion.ui.look.COVER_ASPECT

/** HOME's ORIGINALS looks ([Prefs.originalsLook]), as the desktop's. */
private val ORIGINALS_LOOKS = listOf("Plain", "By generation", "Complete")

/** PLAY ORDER's phase colours, first to last (warming up to the finale), as the desktop's HOME_PHASE_TINTS. */
private val PHASE_TINTS = listOf(0xFF3F6E8C, 0xFF3F7A63, 0xFF6A5BC9, 0xFF9A4F86, 0xFFB8693D, 0xFFC9963F, 0xFF6A5E50).map { Color(it) }

/**
 * Launcher screen: pick a ROM to play, or import one. ROMs live in
 * `Android/data/<pkg>/files/roms/`; a save + savestates folder is keyed per ROM
 * by CRC32, so importing/removing ROMs never disturbs progress.
 */
open class LibraryActivity : ComponentActivity() {

    private lateinit var prefs: Prefs
    private lateinit var romsDir: File
    private lateinit var coversDir: File

    private val importRom = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        uri?.let { startImport(it, play = false) }
    }

    /** PATCH A ROM: a .bps, .ups or .ips applied to a ROM the library has (internal for ui-preview). */
    internal val patcher by lazy {
        RomPatchFlow(this) { out ->
            generateAutoCoverAsync(out)
            identifyGames()
            bump()
        }
    }
    /** SETTINGS opened as the rail's / bar's tab: its own GAMES / TOOLS come back here as the place to show. */
    private val settingsTab = registerForActivityResult(ActivityResultContracts.StartActivityForResult()) { r ->
        when (r.data?.getStringExtra(SettingsActivity.EXTRA_SECTION)) {
            com.pokedaisy.app.companion.ui.LibrarySection.TOOLS.name -> { toolsOpen = true; launcher.toolCursor = 0 }
            com.pokedaisy.app.companion.ui.LibrarySection.GAMES.name -> toolsOpen = false
        }
    }

    private val pickPatch = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        uri?.let { patcher.start(it) }
    }

    /** TOOLS > PLAY ORDERS ([PlayOrdersFlow]): its picked file's text read here. Internal for ui-preview. */
    internal val playOrders: PlayOrdersFlow by lazy {
        PlayOrdersFlow(this, { playOrderGames() }, { pickPlayOrder.launch(arrayOf("text/*", "application/octet-stream", "*/*")) },
            { text -> sharePlayOrderPrompt(text) }) { revision++ }
    }

    /** Hands MAKE A PLAY ORDER's prompt to any app that takes text (an AI chat app, notes, mail). */
    private fun sharePlayOrderPrompt(text: String) {
        val send = Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, text)
        runCatching { startActivity(Intent.createChooser(send, tr("Send the prompt to an AI chat"))) }
    }
    private val pickPlayOrder = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri == null) return@registerForActivityResult
        val text = runCatching {
            contentResolver.openInputStream(uri)?.use { it.readBytes().takeIf { b -> b.size <= 2 shl 20 }?.toString(Charsets.UTF_8) }
        }.getOrNull()
        if (text == null) Toast.makeText(this, tr("Couldn't read that file"), Toast.LENGTH_LONG).show()
        playOrders.fileRead(text)
    }

    /** The library's games as MAKE A PLAY ORDER's prompt lists them, each with the plain names it goes by. */
    private fun playOrderGames(): List<Pair<PlayOrders.Listed, List<String>>> = listRoms().map { rom ->
        val label = romLabel(rom)
        val info = com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(label)
        val system = when (platformOf(rom)) {
            RomCategory.GB -> "GB"; RomCategory.GBC -> "GBC"; RomCategory.NDS -> "DS"; RomCategory.N3DS -> "3DS"
            RomCategory.SWITCH -> "Switch"; RomCategory.PC -> "PC"; RomCategory.ANDROID -> "Android"; RomCategory.STREAM -> "PC"; RomCategory.CLOUD -> "GeForce NOW"; else -> "GBA"
        }
        val kind = when { system == "PC" -> "fan game"; GameTitles.category(this, rom) == RomCategory.HACK -> "romhack"; else -> "" }
        PlayOrders.listed(label, system, kind, info) to PlayOrders.keys(label, info)
    }

    /** LOAD SAVE: the save file picked for a game, waiting on its confirm (internal for ui-preview). */
    internal class PendingSaveLoad(val rom: File, val bytes: ByteArray, val fileName: String, val fixed: List<String> = emptyList())
    /** IMPORT SAVES: the saves other emulators made, each matched to a game and judged ([SaveImport]); [rom] null for
     * every game (TOOLS), else the one game's (its menu). Internal for ui-preview. */
    internal class ImportPick(val rom: File?, val rows: List<SaveImport.Judged>, val noAccess: Boolean = false)
    internal var importPick by mutableStateOf<ImportPick?>(null)
    /** The saves picked in IMPORT SAVES, waiting on their confirm (more than one: IMPORT ALL NEW). */
    internal var importConfirm by mutableStateOf<List<SaveImport.Judged>?>(null)
    internal var saveLoad by mutableStateOf<PendingSaveLoad?>(null)
    private var saveTarget: File? = null
    /** SAVE SLOTS: [rom]'s three slots, each a line ([slotLabel]), and the one picked waiting on its confirm. */
    internal class SlotPick(val rom: File, val labels: List<String>, val empty: List<Boolean>, val active: Int)
    internal var slotPick by mutableStateOf<SlotPick?>(null)
    internal class SlotSwitch(val rom: File, val to: Int, val empty: Boolean)
    /** A slot tapped in SAVE SLOTS (or on HOME's card): what to do with it (PLAY, UPLOAD A SAVE FILE, MOVE). */
    internal class SlotAct(val pick: SlotPick, val n: Int)
    internal var slotAct by mutableStateOf<SlotAct?>(null)
    /** MOVE TO ANOTHER SLOT's question: which slot [SlotAct.n] trades places with. */
    internal var slotMove by mutableStateOf<SlotAct?>(null)
    /** UPLOAD A SAVE FILE's slot while the file picker is up (null: the game's IMPORT SAVE). */
    private var saveSlotTarget: Int? = null
    internal var slotSwitch by mutableStateOf<SlotSwitch?>(null)
    /** SYNC FOLDER: the game being started, its save and what [SaveSync.check] found, waiting on USE SYNCED SAVE /
     * KEEP THIS ONE / LATER. */
    internal class SyncAsk(val rom: File, val save: File, val check: SaveSync.Check)
    internal var syncAsk by mutableStateOf<SyncAsk?>(null)
    /** RESTORE BACKUP: [rom]'s save backups to pick one from, newest first. */
    internal class BackupPick(val rom: File, val files: List<File>)
    internal var backupPick by mutableStateOf<BackupPick?>(null)
    private val pickSaveFile = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        val rom = saveTarget
        val slot = saveSlotTarget
        saveTarget = null
        saveSlotTarget = null
        if (uri != null && rom != null) readPickedSave(rom, uri, slot)
    }

    /** The GitHub update check / offer (internal for the ui-preview harness). */
    internal val updates by lazy { AppUpdateFlow(this) }
    /** The Switch add-on's first install, and the game that asked for it: played once the add-on is there. */
    internal val switchInstall by lazy { AppUpdateFlow(this, UpdateTarget.SWITCH_ADD_ON) }
    private var switchWaiting: File? = null

    /** INFO's modal while non-null (internal for the ui-preview harness). */
    internal var gameInfo by mutableStateOf<GameInfo?>(null)

    /** First-time setup over the library while non-null (internal for the ui-preview harness). */
    internal var setup by mutableStateOf<SetupState?>(null)

    /** The one-time "send crash reports?" ask (CrashReports.shouldAsk) is up. Internal for ui-preview. */
    internal var crashAsk by mutableStateOf(false)
    private val pickRomsFolder = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        pickedFolder(uri)?.let(::linkRomsFolder)
    }
    private val pickSavesFolder = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        pickedFolder(uri)?.let { useSavesFolder(false, it) }
    }

    /** SAVE FOLDER's game, while its folder picker is up. */
    private var saveFolderTarget: File? = null
    private val pickGameSaveFolder = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        val rom = saveFolderTarget ?: return@registerForActivityResult
        saveFolderTarget = null
        pickedFolder(uri)?.let { setGameSaveFolder(rom, it) }
    }

    /** PLAYER: FULLDEX: the game handed to the player's own FullDex app and its save hand-off, till FullDex hands back. */
    private var fullDexGame: Pair<File, FullDexPlayer.HandOff>? = null
    private val playInFullDex = registerForActivityResult(ActivityResultContracts.StartActivityForResult()) {
        val (rom, h) = fullDexGame ?: return@registerForActivityResult
        fullDexGame = null
        val msg = when (FullDexPlayer.handBack(h)) {
            FullDexPlayer.Out.COPIED -> tr("Your save from FullDex is back in {0}. The old one is in its backups", romLabel(rom))
            FullDexPlayer.Out.BOTH_CHANGED -> tr("Both saves changed, so neither was written. FullDex's is in the backups")
            FullDexPlayer.Out.TOO_SMALL, FullDexPlayer.Out.FAILED -> tr("FullDex's save couldn't be brought back. Yours is unchanged")
            FullDexPlayer.Out.NONE -> null
        }
        msg?.let { Toast.makeText(this, it, Toast.LENGTH_LONG).show() }
    }

    /** FULLDEX SAVES FOLDER: where the player's FullDex keeps its saves (its Settings > Saves Folder). */
    private val pickFullDexSaves = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        pickedFolder(uri)?.let {
            prefs.fullDexSavesDir = it
            Toast.makeText(this, tr("Saves now go over to FullDex and back"), Toast.LENGTH_LONG).show()
        }
    }

    /** A copied ROM the second screen can't read, waiting on the "add anyway?"
     * confirm - still in [importDir], not the library. Internal for the
     * ui-preview harness. */
    internal class PendingImport(val tmp: File, val name: String, val sourcePath: String?, val play: Boolean)
    internal var pendingImport by mutableStateOf<PendingImport?>(null)
    private lateinit var importDir: File

    // "Set Cover" picker — GetContent (not OpenDocument) since any image source
    // (gallery, Files, a saved screenshot of a fan cover) should work, and this
    // is a one-shot read (copied into our own cover file immediately), not a
    // persistent content:// reference that needs OpenDocument's URI permission.
    private var pendingCoverTarget: File? = null
    private val pickCoverImage = registerForActivityResult(ActivityResultContracts.GetContent()) { uri ->
        val rom = pendingCoverTarget
        pendingCoverTarget = null
        if (uri != null && rom != null) setManualCover(rom, uri)
        bump()
    }

    /** PLAYER: NATIVE 3DS: the game whose built library ([com.pokedaisy.app.native3ds.Native3ds.libraryFile]) is being
     * picked, from a PC's build; copied into the app's files, checked to be a phone's (arm64) library. */
    private var native3dsTarget: File? = null
    private val pickNative3dsGame = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        val rom = native3dsTarget
        native3dsTarget = null
        if (uri != null && rom != null) keepNative3dsGame(rom, uri)
    }

    private var revision by mutableStateOf(0)

    /** Why the 3DS player didn't start on this device last time ([n3dsProblem]), read as the library resumes. */
    private var n3dsHealth by mutableStateOf<com.pokedaisy.app.n3ds.N3dsHealth.Problem?>(null)

    /** What a library card shows that costs file IO - its name (a size / date check of the ROM), whether it has a save
     * (a look in every saves folder), NEW, a cover - worked out once per game per [revision]. A lazy list or grid
     * composes a card again each time it scrolls back into view, and doing this there on the UI thread made the grid
     * stutter (a quarter of its frames late on the Thor, the ROMs on its SD card). Main thread only. */
    private class CardFacts(
        val label: String, val hasSave: Boolean, val isNew: Boolean, val hasCover: Boolean,
        /** What kind of game it is (GameTitles.category), for the cover when there is no art; null until identified. */
        val category: RomCategory?,
    )
    private val cardFacts = HashMap<String, CardFacts>()
    private var cardFactsRevision = -1

    private fun factsFor(rom: File): CardFacts {
        if (cardFactsRevision != revision) {
            cardFacts.clear()
            cardFactsRevision = revision
        }
        return cardFacts.getOrPut(rom.absolutePath) {
            CardFacts(
                label = romLabel(rom),
                hasSave = SavesLocation.saveFor(this, prefs, rom).exists(),
                isNew = RomAdded.isNew(this, rom),
                hasCover = shownCover(rom).let { it.isFile && it.length() > 0 },
                category = GameTitles.category(this, rom),
            )
        }
    }

    /** Decoded covers, by path and [revision]: decoded off the UI thread once, not each time a card comes back. */
    private val coverBitmaps = object : android.util.LruCache<String, androidx.compose.ui.graphics.ImageBitmap>(COVER_CACHE_BYTES) {
        override fun sizeOf(key: String, value: androidx.compose.ui.graphics.ImageBitmap) = value.width * value.height * 4
    }

    private fun bump() {
        unsupportedRoms = RomFolder.unsupported(this)
        partialRoms = RomFolder.partial(this)
        skippedRoms = RomFolder.skipped(this)
        fanDirs = RomFolder.fanGameDirs(this)
        switchRoms = RomFolder.switchGames(this)
        linkedRoms = linkedGameFiles().map { it.absolutePath }.toSet()
        revision++
        if (launcherOn) refreshLauncherGames()
    }

    /** ROMs the second screen can't read, per [RomFolder]'s cache: their NOT SUPPORTED tag (internal for ui-preview). */
    internal var unsupportedRoms by mutableStateOf(emptySet<String>())

    /** ROMs read through a PARTIAL best-effort match: their PARTIALLY SUPPORTED tag (internal for ui-preview). */
    internal var partialRoms by mutableStateOf(emptySet<String>())

    /** The linked folders' 3DS carts that can't play here, and why ([RomFolder.Skip]): their tag, and a tap says why
     * (internal for ui-preview). */
    internal var skippedRoms by mutableStateOf(emptyMap<String, RomFolder.Skipped>())

    /** The fan games' folders the library lists ([FanGameFolder]): FAN GAMES' player plays them where they are
     * (internal for ui-preview). */
    internal var fanDirs by mutableStateOf(emptySet<String>())

    /** The Switch games the library lists ([SwitchGames]): played in the player's own Peanuts Native app (internal for
     * ui-preview). */
    internal var switchRoms by mutableStateOf(emptySet<String>())

    /** The games Home lists that live in another app ([LinkedGames]: Android games), by path (internal for ui-preview). */
    internal var linkedRoms by mutableStateOf(emptySet<String>())

    /** The link files Home lists: ANDROID GAMES on ([Prefs.androidGames]), minus the hidden ones. One folder listing. */
    private fun linkedGameFiles(): List<File> {
        val hidden = prefs.hiddenRoms
        return LinkedGames.files(filesDir).filter { f ->
            f.absolutePath !in hidden && LinkedGames.read(f)?.let { it.kind != LinkedGames.Kind.ANDROID || prefs.androidGames } == true
        }
    }

    /** [rom] is a game on the player's PC, streamed with Artemis. */
    private fun isPcLink(rom: File) = rom.absolutePath in linkedRoms && LinkedGames.read(rom)?.kind == LinkedGames.Kind.PC

    /** What a link on Home is: ANDROID, STREAM (a PC game) or CLOUD (GeForce NOW, from a pinned shortcut). */
    private fun linkCategory(rom: File) = LinkedGames.read(rom)?.category ?: RomCategory.ANDROID

    /** Home > TOOLS > ADD PC GAMES open (internal for ui-preview). */
    internal var pcGamesOpen by mutableStateOf(false)

    /** ADD PC GAMES' answer: a tile for each game in [lines] on PC [host], and none for a PC game left out of them.
     * Covers and names stay for the games kept. */
    private fun savePcGames(host: String, lines: String) {
        prefs.pcHostName = host
        val games = LinkedGames.gameLines(lines)
        val dir = LinkedGames.dir(filesDir)
        val keep = HashSet<String>()
        for (g in games) {
            val name = LinkedGames.fileName(LinkedGames.Kind.PC, g.lowercase())
            keep += name
            val f = File(dir, name)
            val old = LinkedGames.read(f)
            if (old != null && old.host == host.trim() && old.app == g) continue
            LinkedGames.write(dir, name, LinkedGames.Link(LinkedGames.Kind.PC, g, linkedMapOf("host" to host.trim(), "app" to g)))
        }
        for (f in LinkedGames.files(filesDir)) if (f.name !in keep && LinkedGames.read(f)?.kind == LinkedGames.Kind.PC) f.delete()
        bump()
        Toast.makeText(this, if (games.size == 1) tr("1 PC game on Home") else tr("{0} PC games on Home", games.size), Toast.LENGTH_SHORT).show()
    }

    /** Home > TOOLS > ALL APPS open (internal for ui-preview), and its list (read when it opens). */
    internal var allAppsOpen by mutableStateOf(false)
    internal var allApps by mutableStateOf<List<LinkedGames.App>>(emptyList())

    private fun openAllApps() {
        allApps = AndroidGames.launchableApps(this)
        allAppsOpen = true
    }

    /** ALL APPS: every app on the device, by name, with Android's settings first, so a player using Ropeaway as the home
     * screen can always reach the rest of the phone. */
    @Composable
    private fun AllAppsDialog(m: GbaTextMetrics) {
        val settingsRow = LinkedGames.App("", "", tr("ANDROID SETTINGS"))
        val rows = listOf(settingsRow) + allApps
        val close = { allAppsOpen = false }
        val pick: (LinkedGames.App) -> Unit = { app ->
            close()
            val opened = if (app === settingsRow) runCatching { startActivity(AndroidGames.androidSettings()) }.isSuccess else AndroidGames.openApp(this, app)
            if (!opened) Toast.makeText(this, tr("This app couldn't be opened"), Toast.LENGTH_SHORT).show()
        }
        com.pokedaisy.app.companion.ui.look.LocalPopupLook.current?.let { look ->
            com.pokedaisy.app.companion.ui.look.LookSelect(
                look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, "ALL APPS", rows, null, { it.title }, pick, close,
                twoColumnsFrom = 12,
            )
            return
        }
        OptionOverlay(close, Modifier.widthIn(max = 620.dp)) {
            Column {
                OptionTitleWindow(tr("ALL APPS"), m)
                Spacer(Modifier.height(m.u * 4))
                OptionListWindow(m, Modifier.fillMaxWidth()) {
                    Column(Modifier.heightIn(max = 480.dp).verticalScroll(rememberScrollState())) {
                        rows.forEach { app -> OptionLine(app.title, null, selected = false, m) { pick(app) } }
                        OptionLine(tr("CANCEL"), null, selected = true, m, onClick = close)
                    }
                }
            }
        }
    }

    /** ADD PC GAMES: the PC's name (as Artemis lists it) and its games, one a line, as the PC's host lists them. */
    @Composable
    private fun PcGamesDialog(m: GbaTextMetrics, small: GbaTextMetrics) {
        var host by remember { mutableStateOf(prefs.pcHostName) }
        var games by remember {
            mutableStateOf(LinkedGames.files(filesDir).mapNotNull { LinkedGames.read(it)?.takeIf { l -> l.kind == LinkedGames.Kind.PC }?.app }.joinToString("\n"))
        }
        val message = tr("Games on your PC become tiles here, and PLAY streams them with Artemis. Type your PC's name as Artemis shows it, then each game's name as your PC's Apollo, Vibepollo or Sunshine lists it, one a line. Open the PC in Artemis once first.")
        val ok = host.isNotBlank()
        val close = { pcGamesOpen = false }
        com.pokedaisy.app.companion.ui.look.LocalPopupLook.current?.let { look ->
            com.pokedaisy.app.companion.ui.look.LookForm(
                look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, "ADD PC GAMES", message,
                listOf(
                    com.pokedaisy.app.companion.ui.look.LookField(tr("PC NAME"), host, onChange = { host = it }),
                    com.pokedaisy.app.companion.ui.look.LookField(tr("GAMES, ONE A LINE"), games, lines = 6, onChange = { games = it }),
                ),
                confirm = "SAVE", confirmEnabled = ok,
                onConfirm = { close(); savePcGames(host, games) }, onDismiss = close,
            )
            return
        }
        OptionOverlay(close, Modifier.widthIn(max = 620.dp)) {
            Column {
                OptionTitleWindow(tr("ADD PC GAMES"), m)
                Spacer(Modifier.height(m.u * 4))
                OptionListWindow(m, Modifier.fillMaxWidth()) {
                    Column {
                        GbaText(message, OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE,
                            modifier = Modifier.padding(horizontal = m.u * 8, vertical = m.u * 2))
                        OptionTextField(host, { host = it }, small, Modifier.padding(horizontal = m.u * 8, vertical = m.u * 2), placeholder = tr("PC NAME"))
                        OptionTextField(games, { games = it }, small, Modifier.padding(horizontal = m.u * 8, vertical = m.u * 2), placeholder = tr("GAMES, ONE A LINE"), minLines = 6)
                        OptionLine(tr("SAVE"), null, selected = false, m, height = m.rowHeight * 1.3f) { if (ok) { close(); savePcGames(host, games) } }
                        OptionLine(tr("CANCEL"), null, selected = true, m, height = m.rowHeight * 1.3f, onClick = close)
                    }
                }
            }
        }
    }

    /** A Switch game handed to Peanuts Native and when, till the library is back: its minutes count for PLAY STATUS. */
    private var switchGame: Pair<File, Long>? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        // Opened on the bottom screen: start over on the top one, so the app uses both (the launcher's media below).
        if (Screens.reopenOnMainDisplay(this)) return
        RomFolder.useBestEffortStore(this)
        BestEffortShare.flush(this)   // a shared best-effort match that couldn't go out last time
        prefs = Prefs(this)
        // PLAYER: NATIVE 3DS's carts (X) join the library only in an APK that carries it.
        RomFolder.native3ds = com.pokedaisy.app.native3ds.Native3dsBridge.available(this)
        // Fan games in the linked folders join the library when FAN GAMES' player is in this APK.
        RomFolder.fanGames = FanGames.available(this)
        // No ROM here: AUTO = the device's language.
        com.pokedaisy.app.companion.i18n.L10n.apply(prefs.appLanguage, null)
        // Signs the saved RetroAchievements account in (INFO shows its progress per game).
        com.pokedaisy.app.achievements.RetroAchievements.init(this)
        romsDir = File(getExternalFilesDir(null), "roms").apply { mkdirs() }
        coversDir = File(getExternalFilesDir(null), "covers").apply { mkdirs() }
        // Next to roms/ (same volume, so accepting an import is a rename).
        importDir = File(getExternalFilesDir(null), "import").apply { mkdirs() }

        // If launched via VIEW (open a .gba with the app), import + play it.
        if (intent?.action == Intent.ACTION_VIEW) {
            intent.data?.let { startImport(it, play = true) }
        } else if (LaunchActivity.romUri(intent) != null) {
            // A frontend that only knows the app (its launcher intent) plus a ROM:
            // straight to the game, as if it had started LaunchActivity itself.
            startActivity(
                Intent(intent).setClass(this, LaunchActivity::class.java)
                    .setFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_GRANT_READ_URI_PERMISSION),
            )
            finish()
            return
        }

        // The device's marker can change between visits (FeatureFlags): read before setup builds its steps.
        ScreenScraperClient.enabled = FeatureFlags.screenScraper(this)
        sort = LibrarySort.of(prefs.librarySort)
        quickView = LibraryView.of(prefs.libraryView)
        // The second screen (and so SWAP) is the game's media page: ScreenScraper's, off until its flag is on.
        launcher.swapped = prefs.launcherSwapped && ScreenScraperClient.enabled
        if (intent?.action != Intent.ACTION_VIEW && !prefs.setupDone && listRoms().isEmpty()) startSetup()
        // The update's news, once: ScreenScraper, to everyone not signed in (setup has its own step).
        // Only once ScreenScraper is on (FeatureFlags): until then nobody is asked, so it still comes when it ships.
        ssIntro = ScreenScraperClient.enabled && !prefs.screenScraperAsked && prefs.screenScraperAccount == null
        // EXPAND's introduction, once: to everyone not already on it (first-time setup goes first).
        expandIntro = !prefs.expandIntroSeen && prefs.gameAspectPick.let { it != null && it != com.pokedaisy.app.companion.GameAspect.WIDE }
        // BATTLE STYLE's pick, once: to everyone (first-time setup and EXPAND's introduction go first).
        battleStyleIntro = !prefs.battleStyleAsked
        // WHAT'S NEW, once after an update to a version with notes. A fresh install has nothing to tell: its version
        // counts as seen, so the next update's notes are the first.
        val updated = runCatching {
            packageManager.getPackageInfo(packageName, 0).let { it.firstInstallTime != it.lastUpdateTime }
        }.getOrDefault(false)
        com.pokedaisy.app.companion.WhatsNew.due(BuildConfig.VERSION_NAME, prefs.whatsNewSeen, updated)?.let { whatsNew = it }
        if (!updated) prefs.whatsNewSeen = BuildConfig.VERSION_NAME

        splashOn = splashEnabled && savedInstanceState == null && intent?.getStringExtra(EXTRA_ROM) == null
        setContent {
            AppTheme { com.pokedaisy.app.companion.ui.CompactTextOnSmallWindows {
                // The library's windows (INFO, RENAME, the pick-lists...) register their BACK here, as on the companion.
                androidx.compose.runtime.CompositionLocalProvider(com.pokedaisy.app.companion.ui.LocalCompanionBack provides libraryBack) {
                    val s = setup
                    when {
                        // The launch splash (the desktop's): once per launch, over everything; a tap or key skips it.
                        splashOn -> {
                            val look = remember { ropeLook() }
                            val page = com.pokedaisy.app.companion.ui.theme.AppColors.theme.page
                            com.pokedaisy.app.companion.ui.look.RopeSplash(
                                com.pokedaisy.app.companion.ui.look.splashColors(
                                    look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, page,
                                    androidx.compose.ui.graphics.lerp(page, androidx.compose.ui.graphics.Color.Black, 0.06f),
                                ),
                                ropeLogo,
                                still = runCatching {
                                    android.provider.Settings.Global.getFloat(contentResolver, android.provider.Settings.Global.ANIMATOR_DURATION_SCALE, 1f) == 0f
                                }.getOrDefault(false),
                                onDone = { splashOn = false },
                            )
                        }
                        s != null -> SetupHost(s)
                        launcherOn -> LauncherMainWindow()
                        else -> {
                            // A Ropeaway look: HOME's shelves (Grid / List show the library, BACK returns).
                            val look = remember(revision) { ropeLook() }
                            if (look != null) RopeHome(look) else LibraryScreen()
                        }
                    }
                }
            } }
        }

        // Once ever, from the third open on and two days after the install: may we send crash reports?
        if (savedInstanceState == null && setup == null && CrashReports.shouldAsk(this, prefs)) crashAsk = true

        // Every app open looks for a newer GitHub release. Not in debug builds: a
        // release APK can't install over a debug-signed one (Settings > VERSION still checks).
        if (savedInstanceState == null) updates.checkIfDue()
    }

    override fun onStart() {
        super.onStart()
        syncLauncher()
    }

    override fun onStop() {
        super.onStop()
        secondScreen.dismiss()
    }

    override fun onPause() {
        super.onPause()
        isResumed = false
        setup?.capture?.cancel()
    }

    override fun onResume() {
        super.onResume()
        isResumed = true
        ropeCarts = prefs.homeCarts
        n3dsHealth = n3dsProblem()
        // Brought back on the bottom screen (its icon tapped there while open): over to the top one again.
        if (Screens.reopenOnMainDisplay(this)) return
        com.pokedaisy.app.companion.ui.OptionColors.inGame = false
        com.pokedaisy.app.companion.i18n.L10n.apply(prefs.appLanguage, null)
        unsupportedRoms = RomFolder.unsupported(this)
        partialRoms = RomFolder.partial(this)
        switchGame?.let { (rom, at) -> switchGame = null; backFromPeanuts(rom, at) }
        // A shortcut pinned meanwhile (HOME SCREEN MODE) or a link gone: Home shows it now (a folder listing, no reads).
        if (linkedGameFiles().map { it.absolutePath }.toSet() != linkedRoms) bump()
        // The support window, once its play time has come (back from a game, usually); never on WHAT'S NEW's visit.
        if (!supportAsk && whatsNew == null) {
            supportAsk = com.pokedaisy.app.companion.SupportAsk.ENABLED && com.pokedaisy.app.companion.SupportAsk.due(prefs.playMillis, prefs.supportAskAt, prefs.supportAskDone)
        }
        // A limited-time theme's dates have come (and an ended one gives way to the theme worn before it).
        com.pokedaisy.app.companion.ui.theme.loadTheme(this)
        if (seasonalTheme == null) {
            seasonalTheme = com.pokedaisy.app.companion.ui.theme.seasonalThemeToAnnounce(
                com.pokedaisy.app.companion.ui.theme.ThemeClock.today(), prefs.seasonalThemesShown, prefs.appTheme,
            )
        }
        if (prefs.setupRequested) {
            prefs.setupRequested = false
            startSetup()
            setup?.fromSettings = true
        }
        setup?.let { s ->
            // Bindings changed elsewhere meanwhile (a game's companion): show what's bound now.
            if (s.step == SetupState.Step.BUTTONS) readButtons(s)
            // Back from Android's All files access page: carry on with the folder pick it was for.
            s.hasAccess = StorageAccess.hasAllFilesAccess(this)
            val waiting = s.awaitingAccess
            s.awaitingAccess = null
            if (s.hasAccess) when (waiting) {
                SetupState.Step.ROMS -> pickRomsFolder.launch(null)
                SetupState.Step.SAVES -> pickSavesFolder.launch(null)
                else -> {}
            }
        }
        if (awaitingFolderAccess) {
            awaitingFolderAccess = false
            if (StorageAccess.hasAllFilesAccess(this)) pickRomsFolder.launch(null)
        }
        rescanRomsFolder()
        identifyGames()
        updates.onResume()
        switchInstall.onResume()
        switchWaiting?.takeIf { switchInstall.handedOver && switchAddOn() }?.let { switchWaiting = null; launchInPeanuts(it) }
        updates.checkIfDue()   // a release that came out while the app was open or in the background
        // The manual (Settings > HELP), fetched in the background so it's there offline later.
        if (com.pokedaisy.app.companion.ui.DocsSources.override == null) DocsStore.prefetch(this)
        bump()   // refresh list / PLAYING marker after returning
        launcher.mediaChanged()   // Settings may have fetched some
        syncLauncher()
    }

    /** The library's order, SORT BY's picker, and the game RENAME / DELETE are open for (both views). */
    private var sort by mutableStateOf(LibrarySort.NAME)
    private var pickingSort by mutableStateOf(false)
    /** The grid view (else the list), the classic library's and the launcher's alike (Prefs.libraryViewMode). */
    private var gridViewState: androidx.compose.runtime.MutableState<Boolean>? = null
    private var gridView: Boolean
        get() = (gridViewState ?: mutableStateOf(prefs.libraryViewMode == 1).also { gridViewState = it }).value
        set(v) {
            (gridViewState ?: mutableStateOf(v).also { gridViewState = it }).value = v
            prefs.libraryViewMode = if (v) 1 else 0
        }

    /** The open quick view (the pills over the games, Prefs.libraryView). */
    private var quickView by mutableStateOf(LibraryView.ALL)

    /** TOOLS is open in the games' place (the rail's / bar's TOOLS). Internal for ui-preview. */
    internal var toolsOpen by mutableStateOf(false)

    /** EXPORT TO ES-DE: its question is open; then what it did (the notice's words), or null. */
    internal var esDeAsk by mutableStateOf(false)
    internal var esDeDone by mutableStateOf<String?>(null)
    /** The finished export's box also offers UPDATE ES-DE (it worked, and the setting is off). */
    internal var esDeOffer by mutableStateOf(false)

    /** EXPORT TO ES-DE ([EsDeExport]), off the UI thread: every game Ropeaway names, into ES-DE's own folder. */
    private fun exportToEsDe() {
        if (!StorageAccess.hasAllFilesAccess(this)) {
            esDeDone = tr("Allow All files access for Ropeaway first, so it can reach ES-DE's folder.")
            StorageAccess.requestAllFilesAccess(this)
            return
        }
        val root = esDeRoot()
        if (root == null) {
            esDeDone = tr("Ropeaway couldn't find ES-DE's folder. Open ES-DE once to set it up, then try again.")
            return
        }
        val roms = RomFolder.allRomFiles(this, prefs).filter { it.isFile }
        Thread({
            val r = runCatching { esDeExport(root, roms) }.getOrNull()
            val text = r?.let { esDeText(it) } ?: tr("Couldn't write to ES-DE's folder: nothing was changed.")
            runOnUiThread { esDeOffer = r != null && !prefs.esDeAutoExport; esDeDone = text }
        }, "ropeaway-es-de").apply { isDaemon = true; start() }
    }

    /** UPDATE ES-DE on: the same export after a library scan, on the scan's thread, with no window (nothing when ES-DE
     * or the access is missing). */
    private fun autoExportToEsDe(roms: List<File>) {
        if (!prefs.esDeAutoExport || !StorageAccess.hasAllFilesAccess(this)) return
        val root = esDeRoot() ?: return
        runCatching { esDeExport(root, roms.filter { it.isFile }) }
            .onFailure { android.util.Log.w("pokedaisy", "UPDATE ES-DE: export failed", it) }
    }

    /** ES-DE's folder on internal storage or a card ([EsDeExport.findRoot]). */
    private fun esDeRoot(): File? {
        val volumes = listOf(android.os.Environment.getExternalStorageDirectory()) +
            File("/storage").listFiles()?.filter { it.isDirectory && it.name != "emulated" && it.name != "self" }.orEmpty()
        return EsDeExport.findRoot(EsDeExport.candidates(volumes))
    }

    /** [roms] as Ropeaway knows them, written into ES-DE's folder [root] (any thread). */
    private fun esDeExport(root: File, roms: List<File>): EsDeExport.Result {
        val games = roms.map { rom ->
            val label = romLabel(rom)
            val info = com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(label)
            val known = info != null || GameTitles.title(this, rom) != null
            EsDeExport.Game(
                rom,
                name = label.takeIf { known },
                desc = info?.synopsis?.takeIf { it.isNotBlank() },
                developer = info?.author?.takeIf { it.isNotBlank() },
                released = info?.released?.takeIf { it.isNotBlank() },
                genre = info?.kind?.takeIf { it.isNotBlank() },
                cover = coverFile(rom).takeIf { it.isFile && it.length() > 0 },
            )
        }
        val setup = listOf("es_find_rules.xml", "es_systems.xml").mapNotNull { name ->
            runCatching { assets.open(name).use { it.readBytes().decodeToString() } }.getOrNull()?.let { name to it }
        }.toMap()
        synchronized(EsDeExport) {
            val recordFile = File(getExternalFilesDir(null) ?: filesDir, "es-de-export.json")
            val record = HashMap<String, String>()
            runCatching { org.json.JSONObject(recordFile.readText()).let { o -> o.keys().forEach { k -> record[k] = o.getString(k) } } }
            val r = EsDeExport.export(root, games, record, setup)
            runCatching { recordFile.writeText(org.json.JSONObject(record as Map<*, *>).toString()) }
            return r
        }
    }

    /** The result box's words for [r]. */
    private fun esDeText(r: EsDeExport.Result): String = buildList {
        add(tr("{0} games named, {1} described, {2} covers added.", r.named.toString(), r.described.toString(), r.covers.toString()))
        if (r.setupAdded) add(tr("Ropeaway is now ES-DE's player for Game Boy, GBA and DS games."))
        if (r.setupLeft) add(tr("ES-DE already has its own setup files: add Ropeaway to them (see the manual)."))
        if (r.outside > 0) add(tr("{0} games are outside ES-DE's ROMs folder, so ES-DE doesn't list them.", r.outside.toString()))
        if (r.failed.isNotEmpty()) add(tr("Couldn't change {0}: left as it was.", r.failed.joinToString(", ")))
        add(tr("Start ES-DE again to see them."))
    }.joinToString(" ")

    /** The library's TOOLS, in the order they're shown. */
    private fun libraryTools(): List<com.pokedaisy.app.companion.ui.LibraryTool> {
        val nf = com.pokedaisy.app.companion.NewFeatures
        return listOf(
            com.pokedaisy.app.companion.ui.LibraryTool("PATCH", "PATCH A ROM", "Turn a .bps, .ups, .ips or .xdelta patch into a game", nf.badge(nf.ROM_PATCH) ?: nf.badge(nf.XDELTA_PACKED)) {
                pickPatch.launch(arrayOf("*/*"))
            },
            com.pokedaisy.app.companion.ui.LibraryTool("ORDER", "PLAY ORDERS", "Make your own play order with any AI chat", nf.badge(nf.PLAY_ORDERS)) {
                playOrders.open()
            },
            com.pokedaisy.app.companion.ui.LibraryTool("IMPORT", "IMPORT SAVES", "Bring in saves from other emulators", nf.badge(nf.SAVE_IMPORT)) {
                showImport(null)
            },
            com.pokedaisy.app.companion.ui.LibraryTool("APPS", "ALL APPS", "Every app on this device", nf.badge(nf.ALL_APPS)) {
                openAllApps()
            },
            com.pokedaisy.app.companion.ui.LibraryTool("PCGAMES", "ADD PC GAMES", "Games on your PC, streamed with Artemis", nf.badge(nf.PC_GAMES)) {
                pcGamesOpen = true
            },
            com.pokedaisy.app.companion.ui.LibraryTool("ESDE", "EXPORT TO ES-DE", "Name every game in ES-DE, with covers", nf.badge(nf.ESDE_EXPORT)) {
                esDeAsk = true
            },
            com.pokedaisy.app.companion.ui.LibraryTool("LINK", "LINK PLAY", "Trade and battle between your games", nf.badge(nf.LINK_PLAY)) {
                startActivity(Intent(this, LinkActivity::class.java))
            },
            com.pokedaisy.app.companion.ui.LibraryTool("EDIT", "SAVE EDITOR", "Change a game's boxes, bag and money", nf.badge(nf.SAVE_EDITOR_FULL) ?: nf.badge(nf.SAVE_TRADE)) {
                startActivity(Intent(this, SaveEditorActivity::class.java).putExtra(SaveEditorActivity.EXTRA_PICK, true))
            },
            com.pokedaisy.app.companion.ui.LibraryTool("TRADE", "TRADE SAVES", "Move Pokémon between your games' saves", nf.badge(nf.SAVE_TRADE)) {
                startActivity(Intent(this, SaveEditorActivity::class.java).putExtra(SaveEditorActivity.EXTRA_TRADE, true))
            },
            com.pokedaisy.app.companion.ui.LibraryTool("COLLECTION", "COLLECTION", "Every Pokémon in all your saves, in one list", nf.badge(nf.COLLECTION)) {
                startActivity(Intent(this, SaveEditorActivity::class.java).putExtra(SaveEditorActivity.EXTRA_COLLECTION, true))
            },
            com.pokedaisy.app.companion.ui.LibraryTool("FANGAME", "FAN GAMES", "Play RPG Maker fan games (beta)", nf.badge(nf.FAN_GAMES) ?: nf.badge(nf.FANGAME_OLDER)
                ?: nf.badge(nf.FANGAME_ERRORS) ?: nf.badge(nf.FANGAME_LIST_REFRESH)) {
                FanGames.open(this)
            },
        )
    }

    /** The library ([sortLibrary]'s order) split into its quick views. */
    private class QuickViews(val byView: Map<LibraryView, List<File>>) {
        /** A console's (or HACKS') pill only while the library holds one of its games; the others always (an empty one says how to fill it). */
        val shown = LibraryView.entries.filter { !it.byKind || byView[it].orEmpty().isNotEmpty() }
        val counts = byView.mapValues { it.value.size }
        val library get() = byView[LibraryView.ALL].orEmpty()
        /** [want], or ALL while it has no pill (a console with no games left). */
        fun open(want: LibraryView) = want.takeIf { it in shown } ?: LibraryView.ALL
        fun games(want: LibraryView) = byView[open(want)].orEmpty()
    }

    /** Main thread: each game's console and kind are cache reads (GameTitles), once per call. */
    private fun quickViewsOf(library: List<File>): QuickViews {
        val platforms = library.associateWith { platformOf(it) }
        val categories = library.associateWith { GameTitles.category(this, it) }
        val order = playOrders.store.current()
        val infos = library.associateWith { f -> factsFor(f).label.let { it to com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(it) } }
        val inOrder = infos.mapValues { (_, li) -> PlayOrders.rank(order, PlayOrders.keys(li.first, li.second)) >= 0 }
        return QuickViews(LibraryView.entries.associateWith {
            libraryViewOf(this, prefs, library, it, platforms::get, categories::get, { f -> inOrder[f] == true }, { f -> infos[f]?.second?.kind == "romhack" })
        })
    }

    private fun pickQuickView(view: LibraryView) {
        toolsOpen = false
        if (view != quickView && view == LibraryView.PLAY_ORDER) ropeFocus = null // it opens on the game being played
        ropeFocusExtra = null
        quickView = view
        prefs.libraryView = view.id
        refreshLauncherGames()
    }

    /** What an empty FAVORITES / RECENT says. */
    private fun emptyViewText(view: LibraryView) =
        if (view == LibraryView.FAVORITES) tr("No favorites yet. Long press a game and pick FAVORITE to keep it here.")
        else tr("No games played yet. The games you play show here, the last one first.")
    /** The open quick view's pill: where D-pad UP from the games' top row lands. */
    private val quickViewFocus = FocusRequester()

    /** The header's SEARCH (GitHub #123): what the games are filtered by, [shownRoms]; [searching] = its window is up. */
    private var searchQuery by mutableStateOf("")
    private var searching by mutableStateOf(false)

    private fun search(query: String) {
        searchQuery = query
        if (launcherOn) refreshLauncherGames()
    }

    private var renaming by mutableStateOf<File?>(null)
    private var deleting by mutableStateOf<File?>(null)
    /** STATUS: the game whose play status is being picked ([PlayStatus]). */
    private var statusPickFor by mutableStateOf<File?>(null)

    /** The launch splash is up (the first frames of a fresh launch). */
    internal var splashOn by mutableStateOf(false)

    /** Ropeaway's HOME (Shelves): which game the card shows (its path), and Grid / List picked from its bar, which show
     * the library below until BACK. */
    internal var ropeFocus by mutableStateOf<String?>(null)
    /** ORIGINALS' Complete look: the game in focus when it's one the player hasn't got (its index in Home's games). */
    private var ropeFocusExtra by mutableStateOf<Int?>(null)
    /** HOME's ORIGINALS look ([Prefs.originalsLook]): 0 Plain, 1 By generation, 2 Complete. */
    private var ropeOriginalsLook by mutableStateOf(-1)
    /** PLAY ORDER's sheet: the player's own orders' files, read as it opens. */
    private var ropeOrderFiles by mutableStateOf<List<String>>(emptyList())

    /** ORIGINALS' hack counts (by game info id) and, for its Complete look, the originals the player hasn't got. */
    private class Originals(val hacks: Map<String, Int>, val missing: List<com.pokedaisy.app.companion.ui.look.RopeGameInfo>)

    private fun originalOf(gi: com.pokedaisy.app.companion.ui.look.RopeGameInfo?): com.pokedaisy.app.companion.ui.look.RopeGameInfo? = when {
        gi == null -> null
        gi.kind == "original" -> gi
        gi.base.isNotEmpty() -> com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(gi.base)?.takeIf { it.kind == "original" }
        else -> null
    }

    private fun originalsOf(library: List<File>, complete: Boolean): Originals {
        val owned = HashSet<String>()
        val hacks = HashMap<String, Int>()
        for (rom in library) {
            val gi = com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(factsFor(rom).label)
            val o = originalOf(gi) ?: continue
            if (o.id == gi?.id) owned += o.id else hacks[o.id] = (hacks[o.id] ?: 0) + 1
        }
        if (!complete) return Originals(hacks, emptyList())
        val all = com.pokedaisy.app.companion.ui.look.GAME_INFO
        val off = systemsOff()
        val plays = listOf("GB" to RomCategory.GB, "GBC" to RomCategory.GBC, "GBA" to RomCategory.GBA, "NDS" to RomCategory.NDS, "3DS" to RomCategory.N3DS)
            .filter { LibrarySystems.shows(it.second, off) }.map { it.first }.toSet()
        val missing = all.filterIndexed { j, e ->
            e.kind == "original" && e.gen.isNotEmpty() && e.system in plays && e.id !in owned &&
                all.withIndex().none { (k, o) -> // the same games again (Green beside Red and Blue: same year, generation, region)
                    k != j && (o.id in owned || k < j) && o.kind == "original" && o.gen == e.gen && o.released.isNotEmpty() &&
                        o.released == e.released && o.region == e.region
                }
        }.take(64)
        return Originals(hacks, missing)
    }

    /** A game the player hasn't got, as SORT AND GROUP sees it (ORIGINALS' Complete look). */
    private fun missingItem(e: com.pokedaisy.app.companion.ui.look.RopeGameInfo) = LibraryArrange.Item(
        name = e.title,
        platform = when (e.system) {
            "GB" -> LibraryArrange.Platform.GB; "GBC" -> LibraryArrange.Platform.GBC; "NDS" -> LibraryArrange.Platform.NDS
            "3DS" -> LibraryArrange.Platform.N3DS; "Switch" -> LibraryArrange.Platform.SWITCH; else -> LibraryArrange.Platform.GBA
        },
        type = LibraryArrange.Type.ORIGINAL, region = e.region, creatures = e.creatures, release = e.status,
        status = PlayStatus.TITLES[0], statusRank = 0,
        year = e.released.toIntOrNull() ?: 0, gen = e.gen.toIntOrNull() ?: 0,
    )
    /** SHELF LOOK: CARTRIDGES ([Prefs.homeCarts]), read again on resume (back from SETTINGS). */
    private var ropeCarts by mutableStateOf(false)
    private var ropeViewState: androidx.compose.runtime.MutableState<Int>? = null
    /** HOME's Shelves / Grid / List (0 / 1 / 2), kept in [Prefs.homeView]. */
    private var ropeView: Int
        get() = (ropeViewState ?: mutableStateOf(prefs.homeView.coerceIn(0, 2)).also { ropeViewState = it }).value
        set(v) {
            prefs.homeView = v
            (ropeViewState ?: mutableStateOf(v).also { ropeViewState = it }).value = v
        }
    /** HOME's Tools pill: the library's tools in a pick-list. */
    internal var ropeToolsOpen by mutableStateOf(false)
    private var ropeMenuFor by mutableStateOf<File?>(null)
    /** HOME's game the controller acts on (the card's: the tile the D-pad is on, else the last played), for X. */
    private var ropeCurrent: File? = null
    /** HOME's collections in order, for L / R. */
    private var ropeViews: List<LibraryView> = emptyList()
    /** A controller has been seen: HOME shows its buttons along the foot. */
    private var padAttached by mutableStateOf(false)
    private val ropeFocusMemo = com.pokedaisy.app.companion.ui.look.HomeFocusMemo()
    private var previewMenu = false

    /** ui-preview: HOME with a controller attached (its buttons along the foot), [menu]: the card's game's menu open. */
    internal fun previewPad(menu: Boolean = false) {
        padAttached = true
        previewMenu = menu
    }
    /** The card's three save slots, read off the UI thread for [ropeSlotsFor]. */
    private var ropeSlots by mutableStateOf<List<com.pokedaisy.app.companion.ui.look.HomeSlot>?>(null)
    private var ropeSlotsFor by mutableStateOf<String?>(null)
    private val ropeArt = androidx.compose.runtime.mutableStateMapOf<String, androidx.compose.ui.graphics.ImageBitmap>()
    private val ropeLogo by lazy {
        runCatching { assets.open("ropeaway-logo.png").use { BitmapFactory.decodeStream(it)?.asImageBitmap() } }.getOrNull()
    }

    /** The look HOME is drawn in, or null for the older themes (the classic library). */
    private fun ropeLook(): com.pokedaisy.app.companion.ui.look.RopeLook? =
        com.pokedaisy.app.companion.ui.look.RopeLook.of(prefs.appTheme)

    /** "2 h ago", "3 days ago", or "" for a game never played. */
    private fun agoText(ms: Long): String {
        if (ms <= 0) return ""
        val min = (System.currentTimeMillis() - ms).coerceAtLeast(0) / 60_000
        return when {
            min < 1 -> "just now"
            min < 60 -> "$min min ago"
            min < 48 * 60 -> "${min / 60} h ago"
            else -> "${min / (60 * 24)} days ago"
        }
    }

    /** Each of [rom]'s save slots as the card shows it, read off the UI thread. */
    private fun loadRopeSlots(rom: File) {
        val key = rom.absolutePath
        Thread({
            val slots = saveSlots(rom)
            val live = SavesLocation.saveFor(this, prefs, rom)
            val active = slots.active
            val list = (1..SaveSlots.COUNT).map { n ->
                val save = slots.saveOf(n, live)
                if (save == null) {
                    com.pokedaisy.app.companion.ui.look.HomeSlot("Slot $n", "Empty", "Start a new run here", empty = true, active = n == active)
                } else {
                    var who = ""
                    var time = ""
                    runCatching {
                        val format = com.pokedaisy.app.companion.data.save.Gen3SaveFormat.forGameCode(RomIdentity.gameCode(rom)) ?: return@runCatching
                        val parsed = com.pokedaisy.app.companion.data.save.Gen3SaveFile.parse(save.readBytes(), format)
                        if (parsed is com.pokedaisy.app.companion.data.save.Gen3SaveFile.Parsed.Ok) {
                            val data = com.pokedaisy.app.companion.data.save.Gen3SaveData(parsed.save)
                            who = data.trainerName.trim()
                            time = data.playTime
                        }
                    }
                    val line1 = listOf(time, who).filter { it.isNotEmpty() }.joinToString(" · ").ifEmpty { "Saved" }
                    com.pokedaisy.app.companion.ui.look.HomeSlot("Slot $n", line1, "saved ${agoText(save.lastModified())}", empty = false, active = n == active)
                }
            }
            runOnUiThread { if (ropeSlotsFor == key) ropeSlots = list }
        }, "ropeaway-home-slots").apply { isDaemon = true; start() }
    }

    /** HOME in a Ropeaway look (the redesign, the same card, slots, Play bar and shelves as the desktop's). */
    @Composable
    private fun RopeHome(look: com.pokedaisy.app.companion.ui.look.RopeLook) {
        @Suppress("UNUSED_EXPRESSION") revision
        val m = rememberGbaTextMetrics()
        val small = rememberGbaTextMetrics(textScale = 1f)
        val library = remember(revision, sort, unsupportedRoms, searchQuery) { sortLibrary(this@LibraryActivity, prefs, shownRoms(), sort) }
        val played = remember(revision, library) { library.associateWith { prefs.romLastPlayed(it.absolutePath) } }
        // Grid / List: the collection open (All, a console, Hacks...), as the pixel library's quick views.
        val views = remember(revision, library) { quickViewsOf(library) }
        val openView = views.open(quickView)
        val shownGames = views.games(openView)
        val index = remember(library) { library.withIndex().associate { it.value.absolutePath to it.index } }.let { m -> shownGames.associateWith { m[it.absolutePath] } }
        // The card's game: the one picked, else the last played, else the first, from the category open.
        val pool = shownGames.ifEmpty { library }
        // PLAY ORDER opens on the game being played in the order, else the first one not done.
        val orderPick = remember(revision, shownGames, openView) {
            if (openView != LibraryView.PLAY_ORDER) null else {
                val st = PlayStatus.Cache(filesDir)
                val ord = playOrders.store.current()
                val ranked = shownGames.sortedBy { f -> factsFor(f).label.let { PlayOrders.rank(ord, PlayOrders.keys(it, com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(it))) } }
                ranked.firstOrNull { st.get(it).status == PlayStatus.PLAYING } ?: ranked.firstOrNull { st.get(it).status != PlayStatus.DONE }
            }
        }
        val heroRom = pool.firstOrNull { it.absolutePath == ropeFocus } ?: orderPick
            ?: pool.maxByOrNull { played[it] ?: 0L }?.takeIf { (played[it] ?: 0L) > 0 }
            ?: pool.firstOrNull()
        ropeCurrent = heroRom
        ropeViews = views.shown
        if (previewMenu && heroRom != null) LaunchedEffect(Unit) { previewMenu = false; ropeMenuFor = heroRom }
        // Covers decoded off the UI thread, once per revision.
        LaunchedEffect(revision, library) {
            for (rom in library) {
                val key = "${rom.absolutePath}#$revision"
                if (key in ropeArt || !factsFor(rom).hasCover) continue
                val bmp = coverBitmaps.get(key) ?: kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.IO) {
                    runCatching { BitmapFactory.decodeFile(shownCover(rom).absolutePath)?.asImageBitmap() }.getOrNull()
                }?.also { coverBitmaps.put(key, it) }
                if (bmp != null) ropeArt[key] = bmp
            }
        }
        LaunchedEffect(heroRom?.absolutePath, revision) {
            ropeSlots = null
            ropeSlotsFor = heroRom?.absolutePath
            heroRom?.takeIf { !com.pokedaisy.app.n3ds.N3dsCart.isCartName(it) && it.absolutePath !in fanDirs && it.absolutePath !in switchRoms && it.absolutePath !in linkedRoms }?.let { loadRopeSlots(it) }
        }
        // PATCH A ROM's record: a patched game whose hack GAME INFO knows a newer release of says NEW VERSION.
        val patched = androidx.compose.runtime.remember(revision) { PatchNaming.load(RomPatchFlow.patchedIni(this)) }
        // SORT AND GROUP: what each game is (name, console, type, region...), and the open view's choice.
        val arrangeItems = remember(revision, library, unsupportedRoms) {
            val statuses = PlayStatus.Cache(filesDir)
            library.map { arrangeItem(it, played[it] ?: 0L, statuses.get(it).status) }
        }
        val ownArr = ropeArrange[ropeView] ?: LibraryArrange.decode(prefs.homeArrange(ropeView), ropeView).also { ropeArrange[ropeView] = it }
        // ORIGINALS in a look: oldest first, a group a generation. PLAY ORDER: the order in use, a group a phase. Both
        // keep the player's FILTER picks; their own SORT AND GROUP choice stays for the other tabs.
        if (ropeOriginalsLook < 0) ropeOriginalsLook = prefs.originalsLook
        val origLook = if (openView == LibraryView.ORIGINALS) ropeOriginalsLook else 0
        val arr = when {
            openView == LibraryView.PLAY_ORDER -> ownArr.copy(sort = LibraryArrange.Sort.PLAY_ORDER, group = LibraryArrange.Group.PHASE, desc = false)
            origLook != 0 -> ownArr.copy(sort = LibraryArrange.Sort.RELEASE, group = LibraryArrange.Group.GENERATION, desc = false)
            else -> ownArr
        }
        val playOrder = playOrders.store.current()
        // ORIGINALS: how many hacks in the folder are built on each original, and (Complete) the main-series originals
        // not in it, on a console the app plays (one release of the same games is enough: Green beside Red and Blue).
        val originals = remember(revision, library, origLook, searchQuery) { originalsOf(library, origLook == 2 && searchQuery.isEmpty()) }
        // 3DS games on Azahar are a beta; a player that didn't start on this device says so on their cards (N3dsHealth).
        val n3dsProblem = n3dsHealth
        val azaharRoms = remember(revision, library) {
            library.filter { com.pokedaisy.app.n3ds.N3dsCart.isCartName(it) && playsAzahar(it) }.toSet()
        }
        // PLAY STATUS (PlayStatus): each game's, from its folder's file (read again whenever the list changes).
        val statuses = remember(revision, library) { PlayStatus.Cache(filesDir).let { c -> library.associateWith { c.get(it).status } } }
        val model = run {
            val games = library.map { rom ->
                val azahar = rom in azaharRoms
                val facts = factsFor(rom)
                val platform = platformOf(rom)
                val info = com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(facts.label)
                com.pokedaisy.app.companion.ui.look.HomeGame(
                    key = rom.absolutePath,
                    title = com.pokedaisy.app.companion.ui.look.shortGameName(facts.label),
                    console = (platform ?: RomCategory.GBA).label,
                    art = ropeArt["${rom.absolutePath}#$revision"],
                    tags = listOfNotNull(
                        (RomPatchFlow.newerVersion(patched, rom, facts.label) ?: GameBuilds.newerVersion(this, rom, facts.label))?.let {
                            com.pokedaisy.app.companion.ui.look.HomeTag(tr("NEW VERSION {0}", it), com.pokedaisy.app.companion.ui.look.HomeTagKind.RED)
                        },
                        statusTag(statuses[rom] ?: PlayStatus.NEW),
                    ) + ropeTags(facts.category, info) +
                        listOfNotNull(com.pokedaisy.app.companion.ui.look.HomeTag("New", com.pokedaisy.app.companion.ui.look.HomeTagKind.GREEN)
                            .takeIf { platform == RomCategory.N3DS && com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.N3DS_GAMES) }) +
                        listOfNotNull(com.pokedaisy.app.companion.ui.look.HomeTag("Play only", com.pokedaisy.app.companion.ui.look.HomeTagKind.PLAIN).takeIf { rom.absolutePath in unsupportedRoms && rom.absolutePath !in skippedRoms }) +
                        // Found in a linked folder: a fan game (FAN GAMES' player), or a 3DS cart that can't play here and why.
                        listOfNotNull(
                            com.pokedaisy.app.companion.ui.look.HomeTag("Fan game", com.pokedaisy.app.companion.ui.look.HomeTagKind.TAN).takeIf { rom.absolutePath in fanDirs },
                            com.pokedaisy.app.companion.ui.look.HomeTag("Peanuts Native", com.pokedaisy.app.companion.ui.look.HomeTagKind.TAN).takeIf { rom.absolutePath in switchRoms && !switchAddOn() },
                            com.pokedaisy.app.companion.ui.look.HomeTag("New", com.pokedaisy.app.companion.ui.look.HomeTagKind.GREEN).takeIf {
                                rom.absolutePath in linkedRoms && com.pokedaisy.app.companion.NewFeatures.isNew(
                                    if (isPcLink(rom)) com.pokedaisy.app.companion.NewFeatures.PC_GAMES else com.pokedaisy.app.companion.NewFeatures.ANDROID_GAMES)
                            },
                            com.pokedaisy.app.companion.ui.look.HomeTag("New", com.pokedaisy.app.companion.ui.look.HomeTagKind.GREEN).takeIf {
                                rom.absolutePath in switchRoms && com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.SWITCH_GAMES)
                            },
                            skippedRoms[rom.absolutePath]?.let { com.pokedaisy.app.companion.ui.look.HomeTag(skipTag(it), com.pokedaisy.app.companion.ui.look.HomeTagKind.RED) },
                            com.pokedaisy.app.companion.ui.look.HomeTag("New", com.pokedaisy.app.companion.ui.look.HomeTagKind.GREEN).takeIf {
                                (rom.absolutePath in fanDirs || rom.absolutePath in skippedRoms) &&
                                    com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.LIBRARY_FINDS)
                            },
                        ) +
                        listOfNotNull(
                            com.pokedaisy.app.companion.ui.look.HomeTag("Beta", com.pokedaisy.app.companion.ui.look.HomeTagKind.TAN).takeIf { azahar },
                            com.pokedaisy.app.companion.ui.look.HomeTag("Didn't start", com.pokedaisy.app.companion.ui.look.HomeTagKind.RED).takeIf { azahar && n3dsProblem != null },
                        ),
                    c1 = ropeCardColors(platform).first, c2 = ropeCardColors(platform).second,
                ).let { g ->
                    val built = if (origLook == 0 || info?.kind != "original") 0 else originals.hacks[info.id] ?: 0
                    if (built == 0) g else g.copy(tags = g.tags + com.pokedaisy.app.companion.ui.look.HomeTag(
                        if (built == 1) "1 hack built on it" else "$built hacks built on it", com.pokedaisy.app.companion.ui.look.HomeTagKind.PURPLE))
                }
            } + originals.missing.map { e ->
                com.pokedaisy.app.companion.ui.look.HomeGame(
                    key = "info:${e.id}", title = e.title, console = e.system, art = null,
                    tags = listOfNotNull(
                        com.pokedaisy.app.companion.ui.look.HomeTag("Not in your folder", com.pokedaisy.app.companion.ui.look.HomeTagKind.RED),
                        e.released.takeIf { it.isNotEmpty() }?.let { com.pokedaisy.app.companion.ui.look.HomeTag(it, com.pokedaisy.app.companion.ui.look.HomeTagKind.PLAIN) },
                    ),
                    c1 = Color(0xFF4B5A73), c2 = Color(0xFFC8D6EA), dim = true,
                )
            }
            val extraItems = originals.missing.map { e -> missingItem(e) }
            fun itemOf(i: Int) = if (i < library.size) arrangeItems[i] else extraItems[i - library.size]
            val hero0 = heroRom?.let { rom ->
                val i = library.indexOf(rom)
                val facts = factsFor(rom)
                val info = com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(facts.label)
                val linked = rom.absolutePath in linkedRoms
                val kind = if (facts.category == RomCategory.HACK) "romhack" else "game"
                val meta = listOf(
                    agoText(played[rom] ?: 0L).let { if (it.isEmpty()) "" else "Played $it" },
                    if (linked) when (linkCategory(rom)) { RomCategory.STREAM -> "Game on your PC"; RomCategory.CLOUD -> "GeForce NOW game"; else -> "Android game" }
                    else "${games[i].console} $kind",
                    if (rom.absolutePath in switchRoms) if (switchAddOn()) "Plays in the Switch add-on" else "Plays in Peanuts Native"
                    else if (linked) when (linkCategory(rom)) {
                        RomCategory.STREAM -> "Streams with Artemis"; RomCategory.CLOUD -> "Streams with GeForce NOW"; else -> "Opens in its own app"
                    }
                    else info?.let { com.pokedaisy.app.companion.ui.look.RopeGameInfo.supportText(it.android) }.orEmpty(),
                    info?.region.orEmpty(),
                    info?.author?.takeIf { it.isNotEmpty() }?.let { "by $it" }.orEmpty(),
                    // The version this file is (GameBuilds: builds.toml by its hash), and a newer one when one is out.
                    GameBuilds.version(this, rom)?.let { v ->
                        GameBuilds.newerVersion(this, rom, facts.label)?.let { tr("{0}, {1} is out", v, it) } ?: v
                    }.orEmpty(),
                ).filter { it.isNotEmpty() }.joinToString(" · ")
                // A 3DS game keeps one save beside it (no slots); the save editor reads X to Ultra Moon's.
                val n3ds = com.pokedaisy.app.n3ds.N3dsCart.isCartName(rom) || rom.absolutePath in fanDirs || rom.absolutePath in switchRoms || linked
                val edit3ds = rom.absolutePath !in fanDirs && !linked && remember(rom.absolutePath) { com.pokedaisy.app.n3ds.Save3ds.editable(rom) }
                val where = when {
                    rom.absolutePath in switchRoms -> switchSentence(rom)
                    linked && linkCategory(rom) == RomCategory.CLOUD ->
                        tr("A GeForce NOW game, from a shortcut you added: PLAY opens it there, and leaving it brings you back here.")
                    linked && linkCategory(rom) == RomCategory.STREAM -> tr("A game on your PC: PLAY wakes the PC and streams it with Artemis, and leaving it brings you back here.")
                    linked -> tr("An Android game on this device: PLAY opens it, and leaving it brings you back here.")
                    rom.absolutePath in fanDirs -> tr("A fan game in your games folder: PLAY starts it where it is, on the FAN GAMES player.")
                    skippedRoms[rom.absolutePath]?.let { it.why != RomFolder.Skip.ENCRYPTED } == true -> skipSentence(skippedRoms.getValue(rom.absolutePath))
                    rom !in azaharRoms -> ""
                    n3dsProblem != null -> tr("The 3DS player couldn't start on this device. Tap PLAY again to try once more.")
                    else -> tr("3DS games are in beta: not yet checked on a device.")
                }
                com.pokedaisy.app.companion.ui.look.HomeHero(
                    game = i, meta = meta, about = info?.synopsis.orEmpty(), where = where, progress = null,
                    slots = ropeSlots.takeIf { ropeSlotsFor == rom.absolutePath && !n3ds },
                    editSave = !n3ds || edit3ds,
                    backUp = rom.absolutePath !in switchRoms && !linked,
                )
            }
            val week = System.currentTimeMillis() - 7L * 24 * 3600 * 1000
            // The category picked over the shelves: the shelves hold its games only (ALL: every game), and ORIGINALS'
            // Complete look the ones not in the folder after them.
            val inView = shownGames.mapNotNull { index[it] } +
                (if (openView == LibraryView.ORIGINALS) extraItems.indices.map { library.size + it } else emptyList())
            val recent = inView.filter { it < library.size && (played[library[it]] ?: 0L) > week }.sortedByDescending { played[library[it]] }
            val favs = prefs.favoriteRoms
            val favorites = inView.filter { it < library.size && library[it].absolutePath in favs }
            // SORT AND GROUP: the open view's order, groups and filter over the category's games.
            val result = LibraryArrange.arrange(inView.map { itemOf(it) }, arr)
            val ordered = result.order.map { inView[it] }
            val shelves = ArrayList<com.pokedaisy.app.companion.ui.look.HomeShelf>()
            ropeShowAll.clear()
            fun shelf(title: String, games: List<Int>, code: String, why: String? = null, tint: Color? = null, numberFrom: Int = 0) {
                if (games.isEmpty()) return
                shelves += com.pokedaisy.app.companion.ui.look.HomeShelf(
                    title, why ?: if (games.size == 1) "1 game" else "${games.size} games", games, showAll = true, tint = tint, numberFrom = numberFrom,
                )
                ropeShowAll += code
            }
            val inOrderTab = openView == LibraryView.PLAY_ORDER
            if (!inOrderTab) { // PLAY ORDER: its phases only (the card says what's being played)
                shelf("Keep playing", recent, "recent")
                shelf("Favorites", favorites, "favorites")
            }
            if (ropeView == 0) {
                if (result.sections.isEmpty())
                    shelf(if (arr.tags.isNotEmpty()) "Your picks" else if (openView == LibraryView.ALL) "All games" else com.pokedaisy.app.companion.ui.look.sentenceCase(tr(openView.label)), ordered, "all")
                else for (sec in result.sections) {
                    val part = ordered.subList(sec.first, sec.first + sec.count)
                    val lead = itemOf(part.first())
                    if (inOrderTab && lead.phaseTitle != null && lead.phase in playOrder.phases.indices) {
                        // A phase: on a band of its colour, its covers numbered, how far along it and why it's there.
                        val done = part.count { itemOf(it).statusRank == PlayStatus.DONE }
                        val playing = part.any { itemOf(it).statusRank == PlayStatus.PLAYING }
                        shelf(
                            sec.title, part, "group:${sec.title}",
                            why = "$done of ${sec.count} done${if (playing) " · playing now" else ""} · ${playOrder.phases[lead.phase].why}",
                            tint = PHASE_TINTS[lead.phase % PHASE_TINTS.size], numberFrom = sec.first + 1,
                        )
                    } else shelf(sec.title, part, "group:${sec.title}")
                }
            }
            // The card: a game not in the folder (ORIGINALS' Complete) says so; PLAY ORDER's says where it is in the order.
            val extraHero = ropeFocusExtra?.takeIf { it >= library.size && it < games.size }?.let { i ->
                val e = originals.missing[i - library.size]
                com.pokedaisy.app.companion.ui.look.HomeHero(
                    game = i, meta = listOf("Not in your games folder", "${e.system} game", e.released, e.region).filter { it.isNotEmpty() }.joinToString(" · "),
                    about = e.synopsis, where = "", progress = null, slots = null, editSave = false, bar = false,
                )
            }
            val hero = extraHero ?: hero0?.let { h ->
                if (!inOrderTab) return@let h
                val at = ordered.indexOf(h.game)
                val climb = ordered.count { itemOf(it).phaseTitle != null }
                val next = if (at < 0) null else ordered.drop(at + 1).firstOrNull { itemOf(it).statusRank != PlayStatus.DONE }
                h.copy(meta = listOfNotNull("Game ${at + 1} of $climb", next?.let { "Up next: ${games[it].title}" }, h.meta.takeIf { it.isNotEmpty() }).joinToString(" · "))
            }
            val sections = result.sections.map { sec ->
                com.pokedaisy.app.companion.ui.look.HomeSection(
                    sec.title, sec.count, sec.collapsed, if (sec.collapsed) emptyList() else ordered.subList(sec.first, sec.first + sec.count),
                )
            }
            // FILTER's sheet: a row for each of the filter's rows with a choice to make (the play status always).
            val filterRows = if (!ropeSheetOpen || !ropeSheetFilter) emptyList() else {
                val viewItems = inView.map { itemOf(it) }
                LibraryArrange.Facet.entries.map { f -> f to LibraryArrange.choices(viewItems, arr, f) }
                    .filter { (f, ch) -> ch.size >= 2 || ch.any { it.on } || f == LibraryArrange.Facet.STATUS }
            }
            ropeFilterRows = filterRows.map { (f, ch) -> f to ch.map { it.word } }
            val group = arr.group.label
            com.pokedaisy.app.companion.ui.look.HomeModel(
                games = games,
                shelves = shelves,
                hero = hero, view = ropeView, logo = ropeLogo, carts = ropeCarts,
                empty = if (library.isNotEmpty()) null
                    else if (systemsHideAll()) tr("Your games' systems are turned off. Settings > LIBRARY > SYSTEMS ON HOME shows them again.")
                    else "No games yet. Open Settings and add the folder your games are in.",
                order = ordered,
                tabs = views.shown.map { v ->
                    val new = (v == LibraryView.PLAY_ORDER || v == LibraryView.ORIGINALS) &&
                        com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.HOME_TABS)
                    "${com.pokedaisy.app.companion.ui.look.sentenceCase(tr(v.label))} ${views.counts[v] ?: 0}${if (new) " · New" else ""}"
                },
                tab = views.shown.indexOf(openView).coerceAtLeast(0),
                sections = if (ropeView == 0) emptyList() else sections,
                sortLabel = if (inOrderTab) "Order: ${playOrder.name.ifEmpty { "Story climb" }}" else "Sort: ${arr.sort.label}, ${arr.orderLabel}",
                sortShort = if (inOrderTab) "Order: ${playOrder.name.ifEmpty { "Story climb" }}" else "Sort: ${arr.sort.label}",
                groupLabel = if (openView == LibraryView.ORIGINALS) "Look: ${ORIGINALS_LOOKS[ropeOriginalsLook]}" else "Group: $group",
                filterLabel = arr.filterLabel,
                filtered = arr.tags.isNotEmpty(),
                jumpSection = sections.indexOfFirst { it.title == ropeJumpGroup },
                jumpToken = ropeJumpToken,
                sheetTitle = if (ropeSheetFilter) "Filter" else if (inOrderTab) "Play order" else "Sort and group",
                sheet = if (!ropeSheetOpen) null else if (ropeSheetFilter) filterRows.map { (f, ch) ->
                    com.pokedaisy.app.companion.ui.look.HomeSheetRow(
                        if (f == LibraryArrange.Facet.FEATURE) "Features (every one picked)" else f.title,
                        ch.map { "${it.word} ${it.count}" }, ch.map { it.on },
                    )
                } + com.pokedaisy.app.companion.ui.look.HomeSheetRow(null, if (arr.tags.isEmpty()) listOf("Done") else listOf("Done", "Clear all"), listOf(true, false))
                else if (inOrderTab) { // which play order the tab shows
                    val files = ropeOrderFiles
                    listOf(
                        com.pokedaisy.app.companion.ui.look.HomeSheetRow(
                            "Play order", listOf("Story climb") + files.map { f -> playOrders.store.load(f)?.name?.ifEmpty { null } ?: f },
                            listOf(playOrders.store.active().isEmpty()) + files.map { it == playOrders.store.active() },
                        ),
                        com.pokedaisy.app.companion.ui.look.HomeSheetRow(null, listOf("Done"), listOf(true)),
                    )
                } else listOfNotNull(
                    // A look picks its own order and groups: their chips are off while one is on.
                    com.pokedaisy.app.companion.ui.look.HomeSheetRow("Sort by", LibraryArrange.Sort.entries.map { it.label }, LibraryArrange.Sort.entries.map { origLook == 0 && it == arr.sort }),
                    com.pokedaisy.app.companion.ui.look.HomeSheetRow("Order", listOf(arr.sort.orders.first, arr.sort.orders.second), listOf(origLook == 0 && !arr.desc, origLook == 0 && arr.desc)),
                    com.pokedaisy.app.companion.ui.look.HomeSheetRow("Group by", LibraryArrange.Group.entries.map { it.label }, LibraryArrange.Group.entries.map { origLook == 0 && it == arr.group }),
                    if (openView != LibraryView.ORIGINALS) null else
                        com.pokedaisy.app.companion.ui.look.HomeSheetRow("Originals look", ORIGINALS_LOOKS, ORIGINALS_LOOKS.indices.map { it == ropeOriginalsLook }),
                    com.pokedaisy.app.companion.ui.look.HomeSheetRow(null, listOf("Done"), listOf(true)),
                ),
                hint = if (!padAttached || library.isEmpty()) null else ROPE_HOME_HINT,
            )
        }
        val actions = com.pokedaisy.app.companion.ui.look.HomeActions(
            onFocus = { i ->
                if (i >= library.size) ropeFocusExtra = i
                else library.getOrNull(i)?.let { ropeFocusExtra = null; ropeFocus = it.absolutePath }
            },
            onPlay = { i -> library.getOrNull(i)?.let { play(it) } },
            onOptions = { i -> library.getOrNull(i)?.let { ropeMenuFor = it } },
            onSlot = { n -> heroRom?.let { rom -> showSlots(rom, n + 1) } },
            onEditSave = {
                heroRom?.let { startActivity(Intent(this, SaveEditorActivity::class.java).putExtra(SaveEditorActivity.EXTRA_ROM, it.absolutePath)) }
            },
            onBoxArt = { heroRom?.let { coverError = null; coverPickerFor = it } },
            onBackUp = {
                heroRom?.let { rom ->
                    val save = SavesLocation.saveFor(this, prefs, rom)
                    val ok = save.isFile && runCatching { SaveBackups.snapshot(save, force = true) }.isSuccess
                    Toast.makeText(this, if (ok) "Backed up" else "No save to back up yet", Toast.LENGTH_SHORT).show()
                }
            },
            onView = { v -> if (v != 0) prefs.homeListView = v; ropeView = v },
            onTab = { i -> views.shown.getOrNull(i)?.let { pickQuickView(it) } },
            onControl = { i -> ropeSheetFilter = i == 2; ropeOrderFiles = playOrders.store.files(); ropeSheetOpen = true },
            onSheetClose = { ropeSheetOpen = false },
            onSheetPick = pick@{ row, chip ->
                val origTab = quickView == LibraryView.ORIGINALS
                if (!ropeSheetFilter && quickView == LibraryView.PLAY_ORDER) { // another play order: the tab's games change with it
                    if (row == 0) {
                        playOrders.store.setActive(if (chip == 0) "" else ropeOrderFiles.getOrNull(chip - 1) ?: return@pick)
                        revision++
                    }
                    ropeSheetOpen = false
                    return@pick
                }
                if (!ropeSheetFilter && origTab && (row == 3 || ropeOriginalsLook != 0)) {
                    // A look picked, or SORT AND GROUP's own rows in one (back to Plain with that pick).
                    val own = ropeArrange[ropeView] ?: LibraryArrange.decode(prefs.homeArrange(ropeView), ropeView)
                    when (row) {
                        0 -> LibraryArrange.Sort.entries.getOrNull(chip)?.let { setArrange(ropeView, own.copy(sort = it, desc = false)) }
                        1 -> setArrange(ropeView, own.copy(desc = chip == 1))
                        2 -> LibraryArrange.Group.entries.getOrNull(chip)?.let { setArrange(ropeView, own.copy(group = it, collapsed = emptyList())) }
                        3 -> if (chip !in ORIGINALS_LOOKS.indices) return@pick
                        else -> { ropeSheetOpen = false; return@pick }
                    }
                    ropeOriginalsLook = if (row == 3) chip else 0
                    prefs.originalsLook = ropeOriginalsLook
                    return@pick
                }
                val a = ownArr // a look's or PLAY ORDER's own order is never kept as the player's
                val filters = ropeFilterRows
                val next = when {
                    ropeSheetFilter && row < filters.size -> filters[row].second.getOrNull(chip)?.let { a.toggleFilter(filters[row].first, it) } ?: a
                    ropeSheetFilter && chip == 1 -> a.copy(tags = emptyList()) // Clear all
                    !ropeSheetFilter && row == 0 -> LibraryArrange.Sort.entries.getOrNull(chip)?.let { if (it == a.sort) a else a.copy(sort = it, desc = false) } ?: a
                    !ropeSheetFilter && row == 1 -> a.copy(desc = chip == 1)
                    !ropeSheetFilter && row == 2 -> LibraryArrange.Group.entries.getOrNull(chip)?.let { a.copy(group = it, collapsed = emptyList()) } ?: a
                    else -> { ropeSheetOpen = false; a }
                }
                setArrange(ropeView, next)
            },
            onSection = { i ->
                (if (ropeView == 0) null else LibraryArrange.arrange(shownGames.mapNotNull { index[it] }.map { arrangeItems[it] }, arr).sections.getOrNull(i))
                    ?.let { setArrange(ropeView, arr.toggleCollapsed(it.title)) }
            },
            onShowAll = { si -> ropeShowAll.getOrNull(si)?.let { showAll(it, arr) } },
            onTools = { ropeToolsOpen = true },
            onSearch = { searching = true },
            onSettings = { openSettings() },
            focusMemo = ropeFocusMemo,
        )
        // A window over HOME closed (the game's menu, and what it opened): the D-pad is back on the game it was on.
        val windowUp = libraryDialogOpen || ropeSheetOpen
        val wasUp = remember { booleanArrayOf(false) }
        LaunchedEffect(windowUp) {
            if (!windowUp && wasUp[0]) {
                androidx.compose.runtime.withFrameNanos { }
                ropeFocusMemo.restore()
            }
            wasUp[0] = windowUp
        }
        // Every pick-list and question over HOME in the look's cards (not the old pixel windows).
        androidx.compose.runtime.CompositionLocalProvider(com.pokedaisy.app.companion.ui.look.LocalPopupLook provides look) {
        Box(Modifier.fillMaxSize()) {
            com.pokedaisy.app.companion.ui.look.HomeScreen(look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, model, actions)
            ropeMenuFor?.let { rom -> RopeGameMenu(look, rom) }
            LibraryDialogs(m, small)
            if (ropeToolsOpen) {
                val tools = remember(revision) { libraryTools() }
                com.pokedaisy.app.companion.ui.look.LookPicker(
                    look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, "TOOLS", tools.map { it.label }, "",
                    onPick = { label -> ropeToolsOpen = false; tools.firstOrNull { it.label == label }?.open?.invoke() },
                    onDismiss = { ropeToolsOpen = false },
                    badge = { label -> tools.firstOrNull { it.label == label }?.newBadge },
                )
            }
        }
        }
    }

    /** A game's menu on HOME (X, a long press): its options as the look's list card, the same as the desktop's GAME
     * OPTIONS. The D-pad walks it, A picks, B closes it. */
    @Composable
    private fun RopeGameMenu(look: com.pokedaisy.app.companion.ui.look.RopeLook, rom: File) {
        val items = remember(rom, revision) { romMenuItems(rom, { renaming = rom }, { deleting = rom }) }
        com.pokedaisy.app.companion.ui.look.LookSelect(
            look, com.pokedaisy.app.companion.ui.theme.DarkMode.on,
            com.pokedaisy.app.companion.ui.look.shortGameName(romLabel(rom)), items, null,
            label = { it.label },
            onPick = { item -> ropeMenuFor = null; item.onClick() },
            onDismiss = { ropeMenuFor = null },
            newTag = { it.isNew },
            twoColumnsFrom = 9,
        )
    }

    /** HOME in a Ropeaway look, with a controller: X the game's menu, Y Settings, START search, SELECT or RT the next view
     * (Shelves, Grid, List), LT the one before, L / R the collection. The D-pad and A move and press as Compose's focus does. True =
     * handled (its key up too, so Android's own fallback for the button never follows). */
    private fun ropeHomeKey(event: KeyEvent): Boolean {
        val code = event.keyCode
        if (code !in ROPE_HOME_KEYS) return false
        if (event.action != KeyEvent.ACTION_DOWN || event.repeatCount != 0) return true
        when (code) {
            KeyEvent.KEYCODE_BUTTON_X -> ropeCurrent?.let { ropeMenuFor = it }
            KeyEvent.KEYCODE_BUTTON_Y -> openSettings()
            KeyEvent.KEYCODE_BUTTON_START -> searching = true
            KeyEvent.KEYCODE_BUTTON_SELECT -> ropeStepView(1)
            KeyEvent.KEYCODE_BUTTON_L2 -> ropeStepView(-1)
            KeyEvent.KEYCODE_BUTTON_R2 -> ropeStepView(1)
            KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1 -> {
                val views = ropeViews
                if (views.size > 1) {
                    val i = views.indexOf(quickView)
                    val next = (i.coerceAtLeast(0) + (if (code == KeyEvent.KEYCODE_BUTTON_R1) 1 else -1) + views.size) % views.size
                    pickQuickView(views[next])
                }
            }
        }
        return true
    }

    private var ropeViewStepAt = 0L
    private var ropeTriggerDown = false

    /** HOME's view one step on (Shelves, Grid, List round; [dir] -1 goes back), saved. A pad that sends a trigger as a
     * key and as an axis steps once, not twice. */
    private fun ropeStepView(dir: Int) {
        val now = android.os.SystemClock.uptimeMillis()
        if (now - ropeViewStepAt < 200) return
        ropeViewStepAt = now
        val v = (ropeView + dir + 3) % 3
        if (v != 0) prefs.homeListView = v
        ropeView = v
    }

    /** LT / RT as axes (Retroid's and many pads' triggers send no keys): HOME's view back / on, once a pull. */
    private fun ropeTriggerAxes(event: MotionEvent): Boolean {
        val l = maxOf(event.getAxisValue(MotionEvent.AXIS_LTRIGGER), event.getAxisValue(MotionEvent.AXIS_BRAKE))
        val r = maxOf(event.getAxisValue(MotionEvent.AXIS_RTRIGGER), event.getAxisValue(MotionEvent.AXIS_GAS), event.getAxisValue(MotionEvent.AXIS_THROTTLE))
        val pulled = l > 0.7f || r > 0.7f
        val fresh = pulled && !ropeTriggerDown
        ropeTriggerDown = pulled
        if (fresh) ropeStepView(if (r > l) 1 else -1)
        return false // the event goes on: nothing else here takes the triggers
    }

    /** SORT AND GROUP's choice a view (Shelves, Grid, List), read from [Prefs.homeArrange] once. */
    private val ropeArrange = androidx.compose.runtime.mutableStateMapOf<Int, LibraryArrange.Arrange>()
    private var ropeSheetOpen by mutableStateOf(false)
    /** What each shelf's Show all opens ("recent", "favorites", "all", "group:<title>"), shelf by shelf. */
    private val ropeShowAll = ArrayList<String>()
    /** The sheet is FILTER's (its rows), not SORT AND GROUP's. */
    private var ropeSheetFilter by mutableStateOf(false)
    /** FILTER's sheet: each row's filter row and its chips' words. */
    private var ropeFilterRows: List<Pair<LibraryArrange.Facet, List<String>>> = emptyList()
    /** Show all on a group's shelf: the group Grid / List scrolls to (the token makes each jump new). */
    private var ropeJumpGroup by mutableStateOf("")
    private var ropeJumpToken by mutableStateOf(0)

    private fun setArrange(view: Int, a: LibraryArrange.Arrange) {
        ropeArrange[view] = a
        prefs.setHomeArrange(view, a.encode())
    }

    /** A shelf's Show all: its games in Grid or List (whichever was last open), in the order the shelf meant. */
    private fun showAll(code: String, cur: LibraryArrange.Arrange) {
        val target = if (prefs.homeListView == 2) 2 else 1
        val want = ropeArrange[target] ?: LibraryArrange.decode(prefs.homeArrange(target), target)
        ropeJumpGroup = ""
        val next = when {
            code == "recent" -> {
                // The last played first, not grouped (Status is the play status now).
                want.copy(sort = LibraryArrange.Sort.PLAYED, desc = false, group = LibraryArrange.Group.NONE, tags = emptyList(), collapsed = emptyList())
            }
            code == "favorites" -> { pickQuickView(LibraryView.FAVORITES); want }
            code.startsWith("group:") -> {
                ropeJumpGroup = code.removePrefix("group:")
                want.copy(sort = cur.sort, desc = cur.desc, group = cur.group, tags = cur.tags, collapsed = emptyList())
            }
            else -> want.copy(sort = cur.sort, desc = cur.desc, tags = cur.tags)
        }
        setArrange(target, next)
        ropeJumpToken++
        ropeView = target
    }

    /** [rom] as SORT AND GROUP sees it. */
    private fun arrangeItem(rom: File, played: Long, status: Int): LibraryArrange.Item {
        val facts = factsFor(rom)
        val info = com.pokedaisy.app.companion.ui.look.RopeGameInfo.find(facts.label)
        val platform = when (platformOf(rom)) {
            RomCategory.GB -> LibraryArrange.Platform.GB
            RomCategory.GBC -> LibraryArrange.Platform.GBC
            RomCategory.NDS -> LibraryArrange.Platform.NDS
            RomCategory.N3DS -> LibraryArrange.Platform.N3DS
            RomCategory.SWITCH -> LibraryArrange.Platform.SWITCH
            RomCategory.PC -> LibraryArrange.Platform.PC
            RomCategory.ANDROID -> LibraryArrange.Platform.ANDROID
            RomCategory.STREAM -> LibraryArrange.Platform.STREAM
            RomCategory.CLOUD -> LibraryArrange.Platform.CLOUD
            else -> LibraryArrange.Platform.GBA
        }
        val type = when {
            platform == LibraryArrange.Platform.PC -> LibraryArrange.Type.FAN_GAME
            facts.category == RomCategory.HACK || info?.kind == "romhack" -> LibraryArrange.Type.ROMHACK
            else -> LibraryArrange.Type.ORIGINAL
        }
        val difficulty = when (info?.difficulty) { null -> -1; "Hardcore" -> 2; "Harder" -> 1; else -> 0 }
        // Its phase in the play order in use (PLAY ORDER's shelves, Group by Phase).
        val order = playOrders.store.current()
        val rank = PlayOrders.rank(order, PlayOrders.keys(facts.label, info))
        val phase = order.games.getOrNull(rank)?.phase?.takeIf { it in order.phases.indices } ?: -1
        val phaseTitle = if (phase < 0) null else LibraryArrange.phaseTitle(phase, order.phases[phase].name)
        return LibraryArrange.Item(
            name = com.pokedaisy.app.companion.ui.look.shortGameName(facts.label),
            platform = platform, played = played, added = RomAdded.addedAt(this, rom) ?: 0L,
            difficulty = difficulty,
            playRank = rank,
            type = type, region = info?.region.orEmpty(),
            tags = LibraryArrange.featuresOf(info?.tags.orEmpty()),
            creatures = info?.creatures, base = info?.base, release = info?.status,
            companion = if (rom.absolutePath in unsupportedRoms) "Play only" else info?.android,
            status = PlayStatus.TITLES.getOrNull(status) ?: PlayStatus.TITLES[0], statusRank = status.coerceIn(0, PlayStatus.TITLES.size - 1),
            year = info?.takeIf { it.kind == "original" }?.released?.toIntOrNull() ?: 0,
            gen = info?.takeIf { it.kind == "original" }?.gen?.toIntOrNull() ?: 0,
            phase = phase.coerceAtLeast(0), phaseTitle = phaseTitle,
        )
    }

    /** PLAY STATUS's tag on a card: every one but NEW, in the desktop's colours. */
    private fun statusTag(status: Int): com.pokedaisy.app.companion.ui.look.HomeTag? {
        if (status == PlayStatus.NEW || status !in 0 until PlayStatus.COUNT) return null
        val kind = when (status) {
            PlayStatus.UP_NEXT -> com.pokedaisy.app.companion.ui.look.HomeTagKind.TAN
            PlayStatus.PLAYING -> com.pokedaisy.app.companion.ui.look.HomeTagKind.GREEN
            PlayStatus.DONE -> com.pokedaisy.app.companion.ui.look.HomeTagKind.PURPLE
            else -> com.pokedaisy.app.companion.ui.look.HomeTagKind.PLAIN
        }
        return com.pokedaisy.app.companion.ui.look.HomeTag(PlayStatus.TITLES[status], kind)
    }

    /** The card's tags, as on the desktop: Hard (red), the creatures, the first of its own; else ROMHACK / the console. */
    private fun ropeTags(category: RomCategory?, info: com.pokedaisy.app.companion.ui.look.RopeGameInfo?): List<com.pokedaisy.app.companion.ui.look.HomeTag> {
        return buildList {
            if (category == RomCategory.HACK) add(com.pokedaisy.app.companion.ui.look.HomeTag("Romhack", com.pokedaisy.app.companion.ui.look.HomeTagKind.PURPLE))
            if (info == null) return@buildList
            if (info.difficulty == "Harder" || info.difficulty == "Hardcore") add(com.pokedaisy.app.companion.ui.look.HomeTag(if (info.difficulty == "Hardcore") "Hardcore" else "Hard", com.pokedaisy.app.companion.ui.look.HomeTagKind.RED))
            if (info.creatures.isNotEmpty()) add(com.pokedaisy.app.companion.ui.look.HomeTag(info.creatures, com.pokedaisy.app.companion.ui.look.HomeTagKind.GREEN))
            info.tags.firstOrNull()?.let { add(com.pokedaisy.app.companion.ui.look.HomeTag(it, com.pokedaisy.app.companion.ui.look.HomeTagKind.TAN)) }
        }
    }

    /** A no-art card's two colours, by console. */
    private fun ropeCardColors(p: RomCategory?): Pair<androidx.compose.ui.graphics.Color, androidx.compose.ui.graphics.Color> = when (p) {
        RomCategory.GB -> androidx.compose.ui.graphics.Color(0xFF4F5B3A) to androidx.compose.ui.graphics.Color(0xFFA8B87A)
        RomCategory.GBC -> androidx.compose.ui.graphics.Color(0xFF7A3B8A) to androidx.compose.ui.graphics.Color(0xFFE08AD0)
        RomCategory.NDS -> androidx.compose.ui.graphics.Color(0xFF4A4A5A) to androidx.compose.ui.graphics.Color(0xFFB8B8C8)
        RomCategory.N3DS -> androidx.compose.ui.graphics.Color(0xFF7A1F2B) to androidx.compose.ui.graphics.Color(0xFFE07A86)
        RomCategory.PC -> androidx.compose.ui.graphics.Color(0xFF2F5E36) to androidx.compose.ui.graphics.Color(0xFF8CCB8F)
        RomCategory.SWITCH -> androidx.compose.ui.graphics.Color(0xFF8C1C1C) to androidx.compose.ui.graphics.Color(0xFFE8605A)
        RomCategory.ANDROID -> androidx.compose.ui.graphics.Color(0xFF245A3A) to androidx.compose.ui.graphics.Color(0xFF7FCF9A)
        RomCategory.STREAM -> androidx.compose.ui.graphics.Color(0xFF1F3F73) to androidx.compose.ui.graphics.Color(0xFF6FA0E0)
        RomCategory.CLOUD -> androidx.compose.ui.graphics.Color(0xFF3E6A12) to androidx.compose.ui.graphics.Color(0xFF9AD04A)
        else -> androidx.compose.ui.graphics.Color(0xFF3B2F8F) to androidx.compose.ui.graphics.Color(0xFF8A7FE0)
    }

    @Composable
    private fun LibraryScreen() {
        @Suppress("UNUSED_EXPRESSION") revision
        val m = rememberGbaTextMetrics()
        val small = rememberGbaTextMetrics(textScale = 1f)
        val library = remember(revision, sort, unsupportedRoms, searchQuery) { sortLibrary(this@LibraryActivity, prefs, shownRoms(), sort) }
        // Each game's console (a hack's is its base game's), once per revision: the quick views filter on it.
        val views = remember(revision, library) { quickViewsOf(library) }
        val view = views.open(quickView)
        val roms = views.games(view)

        val density = androidx.compose.ui.platform.LocalDensity.current
        val tools = remember(revision) { libraryTools() }
        val toolsNew = tools.any { it.newBadge != null }
        val pickSection: (com.pokedaisy.app.companion.ui.LibrarySection) -> Unit = { s ->
            when (s) {
                com.pokedaisy.app.companion.ui.LibrarySection.GAMES -> toolsOpen = false
                com.pokedaisy.app.companion.ui.LibrarySection.TOOLS -> toolsOpen = true
                com.pokedaisy.app.companion.ui.LibrarySection.SETTINGS -> openSettings()
            }
        }
        val section = if (toolsOpen) com.pokedaisy.app.companion.ui.LibrarySection.TOOLS else com.pokedaisy.app.companion.ui.LibrarySection.GAMES
        // BACK on TOOLS goes back to the games, not out of the app.
        BackHandler(enabled = toolsOpen) { toolsOpen = false }
        // Grid / List opened from Ropeaway's HOME: BACK is HOME again.
        BackHandler(enabled = !toolsOpen && ropeView != 0 && searchQuery.isEmpty()) { ropeView = 0 }
        // BACK with a search on shows the whole library again.
        BackHandler(enabled = !toolsOpen && searchQuery.isNotEmpty()) { search("") }
        androidx.compose.foundation.layout.BoxWithConstraints(modifier = Modifier.fillMaxSize().onSizeChanged { screenSize = with(density) { DpSize(it.width.toDp(), it.height.toDp()) } }) {
            // The window's own shape from the first frame (screenSize is only known after one: an upright phone showed the
            // rail for a frame before its bar).
            val wide = maxWidth >= maxHeight
            AppBackdrop(logos = true)
            // A wide screen: GAMES / TOOLS / SETTINGS down the left, the library beside it.
            Row(Modifier.fillMaxSize()) {
            if (wide) com.pokedaisy.app.companion.ui.LibraryNav(
                section, vertical = true, m, small, toolsBadge = toolsNew && !toolsOpen, top = SCREEN_MARGIN, onPick = pickSection,
            )
            // The lists scroll to the screen's edges (their margin is padding inside them), so a card
            // slides off the screen rather than being cut at an inner box's edge.
            Column(modifier = Modifier.weight(1f).fillMaxHeight()) {
                OptionTitleWindow(if (narrowHeader && !toolsOpen) "" else "ROPEAWAY", m, Modifier.padding(start = SCREEN_MARGIN, end = SCREEN_MARGIN, top = SCREEN_MARGIN), leading = {
                    PixelArt(LOGO_ROWS, LOGO_PALETTE, Modifier.size(m.lineHeight))
                }) {
                    // TOOLS has no games to sort, show, add or refresh: HELP alone.
                    if (!toolsOpen) {
                    // The header's first button: where UP from the top of the games lands.
                    HeaderIcon(Icons.AutoMirrored.Filled.Sort, tr("Sort"), m, Modifier.focusRequester(headerFirst)) { pickingSort = true }
                    androidx.compose.runtime.DisposableEffect(Unit) {
                        headerFirstAttached = true
                        onDispose { headerFirstAttached = false }
                    }
                    HeaderIcon(Icons.Filled.Search, tr("SEARCH"), m) { searching = true }
                    HeaderIcon(if (gridView) Icons.AutoMirrored.Filled.ViewList else Icons.Filled.GridView, tr("Toggle view"), m) {
                        gridView = !gridView
                    }
                    HeaderIcon(Icons.Filled.Add, tr("Add games"), m) { addMenu = true }
                    HeaderIcon(Icons.Filled.Refresh, tr("Refresh"), m) { refreshLibrary() }
                    }
                    // The manual (Settings > HELP), on its own.
                    HeaderIcon(Icons.AutoMirrored.Filled.HelpOutline, tr("Help"), m) {
                        startActivity(Intent(this@LibraryActivity, SettingsActivity::class.java).putExtra(SettingsActivity.EXTRA_SCREEN, SettingsActivity.SCREEN_HELP))
                    }
                    // SETTINGS is the rail's / bar's.
                }
                Spacer(Modifier.height(m.u * (if (library.isNotEmpty() || toolsOpen) 8 else 4)))
                SearchStrip(m)

                if (library.isNotEmpty() && !toolsOpen) {
                    com.pokedaisy.app.companion.ui.QuickViewPills(
                        views.shown, view, views.counts, m, small,
                        onPick = ::pickQuickView,
                        contentPadding = PaddingValues(horizontal = SCREEN_MARGIN),
                        focusRequester = quickViewFocus,
                    )
                    androidx.compose.runtime.DisposableEffect(Unit) {
                        quickViewFocusAttached = true
                        onDispose { quickViewFocusAttached = false }
                    }
                    Spacer(Modifier.height(m.u * 8))
                }

                if (toolsOpen) {
                    com.pokedaisy.app.companion.ui.ToolsPage(
                        tools, m, small,
                        contentPadding = PaddingValues(start = SCREEN_MARGIN, end = SCREEN_MARGIN, bottom = SCREEN_MARGIN),
                        modifier = Modifier.weight(1f),
                    )
                } else if (library.isNotEmpty() && roms.isEmpty()) {
                    OptionListWindow(m, Modifier.fillMaxWidth().padding(horizontal = SCREEN_MARGIN)) {
                        GbaText(
                            emptyViewText(view),
                            OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE,
                            modifier = Modifier.padding(m.u * 4),
                        )
                    }
                } else if (roms.isEmpty()) {
                    OptionListWindow(m, Modifier.fillMaxWidth().padding(horizontal = SCREEN_MARGIN)) {
                        GbaText(
                            if (searchQuery.isNotBlank()) tr("No games match your search.")
                            else if (systemsHideAll()) tr("Your games' systems are turned off. Settings > LIBRARY > SYSTEMS ON HOME shows them again.")
                            else tr(
                                "No ROMs yet. Tap + to add a ROM file (a .gba, .zip or .7z) or your ROMs folders, or drop files into {0}",
                                "Android/data/$packageName/files/roms/",
                            ),
                            OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE,
                            modifier = Modifier.padding(m.u * 4),
                        )
                    }
                } else if (gridView) {
                    // A list of its own per view: another view starts at its top, not at the last one's first game.
                    androidx.compose.runtime.key(view) {
                        RomGrid(
                            roms, m, small,
                            modifier = Modifier.weight(1f),
                            onRename = { renaming = it },
                            onDelete = { deleting = it },
                        )
                    }
                } else {
                    androidx.compose.runtime.key(view) {
                        RomList(
                            roms, m, small,
                            modifier = Modifier.weight(1f),
                            onRename = { renaming = it },
                            onDelete = { deleting = it },
                        )
                    }
                }
                // A tall screen: GAMES / TOOLS / SETTINGS along the bottom.
                if (!wide) com.pokedaisy.app.companion.ui.LibraryNav(
                    section, vertical = false, m, small, toolsBadge = toolsNew && !toolsOpen, onPick = pickSection,
                )
            }
            }

            LibraryDialogs(m, small)
            GameLoadingCover(m)
        }
    }

    /**
     * While a game is got ready to start ([preparing]: a big DS cart's checksum, an archive unpacked - White 2 took ~6 s):
     * the library dimmed, the app's rocking Poké Ball and the game's name over it, and every tap swallowed (keys too, in
     * [dispatchKeyEvent]). It replaced a toast that let the library go on being used meanwhile (the user's call, 2026-11-03).
     */
    @Composable
    private fun GameLoadingCover(m: GbaTextMetrics) {
        val rom = preparing ?: return
        // Fades in, so a game that's ready at once never flashes it.
        val shown = remember { androidx.compose.animation.core.Animatable(0f) }
        LaunchedEffect(rom) { shown.animateTo(1f, androidx.compose.animation.core.tween(180)) }
        val noTaps = remember { MutableInteractionSource() }
        Box(
            Modifier.fillMaxSize()
                .graphicsLayer { alpha = shown.value }
                .background(Color.Black.copy(alpha = 0.7f))
                .clickable(interactionSource = noTaps, indication = null) {},
            contentAlignment = Alignment.Center,
        ) {
            Column(horizontalAlignment = Alignment.CenterHorizontally) {
                // The loader draws at three GBA pixels a ball pixel: its ball, shadow and dots are ~66 tall.
                Box(Modifier.size(m.u * 60, m.u * 72)) { com.pokedaisy.app.companion.ui.DsLoader() }
                Spacer(Modifier.height(m.u * 14))
                GbaText(tr("Getting {0} ready…", romLabel(rom)), Color.White, Color.Black.copy(alpha = 0.5f), m)
            }
        }
    }

    /** The header's +: one ROM file, a ROMs folder (several can be linked), or the folders linked so far. */
    private enum class AddChoice(val label: String) {
        FILE(tk("ADD A ROM FILE")), FOLDER(tk("ADD A ROMS FOLDER")), MANAGE(tk("MANAGE ROMS FOLDERS")), PATCH(tk("PATCH A ROM")),
    }

    /** The + menu is up (internal for ui-preview). */
    internal var addMenu by mutableStateOf(false)

    private fun pickAdd(choice: AddChoice) {
        addMenu = false
        when (choice) {
            AddChoice.FILE -> importRom.launch(arrayOf("*/*"))
            AddChoice.FOLDER -> chooseRomsFolder()
            AddChoice.MANAGE -> startActivity(
                Intent(this, SettingsActivity::class.java).putExtra(SettingsActivity.EXTRA_SCREEN, SettingsActivity.SCREEN_ROMS_FOLDERS),
            )
            AddChoice.PATCH -> pickPatch.launch(arrayOf("*/*"))
        }
    }

    /** ADD A ROMS FOLDER: folders are opened by raw path, so All files access comes first (onResume picks up from there). */
    private fun chooseRomsFolder() {
        if (!StorageAccess.hasAllFilesAccess(this)) {
            awaitingFolderAccess = true
            StorageAccess.requestAllFilesAccess(this)
            return
        }
        pickRomsFolder.launch(null)
    }

    /** ADD A ROMS FOLDER is waiting on Android's All files access page. */
    private var awaitingFolderAccess = false

    /** Every window that opens over the library (the classic view or the launcher's main screen). */
    @Composable
    private fun LibraryDialogs(m: GbaTextMetrics, small: GbaTextMetrics) {
        Box(Modifier.fillMaxSize()) {
            if (addMenu) {
                OptionSelector(
                    tr("ADD GAMES"), AddChoice.entries.toList(), AddChoice.FILE, { tr(it.label) }, m,
                    onPick = ::pickAdd,
                    onDismiss = { addMenu = false },
                    badge = { if (it == AddChoice.PATCH) com.pokedaisy.app.companion.NewFeatures.run { badge(ROM_PATCH) ?: badge(XDELTA_PACKED) } else null },
                )
            }
            if (searching) SearchWindow(m, small)
            statusPickFor?.let { rom ->
                val now = remember(rom) { PlayStatus.read(filesDir, rom).status }
                OptionSelector(
                    tr("STATUS: {0}", com.pokedaisy.app.companion.ui.look.shortGameName(romLabel(rom))), (0 until PlayStatus.COUNT).toList(), now, { tr(PlayStatus.NAMES[it]) }, m,
                    onPick = { statusPickFor = null; setPlayStatus(rom, it) },
                    onDismiss = { statusPickFor = null },
                    detail = { tr(PlayStatus.HINTS[it]) },
                )
            }
            if (pickingSort) {
                OptionSelector(
                    tr("SORT BY"), LibrarySort.entries.toList(), sort, { tr(it.label) }, m,
                    onPick = { sort = it; prefs.librarySort = it.id; pickingSort = false; refreshLauncherGames() },
                    onDismiss = { pickingSort = false },
                )
            }

            renaming?.let { rom ->
                RenameDialog(
                    current = romLabel(rom),
                    m = m, small = small,
                    onDismiss = { renaming = null },
                    onConfirm = { name ->
                        prefs.setRomDisplayName(rom, name.takeIf { it != GameTitles.defaultLabel(this@LibraryActivity, rom) })
                        renaming = null
                        bump()
                    },
                )
            }

            coverPickerFor?.let { rom ->
                CoverPicker(
                    rom = rom,
                    displayName = romLabel(rom),
                    source = coverSourceOverride ?: LibraryCoverSource(
                        prefs.steamGridDbApiKey, prefs.raWebApiKey,
                        GameMedia.root(this@LibraryActivity).takeIf { ScreenScraperClient.enabled },
                    )
                        .takeIf { prefs.steamGridDbApiKey != null || prefs.raWebApiKey != null || prefs.screenScraperAccount != null },
                    saving = coverSaving,
                    error = coverError,
                    m = m, small = small,
                    onPick = { icon -> saveSteamGridCover(rom, icon) },
                    onDismiss = { if (!coverSaving) coverPickerFor = null },
                )
            }

            pendingImport?.let { p ->
                OptionConfirm(
                    title = tr("NOT SUPPORTED"),
                    message = tr(
                        "{0} isn't supported by the second screen: the game plays, but the companion can't show its party, map, items or battles. Add it anyway?",
                        p.name.substringBeforeLast('.'),
                    ),
                    confirmLabel = if (p.play) tr("PLAY") else tr("ADD"),
                    m = m,
                    onDismiss = { p.tmp.delete(); pendingImport = null },
                    onConfirm = { pendingImport = null; finishImport(p) },
                )
            }

            gameInfo?.let { info -> GameInfoDialog(
                    info, m, small, onDismiss = { gameInfo = null },
                    onOpenUrl = { url -> runCatching { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) } },
                    onForgetBestEffort = { sha1 ->
                        com.pokedaisy.app.companion.data.BestEffortStore.forget(sha1)
                        gameInfo = null
                        rescanRomsFolder()
                    },
                    onPickGame = { gp, id ->
                        val store = com.pokedaisy.app.companion.data.BestEffortStore
                        when (id) {
                            GAME_AUTO -> store.forget(gp.sha1)
                            GAME_NONE -> store.decline(gp.sha1)
                            // Its ROM-side parts are checked when the game next runs (the companion's sampler).
                            else -> com.pokedaisy.app.companion.data.BestEffort.candidate(id)?.let { c ->
                                store.save(gp.sha1, com.pokedaisy.app.companion.data.BestEffort.Match(c, full = false, off = emptySet(), score = 0), com.pokedaisy.app.companion.data.BestEffortStore.Source.PICKED, verified = false)
                            }
                        }
                        gameInfo = null
                        rescanRomsFolder()
                    },
                ) }

            playOrders.Draw(m, small)

            PatchWindow(
                patcher, m, small,
                onPlay = ::play,
                onAskSupport = { rom -> Thread({ val url = RomSupportRequest.url(rom); runOnUiThread { openUrl(url) } }, "pokedaisy-support-url").start() },
            )

            UpdateDialog(updates, m, small)
            UpdateDialog(switchInstall, m, small)

            // After any update offer, before the other one-time windows: this update's news.
            whatsNew?.takeIf { whatsNewShown }?.let { notes ->
                // Shown = seen, whatever the answer: only once per version.
                LaunchedEffect(notes) { prefs.whatsNewSeen = notes.version }
                com.pokedaisy.app.companion.ui.WhatsNewWindow(
                    notes, m, small,
                    onReleasePage = { openUrl("${AppUpdater.RELEASES_PAGE}/tag/${AppUpdater.TAG_PREFIX}${notes.version}") },
                    onClose = { whatsNew = null },
                )
            }

            // After any update offer, never over setup (this screen isn't composed then).
            if (crashAsk && updates.release == null && !whatsNewShown && !supportShown) {
                // Shown = asked, whatever the answer (or none, if the app goes away): only once.
                LaunchedEffect(Unit) { prefs.crashReportsAsked = true }
                OptionConfirm(
                    title = tr("CRASH REPORTS?"),
                    message = tr(
                        "When Ropeaway crashes, it can send a report so the bug gets fixed sooner: the device model, Android version and where the app crashed. Never your ROMs, saves or anything personal. You can change this any time in Settings.",
                    ),
                    confirmLabel = tr("SEND REPORTS"),
                    cancelLabel = tk("NO THANKS"),
                    m = m,
                    onDismiss = { crashAsk = false },
                    onConfirm = { crashAsk = false; CrashReports.setEnabled(prefs, true) },
                )
            }

            // The support window, alone: never with an update offer, WHAT'S NEW or setup. A site or NO THANKS ends it;
            // REMIND ME LATER (or BACK, a tap outside) asks again after 5 more hours of play.
            if (supportShown) {
                com.pokedaisy.app.companion.ui.SupportWindow(
                    m, small,
                    onSite = { site -> prefs.supportAskDone = true; supportAsk = false; openUrl(site.url) },
                    onLater = { prefs.supportAskAt = com.pokedaisy.app.companion.SupportAsk.remindAt(prefs.playMillis); supportAsk = false },
                    onNoThanks = { prefs.supportAskDone = true; supportAsk = false },
                )
            }

            // A limited-time theme's dates have come: once per window, alone like the support window, after it.
            if (seasonalShown) seasonalTheme?.let { theme ->
                val window = theme.windowOn()
                if (window == null) { seasonalTheme = null; return@let }
                // Shown = told, whatever the answer: once per window.
                LaunchedEffect(theme.id) {
                    prefs.seasonalThemesShown = prefs.seasonalThemesShown + com.pokedaisy.app.companion.ui.theme.announceKey(theme, window)
                }
                com.pokedaisy.app.companion.ui.SeasonalThemeWindow(
                    theme, window.endInclusive, m, small,
                    onTry = { com.pokedaisy.app.companion.ui.theme.pickTheme(this@LibraryActivity, theme); seasonalTheme = null },
                    onNoThanks = { seasonalTheme = null },
                )
            }

            // After the crash-reports question, one at a time.
            if (expandIntro && setup == null && !crashAsk && updates.release == null && !whatsNewShown && !supportShown && !seasonalShown) {
                com.pokedaisy.app.companion.ui.ExpandIntro(
                    m, small,
                    onTurnOn = {
                        prefs.gameAspect = com.pokedaisy.app.companion.GameAspect.WIDE
                        prefs.expandIntroSeen = true
                        expandIntro = false
                    },
                    onNotNow = { prefs.expandIntroSeen = true; expandIntro = false },
                )
            }

            // After EXPAND's, one at a time: which battle screen.
            if (battleStyleIntroShown) {
                com.pokedaisy.app.companion.ui.BattleStyleIntro(
                    m, small, com.pokedaisy.app.companion.BattleStyle.of(prefs.battleStyle),
                    onPick = { prefs.battleStyle = it.id; prefs.battleStyleAsked = true; battleStyleIntro = false },
                    onDismiss = { prefs.battleStyleAsked = true; battleStyleIntro = false },
                )
            }

            slotPick?.let { sp ->
                OptionSelector(
                    tr("SAVE SLOTS"), (1..SaveSlots.COUNT).toList(), sp.active, { sp.labels[it - 1] }, m,
                    onPick = { n -> slotPick = null; slotAct = SlotAct(sp, n) },
                    onDismiss = { slotPick = null },
                )
            }

            slotAct?.let { sa ->
                val sp = sa.pick
                val empty = sp.empty[sa.n - 1]
                // 0 PLAY, 1 UPLOAD A SAVE FILE, 2 MOVE TO ANOTHER SLOT
                val acts = buildList {
                    if (sa.n != sp.active) add(0)
                    if (SaveImport.systemOf(sp.rom) != SaveImport.System.NONE) add(1)
                    if (!empty) add(2)
                }
                OptionSelector(
                    sp.labels[sa.n - 1], acts, -1,
                    { when (it) { 0 -> if (empty) tr("START A NEW GAME HERE") else tr("PLAY THIS SAVE"); 1 -> tr("UPLOAD A SAVE FILE"); else -> tr("MOVE TO ANOTHER SLOT") } },
                    m,
                    onPick = { a ->
                        slotAct = null
                        when (a) {
                            0 -> slotSwitch = SlotSwitch(sp.rom, sa.n, empty)
                            1 -> { saveTarget = sp.rom; saveSlotTarget = sa.n; pickSaveFile.launch(arrayOf("*/*")) }
                            else -> slotMove = sa
                        }
                    },
                    onDismiss = { slotAct = null },
                    note = if (sa.n == sp.active) tr("This is the save in play.") else null,
                    detail = { when (it) { 1 -> if (empty) tr("Another emulator's save too. It becomes this slot's save.") else tr("This slot's save is kept beside it first."); 2 -> tr("The two slots trade places. Nothing is copied."); else -> null } },
                )
            }

            slotMove?.let { sa ->
                val sp = sa.pick
                OptionSelector(
                    tr("MOVE TO WHICH SLOT?"), (1..SaveSlots.COUNT).filter { it != sa.n }, -1, { sp.labels[it - 1] }, m,
                    onPick = { to -> slotMove = null; moveSlot(sp.rom, sa.n, to) },
                    onDismiss = { slotMove = null },
                )
            }

            slotSwitch?.let { sw ->
                OptionConfirm(
                    title = tr("PLAY SLOT {0}?", sw.to),
                    message = (if (sw.empty) tr("Slot {0} is empty: the game starts a new adventure there.", sw.to) else tr("The game starts from slot {0}'s save next time.", sw.to)) +
                        " " + tr("The save you play now is kept in its slot, with its save states, and backed up first."),
                    confirmLabel = tr("PLAY SLOT {0}", sw.to),
                    m = m,
                    onDismiss = { slotSwitch = null },
                    onConfirm = { slotSwitch = null; switchSlot(sw.rom, sw.to) },
                )
            }

            syncAsk?.let { a -> SyncQuestion(a, m) }

            backupPick?.let { b ->
                OptionSelector(
                    tr("RESTORE BACKUP"), b.files.indices.toList(), -1, { backupLabel(b.files[it]) }, m,
                    onPick = { backupPick = null; readBackup(b.rom, b.files[it]) },
                    onDismiss = { backupPick = null },
                )
            }

            importPick?.let { ip ->
                val allNew = ip.rows.filter { it.state == SaveImport.State.NEW }
                val options = buildList {
                    if (ip.rom == null && allNew.size > 1) add(-1)
                    addAll(ip.rows.indices)
                    if (ip.rom != null) add(-2)
                }
                OptionSelector(
                    if (ip.rom == null) tr("IMPORT SAVES") else tr("IMPORT SAVE"), options, -3,
                    { i ->
                        when (i) {
                            -1 -> tr("IMPORT ALL NEW ({0} GAMES WITH NO SAVE)", allNew.size)
                            -2 -> tr("PICK A FILE")
                            else -> importRowLabel(ip.rows[i], ip.rom == null)
                        }
                    }, m,
                    onPick = { i ->
                        when (i) {
                            -1 -> { importPick = null; importConfirm = allNew }
                            -2 -> { importPick = null; saveTarget = ip.rom; pickSaveFile.launch(arrayOf("*/*")) }
                            else -> {
                                val j = ip.rows[i]
                                val r = j.result
                                if (r is SaveImport.Result.Failed) Toast.makeText(this@LibraryActivity, r.reason, Toast.LENGTH_LONG).show()
                                else { importPick = null; importConfirm = listOf(j) }
                            }
                        }
                    },
                    onDismiss = { importPick = null },
                    note = when {
                        ip.noAccess -> tr("Grant \"All files access\" so other emulators' folders can be searched.")
                        ip.rows.isEmpty() -> tr("No saves from other emulators found for your games.")
                        else -> tr("Looked in RetroArch, DraStic, Emulation/saves and your game folders.")
                    },
                )
            }

            importConfirm?.let { list ->
                val one = list.singleOrNull()
                OptionConfirm(
                    title = if (one != null) tr("IMPORT INTO {0}?", romLabel(one.rom)) else tr("IMPORT {0} SAVES?", list.size),
                    message = if (one != null) {
                        val fixed = (one.result as? SaveImport.Result.Ok)?.fixed.orEmpty()
                        tr("{0}'s save from {1} becomes this game's save.", one.found.file.name, one.found.label) +
                            (if (fixed.isNotEmpty()) " " + tr("Fixed on the way in: {0}.", fixed.joinToString(", ")) else "") +
                            (if (one.state != SaveImport.State.NEW) " " + tr("The current save is kept as a backup (RESTORE BACKUP).") else "") +
                            " " + tr("The game starts from this save next time, not from where you left off.")
                    } else {
                        tr("Each of these games has no save yet and gets the one found for it: {0}.", list.joinToString(", ") { romLabel(it.rom) }) +
                            " " + tr("The other emulators' files are never changed.")
                    },
                    confirmLabel = tr("IMPORT"),
                    m = m,
                    onDismiss = { importConfirm = null },
                    onConfirm = { importConfirm = null; importSaves(list) },
                )
            }

            saveLoad?.let { p ->
                val name = romLabel(p.rom)
                val current = remember(p) { SavesLocation.saveFor(this@LibraryActivity, prefs, p.rom) }
                val size = p.bytes.size.toLong()
                val what = "${p.fileName} (${GameInfo.sizeLabel(size)}${GameSaves.kind(size)?.let { " · $it" } ?: ""})"
                OptionConfirm(
                    title = tr("LOAD SAVE?"),
                    message = (if (current.isFile) {
                        tr(
                            "{0}: replace its save with {1}? The current save is kept, renamed to {2}.",
                            name, what, GameSaves.backupName(current),
                        )
                    } else {
                        tr("{0} has no save yet: use {1} as its save?", name, what)
                    }) + (if (p.fixed.isNotEmpty()) " " + tr("Fixed on the way in: {0}.", p.fixed.joinToString(", ")) else "") +
                        " " + tr("The game starts from this save next time, not from where you left off.") +
                        (if (SaveImport.systemOf(p.rom) == SaveImport.System.GBA && GameSaves.kind(size) == null) " " + tr("This doesn't look like a GBA save file.") else ""),
                    confirmLabel = tr("LOAD"),
                    m = m,
                    onDismiss = { saveLoad = null },
                    onConfirm = { saveLoad = null; loadSave(p) },
                )
            }

            if (pcGamesOpen) PcGamesDialog(m, small)
            if (allAppsOpen) AllAppsDialog(m)
            if (esDeAsk) {
                OptionConfirm(
                    title = tr("EXPORT TO ES-DE?"),
                    message = tr("Close ES-DE first. Ropeaway writes the names, details and covers it knows into ES-DE's folder, with a backup, and fills in only what ES-DE doesn't have. Your ROM folders aren't changed."),
                    confirmLabel = tr("EXPORT"),
                    m = m,
                    onDismiss = { esDeAsk = false },
                    onConfirm = { esDeAsk = false; exportToEsDe() },
                )
            }
            esDeDone?.let { text ->
                // A finished export offers UPDATE ES-DE while it's off: from then on every scan exports by itself.
                val offer = esDeOffer
                OptionConfirm(
                    title = tr("EXPORT TO ES-DE"),
                    message = if (offer) text + " " + tr("Keep ES-DE up to date by itself? New games and covers then go to ES-DE each time Ropeaway checks your folders.") else text,
                    confirmLabel = if (offer) tr("KEEP IT UPDATED") else tk("OK"),
                    m = m,
                    cancelLabel = if (offer) tr("NOT NOW") else null,
                    onDismiss = { esDeDone = null; esDeOffer = false },
                    onConfirm = { if (offer) prefs.esDeAutoExport = true; esDeDone = null; esDeOffer = false },
                )
            }

            deleting?.let { rom ->
                OptionConfirm(
                    title = tr("DELETE ROM?"),
                    message = tr(
                        "{0}: removes the .{1} file. Saves and save states are kept.",
                        romLabel(rom), rom.extension,
                    ),
                    confirmLabel = tr("DELETE"),
                    m = m,
                    onDismiss = { deleting = null },
                    onConfirm = {
                        rom.delete()
                        RomAdded.forget(this@LibraryActivity, rom)
                        prefs.favoriteRoms = prefs.favoriteRoms - rom.absolutePath
                        prefs.setRomDisplayName(rom, null)
                        prefs.setRomSourcePath(rom, null)
                        prefs.setRomCoverManual(rom, false)
                        prefs.setRomCoverSource(rom, null)
                        coverFile(rom).delete()
                        GameMedia.forget(GameMedia.root(this@LibraryActivity), rom)
                        if (prefs.lastRomPath == rom.absolutePath) prefs.lastRomPath = null
                        deleting = null
                        bump()
                    },
                )
            }

            // The update's news, after the other one-time windows: ScreenScraper's game media.
            if (ssIntroShown) {
                LaunchedEffect(Unit) { prefs.screenScraperAsked = true }
                ScreenScraperIntro(
                    ssLogin, mediaSync, m, small,
                    onSignIn = { ssLogin.signIn(prefs, { r -> runOnUiThread { r() } }) { startMediaSync() } },
                    onSignUp = { openUrl(ScreenScraperClient.SIGN_UP_PAGE) },
                    onClose = { ssIntro = false },
                )
            }
        }
    }

    @Composable
    private fun HeaderIcon(
        icon: ImageVector, label: String, m: GbaTextMetrics, modifier: Modifier = Modifier,
        /** The launcher's cursor is on it (its own, not Compose focus): the focus ring. */
        cursor: Boolean = false,
        onClick: () -> Unit,
    ) {
        // A phone held upright: tighter buttons, so all six fit beside the logo (the gear was pushed off the end).
        val narrow = narrowHeader
        Spacer(Modifier.width(m.u * (if (narrow) 2 else 4)))
        OptionButton(
            null, m, onClick = onClick, modifier = modifier.gbaFocusRing(cursor, PixelRoundedShape(m.u * 3)), icon = icon,
            contentDescription = label, sidePadding = if (narrow) 4 else 8,
        )
    }

    /** The library is narrower than [NARROW_HEADER] (a phone held upright): its header drops the name, keeps the logo. */
    private val narrowHeader get() = screenSize.width > 0.dp && screenSize.width < NARROW_HEADER

    /** One of the launcher header's buttons: drawn in [LauncherList], pressed by A there ([launcherKey]). */
    private class HeaderButton(val icon: ImageVector, val label: String, val onClick: () -> Unit)

    /** The launcher's header, left to right. */
    private fun launcherHeader(): List<HeaderButton> = listOfNotNull(
        // TOOLS has no games to sort, show, add or refresh: HELP alone.
        HeaderButton(Icons.AutoMirrored.Filled.Sort, tr("Sort")) { pickingSort = true }.takeIf { !toolsOpen },
        HeaderButton(Icons.Filled.Search, tr("SEARCH")) { searching = true }.takeIf { !toolsOpen },
        HeaderButton(if (gridView) Icons.AutoMirrored.Filled.ViewList else Icons.Filled.GridView, tr("Toggle view")) { gridView = !gridView }.takeIf { !toolsOpen },
        HeaderButton(Icons.Filled.Add, tr("Add games")) { addMenu = true }.takeIf { !toolsOpen },
        HeaderButton(Icons.Filled.Refresh, tr("Refresh")) { refreshLibrary() }.takeIf { !toolsOpen },
        HeaderButton(Icons.AutoMirrored.Filled.HelpOutline, tr("Help")) {
            startActivity(Intent(this, SettingsActivity::class.java).putExtra(SettingsActivity.EXTRA_SCREEN, SettingsActivity.SCREEN_HELP))
        },
        // SETTINGS is the rail's / bar's (and Y's), as in the classic library.
    )

    /** The launcher's rail runs down the left (a wide screen) rather than along the bottom, as last laid out. */
    private var launcherRailVertical = true
    /** TOOLS' cards, as last laid out. */
    private var launcherTools: List<com.pokedaisy.app.companion.ui.LibraryTool> = emptyList()

    /** The launcher's rail / bar: a place picked (a tap, or A on it). */
    private fun launcherPick(section: com.pokedaisy.app.companion.ui.LibrarySection) {
        launcher.navCursor = -1
        when (section) {
            com.pokedaisy.app.companion.ui.LibrarySection.GAMES -> toolsOpen = false
            com.pokedaisy.app.companion.ui.LibrarySection.TOOLS -> { toolsOpen = true; launcher.toolCursor = 0 }
            com.pokedaisy.app.companion.ui.LibrarySection.SETTINGS -> openSettings()
        }
    }

    /** Onto the rail / bar, on the open place. */
    private fun launcherToRail() {
        launcher.headerCursor = -1
        launcher.viewCursor = false
        launcher.navCursor = if (toolsOpen) 1 else 0
    }

    /** The header's leftmost button (sort). */
    private val headerFirst = FocusRequester()
    /** [headerFirst] is on a button: only [LibraryScreen]'s header has it. The launcher's list draws the same cards
     * under a header of its own, and UP to an unattached requester threw ("FocusRequester is not initialized"). */
    private var headerFirstAttached = false
    private val headerUp: FocusRequester? get() = quickViewFocus.takeIf { quickViewFocusAttached } ?: headerFirst.takeIf { headerFirstAttached }
    /** [quickViewFocus] is on a pill (the classic library with games in it). */
    private var quickViewFocusAttached = false

    /** For a card in the games' top row: D-pad UP goes to the open quick view's pill (else the header's leftmost
     * button). A lazy list's top row had nowhere to go - UP did nothing. */
    private val toHeader: () -> FocusRequester? = { headerUp }
    private val noUp: () -> FocusRequester? = { null }

    @Composable
    private fun RomList(
        roms: List<File>,
        m: GbaTextMetrics,
        small: GbaTextMetrics,
        modifier: Modifier = Modifier,
        onRename: (File) -> Unit,
        onDelete: (File) -> Unit,
    ) {
        LazyColumn(
            modifier = modifier.fillMaxWidth(),
            contentPadding = PaddingValues(start = SCREEN_MARGIN, end = SCREEN_MARGIN, bottom = SCREEN_MARGIN),
            verticalArrangement = Arrangement.spacedBy(m.u * 4),
        ) {
            itemsIndexed(roms, key = { _, rom -> rom.absolutePath }) { i, rom ->
                RomRow(rom, m, small, onRename = { onRename(rom) }, onDelete = { onDelete(rom) }, upTo = if (i == 0) toHeader else noUp)
            }
        }
    }

    @Composable
    private fun RomGrid(
        roms: List<File>,
        m: GbaTextMetrics,
        small: GbaTextMetrics,
        modifier: Modifier = Modifier,
        onRename: (File) -> Unit,
        onDelete: (File) -> Unit,
    ) {
        val grid = rememberLazyGridState()
        // The top row is what the grid laid out as row 0.
        fun topRow(index: Int): () -> FocusRequester? = {
            headerUp?.takeIf { grid.layoutInfo.visibleItemsInfo.firstOrNull { it.index == index }?.row == 0 }
        }
        LazyVerticalGrid(
            columns = GridCells.Adaptive(minSize = GRID_TILE_MIN),
            state = grid,
            modifier = modifier.fillMaxWidth(),
            contentPadding = PaddingValues(start = SCREEN_MARGIN, end = SCREEN_MARGIN, bottom = SCREEN_MARGIN),
            horizontalArrangement = Arrangement.spacedBy(m.u * 4),
            verticalArrangement = Arrangement.spacedBy(m.u * 4),
        ) {
            gridItemsIndexed(roms, key = { _, rom -> rom.absolutePath }) { i, rom ->
                RomTile(rom, m, small, onRename = { onRename(rom) }, onDelete = { onDelete(rom) }, upTo = topRow(i))
            }
        }
    }

    /** Shared cover-image box: the auto-captured or manually-set PNG if one
     * exists yet, else a placeholder (cover capture/import is
     * fire-and-forget, so a just-imported ROM briefly has neither). Framed
     * like the save-state screenshots. */
    @Composable
    private fun CoverThumb(rom: File, m: GbaTextMetrics, modifier: Modifier = Modifier) {
        val key = "${rom.absolutePath}#$revision"
        val hasCover = factsFor(rom).hasCover
        // From the cache at once when it's been decoded before; else decoded off the UI thread (the placeholder meanwhile).
        val bitmap by produceKeyedState(if (hasCover) coverBitmaps.get(key) else null, key, hasCover) {
            if (value == null && hasCover) {
                val file = shownCover(rom)
                value = kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.IO) {
                    runCatching { BitmapFactory.decodeFile(file.absolutePath)?.asImageBitmap() }.getOrNull()
                }?.also { coverBitmaps.put(key, it) }
            }
        }
        val u = m.u
        Box(
            modifier = modifier
                .aspectRatio(ICON_ASPECT)
                .clip(PixelRoundedShape(u * 3))
                .background(com.pokedaisy.app.companion.ui.OptionColors.imageWell)
                .drawWithContent {
                    drawContent()
                    val px = u.toPx()
                    drawLayeredFrame(listOf(OptionColors.frameDark to px, OptionColors.frameLight to px), radius = 3 * px)
                },
            contentAlignment = Alignment.Center,
        ) {
            val shown = bitmap
            if (shown != null) {
                CoverImage(
                    bitmap = shown,
                    contentDescription = null,
                    modifier = Modifier.fillMaxSize(),
                    contentScale = com.pokedaisy.app.companion.ui.look.coverScale(shown),
                    filterQuality = FilterQuality.None,
                )
            } else {
                // No art: the game's kind (GB / GBC / GBA / NDS / HACK) as a little pixel picture, once the background
                // title pass has looked at the file (GameTitles.identify); the plain icon until then.
                val category = factsFor(rom).category
                if (category != null) {
                    com.pokedaisy.app.companion.ui.CategoryArt(category, Modifier.fillMaxSize())
                } else {
                    Icon(
                        Icons.Filled.VideogameAsset, contentDescription = null,
                        tint = OptionColors.muted, modifier = Modifier.size(28.dp),
                    )
                }
            }
        }
    }

    private val MENU_ITEM_MIN_HEIGHT = 48.dp
    /** The library's margin to the screen's edges. */
    private val SCREEN_MARGIN = 16.dp

    /** About a menu column's width (Material's menus are 112-280 dp). */
    private val MENU_COLUMN_WIDTH = 280.dp
    /** Held upright, the narrowest screen that still shows a label in each of two columns. */
    private val MENU_UPRIGHT_MIN_WIDTH = 320.dp
    private val NARROW_HEADER = 600.dp

    /** The library screen's size, for a game's menu to pick one or two columns. */
    private var screenSize by mutableStateOf(DpSize.Zero)

    /** One entry of a game's menu: the classic view's dropdown and the launcher's B. */
    /** [opens]: it opens a window, a picker or another screen (the launcher's menu comes back when that closes). */
    /** [pixel]: a [com.pokedaisy.app.companion.ui.PixelIcons] bitmap drawn instead of [icon] (the favorite stars). */
    private class RomMenuItem(
        val label: String, val icon: ImageVector, val danger: Boolean = false, val opens: Boolean = false,
        val pixel: List<String>? = null, val isNew: Boolean = false, val onClick: () -> Unit,
    )

    @Composable
    private fun RomOptionsMenu(
        expanded: Boolean,
        onDismiss: () -> Unit,
        rom: File,
        m: GbaTextMetrics,
        onRename: () -> Unit,
        onDelete: () -> Unit,
    ) {
        val items = romMenuItems(rom, onRename, onDelete)
        RomMenuDropdown(expanded, onDismiss, items, m)
    }

    /** What a game's menu offers, in order (DELETE last). */
    private fun romMenuItems(rom: File, onRename: () -> Unit, onDelete: () -> Unit): List<RomMenuItem> {
        if (rom.absolutePath in fanDirs) return foundMenuItems(rom, onRename, cover = true)
        if (rom.absolutePath in switchRoms) return switchMenuItems(rom, onRename)
        if (rom.absolutePath in linkedRoms) return foundMenuItems(rom, onRename, cover = true)
        if (skippedRoms[rom.absolutePath]?.let { it.why != RomFolder.Skip.ENCRYPTED } == true) return foundMenuItems(rom, onRename, cover = false)
        if (com.pokedaisy.app.native3ds.Native3ds.titleId(rom) != null) return native3dsMenuItems(rom, onRename)
        return buildList {
            if (rom.absolutePath in prefs.favoriteRoms) {
                add(RomMenuItem(tr("UNFAVORITE"), Icons.Filled.StarBorder, pixel = com.pokedaisy.app.companion.ui.PixelIcons.starOutline) { setFavorite(rom, false) })
            } else {
                add(RomMenuItem(tr("FAVORITE"), Icons.Filled.Star, pixel = com.pokedaisy.app.companion.ui.PixelIcons.star) { setFavorite(rom, true) })
            }
            add(statusMenuItem(rom))
            // INFO's WORKS row (GameWorks) is new: the tag shows here, where it's reached.
            add(RomMenuItem(tr("INFO"), Icons.Filled.Info, opens = true, isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.GAME_WORKS)) { showInfo(rom) })
            add(RomMenuItem(tr("RENAME"), Icons.Filled.Edit, opens = true, onClick = onRename))
            add(RomMenuItem(tr("REPLACE COVER"), Icons.Filled.Search, opens = true) { coverError = null; coverPickerFor = rom })
            add(RomMenuItem(tr("SET COVER"), Icons.Filled.Image, opens = true) { pendingCoverTarget = rom; pickCoverImage.launch("image/*") })
            if (prefs.romCoverManual(rom)) {
                add(RomMenuItem(tr("RESET COVER"), Icons.Filled.Refresh) { resetCover(rom) })
            }
            // Two to four GBA games on one link cable (LinkActivity): trades, battles, record mixing between them.
            if (rom.extension.lowercase() !in setOf("gb", "gbc", "nds")) {
                add(RomMenuItem(tr("LINK PLAY"), Icons.Filled.Link, opens = true) {
                    startActivity(Intent(this@LibraryActivity, LinkActivity::class.java).putExtra(LinkActivity.EXTRA_ROM, rom.absolutePath))
                })
            }
            add(RomMenuItem(tr("IMPORT SAVE"), Icons.Filled.FileOpen, opens = true, isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.SAVE_IMPORT)) { showImport(rom) })
            add(RomMenuItem(tr("RESTORE BACKUP"), Icons.Filled.History, opens = true) { showBackups(rom) })
            // Three saves of one game, as on the desktop (SaveSlots): the save in play stays where the game reads it.
            add(RomMenuItem(tr("SAVE SLOTS"), Icons.Filled.Inventory2, opens = true, isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.SAVE_SLOTS)) { showSlots(rom) })
            // The save read and edited from the file, as the desktop's EDIT SAVE (GBA and DS games; Game Boy saves aren't
            // one it reads).
            if (rom.extension.lowercase() !in setOf("gb", "gbc")) {
                add(RomMenuItem(tr("SAVE EDITOR"), Icons.Filled.Inventory2, opens = true, isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.SAVE_EDITOR_FULL)) {
                    startActivity(Intent(this@LibraryActivity, SaveEditorActivity::class.java).putExtra(SaveEditorActivity.EXTRA_ROM, rom.absolutePath))
                })
            }
            // This game's saves in a folder of its own (another emulator's), or back to the usual search.
            add(RomMenuItem(tr("SAVE FOLDER"), Icons.Filled.Folder, opens = true) {
                if (!StorageAccess.hasAllFilesAccess(this@LibraryActivity)) {
                    StorageAccess.requestAllFilesAccess(this@LibraryActivity)
                    Toast.makeText(this@LibraryActivity, tr("Grant \"All files access\", then tap the button again"), Toast.LENGTH_LONG).show()
                } else {
                    saveFolderTarget = rom
                    pickGameSaveFolder.launch(null)
                }
            })
            if (prefs.romSaveDir(rom) != null) {
                add(RomMenuItem(tr("DEFAULT SAVE FOLDER"), Icons.Filled.FolderOff) { setGameSaveFolder(rom, null) })
            }
            // PLAYER: FULLDEX: this DS game in the player's own FullDex app instead (FullDexPlayer), or back here.
            if (FullDexPlayer.plays(rom)) {
                val isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.FULLDEX_PLAYER)
                if (rom.absolutePath in prefs.fullDexRoms) {
                    add(RomMenuItem(tr("PLAY IN {0}", "ROPEAWAY"), Icons.Filled.SwapHoriz) { setFullDex(rom, false) })
                } else {
                    add(RomMenuItem(tr("PLAY IN {0}", "FULLDEX"), Icons.Filled.SwapHoriz, isNew = isNew) { setFullDex(rom, true) })
                }
                if (rom.absolutePath in prefs.fullDexRoms) {
                    add(RomMenuItem(tr("FULLDEX SAVES FOLDER"), Icons.Filled.Folder, opens = true) {
                        if (!StorageAccess.hasAllFilesAccess(this@LibraryActivity)) {
                            StorageAccess.requestAllFilesAccess(this@LibraryActivity)
                            Toast.makeText(this@LibraryActivity, tr("Grant \"All files access\", then tap the button again"), Toast.LENGTH_LONG).show()
                        } else {
                            pickFullDexSaves.launch(null)
                        }
                    })
                }
            }
            // The game's cheats, on Settings' CHEATS page.
            add(RomMenuItem(tr("CHEATS"), Icons.Filled.Code, opens = true) {
                startActivity(Intent(this@LibraryActivity, SettingsActivity::class.java).putExtra(SettingsActivity.EXTRA_CHEATS_ROM, rom.absolutePath))
            })
            // A shortcut straight into the game, on Android's home screen (GitHub #182).
            add(RomMenuItem(tr("ADD TO HOME"), Icons.Filled.Home) {
                if (!HomeShortcut.request(this@LibraryActivity, rom, romLabel(rom), shownCover(rom))) {
                    Toast.makeText(this@LibraryActivity, tr("Your home screen can't add shortcuts"), Toast.LENGTH_LONG).show()
                }
            })
            add(RomMenuItem(tr("HIDE"), Icons.Filled.VisibilityOff) { hideRom(rom) })
            // A linked folder's ROM is the player's own file: it can be hidden, never deleted.
            if (!RomFolder.isLinked(prefs, rom)) {
                add(RomMenuItem(tr("DELETE"), Icons.Filled.Delete, danger = true, opens = true, onClick = onDelete))
            }
        }
    }

    /** STATUS: where the player is with the game (NEW, UP NEXT, PLAYING...), its picker. */
    private fun statusMenuItem(rom: File): RomMenuItem {
        val now = PlayStatus.read(filesDir, rom).status
        return RomMenuItem(
            tr("STATUS: {0}", tr(PlayStatus.NAMES[now])), Icons.Filled.Flag, opens = true,
            isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.PLAY_STATUS),
        ) { statusPickFor = rom }
    }

    /** STATUS picked: set by hand (its hour starts again) and kept in the game's folder and the app's copy. */
    private fun setPlayStatus(rom: File, status: Int) {
        val r = PlayStatus.read(filesDir, rom)
        if (r.status == status) return
        val ok = PlayStatus.write(filesDir, rom, PlayStatus.set(r, status, System.currentTimeMillis() / 1000, true))
        Toast.makeText(this, if (ok) tr("Status: {0}", tr(PlayStatus.NAMES[status])) else tr("Couldn't save the status"), Toast.LENGTH_SHORT).show()
        bump()
    }

    /** A fan game's menu, or a 3DS cart's that can't play here ([cover]: SET COVER too): the ROMs' save, cheat, patch
     * and player tools don't apply, and the files are the player's own (HIDE, never DELETE). */
    private fun foundMenuItems(rom: File, onRename: () -> Unit, cover: Boolean): List<RomMenuItem> = buildList {
        if (rom.absolutePath in prefs.favoriteRoms) {
            add(RomMenuItem(tr("UNFAVORITE"), Icons.Filled.StarBorder, pixel = com.pokedaisy.app.companion.ui.PixelIcons.starOutline) { setFavorite(rom, false) })
        } else {
            add(RomMenuItem(tr("FAVORITE"), Icons.Filled.Star, pixel = com.pokedaisy.app.companion.ui.PixelIcons.star) { setFavorite(rom, true) })
        }
        add(statusMenuItem(rom))
        add(RomMenuItem(tr("RENAME"), Icons.Filled.Edit, opens = true, onClick = onRename))
        if (cover) {
            add(RomMenuItem(tr("SET COVER"), Icons.Filled.Image, opens = true) { pendingCoverTarget = rom; pickCoverImage.launch("image/*") })
            if (prefs.romCoverManual(rom)) add(RomMenuItem(tr("RESET COVER"), Icons.Filled.Refresh) { resetCover(rom) })
        }
        add(RomMenuItem(tr("HIDE"), Icons.Filled.VisibilityOff) { hideRom(rom) })
    }

    /** A Switch game's menu: Peanuts Native keeps its saves, mods and builds, so only Home's own rows and where to get
     * Peanuts Native. */
    private fun switchMenuItems(rom: File, onRename: () -> Unit): List<RomMenuItem> = buildList {
        addAll(foundMenuItems(rom, onRename, cover = true).dropLast(1))
        if (!switchAddOn()) {
            add(RomMenuItem(tr("GET {0}", tr("SWITCH ADD-ON")), Icons.Filled.FileOpen, opens = true,
                isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.SWITCH_ADD_ON)) { getSwitchAddOn(rom) })
        }
        add(RomMenuItem(tr("HIDE"), Icons.Filled.VisibilityOff) { hideRom(rom) })
    }

    /** The Switch add-on plays them here, not the player's own Peanuts Native. */
    private fun switchAddOn(): Boolean = SwitchGames.isAddOn(SwitchGames.player(packageManager, packageName))

    /** What a Switch game's card says under its name: where it plays, the update its build needs and, on a
     * device with two screens, whether a companion fills the other one. */
    private fun switchSentence(rom: File): String {
        val k = SwitchGames.identify(rom)
        val update = k?.update?.takeIf { it != "base" }?.let { tr("It needs update {0}.", it) }.orEmpty()
        val second = SwitchGames.companionLine(k, twoScreens = Screens.usesSecond(Screens.hasSecond(this), prefs.singleScreen))?.let { " " + tr(it) }.orEmpty()
        return when (SwitchGames.player(packageManager, packageName)) {
            SwitchGames.ADD_ON, SwitchGames.ADD_ON_TEST -> tr("A Switch game: PLAY builds it once on this device, then plays it.") + (if (update.isEmpty()) "" else " $update") + second
            SwitchGames.PACKAGE ->
                tr("A Switch game: PLAY opens it in Peanuts Native, which builds it once on this device.") + (if (update.isEmpty()) "" else " $update") + second
            else -> tr("A Switch game: PLAY gets the free Switch add-on first, then builds the game once on this device.") + (if (update.isEmpty()) "" else " $update") + second
        }
    }

    /** Offers the add-on to install; [rom] starts in it once it's there. With none to get, Peanuts Native's own page. */
    private fun getSwitchAddOn(rom: File) {
        switchWaiting = rom
        switchInstall.offer {
            switchWaiting = null
            if (SwitchGames.player(packageManager, packageName) != null) {
                Toast.makeText(this, tr("The Switch add-on can't be reached: check the connection"), Toast.LENGTH_LONG).show()
            } else {
                Toast.makeText(this, tr("Install Peanuts Native first: its page is opening"), Toast.LENGTH_LONG).show()
                openPeanutsPage()
            }
        }
    }

    private fun openPeanutsPage() {
        runCatching { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(SwitchGames.RELEASES))) }
    }

    /** [rom] in the Switch add-on, or the player's own Peanuts Native: it plays a game it has built at once, and opens one it hasn't on its
     * own Home to build. Its saves stay there. */
    private fun launchInPeanuts(rom: File) {
        val player = SwitchGames.player(packageManager, packageName)
        if (player == null) {
            getSwitchAddOn(rom)
            return
        }
        prefs.lastRomPath = rom.absolutePath
        prefs.pushRecentRom(rom.absolutePath)
        try {
            startActivity(SwitchGames.intent(player, rom))
            switchGame = rom to System.currentTimeMillis()
        } catch (e: Exception) {
            Toast.makeText(this, tr(if (player == SwitchGames.PACKAGE) "Peanuts Native couldn't open this game" else "The Switch add-on couldn't open this game"), Toast.LENGTH_LONG).show()
        }
    }

    /** A linked game ([LinkedGames]: an Android game) opened in its own app; the time away counts as play, as a
     * Switch game's does. Uninstalled since: say so, and the next folder check takes its tile away. */
    private fun openLinked(rom: File) {
        val link = LinkedGames.read(rom)
        if (link?.kind == LinkedGames.Kind.PC && AndroidGames.artemis(packageManager) == null) {
            Toast.makeText(this, tr("Install Artemis first: its page is opening"), Toast.LENGTH_LONG).show()
            runCatching { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(AndroidGames.ARTEMIS_RELEASES))) }
            return
        }
        if (link?.kind == LinkedGames.Kind.SHORTCUT) {
            // Only the home screen app may open a pinned shortcut.
            if (!AndroidGames.startShortcut(this, link)) {
                Toast.makeText(this, tr(if (AndroidGames.isDefaultHome(this)) "This shortcut is gone: add it again from its app"
                    else "Shortcuts open while Ropeaway is your home screen: turn on HOME SCREEN MODE"), Toast.LENGTH_LONG).show()
                return
            }
            prefs.lastRomPath = rom.absolutePath
            prefs.pushRecentRom(rom.absolutePath)
            switchGame = rom to System.currentTimeMillis()
            return
        }
        val intent = link?.let { AndroidGames.intent(packageManager, it) }
        if (intent == null) {
            Toast.makeText(this, tr("This game isn't installed any more"), Toast.LENGTH_LONG).show()
            rescanRomsFolder()
            return
        }
        prefs.lastRomPath = rom.absolutePath
        prefs.pushRecentRom(rom.absolutePath)
        try {
            startActivity(intent)
            switchGame = rom to System.currentTimeMillis()
        } catch (e: Exception) {
            Toast.makeText(this, tr("This game couldn't be opened"), Toast.LENGTH_LONG).show()
        }
    }

    /** Back from Peanuts Native: the time away counts as play for PLAY STATUS (a NEW game turns PLAYING by itself). */
    private fun backFromPeanuts(rom: File, at: Long) {
        val now = System.currentTimeMillis()
        val minutes = (SwitchGames.playedSeconds(at, now) / 60).toInt()
        if (minutes <= 0) return
        val (r, _) = PlayStatus.auto(PlayStatus.read(filesDir, rom), minutes, -1, false, now / 1000)
        PlayStatus.write(filesDir, rom, r)
        bump()
    }

    /** A 3DS cart's menu (Azahar or PLAYER: NATIVE 3DS): the GBA and DS games' save, cheat and patch tools and the home
     * shortcut (LaunchActivity) don't apply. */
    private fun native3dsMenuItems(rom: File, onRename: () -> Unit): List<RomMenuItem> = buildList {
        if (rom.absolutePath in prefs.favoriteRoms) {
            add(RomMenuItem(tr("UNFAVORITE"), Icons.Filled.StarBorder, pixel = com.pokedaisy.app.companion.ui.PixelIcons.starOutline) { setFavorite(rom, false) })
        } else {
            add(RomMenuItem(tr("FAVORITE"), Icons.Filled.Star, pixel = com.pokedaisy.app.companion.ui.PixelIcons.star) { setFavorite(rom, true) })
        }
        add(statusMenuItem(rom))
        add(RomMenuItem(tr("RENAME"), Icons.Filled.Edit, opens = true, onClick = onRename))
        add(RomMenuItem(tr("SET COVER"), Icons.Filled.Image, opens = true) { pendingCoverTarget = rom; pickCoverImage.launch("image/*") })
        val isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.NATIVE3DS_ANDROID)
        if (RomFolder.native3ds && com.pokedaisy.app.native3ds.Native3ds.plays(rom)) {
            add(RomMenuItem(tr("PLAYER: NATIVE 3DS"), Icons.Filled.SwapHoriz, opens = true, isNew = isNew) { pickNative3ds(rom) })
        }
        // PLAYER: FULLDEX for a 3DS game: PLAY opens FullDex, whose own list starts it.
        if (FullDexPlayer.lists(rom)) {
            val on = rom.absolutePath in prefs.fullDexRoms
            add(RomMenuItem(tr("PLAY IN {0}", if (on) "ROPEAWAY" else "FULLDEX"), Icons.Filled.SwapHoriz) { setFullDex(rom, !on) })
        }
        // The save's money, bag and Pokemon, read and edited from the file (the desktop's editor, n3ds/Save3ds.kt).
        if (com.pokedaisy.app.n3ds.Save3ds.editable(rom)) {
            add(RomMenuItem(tr("SAVE EDITOR"), Icons.Filled.Inventory2, opens = true, isNew = com.pokedaisy.app.companion.NewFeatures.isNew(com.pokedaisy.app.companion.NewFeatures.SAVE_EDITOR_3DS)) {
                startActivity(Intent(this@LibraryActivity, SaveEditorActivity::class.java).putExtra(SaveEditorActivity.EXTRA_ROM, rom.absolutePath))
            })
        }
        add(RomMenuItem(tr("HIDE"), Icons.Filled.VisibilityOff) { hideRom(rom) })
    }

    /** PLAYER: NATIVE 3DS for [rom]: pick the game built on a PC for a phone. */
    private fun pickNative3ds(rom: File) {
        native3dsTarget = rom
        runCatching { pickNative3dsGame.launch(arrayOf("*/*")) }.onFailure { native3dsTarget = null }
    }

    /** The picked build in the app's files (through a .new copy, checked before it's put in place), off the UI thread:
     * a built game is about 240 MB. */
    private fun keepNative3dsGame(rom: File, uri: Uri) {
        val id = com.pokedaisy.app.native3ds.Native3ds.titleId(rom) ?: return
        val to = com.pokedaisy.app.native3ds.Native3ds.libraryFile(filesDir, id)
        Toast.makeText(this, tr("Copying the built game..."), Toast.LENGTH_SHORT).show()
        kotlin.concurrent.thread(name = "ropeaway-native3ds-copy") {
            val tmp = File(to.path + ".new")
            val ok = runCatching {
                to.parentFile?.mkdirs()
                contentResolver.openInputStream(uri)!!.use { input -> tmp.outputStream().use { input.copyTo(it, 1 shl 20) } }
                com.pokedaisy.app.native3ds.Native3ds.isBuiltGame(tmp) && (tmp.renameTo(to) || (to.delete() && tmp.renameTo(to)))
            }.getOrDefault(false)
            if (!ok) tmp.delete()
            runOnUiThread {
                Toast.makeText(
                    this,
                    if (ok) tr("NATIVE 3DS is set: PLAY starts {0}", romLabel(rom))
                    else tr("That isn't a game built for a phone. The manual says how to build it on a PC"),
                    Toast.LENGTH_LONG,
                ).show()
            }
        }
    }

    /** Why the 3DS player (Azahar) didn't start on this device last time, or null. */
    private fun n3dsProblem(): com.pokedaisy.app.n3ds.N3dsHealth.Problem? =
        if (!FeatureFlags.n3ds()) null else com.pokedaisy.app.n3ds.N3dsHealth.problem(filesDir, BuildConfig.VERSION_CODE.toLong())

    /** [rom] (a 3DS cart) plays on Azahar ([com.pokedaisy.app.n3ds.N3dsCart.ACTIVITY]): it's in this APK, and NATIVE 3DS
     * isn't, doesn't play [rom] or has no built game for it yet (PLAYER: NATIVE 3DS picks one). */
    private fun playsAzahar(rom: File): Boolean {
        if (!FeatureFlags.n3ds()) return false
        val native = com.pokedaisy.app.native3ds.Native3ds
        val id = native.titleId(rom) ?: return true
        return !(RomFolder.native3ds && native.plays(rom) && native.libraryFile(filesDir, id).isFile)
    }

    /** [rom] (a 3DS cart) on NATIVE 3DS ([com.pokedaisy.app.native3ds.Native3dsActivity]); with no built game yet, the
     * picker for one. Never the last or recent game: the GBA player would try to open it. */
    private fun launchNative3ds(rom: File) {
        val n3ds = com.pokedaisy.app.native3ds.Native3ds
        val id = n3ds.titleId(rom) ?: return
        if (!n3ds.plays(rom)) return
        if (!n3ds.libraryFile(filesDir, id).isFile) {
            Toast.makeText(this, tr("Pick the game you built on a PC for NATIVE 3DS. The manual says how"), Toast.LENGTH_LONG).show()
            pickNative3ds(rom)
            return
        }
        secondScreen.dismiss()
        launcher.menu = null
        val onMain = Screens.mainDisplayLaunch(this)
        val intent = Intent(this, com.pokedaisy.app.native3ds.Native3dsActivity::class.java)
            .putExtra(com.pokedaisy.app.native3ds.Native3dsActivity.EXTRA_ROM, rom.absolutePath)
            .putExtra(com.pokedaisy.app.native3ds.Native3dsActivity.EXTRA_SAVE, SavesLocation.saveFor(this, prefs, rom).absolutePath)
        // As the home screen, a game gets its own task: the home button comes back to Home and the game waits in Recents.
        if (onMain != null || this is HomeScreenActivity) intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        startActivity(intent, onMain)
    }

    @Composable
    private fun RomMenuDropdown(expanded: Boolean, onDismiss: () -> Unit, items: List<RomMenuItem>, m: GbaTextMetrics) {
        @Composable
        fun MenuItem(item: RomMenuItem) {
            val fg = if (item.danger) OptionColors.value else OptionColors.label
            DropdownMenuItem(
                text = {
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        GbaText(item.label, fg, if (item.danger) OptionColors.valueShadow else OptionColors.labelShadow, m)
                        if (item.isNew) OptionBadge(tk("NEW"), m, fill = OptionColors.newBadge, shadow = OptionColors.newBadgeShadow)
                    }
                },
                leadingIcon = {
                    val px = item.pixel
                    if (px != null) com.pokedaisy.app.companion.ui.PixelIcon(px, fg, Modifier.size(24.dp)) else Icon(item.icon, null, tint = fg)
                },
                onClick = { onDismiss(); item.onClick() },
            )
        }
        // Two columns where they fit across the screen and one would run off it, or fill it: the list had grown past a
        // landscape screen's height, and held upright it took the whole screen (the user's call).
        val itemHeight = maxOf(MENU_ITEM_MIN_HEIGHT, m.lineHeight + 16.dp)
        // Upright the columns share the screen's width (a phone has no room for two of MENU_COLUMN_WIDTH).
        val upright = screenSize.height > screenSize.width && screenSize.width >= MENU_UPRIGHT_MIN_WIDTH
        val twoColumns = upright || (
            screenSize.width >= MENU_COLUMN_WIDTH * 2 + 32.dp && itemHeight * items.size + 16.dp > screenSize.height - 32.dp
            )
        // Square corners on the popup's own surface (its shape must be a
        // CornerBasedShape - no pixel steps possible), and a subtle 1u frame
        // just inside it rather than Material's smooth-rounded edge.
        val u = m.u
        MaterialTheme(shapes = MaterialTheme.shapes.copy(extraSmall = RoundedCornerShape(0.dp))) {
            DropdownMenu(
                expanded = expanded, onDismissRequest = onDismiss,
                modifier = Modifier
                    .background(OptionColors.titleFill)
                    .drawWithContent {
                        drawContent()
                        drawLayeredFrame(listOf(MenuBorder to u.toPx()), radius = 0f)
                    },
            ) {
                if (!twoColumns) {
                    items.forEach { MenuItem(it) }
                } else {
                    // Down the first column, then the second (DELETE last, bottom right); a 1u rule between.
                    val half = (items.size + 1) / 2
                    val rowWidth = if (upright) Modifier.width(screenSize.width - 32.dp) else Modifier
                    Row(rowWidth.height(IntrinsicSize.Min)) {
                        val column = if (upright) Modifier.weight(1f) else Modifier.width(IntrinsicSize.Max)
                        Column(column) { items.take(half).forEach { MenuItem(it) } }
                        Box(Modifier.fillMaxHeight().padding(vertical = u * 4).width(u).background(MenuBorder))
                        Column(column) { items.drop(half).forEach { MenuItem(it) } }
                    }
                }
            }
        }
    }

    /** "⋮" button + its menu, sharing one Box so the popup anchors at the icon. [menu] / [onMenu]: the
     * row's own (a long press on the row opens it too). */
    @Composable
    private fun RomMenuButton(rom: File, m: GbaTextMetrics, menu: Boolean, onMenu: (Boolean) -> Unit, onRename: () -> Unit, onDelete: () -> Unit) {
        Box {
            MenuDots(m) { onMenu(true) }
            RomOptionsMenu(menu, onDismiss = { onMenu(false) }, rom = rom, m = m, onRename = onRename, onDelete = onDelete)
        }
    }

    /** The "⋮" button alone (the launcher's opens its own menu). */
    @Composable
    private fun MenuDots(m: GbaTextMetrics, onClick: () -> Unit) {
        Box(modifier = Modifier.clip(PixelRoundedShape(m.u * 3)).clickable(onClick = onClick).padding(m.u * 3)) {
            Icon(Icons.Filled.MoreVert, contentDescription = tr("ROM options"), tint = OptionColors.label, modifier = Modifier.size(m.lineHeight))
        }
    }

    /** A long press's menu: opens it with a light tick (the device's long-press haptic). */
    @Composable
    private fun longPressMenu(open: () -> Unit): () -> Unit {
        val haptic = LocalHapticFeedback.current
        return { haptic.performHapticFeedback(HapticFeedbackType.LongPress); open() }
    }

    /** A favorite's star, beside its title. */
    @Composable
    private fun FavoriteStar(size: androidx.compose.ui.unit.Dp) {
        // The bag's pixel star (its starred items), in the favorites' gold.
        com.pokedaisy.app.companion.ui.PixelIcon(
            com.pokedaisy.app.companion.ui.PixelIcons.star, OptionColors.favorite,
            Modifier.size(size).semantics { contentDescription = tr("Favorite") },
        )
    }

    private fun setFavorite(rom: File, on: Boolean) {
        prefs.favoriteRoms = if (on) prefs.favoriteRoms + rom.absolutePath else prefs.favoriteRoms - rom.absolutePath
        bump()
    }

    /** A card in the OPTION list-window look; the last-played ROM gets the
     * list's white "cursor" fill. D-pad focus tints it like a focused row. */
    @Composable
    @OptIn(ExperimentalFoundationApi::class)
    private fun RomCard(
        selected: Boolean,
        m: GbaTextMetrics,
        modifier: Modifier = Modifier,
        onLongClick: (() -> Unit)? = null,
        /** Where D-pad UP goes from this card, if not the card above ([toHeader] for the top row). */
        upTo: () -> FocusRequester? = noUp,
        /** The launcher's cursor is on it (the launcher moves its own, not Compose focus): ring and white fill. */
        cursor: Boolean = false,
        onClick: () -> Unit,
        content: @Composable () -> Unit,
    ) {
        val interaction = remember { MutableInteractionSource() }
        val hasFocus by interaction.collectIsFocusedAsState()
        val focused = hasFocus || cursor
        OptionListWindow(
            m,
            modifier
                // The list window's own corner (OptionListWindow draws its frame at a 2u radius).
                .gbaFocusRing(focused, PixelRoundedShape(m.u * 2))
                .focusProperties { upTo()?.let { up = it } }
                .combinedClickable(interactionSource = interaction, indication = null, onLongClick = onLongClick, onClick = onClick),
            fill = if (selected || focused) OptionColors.rowSelected else OptionColors.listFill,
        ) { content() }
    }

    @Composable
    private fun RomRow(
        rom: File, m: GbaTextMetrics, small: GbaTextMetrics, onRename: () -> Unit, onDelete: () -> Unit, upTo: () -> FocusRequester? = noUp,
        /** In the launcher (null = the classic library). */
        launcherCard: LauncherCard? = null,
        /** The file's path under the name (the launcher shows it on the main screen only). */
        showPath: Boolean = true,
    ) {
        val isLast = rom.absolutePath == prefs.lastRomPath
        val facts = factsFor(rom)
        val isNew = facts.isNew
        val display = facts.label
        // Existing progress indicator: does a .sav/.srm already exist for this ROM?
        val hasSave = facts.hasSave
        val favorite = rom.absolutePath in prefs.favoriteRoms
        // The ⋮ menu opens from a long press on the row too, like a grid tile.
        var menu by remember { mutableStateOf(false) }
        RomCard(
            // In the launcher only its cursor gets the white fill (two white rows read as two cursors).
            if (launcherCard != null) false else isLast, m, Modifier.fillMaxWidth(),
            onLongClick = longPressMenu { launcherCard?.onMenu?.invoke() ?: run { menu = true } }, upTo = upTo,
            cursor = launcherCard?.cursor == true,
            onClick = launcherCard?.onTap ?: { play(rom) },
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                CoverThumb(rom, m, modifier = Modifier.height(56.dp))
                Spacer(Modifier.width(m.u * 6))
                Column(modifier = Modifier.weight(1f)) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        GbaText(display, OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f, fill = false))
                        if (favorite) {
                            Spacer(Modifier.width(m.u * 4))
                            FavoriteStar(small.lineHeight)
                        }
                        if (hasSave) {
                            Spacer(Modifier.width(m.u * 4))
                            Icon(
                                Icons.Filled.Save, contentDescription = tr("Save file exists"),
                                tint = OptionColors.label, modifier = Modifier.size(small.lineHeight),
                            )
                        }
                        if (isLast) {
                            Spacer(Modifier.width(m.u * 4))
                            GbaText(tr("PLAYING"), OptionColors.value, OptionColors.valueShadow, small)
                        }
                        if (isNew) {
                            Spacer(Modifier.width(m.u * 4))
                            OptionBadge(tk("NEW"), m, fill = OptionColors.newBadge, shadow = OptionColors.newBadgeShadow)
                        }
                        val found = foundBadge(rom)
                        if (found != null) {
                            Spacer(Modifier.width(m.u * 4))
                            OptionBadge(found.first, m, fill = found.second)
                        } else if (rom.absolutePath in unsupportedRoms) {
                            Spacer(Modifier.width(m.u * 4))
                            OptionBadge(tk("NOT SUPPORTED"), m)
                        } else if (rom.absolutePath in partialRoms) {
                            Spacer(Modifier.width(m.u * 4))
                            OptionBadge(tk("PARTIALLY SUPPORTED"), m, fill = OptionColors.muted)
                        }
                    }
                    if (showPath) {
                        GbaText(
                            prefs.romSourcePath(rom) ?: rom.absolutePath,
                            OptionColors.muted, OptionColors.mutedShadow, small,
                        )
                    }
                }
                if (launcherCard != null) MenuDots(m, launcherCard.onMenu)
                else RomMenuButton(rom, m, menu, { menu = it }, onRename, onDelete)
            }
        }
    }

    @Composable
    private fun RomTile(
        rom: File, m: GbaTextMetrics, small: GbaTextMetrics, onRename: () -> Unit, onDelete: () -> Unit, upTo: () -> FocusRequester? = noUp,
        /** In the launcher (null = the classic library). */
        launcherCard: LauncherCard? = null,
    ) {
        val isLast = rom.absolutePath == prefs.lastRomPath
        val facts = factsFor(rom)
        val isNew = facts.isNew
        val display = facts.label
        val hasSave = facts.hasSave
        // Just the cover and the title (+ save marker); the options menu is a long press.
        var menu by remember { mutableStateOf(false) }
        Box {
            RomCard(
                if (launcherCard != null) false else isLast, m, Modifier.fillMaxWidth(),
                onLongClick = longPressMenu { launcherCard?.onMenu?.invoke() ?: run { menu = true } },
                upTo = upTo,
                cursor = launcherCard?.cursor == true,
                onClick = launcherCard?.onTap ?: { play(rom) },
            ) {
                Column {
                    CoverThumb(rom, m, modifier = Modifier.fillMaxWidth())
                    Spacer(Modifier.height(m.u * 3))
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        GbaText(display, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f))
                        if (rom.absolutePath in prefs.favoriteRoms) {
                            Spacer(Modifier.width(m.u * 2))
                            FavoriteStar(small.lineHeight)
                        }
                        if (hasSave) {
                            Spacer(Modifier.width(m.u * 2))
                            Icon(
                                Icons.Filled.Save, contentDescription = tr("Save file exists"),
                                tint = OptionColors.label, modifier = Modifier.size(small.lineHeight),
                            )
                        }
                    }
                    val support = foundBadge(rom) ?: when (rom.absolutePath) {
                        in unsupportedRoms -> tk("NOT SUPPORTED") to OptionColors.value
                        in partialRoms -> tk("PARTIALLY SUPPORTED") to OptionColors.muted
                        else -> null
                    }
                    if (isNew || support != null) {
                        Spacer(Modifier.height(m.u * 2))
                        Row(horizontalArrangement = Arrangement.spacedBy(m.u * 2)) {
                            if (isNew) OptionBadge(tk("NEW"), m, fill = OptionColors.newBadge, shadow = OptionColors.newBadgeShadow)
                            support?.let { (label, fill) -> OptionBadge(label, m, fill = fill) }
                        }
                    }
                }
            }
            RomOptionsMenu(menu, onDismiss = { menu = false }, rom = rom, m = m, onRename = onRename, onDelete = onDelete)
        }
    }

    /** A card in the launcher: its cursor, a tap (the cursor onto it, then play), a long press / ⋮ (the launcher's menu). */
    private class LauncherCard(val cursor: Boolean, val onTap: () -> Unit, val onMenu: () -> Unit)

    /** The header's SEARCH: the games behind it follow what's typed. A window, so the launcher (every key its own) can
     * have it too: while one is up keys go to Compose. */
    @Composable
    private fun SearchWindow(m: GbaTextMetrics, small: GbaTextMetrics) {
        com.pokedaisy.app.companion.ui.look.LocalPopupLook.current?.let { look ->
            com.pokedaisy.app.companion.ui.look.LookForm(
                look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, "SEARCH", "",
                listOf(com.pokedaisy.app.companion.ui.look.LookField("", searchQuery, placeholder = tr("Search games"), onChange = ::search)),
                confirm = "DONE", confirmEnabled = true,
                onConfirm = { searching = false }, onDismiss = { searching = false },
                extra = listOf(tr("CLEAR") to { search(""); searching = false }),
            )
            return
        }
        val focus = remember { FocusRequester() }
        // A text field taking the focus brings the keyboard up by itself.
        LaunchedEffect(Unit) { runCatching { focus.requestFocus() } }
        OptionOverlay({ searching = false }, Modifier.widthIn(max = 520.dp)) {
            Column {
                OptionTitleWindow(tr("SEARCH"), m)
                Spacer(Modifier.height(m.u * 4))
                OptionListWindow(m, Modifier.fillMaxWidth()) {
                    Column {
                        OptionTextField(
                            searchQuery, ::search, small,
                            Modifier.padding(horizontal = m.u * 8, vertical = m.u * 2).focusRequester(focus),
                            placeholder = tr("SEARCH GAMES"), leadingIcon = com.pokedaisy.app.companion.ui.PixelIcons.search,
                        )
                        OptionLine(tr("CLEAR"), null, selected = false, m, height = m.rowHeight * 1.3f) { search(""); searching = false }
                        OptionLine(tr("DONE"), null, selected = true, m, height = m.rowHeight * 1.3f) { searching = false }
                    }
                }
            }
        }
    }

    /** What the library is filtered by, over the games: a tap opens SEARCH again, CLEAR shows them all. */
    @Composable
    private fun SearchStrip(m: GbaTextMetrics) {
        if (searchQuery.isBlank() || toolsOpen) return
        Row(
            Modifier.fillMaxWidth().padding(horizontal = SCREEN_MARGIN).padding(bottom = m.u * 4),
            horizontalArrangement = Arrangement.spacedBy(m.u * 4),
        ) {
            OptionButton(tr("SEARCH") + ": " + searchQuery, m, modifier = Modifier.weight(1f, fill = false), onClick = { searching = true })
            OptionButton(tr("CLEAR"), m, onClick = { search("") })
        }
    }

    @Composable
    private fun RenameDialog(
        current: String,
        m: GbaTextMetrics,
        small: GbaTextMetrics,
        onDismiss: () -> Unit,
        onConfirm: (String) -> Unit,
    ) {
        var text by remember { mutableStateOf(current) }
        com.pokedaisy.app.companion.ui.look.LocalPopupLook.current?.let { look ->
            com.pokedaisy.app.companion.ui.look.LookForm(
                look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, "RENAME",
                tr("Name shown in the list (display only - the file keeps its name)."),
                listOf(com.pokedaisy.app.companion.ui.look.LookField("", text, onChange = { text = it })),
                confirm = "SAVE", confirmEnabled = text.isNotBlank(),
                onConfirm = { onConfirm(text) }, onDismiss = onDismiss,
            )
            return
        }
        OptionOverlay(onDismiss, Modifier.widthIn(max = 520.dp)) {
            Column {
                OptionTitleWindow(tr("RENAME"), m)
                Spacer(Modifier.height(m.u * 4))
                OptionListWindow(m, Modifier.fillMaxWidth()) {
                    Column {
                        GbaText(
                            tr("Name shown in the list (display only - the file keeps its name)."),
                            OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE,
                            modifier = Modifier.padding(horizontal = m.u * 8, vertical = m.u * 2),
                        )
                        OptionTextField(text, { text = it }, small, Modifier.padding(horizontal = m.u * 8, vertical = m.u * 2))
                        OptionLine(tr("SAVE"), null, selected = false, m, height = m.rowHeight * 1.3f) { onConfirm(text) }
                        OptionLine(tr("CANCEL"), null, selected = true, m, height = m.rowHeight * 1.3f, onClick = onDismiss)
                    }
                }
            }
        }
    }

    /** Imported ROMs plus the linked folders' supported ones (from their last scan). */
    /** The library, alphabetical. Every ROM it lists for the first time is dated ([RomAdded]): NEW
     * unless setup is running or a newly linked folder's first scan brought it in. Any thread. */
    /** [listRoms] as the library shows it: SUPPORTED ONLY leaves out what the companion can't read, SYSTEMS ON HOME the
     * systems turned off. */
    private fun shownRoms(): List<File> = listRoms().let { roms ->
        if (prefs.librarySupportedOnly) roms.filterNot { it.absolutePath in unsupportedRoms } else roms
    }.let { it + linkedGameFiles() }.let { roms ->
        val off = systemsOff()
        if (off.isEmpty()) roms else roms.filter { LibrarySystems.shows(platformOf(it), off) }
    }.let { roms ->
        val query = searchQuery
        if (query.isBlank()) roms else roms.filter { matchesSearch(query, listOf(romLabel(it), it.name)) }
    }

    /** SYSTEMS ON HOME: the systems turned off. */
    private fun systemsOff() = LibrarySystems.off(prefs.librarySystemsOff, prefs.androidGames)

    /** Home is empty only because SYSTEMS ON HOME has every game's system off. */
    private fun systemsHideAll() = searchQuery.isBlank() && systemsOff().isNotEmpty() && (listRoms().isNotEmpty() || LinkedGames.files(filesDir).isNotEmpty())

    private fun listRoms(): List<File> = RomFolder.libraryRoms(this, prefs).also { roms ->
        RomAdded.record(this, roms, initial = setup != null || linkingFolder)
    }

    /** A folder was just linked: its first scan's ROMs are the library being set up, not new games. */
    @Volatile private var linkingFolder = false

    private fun coverFile(rom: File): File = File(coversDir, "${rom.name}.png")

    /** The picture a card shows: [coverFile] (fetched or picked), else a fan game's own ([FanGameFolder.cover], read
     * where it is, never copied). */
    private fun shownCover(rom: File): File {
        val own = coverFile(rom)
        if (own.isFile || rom.absolutePath !in fanDirs) return own
        return FanGameFolder.cover(filesDir, rom) ?: own
    }

    /** The pixel library's badge for a game found in a linked folder: FAN GAME, or why a 3DS cart can't play here. */
    private fun foundBadge(rom: File): Pair<String, androidx.compose.ui.graphics.Color>? = when {
        rom.absolutePath in fanDirs -> tk("FAN GAME") to OptionColors.muted
        rom.absolutePath in switchRoms -> tk("SWITCH GAME") to OptionColors.muted
        rom.absolutePath in linkedRoms -> when (linkCategory(rom)) {
            RomCategory.STREAM -> tk("PC GAME"); RomCategory.CLOUD -> tk("GEFORCE NOW"); else -> tk("ANDROID GAME")
        } to OptionColors.muted
        else -> skippedRoms[rom.absolutePath]?.let { tk(skipTag(it).uppercase()) to OptionColors.value }
    }

    /** [rom]'s console: a skipped game is a 3DS cart (or an archive holding one) whatever its name says. */
    private fun platformOf(rom: File): RomCategory? =
        if (rom.absolutePath in skippedRoms) RomCategory.N3DS else GameTitles.platform(this, rom)

    /** A skipped 3DS cart's tag: what's in the way, in two or three words. */
    internal fun skipTag(s: RomFolder.Skipped): String = when (s.why) {
        RomFolder.Skip.NOT_PLAYED -> if (s.region != null && s.region != "US") "${s.region} cart" else "Not playable"
        RomFolder.Skip.OLD_ANDROID -> "Needs Android 10"
        RomFolder.Skip.NO_PLAYER -> "No 3DS player"
        RomFolder.Skip.IN_ARCHIVE -> "Unzip it"
        RomFolder.Skip.ENCRYPTED -> "Encrypted"
    }

    /** Why a skipped 3DS cart doesn't play here, in one plain sentence: a tap on it says this. */
    internal fun skipSentence(s: RomFolder.Skipped): String = when (s.why) {
        RomFolder.Skip.NOT_PLAYED -> when {
            s.region != null && s.region != "US" && s.game != null ->
                tr("This is the {0} cart of {1}. Ropeaway plays the US carts of its 3DS games only.", s.region, s.game)
            s.region != null && s.region != "US" ->
                tr("This is a {0} cart. Ropeaway plays the US carts of its 3DS games only.", s.region)
            else -> tr("Ropeaway doesn't play this 3DS game. The manual lists the ones it plays.")
        }
        RomFolder.Skip.OLD_ANDROID -> tr("3DS games need Android 10 or later, and this device has an older one.")
        RomFolder.Skip.NO_PLAYER -> tr("This copy of Ropeaway has no 3DS player. The release APK has one.")
        RomFolder.Skip.IN_ARCHIVE -> tr("This 3DS game is inside a .zip or .7z. Unzip it into the folder and it plays.")
        RomFolder.Skip.ENCRYPTED -> tr("This 3DS game is encrypted. Ropeaway plays decrypted dumps only.")
    }

    /** A fan game the library found in a linked folder: FAN GAMES' player plays it where it is ([FanGames.play]), with
     * All files access asked for first when it isn't granted. */
    private fun playFanGame(dir: File) {
        if (!StorageAccess.hasAllFilesAccess(this)) {
            StorageAccess.requestAllFilesAccess(this)
            Toast.makeText(this, tr("Grant \"All files access\", then tap the game again"), Toast.LENGTH_LONG).show()
            return
        }
        // Deleted or moved since the last scan: say so plainly and rescan, so its tile goes away.
        if (FanGames.gone(dir)) {
            Toast.makeText(this, tr("This game's folder is gone. It may have been moved or deleted."), Toast.LENGTH_LONG).show()
            rescanRomsFolder()
            return
        }
        FanGames.play(this, dir)
    }

    /** A launch waiting on [RomCrcs.prepare] (its game): [GameLoadingCover] dims the library over it, and nothing else
     * can be pressed or started meanwhile. Internal for ui-preview. */
    internal var preparing by mutableStateOf<File?>(null)

    private fun play(rom: File) {
        if (preparing != null) return
        // Found in a linked folder: a fan game plays on FAN GAMES' player, and a 3DS cart that can't play here says why.
        if (rom.absolutePath in fanDirs) { playFanGame(rom); return }
        if (rom.absolutePath in switchRoms) { launchInPeanuts(rom); return }
        if (rom.absolutePath in linkedRoms) { openLinked(rom); return }
        skippedRoms[rom.absolutePath]?.takeIf { it.why != RomFolder.Skip.ENCRYPTED }?.let {
            Toast.makeText(this, skipSentence(it), Toast.LENGTH_LONG).show()
            return
        }
        // A 3DS cart: never the GBA / DS player (nor its CRC of gigabytes). NATIVE 3DS once its built game is picked (or
        // when it's the only 3DS player in this APK), else Azahar, which reads the cart itself.
        if (com.pokedaisy.app.native3ds.Native3ds.titleId(rom) != null || com.pokedaisy.app.n3ds.N3dsCart.isCartName(rom)) {
            if (rom.absolutePath in prefs.fullDexRoms && FullDexPlayer.lists(rom) && openFullDexList(rom)) return
            if (!playsAzahar(rom)) { launchNative3ds(rom); return }
            // The 3DS player didn't start here last time: say so once, and the next PLAY tries again (it may crash again).
            if (n3dsProblem() != null) {
                com.pokedaisy.app.n3ds.N3dsHealth.clear(filesDir)
                // It was AZAHAR RF that didn't start: back to the core that runs everywhere.
                if (prefs.n3dsCore.runs() == com.pokedaisy.app.companion.N3dsCore.AZAHAR_RF) {
                    prefs.n3dsCore = com.pokedaisy.app.companion.N3dsCore.AZAHAR
                    Toast.makeText(this, tr("AZAHAR RF couldn't start on this device, so 3DS CORE is back on AZAHAR. Tap PLAY again."), Toast.LENGTH_LONG).show()
                    n3dsHealth = null
                    return
                }
                Toast.makeText(this, tr("The 3DS player couldn't start on this device. Tap PLAY again to try once more."), Toast.LENGTH_LONG).show()
                n3dsHealth = null
                return
            }
            launchHere(rom)
            return
        }
        // A ROM whose CRC isn't known (or an archive) is read / unpacked first, off the UI thread: the game's window did
        // it on its own and froze on a 512 MB DS cart.
        if (RomCrcs.needsPrepare(this, rom)) {
            preparing = rom
            kotlin.concurrent.thread(name = "pokedaisy-prepare") {
                RomCrcs.prepare(this, rom)
                runOnUiThread {
                    launch(rom)
                    preparing = null
                }
            }
            return
        }
        launch(rom)
    }

    private fun fullDexInstalled(): Boolean =
        runCatching { packageManager.getPackageInfo(FullDexPlayer.PACKAGE, 0) }.isSuccess

    /** PLAYER: FULLDEX on or off for [rom]; on without FullDex installed points at its releases. */
    private fun setFullDex(rom: File, on: Boolean) {
        prefs.fullDexRoms = if (on) prefs.fullDexRoms + rom.absolutePath else prefs.fullDexRoms - rom.absolutePath
        if (on && !fullDexInstalled()) {
            Toast.makeText(this, tr("Install FullDex first: its page is opening"), Toast.LENGTH_LONG).show()
            runCatching { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(FullDexPlayer.RELEASES))) }
        } else if (on) {
            val msg = if (FullDexPlayer.lists(rom)) {
                tr("PLAY now opens FullDex. This game's save there is separate from yours here")
            } else if (prefs.fullDexSavesDir == null) {
                tr("PLAY now opens FullDex. Set FULLDEX SAVES FOLDER to bring your save along")
            } else {
                tr("PLAY now opens FullDex")
            }
            Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
        }
        bump()
    }

    /** [rom] in the player's own FullDex app: the save goes over first (backed up), and comes back when FullDex hands
     * back (playInFullDex). */
    private fun launchInFullDex(rom: File) {
        if (!fullDexInstalled()) {
            Toast.makeText(this, tr("FullDex isn't installed. Playing here instead"), Toast.LENGTH_LONG).show()
            launchHere(rom)
            return
        }
        val theirs = prefs.fullDexSavesDir?.let { dir -> FullDexPlayer.saveName(rom)?.let { File(dir, it) } }
        val h = FullDexPlayer.HandOff(SavesLocation.saveFor(this, prefs, rom), theirs, File(filesDir, "fulldex-backups"))
        when (FullDexPlayer.handIn(h)) {
            FullDexPlayer.In.FAILED -> {
                Toast.makeText(this, tr("Your save couldn't be copied to FullDex, so it didn't start"), Toast.LENGTH_LONG).show()
                return
            }
            FullDexPlayer.In.THEIRS_NEWER ->
                Toast.makeText(this, tr("FullDex's save is newer than yours, so it was kept. Both are in the backups"), Toast.LENGTH_LONG).show()
            else -> Unit
        }
        prefs.lastRomPath = rom.absolutePath
        prefs.pushRecentRom(rom.absolutePath)
        fullDexGame = rom to h
        try {
            playInFullDex.launch(FullDexPlayer.intent(this, rom))
        } catch (e: Exception) {
            fullDexGame = null
            Toast.makeText(this, tr("FullDex couldn't open this game. Playing here instead"), Toast.LENGTH_LONG).show()
            launchHere(rom)
        }
    }

    /** A 3DS game in FullDex: nothing can hand it one, so FullDex opens on its list and the player picks it there. */
    private fun openFullDexList(rom: File): Boolean {
        val intent = packageManager.getLaunchIntentForPackage(FullDexPlayer.PACKAGE)
        if (intent == null || runCatching { startActivity(intent) }.isFailure) {
            Toast.makeText(this, tr("FullDex isn't installed. Playing here instead"), Toast.LENGTH_LONG).show()
            return false
        }
        val msg = if (rom.extension.equals("3ds", true)) tr("Pick {0} in FullDex's 3DS Beta tab", romLabel(rom))
        else tr("FullDex reads .3ds files. Put a copy of this game with that ending in its ROMs folder")
        Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
        prefs.lastRomPath = rom.absolutePath
        prefs.pushRecentRom(rom.absolutePath)
        return true
    }

    private fun launch(rom: File) {
        if (rom.absolutePath in prefs.fullDexRoms && FullDexPlayer.plays(rom)) {
            launchInFullDex(rom)
            return
        }
        launchHere(rom)
    }

    /** SYNC FOLDER's answers, in the order they're listed. */
    private enum class SyncPick { USE, KEEP, LATER }

    /** The SYNC FOLDER's copy is newer, or both changed: which save the game starts from. CANCEL doesn't start it. */
    @Composable
    private fun SyncQuestion(a: SyncAsk, m: GbaTextMetrics) {
        val c = a.check
        val theirs = c.remote ?: return
        val from = theirs.device.ifEmpty { tr("another device") }
        OptionSelector(
            if (c.state == SaveSync.State.CONFLICT) tr("TWO DIFFERENT SAVES") else tr("SYNCED SAVE"),
            SyncPick.entries.toList(), SyncPick.USE,
            {
                when (it) {
                    SyncPick.USE -> tr("USE SYNCED SAVE")
                    SyncPick.KEEP -> tr("KEEP THIS ONE")
                    SyncPick.LATER -> tr("LATER")
                }
            },
            m,
            onPick = { pick ->
                syncAsk = null
                when (pick) {
                    SyncPick.USE -> useSyncedSave(a)
                    SyncPick.KEEP -> { SaveSync.keepMine(c, syncRecords, SaveSync.gameName(a.rom)); launchHere(a.rom, synced = true) }
                    SyncPick.LATER -> launchHere(a.rom, synced = true)
                }
            },
            onDismiss = { syncAsk = null },
            note = if (c.state == SaveSync.State.CONFLICT) tr("This save and the SYNC FOLDER's both changed since they were last synced.")
                else tr("The SYNC FOLDER has a newer save for this game."),
            detail = {
                when (it) {
                    SyncPick.USE -> from + ", " + SaveSync.whenText(theirs.time)
                    SyncPick.KEEP -> if (c.local) tr("THIS DEVICE") + ", " + SaveSync.whenText(c.localTime) else tr("NO SAVE HERE YET")
                    SyncPick.LATER -> tr("ASK NEXT TIME")
                }
            },
        )
    }

    /** This device's SYNC FOLDER records: the copy each game last synced. */
    private val syncRecords get() = File(filesDir, "save-sync")

    /** USE SYNCED SAVE: the folder's copy becomes the game's save (its own backed up first), off the UI thread, then
     * the game starts. */
    private fun useSyncedSave(a: SyncAsk) {
        Thread({
            val why = SaveSync.useSynced(a.check, File(prefs.saveSyncDir ?: ""), syncRecords, SaveSync.gameName(a.rom), a.save)
            runOnUiThread {
                // Not used: the save is as it was, and the game doesn't start (the player sees why and starts it again).
                val say = when (why) {
                    null -> null
                    SaveSync.NotUsed.COPY_CHANGED -> tr("The synced save changed or can't be read now, so your save wasn't replaced")
                    SaveSync.NotUsed.SAVE_CHANGED -> tr("Your save changed while you were asked, so it wasn't replaced")
                    SaveSync.NotUsed.NO_BACKUP, SaveSync.NotUsed.WRITE_FAILED -> tr("Couldn't back up or replace your save, so it's as it was")
                }
                if (say != null) Toast.makeText(this, say, Toast.LENGTH_LONG).show() else launchHere(a.rom, synced = true)
            }
        }, "pokedaisy-sync").start()
    }

    /** SYNC FOLDER on: [rom]'s save against the folder's copy (off the UI thread). True when that went to a question
     * or a check; [launchHere] runs again once it's answered. */
    private fun syncFirst(rom: File): Boolean {
        val dir = prefs.saveSyncDir ?: return false
        if (com.pokedaisy.app.n3ds.N3dsCart.isCartName(rom)) return false
        val save = SavesLocation.saveFor(this, prefs, rom)
        Thread({
            val c = runCatching { SaveSync.check(File(dir), syncRecords, SaveSync.gameName(rom), save) }
                .getOrDefault(SaveSync.Check(SaveSync.State.UNREADABLE))
            runOnUiThread {
                when (c.state) {
                    SaveSync.State.NO_FOLDER ->
                        Toast.makeText(this, tr("The SYNC FOLDER can't be reached, so this game's save stays as it is here"), Toast.LENGTH_LONG).show()
                    SaveSync.State.UNREADABLE ->
                        Toast.makeText(this, tr("The SYNC FOLDER's save for this game can't be read yet (still syncing?), so it was left alone"), Toast.LENGTH_LONG).show()
                    else -> Unit
                }
                if (c.asks) syncAsk = SyncAsk(rom, save, c) else launchHere(rom, synced = true)
            }
        }, "pokedaisy-sync").start()
        return true
    }

    private fun launchHere(rom: File, synced: Boolean = false) {
        // SYNC FOLDER: a newer save there is asked about first.
        if (!synced && syncFirst(rom)) return
        // The game puts its own window on the second screen.
        secondScreen.dismiss()
        launcher.menu = null
        prefs.lastRomPath = rom.absolutePath
        prefs.pushRecentRom(rom.absolutePath)
        // Opened on the bottom screen, the game still goes to the top one (Screens.mainDisplayLaunch).
        val onMain = Screens.mainDisplayLaunch(this)
        // A 3DS game plays on Azahar, in its own activity (both screens, its own menu). By name: the UI preview builds
        // this file without the game screens.
        val intent = if (com.pokedaisy.app.n3ds.N3dsCart.isCartName(rom)) {
            Intent().setClassName(packageName, com.pokedaisy.app.n3ds.N3dsCart.ACTIVITY).putExtra(EXTRA_ROM, rom.absolutePath)
        } else {
            Intent(this, PokeDaisyActivity::class.java).putExtra(EXTRA_ROM, rom.absolutePath)
                .putExtra(EXTRA_LAUNCHED_FROM, CrashReports.LAUNCHED_FROM_LIBRARY)
        }
        // As the home screen, a game gets its own task: the home button comes back to Home and the game waits in Recents.
        if (onMain != null || this is HomeScreenActivity) intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        startActivity(intent, onMain)
    }

    /** Blocking: fetches+caches [rom]'s cover over the network - its
     * RetroAchievements box art when a Web API key is set, else SteamGridDB's
     * icon for a known game ([CoverArtSync.fetchOne] — shared with
     * SettingsActivity's Cover Art screen). Call only from a background thread
     * — never the UI thread (network I/O), never inside a Compose recomposition
     * (the ROM's SHA1 / MD5 are whole-file reads). */
    private fun generateAutoCoverBlocking(rom: File, ss: CoverArtSync.ScreenScraperPass = CoverArtSync.ScreenScraperPass.of(prefs)): Boolean =
        CoverArtSync.fetchOne(rom, coverFile(rom), prefs, ss = ss, mediaRoot = GameMedia.root(this), label = romLabel(rom)) in
            setOf(CoverArtSync.Status.FETCHED, CoverArtSync.Status.REPLACED)

    /** Fire-and-forget wrapper for a single ROM — used right after import or
     * a manual Reset Cover, both triggered from the UI thread. */
    private fun generateAutoCoverAsync(rom: File) {
        Thread({
            generateAutoCoverBlocking(rom)
            runOnUiThread { launcher.mediaChanged(); bump() }
        }, "pokedaisy-cover-fetch").apply { isDaemon = true; start() }
    }

    /** Backfills a cover for every listed ROM that doesn't have one yet
     * (skips ROMs with a manually-picked cover) — called on Refresh so ROMs
     * imported before an API key was set, or before this feature existed,
     * catch up. Runs entirely off the UI thread: hashing + fetching several
     * ROMs in a row is real work (see generateAutoCoverBlocking's doc). */
    private fun backfillCovers() {
        Thread({
            val ss = CoverArtSync.ScreenScraperPass.of(prefs)
            val any = listRoms().filter { it.isFile }.map { generateAutoCoverBlocking(it, ss) }.any { it }
            runOnUiThread {
                // ScreenScraper media may have landed without a new cover.
                if (prefs.screenScraperAccount != null) launcher.mediaChanged()
                if (any || prefs.screenScraperAccount != null) bump()
            }
        }, "pokedaisy-cover-backfill-scan").apply { isDaemon = true; start() }
    }

    /** REPLACE COVER's window: the ROM it's open for (internal for the ui-preview harness). */
    internal var coverPickerFor by mutableStateOf<File?>(null)
    /** Canned picker data for the ui-preview harness (no network there). */
    internal var coverSourceOverride: CoverSource? = null
    private var coverSaving by mutableStateOf(false)
    /** EXPAND's one-time introduction is up ([com.pokedaisy.app.companion.ui.ExpandIntro]). */
    private var expandIntro by mutableStateOf(false)
    /** This update's WHAT'S NEW, until it's closed (internal for the ui-preview harness). */
    internal var whatsNew by mutableStateOf<com.pokedaisy.app.companion.WhatsNew.Notes?>(null)
    /** The support window is up ([com.pokedaisy.app.companion.SupportAsk]; internal for ui-preview). */
    internal var supportAsk by mutableStateOf(false)
    private var coverError by mutableStateOf<String?>(null)

    /** Downloads the picked icon over [rom]'s cover (only swapped once it has
     * fully arrived) and marks it manual, so Refresh won't touch it and
     * RESET COVER can go back to the automatic pick. */
    private fun saveSteamGridCover(rom: File, icon: SteamGridDbClient.Icon) {
        coverSaving = true
        coverError = null
        Thread({
            // ScreenScraper's tile is a file already here (its path); the others are downloads.
            val ok = if (icon.url.startsWith("/")) {
                runCatching { File(icon.url).copyTo(coverFile(rom), overwrite = true) }.isSuccess
            } else {
                SteamGridDbClient.download(icon.url, coverFile(rom))
            }
            runOnUiThread {
                coverSaving = false
                if (ok) {
                    prefs.setRomCoverManual(rom, true)
                    coverPickerFor = null
                    bump()
                } else {
                    coverError = tr("COULDN'T DOWNLOAD THAT ONE - TRY ANOTHER")
                }
            }
        }, "pokedaisy-cover-pick").apply { isDaemon = true; start() }
    }

    /** INFO: the quick facts at once, then again with the hashes (a whole-ROM read). */
    private fun showInfo(rom: File) {
        gameInfo = GameInfo.read(this, prefs, rom, hashes = false)
        if (com.pokedaisy.app.n3ds.N3dsCart.isCartName(rom)) return
        Thread({
            val full = GameInfo.read(this, prefs, rom, hashes = true)
            runOnUiThread { if (gameInfo?.title == full.title) gameInfo = full }
        }, "pokedaisy-game-info").apply { isDaemon = true; start() }
    }

    /** Reads the picked save (anything over [GameSaves.MAX_BYTES] isn't one) for its confirm. */
    private fun readPickedSave(rom: File, uri: Uri, slot: Int? = null) {
        Thread({
            val bytes = runCatching {
                contentResolver.openInputStream(uri)?.use { input ->
                    val out = java.io.ByteArrayOutputStream()
                    val buf = ByteArray(1 shl 14)
                    while (out.size() <= GameSaves.MAX_BYTES) {
                        val n = input.read(buf)
                        if (n < 0) break
                        out.write(buf, 0, n)
                    }
                    out.toByteArray()
                }
            }.getOrNull()
            val name = RomUris.displayName(this, uri) ?: tr("the picked file")
            runOnUiThread {
                when {
                    bytes == null || bytes.isEmpty() -> Toast.makeText(this, tr("Couldn't read {0}", name), Toast.LENGTH_LONG).show()
                    bytes.size > GameSaves.MAX_BYTES -> Toast.makeText(this, tr("{0} is too big to be a GBA save", name), Toast.LENGTH_LONG).show()
                    slot != null && slot != saveSlots(rom).active -> uploadToSlot(rom, slot, bytes, name)
                    else -> {
                        // Another emulator's save, unwrapped and sized as the game's own (SaveImport), as IMPORT SAVES does.
                        val current = SavesLocation.saveFor(this, prefs, rom)
                        when (val r = SaveImport.convertFor(rom, bytes, current)) {
                            is SaveImport.Result.Ok -> saveLoad = PendingSaveLoad(rom, r.bytes, name, r.fixed)
                            is SaveImport.Result.Failed -> Toast.makeText(this, r.reason, Toast.LENGTH_LONG).show()
                        }
                    }
                }
            }
        }, "pokedaisy-read-save").apply { isDaemon = true; start() }
    }

    /** UPLOAD A SAVE FILE into slot [slot], not the one in play: made the game's own save, then kept as the slot's. */
    private fun uploadToSlot(rom: File, slot: Int, bytes: ByteArray, name: String) {
        Thread({
            val slots = saveSlots(rom)
            val msg = when (val r = SaveImport.convertFor(rom, bytes, slots.savedFile(slot))) {
                is SaveImport.Result.Ok ->
                    if (runCatching { slots.putKept(slot, r.bytes) }.getOrDefault(false)) tr("{0} is slot {1}'s save now", name, slot)
                    else tr("Couldn't write the save into slot {0}. Nothing changed", slot)
                is SaveImport.Result.Failed -> r.reason
            }
            runOnUiThread { Toast.makeText(this, msg, Toast.LENGTH_LONG).show(); bump() }
        }, "pokedaisy-upload-slot").apply { isDaemon = true; start() }
    }

    /** IMPORT SAVES (TOOLS, [rom] null) or a game's IMPORT SAVE: finds other emulators' saves off the UI thread. Without
     * All files access only the ROM folders can be read, so it asks for it first (TOOLS) or offers PICK A FILE (a game). */
    private fun showImport(rom: File?) {
        val access = StorageAccess.hasAllFilesAccess(this)
        if (!access && rom == null) {
            StorageAccess.requestAllFilesAccess(this)
            Toast.makeText(this, tr("Grant \"All files access\", then tap the button again"), Toast.LENGTH_LONG).show()
            return
        }
        if (!access) { importPick = ImportPick(rom, emptyList(), noAccess = true); return }
        Toast.makeText(this, tr("Looking for saves..."), Toast.LENGTH_SHORT).show()
        Thread({
            val games = if (rom != null) listOf(rom) else listRoms()
            val places = SaveImport.places(StorageAccess.volumeRoots(), prefs.romsFolders.map(::File))
            val saveOf = { g: File -> SavesLocation.saveFor(this, prefs, g) }
            val rows = SaveImport.findAll(places).mapNotNull { f ->
                val g = SaveImport.match(f, games, saveOf) ?: return@mapNotNull null
                SaveImport.judge(f, g, saveOf(g))
            }.sortedWith(compareBy({ romLabel(it.rom).lowercase() }, { it.state.ordinal }, { -it.found.whenMs }))
            runOnUiThread { importPick = ImportPick(rom, rows) }
        }, "pokedaisy-find-saves").apply { isDaemon = true; start() }
    }

    /** `EMERALD · RETROARCH · NEWER · 2026-12-10` (every game) or `RETROARCH · NEWER · 2026-12-10` (one). */
    private fun importRowLabel(j: SaveImport.Judged, withGame: Boolean): String {
        val parts = mutableListOf<String>()
        if (withGame) parts += romLabel(j.rom)
        parts += j.found.label
        parts += SaveImport.stateWord(j.state)
        parts += java.text.SimpleDateFormat("yyyy-MM-dd", java.util.Locale.US).format(java.util.Date(j.found.whenMs))
        return parts.joinToString(" · ")
    }

    /** Writes each picked save as its game's ([GameSaves.load]: the old save renamed to a backup, the new one read back). */
    private fun importSaves(list: List<SaveImport.Judged>) {
        Thread({
            var done = 0
            var failed: String? = null
            for (j in list) {
                val r = j.result as? SaveImport.Result.Ok ?: continue
                // Not if the game's save changed since the list was made (it was NEW: still none).
                if (j.state == SaveImport.State.NEW && SavesLocation.saveFor(this, prefs, j.rom).isFile) continue
                when (val w = GameSaves.load(this, prefs, j.rom, r.bytes)) {
                    is GameSaves.Result.Loaded -> done++
                    is GameSaves.Result.Failed -> failed = w.reason
                }
            }
            runOnUiThread {
                val msg = failed ?: if (done == 1) tr("Imported. The game starts from it next time.") else tr("Imported {0} saves.", done)
                Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
                bump()
            }
        }, "pokedaisy-import-saves").apply { isDaemon = true; start() }
    }

    private fun saveSlots(rom: File) = SaveSlots(File(filesDir, SaveSlots.DIR), SaveStates.crc32(rom))

    /** SAVE SLOTS: each slot's line, read off the UI thread, then the pick. */
    private fun showSlots(rom: File, open: Int? = null) {
        Thread({
            val slots = saveSlots(rom)
            val live = SavesLocation.saveFor(this, prefs, rom)
            val saves = (1..SaveSlots.COUNT).map { n -> slots.saveOf(n, live) }
            val labels = (1..SaveSlots.COUNT).map { n -> slotLabel(rom, n, saves[n - 1], n == slots.active) }
            runOnUiThread {
                val pick = SlotPick(rom, labels, saves.map { it == null }, slots.active)
                if (open != null) slotAct = SlotAct(pick, open) else slotPick = pick
            }
        }, "pokedaisy-save-slots").apply { isDaemon = true; start() }
    }

    /** MOVE TO ANOTHER SLOT: slots [a] and [b] trade places (the game isn't running: the library is in front). */
    private fun moveSlot(rom: File, a: Int, b: Int) {
        Thread({
            val ok = runCatching { saveSlots(rom).swap(a, b) }.getOrDefault(false)
            runOnUiThread {
                Toast.makeText(this, if (ok) tr("Slot {0} is now slot {1}", a, b) else tr("Couldn't move it. Nothing changed"), Toast.LENGTH_LONG).show()
                bump()
            }
        }, "pokedaisy-move-slot").apply { isDaemon = true; start() }
    }

    /** `SLOT 1 · IN PLAY · TRAINER MAY · 12:34 · 2026-12-10 21:05`, or `SLOT 2 · EMPTY`. */
    private fun slotLabel(rom: File, n: Int, save: File?, inPlay: Boolean): String {
        val parts = mutableListOf(tr("SLOT {0}", n))
        if (inPlay) parts += tr("IN PLAY")
        if (save == null) return (parts + tr("EMPTY")).joinToString(" · ")
        // A Gen 3 save's trainer and play time, where the layout is known.
        runCatching {
            val format = com.pokedaisy.app.companion.data.save.Gen3SaveFormat.forGameCode(RomIdentity.gameCode(rom)) ?: return@runCatching
            val parsed = com.pokedaisy.app.companion.data.save.Gen3SaveFile.parse(save.readBytes(), format)
            if (parsed is com.pokedaisy.app.companion.data.save.Gen3SaveFile.Parsed.Ok) {
                val data = com.pokedaisy.app.companion.data.save.Gen3SaveData(parsed.save)
                data.trainerName.trim().takeIf { it.isNotEmpty() }?.let { parts += tr("TRAINER {0}", it) }
                parts += data.playTime
            }
        }
        parts += java.text.SimpleDateFormat("yyyy-MM-dd HH:mm", java.util.Locale.US).format(java.util.Date(save.lastModified()))
        return parts.joinToString(" · ")
    }

    /** Puts slot [to] in play (the game isn't running: the library is in front). */
    private fun switchSlot(rom: File, to: Int) {
        Thread({
            val live = SavesLocation.saveFor(this, prefs, rom)
            val states = SaveStates(getExternalFilesDir(null) ?: filesDir, SaveStates.crc32(rom))
            val statesDir = states.resumeFile.parentFile!!
            val result = saveSlots(rom).switchTo(to, live, statesDir, states.freshBootFile) { save ->
                SaveBackups.snapshot(save, force = true)
            }
            runOnUiThread {
                val msg = when (result) {
                    is SaveSlots.Result.Switched -> tr("Slot {0} is in play", to)
                    is SaveSlots.Result.Failed -> result.reason
                }
                Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
                bump()
            }
        }, "pokedaisy-switch-slot").apply { isDaemon = true; start() }
    }

    /** Every backup of [rom]'s save: the ones each start takes ([SaveBackups]) and LOAD SAVE's. */
    private fun showBackups(rom: File) {
        val save = SavesLocation.saveFor(this, prefs, rom)
        val dir = save.parentFile ?: SavesLocation.dir(this, prefs)
        val files = (SaveBackups.list(save) + RomArchive.saveNames(rom).flatMap { GameSaves.backups(dir, it) })
            .distinctBy { it.absolutePath }
            .sortedByDescending { it.name.substringAfter(".backup-") }
        if (files.isEmpty()) {
            Toast.makeText(this, tr("No backups of this game's save yet"), Toast.LENGTH_LONG).show()
        } else {
            backupPick = BackupPick(rom, files)
        }
    }

    /** `2026-10-07 23:35  FLASH 128K` from `<game>.backup-20261007-233512.srm`. */
    private fun backupLabel(f: File): String {
        val stamp = f.name.substringAfter(".backup-").substringBefore('.')
        val date = runCatching {
            val d = java.text.SimpleDateFormat("yyyyMMdd-HHmmss", java.util.Locale.US).parse(stamp)!!
            java.text.SimpleDateFormat("yyyy-MM-dd HH:mm", java.util.Locale.US).format(d)
        }.getOrDefault(f.name)
        return date + (GameSaves.kind(f.length())?.let { "  $it" } ?: "")
    }

    /** A backup goes through LOAD SAVE's own confirm, so the current save is kept too. */
    private fun readBackup(rom: File, f: File) {
        Thread({
            val bytes = runCatching { f.readBytes() }.getOrNull()
            runOnUiThread {
                if (bytes == null || bytes.isEmpty()) Toast.makeText(this, tr("Couldn't read {0}", f.name), Toast.LENGTH_LONG).show()
                else saveLoad = PendingSaveLoad(rom, bytes, f.name)
            }
        }, "pokedaisy-read-backup").apply { isDaemon = true; start() }
    }

    private fun loadSave(p: PendingSaveLoad) {
        Thread({
            val result = GameSaves.load(this, prefs, p.rom, p.bytes)
            runOnUiThread {
                val msg = when (result) {
                    is GameSaves.Result.Loaded -> result.backup?.let { tr("Save loaded - the old one is {0}", it.name) } ?: tr("Save loaded")
                    is GameSaves.Result.Failed -> result.reason
                }
                Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
                bump()
            }
        }, "pokedaisy-load-save").apply { isDaemon = true; start() }
    }

    /** Takes [rom] out of the library, keeping the file, its name, cover and saves;
     * Settings > HIDDEN GAMES shows it again. */
    private fun hideRom(rom: File) {
        prefs.hiddenRoms = prefs.hiddenRoms + rom.absolutePath
        Toast.makeText(this, tr("Hidden - show it again in Settings > Hidden games"), Toast.LENGTH_SHORT).show()
        bump()
    }

    private fun setManualCover(rom: File, uri: Uri) {
        runCatching {
            val src = contentResolver.openInputStream(uri)?.use { BitmapFactory.decodeStream(it) } ?: return
            val cropped = cropToIconAspect(src)
            val out = coverFile(rom)
            out.parentFile?.mkdirs()
            val tmp = File(out.parentFile, "${out.name}.tmp")
            tmp.outputStream().use { cropped.compress(Bitmap.CompressFormat.PNG, 92, it) }
            tmp.renameTo(out)
            prefs.setRomCoverManual(rom, true)
        }
    }

    /** Reverts to the auto cover: clears the manual flag, drops the current
     * file, and immediately re-queues a fetch so a cover is never left
     * simply missing (for a known, fetchable hack; otherwise back to the
     * placeholder icon). */
    private fun resetCover(rom: File) {
        prefs.setRomCoverManual(rom, false)
        coverFile(rom).delete()
        bump()
        generateAutoCoverAsync(rom)
    }

    /** The picked picture whole (a tall cover keeps its 2:3, a square box its square: the tile fits it, never cuts it),
     * its width capped at [MAX_COVER_WIDTH] so a manually-picked photo doesn't balloon the covers/ folder. */
    private fun cropToIconAspect(src: Bitmap): Bitmap {
        if (src.width <= MAX_COVER_WIDTH) return src
        val scale = MAX_COVER_WIDTH.toFloat() / src.width
        return Bitmap.createScaledBitmap(src, MAX_COVER_WIDTH, (src.height * scale).toInt().coerceAtLeast(1), true)
    }

    /**
     * Copies [uri] aside and checks it with [CompanionSupport] (a whole-file
     * hash for big ROMs, so off the UI thread): a supported ROM goes straight
     * into the library, anything else waits on the "not supported" confirm.
     * A `.zip` / `.7z` is unpacked: its ROM joins the library under the
     * archive's name (`Emerald.zip` -> `Emerald.gba`).
     */
    private fun startImport(uri: Uri, play: Boolean) {
        // VIEW is exported: any app can point it anywhere. Never this app's own files (RomIntake).
        if (RomIntake.isOwn(this, uri)) return
        Thread({
            val pending = try {
                var tmp = File(importDir, "import-${System.currentTimeMillis()}.gba")
                try {
                    contentResolver.openInputStream(uri)?.use { input -> tmp.outputStream().use { RomIntake.copyCapped(input, it) } }
                } catch (t: Throwable) {
                    tmp.delete()
                    throw t
                }
                var name = RomUris.sanitizeFileName(RomUris.displayName(this, uri) ?: "imported-${System.currentTimeMillis()}.gba")
                // A BPS, UPS or IPS patch picked as a ROM file (or opened with the app): PATCH A ROM takes it from here.
                if (RomPatch.looksLikePatch(tmp.inputStream().use { s -> ByteArray(5).also { s.read(it) } })) {
                    tmp.delete()
                    runOnUiThread { patcher.start(uri, name) }
                    return@Thread
                }
                RomArchive.sniff(tmp)?.let { format ->
                    val rom = File(importDir, "${tmp.name}.rom")
                    val entry = RomArchive.extract(tmp, rom, format)
                    tmp.delete()
                    if (entry == null) {
                        runOnUiThread { Toast.makeText(this, tr("No GBA ROM in {0}", name), Toast.LENGTH_LONG).show() }
                        return@Thread
                    }
                    val base = name.takeIf { it.substringAfterLast('.', "").lowercase() in RomArchive.EXTENSIONS }
                        ?.substringBeforeLast('.') ?: entry.name.substringAfterLast('/').substringBeforeLast('.')
                    name = RomUris.sanitizeFileName("$base.${entry.extension}")
                    tmp = rom
                }
                if (tmp.length() > 0 && RomIdentity.looksLikeRom(tmp)) {
                    PendingImport(tmp, name, RomUris.originalPath(this, uri), play)
                } else {
                    tmp.delete(); null
                }
            } catch (t: Throwable) {
                null
            } ?: return@Thread
            // (AUTO counts: its PARTY and BAG are read, so no NOT SUPPORTED question.)
            val supported = CompanionSupport.isSupported(pending.tmp) || CompanionSupport.readsAuto(pending.tmp)
            runOnUiThread { if (supported) finishImport(pending) else pendingImport = pending }
        }, "pokedaisy-import").apply { isDaemon = true; start() }
    }

    /** Moves an accepted import into the library (replacing a same-named ROM, as before). */
    private fun finishImport(p: PendingImport) {
        val out = File(romsDir, p.name)
        if (!p.tmp.renameTo(out)) {
            runCatching { p.tmp.copyTo(out, overwrite = true) }
            p.tmp.delete()
        }
        if (out.length() > 0) {
            prefs.setRomSourcePath(out, p.sourcePath)
            generateAutoCoverAsync(out)
            identifyGames()
            if (p.play) play(out)
        }
        bump()
    }


    // ---- the dual-screen launcher ---------------------------------------------

    /** Both screens' launcher state (internal for ui-preview). */
    internal val launcher = LauncherState().apply { onPickView = { pickQuickView(it) } }

    /** With a second screen (and Settings > DUAL-SCREEN LAUNCHER on): the launcher, not the classic view. */
    internal var launcherOn by mutableStateOf(false)

    /** The second screen's window: whichever of the list / media the main screen isn't showing. */
    private val secondScreen by lazy { LauncherSecondScreen(this) { LauncherSecondWindow() } }

    /** The main window's coroutine scope - X's animation needs its frame clock. */
    private var launcherScope: kotlinx.coroutines.CoroutineScope? = null

    /** Turns the launcher on or off by the displays and the setting, showing / hiding the second screen. */
    private fun syncLauncher() {
        // Only from the main display: on the second one the "other" screen would be this same one.
        val want = prefs.dualScreenLauncher && setup == null && Screens.hasSecond(this) && Screens.isOnMainDisplay(this)
        val was = launcherOn
        // The second screen only shows the game's media, which is ScreenScraper's: without it (its flag off) the list
        // stays on this one alone, and the second screen is left to the system rather than shown empty.
        val media = ScreenScraperClient.enabled
        launcherOn = want && (!media || secondScreen.show())
        if (!launcherOn || !media) secondScreen.dismiss()
        if (launcherOn && !was) refreshLauncherGames()
    }

    /** The launcher's quick views (its pills and their counts), as [refreshLauncherGames] last split the library. */
    private var launcherViews by mutableStateOf<QuickViews?>(null)

    /** The launcher's games: the open quick view of the library in its order (favorites first), the last played
     * selected at first. */
    private fun refreshLauncherGames() {
        val views = quickViewsOf(sortLibrary(this, prefs, shownRoms(), sort))
        launcherViews = views
        launcher.views = views.shown
        val open = views.open(quickView)
        val fresh = open != launcher.view && launcher.games.isNotEmpty()
        launcher.view = open
        launcher.setGames(views.games(quickView), prefer = prefs.lastRomPath, fresh = fresh)
    }

    /** Every window over the main screen (pass keys to them, not the launcher). */
    private val libraryDialogOpen
        get() = searching || pickingSort || addMenu || renaming != null || deleting != null || gameInfo != null || coverPickerFor != null ||
            pendingImport != null || patcher.step != null || saveLoad != null || backupPick != null || updates.release != null || switchInstall.release != null || crashAsk ||
            (expandIntro && !crashAsk) || battleStyleIntroShown || ssIntroShown || whatsNewShown || supportShown || seasonalShown ||
            ropeMenuFor != null || ropeToolsOpen || esDeAsk || esDeDone != null || pcGamesOpen || allAppsOpen

    /** BACK for the library's windows (OptionOverlay & co.): the newest open one closes. */
    private val libraryBack = com.pokedaisy.app.companion.ui.CompanionBack()
    /** B / BACK went to a window: its key up is that window's too (or Android's own BACK would follow). */
    private var backTaken = false

    // Setup's GAME BUTTONS: analog L2 / R2 (Retroid's triggers send no keys) as BUTTON_L2 / R2, like the game takes them.
    override fun dispatchGenericMotionEvent(event: MotionEvent): Boolean {
        val capture = setup?.capture
        if (capture != null && event.isFromSource(InputDevice.SOURCE_JOYSTICK) && capture.onTriggers(
                maxOf(event.getAxisValue(MotionEvent.AXIS_LTRIGGER), event.getAxisValue(MotionEvent.AXIS_BRAKE)),
                maxOf(event.getAxisValue(MotionEvent.AXIS_RTRIGGER), event.getAxisValue(MotionEvent.AXIS_GAS), event.getAxisValue(MotionEvent.AXIS_THROTTLE)),
            )
        ) return true
        if (capture == null && event.isFromSource(InputDevice.SOURCE_JOYSTICK) && event.action == MotionEvent.ACTION_MOVE &&
            !launcherOn && setup == null && !splashOn && !libraryDialogOpen && !ropeSheetOpen && ropeLook() != null
        ) ropeTriggerAxes(event)
        return super.dispatchGenericMotionEvent(event)
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        // A game being got ready ([GameLoadingCover]): no key acts until it starts.
        if (preparing != null) return true
        // Setup's GAME BUTTONS row waiting for a button: every key is its, before the launcher, the windows or the focus.
        if (setup?.capture?.onKey(event) == true) return true
        if (event.isFromSource(InputDevice.SOURCE_GAMEPAD) && !padAttached) padAttached = true
        if (launcherOn && setup == null && !libraryDialogOpen && launcherKey(event)) return true
        if (!launcherOn && setup == null && !splashOn && !libraryDialogOpen && !ropeSheetOpen && ropeLook() != null && ropeHomeKey(event)) return true
        // B (or BACK) with a window open closes that window, back to what opened it: the launcher's menu comes back
        // ([MenuReturnWatch]) - it used to drop to the games, or leave the library.
        if (setup == null && (event.keyCode == KeyEvent.KEYCODE_BUTTON_B || event.keyCode == KeyEvent.KEYCODE_BACK)) {
            if (event.action == KeyEvent.ACTION_DOWN) {
                if (event.repeatCount == 0 && libraryDialogOpen) backTaken = libraryBack.back()
                if (backTaken) return true
            } else if (event.action == KeyEvent.ACTION_UP && backTaken) {
                backTaken = false
                return true
            }
        }
        return super.dispatchKeyEvent(event)
    }

    /** The launcher's controls: the D-pad walks the list (the grid's rows and columns, the quick views' pills),
     * A opens the game, B its options, X swaps the screens, Y opens Settings (L / R a page - LEFT / RIGHT too in the
     * list view - SELECT the sort). True = handled. */
    private fun launcherKey(event: KeyEvent): Boolean {
        val down = event.action == KeyEvent.ACTION_DOWN
        val first = down && event.repeatCount == 0
        val code = event.keyCode
        launcher.menu?.let { menu ->
            when (code) {
                KeyEvent.KEYCODE_DPAD_UP -> if (down) menu.move(-1)
                KeyEvent.KEYCODE_DPAD_DOWN -> if (down) menu.move(1)
                KeyEvent.KEYCODE_DPAD_LEFT -> if (down) menu.moveColumn(-1)
                KeyEvent.KEYCODE_DPAD_RIGHT -> if (down) menu.moveColumn(1)
                KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER -> if (first) {
                    launcher.menu = null
                    menu.items.getOrNull(menu.cursor)?.onClick?.invoke()
                }
                KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BACK, KeyEvent.KEYCODE_ESCAPE -> if (first) launcher.menu = null
                else -> return code in LAUNCHER_KEYS
            }
            return true
        }
        val vertical = launcherRailVertical
        // BACK on TOOLS (or the rail) goes back to the games, not out of the app; its key up is taken too.
        if (code == KeyEvent.KEYCODE_BACK && (toolsOpen || launcher.navCursor >= 0)) {
            if (first) {
                launcher.navCursor = -1
                toolsOpen = false
                backTaken = true
            }
            return true
        }
        // On the GAMES / TOOLS / SETTINGS rail (a bar on a tall screen): along it, A opens the place, RIGHT (UP: the bar)
        // or B back to what's open.
        if (launcher.navCursor >= 0) {
            val last = com.pokedaisy.app.companion.ui.LibrarySection.entries.lastIndex
            val back = if (vertical) KeyEvent.KEYCODE_DPAD_RIGHT else KeyEvent.KEYCODE_DPAD_UP
            when {
                code == (if (vertical) KeyEvent.KEYCODE_DPAD_UP else KeyEvent.KEYCODE_DPAD_LEFT) ->
                    if (down) launcher.navCursor = (launcher.navCursor - 1).coerceAtLeast(0)
                code == (if (vertical) KeyEvent.KEYCODE_DPAD_DOWN else KeyEvent.KEYCODE_DPAD_RIGHT) ->
                    if (down) launcher.navCursor = (launcher.navCursor + 1).coerceAtMost(last)
                code == KeyEvent.KEYCODE_BUTTON_A || code == KeyEvent.KEYCODE_DPAD_CENTER || code == KeyEvent.KEYCODE_ENTER ->
                    if (first) launcherPick(com.pokedaisy.app.companion.ui.LibrarySection.entries[launcher.navCursor])
                code == back || code == KeyEvent.KEYCODE_BUTTON_B -> if (first) launcher.navCursor = -1
                code == KeyEvent.KEYCODE_BUTTON_Y -> if (first) openSettings()
                code == KeyEvent.KEYCODE_DPAD_LEFT || code == KeyEvent.KEYCODE_DPAD_RIGHT || code == KeyEvent.KEYCODE_DPAD_UP ||
                    code == KeyEvent.KEYCODE_DPAD_DOWN -> Unit
                else -> return code in LAUNCHER_KEYS
            }
            return true
        }
        // LEFT off the left edge (the header's first button, the first quick view, the grid's first column) onto the rail.
        if (vertical && code == KeyEvent.KEYCODE_DPAD_LEFT && !toolsOpen && (
                launcher.headerCursor == 0 ||
                    (launcher.viewCursor && launcher.views.indexOf(launcher.view) <= 0) ||
                    (launcher.headerCursor < 0 && !launcher.viewCursor && launcher.columns > 1 && launcher.selected % launcher.columns == 0)
                )
        ) {
            if (first) launcherToRail()
            return true
        }
        // DOWN off the games' last row onto the bar (a tall screen).
        if (!vertical && code == KeyEvent.KEYCODE_DPAD_DOWN && !toolsOpen && launcher.headerCursor < 0 && !launcher.viewCursor &&
            launcher.selected / launcher.columns.coerceAtLeast(1) >= launcher.games.lastIndex.coerceAtLeast(0) / launcher.columns.coerceAtLeast(1)
        ) {
            if (first) launcherToRail()
            return true
        }
        // TOOLS in the games' place: the D-pad walks its cards (UP off the top row to the header, LEFT off the first column /
        // DOWN off the last row to the rail / bar), A opens the tool, B back to the games.
        if (toolsOpen && launcher.headerCursor < 0) {
            val n = launcherTools.size
            val cols = launcher.toolColumns.coerceAtLeast(1)
            val c = launcher.toolCursor.coerceIn(0, (n - 1).coerceAtLeast(0))
            when (code) {
                KeyEvent.KEYCODE_DPAD_UP -> if (down) { if (c - cols < 0) launcher.headerCursor = 0 else launcher.toolCursor = c - cols }
                KeyEvent.KEYCODE_DPAD_DOWN -> if (down) {
                    if (c + cols <= n - 1) launcher.toolCursor = c + cols else if (!vertical) launcherToRail()
                }
                KeyEvent.KEYCODE_DPAD_LEFT -> if (down) { if (c % cols == 0) { if (vertical) launcherToRail() } else launcher.toolCursor = c - 1 }
                KeyEvent.KEYCODE_DPAD_RIGHT -> if (down && c % cols < cols - 1 && c + 1 < n) launcher.toolCursor = c + 1
                KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER, KeyEvent.KEYCODE_BUTTON_START ->
                    if (first) launcherTools.getOrNull(c)?.open?.invoke()
                KeyEvent.KEYCODE_BUTTON_B -> if (first) toolsOpen = false
                KeyEvent.KEYCODE_BUTTON_Y -> if (first) openSettings()
                else -> return code in LAUNCHER_KEYS
            }
            return true
        }
        // On the quick views' row: LEFT / RIGHT open the next view (moveColumn), A / B go back down to the games.
        if (launcher.viewCursor) {
            when (code) {
                KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER, KeyEvent.KEYCODE_BUTTON_B -> {
                    if (first) launcher.moveRow(1)
                    return true
                }
            }
        }
        // Up in the header: A presses the button, B goes back down to the list (as DOWN does).
        if (launcher.headerCursor >= 0) {
            when (code) {
                KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER -> {
                    if (first) launcherHeader().getOrNull(launcher.headerCursor)?.onClick?.invoke()
                    return true
                }
                KeyEvent.KEYCODE_BUTTON_B -> {
                    if (first) launcher.headerCursor = -1
                    return true
                }
                // Over TOOLS, DOWN goes back to its cards (there are no quick views there).
                KeyEvent.KEYCODE_DPAD_DOWN -> if (toolsOpen) {
                    if (down) launcher.headerCursor = -1
                    return true
                }
            }
        }
        when (code) {
            KeyEvent.KEYCODE_DPAD_UP -> if (down) launcher.moveRow(-1)
            KeyEvent.KEYCODE_DPAD_DOWN -> if (down) launcher.moveRow(1)
            KeyEvent.KEYCODE_DPAD_LEFT -> if (down) launcher.moveColumn(-1)
            KeyEvent.KEYCODE_DPAD_RIGHT -> if (down) launcher.moveColumn(1)
            KeyEvent.KEYCODE_BUTTON_L1 -> if (down) launcher.page(-1)
            KeyEvent.KEYCODE_BUTTON_R1 -> if (down) launcher.page(1)
            KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER, KeyEvent.KEYCODE_BUTTON_START ->
                if (first) launcher.current?.let(::play)
            KeyEvent.KEYCODE_BUTTON_B -> if (first) openLauncherMenu()
            KeyEvent.KEYCODE_BUTTON_X -> if (first) swapLauncher()
            KeyEvent.KEYCODE_BUTTON_Y -> if (first) openSettings()
            KeyEvent.KEYCODE_BUTTON_SELECT -> if (first) pickingSort = true
            else -> return false
        }
        return true
    }

    private fun openLauncherMenu() {
        val rom = launcher.current ?: return
        launcher.menu = LauncherMenu(
            romLabel(rom),
            romMenuItems(rom, onRename = { renaming = rom }, onDelete = { deleting = rom }).mapIndexed { i, item ->
                LauncherMenu.Item(item.label, item.icon, item.danger, item.opens, item.pixel) {
                    // B / BACK out of what it opens lands back here, on this entry.
                    if (item.opens) {
                        menuReturn = MenuReturn(rom, i)
                        menuReturnArmed = false
                    }
                    item.onClick()
                }
            },
        )
    }

    /** The launcher's menu to bring back (its game and entry) once what an entry opened has closed. */
    private class MenuReturn(val rom: File, val cursor: Int)
    private var menuReturn: MenuReturn? = null
    /** What it opened has shown (a window over the library, or another screen in front of it). */
    private var menuReturnArmed = false
    /** Between onResume and onPause, as Compose state. */
    private var isResumed by mutableStateOf(false)

    /** Watches for [menuReturn]'s window / screen to close, then opens the menu again where it was - unless the game went
     * (DELETE, HIDE). In the main window's composition: it needs the library's dialogs' state. */
    @Composable
    private fun MenuReturnWatch() {
        LaunchedEffect(Unit) {
            androidx.compose.runtime.snapshotFlow { libraryDialogOpen || !isResumed }.collect { busy ->
                val r = menuReturn ?: return@collect
                if (busy) {
                    menuReturnArmed = true
                    return@collect
                }
                if (!menuReturnArmed) return@collect
                menuReturn = null
                menuReturnArmed = false
                if (launcher.games.none { it.absolutePath == r.rom.absolutePath }) return@collect
                if (launcher.current?.absolutePath != r.rom.absolutePath) launcher.select(r.rom)
                openLauncherMenu()
                launcher.menu?.let { it.cursor = r.cursor.coerceIn(0, it.items.lastIndex) }
            }
        }
    }

    /** X: the list and the media trade screens, animated on both. */
    private fun swapLauncher() {
        if (!ScreenScraperClient.enabled) return
        launcherScope?.launch { launcher.swap { prefs.launcherSwapped = it } }
    }

    /** SETTINGS as the library's third tab: the rail / bar stays, no slide between them (SettingsActivity.EXTRA_TAB). */
    private fun openSettings() {
        settingsTab.launch(
            Intent(this, SettingsActivity::class.java).putExtra(SettingsActivity.EXTRA_TAB, true)
                .putExtra(SettingsActivity.EXTRA_TOOLS_NEW, libraryTools().any { it.newBadge != null }),
            androidx.core.app.ActivityOptionsCompat.makeCustomAnimation(this, 0, 0),
        )
    }

    /** The launcher on the activity's (main) screen: the list, or the media after a swap, under the library's windows. */
    @Composable
    private fun LauncherMainWindow() {
        val m = rememberGbaTextMetrics()
        val small = rememberGbaTextMetrics(textScale = 1f)
        val scope = rememberCoroutineScope()
        androidx.compose.runtime.SideEffect { launcherScope = scope }
        MenuReturnWatch()
        Box(Modifier.fillMaxSize().background(OptionColors.imageWell)) {
            Box(Modifier.fillMaxSize().launcherSwapMotion(launcher, onMain = true)) {
                if (launcher.swapped) LauncherMedia(m, small) else LauncherList(m, small, onMain = true)
            }
            LibraryDialogs(m, small)
            GameLoadingCover(m)
        }
    }

    /** The second screen's half (the media, or the list after a swap). */
    @Composable
    internal fun LauncherSecondWindow() {
        val m = rememberGbaTextMetrics()
        val small = rememberGbaTextMetrics(textScale = 1f)
        Box(Modifier.fillMaxSize().background(OptionColors.imageWell)) {
            Box(Modifier.fillMaxSize().launcherSwapMotion(launcher, onMain = false)) {
                if (launcher.swapped) LauncherList(m, small, onMain = false) else LauncherMedia(m, small)
            }
        }
    }

    @Composable
    private fun LauncherMedia(m: GbaTextMetrics, small: GbaTextMetrics) {
        LauncherMediaPane(
            launcher, GameMedia.root(this), ::coverFile, ::launcherFacts, m, small,
            video = launcherVideo,
        )
    }

    /** Plays a game's video in the media screen (null in ui-preview: no player there). */
    internal var launcherVideo: (@Composable (File, Modifier) -> Unit)? = { f, mod -> LauncherVideo(f, mod) }

    private fun launcherFacts(rom: File): LauncherFacts {
        val played = prefs.romLastPlayed(rom.absolutePath).takeIf { it > 0 }?.let {
            java.text.SimpleDateFormat("yyyy-MM-dd", java.util.Locale.US).format(java.util.Date(it))
        }
        return LauncherFacts(
            label = romLabel(rom),
            lastPlayed = played,
            hasSave = SavesLocation.saveFor(this, prefs, rom).exists(),
            signedIn = prefs.screenScraperAccount != null,
        )
    }

    /** The launcher's game list, the classic library's look: a header (sort, view, import, refresh, help, settings),
     * the quick views' pills, then the open view's games as rows or tiles - the cursor's the white card with the focus ring - and the
     * button legend bottom right. [onMain]: on the main display (the Thor's top screen, the wide one), where a row
     * has room for the file's path. A tap plays it (the cursor moves onto it first, so BACK finds it there). */
    @Composable
    private fun LauncherList(m: GbaTextMetrics, small: GbaTextMetrics, onMain: Boolean) {
        @Suppress("UNUSED_EXPRESSION") revision
        val games = launcher.games
        val grid = gridView
        val views = launcherViews
        val context = with(androidx.compose.ui.platform.LocalDensity.current) { (m.rowHeight / 2).roundToPx() }
        fun card(rom: File) = LauncherCard(
            cursor = launcher.isCursor(rom),
            onTap = { launcher.select(rom); play(rom) },
            onMenu = { launcher.select(rom); openLauncherMenu() },
        )
        val tools = remember(revision) { libraryTools() }
        val toolsNew = tools.any { it.newBadge != null }
        val section = if (toolsOpen) com.pokedaisy.app.companion.ui.LibrarySection.TOOLS else com.pokedaisy.app.companion.ui.LibrarySection.GAMES
        val railCursor = com.pokedaisy.app.companion.ui.LibrarySection.entries.getOrNull(launcher.navCursor)
        SideEffect { launcherTools = tools }
        BoxWithConstraints(Modifier.fillMaxSize()) {
            AppBackdrop(logos = true)
            // GAMES / TOOLS / SETTINGS as in the classic library: down the left of a wide screen, along the bottom of a tall one.
            val wide = maxWidth >= maxHeight
            SideEffect { launcherRailVertical = wide }
            // The bar's height (a tall screen): the legend floats over it, not on it.
            var barHeight by remember { mutableStateOf(0.dp) }
            val density = androidx.compose.ui.platform.LocalDensity.current
            Row(Modifier.fillMaxSize()) {
            if (wide) com.pokedaisy.app.companion.ui.LibraryNav(
                section, vertical = true, m, small, toolsBadge = toolsNew && !toolsOpen, top = SCREEN_MARGIN, cursor = railCursor,
                onPick = ::launcherPick,
            )
            Column(Modifier.weight(1f).fillMaxHeight()) {
                OptionTitleWindow("ROPEAWAY", m, Modifier.padding(start = SCREEN_MARGIN, end = SCREEN_MARGIN, top = SCREEN_MARGIN), leading = {
                    PixelArt(LOGO_ROWS, LOGO_PALETTE, Modifier.size(m.lineHeight))
                }) {
                    val buttons = launcherHeader()
                    SideEffect { launcher.headerCount = buttons.size }
                    buttons.forEachIndexed { i, b ->
                        HeaderIcon(b.icon, b.label, m, cursor = launcher.headerCursor == i, onClick = b.onClick)
                    }
                }
                val library = views?.library.orEmpty()
                Spacer(Modifier.height(m.u * (if (library.isNotEmpty() || toolsOpen) 8 else 4)))
                SearchStrip(m)
                if (views != null && library.isNotEmpty() && !toolsOpen) {
                    com.pokedaisy.app.companion.ui.QuickViewPills(
                        views.shown, launcher.view, views.counts, m, small,
                        onPick = { launcher.viewCursor = false; pickQuickView(it) },
                        contentPadding = PaddingValues(horizontal = SCREEN_MARGIN),
                        cursor = launcher.viewCursor,
                    )
                    Spacer(Modifier.height(m.u * 8))
                }
                // Room at the end for the legend, so the last game can scroll clear of it.
                val padding = PaddingValues(start = SCREEN_MARGIN, end = SCREEN_MARGIN, bottom = SCREEN_MARGIN + m.rowHeight * 1.6f)
                if (toolsOpen) {
                    com.pokedaisy.app.companion.ui.ToolsPage(
                        tools, m, small, contentPadding = padding, modifier = Modifier.weight(1f),
                        cursor = launcher.toolCursor.takeIf { launcher.navCursor < 0 && launcher.headerCursor < 0 } ?: -1,
                        onColumns = { launcher.toolColumns = it },
                    )
                } else if (games.isEmpty()) {
                    OptionListWindow(m, Modifier.fillMaxWidth().padding(horizontal = SCREEN_MARGIN)) {
                        GbaText(
                            if (library.isNotEmpty()) emptyViewText(launcher.view) else if (searchQuery.isNotBlank()) tr("No games match your search.")
                            else if (systemsHideAll()) tr("Your games' systems are turned off. Settings > LIBRARY > SYSTEMS ON HOME shows them again.")
                            else tr(
                                "No ROMs yet. Tap + to add a ROM file (a .gba, .zip or .7z) or your ROMs folders, or drop files into {0}",
                                "Android/data/$packageName/files/roms/",
                            ),
                            OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE,
                            modifier = Modifier.padding(m.u * 4),
                        )
                    }
                } else if (grid) {
                    val state = rememberLazyGridState(launcher.scrollIndex, launcher.scrollOffset)
                    KeepScroll({ state.firstVisibleItemIndex }, { state.firstVisibleItemScrollOffset })
                    val spacing = m.u * 4
                    BoxWithConstraints(Modifier.fillMaxWidth().weight(1f)) {
                        // GridCells.Adaptive's own count, worked out here so the D-pad knows the rows.
                        val columns = maxOf(1, ((maxWidth - SCREEN_MARGIN * 2 + spacing) / (GRID_TILE_MIN + spacing)).toInt())
                        SideEffect { launcher.columns = columns }
                        // Another quick view starts at its top (the grid would otherwise keep its first game's place).
                        LaunchedEffect(launcher.view) { if (state.firstVisibleItemIndex > 0 || state.firstVisibleItemScrollOffset > 0) state.scrollToItem(0) }
                        LaunchedEffect(launcher.selected, games, columns) {
                            val target = launcher.selected
                            val info = state.layoutInfo
                            keepInView(
                                target, info.visibleItemsInfo.map { intArrayOf(it.index, it.offset.y, it.size.height) },
                                info.viewportEndOffset - info.afterContentPadding, context,
                                { state.animateScrollBy(it) }, { state.scrollToItem(it) },
                            )
                        }
                        LazyVerticalGrid(
                            columns = GridCells.Fixed(columns),
                            state = state,
                            modifier = Modifier.fillMaxSize(),
                            contentPadding = padding,
                            horizontalArrangement = Arrangement.spacedBy(spacing),
                            verticalArrangement = Arrangement.spacedBy(spacing),
                        ) {
                            gridItemsIndexed(games, key = { _, rom -> rom.absolutePath }) { _, rom ->
                                RomTile(rom, m, small, onRename = { renaming = rom }, onDelete = { deleting = rom }, launcherCard = card(rom))
                            }
                        }
                    }
                } else {
                    val state = androidx.compose.foundation.lazy.rememberLazyListState(launcher.scrollIndex, launcher.scrollOffset)
                    KeepScroll({ state.firstVisibleItemIndex }, { state.firstVisibleItemScrollOffset })
                    SideEffect { launcher.columns = 1 }
                    LaunchedEffect(launcher.view) { if (state.firstVisibleItemIndex > 0 || state.firstVisibleItemScrollOffset > 0) state.scrollToItem(0) }
                    LaunchedEffect(launcher.selected, games) {
                        val target = launcher.selected
                        val info = state.layoutInfo
                        keepInView(
                            target, info.visibleItemsInfo.map { intArrayOf(it.index, it.offset, it.size) },
                            info.viewportEndOffset - info.afterContentPadding, context,
                            { state.animateScrollBy(it) }, { state.scrollToItem(it) },
                        )
                    }
                    LazyColumn(
                        state = state,
                        modifier = Modifier.fillMaxWidth().weight(1f),
                        contentPadding = padding,
                        verticalArrangement = Arrangement.spacedBy(m.u * 4),
                    ) {
                        itemsIndexed(games, key = { _, rom -> rom.absolutePath }) { _, rom ->
                            RomRow(rom, m, small, onRename = { renaming = rom }, onDelete = { deleting = rom }, launcherCard = card(rom), showPath = onMain)
                        }
                    }
                }
                if (!wide) com.pokedaisy.app.companion.ui.LibraryNav(
                    section, vertical = false, m, small, toolsBadge = toolsNew && !toolsOpen, cursor = railCursor,
                    modifier = Modifier.onSizeChanged { barHeight = with(density) { it.height.toDp() } },
                    onPick = ::launcherPick,
                )
            }
            }
            ButtonLegend(
                if (toolsOpen) listOf(
                    LegendEntry("A", tr("OPEN")) { launcherTools.getOrNull(launcher.toolCursor)?.open?.invoke() },
                    LegendEntry("B", tr("BACK")) { toolsOpen = false },
                    LegendEntry("Y", tr("SETTINGS")) { openSettings() },
                ) else listOfNotNull(
                    LegendEntry("A", tr("OPEN")) { launcher.current?.let(::play) },
                    LegendEntry("B", tr("OPTIONS")) { openLauncherMenu() },
                    // SWAP comes with the second screen's media page (ScreenScraper).
                    LegendEntry("X", tr("SWAP")) { swapLauncher() }.takeIf { ScreenScraperClient.enabled },
                    LegendEntry("Y", tr("SETTINGS")) { openSettings() },
                ),
                small,
                Modifier.align(Alignment.BottomEnd).padding(start = SCREEN_MARGIN, end = SCREEN_MARGIN, bottom = SCREEN_MARGIN + if (wide) 0.dp else barHeight),
            )
            launcher.menu?.let { menu -> LauncherMenuOverlay(menu, m) { launcher.menu = null } }
        }
    }

    /** The list's scroll, kept for when it moves to the other screen (or the view changes) - read as it goes away,
     * never while composing: that made the whole list recompose on every scrolled frame (the grid stuttered). */
    @Composable
    private fun KeepScroll(index: () -> Int, offset: () -> Int) {
        androidx.compose.runtime.DisposableEffect(Unit) {
            onDispose {
                launcher.scrollIndex = index()
                launcher.scrollOffset = offset()
            }
        }
    }

    /**
     * Scrolls lazy item [target] fully into view with some of its neighbours: [items] are the visible ones as
     * (index, offset, size) along the scroll, [viewEnd] where the legend's room starts, [context] the most of what's
     * around it to show too (px). Off screen, it jumps there.
     */
    private suspend fun keepInView(
        target: Int, items: List<IntArray>, viewEnd: Int, context: Int,
        scrollBy: suspend (Float) -> Unit, scrollTo: suspend (Int) -> Unit,
    ) {
        val item = items.firstOrNull { it[0] == target }
        if (item == null) {
            scrollTo(target)
            return
        }
        val top = item[1]
        val bottom = top + item[2]
        // A little of what's past it (half a row at most: a grid's tall tiles scrolled the strip away); the strip at the
        // top goes all the way up, its title with it.
        val margin = if (target == 0) 0 else minOf(item[2] / 2, context)
        when {
            top < margin -> scrollBy((top - margin).toFloat())
            bottom > viewEnd - margin -> scrollBy((bottom - viewEnd + margin).toFloat())
        }
    }

    // ---- ScreenScraper ----------------------------------------------------------

    /** The update's one-time "set up ScreenScraper?" window: wanted (set in onCreate), then shown once nothing else is up. */
    internal var ssIntro by mutableStateOf(false)
    private val ssIntroShown get() = ssIntro && setup == null && !crashAsk && updates.release == null && !expandIntro && !battleStyleIntro && !whatsNewShown && !supportShown && !seasonalShown
    /** WHAT'S NEW is up: after any update offer, never over setup. */
    private val whatsNewShown get() = whatsNew != null && setup == null && updates.release == null
    /** The support window is up: after any update offer and WHAT'S NEW, never over setup. */
    private val supportShown get() = supportAsk && setup == null && updates.release == null && !whatsNewShown

    /** BATTLE STYLE's one-time pick ([com.pokedaisy.app.companion.ui.BattleStyleIntro]): wanted (set in onCreate), shown once nothing else is up. */
    internal var battleStyleIntro by mutableStateOf(false)
    private val battleStyleIntroShown get() = battleStyleIntro && setup == null && !crashAsk && updates.release == null && !expandIntro && !whatsNewShown && !supportShown && !seasonalShown

    /** A limited-time theme to announce ([com.pokedaisy.app.companion.ui.theme.seasonalThemeToAnnounce]; internal for ui-preview). */
    internal var seasonalTheme by mutableStateOf<com.pokedaisy.app.companion.ui.theme.ThemeSpec?>(null)
    /** Its popup is up: after any update offer, WHAT'S NEW and the support window, never over setup or the crash question. */
    private val seasonalShown get() = seasonalTheme != null && setup == null && updates.release == null && !whatsNewShown && !supportShown && !crashAsk

    /** The popup's sign-in (internal for ui-preview). */
    internal val ssLogin by lazy { ScreenScraperLogin.of(prefs) }

    /** The library's media pass after a ScreenScraper sign-in (the popup shows its progress). */
    internal val mediaSync = CoverSync()

    private fun startMediaSync(sync: CoverSync = mediaSync) {
        sync.start(this, prefs, replace = false) {
            launcher.mediaChanged()
            bump()
        }
    }

    private fun openUrl(url: String) {
        runCatching { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) }
    }

    // ---- first-time setup ---------------------------------------------------

    private fun startSetup() {
        setup = SetupState().apply {
            look = prefs.appTheme
            hasAccess = StorageAccess.hasAllFilesAccess(this@LibraryActivity)
            romsFolders = prefs.romsFolders
            if (romsFolders.isNotEmpty()) found = RomFolder.found(this@LibraryActivity, prefs).map(::romLabel)
            savesDir = prefs.savesDirOverride
            savesBeside = prefs.savesBesideGame
            apiKey = prefs.steamGridDbApiKey.orEmpty()
            raKey = prefs.raWebApiKey.orEmpty()
            keySaved = prefs.steamGridDbApiKey != null || prefs.raWebApiKey != null
            savedApiKey = apiKey
            savedRaKey = raKey
            ssLogin = ScreenScraperLogin.of(prefs)
        }
        secondScreen.dismiss()
        launcherOn = false
    }

    /** PICK A LOOK: [id] worn on both screens and saved (SETTINGS > THEME's own path). */
    private fun pickLook(s: SetupState, id: Int) {
        s.look = id
        com.pokedaisy.app.companion.ui.theme.pickTheme(this, com.pokedaisy.app.companion.ui.theme.themeById(id))
        revision++
    }

    @Composable
    private fun SetupHost(s: SetupState) {
        val m = rememberGbaTextMetrics()
        val small = rememberGbaTextMetrics(textScale = 1f)
        // While an update is on offer, BACK belongs to its window (LATER), not to setup.
        BackHandler(enabled = updates.release == null) { setupBack(s) }
        // The update offer shows during setup too: a fresh install of an old APK hears about the new one at once.
        Box(Modifier.fillMaxSize()) {
        SetupScreen(
            s, m, small,
            onChooseRoms = { chooseFolder(s, SetupState.Step.ROMS) },
            onRemoveRoms = { path -> unlinkRomsFolder(path) },
            onChooseSaves = { chooseFolder(s, SetupState.Step.SAVES) },
            onUseSaves = { beside, path -> useSavesFolder(beside, path) },
            onOpenPage = { url -> runCatching { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) } },
            onSaveKey = { saveCoverKeys(s) },
            onBack = { setupBack(s) },
            onScreenScraperSignIn = { s.ssLogin.signIn(prefs, { r -> runOnUiThread { r() } }) { startMediaSync(s.covers) } },
            onScreenScraperSignOut = { s.ssLogin.signOut(prefs) },
            buttonRequest = { btn ->
                val dir = getExternalFilesDir(null) ?: filesDir
                KeyCapture.Request(
                    btn.title, chord = false,
                    onDone = { keys -> GbaControls.setBinding(dir, btn, keys.first()); readButtons(s) },
                    onClear = if (btn.canClear) ({ GbaControls.clearBinding(dir, btn); readButtons(s) }) else null,
                )
            },
            onNext = {
                val steps = s.steps
                // PICK A LOOK: the look shown picked is put on as setup moves on (the rest of setup wears it).
                if (s.step == SetupState.Step.LOOK) pickLook(s, s.look)
                // COVER ART: a key typed but not saved is saved on the way out, never left behind.
                if (s.step == SetupState.Step.COVERS && s.keysChanged) saveCoverKeys(s)
                if (s.step == steps.last()) finishSetup() else enterStep(s, steps[s.index + 1])
            },
            onPickLook = { id -> pickLook(s, id) },
            look = com.pokedaisy.app.companion.ui.look.RopeLook.of(s.look),
            dark = com.pokedaisy.app.companion.ui.theme.DarkMode.on,
            logo = ropeLogo,
        )
        UpdateDialog(updates, m, small)
        }
    }

    /** COVER ART's SAVE (and NEXT with a key not saved yet): the keys stored, then a cover pass when one is set. */
    private fun saveCoverKeys(s: SetupState) {
        prefs.steamGridDbApiKey = s.apiKey
        prefs.raWebApiKey = s.raKey
        s.savedApiKey = prefs.steamGridDbApiKey.orEmpty()
        s.savedRaKey = prefs.raWebApiKey.orEmpty()
        s.apiKey = s.savedApiKey
        s.raKey = s.savedRaKey
        s.keySaved = prefs.steamGridDbApiKey != null || prefs.raWebApiKey != null
        if (s.keySaved) s.covers.start(this@LibraryActivity, prefs, replace = false)
    }

    /** BACK: the previous step; on the first, leaves setup as if skipped - back to
     * Settings when RUN SETUP opened it. */
    private fun setupBack(s: SetupState) {
        if (s.index > 0) {
            enterStep(s, s.steps[s.index - 1])
            return
        }
        finishSetup()
        if (s.fromSettings) startActivity(Intent(this, SettingsActivity::class.java))
    }

    private fun enterStep(s: SetupState, step: SetupState.Step) {
        s.capture.cancel()
        s.step = step
        if (step == SetupState.Step.BUTTONS) readButtons(s)
        if (step == SetupState.Step.SAVES) {
            Thread({
                val found = runCatching { SavesLocation.suggestions(prefs) }.getOrDefault(emptyList())
                runOnUiThread { s.suggestions = found }
            }, "pokedaisy-saves-suggest").apply { isDaemon = true; start() }
        }
    }

    /** The GAME BUTTONS step's list: A, B, L, R, START, SELECT (+ the second START / SELECT, turbo) as bound now. */
    private fun readButtons(s: SetupState) {
        s.buttons = GbaControls.rawBindings(getExternalFilesDir(null) ?: filesDir)
    }

    private fun finishSetup() {
        setup?.capture?.cancel()
        prefs.setupDone = true
        // Setup had its own GAME MEDIA step: no ScreenScraper popup after it (none while ScreenScraper is off).
        if (ScreenScraperClient.enabled) prefs.screenScraperAsked = true
        ssIntro = false
        setup = null
        bump()
        syncLauncher()
    }

    /** Folders are opened by raw path, so All files access comes first: Android's page
     * opens, and onResume carries on with the pick once the player comes back. */
    private fun chooseFolder(s: SetupState, step: SetupState.Step) {
        if (!StorageAccess.hasAllFilesAccess(this)) {
            s.awaitingAccess = step
            StorageAccess.requestAllFilesAccess(this)
            return
        }
        if (step == SetupState.Step.ROMS) pickRomsFolder.launch(null) else pickSavesFolder.launch(null)
    }

    /** The picker's folder as a real path (persisting its grant), or null with a toast. */
    private fun pickedFolder(uri: Uri?): String? {
        if (uri == null) return null
        val path = StorageAccess.treePath(uri)
        if (path == null) {
            Toast.makeText(this, tr("Only folders on this device's own storage are supported"), Toast.LENGTH_LONG).show()
            return null
        }
        runCatching {
            contentResolver.takePersistableUriPermission(
                uri, Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_WRITE_URI_PERMISSION,
            )
        }
        return path
    }

    /**
     * SAVE FOLDER: [rom]'s save lives in [path] from now on (null: the saves folders' search again). A
     * folder without a save for it gets a copy of the current one - copied, never moved, so the
     * old file stays where it was.
     */
    private fun setGameSaveFolder(rom: File, path: String?) {
        val before = SavesLocation.saveFor(this, prefs, rom)
        prefs.setRomSaveDir(rom, path)
        val after = SavesLocation.saveFor(this, prefs, rom)
        if (before.isFile && !after.exists() && before.absolutePath != after.absolutePath) {
            runCatching { before.copyTo(after) }
                .onSuccess { Toast.makeText(this, tr("Save copied to {0}", after.parent ?: ""), Toast.LENGTH_LONG).show() }
                .onFailure { Toast.makeText(this, tr("Can't write the save to {0}", after.parent ?: ""), Toast.LENGTH_LONG).show() }
        }
        revision++
    }

    /** A picked ROMs folder joins the linked ones (setup's ROMS step, the +'s ADD A ROMS FOLDER) and is scanned. */
    private fun linkRomsFolder(path: String) {
        val folders = prefs.romsFolders
        val s = setup
        RomFolder.coveredBy(folders, path)?.let { already ->
            Toast.makeText(this, if (already == RomFolder.folderPath(path)) tr("That folder is already linked") else tr("Already linked through {0}", already), Toast.LENGTH_LONG).show()
            return
        }
        prefs.romsFolders = RomFolder.withFolder(folders, path)
        linkingFolder = true
        s?.romsFolders = prefs.romsFolders
        s?.found = null
        // The +: say what it found once the scan is done.
        if (s == null) {
            reportScan = true
            showRefreshToast(tr("Looking for games…"))
        }
        rescanRomsFolder(s)
    }

    /** Setup's REMOVE on a linked folder: its games leave the library, the files stay where they are. */
    private fun unlinkRomsFolder(path: String) {
        prefs.romsFolders = prefs.romsFolders - path
        RomFolder.forgetLater(this, path)
        setup?.let { s ->
            s.romsFolders = prefs.romsFolders
            s.found = RomFolder.found(this, prefs).map(::romLabel)
        }
        bump()
    }

    private fun useSavesFolder(beside: Boolean, path: String?) {
        prefs.savesBesideGame = beside
        if (!beside) prefs.savesDirOverride = path
        setup?.savesBeside = beside
        setup?.savesDir = prefs.savesDirOverride
        bump()
    }

    private var scanningFolder = false
    /** The Refresh button is waiting on a scan to say what it found. */
    private var reportScan = false
    private var refreshToast: Toast? = null

    /** The header's Refresh: rescans the linked folders and catches up on covers,
     * with a toast now ("Refreshing…") and one when the scan is done saying what
     * the library has. */
    private fun refreshLibrary() {
        bump()
        backfillCovers()
        if (prefs.romsFolders.isEmpty()) {
            showRefreshToast(tr("Library refreshed: {0}", gamesLabel(listRoms().size)))
            return
        }
        reportScan = true
        showRefreshToast(tr("Refreshing library…"))
        rescanRomsFolder()
    }

    /** One toast at a time: the result replaces "Refreshing…" instead of queueing behind it. */
    private fun showRefreshToast(text: String) {
        refreshToast?.cancel()
        refreshToast = Toast.makeText(this, text, Toast.LENGTH_SHORT).also { it.show() }
    }

    private fun gamesLabel(n: Int) = if (n == 1) tr("1 game") else tr("{0} games", n)

    private fun refreshResult(r: RomFolder.ScanResult): String {
        if (r.unreadable.size == prefs.romsFolders.size) return tr("Couldn't read your ROMs folder - check All files access in SETTINGS > FOLDERS")
        val parts = mutableListOf(gamesLabel(listRoms().size))
        if (r.added.isNotEmpty()) parts += tr("{0} new", r.added.size)
        val skipped = r.files - r.supported
        if (skipped > 0) parts += tr("{0} not supported", skipped)
        if (r.unreadable.isNotEmpty()) parts += tr("{0} folder(s) couldn't be read", r.unreadable.size)
        return tr("Library refreshed: {0}", parts.joinToString(", "))
    }

    /** Looks for new or changed ROMs in the linked folders, off the UI thread; [s]
     * shows the progress (setup's ROMS step). New games get their covers. */
    private fun rescanRomsFolder(s: SetupState? = null) {
        // Setup's own scan always runs (RomFolder.scan queues it behind a running one).
        // A Refresh during another scan (the one onResume starts) gets that one's result.
        if (scanningFolder && s == null) return
        if (prefs.romsFolders.isEmpty()) {
            // Nothing linked: just the imported ROMs' NOT SUPPORTED verdicts.
            Thread({
                RomFolder.checkImported(this)
                runOnUiThread { bump() }
            }, "pokedaisy-rom-check").apply { isDaemon = true; start() }
            return
        }
        scanningFolder = true
        s?.scanning = true
        s?.checked = 0
        s?.toCheck = 0
        Thread({
            val result = RomFolder.scan(this, prefs) { checked, total ->
                if (s != null) runOnUiThread { s.checked = checked; s.toCheck = total }
            }
            RomFolder.checkImported(this)
            val roms = listRoms()
            GameTitles.identify(this, roms)
            GameBuilds.scan(this, roms)
            // Box art the player keeps beside the games (synced in, or picked on the desktop): no network, so every scan.
            val arted = runCatching { CoverArtSync.folderPass(roms.filter { it.isFile }, ::coverFile, prefs, ::romLabel) }.getOrDefault(false)
            // UPDATE ES-DE: new games and covers reach ES-DE without a press of EXPORT TO ES-DE.
            autoExportToEsDe(roms)
            // The linked folders' ROMs are dated now (as the library being set up, not NEW).
            if (result.readable) linkingFolder = false
            val found = RomFolder.found(this, prefs).map(::romLabel)
            runOnUiThread {
                scanningFolder = false
                s?.scanning = false
                s?.found = found
                if (result.added.isNotEmpty()) backfillCovers()
                if (arted) launcher.mediaChanged()
                if (reportScan) {
                    reportScan = false
                    showRefreshToast(refreshResult(result))
                }
                bump()
            }
        }, "pokedaisy-rom-scan").apply { isDaemon = true; start() }
    }

    private fun romLabel(rom: File) = GameTitles.label(this, prefs, rom)

    /** NEW VERSION's toast: the games with a newer version out, once for each new set (the desktop's notice). */
    private fun tellNewVersions(roms: List<File>) {
        val newer = (roms + fanDirs.map(::File)).distinct().mapNotNull { rom ->
            val label = romLabel(rom)
            GameBuilds.newerVersion(this, rom, label)?.let { "${com.pokedaisy.app.companion.ui.look.shortGameName(label)} $it" }
        }.sorted()
        val key = newer.joinToString("|")
        val seen = getSharedPreferences("game-builds", android.content.Context.MODE_PRIVATE)
        if (newer.isEmpty() || seen.getString("told", null) == key) return
        seen.edit().putString("told", key).apply()
        val shown = newer.take(3).joinToString(", ") + if (newer.size > 3) tr(" and {0} more", newer.size - 3) else ""
        Toast.makeText(this, tr("New version out: {0}", shown), Toast.LENGTH_LONG).show()
    }

    /** Names the library's games ([GameTitles]: hashes new ROMs) off the UI thread,
     * redrawing once any name changed. The folder scan does the same for what it finds. */
    private fun identifyGames() {
        Thread({
            // ANDROID GAMES: a link and a cover for each game installed since, and none for one removed; read from
            // Android only (no network), on this thread, so Home never waits for it.
            val apps = prefs.androidGames && runCatching { AndroidGames.syncAndroid(this, ::coverFile) }.getOrDefault(false)
            if (apps) runOnUiThread { bump() }
            val roms = listRoms() + RomFolder.hiddenRoms(this, prefs)
            val named = GameTitles.identify(this, roms)
            // Which build each ROM is (its version on the card, NEW VERSION): hashed once, kept by size and time.
            val built = GameBuilds.scan(this, roms)
            if (named || built) runOnUiThread { bump() }
            runOnUiThread { tellNewVersions(roms) }
        }, "pokedaisy-game-titles").apply { isDaemon = true; start() }
    }

    companion object {
        /** False in ui-preview, whose library shots start past the splash. */
        @JvmStatic var splashEnabled = true

        /** The options popup's subtle 1u frame. */
        private val MenuBorder get() = if (OptionColors.dark) Color(0xFF4A5262) else Color(0xFFA8A8B0)
        const val EXTRA_ROM = "rom"
        /** Who opened the game, for crash reports ([CrashReports.gameStarted]): the library, or the app that sent it. */
        const val EXTRA_LAUNCHED_FROM = "launchedFrom"
        /** The grid view's narrowest tile (GridCells.Adaptive's minimum). */
        private val GRID_TILE_MIN = 150.dp
        /** Keys the launcher's menu swallows (the launcher's own), so they don't act behind it. */
        /** HOME's controls with a controller ([ropeHomeKey]), along its foot as on the desktop. */
        private const val ROPE_HOME_HINT = "A Play · X Options · Y Settings · Start Search · LT / RT / Select View · L / R Category · B Back"
        private val ROPE_HOME_KEYS = setOf(
            KeyEvent.KEYCODE_BUTTON_X, KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_START, KeyEvent.KEYCODE_BUTTON_SELECT,
            KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_BUTTON_R2,
        )
        private val LAUNCHER_KEYS = setOf(
            KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1,
            KeyEvent.KEYCODE_BUTTON_X, KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_START, KeyEvent.KEYCODE_BUTTON_SELECT,
        )
        private const val MAX_COVER_WIDTH = 480
        /** Decoded covers kept ([coverBitmaps]): ~36 at the largest (480 px square). */
        private const val COVER_CACHE_BYTES = 32 * 1024 * 1024
    }
}

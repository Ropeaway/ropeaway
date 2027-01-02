package com.pokedaisy.app

import com.pokedaisy.app.companion.ui.theme.DarkMode
import com.pokedaisy.app.companion.i18n.L10n
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.coop.CoopInvite
import com.pokedaisy.app.companion.coop.CoopRelay
import com.pokedaisy.app.companion.coop.CoopSession
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.graphics.BitmapFactory
import android.net.Uri
import android.os.Bundle
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import com.pokedaisy.app.overlay.OverlayChoice
import com.pokedaisy.app.overlay.OverlayStore
import com.pokedaisy.app.overlay.overlayChoices
import com.pokedaisy.app.overlay.overlayLabel
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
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
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.HelpOutline
import androidx.compose.material.icons.filled.Delete
import androidx.compose.material3.Icon
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.SideEffect
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.input.key.key
import androidx.compose.ui.input.key.onPreviewKeyEvent
import androidx.compose.ui.input.key.type
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.produceState
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.achievements.RetroAchievements
import com.pokedaisy.app.cheats.Cheat
import com.pokedaisy.app.cheats.CheatCheck
import com.pokedaisy.app.cheats.CheatCodes
import com.pokedaisy.app.cheats.CheatStore
import com.pokedaisy.app.cheats.CheatType
import com.pokedaisy.app.companion.ui.AppBackdrop
import com.pokedaisy.app.companion.ui.AspectPicker
import com.pokedaisy.app.companion.ui.aspectLabel
import com.pokedaisy.app.companion.ui.portraitPlaceLabel
import com.pokedaisy.app.companion.ui.DiscordMark
import com.pokedaisy.app.companion.Discord
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GitHubMark
import com.pokedaisy.app.companion.ui.GoldTrophy
import com.pokedaisy.app.companion.ui.GroupedRows
import com.pokedaisy.app.companion.ui.filterRows
import com.pokedaisy.app.companion.ui.STATUS_BAR_PLACES
import com.pokedaisy.app.companion.ui.statusBarLabel
import com.pokedaisy.app.companion.ui.SettingRow
import com.pokedaisy.app.companion.ui.groupTitle
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionConfirm
import com.pokedaisy.app.companion.ui.KeyBindRow
import com.pokedaisy.app.companion.ui.OptionLine
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.RailedWindow
import com.pokedaisy.app.companion.ui.OptionRows
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.FfMode
import com.pokedaisy.app.companion.hasGrid
import com.pokedaisy.app.companion.next
import com.pokedaisy.app.companion.FfMusicMode
import com.pokedaisy.app.companion.ui.OptionTextField
import com.pokedaisy.app.companion.ui.PixelIcons
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.companion.ui.drawLayeredBox
import com.pokedaisy.app.companion.ui.inPx
import com.pokedaisy.app.companion.ui.rememberGbaTextMetrics
import com.pokedaisy.app.companion.ui.theme.AppColors
import com.pokedaisy.app.companion.ui.theme.AppTheme
import java.io.File
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import com.pokedaisy.app.companion.ui.PixelRoundedShape
import com.pokedaisy.app.companion.ui.drawPixelRoundRect

/**
 * Settings, in the companion SETTINGS tab's OPTION-screen look: a hub of
 * `LABEL  VALUE` rows (FF speed / touch controls / theme open a pick-one list,
 * on/off rows flip in place) plus one page each for Hotkeys, Game buttons,
 * Folders and Cover art. BACK pops back to the hub; BACK on the hub leaves.
 */
class SettingsActivity : ComponentActivity() {

    /** The pages drawn in a Ropeaway look ([LookSettingsPage]); the rest keep the pixel OPTION windows for now. */
    private val LOOK_SCREENS get() = setOf(
        Screen.HOME, Screen.SPEED, Screen.DISPLAY, Screen.FOLDERS, Screen.HOTKEYS, Screen.SHADERS, Screen.FIELD_HUD,
        Screen.QUICK_MENU, Screen.OVERLAYS, Screen.ROMS_FOLDERS, Screen.SAVES_FOLDER, Screen.BACKUPS, Screen.HIDDEN, Screen.SYSTEMS,
        Screen.COVER_ART, Screen.SCREENSCRAPER, Screen.ACHIEVEMENTS, Screen.CHEATS, Screen.CHEAT_ADD, Screen.LICENSES, Screen.TOUCH,
        Screen.CONTROLS, Screen.SAVE_SEARCH, Screen.STATES_FOLDER, Screen.DOCTOR, Screen.BUG, Screen.BUG_TEXT, Screen.CONSOLE,
        Screen.MY_LOOK, Screen.MY_THEME, Screen.CUSTOMIZE,
    )

    /** ui-preview only: opens a page by its [Screen] name before the first frame. */
    internal fun previewScreen(name: String) { screen = Screen.valueOf(name) }
    /** ui-preview: BY CONSOLE's page for one console (ALL, GBA, GB, NDS, N3DS). */
    internal fun previewConsole(name: String) { openConsole(Console.valueOf(name)) }

    /** ui-preview only: REMOVE ALL OVERLAYS' question up. */
    internal fun previewRemoveAllOverlays() { removingAllOverlays = true }
    /** ui-preview: GAME VOLUME's pop-up open. */
    internal fun previewGameVolume() {
        selector = Selector(tk("GAME VOLUME"), emptyList(), "", slider = {
            com.pokedaisy.app.companion.ui.gameVolumeLabel(prefs.gameVolume) to
                com.pokedaisy.app.companion.ui.gameVolumeSlider(prefs.gameVolume, ::setGameVolume)
        }) {}
    }

    private enum class Screen { HOME, SPEED, DISPLAY, HOTKEYS, CONTROLS, SHADERS, FIELD_HUD, QUICK_MENU, TOUCH, OVERLAYS, FOLDERS, ROMS_FOLDERS, SAVES_FOLDER, SAVE_SEARCH, STATES_FOLDER, BACKUPS, COVER_ART, SCREENSCRAPER, HIDDEN, SYSTEMS, ACHIEVEMENTS, CHEATS, CHEAT_ADD, LICENSES, HELP, COOP_PAIR, COOP_JOIN, COOP_PARTNERS, COOP_RELAY, DOCTOR, BUG, BUG_TEXT, POWER, CONSOLE, MY_LOOK, MY_THEME, CUSTOMIZE }

    private lateinit var prefs: Prefs
    private var screen by mutableStateOf(Screen.HOME)

    /** SETUP DOCTOR: what the last check found (null while it looks), a bump to check again, COPY REPORT asked for,
     *  and what the last pick did (a line on the page). */
    private var doctorFacts by mutableStateOf<SetupDoctor.Facts?>(null)
    private var doctorTick by mutableIntStateOf(0)
    private var doctorCopy by mutableIntStateOf(0)
    private var doctorSaid by mutableStateOf<String?>(null)
    /** REPORT A BUG (BugReport): the report as it stands (null while it's made), what the last pick did, a bump to
     *  make it again, and a copy asked for (1 copy, 2 copy and open the bug page). */
    private var bugText by mutableStateOf<String?>(null)
    private var bugGame by mutableStateOf("")
    private var bugSettings by mutableIntStateOf(0)
    private var bugSummary by mutableStateOf("")
    private var bugSaid by mutableStateOf<String?>(null)
    private var bugTick by mutableIntStateOf(0)
    private var bugSend by mutableIntStateOf(0)
    private var bugOpen = false
    private var bugPreview = false
    /** ui-preview: REPORT A BUG open with this report (nothing gathered); [text] true opens SEE THE REPORT. */
    internal fun previewBug(report: String, game: String, settings: Int, summary: String, text: Boolean = false) {
        bugPreview = true; bugText = report; bugGame = game; bugSettings = settings; bugSummary = summary
        screen = if (text) Screen.BUG_TEXT else Screen.BUG
    }
    /** ui-preview: SETUP DOCTOR open with these facts (no check runs). */
    internal fun previewDoctor(facts: SetupDoctor.Facts, group: Int = 0) {
        doctorFacts = facts; doctorPreview = true; doctorPreviewGroup = group; screen = Screen.DOCTOR
    }
    private var doctorPreview = false
    private var doctorPreviewGroup = 0
    private var deletingFile by mutableStateOf<File?>(null)
    private var folderTick by mutableIntStateOf(0)

    /** HOTKEYS / GAME BUTTONS: a row waiting for the keys to bind (KeyCapture takes every key meanwhile). */
    private val capture = com.pokedaisy.app.companion.KeyCapture()
    /** A captured chord that other hotkeys already have exactly ([taken]): MOVE takes it off them. */
    private class HotkeyClash(val action: Hotkeys.Action, val keys: List<Int>, val taken: List<Hotkeys.Action>)
    private var hotkeyClash by mutableStateOf<HotkeyClash?>(null)
    private var revision by mutableIntStateOf(0)
    private var aspectPicker by mutableStateOf(false)
    /** SCREEN > DS LAYOUT's pick-list with its miniatures (DsLayoutPicker) is open. */
    private var dsLayoutPicker by mutableStateOf(false)
    /** SCREEN > 3DS LAYOUT's pick-list (N3dsLayoutPicker) is open. */
    private var n3dsLayoutPicker by mutableStateOf(false)
    /** The open DS / 3DS LAYOUT pick-list is DOCKED's own (DS LAYOUT ON TV, 3DS LAYOUT ON TV). */
    private var layoutPickTv by mutableStateOf(false)
    /** SCREEN > COMPANION VIEW's pick-list with its miniatures (CompanionViewPicker) is open. */
    private var companionViewPicker by mutableStateOf(false)
    /** SCREEN > COMPANION OPENS AS' pick-list with its miniatures (OpensAsPicker) is open. */
    private var opensPicker by mutableStateOf(false)
    /** SCREEN > LAYOUT FOR here: GLOBAL (null) or a console profile, the level COMPANION VIEW's row changes. */
    private var layoutFor by mutableStateOf<com.pokedaisy.app.companion.LayoutScopes.Profile?>(null)

    /** SETTINGS > BY CONSOLE: a page each, ALL GAMES' companion layout (Global) and each console's own over it, with
     *  the screen rows only that console has (the desktop's BY CONSOLE pages). */
    private enum class Console(val title: String) {
        ALL(tk("ALL GAMES")), GBA(tk("GAME BOY ADVANCE")), GB(tk("GAME BOY AND COLOR")), NDS(tk("DS")), N3DS(tk("3DS"))
    }
    private var consoleOpen by mutableStateOf(Console.ALL)

    /** TOUCH CONTROLS' EDIT LAYOUT, over a stand-in of the game's screen; BACK goes to it ([touchBack]) while open. */
    private var touchEditing by mutableStateOf(false)
    private val touchBack = com.pokedaisy.app.companion.ui.CompanionBack()
    /** HOME's scroll, kept while a sub-page is open so BACK returns to the same rows. */
    private val homeScroll = androidx.compose.foundation.ScrollState(0)
    /** HOME has put the focus on its first setting (once: coming back from a sub-page keeps where it was). */
    private var homeFocused = false
    /** HOME's first setting, and whether anything on HOME has the focus: a D-pad press with nothing focused goes there
     * (opened by touch, the screen is in touch mode and focus can't be asked for until a key leaves it). */
    private var homeFirstRow: androidx.compose.ui.focus.FocusRequester? = null
    private var homeHasFocus = false

    /** The pop-ups open over Settings (pick-lists, confirms): B / BACK closes the newest, the focus goes back to its row. */
    private val overlays = com.pokedaisy.app.companion.ui.OverlayStack()
    /** B / BACK closed a pop-up: its key up is the pop-up's too (or Android's BACK would follow and leave Settings). */
    private var backTaken = false

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        if (capture.onKey(event)) return true
        if (event.keyCode == KeyEvent.KEYCODE_BUTTON_B || event.keyCode == KeyEvent.KEYCODE_BACK) {
            if (event.action == KeyEvent.ACTION_DOWN) {
                if (event.repeatCount == 0) backTaken = overlays.dismissTop()
                if (backTaken) return true
            } else if (event.action == KeyEvent.ACTION_UP && backTaken) {
                backTaken = false
                return true
            }
        }
        val dpad = event.keyCode == KeyEvent.KEYCODE_DPAD_UP || event.keyCode == KeyEvent.KEYCODE_DPAD_DOWN ||
            event.keyCode == KeyEvent.KEYCODE_DPAD_LEFT || event.keyCode == KeyEvent.KEYCODE_DPAD_RIGHT
        if (dpad && event.action == KeyEvent.ACTION_DOWN && screen == Screen.HOME && !homeHasFocus && !overlays.isOpen) {
            val first = homeFirstRow
            if (first != null && runCatching { first.requestFocus() }.isSuccess) return true
        }
        return super.dispatchKeyEvent(event)
    }
    /** This screen's width / height - the top screen's, for the ASPECT preview. */
    private var screenAspect by mutableFloatStateOf(16f / 9f)

    /** The window's size (px), for TOUCH CONTROLS' stand-in of the game's screen. */
    private var rootSize by mutableStateOf(androidx.compose.ui.unit.IntSize(1920, 1080))

    private val filesRoot get() = getExternalFilesDir(null) ?: filesDir

    /** The game's screen's width / height: this one, or the second screen with SWAP SCREENS on. */
    private fun gameScreenAspect(): Float =
        if (Screens.swapped(this, prefs)) Screens.secondAspect(this) ?: screenAspect else screenAspect

    /** SWAP SCREENS only means something with two. */
    private val hasSecondScreen by lazy { Screens.hasSecond(this) }

    /** The companion goes on the second screen: there is one, and SINGLE SCREEN is off. */
    private val usesSecondScreen get() = Screens.usesSecond(hasSecondScreen, prefs.singleScreen)
    /** DS RESOLUTION's GPU renderer can run here (OpenGL ES 3.2). */
    private val dsGpu by lazy { GlCaps.gles32(this) }

    /** The kinds of game in the library (ScreenRows): SCREEN's DS and 3DS rows show only with such a game there. Read
     * once per visit, from the last scan's list. */
    private val libraryKinds by lazy {
        com.pokedaisy.app.companion.ScreenRows.libraryKinds(RomFolder.libraryRoms(this, prefs).map { it.name to it.isDirectory })
    }
    private fun screenRow(row: com.pokedaisy.app.companion.ScreenRows.Row) = com.pokedaisy.app.companion.ScreenRows.shown(row, libraryKinds)

    /** LAYOUT FOR's profiles here: the consoles whose games read COMPANION VIEW on Android (GBA, GB/GBC, NDS), those the
     * library holds (all three when it can't tell, like the rows above). */
    private val layoutProfiles by lazy {
        listOf(
            com.pokedaisy.app.companion.ScreenRows.Kind.GBA, com.pokedaisy.app.companion.ScreenRows.Kind.GB,
            com.pokedaisy.app.companion.ScreenRows.Kind.NDS,
        ).filter { libraryKinds.isEmpty() || it in libraryKinds }.map { com.pokedaisy.app.companion.LayoutScopes.profileOf(it) }
    }
    private val layoutWhere get() = com.pokedaisy.app.companion.LayoutScopes.Where(layoutFor, null)
    private val layoutLevel get() = if (layoutFor == null) com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL else com.pokedaisy.app.companion.LayoutScopes.Level.PROFILE

    /** The kind of device the AUTO layout sees from here (the game plays on this screen): the screen's shape and size,
     * the second screen, and a TV, which is DOCKED's for a game started now ([dockedForGame];
     * [com.pokedaisy.app.companion.AutoDevices.detect]). */
    private fun autoDevice(tv: Boolean = dockedForGame()): com.pokedaisy.app.companion.AutoDevice {
        val dm = resources.displayMetrics
        return com.pokedaisy.app.companion.AutoDevices.detect(
            com.pokedaisy.app.companion.AutoDeviceSignals(
                dm.widthPixels, dm.heightPixels, resources.configuration.smallestScreenWidthDp, usesSecondScreen,
                gameOnExternal = tv, controller = tv,
            ),
        )
    }

    /** What the AUTO layout picks at LAYOUT FOR's level here: for its console (Global: a GBA game), a game it reads. */
    private fun autoPicks(): com.pokedaisy.app.companion.AutoPicks {
        val game = when (layoutFor) {
            com.pokedaisy.app.companion.LayoutScopes.Profile.GB -> com.pokedaisy.app.companion.AutoGame.GB
            com.pokedaisy.app.companion.LayoutScopes.Profile.NDS -> com.pokedaisy.app.companion.AutoGame.NDS
            else -> com.pokedaisy.app.companion.AutoGame.GBA
        }
        return com.pokedaisy.app.companion.AutoLayout.resolve(game, autoDevice())
    }

    /** What the AUTO layout picks for a [game] (one it reads) on this screen held as it is, or (with [tv]) on a TV: the
     * ON TV rows take AUTO's TV column. */
    private fun autoPicksFor(game: com.pokedaisy.app.companion.AutoGame, tv: Boolean = false) =
        com.pokedaisy.app.companion.AutoLayout.resolve(game, if (tv) com.pokedaisy.app.companion.AutoDevice.TV else autoDevice(tv = false))

    /** DS LAYOUT (or ON TV) in use: the pick, or AUTO's. */
    private fun dsNow(tv: Boolean) = prefs.dsLayoutFor(tv, autoPicksFor(com.pokedaisy.app.companion.AutoGame.NDS, tv).ds)

    /** 3DS LAYOUT (or ON TV) in use: the pick, or AUTO's. */
    private fun n3dsNow(tv: Boolean) = prefs.n3dsLayoutFor(tv, autoPicksFor(com.pokedaisy.app.companion.AutoGame.N3DS, tv).n3ds)

    /** ASPECT in use: the pick, or AUTO's for a GBA game EXPAND knows on this screen. */
    private fun aspectNow() = prefs.gameAspectFor(autoPicksFor(com.pokedaisy.app.companion.AutoGame.GBA).expand)

    /** A DS or 3DS LAYOUT row's value: [label], or (the saved [id] follows AUTO) "AUTO: <label>". */
    private fun autoLayoutName(id: Int, label: String) =
        com.pokedaisy.app.companion.ui.autoName(label.takeIf { id != com.pokedaisy.app.companion.LayoutScopes.AUTO }, label)

    private val updates by lazy { AppUpdateFlow(this) }

    /** HELP: the manual (DocsScreen.kt), its place kept while Settings is open. */
    private val docsUi = com.pokedaisy.app.companion.ui.DocsUiState()
    private val docsSource by lazy { com.pokedaisy.app.companion.ui.DocsSources.of(this) }
    /** Opened straight on HELP (the library's ? button): BACK from its contents leaves. */
    private var helpOnly = false

    /** Opened straight on ROMS FOLDERS (the library's + > MANAGE ROMS FOLDERS): BACK from it leaves. */
    private var romsFoldersOnly = false

    /** Opened from a game's library menu (CHEATS): BACK from its cheats leaves, not to the hub. */
    private var cheatsOnly = false
    /** HOME's search box; kept while a sub-page it led to is open. */
    private var searchQuery by mutableStateOf("")

    /** Opened as the library's SETTINGS tab ([EXTRA_TAB]): the library's rail / bar beside the pages and its POKéDAISY
     * header over HOME, the library's GAMES / TOOLS handed back to it ([EXTRA_SECTION]). */
    private var tab = false
    /** The library's TOOLS carry a NEW tool (its rail's dot). */
    private var toolsNew = false
    /** The library's own text step (CompactTextOnSmallWindows'), for the rail and header: the pages here are a step smaller. */
    private var navTextStep by mutableIntStateOf(0)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        RomFolder.useBestEffortStore(this)
        prefs = Prefs(this)
        com.pokedaisy.app.companion.i18n.L10n.apply(prefs.appLanguage, null)
        RetroAchievements.init(this)
        tab = intent?.getBooleanExtra(EXTRA_TAB, false) == true
        toolsNew = intent?.getBooleanExtra(EXTRA_TOOLS_NEW, false) == true
        intent?.getStringExtra(EXTRA_CHEATS_ROM)?.let { path ->
            cheatsOnly = true
            cheatRom = File(path)
            screen = Screen.CHEATS
        }
        when (intent?.getStringExtra(EXTRA_SCREEN)) {
            SCREEN_HELP -> { helpOnly = true; screen = Screen.HELP }
            SCREEN_ROMS_FOLDERS -> { romsFoldersOnly = true; screen = Screen.ROMS_FOLDERS }
        }
        // An invite link (CoopLinkActivity is exported: its extra is parsed again here, and ignored with CO-OP off).
        if (FeatureFlags.coop(this)) {
            intent?.getStringExtra(CoopLinkActivity.EXTRA_COOP_TICKET)?.let(CoopInvite::parse)?.let(::openCoopPair)
        }
        setContent {
            // Settings' text a step smaller everywhere (the user's call: the Thor's top screen read it large), not only on
            // small windows (CompactTextOnSmallWindows): a font pixel down, so it stays crisp.
            AppTheme { com.pokedaisy.app.companion.ui.CompactTextOnSmallWindows {
                val libraryStep = com.pokedaisy.app.companion.ui.LocalTextStep.current
                SideEffect { navTextStep = libraryStep }
                androidx.compose.runtime.CompositionLocalProvider(
                    com.pokedaisy.app.companion.ui.LocalTextStep provides -1,
                    com.pokedaisy.app.companion.ui.LocalOverlayStack provides overlays,
                    // In one of Ropeaway's looks every pop-up wears it (no pixel windows over the look's pages).
                    com.pokedaisy.app.companion.ui.look.LocalPopupLook provides ropeLook(),
                ) { Root() }
            } }
        }
    }

    override fun onResume() {
        super.onResume()
        com.pokedaisy.app.companion.ui.OptionColors.inGame = false
        updates.onResume()
    }

    override fun onPause() {
        super.onPause()
        capture.cancel()
    }

    override fun onDestroy() {
        coop.leave()
        super.onDestroy()
    }

    // Analog L2 / R2 (Retroid's triggers send no keys): captured as BUTTON_L2 / R2, the keys the game
    // screen turns them into.
    override fun dispatchGenericMotionEvent(event: MotionEvent): Boolean {
        if (event.isFromSource(InputDevice.SOURCE_JOYSTICK) && capture.onTriggers(
                maxOf(event.getAxisValue(MotionEvent.AXIS_LTRIGGER), event.getAxisValue(MotionEvent.AXIS_BRAKE)),
                maxOf(event.getAxisValue(MotionEvent.AXIS_RTRIGGER), event.getAxisValue(MotionEvent.AXIS_GAS), event.getAxisValue(MotionEvent.AXIS_THROTTLE)),
            )
        ) return true
        return super.dispatchGenericMotionEvent(event)
    }

    // ---- shell --------------------------------------------------------------

    @Composable
    private fun Root() {
        BackHandler(enabled = screen != Screen.HOME) { capture.cancel(); goBack() }
        // The library's tab: BACK goes back to its games, with no slide (the rail stays where it is).
        BackHandler(enabled = tab && screen == Screen.HOME) { finishTab(com.pokedaisy.app.companion.ui.LibrarySection.GAMES) }
        BackHandler(enabled = aspectPicker) { aspectPicker = false }
        BackHandler(enabled = dsLayoutPicker) { dsLayoutPicker = false }
        BackHandler(enabled = n3dsLayoutPicker) { n3dsLayoutPicker = false }
        BackHandler(enabled = companionViewPicker) { companionViewPicker = false }
        BackHandler(enabled = opensPicker) { opensPicker = false }
        BackHandler(enabled = touchEditing) { touchBack.back() }
        BackHandler(enabled = hotkeyClash != null) { hotkeyClash = null }
        val m = rememberGbaTextMetrics()
        val small = rememberGbaTextMetrics(textScale = 1f)

        androidx.compose.foundation.layout.BoxWithConstraints(modifier = Modifier.fillMaxSize().onSizeChanged {
            if (it.width > 0 && it.height > 0) screenAspect = it.width.toFloat() / it.height
            rootSize = it
        }) {
            // Ropeaway's looks: SETTINGS and its plain row pages drawn as the desktop draws them (two panes).
            val look = ropeLook()
            val lookPage = look != null && screen in LOOK_SCREENS
            // SETUP DOCTOR: the checks, off the UI thread, each time the page opens or CHECK AGAIN is picked.
            LaunchedEffect(screen == Screen.DOCTOR, doctorTick) {
                if (screen != Screen.DOCTOR || doctorPreview) return@LaunchedEffect
                doctorFacts = withContext(Dispatchers.IO) {
                    SetupDoctorFacts.gather(this@SettingsActivity, prefs, sha = false, updates.release?.version, updates.checking)
                }
            }
            // REPORT A BUG: SETUP DOCTOR's checks, the last game's SHA-1 and the settings, off the UI thread, each time
            // the page opens; COPY (and OPEN A BUG PAGE) makes it again first, so the steps are up to the minute.
            LaunchedEffect(screen) { BugReport.note("Settings: " + screen.name.lowercase().replace('_', ' ')) }
            LaunchedEffect(screen == Screen.BUG, bugTick) {
                if (screen != Screen.BUG || bugPreview) return@LaunchedEffect
                bugText = withContext(Dispatchers.IO) { makeBugReport() }
            }
            LaunchedEffect(bugSend) {
                if (bugSend == 0) return@LaunchedEffect
                val text = withContext(Dispatchers.IO) { makeBugReport() }
                bugText = text
                val copied = SetupDoctorFacts.copy(this@SettingsActivity, text)
                bugSaid = if (copied) tr("Copied.") else tr("The clipboard couldn't take it.")
                if (bugOpen) {
                    bugOpen = false
                    val title = "[" + bugGame.substringBefore(" (").ifEmpty { "Ropeaway" } + "] "
                    openUrl(BugReport.issueUrl(title, BuildConfig.VERSION_NAME))
                    if (copied) bugSaid = tr("Copied. The bug page is open: paste it there.")
                }
            }
            // COPY REPORT: the SHA-1s of the games it lists take a moment, then the clipboard.
            LaunchedEffect(doctorCopy) {
                if (doctorCopy == 0) return@LaunchedEffect
                val facts = withContext(Dispatchers.IO) {
                    SetupDoctorFacts.gather(this@SettingsActivity, prefs, sha = true, updates.release?.version, updates.checking)
                }
                doctorFacts = facts
                val text = SetupDoctor.report(SetupDoctor.checks(facts), "Ropeaway ${facts.version} on ${facts.android}", facts.playOnly)
                doctorSaid = if (SetupDoctorFacts.copy(this@SettingsActivity, text)) tr("Copied: paste it in the help channel.")
                    else tr("The clipboard couldn't take it.")
            }
            if (lookPage) LookSettingsPage(look!!) else {
            AppBackdrop(logos = tab)
            // The window's own shape from the first frame (rootSize starts as a guess: an upright phone showed the rail
            // for a frame before its bar).
            val wide = maxWidth >= maxHeight
            Row(Modifier.fillMaxSize()) {
            if (tab && wide) LibraryLook { nm, ns ->
                com.pokedaisy.app.companion.ui.LibraryNav(
                    com.pokedaisy.app.companion.ui.LibrarySection.SETTINGS, vertical = true, nm, ns, toolsBadge = toolsNew,
                    top = 16.dp, onPick = ::pickSection,
                )
            }
            Column(Modifier.weight(1f).fillMaxHeight()) {
            Column(modifier = Modifier.weight(1f).fillMaxWidth().padding(16.dp)) {
                if (tab && screen == Screen.HOME) LibraryLook { nm, _ ->
                    // The library's header in place of HOME's SETTINGS title, as on GAMES and TOOLS.
                    OptionTitleWindow(
                        // One button beside it: the name always fits (the games' header drops it on a phone held upright).
                        "ROPEAWAY",
                        nm,
                        leading = { com.pokedaisy.app.companion.ui.PixelArt(com.pokedaisy.app.companion.ui.LOGO_ROWS, com.pokedaisy.app.companion.ui.LOGO_PALETTE, Modifier.size(nm.lineHeight)) },
                    ) {
                        Spacer(Modifier.width(nm.u * 4))
                        com.pokedaisy.app.companion.ui.OptionButton(
                            null, nm, onClick = { screen = Screen.HELP },
                            icon = Icons.AutoMirrored.Filled.HelpOutline, contentDescription = tr("Help"),
                        )
                    }
                    Spacer(Modifier.height(nm.u * 8))
                } else {
                OptionTitleWindow(
                    title = when (screen) {
                        Screen.HOME -> tk("SETTINGS")
                        Screen.SPEED -> tk("SPEED OPTIONS")
                        Screen.DISPLAY -> tk("DISPLAY OPTIONS")
                        Screen.HOTKEYS -> tk("HOTKEYS")
                        Screen.CONTROLS -> tk("GAME BUTTONS")
                        Screen.SHADERS -> tk("SHADERS")
                        Screen.FIELD_HUD -> tk("HUD")
                        Screen.QUICK_MENU -> tk("QUICK MENU")
                        Screen.TOUCH -> tk("TOUCH CONTROLS")
                        Screen.OVERLAYS -> tk("OVERLAY")
                        Screen.FOLDERS -> tk("FOLDERS")
                        Screen.ROMS_FOLDERS -> tk("ROMS FOLDERS")
                        Screen.SAVES_FOLDER -> tk("GAME SAVES")
                        Screen.SAVE_SEARCH -> tk("ALSO LOOK IN")
                        Screen.STATES_FOLDER -> tk("SAVE STATES")
                        Screen.BACKUPS -> tk("SAVE BACKUPS")
                        Screen.COVER_ART -> tk("COVER ART")
                        Screen.SCREENSCRAPER -> "ScreenScraper"
                        Screen.HIDDEN -> tk("HIDDEN GAMES")
                        Screen.SYSTEMS -> tk("SYSTEMS ON HOME")
                        Screen.ACHIEVEMENTS -> "RetroAchievements"
                        Screen.CHEATS -> tk("CHEATS")
                        Screen.CHEAT_ADD -> tk("ADD CODE")
                        Screen.LICENSES -> tk("LICENSES")
                        Screen.DOCTOR -> tk("SETUP DOCTOR")
                        Screen.BUG -> tk("REPORT A BUG")
                        Screen.BUG_TEXT -> tk("THE REPORT")
                        Screen.HELP -> tk("HELP")
                        Screen.COOP_PAIR, Screen.COOP_JOIN -> tk("PAIR")
                        Screen.COOP_PARTNERS -> tk("PARTNERS")
                        Screen.COOP_RELAY -> tk("RELAY")
                        Screen.POWER -> tk("EDIT PROFILES")
                        Screen.CONSOLE -> consoleOpen.title
                        Screen.MY_LOOK -> tk("MY LOOK")
                        Screen.MY_THEME -> editedTheme?.name ?: tk("MY THEMES")
                        Screen.CUSTOMIZE -> customizeTitle()
                    },
                    m = m,
                    onBack = {
                        capture.cancel()
                        goBack()
                    },
                )
                Spacer(Modifier.height(m.u * 4))
                }
                when (screen) {
                    Screen.HOME -> HomeScreen(m)
                    Screen.SPEED -> SubRowsScreen(m) { speedRows() }
                    Screen.DISPLAY -> SubRowsScreen(m) { displayRows() }
                    Screen.HOTKEYS -> HotkeysScreen(m, small)
                    Screen.CONTROLS -> ControlsScreen(m, small)
                    Screen.SHADERS -> ShadersScreen(m)
                    Screen.FIELD_HUD -> FieldHudScreen(m)
                    Screen.QUICK_MENU -> QuickMenuScreen(m)
                    Screen.TOUCH -> TouchScreen(m)
                    Screen.OVERLAYS -> OverlaysScreen(m, small)
                    Screen.FOLDERS -> SubRowsScreen(m) { folderRows() }
                    Screen.POWER -> SubRowsScreen(m) { powerRows() }
                    Screen.CONSOLE -> SubRowsScreen(m) { consoleRows() }
                    Screen.MY_LOOK -> SubRowsScreen(m) { myLookRows() }
                    Screen.MY_THEME -> SubRowsScreen(m) { myThemeRows() }
                    Screen.CUSTOMIZE -> SubRowsScreen(m) { customizeRows() }
                    Screen.ROMS_FOLDERS -> RomsFoldersScreen(m, small)
                    Screen.SAVES_FOLDER -> SavesFolderScreen(m, small)
                    Screen.SAVE_SEARCH -> AlsoLookInScreen(m, small)
                    Screen.STATES_FOLDER -> StatesFolderScreen(m, small)
                    Screen.BACKUPS -> SaveBackupsScreen(m, small)
                    Screen.COVER_ART -> CoverArtScreen(m, small)
                    Screen.SCREENSCRAPER -> ScreenScraperScreen(m, small)
                    Screen.HIDDEN -> HiddenScreen(m, small)
                    Screen.SYSTEMS -> SubRowsScreen(m) { systemRows() }
                    Screen.ACHIEVEMENTS -> AchievementsScreen(m, small)
                    Screen.CHEATS -> CheatsScreen(m, small)
                    Screen.CHEAT_ADD -> CheatAddScreen(m, small)
                    Screen.LICENSES -> LicensesScreen(m, small)
                    Screen.HELP -> com.pokedaisy.app.companion.ui.DocsReader(docsUi, m, docsSource, onOpenUrl = ::openUrl)
                    Screen.DOCTOR -> SubRowsScreen(m) { doctorRows() }
                    Screen.BUG -> SubRowsScreen(m) { bugRows() }
                    Screen.BUG_TEXT -> SubRowsScreen(m) { bugTextRows() }
                    Screen.COOP_PAIR, Screen.COOP_JOIN -> coop.PairPage(m, small) { screen = Screen.HOME }
                    Screen.COOP_PARTNERS -> coop.PartnersPage(m, revision)
                    Screen.COOP_RELAY -> coop.RelayPage(m, small)
                }
            }
            if (tab && !wide) LibraryLook { nm, ns ->
                com.pokedaisy.app.companion.ui.LibraryNav(
                    com.pokedaisy.app.companion.ui.LibrarySection.SETTINGS, vertical = false, nm, ns, toolsBadge = toolsNew, onPick = ::pickSection,
                )
            }
            }
            }
            }

            selector?.slider?.let { read ->
                // Read after every change (revision), so the pop-up shows the value it just moved to.
                val (value, slider) = revision.let { read() }
                if (look != null) {
                    com.pokedaisy.app.companion.ui.look.LookSlider(
                        look!!, com.pokedaisy.app.companion.ui.theme.DarkMode.on, selector!!.title, value, slider,
                        onDismiss = { selector = null },
                    )
                } else {
                    com.pokedaisy.app.companion.ui.OptionSliderPopup(selector!!.title, value, slider, m, onDismiss = { selector = null })
                }
            }
            selector?.takeIf { it.slider == null && look != null }?.let { sel ->
                com.pokedaisy.app.companion.ui.look.LookPicker(
                    look!!, com.pokedaisy.app.companion.ui.theme.DarkMode.on, sel.title, sel.options, sel.current,
                    onPick = { sel.onPick(it); selector = null; revision++ },
                    onDismiss = { selector = null },
                    badge = sel.badge,
                    detail = sel.detail,
                )
            }
            selector?.takeIf { it.slider == null && look == null }?.let { sel ->
                OptionSelector(
                    sel.title, sel.options, sel.current, { it }, m,
                    onPick = { sel.onPick(it); selector = null; revision++ },
                    onDismiss = { selector = null },
                    badge = sel.badge,
                    detail = sel.detail,
                )
            }

            if (touchEditing) {
                val stage = touchStage(androidx.compose.ui.platform.LocalDensity.current.density)
                val shot by produceState<ImageBitmap?>(null) {
                    value = withContext(Dispatchers.IO) {
                        runCatching { newestStateThumb()?.let { BitmapFactory.decodeFile(it.path)?.asImageBitmap() } }.getOrNull()
                    }
                }
                androidx.compose.runtime.CompositionLocalProvider(com.pokedaisy.app.companion.ui.LocalCompanionBack provides touchBack) {
                    com.pokedaisy.app.companion.ui.TouchLayoutEditor(
                        stage, prefs.touchControlsStyle, m, shot = shot, drawBackdrop = true,
                        look = ropeLook(), dark = com.pokedaisy.app.companion.ui.theme.DarkMode.on,
                        onDone = { layout ->
                            prefs.touchControlsStyle = prefs.touchControlsStyle.withLayout(stage.portrait, layout)
                            touchEditing = false
                            revision++
                        },
                    )
                }
            }

            if (aspectPicker) {
                val shot by produceState<ImageBitmap?>(null) {
                    value = withContext(Dispatchers.IO) {
                        runCatching { newestStateThumb()?.let { BitmapFactory.decodeFile(it.path)?.asImageBitmap() } }.getOrNull()
                    }
                }
                AspectPicker(
                    aspectNow(), gameScreenAspect(), prefs.statusBar && !prefs.statusBarOnCompanion, shot, m,
                    onPick = { prefs.gameAspect = it; aspectPicker = false; revision++ },
                    onDismiss = { aspectPicker = false },
                )
            }

            if (dsLayoutPicker) {
                com.pokedaisy.app.companion.ui.DsLayoutPicker(
                    dsNow(layoutPickTv), m,
                    onPick = { prefs.setDsLayoutFor(layoutPickTv, it); dsLayoutPicker = false; revision++ },
                    onDismiss = { dsLayoutPicker = false },
                    auto = autoPicksFor(com.pokedaisy.app.companion.AutoGame.NDS, layoutPickTv).ds,
                    autoOn = prefs.dsLayoutIdFor(layoutPickTv) == com.pokedaisy.app.companion.LayoutScopes.AUTO,
                    onAuto = { prefs.setDsLayoutFor(layoutPickTv, null); dsLayoutPicker = false; revision++ },
                )
            }

            if (n3dsLayoutPicker) {
                com.pokedaisy.app.companion.ui.N3dsLayoutPicker(
                    n3dsNow(layoutPickTv), m,
                    onPick = { prefs.setN3dsLayoutFor(layoutPickTv, it); n3dsLayoutPicker = false; revision++ },
                    onDismiss = { n3dsLayoutPicker = false },
                    auto = autoPicksFor(com.pokedaisy.app.companion.AutoGame.N3DS, layoutPickTv).n3ds,
                    autoOn = prefs.n3dsLayoutIdFor(layoutPickTv) == com.pokedaisy.app.companion.LayoutScopes.AUTO,
                    onAuto = { prefs.setN3dsLayoutFor(layoutPickTv, null); n3dsLayoutPicker = false; revision++ },
                )
            }

            if (companionViewPicker) {
                com.pokedaisy.app.companion.ui.CompanionViewPicker(
                    prefs.companionViewAt(layoutLevel, layoutWhere).first, m,
                    onPick = { prefs.setCompanionViewAt(layoutLevel, layoutWhere, it); companionViewPicker = false; revision++ },
                    onDismiss = { companionViewPicker = false },
                )
            }

            if (opensPicker) {
                com.pokedaisy.app.companion.ui.OpensAsPicker(
                    com.pokedaisy.app.companion.OpensAs.of(prefs.opensAt(layoutLevel, layoutWhere).first),
                    com.pokedaisy.app.companion.OpensAs.entries.filter { it != com.pokedaisy.app.companion.OpensAs.SECOND_SCREEN }, m,
                    onPick = { prefs.setOpensAt(layoutLevel, layoutWhere, it.id); opensPicker = false; revision++ },
                    onDismiss = { opensPicker = false },
                )
            }

            if (confirmReplaceAll) {
                Confirm(
                    title = tk("REPLACE ALL COVERS?"),
                    message = tr("Fetches new art from SteamGridDB for every ROM, replacing current covers (manually set ones too). A ROM with no art found keeps its cover."),
                    confirmLabel = tk("REPLACE"),
                    m = m,
                    onDismiss = { confirmReplaceAll = false },
                    onConfirm = { confirmReplaceAll = false; startCoverSync(replace = true) },
                )
            }

            hotkeyClash?.let { c ->
                Confirm(
                    title = tk("KEY IN USE"),
                    message = tr(
                        "{0} is already {1}. Move it to {2}?",
                        com.pokedaisy.app.companion.KeyCapture.chordLabel(c.keys),
                        c.taken.joinToString(", ") { tr(it.title) }, tr(c.action.title),
                    ),
                    confirmLabel = tk("MOVE"),
                    m = m,
                    onDismiss = { hotkeyClash = null },
                    onConfirm = {
                        hotkeyClash = null
                        Hotkeys.setBinding(filesRoot, c.action, c.keys, takeFrom = c.taken)
                        revision++
                    },
                )
            }

            UpdateDialog(updates, m, small)

            removingCheat?.let { i ->
                val c = cheatList.getOrNull(i)
                if (c == null) removingCheat = null else Confirm(
                    title = tk("REMOVE CHEAT?"),
                    message = c.name,
                    confirmLabel = tk("REMOVE"),
                    m = m,
                    onDismiss = { removingCheat = null },
                    onConfirm = {
                        removingCheat = null
                        saveCheats(cheatList.filterIndexed { j, _ -> j != i })
                        if (cheatList.isEmpty()) cheatRemoveMode = false
                    },
                )
            }

            coop.UnpairConfirm(m)

            if (removingAllCheats) {
                Confirm(
                    title = tk("REMOVE ALL CHEATS?"),
                    message = tr("Every code for this game ({0}) is removed. This can't be undone.", cheatList.size),
                    confirmLabel = tk("REMOVE ALL"),
                    m = m,
                    onDismiss = { removingAllCheats = false },
                    onConfirm = {
                        removingAllCheats = false
                        if (cheatStore()?.clear() == true) {
                            cheatList = emptyList()
                            cheatRemoveMode = false
                        } else {
                            cheatNotice = tk("CHEATS") to tr("Couldn't save the change, so your codes are still here.")
                        }
                    },
                )
            }

            cheatNotice?.let { (title, message) ->
                Confirm(title, message, tk("OK"), m, onConfirm = { cheatNotice = null }, onDismiss = { cheatNotice = null }, cancelLabel = null)
            }

            overlayNotice?.let { (title, message) ->
                Confirm(title, message, tk("OK"), m, onConfirm = { overlayNotice = null }, onDismiss = { overlayNotice = null }, cancelLabel = null)
            }

            overlayNeeds?.let { need ->
                Confirm(
                    title = tk("PICK THE IMAGE"),
                    message = tr("{0} draws {1}, which wasn't picked with it. Pick {1} next: it's usually beside the .cfg or in a folder next to it.", need.cfg, need.image),
                    confirmLabel = tk("PICK"),
                    m = m,
                    onDismiss = { overlayNeeds = null; overlayPending = null },
                    onConfirm = { overlayNeeds = null; pickOverlayImage.launch(arrayOf("image/*")) },
                )
            }

            if (removingAllOverlays) {
                Confirm(
                    title = tk("REMOVE ALL OVERLAYS?"),
                    message = tr("Every imported overlay ({0}) is deleted from this device. The built-in ones stay.", overlayStore.list().size),
                    confirmLabel = tk("REMOVE ALL"),
                    m = m,
                    onDismiss = { removingAllOverlays = false },
                    onConfirm = {
                        removingAllOverlays = false
                        overlayStore.deleteAll()
                        if (OverlayChoice.of(prefs.overlay) is OverlayChoice.Imported) prefs.overlay = OverlayChoice.None.key
                        overlayRemoveMode = false
                        revision++
                    },
                )
            }

            removingOverlay?.let { (id, label) ->
                Confirm(
                    title = tk("REMOVE OVERLAY?"),
                    message = label,
                    confirmLabel = tk("REMOVE"),
                    m = m,
                    onDismiss = { removingOverlay = null },
                    onConfirm = {
                        removingOverlay = null
                        overlayStore.delete(id)
                        if (prefs.overlay == OverlayChoice.Imported(id).key) prefs.overlay = OverlayChoice.None.key
                        if (overlayStore.list().isEmpty()) overlayRemoveMode = false
                        revision++
                    },
                )
            }

            deletingFile?.let { f ->
                Confirm(
                    title = tk("DELETE FILE?"),
                    message = f.name,
                    confirmLabel = tk("DELETE"),
                    m = m,
                    onDismiss = { deletingFile = null },
                    onConfirm = { f.delete(); deletingFile = null; folderTick++ },
                )
            }
        }
    }

    /** The library's rail / bar and header, at the library's text size (the pages here are a step smaller). */
    @Composable
    private fun LibraryLook(content: @Composable (GbaTextMetrics, GbaTextMetrics) -> Unit) {
        androidx.compose.runtime.CompositionLocalProvider(com.pokedaisy.app.companion.ui.LocalTextStep provides navTextStep) {
            content(rememberGbaTextMetrics(), rememberGbaTextMetrics(textScale = 1f))
        }
    }

    /** The tab's rail / bar: GAMES and TOOLS are the library's; SETTINGS again goes back to HOME. */
    private fun pickSection(section: com.pokedaisy.app.companion.ui.LibrarySection) {
        capture.cancel()
        if (section == com.pokedaisy.app.companion.ui.LibrarySection.SETTINGS) {
            cheatRemoveMode = false
            overlayRemoveMode = false
            screen = Screen.HOME
        } else finishTab(section)
    }

    /** Back to the library on [section], with no slide: the rail / bar stays put, only the page beside it changes. */
    private fun finishTab(section: com.pokedaisy.app.companion.ui.LibrarySection) {
        setResult(RESULT_OK, Intent().putExtra(EXTRA_SECTION, section.name))
        finish()
        @Suppress("DEPRECATION") overridePendingTransition(0, 0)
    }

    /** Back one page: ADD CODE to CHEATS, a page to the hub, the hub (or cheats opened from a game's menu) out. */
    private fun goBack() {
        when {
            fromDoctor && screen in setOf(Screen.ROMS_FOLDERS, Screen.SAVES_FOLDER, Screen.COVER_ART) -> {
                fromDoctor = false; screen = Screen.DOCTOR; doctorTick++
            }
            screen == Screen.CHEAT_ADD -> screen = Screen.CHEATS
            screen == Screen.MY_THEME -> screen = Screen.MY_LOOK
            // CUSTOMIZE: back a page; on the first, out (what was picked is kept, as on the desktop's KEEP).
            screen == Screen.CUSTOMIZE && customizeStep > 0 -> customizeStep--
            screen == Screen.CUSTOMIZE -> screen = Screen.HOME
            screen == Screen.BUG_TEXT -> screen = Screen.BUG
            screen == Screen.HELP && docsUi.back() -> {}
            screen == Screen.HELP && helpOnly -> finish()
            // A save picked on the invite page: BACK to the save list (a link's page, from outside: the hub).
            screen == Screen.COOP_PAIR && coop.picking -> coop.leave()
            screen == Screen.COOP_PAIR || screen == Screen.COOP_JOIN -> { coop.leave(); screen = Screen.HOME }
            screen == Screen.HOME && tab -> finishTab(com.pokedaisy.app.companion.ui.LibrarySection.GAMES)
            screen == Screen.HOME || (screen == Screen.CHEATS && cheatsOnly) || (screen == Screen.ROMS_FOLDERS && romsFoldersOnly) -> finish()
            // FOLDERS' pages go back to it.
            screen in FOLDER_PAGES -> screen = Screen.FOLDERS
            // SHADERS and OVERLAY open from DISPLAY OPTIONS.
            screen == Screen.SHADERS || screen == Screen.OVERLAYS -> { overlayRemoveMode = false; screen = Screen.DISPLAY }
            screen == Screen.CONSOLE -> { layoutFor = null; screen = Screen.HOME }
            else -> { cheatRemoveMode = false; overlayRemoveMode = false; screen = Screen.HOME }
        }
    }

    /** The newest savestate thumbnail of any game (a real frame for the ASPECT preview), or null. */
    private fun newestStateThumb(): File? =
        File(filesRoot, "states").listFiles().orEmpty()
            .flatMap { it.listFiles().orEmpty().asList() }
            .filter { it.isFile && it.name.matches(Regex("ss\\d+\\.png")) }
            .maxByOrNull { it.lastModified() }

    /** DOCKED's AUTO for a game started now (companion.Docked): its picture on a TV and a controller connected. */
    private fun dockedForGame(): Boolean {
        val signals = com.pokedaisy.app.companion.DockSignals(Screens.gameOnExternalNow(this, prefs), Controllers.anyConnected())
        return com.pokedaisy.app.companion.Docked.resolve(prefs.docked, signals)
    }

    /** A pick-one list for a multi-choice setting; [options] are display labels. */
    private class Selector(
        val title: String,
        val options: List<String>,
        val current: String,
        val badge: (String) -> String? = { null },
        /** A slider setting's pop-up ([com.pokedaisy.app.companion.ui.OptionSliderPopup]) instead of a list: its value and
         *  slider, read fresh on each change. */
        val slider: (() -> Pair<String, com.pokedaisy.app.companion.ui.SettingSlider>)? = null,
        /** A line under an option (POWER PROFILE's), or null. */
        val detail: (String) -> String? = { null },
        val onPick: (String) -> Unit,
    )

    private var selector by mutableStateOf<Selector?>(null)

    private val ropeLogo by lazy {
        runCatching { assets.open("ropeaway-logo.png").use { BitmapFactory.decodeStream(it)?.asImageBitmap() } }.getOrNull()
    }

    /** The look SETTINGS is drawn in, or null for the pixel OPTION pages. */
    private fun ropeLook(): com.pokedaisy.app.companion.ui.look.RopeLook? =
        com.pokedaisy.app.companion.ui.look.RopeLook.of(prefs.appTheme)

    /** A question or notice: in the look's card while one of Ropeaway's looks is worn, else the pixel window. */
    @Composable
    private fun Confirm(
        title: String, message: String, confirmLabel: String, m: GbaTextMetrics,
        onConfirm: () -> Unit, onDismiss: () -> Unit,
        cancelLabel: String? = tk("CANCEL"), onCancel: () -> Unit = onDismiss,
    ) {
        val look = ropeLook()
        if (look != null) com.pokedaisy.app.companion.ui.look.LookConfirm(
            look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, title, message, confirmLabel, onConfirm, onDismiss,
            cancel = cancelLabel, onCancel = onCancel,
        ) else OptionConfirm(title, message, confirmLabel, m, onConfirm, onDismiss, cancelLabel, onCancel)
    }

    // ---- the looks' pages that were windows of their own (folders, overlays): rows, with their buttons as rows ----

    /** The looks' folder pages pick through these (the pixel pages keep their own launchers). */
    // MY LOOK: the picture a row asked for ([pictureFor] its file), a theme file to add, a theme to export.
    private var pictureFor: String? = null
    private val pickLookPicture = registerForActivityResult(androidx.activity.result.contract.ActivityResultContracts.OpenDocument()) { uri ->
        val file = pictureFor ?: return@registerForActivityResult
        if (uri != null) importLookPicture(uri, file)
    }
    private val pickThemeFile = registerForActivityResult(androidx.activity.result.contract.ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) addThemeFile(uri)
    }
    private var exporting: Int? = null
    private val exportThemeFile = registerForActivityResult(androidx.activity.result.contract.ActivityResultContracts.CreateDocument("application/json")) { uri ->
        val t = exporting?.let(com.pokedaisy.app.companion.ui.theme.MyThemes::byId) ?: return@registerForActivityResult
        if (uri != null) runCatching {
            contentResolver.openOutputStream(uri)?.use { it.write(com.pokedaisy.app.companion.ui.theme.MyThemes.toJson(t).toByteArray()) }
            Toast.makeText(this, tk("THEME SAVED"), Toast.LENGTH_SHORT).show()
        }
    }
    private var editingTheme by mutableStateOf<Int?>(null)
    private val editedTheme get() = editingTheme?.let(com.pokedaisy.app.companion.ui.theme.MyThemes::byId)

    /** A picture picked for [file]: copied (40 MB at most), checked as a picture, then kept and shown at once. */
    private fun importLookPicture(uri: android.net.Uri, file: String) {
        val dir = File(filesDir, "look").apply { mkdirs() }
        val tmp = File(dir, "$file.tmp")
        val ok = runCatching {
            contentResolver.openInputStream(uri)?.use { input ->
                tmp.outputStream().use { out ->
                    val buf = ByteArray(64 * 1024)
                    var total = 0L
                    while (true) {
                        val n = input.read(buf)
                        if (n < 0) break
                        total += n
                        if (total > 40L * 1024 * 1024) return@use false
                        out.write(buf, 0, n)
                    }
                    true
                }
            } ?: false
        }.getOrDefault(false)
        val picture = if (ok) com.pokedaisy.app.companion.ui.look.LookPictures.decode?.invoke(tmp) else null
        if (picture == null) {
            tmp.delete()
            Toast.makeText(this, tk("THAT ISN'T A PICTURE THE APP CAN USE"), Toast.LENGTH_LONG).show()
            return
        }
        val dest = File(dir, file)
        dest.delete()
        tmp.renameTo(dest)
        val pics = com.pokedaisy.app.companion.ui.look.LookPictures
        if (file == pics.APP_FILE) { pics.app = picture; setAppBackground(true) } else {
            pics.companion = picture
            setCompanionBackground(pics.COMPANION_PICTURE)
        }
        revision++
    }

    private fun removeLookPicture(file: String) {
        File(File(filesDir, "look"), file).delete()
        val pics = com.pokedaisy.app.companion.ui.look.LookPictures
        if (file == pics.APP_FILE) {
            pics.app = null
            if (pics.companionMode == pics.COMPANION_SAME_AS_APP) setCompanionBackground(pics.COMPANION_DEFAULT)
        } else {
            pics.companion = null
            if (pics.companionMode == pics.COMPANION_PICTURE) setCompanionBackground(pics.COMPANION_DEFAULT)
        }
        revision++
    }

    private fun setAppBackground(on: Boolean) {
        prefs.lookAppBackground = on
        com.pokedaisy.app.companion.ui.look.LookPictures.appShown = on
        revision++
    }

    private fun setCompanionBackground(mode: Int) {
        prefs.lookCompanionBackground = mode
        com.pokedaisy.app.companion.ui.look.LookPictures.companionMode = mode
        revision++
    }

    private fun addThemeFile(uri: android.net.Uri) {
        val text = runCatching {
            contentResolver.openInputStream(uri)?.use { s -> s.readBytes().takeIf { it.size <= 16 * 1024 }?.toString(Charsets.UTF_8) ?: "" }
        }.getOrNull()
        if (text == null) { Toast.makeText(this, tk("THE FILE COULDN'T BE READ"), Toast.LENGTH_LONG).show(); return }
        if (text.isEmpty()) { Toast.makeText(this, tk("THE FILE IS OVER 16 KB"), Toast.LENGTH_LONG).show(); return }
        val looks = com.pokedaisy.app.companion.ui.look.RopeLook.of(prefs.appTheme)?.id ?: com.pokedaisy.app.companion.ui.theme.DEFAULT_THEME_ID
        com.pokedaisy.app.companion.ui.theme.MyThemes.add(text, looks)
            .onSuccess { wearMyTheme(it.id) }
            .onFailure { Toast.makeText(this, it.message ?: tk("IT ISN'T A THEME FILE"), Toast.LENGTH_LONG).show() }
        revision++
    }

    private fun wearMyTheme(id: Int) {
        com.pokedaisy.app.companion.ui.theme.MyThemes.byId(id)?.let {
            com.pokedaisy.app.companion.ui.theme.pickTheme(this, com.pokedaisy.app.companion.ui.theme.MyThemes.spec(it))
        }
        revision++
    }

    /** MY LOOK: BACKGROUNDS (APP, COMPANION), MY THEMES (each, CREATE, ADD) and the font, as the desktop's page. */
    private fun myLookRows(): List<SettingRow> {
        @Suppress("UNUSED_VARIABLE") val r = revision
        val pics = com.pokedaisy.app.companion.ui.look.LookPictures
        val mine = com.pokedaisy.app.companion.ui.theme.MyThemes
        val choose = tk("CHOOSE A PICTURE")
        val remove = tk("REMOVE PICTURE")
        fun pick(file: String) { pictureFor = file; pickLookPicture.launch(arrayOf("image/png", "image/jpeg", "image/gif", "image/bmp", "image/*")) }
        val companionLabel = when {
            pics.companionMode == pics.COMPANION_PICTURE && pics.companion != null -> tk("PICTURE")
            pics.companionMode == pics.COMPANION_SAME_AS_APP && pics.app != null -> tk("SAME AS APP")
            else -> tk("DEFAULT")
        }
        return buildList {
            add(groupTitle(tk("BACKGROUNDS")))
            val appLabel = if (pics.appPicture != null) tk("PICTURE") else tk("DEFAULT")
            add(SettingRow(tk("APP BACKGROUND"), appLabel, subtitle = "Behind Home, its menus and SETTINGS") {
                val options = listOfNotNull(tk("DEFAULT"), tk("PICTURE").takeIf { pics.app != null }, choose, remove.takeIf { pics.app != null })
                selector = Selector(tk("APP BACKGROUND"), options, appLabel) { l ->
                    when (l) {
                        tk("DEFAULT") -> setAppBackground(false)
                        tk("PICTURE") -> setAppBackground(true)
                        choose -> pick(pics.APP_FILE)
                        remove -> removeLookPicture(pics.APP_FILE)
                    }
                }
            })
            add(SettingRow(tk("COMPANION BACKGROUND"), companionLabel, subtitle = "Behind the companion's tabs in a game") {
                val options = listOfNotNull(
                    tk("DEFAULT"), tk("PICTURE").takeIf { pics.companion != null }, tk("SAME AS APP").takeIf { pics.app != null },
                    choose, remove.takeIf { pics.companion != null },
                )
                selector = Selector(tk("COMPANION BACKGROUND"), options, companionLabel) { l ->
                    when (l) {
                        tk("DEFAULT") -> setCompanionBackground(pics.COMPANION_DEFAULT)
                        tk("PICTURE") -> setCompanionBackground(pics.COMPANION_PICTURE)
                        tk("SAME AS APP") -> setCompanionBackground(pics.COMPANION_SAME_AS_APP)
                        choose -> pick(pics.COMPANION_FILE)
                        remove -> removeLookPicture(pics.COMPANION_FILE)
                    }
                }
            })
            add(groupTitle(tk("MY THEMES")))
            for (t in mine.list) add(SettingRow(t.name, if (prefs.appTheme == t.id) tk("WORN") else null, opensPage = true) {
                editingTheme = t.id; screen = Screen.MY_THEME
            })
            add(SettingRow(tk("CREATE A THEME"), null, enabled = mine.list.size < mine.MAX, subtitle = "A theme of your own, in the colour you're wearing") {
                val look = com.pokedaisy.app.companion.ui.look.RopeLook.of(prefs.appTheme)?.id ?: com.pokedaisy.app.companion.ui.theme.DEFAULT_THEME_ID
                val c = AppColors.theme.value
                val rgb = ((c.red * 255).toInt() shl 16) or ((c.green * 255).toInt() shl 8) or (c.blue * 255).toInt()
                mine.create(rgb, look)?.let { wearMyTheme(it.id); editingTheme = it.id; screen = Screen.MY_THEME }
            })
            add(SettingRow(tk("ADD A THEME"), null, enabled = mine.list.size < mine.MAX, subtitle = "A theme file someone shared (.json)") {
                pickThemeFile.launch(arrayOf("application/json", "text/plain", "*/*"))
            })
            add(groupTitle(tk("MY FONTS")))
            add(SettingRow(tk("FONT TYPE"), if (prefs.companionFontClean) tk("CLEAN") else tk("PIXEL"), subtitle = "The companion's letters: PIXEL, or CLEAN to read more easily") {
                prefs.companionFontClean = !prefs.companionFontClean
                com.pokedaisy.app.companion.ui.theme.CompanionFont.clean = prefs.companionFontClean
                revision++
            })
        }
    }

    /** One of MY THEMES: COLOR, WINDOW TINT, WEAR IT, EXPORT, DELETE THEME (the desktop's editor, less typing). */
    private fun myThemeRows(): List<SettingRow> {
        @Suppress("UNUSED_VARIABLE") val r = revision
        val mine = com.pokedaisy.app.companion.ui.theme.MyThemes
        val t = editedTheme ?: return listOf(groupTitle(tk("MY THEMES")))
        fun change(n: com.pokedaisy.app.companion.ui.theme.MyTheme) {
            mine.update(n)
            if (prefs.appTheme == n.id) wearMyTheme(n.id)
            revision++
        }
        val colorName = mine.COLORS.firstOrNull { it.second == t.color }?.first ?: mine.hex(t.color)
        val tints = listOf(0, 25, 35, 50, 75, 100)
        return listOf(
            SettingRow(tk("COLOR"), colorName) {
                selector = Selector(tk("COLOR"), mine.COLORS.map { it.first }, colorName) { l ->
                    mine.COLORS.firstOrNull { it.first == l }?.let { change(t.copy(color = it.second, darkColor = null)) }
                }
            },
            SettingRow(tk("WINDOW TINT"), "${(t.tint * 100).toInt()}%", subtitle = "How much the windows take the colour") {
                selector = Selector(tk("WINDOW TINT"), tints.map { "$it%" }, "${(t.tint * 100).toInt()}%") { l ->
                    l.removeSuffix("%").toIntOrNull()?.let { change(t.copy(tint = it / 100f)) }
                }
            },
            SettingRow(tk("WEAR IT"), if (prefs.appTheme == t.id) tk("WORN") else null) { wearMyTheme(t.id) },
            SettingRow(tk("EXPORT"), null, subtitle = "Save its file to share it or take it to Windows") {
                exporting = t.id
                exportThemeFile.launch(t.name.lowercase().replace(' ', '-') + ".json")
            },
            SettingRow(tk("DELETE THEME"), null) {
                if (prefs.appTheme == t.id) com.pokedaisy.app.companion.ui.theme.pickTheme(
                    this, com.pokedaisy.app.companion.ui.theme.themeById(t.look),
                )
                mine.delete(t.id)
                editingTheme = null
                screen = Screen.MY_LOOK
                revision++
            },
        )
    }

    /** CUSTOMIZE's look as it stands: what each page sets. */
    private data class LookNow(
        val theme: Int, val dark: com.pokedaisy.app.companion.ui.theme.DarkModeSetting, val clean: Boolean, val scale: Int,
        val appBg: Boolean, val companionBg: Int,
    )
    private fun lookNow() = LookNow(
        prefs.appTheme, DarkMode.setting, prefs.companionFontClean, prefs.menuScale,
        prefs.lookAppBackground, prefs.lookCompanionBackground,
    )
    private fun putLook(l: LookNow) {
        com.pokedaisy.app.companion.ui.theme.pickTheme(this, com.pokedaisy.app.companion.ui.theme.themeById(l.theme))
        DarkMode.set(this, l.dark)
        prefs.companionFontClean = l.clean
        com.pokedaisy.app.companion.ui.theme.CompanionFont.clean = l.clean
        prefs.menuScale = l.scale
        com.pokedaisy.app.companion.ui.look.RopeScale.set(l.scale)
        setAppBackground(l.appBg)
        setCompanionBackground(l.companionBg)
        revision++
    }
    private var customizeStep by mutableIntStateOf(0)
    private var customizeBefore: LookNow? = null
    private val CUSTOMIZE_STEPS = listOf("THEME", "DARK MODE", "FONT TYPE", "MENU SCALE", "APP BACKGROUND", "COMPANION BACKGROUND", "ALL SET")

    /** ui-preview: CUSTOMIZE on page [step]; [wasTheme] stands in for the theme worn when it began (ALL SET's list). */
    internal fun previewCustomize(step: Int, wasTheme: Int? = null) {
        previewCustomizeAt = step to wasTheme
        screen = Screen.CUSTOMIZE
    }
    private var previewCustomizeAt: Pair<Int, Int?>? = null

    private fun startCustomize() {
        customizeBefore = lookNow()
        customizeStep = 0
        screen = Screen.CUSTOMIZE
    }

    private fun customizeTitle(): String = tk(CUSTOMIZE_STEPS[customizeStep.coerceIn(0, CUSTOMIZE_STEPS.lastIndex)])

    private fun customizeLine(): String = when (CUSTOMIZE_STEPS.getOrNull(customizeStep)) {
        "THEME" -> tr("The colors of the app and the companion. Your own themes come from MY LOOK.")
        "DARK MODE" -> tr("A theme colors the app and the companion. DARK MODE dims them for the night.")
        "FONT TYPE" -> tr("The companion's letters: PIXEL, or CLEAN to read more easily.")
        "MENU SCALE" -> tr("How big the home screen, the menus and their letters are.")
        "APP BACKGROUND" -> tr("A picture of your own behind the home screen and SETTINGS.")
        "COMPANION BACKGROUND" -> tr("A picture of your own behind the companion while you play.")
        else -> tr("What you changed, each with what it was. KEEP IT keeps it all, UNDO ALL puts everything back.")
    }

    /** CUSTOMIZE: one question a page, the choice on worn at once (the page itself shows it), NEXT to go on, BACK a
     *  page back; ALL SET lists what changed with KEEP IT and UNDO ALL (the desktop's linux/customize.c, on touch). */
    private fun customizeRows(): List<SettingRow> {
        @Suppress("UNUSED_VARIABLE") val r = revision
        previewCustomizeAt?.let { (s, was) ->
            previewCustomizeAt = null
            customizeBefore = lookNow().let { l -> if (was != null) l.copy(theme = was, clean = !l.clean) else l }
            customizeStep = s
        }
        val pics = com.pokedaisy.app.companion.ui.look.LookPictures
        val on = tk("ON")
        fun choice(label: String, picked: Boolean, set: () -> Unit) = SettingRow(label, if (picked) on else null) { set(); revision++ }
        val next = SettingRow(tk("NEXT"), null, opensPage = true) { customizeStep++ }
        val step = CUSTOMIZE_STEPS.getOrNull(customizeStep) ?: "ALL SET"
        val now = lookNow()
        val rows: List<SettingRow> = when (step) {
            "THEME" -> com.pokedaisy.app.companion.ui.theme.availableThemes().map { t ->
                choice(t.label, now.theme == t.id) { com.pokedaisy.app.companion.ui.theme.pickTheme(this, t) }
            }
            "DARK MODE" -> com.pokedaisy.app.companion.ui.theme.DarkModeSetting.entries.map { d ->
                choice(tk(d.label), now.dark == d) { DarkMode.set(this, d) }
            }
            "FONT TYPE" -> listOf(
                choice(tk("PIXEL"), !now.clean) { prefs.companionFontClean = false; com.pokedaisy.app.companion.ui.theme.CompanionFont.clean = false },
                choice(tk("CLEAN"), now.clean) { prefs.companionFontClean = true; com.pokedaisy.app.companion.ui.theme.CompanionFont.clean = true },
            )
            "MENU SCALE" -> com.pokedaisy.app.companion.ui.look.RopeScale.CHOICES.map { s ->
                choice("$s%", now.scale == s) { prefs.menuScale = s; com.pokedaisy.app.companion.ui.look.RopeScale.set(s) }
            }
            "APP BACKGROUND" -> listOfNotNull(
                choice(tk("DEFAULT"), pics.appPicture == null) { setAppBackground(false) },
                pics.app?.let { choice(tk("YOUR PICTURE"), pics.appPicture != null) { setAppBackground(true) } },
                SettingRow(tk("ADD A PICTURE"), null) { pictureFor = pics.APP_FILE; pickLookPicture.launch(arrayOf("image/*")) },
            )
            "COMPANION BACKGROUND" -> listOfNotNull(
                choice(tk("DEFAULT"), pics.companionPicture == null) { setCompanionBackground(pics.COMPANION_DEFAULT) },
                pics.companion?.let { choice(tk("YOUR PICTURE"), now.companionBg == pics.COMPANION_PICTURE) { setCompanionBackground(pics.COMPANION_PICTURE) } },
                pics.app?.let { choice(tk("SAME AS APP"), now.companionBg == pics.COMPANION_SAME_AS_APP) { setCompanionBackground(pics.COMPANION_SAME_AS_APP) } },
                SettingRow(tk("ADD A PICTURE"), null) { pictureFor = pics.COMPANION_FILE; pickLookPicture.launch(arrayOf("image/*")) },
            )
            else -> {
                val before = customizeBefore ?: now
                fun themeName(id: Int) = com.pokedaisy.app.companion.ui.theme.themeById(id).label
                fun bg(on: Boolean) = if (on && pics.app != null) tk("YOUR PICTURE") else tk("DEFAULT")
                fun cbg(m: Int) = when (m) { pics.COMPANION_PICTURE -> tk("YOUR PICTURE"); pics.COMPANION_SAME_AS_APP -> tk("SAME AS APP"); else -> tk("DEFAULT") }
                val changes = listOfNotNull(
                    Triple(tk("THEME"), themeName(before.theme), themeName(now.theme)),
                    Triple(tk("DARK MODE"), tk(before.dark.label), tk(now.dark.label)),
                    Triple(tk("FONT TYPE"), if (before.clean) tk("CLEAN") else tk("PIXEL"), if (now.clean) tk("CLEAN") else tk("PIXEL")),
                    Triple(tk("MENU SCALE"), "${before.scale}%", "${now.scale}%"),
                    Triple(tk("APP BACKGROUND"), bg(before.appBg), bg(now.appBg)),
                    Triple(tk("COMPANION BACKGROUND"), cbg(before.companionBg), cbg(now.companionBg)),
                ).filter { it.second != it.third }
                buildList {
                    add(groupTitle(if (changes.isEmpty()) tk("NOTHING CHANGED") else tk("YOU CHANGED")))
                    for ((label, was, isNow) in changes) add(SettingRow(label, isNow, subtitle = tr("Was {0}", was), enabled = false) {})
                    add(SettingRow(tk("KEEP IT"), null) { customizeBefore = null; screen = Screen.HOME })
                    if (changes.isNotEmpty()) add(SettingRow(tk("UNDO ALL"), null) {
                        customizeBefore?.let(::putLook)
                        customizeBefore = null
                        screen = Screen.HOME
                    })
                }
            }
        }
        return if (step == "ALL SET") rows else listOf(groupTitle("${customizeStep + 1} / ${CUSTOMIZE_STEPS.size - 1}")) + rows + next
    }

    private val lookPickRomsFolder = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        val path = pickedFolder(uri) ?: return@registerForActivityResult
        val folders = prefs.romsFolders
        val already = RomFolder.coveredBy(folders, path)
        if (already != null) {
            Toast.makeText(this, if (already == RomFolder.folderPath(path)) tr("That folder is already linked") else tr("Already linked through {0}", already), Toast.LENGTH_LONG).show()
            return@registerForActivityResult
        }
        prefs.romsFolders = RomFolder.withFolder(folders, path)
        rescanRomsFolder()
    }
    private val lookPickSavesFolder = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        val path = pickedFolder(uri) ?: return@registerForActivityResult
        prefs.savesDirOverride = path
        prefs.savesBesideGame = false
        folderTick++
        revision++
    }
    private val lookPickExtraSaves = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        val path = pickedFolder(uri) ?: return@registerForActivityResult
        prefs.extraSaveDirs = prefs.extraSaveDirs + path
        folderTick++
    }
    private val pickSyncFolder = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        val path = pickedFolder(uri) ?: return@registerForActivityResult
        prefs.saveSyncDir = path
        folderTick++
        revision++
    }
    private val lookPickBackupsFolder = registerForActivityResult(StorageAccess.PickFolder()) { uri ->
        val path = pickedFolder(uri) ?: return@registerForActivityResult
        prefs.saveBackupsDir = path
        backupsChanged()
    }

    /** OVERLAY in the look: its choices, then IMPORT FILE and REMOVE (REMOVE ALL while removing) as rows. */
    private fun lookOverlayRows(): List<SettingRow> {
        val imported = overlayChoices(overlayStore).any { it.first is OverlayChoice.Imported }
        return overlayRows() + buildList {
            add(groupTitle(tk("YOUR OVERLAYS")))
            add(SettingRow(tk("IMPORT FILE"), null) { overlayRemoveMode = false; importOverlayFiles.launch(arrayOf("*/*")) })
            if (imported) {
                add(SettingRow(if (overlayRemoveMode) tk("DONE") else tk("REMOVE"), null) { overlayRemoveMode = !overlayRemoveMode; revision++ })
                if (overlayRemoveMode) add(SettingRow(tk("REMOVE ALL"), null) { removingAllOverlays = true })
            }
        }
    }

    /** ROMS FOLDERS in the look: each linked folder with its games (a tap asks to remove it), then ADD FOLDER and
     * RESCAN. */
    private fun lookRomsFolderRows(): List<SettingRow> {
        @Suppress("UNUSED_EXPRESSION") folderTick
        val folders = prefs.romsFolders
        return buildList {
            add(groupTitle(tk("LINKED FOLDERS")))
            if (folders.isEmpty()) add(SettingRow(tk("NONE YET"), null, enabled = false, subtitle = "Link the folders you keep your games in: their supported ROMs join the library and play from there.") {})
            folders.forEach { d ->
                val n = RomFolder.found(this@SettingsActivity, prefs, d).size
                add(SettingRow(shortPath(d), tr("{0} GAME(S)", n), enabled = !romsScanning) {
                    selector = Selector(shortPath(d), listOf(tk("REMOVE FROM THE LIST"), tk("KEEP IT")), tk("KEEP IT")) {
                        if (it == tk("REMOVE FROM THE LIST")) {
                            prefs.romsFolders = prefs.romsFolders - d
                            RomFolder.forgetLater(this@SettingsActivity, d)
                            folderTick++
                        }
                    }
                })
            }
            add(SettingRow(
                if (folders.isEmpty()) tk("CHOOSE FOLDER") else tk("ADD FOLDER"),
                if (romsScanning) tr("LOOKING FOR GAMES…") else null, enabled = !romsScanning,
            ) { pickFolder(lookPickRomsFolder) })
            if (folders.isNotEmpty()) add(SettingRow(tk("RESCAN"), null, enabled = !romsScanning, subtitle = "Checked for new games each time the app opens") { rescanRomsFolder() })
        }
    }

    /** GAME SAVES in the look: SAVES GO, then the saves folder with CHANGE FOLDER, USE DEFAULT and COPY PATH. */
    private fun lookSavesFolderRows(): List<SettingRow> {
        @Suppress("UNUSED_EXPRESSION") folderTick
        val dir = SavesLocation.dir(this, prefs).absolutePath
        return savesGoRows() + buildList {
            add(groupTitle(tk("SAVES FOLDER")))
            add(SettingRow(tk("CHANGE FOLDER"), null, subtitle = shortPath(dir)) { pickFolder(lookPickSavesFolder) })
            if (prefs.savesDirOverride != null) add(SettingRow(tk("USE DEFAULT"), null) { prefs.savesDirOverride = null; folderTick++; revision++ })
            add(SettingRow(tk("COPY PATH"), null) { copyPath(this@SettingsActivity, dir) })
        }
    }

    /** SAVE BACKUPS in the look: BACKUPS and KEEP PER GAME, then the folder with its buttons. */
    private fun lookBackupRows(): List<SettingRow> {
        @Suppress("UNUSED_EXPRESSION") folderTick
        val on = prefs.saveBackups
        val folder = prefs.saveBackupsDir
        return backupRows() + buildList {
            add(groupTitle(tk("BACKUP FOLDER")))
            add(SettingRow(
                tk("CHANGE FOLDER"), null, enabled = on,
                subtitle = folder?.let { shortPath(it) } ?: tr("Beside each save, in a {0} folder.", SaveBackups.DIR_NAME),
            ) { pickFolder(lookPickBackupsFolder) })
            if (folder != null) {
                add(SettingRow(tk("USE DEFAULT"), null, enabled = on) { prefs.saveBackupsDir = null; backupsChanged() })
                add(SettingRow(tk("COPY PATH"), null) { copyPath(this@SettingsActivity, folder) })
            }
        }
    }

    /** SETTINGS (HOME) and its pages of plain rows, in the look: the groups down the left, a group's rows on the right. */
    @Composable
    private fun LookSettingsPage(look: com.pokedaisy.app.companion.ui.look.RopeLook) {
        @Suppress("UNUSED_EXPRESSION") revision
        if (screen == Screen.HOME) LaunchedEffect(revision) { if (FeatureFlags.coop(this@SettingsActivity)) coop.loadPairs() }
        val raUser by RetroAchievements.user.collectAsState()
        val raState by RetroAchievements.state.collectAsState()
        val raSigningIn by RetroAchievements.signingIn.collectAsState()
        @Suppress("UNUSED_EXPRESSION") coverSync.running
        // SAVE STATES: listed off the UI thread (a big folder walked in composition froze Settings, 1.3.3).
        val statesListing by produceState<List<Pair<File, Long>>?>(null, folderTick, screen) {
            value = if (screen != Screen.STATES_FOLDER) null else kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.IO) {
                statesDir.walkTopDown().onEnter { it == statesDir || !it.name.startsWith(".") }
                    .filter { it.isFile && !it.name.startsWith(".") }.sortedBy { it.relativeToOrSelf(statesDir).path }
                    .map { it to it.length() }.toList()
            }
        }
        val rows = when (screen) {
            Screen.SPEED -> speedRows()
            Screen.DISPLAY -> displayRows()
            Screen.FOLDERS -> folderRows()
            Screen.HOTKEYS -> hotkeyRows()
            Screen.SHADERS -> shaderRows()
            Screen.FIELD_HUD -> hudRows()
            Screen.QUICK_MENU -> quickRows()
            Screen.OVERLAYS -> lookOverlayRows()
            Screen.ROMS_FOLDERS -> lookRomsFolderRows()
            Screen.SAVES_FOLDER -> lookSavesFolderRows()
            Screen.BACKUPS -> lookBackupRows()
            Screen.HIDDEN -> lookHiddenRows()
            Screen.SYSTEMS -> systemRows()
            Screen.COVER_ART -> lookCoverArtRows()
            Screen.SCREENSCRAPER -> lookScreenScraperRows()
            Screen.ACHIEVEMENTS -> lookAchievementsRows(raUser, raState.offline)
            Screen.LICENSES -> licenseParts.map { (title, _) -> groupTitle(title) }
            Screen.TOUCH -> touchRows()
            Screen.CONTROLS -> lookControlRows()
            Screen.SAVE_SEARCH -> lookAlsoLookInRows()
            Screen.STATES_FOLDER -> lookStatesRows(statesListing)
            Screen.DOCTOR -> doctorRows()
            Screen.BUG -> bugRows()
            Screen.BUG_TEXT -> bugTextRows()
            Screen.POWER -> powerRows()
            Screen.CONSOLE -> consoleRows()
            Screen.MY_LOOK -> myLookRows()
            Screen.MY_THEME -> myThemeRows()
            Screen.CUSTOMIZE -> customizeRows()
            Screen.CHEATS, Screen.CHEAT_ADD -> cheatsPage().let { p ->
                p.rows + listOfNotNull(
                    SettingRow(tk("ADD CODE"), null, enabled = p.ready) { cheatRemoveMode = false; screen = Screen.CHEAT_ADD },
                    SettingRow(tk("IMPORT FILE"), null, enabled = p.ready) { p.import() },
                    if (cheatList.isNotEmpty()) SettingRow(if (cheatRemoveMode) tk("DONE") else tk("REMOVE"), null) { cheatRemoveMode = !cheatRemoveMode } else null,
                    if (cheatRemoveMode && cheatList.isNotEmpty()) {
                        SettingRow(tk("REMOVE ALL"), null, labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.CHEATS_REMOVE_ALL)) { removingAllCheats = true }
                    } else null,
                )
            }
            else -> homeRows()
        }
        val title = when (screen) {
            Screen.SPEED -> tk("SPEED OPTIONS")
            Screen.DISPLAY -> tk("DISPLAY OPTIONS")
            Screen.FOLDERS -> tk("FOLDERS")
            Screen.HOTKEYS -> tk("HOTKEYS")
            Screen.SHADERS -> tk("SHADERS")
            Screen.FIELD_HUD -> tk("HUD")
            Screen.QUICK_MENU -> tk("QUICK MENU")
            Screen.OVERLAYS -> tk("OVERLAY")
            Screen.ROMS_FOLDERS -> tk("ROMS FOLDERS")
            Screen.SAVES_FOLDER -> tk("GAME SAVES")
            Screen.BACKUPS -> tk("SAVE BACKUPS")
            Screen.HIDDEN -> tk("HIDDEN GAMES")
            Screen.SYSTEMS -> tk("SYSTEMS ON HOME")
            Screen.COVER_ART -> tk("COVER ART")
            Screen.SCREENSCRAPER -> "ScreenScraper"
            Screen.ACHIEVEMENTS -> "RetroAchievements"
            Screen.CHEATS, Screen.CHEAT_ADD -> tk("CHEATS")
            Screen.LICENSES -> tk("LICENSES")
            Screen.TOUCH -> tk("TOUCH CONTROLS")
            Screen.CONTROLS -> tk("GAME BUTTONS")
            Screen.SAVE_SEARCH -> tk("ALSO LOOK IN")
            Screen.STATES_FOLDER -> tk("SAVE STATES")
            Screen.DOCTOR -> tk("SETUP DOCTOR")
            Screen.BUG -> tk("REPORT A BUG")
            Screen.BUG_TEXT -> tk("THE REPORT")
            Screen.POWER -> tk("EDIT PROFILES")
            Screen.CONSOLE -> consoleOpen.title
            Screen.MY_LOOK -> tk("MY LOOK")
            Screen.MY_THEME -> editedTheme?.name ?: tk("MY THEMES")
            Screen.CUSTOMIZE -> customizeTitle()
            else -> tk("SETTINGS")
        }
        val note = when (screen) {
            Screen.CONTROLS -> tr("Which physical button is each GBA button. The D-pad and analog stick are fixed.")
            Screen.SAVE_SEARCH -> tr("A game's save found in one of these folders is played and saved right there, so another emulator keeps seeing it. New saves go to the GAME SAVES folder. A game can have its own folder too: SAVE FOLDER in its library menu.")
            Screen.HOTKEYS -> hotkeyNote
            Screen.OVERLAYS -> tr(
                "A frame around the game. {0} and {1} are Ropeaway's own. {2} adds yours: a RetroArch overlay (.cfg with its PNG), a .zip of them, or a PNG with a see-through screen.",
                tr("STICKER"), tr("BEZEL"), tr("IMPORT FILE"),
            )
            Screen.ROMS_FOLDERS -> tr("You can add several. Picking just the folders with your games (gba, gbc, nds) is quicker to look through than one big folder of everything.")
            Screen.SAVES_FOLDER -> tr("A save that is already somewhere else (beside the ROM, in this folder or in ALSO LOOK IN) keeps being played right there. Saves the app kept in its own folder move beside their game the next time it starts, and the old copy is kept.")
            Screen.BACKUPS -> tr("Backups made before a change stay where they are, and RESTORE BACKUP still finds them.")
            Screen.SYSTEMS -> tr("Which systems' games Home lists. Turn one off and its games leave Home. Your files and saves stay where they are.")
            Screen.HIDDEN -> tr("Games hidden from the library with HIDE in their menu. Tap one to show it in the library again.")
            Screen.COVER_ART -> tr("Library covers are fetched once per ROM and kept on-device — nothing is bundled in the app. RetroAchievements has box art for every game with a set, SteamGridDB icons for FireRed, Emerald and the supported hacks; box art wins where there are both. Each needs your own free key: tap GET KEY, copy it from that page, paste it below and tap SAVE. Long-press a game for REPLACE COVER to pick another.")
            Screen.SCREENSCRAPER -> tr("ScreenScraper.fr has box art, screenshots, title screens, logos, videos and each game's story. With your free account, Ropeaway fetches them once per game and keeps them on the device. Its box art comes first for library covers, and with two screens the launcher shows the game you're on, in full, on the other one.")
            Screen.LICENSES -> licensesHint()
            Screen.CHEATS, Screen.CHEAT_ADD -> tr("A cheat can break a save, so the save is backed up every time a game starts (RESTORE BACKUP in its library menu). Achievements pause while a cheat is on.")
            Screen.DOCTOR -> tr("Pick a row with a fix to make it, or copy the report to ask for help.")
            Screen.BUG -> tr("Copies the version, the game, the settings you set and your last steps. Paste it in the bug page and say what happened.")
            Screen.BUG_TEXT -> tr("This is all it holds: no game, no save, no keys or sign-ins.")
            Screen.MY_LOOK -> tr("Pictures: PNG, JPEG, GIF or BMP. Themes: a .json theme file, the same as on Windows.")
            Screen.CUSTOMIZE -> customizeLine()
            Screen.ACHIEVEMENTS -> tr("Earn RetroAchievements (retroachievements.org) as you play. Unlocks pop up on the second screen, and its CHEEVOS tab (under MORE there) lists the game's set. Only ROMs RetroAchievements knows by their exact hash have achievements. Softcore only for now. Your password isn't stored: the app keeps the login token RetroAchievements sends back.")
            else -> null
        }
        val home = screen == Screen.HOME
        com.pokedaisy.app.companion.ui.look.LookSettings(
            look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, title, rows, ropeLogo,
            tab = tab && home,
            onBack = {
                if (tab && home) finishTab(com.pokedaisy.app.companion.ui.LibrarySection.GAMES) else { capture.cancel(); goBack() }
            },
            search = home,
            footer = note,
            columnTitles = if (screen == Screen.HOTKEYS) listOf(tr("Controller"), tr("Keyboard")) else null,
            body = if (screen == Screen.LICENSES) { t, g ->
                licenseParts.getOrNull(g)?.let { (title, paragraphs) -> com.pokedaisy.app.companion.ui.look.LookDocument(t, title, paragraphs) }
            } else null,
            aside = if (screen == Screen.TOUCH) { t -> LookTouchPreview(t) } else null,
            initialGroup = if (screen == Screen.DOCTOR) doctorPreviewGroup else 0,
        )
        if (screen == Screen.TOUCH) LookTouchSkinDialogs(look)
        lookForm?.let { LookFormCard(look, it, raSigningIn) }
        if (screen == Screen.CHEAT_ADD) LookCheatAdd(look)
        // HOTKEYS' card: the keys pressed so far, CLEAR and CANCEL (KeyCapture takes every key meanwhile).
        capture.request?.takeIf { screen == Screen.HOTKEYS || screen == Screen.CONTROLS }?.let { r ->
            com.pokedaisy.app.companion.ui.look.LookKeyCapture(
                look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, r.title,
                Hotkeys.prettyChord(capture.keys.joinToString("+") { Hotkeys.keyName(it) }),
                onClear = r.onClear?.let { { capture.clear() } }, onCancel = { capture.cancel() }, pad = hotkeyPad,
            )
        }
    }

    /** SETUP DOCTOR's rows: OVERVIEW (the report), then each group's checks with their status dots; a row with a fix
     *  makes it. The desktop's SETTINGS > APP > SETUP DOCTOR has the same rows (linux/setup_doctor.c). */
    private fun doctorRows(): List<SettingRow> {
        val facts = doctorFacts ?: return listOf(SettingRow(tk("CHECKING…"), null, enabled = false) {})
        val checks = SetupDoctor.checks(facts)
        return buildList {
            add(groupTitle("Overview"))
            add(SettingRow("Copy report for Discord", "Text, no game data", subtitle = doctorSaid ?: SetupDoctor.summary(checks)) { doctorCopy++ })
            add(SettingRow("Check again", null) { doctorSaid = null; doctorTick++ })
            add(SettingRow("Report a bug", null, opensPage = true) { bugSaid = null; screen = Screen.BUG })
            for (group in SetupDoctor.Group.entries) {
                val rows = checks.filter { it.group == group }
                if (rows.isEmpty()) continue
                val worst = SetupDoctor.worst(checks, group)?.takeIf { it != SetupDoctor.Status.OK }
                add(SettingRow(group.title, null, header = true, labelIcon = worst?.let(::doctorDot)) {})
                rows.forEach { c ->
                    add(SettingRow(
                        c.label, if (c.fixable) "${c.value} · ${c.fixWord}" else c.value,
                        subtitle = c.detail.takeIf { it.isNotEmpty() && c.status != SetupDoctor.Status.OK },
                        labelIcon = doctorDot(c.status),
                    ) { doctorFix(c, facts) })
                }
            }
        }
    }

    /** REPORT A BUG's text (off the UI thread): SETUP DOCTOR's checks, the last game, the settings set, the steps. */
    private fun makeBugReport(): String {
        val facts = SetupDoctorFacts.gather(this, prefs, sha = false, updates.release?.version, updates.checking)
        val home = android.os.Environment.getExternalStorageDirectory()?.absolutePath
        val checks = SetupDoctor.checks(facts)
        val game = prefs.lastRomPath?.let { path ->
            val f = File(path)
            val readable = runCatching { f.isFile && f.canRead() }.getOrDefault(false)
            val size = if (readable) f.length() else -1L
            val sha = if (readable && size in 1..(600L shl 20)) runCatching { RomIdentity.sha1(f) }.getOrNull().orEmpty() else ""
            BugReport.gameLine(f.name, SetupDoctor.tilde(f.parent.orEmpty(), home), if (size >= 0) size shr 20 else -1, sha)
        }.orEmpty()
        val settings = BugReport.settings(getSharedPreferences("pokedaisy", MODE_PRIVATE).all, home)
        bugGame = game; bugSettings = settings.size; bugSummary = SetupDoctor.summary(checks)
        return BugReport.report("Ropeaway ${facts.version} on ${facts.android}", game, checks, settings, BugReport.steps)
    }

    /** REPORT A BUG's rows: what goes in, then COPY REPORT, COPY AND OPEN A BUG PAGE and SEE THE REPORT. The desktop's
     *  SETTINGS > APP > REPORT A BUG has the same rows (linux/bug_report.c). */
    private fun bugRows(): List<SettingRow> = buildList {
        if (bugText == null) { add(SettingRow(tk("CHECKING…"), null, enabled = false) {}); return@buildList }
        add(SettingRow("Last game", bugGame.substringBefore(" (").ifEmpty { "None yet" }, enabled = false) {})
        add(SettingRow("Settings set", bugSettings.toString(), enabled = false) {})
        add(SettingRow("Last steps kept", BugReport.steps.count.toString(), enabled = false) {})
        add(SettingRow("Setup", null, subtitle = bugSummary, enabled = false) {})
        add(SettingRow("Copy report", "Text, no game data", subtitle = bugSaid) { bugSend++ })
        add(SettingRow("Copy and open a bug page", "GitHub") { bugOpen = true; bugSend++ })
        add(SettingRow("See the report", null, opensPage = true) { screen = Screen.BUG_TEXT })
    }

    /** SEE THE REPORT: the facts a line a row (the questions above them are for the bug page). */
    private fun bugTextRows(): List<SettingRow> =
        bugText.orEmpty().substringAfter("```\n").lines().filter { it.isNotBlank() && !it.startsWith("```") }
            .map { SettingRow(it.trim(), null, enabled = false) {} }

    private fun doctorDot(s: SetupDoctor.Status): @Composable () -> Unit = {
        com.pokedaisy.app.companion.ui.look.StatusDot(androidx.compose.ui.graphics.Color(SetupDoctor.dotColor(s)))
    }

    /** A page a SETUP DOCTOR fix opened: BACK goes back to the doctor, which checks again. */
    private var fromDoctor = false

    private fun doctorFix(c: SetupDoctor.Check, facts: SetupDoctor.Facts) {
        when (c.fix) {
            SetupDoctor.Fix.FOLDERS -> { fromDoctor = true; screen = Screen.ROMS_FOLDERS }
            SetupDoctor.Fix.ALL_FILES -> StorageAccess.requestAllFilesAccess(this)
            SetupDoctor.Fix.SAVES_FOLDER -> { fromDoctor = true; screen = Screen.SAVES_FOLDER }
            SetupDoctor.Fix.COVER_KEYS -> { fromDoctor = true; screen = Screen.COVER_ART }
            SetupDoctor.Fix.COVERS -> { startCoverSync(replace = false); doctorSaid = tr("Looking for covers: the library fills in as they come.") }
            SetupDoctor.Fix.UPDATE -> updates.check(manual = true)
            SetupDoctor.Fix.PLAY_ONLY -> doctorSaid = facts.playOnly.take(6).joinToString(", ") { it.file } +
                if (facts.playOnly.size > 6) tr(" and {0} more", (facts.playOnly.size - 6).toString()) else ""
            SetupDoctor.Fix.NONE -> {}
        }
    }

    /** GAME BUTTONS in the look: each group's buttons with what presses them; a tap waits for the button. */
    private fun lookControlRows(): List<SettingRow> {
        val ctrls = GbaControls.rawBindings(filesRoot)
        return buildList {
            GbaControls.Group.entries.forEach { group ->
                add(groupTitle(tk(group.title)))
                GbaControls.Btn.entries.filter { it.group == group }.forEach { btn ->
                    add(SettingRow(tk(btn.title), com.pokedaisy.app.companion.KeyCapture.labels(ctrls[btn]), subtitle = btn.subtitle, labelBadge = btn.badge) {
                        capture.start(controlRequest(btn))
                    })
                }
            }
        }
    }

    /** ALSO LOOK IN in the look: each folder (tap to take it off the list), then ADD FOLDER. */
    private fun lookAlsoLookInRows(): List<SettingRow> {
        @Suppress("UNUSED_EXPRESSION") folderTick
        val dirs = prefs.extraSaveDirs
        return buildList {
            add(groupTitle(tk("ALSO LOOK IN")))
            if (dirs.isEmpty()) add(SettingRow(tk("NONE YET"), null, enabled = false) {})
            dirs.forEach { d ->
                add(SettingRow(shortPath(d), tk("REMOVE"), labelWeight = 0.8f) { prefs.extraSaveDirs = prefs.extraSaveDirs - d; folderTick++ })
            }
            add(SettingRow(tk("ADD FOLDER"), null) { pickFolder(lookPickExtraSaves) })
        }
    }

    /** SAVE STATES in the look: the folder with COPY PATH, then every file (tap one to delete it). */
    private fun lookStatesRows(listing: List<Pair<File, Long>>?): List<SettingRow> = buildList {
        val files = listing.orEmpty()
        add(groupTitle(tk("SAVE STATES")))
        add(SettingRow(
            tk("COPY PATH"), listing?.let { tr("{0} FILE(S) · {1}", files.size, humanSize(files.sumOf { f -> f.second })) },
            subtitle = shortPath(statesDir.absolutePath),
        ) { copyPath(this@SettingsActivity, statesDir.absolutePath) })
        if (listing != null && files.isEmpty()) add(SettingRow(tr("(EMPTY)"), null, enabled = false) {})
        files.forEach { (f, size) ->
            add(SettingRow(f.relativeToOrSelf(statesDir).path, humanSize(size), labelWeight = 0.75f) { deletingFile = f })
        }
    }

    /** SYSTEMS ON HOME: a switch a system ([LibrarySystems]); ANDROID GAMES' is the same one as LIBRARY's row. */
    private fun systemRows(): List<SettingRow> = buildList {
        val off = LibrarySystems.off(prefs.librarySystemsOff, prefs.androidGames)
        for ((app, title) in listOf(false to tk("CONSOLES"), true to tk("APPS AND STREAMING"))) {
            add(groupTitle(title))
            LibrarySystems.System.entries.filter { it.app == app }.forEach { sys ->
                val on = sys.category !in off
                add(SettingRow(tk(sys.label), if (on) tk("ON") else tk("OFF")) {
                    if (sys == LibrarySystems.System.ANDROID) prefs.androidGames = !on
                    else prefs.librarySystemsOff = if (on) prefs.librarySystemsOff + sys.name else prefs.librarySystemsOff - sys.name
                    revision++
                })
            }
        }
        if (off.isNotEmpty()) add(SettingRow(tk("SHOW ALL"), null) {
            prefs.librarySystemsOff = emptySet()
            prefs.androidGames = true
            revision++
        })
    }

    /** HIDDEN GAMES in the look: each hidden game with SHOW, and SHOW ALL for two or more. */
    private fun lookHiddenRows(): List<SettingRow> {
        val hidden = RomFolder.hiddenRoms(this, prefs)
        return buildList {
            add(groupTitle(tk("HIDDEN GAMES")))
            if (hidden.isEmpty()) add(SettingRow(tk("NO HIDDEN GAMES"), null, enabled = false) {})
            hidden.forEach { rom ->
                add(SettingRow(GameTitles.label(this@SettingsActivity, prefs, rom), tk("SHOW"), labelWeight = 0.8f) {
                    prefs.hiddenRoms = prefs.hiddenRoms - rom.absolutePath
                    revision++
                })
            }
            if (hidden.size > 1) add(SettingRow(tk("SHOW ALL"), null) { prefs.hiddenRoms = emptySet(); revision++ })
        }
    }

    /** The look's typed-text cards (API keys, sign in): which is open, and what's typed so far. */
    private enum class LookFormKind { RA_KEY, SGDB_KEY, SS_SIGN_IN, RA_SIGN_IN }
    private var lookForm by mutableStateOf<LookFormKind?>(null)
    private var formText by mutableStateOf("")
    private var formName by mutableStateOf("")
    private var formPassword by mutableStateOf("")
    private var formError by mutableStateOf<String?>(null)

    private fun openForm(kind: LookFormKind) {
        formError = null
        formPassword = ""
        when (kind) {
            LookFormKind.RA_KEY -> formText = prefs.raWebApiKey ?: ""
            LookFormKind.SGDB_KEY -> formText = prefs.steamGridDbApiKey ?: ""
            LookFormKind.RA_SIGN_IN -> formName = prefs.raUsername ?: ""
            LookFormKind.SS_SIGN_IN -> { ssLogin.error = null; ssLogin.errorDetail = null }
        }
        lookForm = kind
    }

    /** ui-preview: a form open. */
    internal fun previewForm(name: String) { lookForm = LookFormKind.valueOf(name) }
    /** ui-preview: CHEATS, or its ADD CODE card. */
    internal fun previewCheats(add: Boolean) { screen = if (add) Screen.CHEAT_ADD else Screen.CHEATS }

    /** The status of a cover / media fetch as a row (its count line), only while one runs or after one ran. */
    private fun coverSyncRow(): SettingRow? =
        if (!coverSync.running && coverSync.log.isEmpty()) null
        else SettingRow(coverSyncText(coverSync), null, enabled = false, subtitle = coverSync.screenScraperError?.let { tr("ScreenScraper stopped: {0}", it) }) {}

    /** A key's name in the look's sentence case with the site's own spelling kept ("RetroAchievements web API key"). */
    private fun keyLabel(format: String, site: String) =
        com.pokedaisy.app.companion.ui.look.sentenceCase(tr(format, "X")).replaceFirst("X", site)

    /** COVER ART in the look: the two keys (each opens a card to paste it), then fetch, replace and clear. */
    private fun lookCoverArtRows(): List<SettingRow> {
        val saved = prefs.steamGridDbApiKey != null || prefs.raWebApiKey != null
        fun keyValue(k: String?) = if (k.isNullOrBlank()) tk("NOT SET") else tk("SAVED")
        return buildList {
            add(groupTitle(tk("API KEYS")))
            add(SettingRow(keyLabel("{0} WEB API KEY", "RetroAchievements"), keyValue(prefs.raWebApiKey), subtitle = "Box art for every game with a set") { openForm(LookFormKind.RA_KEY) })
            add(SettingRow(keyLabel("{0} API KEY", "SteamGridDB"), keyValue(prefs.steamGridDbApiKey), subtitle = "Icons for FireRed, Emerald and the supported hacks") { openForm(LookFormKind.SGDB_KEY) })
            add(groupTitle(tk("COVER ART")))
            add(SettingRow(if (coverSync.running) tk("FETCHING…") else tk("FETCH COVERS NOW"), null, enabled = saved && !coverSync.running) { startCoverSync(replace = false) })
            coverSyncRow()?.let(::add)
            if (saved) {
                add(SettingRow(tk("REPLACE ALL"), null, enabled = !coverSync.running) { confirmReplaceAll = true })
                add(SettingRow(tk("CLEAR"), null, enabled = !coverSync.running) { prefs.steamGridDbApiKey = null; prefs.raWebApiKey = null; revision++ })
            }
        }
    }

    /** SCREENSCRAPER in the look: the account (sign in opens a card), then videos, fetch and replace. */
    private fun lookScreenScraperRows(): List<SettingRow> {
        val name = ssLogin.signedInAs
        return buildList {
            add(groupTitle(tk("ACCOUNT")))
            if (name != null) {
                add(SettingRow(tr("SIGNED IN AS"), name, enabled = false,
                    subtitle = ssLogin.info?.let { tr("{0} OF {1} REQUESTS USED TODAY", it.requestsToday, it.maxRequestsPerDay) }) {})
                add(SettingRow(tk("SIGN OUT"), null) { ssLogin.signOut(prefs); revision++ })
            } else {
                add(SettingRow(tk("SIGN IN"), null, subtitle = "Your free screenscraper.fr account") { openForm(LookFormKind.SS_SIGN_IN) })
                add(SettingRow(tr("NO ACCOUNT? SIGN UP"), null) { openUrl(ScreenScraperClient.SIGN_UP_PAGE) })
            }
            add(groupTitle(tk("MEDIA")))
            add(SettingRow(tk("DOWNLOAD VIDEOS"), if (prefs.screenScraperVideos) tk("ON") else tk("OFF")) {
                prefs.screenScraperVideos = !prefs.screenScraperVideos
                revision++
            })
            add(SettingRow(if (coverSync.running) tk("FETCHING…") else tr("FETCH MEDIA NOW"), null, enabled = !coverSync.running && name != null) { startCoverSync(replace = false) })
            coverSyncRow()?.let(::add)
            add(SettingRow(tk("REPLACE ALL"), null, enabled = !coverSync.running && name != null) { confirmReplaceAll = true })
        }
    }

    /** RETROACHIEVEMENTS in the look: who's signed in with their points and SIGN OUT, or SIGN IN (a card). */
    private fun lookAchievementsRows(user: com.pokedaisy.app.achievements.RaUser?, offline: Boolean): List<SettingRow> {
        val savedName = prefs.raUsername.takeIf { prefs.raToken != null }
        return buildList {
            add(groupTitle(tk("ACCOUNT")))
            if (user != null || savedName != null) {
                add(SettingRow(
                    tr("SIGNED IN AS"), user?.displayName ?: savedName!!, enabled = false,
                    subtitle = when {
                        user != null -> tr("{0} SOFTCORE POINTS · {1} HARDCORE POINTS", user.softcoreScore, user.score)
                        offline -> tr("CAN'T REACH RetroAchievements RIGHT NOW · TRIED AGAIN BY ITSELF")
                        else -> tr("CONNECTING…")
                    },
                ) {})
                if (user == null && offline) add(SettingRow(tk("TRY AGAIN"), null) { RetroAchievements.retry() })
                add(SettingRow(tk("SIGN OUT"), null) { RetroAchievements.logout(); revision++ })
            } else {
                add(SettingRow(tk("SIGN IN"), null, subtitle = "Your retroachievements.org account") { openForm(LookFormKind.RA_SIGN_IN) })
            }
        }
    }

    /** The open [LookFormKind]'s card. */
    @Composable
    private fun LookFormCard(look: com.pokedaisy.app.companion.ui.look.RopeLook, kind: LookFormKind, raSigningIn: Boolean) {
        val dark = com.pokedaisy.app.companion.ui.theme.DarkMode.on
        val close = { lookForm = null }
        when (kind) {
            LookFormKind.RA_KEY, LookFormKind.SGDB_KEY -> {
                val ra = kind == LookFormKind.RA_KEY
                com.pokedaisy.app.companion.ui.look.LookForm(
                    look, dark,
                    if (ra) keyLabel("{0} WEB API KEY", "RetroAchievements") else keyLabel("{0} API KEY", "SteamGridDB"),
                    tr("Each needs your own free key: tap GET KEY, copy it from that page, paste it below and tap SAVE."),
                    listOf(com.pokedaisy.app.companion.ui.look.LookField("", formText, tr("paste key here")) { formText = it.trim() }),
                    confirm = tk("SAVE"), confirmEnabled = !coverSync.running,
                    onConfirm = {
                        if (ra) prefs.raWebApiKey = formText.ifBlank { null } else prefs.steamGridDbApiKey = formText.ifBlank { null }
                        close(); revision++
                        if (formText.isNotBlank()) startCoverSync(replace = false)
                    },
                    onDismiss = close,
                    extra = listOf(tr("GET KEY") to { openUrl(if (ra) CoverArtSync.RA_KEY_PAGE else CoverArtSync.STEAMGRIDDB_KEY_PAGE) }),
                )
            }
            LookFormKind.SS_SIGN_IN -> com.pokedaisy.app.companion.ui.look.LookForm(
                look, dark, "ScreenScraper", tr("Your free screenscraper.fr account"),
                listOf(
                    com.pokedaisy.app.companion.ui.look.LookField(tr("USERNAME"), ssLogin.user, tr("screenscraper.fr username")) {
                        ssLogin.user = it; ssLogin.error = null; ssLogin.errorDetail = null
                    },
                    com.pokedaisy.app.companion.ui.look.LookField(tr("PASSWORD"), ssLogin.password, tr("password"), password = true) {
                        ssLogin.password = it; ssLogin.error = null; ssLogin.errorDetail = null
                    },
                ),
                confirm = if (ssLogin.signingIn) tk("SIGNING IN…") else tk("SIGN IN"), confirmEnabled = ssLogin.canSignIn,
                onConfirm = {
                    ssLogin.signIn(prefs, { r -> runOnUiThread { r() } }) { close(); revision++; startCoverSync(replace = false) }
                },
                onDismiss = close,
                error = listOfNotNull(ssLogin.error, ssLogin.errorDetail).joinToString("\n").ifBlank { null },
                extra = listOf(tr("NO ACCOUNT? SIGN UP") to { openUrl(ScreenScraperClient.SIGN_UP_PAGE) }),
            )
            LookFormKind.RA_SIGN_IN -> com.pokedaisy.app.companion.ui.look.LookForm(
                look, dark, "RetroAchievements", tr("Your password isn't stored: the app keeps the login token RetroAchievements sends back."),
                listOf(
                    com.pokedaisy.app.companion.ui.look.LookField(tr("USERNAME"), formName, tr("retroachievements.org username")) { formName = it; formError = null },
                    com.pokedaisy.app.companion.ui.look.LookField(tr("PASSWORD"), formPassword, tr("password"), password = true) { formPassword = it; formError = null },
                ),
                confirm = if (raSigningIn) tk("SIGNING IN…") else tk("SIGN IN"),
                confirmEnabled = !raSigningIn && formName.isNotBlank() && formPassword.isNotEmpty(),
                onConfirm = {
                    formError = null
                    RetroAchievements.login(formName, formPassword) { ok, message ->
                        runOnUiThread {
                            if (ok) { formPassword = ""; close(); revision++ } else formError = message ?: tr("Couldn't sign in")
                        }
                    }
                },
                onDismiss = close,
                error = formError,
            )
        }
    }

    /** HOTKEYS in the looks: the line under the page ("Moved here from ..."), cleared on the next change. */
    private var hotkeyNote by mutableStateOf<String?>(null)

    /** HOTKEYS' card: which column the row asked for (the card's first line says so). */
    private var hotkeyPad by mutableStateOf(true)

    /** HOTKEYS in the looks, as the desktop's page: the jobs by group, each in two columns, the controller's and (while
     * a keyboard is connected) the keyboard's. A row asks SET CONTROLLER / SET KEYBOARD (and CLEAR for a column that
     * has some), then the card waits; what's pressed replaces only its own column. A chord another job had moves here
     * (the line under the page says from where), as on the desktop. */
    private fun hotkeyRows(): List<SettingRow> {
        val raw = Hotkeys.load(filesRoot).rawBindings
        val keyboard = hasKeyboard()
        fun capture(action: Hotkeys.Action, pad: Boolean) {
            hotkeyPad = pad
            capture.start(
                com.pokedaisy.app.companion.KeyCapture.Request(
                    action.title, chord = true,
                    onDone = { keys ->
                        val names = keys.map { Hotkeys.keyName(it) }
                        val taken = Hotkeys.clashes(Hotkeys.load(filesRoot).rawBindings, action, names)
                        Hotkeys.setBinding(filesRoot, action, keys, takeFrom = taken, replaceKind = true)
                        hotkeyNote = taken.firstOrNull()?.let { tr("Moved here from {0}", tr(it.title)) }
                        revision++
                    },
                    onClear = { Hotkeys.clearKind(filesRoot, action, pad); hotkeyNote = null; revision++ },
                ),
            )
        }
        val on = prefs.hotkeysEnabled
        val none = com.pokedaisy.app.companion.ui.look.sentenceCase(tr(tk("NONE")))
        return Hotkeys.GROUPS.flatMap { (group, actions) ->
            listOf(groupTitle(tk(group))) + actions.map { a ->
                val chords = raw[a].orEmpty()
                val columns = Hotkeys.columns(chords, none)
                SettingRow(
                    a.title, if (chords.isEmpty()) tk("NONE") else chords.joinToString(" · ", transform = Hotkeys::prettyChord),
                    enabled = on, labelBadge = a.badge, columns = if (keyboard) columns else columns.take(1),
                ) {
                    val how = Hotkeys.edits(chords, keyboard)
                    if (how.size == 1) capture(a, pad = true)
                    else selector = Selector(a.title, how.map { it.title }, "") { pick ->
                        val e = how.first { it.title == pick }
                        if (!e.clear) capture(a, pad = e.pad)
                        else { Hotkeys.clearKind(filesRoot, a, pad = e.pad); hotkeyNote = null }
                    }
                }
            }
        } + listOf(
            groupTitle(tk("ALL")),
            // Off, the binds stay as they are, greyed out, and every key goes to the game.
            SettingRow(tk("HOTKEYS"), if (on) tk("ON") else tk("OFF")) { capture.cancel(); prefs.hotkeysEnabled = !on; revision++ },
        )
    }

    /** A keyboard is connected (a tablet's cover, Bluetooth, USB): HOTKEYS shows its column. */
    private fun hasKeyboard() =
        resources.configuration.keyboard == android.content.res.Configuration.KEYBOARD_QWERTY

    /** SOUND > GAME VOLUME's slider (the row's and its pop-up's): kept and heard at once. */
    private fun setGameVolume(percent: Int) {
        prefs.gameVolume = percent
        GameVolume.load(prefs)
        revision++
    }

    // ---- hub --------------------------------------------------------------

    /** A sub-page that's only rows (SPEED OPTIONS, DISPLAY OPTIONS), drawn like the hub's. */
    @Composable
    private fun SubRowsScreen(m: GbaTextMetrics, rows: () -> List<SettingRow>) {
        @Suppress("UNUSED_EXPRESSION") revision
        val list = rows()
        Column(Modifier.fillMaxWidth()) {
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                GroupedRows(list, m, cursor = -1, onClick = { list[it].onClick() })
            }
        }
    }

    /** EDIT PROFILES: each power profile's values, stepped in place (POWER PROFILE's page, [Screen.POWER]). */
    private fun powerRows(): List<SettingRow> = com.pokedaisy.app.companion.ui.editProfilesRows(
        prefs::powerValues, { p, v -> prefs.setPowerValues(p, v); revision++ }, com.pokedaisy.app.companion.PowerNow.active,
    )

    /** SPEED OPTIONS: how fast-forward behaves and sounds (SCENE SPEEDS is the companion's: it needs the game). */
    private fun speedRows(): List<SettingRow> = listOf(
            // SMART: menus and the region map at 1x; NORMAL: fast everywhere.
            SettingRow(tk("FF MODE"), prefs.ffMode.label, subtitle = "SMART slows down for menus and the map") {
                val modes = FfMode.entries
                selector = Selector(tk("FF MODE"), modes.map { it.label }, prefs.ffMode.label) { l -> prefs.ffMode = modes.first { it.label == l } }
            },
            // STEADY / SPED-UP / OFF (FfMusicMode's order).
            SettingRow(tk("FF MUSIC"), prefs.ffMusicMode.label, subtitle = "What you hear while fast-forwarding") {
                val modes = FfMusicMode.entries
                selector = Selector(tk("FF MUSIC"), modes.map { it.label }, prefs.ffMusicMode.label) { l -> prefs.ffMusicMode = modes.first { it.label == l } }
            },
    )

    /** DISPLAY OPTIONS: what's around the game (the status bar, the shaders, an overlay) and an upright phone's companion. */
    private fun displayRows(): List<SettingRow> {
        fun onOff(on: Boolean) = if (on) tk("ON") else tk("OFF")
        return listOfNotNull(
            // Game, location, money, clock and battery: OFF, over the game, or over the companion's tabs.
            SettingRow(tk("STATUS BAR"), statusBarLabel(prefs.statusBar, prefs.statusBarOnCompanion), subtitle = "Place, money, clock and battery") {
                selector = Selector(tk("STATUS BAR"), STATUS_BAR_PLACES, statusBarLabel(prefs.statusBar, prefs.statusBarOnCompanion)) {
                    val i = STATUS_BAR_PLACES.indexOf(it)
                    if (i > 0) prefs.statusBarOnCompanion = i == 2
                    prefs.statusBar = i > 0
                }
            },
            // FILTER (LCD / LCD PAPER / SCANLINES / CRT) and GBA COLORS, on their own page.
            SettingRow(tk("SHADERS"), prefs.screenFilter.label, opensPage = true, subtitle = "LCD, CRT and scanline looks, smoothing") { screen = Screen.SHADERS },
            // A frame around the game: the built-in ones and imported RetroArch overlays, on their own page.
            SettingRow(tk("OVERLAY"), overlayLabel(overlayChoices(overlayStore), prefs.overlay), opensPage = true, subtitle = "A frame around the game") { screen = Screen.OVERLAYS },
            // A slow device: the companion redrawn less, without animations, so the game's buttons don't wait on it.
            com.pokedaisy.app.companion.ui.lightCompanionRow({ title, choices, current, onPick -> selector = Selector(title, choices, current) { onPick(it); revision++ } }) {
                com.pokedaisy.app.companion.LightCompanion.mode = it
                prefs.lightCompanion = it.id
            },
            // One screen held upright: the companion along the bottom, or right under the game (the touch controls below it).
            com.pokedaisy.app.companion.ui.uprightCompanionRow(
                prefs.portraitCompanionUnderGame, aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE,
                touchWouldShow(prefs.touchControlsStyle),
            ) { prefs.portraitCompanionUnderGame = it; revision++ }.takeIf { !usesSecondScreen },
        )
    }

    /** BY CONSOLE's page for [consoleOpen]: its companion layout at its level (ALL GAMES: Global), then the screen rows
     *  only its games have. LAYOUT FOR's level is the page's console ([openConsole]). */
    private fun consoleRows(): List<SettingRow> {
        fun onOff(on: Boolean) = if (on) tk("ON") else tk("OFF")
        val companion = consoleOpen != Console.N3DS
        // SWAP BY ITSELF, on the DS and 3DS pages alike: one setting for both (companion.BottomSwap).
        val bottomSwap = SettingRow(
                tk("SWAP BY ITSELF"), onOff(prefs.bottomSwapAuto), labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BOTTOM_SWAP),
                subtitle = "Bottom screen: the companion while you walk, the touch screen when the game needs it",
        ) { prefs.bottomSwapAuto = !prefs.bottomSwapAuto; revision++ }.takeIf { usesSecondScreen }
        return listOfNotNull(
            groupTitle(tk("COMPANION")).takeIf { companion && !usesSecondScreen },
            // BATTLE (the desktop's row): what shows in a battle, at LAYOUT FOR's level; a tap steps BATTLE WINGS, FULL
            // SCREEN CARDS, SAME AS OVERWORLD. Its details and card places are set from a game's companion. (COMPANION
            // VIEW is left for PC fan games, which LAYOUT FOR here doesn't reach.)
            // AUTO LAYOUT: the kind of device AUTO picks for, while BATTLE or COMPANION OPENS AS follows it.
            SettingRow(
                tk("AUTO LAYOUT"), tk(autoDevice().word), enabled = false,
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.AUTO_LAYOUT),
                subtitle = "What AUTO picks for, from this screen",
            ) {}.takeIf {
                !usesSecondScreen && (
                    prefs.battleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, layoutLevel, layoutWhere).second == com.pokedaisy.app.companion.LayoutScopes.Level.AUTO ||
                        prefs.opensAt(layoutLevel, layoutWhere).second == com.pokedaisy.app.companion.LayoutScopes.Level.AUTO ||
                        layoutFor == null && (prefs.gameAspectPick == null || prefs.dsLayoutId == com.pokedaisy.app.companion.LayoutScopes.AUTO)
                    )
            },
            prefs.battleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, layoutLevel, layoutWhere).let { (v, at) ->
                val auto = com.pokedaisy.app.companion.Battle.of(autoPicks().battle.id)
                val shown = com.pokedaisy.app.companion.Battle.of(v, auto)
                SettingRow(
                    tk("BATTLE"), com.pokedaisy.app.companion.ui.autoName(com.pokedaisy.app.companion.Battle.entries.firstOrNull { it.id == v }?.label, auto.label),
                    labelBadge = (com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BATTLE) ?: com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BATTLE_BOXES)),
                    subtitle = if (layoutFor == null && at != com.pokedaisy.app.companion.LayoutScopes.Level.AUTO) "What shows in a battle"
                    else "Set at " + com.pokedaisy.app.companion.LayoutScopes.levelName(at, layoutWhere),
                ) {
                    val next = com.pokedaisy.app.companion.Battle.entries.let { l -> l[(shown.ordinal + 1) % l.size] }
                    prefs.setBattleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, layoutLevel, layoutWhere, next.id)
                    revision++
                }.takeIf { !usesSecondScreen }
            },
            SettingRow(
                "FOLLOW " + com.pokedaisy.app.companion.LayoutScopes.levelName(
                    com.pokedaisy.app.companion.LayoutScopes.above(layoutLevel, layoutWhere, com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE), layoutWhere,
                ) + " AGAIN",
                null, subtitle = "Let go of this level's own BATTLE",
            ) {
                prefs.setBattleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, layoutLevel, layoutWhere, null)
                revision++
            }.takeIf {
                !usesSecondScreen &&
                    prefs.battleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, layoutLevel, layoutWhere).second == layoutLevel
            },
            // Where the open companion goes in every view: a side panel by default (the AUTO layout's pick here), set at
            // LAYOUT FOR's level; AUTO above GLOBAL. With a second screen the companion is on it.
            prefs.opensAt(layoutLevel, layoutWhere).let { (v, at) ->
                SettingRow(
                    tk("COMPANION OPENS AS"),
                    com.pokedaisy.app.companion.ui.autoName(
                        com.pokedaisy.app.companion.OpensAs.of(v)?.label, com.pokedaisy.app.companion.OpensAs.fromAuto(autoPicks().opensAs).label,
                    ),
                    labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.OPENS_AS),
                    subtitle = "Set at " + com.pokedaisy.app.companion.LayoutScopes.levelName(at, layoutWhere),
                ) { opensPicker = true }.takeIf { !usesSecondScreen }
            },
            prefs.opensAt(layoutLevel, layoutWhere).second.takeIf { it == layoutLevel }?.let {
                SettingRow(
                    "FOLLOW " + com.pokedaisy.app.companion.LayoutScopes.levelName(
                        com.pokedaisy.app.companion.LayoutScopes.above(layoutLevel, layoutWhere, com.pokedaisy.app.companion.LayoutScopes.Key.OPENS), layoutWhere,
                    ) + " AGAIN",
                    null, subtitle = "Let go of this level's own COMPANION OPENS AS",
                ) {
                    prefs.setOpensAt(layoutLevel, layoutWhere, null)
                    revision++
                }.takeIf { !usesSecondScreen }
            },
            SettingRow(tk("PANEL LOOK"), if (prefs.panelGlass) tk("GLASS") else tk("SOLID"), subtitle = "Glass: see-through over the game, which keeps its place") {
                prefs.panelGlass = !prefs.panelGlass
                revision++
            }.takeIf { consoleOpen == Console.ALL && !usesSecondScreen && (com.pokedaisy.app.companion.OpensAs.of(prefs.opensAt(layoutLevel, layoutWhere).first) ?: com.pokedaisy.app.companion.OpensAs.fromAuto(autoPicks().opensAs)).side },
            SettingRow(tk("WHAT THIS PAGE DOESN'T SET FOLLOWS ALL GAMES."), null, enabled = false) {}
                .takeIf { consoleOpen != Console.ALL && consoleOpen != Console.N3DS && !usesSecondScreen },
        ).filter { companion } + listOfNotNull(
            groupTitle(tk("SCREENS")).takeIf { consoleOpen == Console.NDS || consoleOpen == Console.N3DS },
        ) + (if (consoleOpen == Console.NDS) listOfNotNull(
            bottomSwap,
            // DS games: the 3D at 2x to 8x the DS's own, drawn on the GPU (nds/pk_nds_gl.h); ORIGINAL keeps the CPU's,
            // pixel for pixel. N/A without OpenGL ES 3.2.
            dsGpu.let { gpu ->
                SettingRow(
                    tk("DS RESOLUTION"),
                    if (gpu) com.pokedaisy.app.companion.ui.dsResolutionHeldLabel(
                        prefs.dsResolution,
                        com.pokedaisy.app.companion.PowerProfiles.dsResolution(prefs.powerValues(com.pokedaisy.app.companion.PowerNow.active), prefs.dsResolution),
                    ) else tk("N/A"),
                    enabled = gpu,
                    labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DS_RESOLUTION),
                ) {
                    if (!gpu) return@SettingRow
                    val labels = com.pokedaisy.app.companion.ui.dsResolutionLabels()
                    selector = Selector(tk("DS RESOLUTION"), labels, com.pokedaisy.app.companion.ui.dsResolutionLabel(prefs.dsResolution)) {
                        prefs.dsResolution = labels.indexOf(it) + 1
                    }
                }
            }.takeIf { com.pokedaisy.app.companion.data.TelemetrySampler.NDS_SUPPORT && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.DS_RESOLUTION) },
            // DS games: the emulated CPU at twice the DS's clock, so a game's own slow frames go.
            SettingRow(
                tk("DS CPU BOOST"), onOff(prefs.dsCpuBoost), subtitle = "Fewer slowdowns in DS games",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DS_CPU_BOOST),
            ) {
                prefs.dsCpuBoost = !prefs.dsCpuBoost
                revision++
            }.takeIf { com.pokedaisy.app.companion.data.TelemetrySampler.NDS_SUPPORT && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.DS_CPU_BOOST) },
            // A DS game on one screen held sideways: where its two screens go (DsLayout), picked from miniatures.
            // AUTO until one is picked: the AUTO layout's, by the game and the screen ("AUTO: TOUCH IN WING").
            SettingRow(
                tk("DS LAYOUT"), autoLayoutName(prefs.dsLayoutId, dsNow(false).label), subtitle = "Where a DS game's two screens go",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.AUTO_SCREENS) ?: com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DS_WINGS),
            ) { layoutPickTv = false; dsLayoutPicker = true }.takeIf {
                com.pokedaisy.app.companion.data.TelemetrySampler.NDS_SUPPORT && !usesSecondScreen && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.DS_LAYOUT)
            },
            SettingRow(tk("FOLLOW AUTO AGAIN"), null, subtitle = tk("Let go of your own DS LAYOUT")) {
                prefs.setDsLayoutFor(false, null)
                revision++
            }.takeIf {
                prefs.dsLayoutId != com.pokedaisy.app.companion.LayoutScopes.AUTO &&
                    com.pokedaisy.app.companion.data.TelemetrySampler.NDS_SUPPORT && !usesSecondScreen && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.DS_LAYOUT)
            },
            SettingRow(tk("DS LAYOUT ON TV"), autoLayoutName(prefs.dsLayoutTvId, dsNow(true).label), subtitle = "Where a DS game's two screens go on a TV") {
                layoutPickTv = true
                dsLayoutPicker = true
            }.takeIf {
                prefs.docked != com.pokedaisy.app.companion.DockedSetting.OFF && com.pokedaisy.app.companion.data.TelemetrySampler.NDS_SUPPORT &&
                    screenRow(com.pokedaisy.app.companion.ScreenRows.Row.DS_LAYOUT)
            },
        ) else emptyList()) + (if (consoleOpen == Console.N3DS) listOfNotNull(
            // 3DS games: the 3D at 2x to 6x the 3DS's own (N3dsSession.resolution), from the next game opened.
            SettingRow(
                tk("3DS RESOLUTION"), com.pokedaisy.app.companion.ui.dsResolutionLabel(prefs.n3dsResolution), subtitle = "Shows in the next 3DS game you open",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.N3DS_RESOLUTION),
            ) {
                val labels = com.pokedaisy.app.companion.ui.n3dsResolutionLabels()
                selector = Selector(tk("3DS RESOLUTION"), labels, com.pokedaisy.app.companion.ui.dsResolutionLabel(prefs.n3dsResolution)) {
                    prefs.n3dsResolution = labels.indexOf(it) + 1
                }
            }.takeIf { FeatureFlags.n3dsInApk() && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.N3DS_RESOLUTION) },
            // Which build of Azahar runs 3DS games (companion.N3dsCore), only where there's a choice: AZAHAR RF needs an
            // Adreno GPU. From the next game opened.
            SettingRow(
                tk("3DS CORE"), prefs.n3dsCore.runs().label, subtitle = "AZAHAR RF is made for Adreno GPUs",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.N3DS_CORE),
            ) {
                val cores = com.pokedaisy.app.companion.N3dsCore.values().toList()
                selector = Selector(tk("3DS CORE"), cores.map { it.label }, prefs.n3dsCore.runs().label) { l ->
                    prefs.n3dsCore = cores.first { it.label == l }
                }
            }.takeIf { com.pokedaisy.app.companion.N3dsCore.rfRuns && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.N3DS_CORE) },
            bottomSwap,
            // A 3DS game on one screen: where its two screens go (n3ds.N3dsScreenLayout), the desktop's eight.
            SettingRow(
                tk("3DS LAYOUT"), autoLayoutName(prefs.n3dsLayoutId, n3dsNow(false).label), subtitle = "Where a 3DS game's two screens go",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.AUTO_SCREENS) ?: com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.N3DS_LAYOUT),
            ) { layoutPickTv = false; n3dsLayoutPicker = true }.takeIf { FeatureFlags.n3dsInApk() && !usesSecondScreen && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.N3DS_LAYOUT) },
            SettingRow(tk("FOLLOW AUTO AGAIN"), null, subtitle = tk("Let go of your own 3DS LAYOUT")) {
                prefs.setN3dsLayoutFor(false, null)
                revision++
            }.takeIf {
                prefs.n3dsLayoutId != com.pokedaisy.app.companion.LayoutScopes.AUTO &&
                    FeatureFlags.n3dsInApk() && !usesSecondScreen && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.N3DS_LAYOUT)
            },
            SettingRow(tk("3DS LAYOUT ON TV"), autoLayoutName(prefs.n3dsLayoutTvId, n3dsNow(true).label), subtitle = "Where a 3DS game's two screens go on a TV") {
                layoutPickTv = true
                n3dsLayoutPicker = true
            }.takeIf {
                prefs.docked != com.pokedaisy.app.companion.DockedSetting.OFF && FeatureFlags.n3dsInApk() &&
                    screenRow(com.pokedaisy.app.companion.ScreenRows.Row.N3DS_LAYOUT)
            },
            // ONE SCREEN's battle buttons in Sun, Moon, Ultra Sun and Ultra Moon (n3ds.N3dsUsumLook), a press steps on.
            SettingRow(
                tk("BATTLE BUTTON LOOK"), tk(prefs.n3dsButtonLook.label), subtitle = "Sun, Moon, Ultra Sun and Ultra Moon's battle buttons on ONE SCREEN",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BUTTON_LOOK),
            ) {
                prefs.n3dsButtonLook = prefs.n3dsButtonLook.next()
                revision++
            }.takeIf { FeatureFlags.n3dsInApk() && !usesSecondScreen },
        ) else emptyList()) + listOfNotNull(
            // TOUCH IN WING: a tap on its touch screen grows it over the game (the floating window) or beside it.
            SettingRow(
                tk("TOUCH GROWS"), if (prefs.dsTouchGrowsBeside) tk("BESIDE THE GAME") else tk("OVER THE GAME"),
                subtitle = "How a tap grows TOUCH IN WING's touch screen, DS and 3DS games alike",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DS_TOUCH_IN_WING),
            ) {
                prefs.dsTouchGrowsBeside = !prefs.dsTouchGrowsBeside
                revision++
            }.takeIf {
                consoleOpen == Console.NDS && !usesSecondScreen && dsNow(false) == com.pokedaisy.app.companion.DsLayout.TOUCH_IN_WING ||
                    consoleOpen == Console.N3DS && !usesSecondScreen && n3dsNow(false) == com.pokedaisy.app.n3ds.N3dsScreenLayout.TOUCH_IN_WING
            },
            // ONE SCREEN: the game's menu buttons at the right edge while walking (EmulatorEngine.dsEdge).
            SettingRow(
                tk("MENU AT THE EDGE"), onOff(prefs.dsEdgeMenu),
                subtitle = "ONE SCREEN keeps the game's menu buttons at the right edge while you walk",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DS_EDGE_MENU),
            ) {
                prefs.dsEdgeMenu = !prefs.dsEdgeMenu
                revision++
            }.takeIf { consoleOpen == Console.NDS && !usesSecondScreen && dsNow(false) == com.pokedaisy.app.companion.DsLayout.ONE_SCREEN },
        )
    }

    /** Opens BY CONSOLE's page for [c], LAYOUT FOR's level at its console. */
    private fun openConsole(c: Console) {
        consoleOpen = c
        layoutFor = when (c) {
            Console.GBA -> com.pokedaisy.app.companion.LayoutScopes.profileOf(com.pokedaisy.app.companion.ScreenRows.Kind.GBA)
            Console.GB -> com.pokedaisy.app.companion.LayoutScopes.profileOf(com.pokedaisy.app.companion.ScreenRows.Kind.GB)
            Console.NDS -> com.pokedaisy.app.companion.LayoutScopes.profileOf(com.pokedaisy.app.companion.ScreenRows.Kind.NDS)
            else -> null
        }
        screen = Screen.CONSOLE
    }

    /** Like the companion's SETTINGS tab: `LABEL  VALUE` rows; on/off rows
     * flip on tap, multi-choice rows open a pick-one list, the rest open
     * their own page. */
    /** SETTINGS' own rows (HOME): group titles, then their settings; the pixel page and the looks' two panes draw them. */
    private fun homeRows(): List<SettingRow> {
        val rateLabels = RATES.map(::rateLabel)
        // The themes on offer today: the limited-time ones only in their dates.
        val themes = com.pokedaisy.app.companion.ui.theme.availableThemes()
        fun onOff(on: Boolean) = if (on) tk("ON") else tk("OFF")
        // The same groups and order as the bottom screen's SETTINGS where they overlap.
        return listOfNotNull(
            groupTitle(tk("FF / SPEED")),
            SettingRow(tk("FF SPEED"), rateLabel(prefs.ffMaxSpeed)) {
                selector = Selector(tk("FF SPEED"), rateLabels, rateLabel(prefs.ffMaxSpeed)) {
                    prefs.ffMaxSpeed = RATES[rateLabels.indexOf(it)]
                }
            },
            // The pace with FF off, for every game without a pick of its own (a game's own GAME SPEED, in its settings, wins).
            SettingRow(tk("GAME SPEED"), com.pokedaisy.app.companion.ui.speedLabel(EmulatorEngine.SPEED_STEPS[prefs.defaultSpeedIndex.coerceIn(0, EmulatorEngine.SPEED_STEPS.size - 1)]),
                       subtitle = "The pace with FF off, for games without their own") {
                val steps = EmulatorEngine.SPEED_STEPS.sorted()
                val labels = steps.map { com.pokedaisy.app.companion.ui.speedLabel(it) }
                val cur = EmulatorEngine.SPEED_STEPS[prefs.defaultSpeedIndex.coerceIn(0, EmulatorEngine.SPEED_STEPS.size - 1)]
                selector = Selector(tk("GAME SPEED"), labels, com.pokedaisy.app.companion.ui.speedLabel(cur)) {
                    val pick = steps[labels.indexOf(it)]
                    prefs.defaultSpeedIndex = EmulatorEngine.SPEED_STEPS.indexOfFirst { s -> s == pick }.coerceAtLeast(0)
                }
            },
            // Keeps the last ~20 s; the REWIND HOLD hotkey plays them backwards.
            SettingRow(tk("REWIND"), if (prefs.rewind) tk("ON") else tk("OFF")) { prefs.rewind = !prefs.rewind; revision++ },
            // FF MODE and FF MUSIC: set once and rarely touched, on their own page (the companion's has SCENE SPEEDS too).
            SettingRow(tk("SPEED OPTIONS"), null, subtitle = "FF mode and FF music", opensPage = true) { screen = Screen.SPEED },
            groupTitle(tk("SOUND")),
            // The game's loudness under the device's own volume (100% = the device's); MUTE GAME keeps it for after.
            SettingRow(tk("GAME VOLUME"), com.pokedaisy.app.companion.ui.gameVolumeLabel(prefs.gameVolume),
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.GAME_VOLUME),
                       slider = com.pokedaisy.app.companion.ui.gameVolumeSlider(prefs.gameVolume, ::setGameVolume)) {
                // A tap opens it in a pop-up with a bigger bar (the user's call).
                selector = Selector(tk("GAME VOLUME"), emptyList(), "", slider = {
                    com.pokedaisy.app.companion.ui.gameVolumeLabel(prefs.gameVolume) to
                        com.pokedaisy.app.companion.ui.gameVolumeSlider(prefs.gameVolume, ::setGameVolume)
                }) {}
            },
            SettingRow(tk("MUTE GAME"), onOff(prefs.gameMuted),
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.MUTE_BUTTON)
                           ?: com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.GAME_VOLUME)) {
                prefs.gameMuted = !prefs.gameMuted
                GameVolume.load(prefs)
                revision++
            },
            // Equalizer apps and the like on the game's sound (AudioEffects): the game's tracks take it at their next start.
            SettingRow(tk("AUDIO EFFECTS"), onOff(prefs.audioEffects),
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.AUDIO_EFFECTS),
                       subtitle = "For equalizer apps, on the next start") {
                prefs.audioEffects = !prefs.audioEffects
                revision++
            },
            groupTitle(tk("SCREEN")),
            // The game at 3:2, stretched to fill the screen, or WIDE (more of the map, BETA); picked by preview.
            // AUTO until one is picked: EXPAND where the AUTO layout picks it ("AUTO: EXPAND").
            SettingRow(tk("ASPECT"), com.pokedaisy.app.companion.ui.autoName(aspectLabel(aspectNow()).takeIf { prefs.gameAspectPick != null }, aspectLabel(aspectNow())),
                       badge = tk("BETA").takeIf { aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE }, subtitle = "Original shape, stretched, or more of the map",
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.AUTO_SCREENS)) { aspectPicker = true },
            SettingRow(tk("FOLLOW AUTO AGAIN"), null, subtitle = tk("Let go of your own ASPECT")) {
                prefs.gameAspectPick = null
                revision++
            }.takeIf { prefs.gameAspectPick != null },
            // EXPAND only: whether a conversation, sign, menu or picture over the field pulls the zoom in (battles always do).
            SettingRow(tk("AUTO ZOOM IN"), onOff(prefs.expandZoomOnText)) {
                prefs.expandZoomOnText = !prefs.expandZoomOnText
                revision++
            }.takeIf { aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE },
            // EXPAND only, GBA games: zoomed out, the game's START menu at the screen's edge, bigger.
            SettingRow(
                tk("MENU ON THE SIDE"), onOff(prefs.expandSideMenu), subtitle = "Zoomed out, the game's menus sit at the edges",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SIDE_MENU),
            ) {
                prefs.expandSideMenu = !prefs.expandSideMenu
                revision++
            }.takeIf { aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE },
            // EXPAND only: the right stick moves the view.
            SettingRow(
                tk("LOOK AROUND"), onOff(prefs.lookAround), subtitle = "The right stick moves the view",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.LOOK_AROUND),
            ) {
                prefs.lookAround = !prefs.lookAround
                revision++
            }.takeIf { aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE },
            // DOCKED (the desktop's SCREEN row): playing on a TV or monitor with a controller. AUTO says what it would
            // decide for a game started now: the game on a TV (swapped onto one, or this device a TV box) and a pad.
            SettingRow(
                tk("DOCKED"), com.pokedaisy.app.companion.Docked.rowValue(prefs.docked, dockedForGame()),
                subtitle = "On a TV with a controller",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DOCKED),
            ) {
                val all = com.pokedaisy.app.companion.DockedSetting.entries
                selector = Selector(tk("DOCKED"), all.map { it.label }, prefs.docked.label, detail = { l -> all.first { it.label == l }.subtitle }) { l ->
                    prefs.docked = all.first { it.label == l }
                }
            },
            // While docked: the companion's own size, and each console's own layout, so the TV and the handheld each keep
            // their pick. Shown unless DOCKED is OFF, so the TV's picks can be set before a game is on it.
            SettingRow(tk("UI SIZE ON TV"), prefs.uiSizeTv.label, subtitle = "The companion's size on a TV") {
                val sizes = com.pokedaisy.app.companion.UiSizeTv.entries
                selector = Selector(tk("UI SIZE ON TV"), sizes.map { it.label }, prefs.uiSizeTv.label, detail = { l -> sizes.first { it.label == l }.subtitle }) { l ->
                    prefs.uiSizeTv = sizes.first { it.label == l }
                    com.pokedaisy.app.companion.Docked.uiSizeTv = prefs.uiSizeTv
                }
            }.takeIf { prefs.docked != com.pokedaisy.app.companion.DockedSetting.OFF },
            // The party, a minimap, the balls and BAG / WILD over the game on the field: its own page (layout, look, size, parts).
            SettingRow(tk("HUD"), onOff(prefs.fieldHud), labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.HUD), opensPage = true, subtitle = "Party, minimap and bag over the game") { screen = Screen.FIELD_HUD },
            // One screen: FIGHT, POKéMON and RUN in the room beside a battle (BattleButtons).
            SettingRow(
                tk("BATTLE BUTTONS"), onOff(prefs.battleButtons), subtitle = "FIGHT, POKéMON and RUN beside a battle",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BATTLE_BUTTONS),
            ) {
                prefs.battleButtons = !prefs.battleButtons
                revision++
            }.takeIf { !usesSecondScreen },
            // STATUS BAR, SHADERS, OVERLAY (and an upright phone's COMPANION): on their own page.
            SettingRow(tk("DISPLAY OPTIONS"), null, subtitle = "Status bar, shaders, overlay", opensPage = true) { screen = Screen.DISPLAY },
            // The wings' width against the game's size (BATTLE WINGS, WINGS).
            SettingRow(
                tk("WING ROOM"), prefs.wingRoom.label, subtitle = "How wide the wings are beside the game",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.WING_ROOM)
                    ?: com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.COMPANION_VIEWS),
            ) {
                prefs.wingRoom = prefs.wingRoom.next()
                revision++
            }.takeIf {
                !usesSecondScreen && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.WING_ROOM) && (
                    com.pokedaisy.app.companion.Battle.of(
                        prefs.battleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, layoutLevel, layoutWhere).first, com.pokedaisy.app.companion.Battle.of(autoPicks().battle.id),
                    ) == com.pokedaisy.app.companion.Battle.WINGS ||
                        com.pokedaisy.app.companion.Overworld.of(
                            prefs.overworldAt(com.pokedaisy.app.companion.LayoutScopes.Key.OVERWORLD, layoutLevel, layoutWhere).first,
                            com.pokedaisy.app.companion.Overworld.of(autoPicks().overworld.id),
                        ) == com.pokedaisy.app.companion.Overworld.WINGS ||
                        (com.pokedaisy.app.companion.data.TelemetrySampler.NDS_SUPPORT && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.DS_LAYOUT) &&
                            dsNow(false).usesWingRoom)
                    )
            },
            // A foldable half open: the game on one side of the hinge, the companion on the other (once the device has
            // shown a hinge).
            SettingRow(
                tk("FOLD LAYOUT"), onOff(prefs.foldLayout),
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.FOLD_LAYOUT),
                subtitle = "Half open: the game on one side of the fold",
            ) {
                prefs.foldLayout = !prefs.foldLayout
                revision++
            }.takeIf { prefs.foldSeen && !usesSecondScreen },
            // The white tab at the screen's right edge that opens it (BACK and the HUD's COMPANION still do).
            SettingRow(
                tk("COMPANION BUTTON"), onOff(prefs.companionTab),
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.COMPANION_TAB),
                subtitle = "The tab at the right edge that opens it",
            ) {
                prefs.companionTab = !prefs.companionTab
                revision++
            }.takeIf { !usesSecondScreen },
            // Game and companion trade screens; the game picks it up on resume.
            SettingRow(tk("SWAP SCREENS"), onOff(Screens.swapped(this, prefs))) {
                Screens.setSwapped(this, prefs, !Screens.swapped(this, prefs))
                revision++
            }.takeIf { usesSecondScreen },
            // Two screens played on one: the second is free for other apps, the companion opens over the game.
            SettingRow(
                tk("SINGLE SCREEN"), onOff(prefs.singleScreen), subtitle = "Second screen free; companion over the game",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SINGLE_SCREEN),
            ) {
                prefs.singleScreen = !prefs.singleScreen
                revision++
            }.takeIf { hasSecondScreen },
            // Changes the colors immediately, everywhere - the companion screen too.
            SettingRow(
                tk("THEME"), AppColors.theme.label,
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.THEMES) ?: com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.ROPE_LOOKS),
            ) {
                selector = Selector(
                    tk("THEME"), themes.map { it.label }, AppColors.theme.label,
                    badge = { l -> tk("LIMITED").takeIf { themes.firstOrNull { it.label == l }?.season != null } },
                ) { l -> themes.firstOrNull { it.label == l }?.let { com.pokedaisy.app.companion.ui.theme.pickTheme(this@SettingsActivity, it) } }
            },
            // CUSTOMIZE: the look, one question a page (the desktop's walk-through).
            SettingRow(
                tk("CUSTOMIZE"), null, opensPage = true, subtitle = "Set up how Ropeaway looks, one step at a time",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.CUSTOMIZE),
                keywords = "personalize personalise make it yours wizard walkthrough look setup",
            ) { startCustomize() },
            // MY LOOK: the player's own pictures and themes, as on the desktop.
            SettingRow(
                tk("MY LOOK"), null, opensPage = true, subtitle = "Your own pictures and themes",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.MY_LOOK),
                keywords = "wallpaper background picture custom theme own colour color",
            ) { screen = Screen.MY_LOOK },
            // OFF / ON / AUTO (the device's), cycled on a tap so each look shows at once: both screens switch together.
            SettingRow(tk("DARK MODE"), DarkMode.setting.label) {
                DarkMode.set(this@SettingsActivity, DarkMode.setting.next())
                revision++
            },
            // How Home's shelves show a game: its box art, or its console's cartridge with the art as the label.
            SettingRow(
                tk("SHELF LOOK"), if (prefs.homeCarts) tk("CARTRIDGES") else tk("COVERS"),
                subtitle = "Home's shelves as box art or as cartridges",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SHELF_LOOK),
            ) {
                prefs.homeCarts = !prefs.homeCarts
                revision++
            },
            // The home screen, menus and settings bigger or smaller (the desktop's MENU SCALE), worn at once.
            SettingRow(
                tk("MENU SCALE"), "${prefs.menuScale}%", subtitle = "Make the home screen and menus bigger or smaller",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.MENU_SCALE),
            ) {
                val choices = com.pokedaisy.app.companion.ui.look.RopeScale.CHOICES
                selector = Selector(tk("MENU SCALE"), choices.map { "$it%" }, "${prefs.menuScale}%") { l ->
                    l.removeSuffix("%").toIntOrNull()?.let {
                        prefs.menuScale = it
                        com.pokedaisy.app.companion.ui.look.RopeScale.set(it)
                    }
                    revision++
                }
            },
            // The companion's letters: the pixel font, or CLEAN (Atkinson Hyperlegible), easier to read (the desktop's
            // MY LOOK > FONT TYPE).
            SettingRow(
                tk("FONT TYPE"), if (prefs.companionFontClean) tk("CLEAN") else tk("PIXEL"),
                subtitle = "The companion's letters: PIXEL, or CLEAN to read more easily",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.CLEAN_FONT),
            ) {
                prefs.companionFontClean = !prefs.companionFontClean
                com.pokedaisy.app.companion.ui.theme.CompanionFont.clean = prefs.companionFontClean
                revision++
            },
            // The game's frames per second and the app's CPU share, in the game's corner.
            SettingRow(tk("FPS / CPU"), onOff(prefs.showPerformance), subtitle = "Speed and CPU use in the game's corner") {
                prefs.showPerformance = !prefs.showPerformance
                revision++
            },
            // BY CONSOLE: a page each (the desktop's), ALL GAMES' layout and each console's own with its screen rows.
            groupTitle(tk("BY CONSOLE")),
            SettingRow(tk("ALL GAMES"), tk("GLOBAL"), opensPage = true, subtitle = "Battle and companion layout for every game",
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BY_CONSOLE)) { openConsole(Console.ALL) }
                .takeIf { !usesSecondScreen },
            SettingRow(tk("GAME BOY ADVANCE"), null, opensPage = true, subtitle = "Its own layout over ALL GAMES'",
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BY_CONSOLE)) { openConsole(Console.GBA) }
                .takeIf { !usesSecondScreen && com.pokedaisy.app.companion.LayoutScopes.profileOf(com.pokedaisy.app.companion.ScreenRows.Kind.GBA) in layoutProfiles },
            SettingRow(tk("GAME BOY AND COLOR"), null, opensPage = true, subtitle = "Its own layout over ALL GAMES'",
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BY_CONSOLE)) { openConsole(Console.GB) }
                .takeIf { !usesSecondScreen && com.pokedaisy.app.companion.LayoutScopes.profileOf(com.pokedaisy.app.companion.ScreenRows.Kind.GB) in layoutProfiles },
            SettingRow(tk("DS"), null, opensPage = true, subtitle = "Layout, resolution, CPU boost, touch screen",
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BY_CONSOLE)) { openConsole(Console.NDS) }
                .takeIf { com.pokedaisy.app.companion.data.TelemetrySampler.NDS_SUPPORT && (libraryKinds.isEmpty() || com.pokedaisy.app.companion.ScreenRows.Kind.NDS in libraryKinds) },
            SettingRow(tk("3DS"), null, opensPage = true, subtitle = "Resolution, and where the two screens go",
                       labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.BY_CONSOLE)) { openConsole(Console.N3DS) }
                .takeIf { FeatureFlags.n3dsInApk() && screenRow(com.pokedaisy.app.companion.ScreenRows.Row.N3DS_LAYOUT) },
            groupTitle(tk("LIBRARY")),
            // On: a game opens where it was left. Off: at its title screen, from the save.
            SettingRow(tk("RESUME GAMES"), onOff(prefs.autoResume), subtitle = "Open a game right where you left it") {
                prefs.autoResume = !prefs.autoResume
                revision++
            },
            // The library's names: the game's own, or the file's.
            SettingRow(
                tk("GAME NAMES"), if (prefs.libraryFileNames) tk("FILE NAME") else tk("GAME TITLE"), subtitle = "How the library names your games",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.GAME_NAMES),
            ) {
                prefs.libraryFileNames = !prefs.libraryFileNames
                revision++
            },
            // Leaves out what the companion can't read; the games stay in their folders.
            SettingRow(
                tk("SUPPORTED ONLY"), onOff(prefs.librarySupportedOnly), subtitle = "Hide games the companion can't read",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SUPPORTED_ONLY),
            ) {
                prefs.librarySupportedOnly = !prefs.librarySupportedOnly
                revision++
            },
            // Which systems' games Home lists: GBA, DS, 3DS..., the Android games, the PC's and GeForce NOW's.
            SettingRow(
                tk("SYSTEMS ON HOME"), LibrarySystems.count(LibrarySystems.off(prefs.librarySystemsOff, prefs.androidGames)) ?: tk("ALL"),
                subtitle = "Pick which systems' games show", opensPage = true,
                keywords = "console platform emulator hide android apps filter gba ds 3ds switch",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.LIBRARY_SYSTEMS),
            ) { screen = Screen.SYSTEMS },
            // The device's installed games (Android marks them so) as tiles on Home, each opened in its own app.
            SettingRow(
                tk("ANDROID GAMES"), onOff(prefs.androidGames), subtitle = "Your installed games on Home, opened in their own app",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.ANDROID_GAMES),
            ) {
                prefs.androidGames = !prefs.androidGames
                revision++
            },
            // Ropeaway as Android's home screen: Home comes up with the home button, and game shortcuts other apps make
            // (GeForce NOW, Artemis) land on it as tiles. Turning it on opens Android's page for picking the home app.
            SettingRow(
                tk("HOME SCREEN MODE"), onOff(AndroidGames.homeModeOn(this)), subtitle = "Home as your home screen, with shortcuts from other apps",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.HOME_SCREEN_MODE),
            ) {
                val on = !AndroidGames.homeModeOn(this)
                AndroidGames.setHomeMode(this, on)
                if (on) runCatching { startActivity(AndroidGames.homeSettings()) }
                revision++
            },
            // Two screens: the game list on one, the game you're on (its media) on the other. X swaps them.
            SettingRow(tk("DUAL-SCREEN LAUNCHER"), onOff(prefs.dualScreenLauncher), subtitle = "Game list on one screen, its art on the other") {
                prefs.dualScreenLauncher = !prefs.dualScreenLauncher
                revision++
            }.takeIf { hasSecondScreen },
            SettingRow(tk("COVER ART"), onOff(prefs.steamGridDbApiKey != null || prefs.raWebApiKey != null), opensPage = true, subtitle = "Box art from RetroAchievements and SteamGridDB") { screen = Screen.COVER_ART },
            // Every game's media (box art, screenshots, logos, videos, facts): first for covers, and the launcher's other screen.
            SettingRow("ScreenScraper", prefs.screenScraperAccount?.user?.uppercase() ?: tk("OFF"), opensPage = true) {
                ssLogin.refresh(prefs) { r -> runOnUiThread { r() } }
                screen = Screen.SCREENSCRAPER
            }.takeIf { ScreenScraperClient.enabled },
            SettingRow(tk("FOLDERS"), null, opensPage = true, subtitle = "Where ROMs, saves and states live", labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.ROMS_FOLDERS)) { screen = Screen.FOLDERS },
            SettingRow(tk("HIDDEN GAMES"), RomFolder.hiddenRoms(this@SettingsActivity, prefs).size.takeIf { it > 0 }?.toString() ?: tk("NONE"), opensPage = true) { screen = Screen.HIDDEN },
            // A game's GameShark / Action Replay / CodeBreaker codes, on their own page.
            SettingRow(tk("CHEATS"), onOff(prefs.cheatsEnabled), opensPage = true) { screen = Screen.CHEATS },
            // The tools (PATCH A ROM, LINK PLAY, SAVE EDITOR, TRADE SAVES) are the library's TOOLS tab, not rows here (the user's
            // call, 2026-11-03: they have a tab of their own).
            groupTitle(tk("ONLINE")),
            // Signed in = on; the account's name, else OFF.
            SettingRow(
                "RetroAchievements", prefs.raUsername?.uppercase() ?: tk("OFF"), labelBadge = tk("BETA"),
                labelIcon = { GoldTrophy() }, opensPage = true,
            ) { screen = Screen.ACHIEVEMENTS },
            *coopRows().toTypedArray(),
            groupTitle(tk("CONTROLS")),
            SettingRow(tk("GAME BUTTONS"), null, subtitle = "Key bindings: which button presses A, B, START...", opensPage = true) { screen = Screen.CONTROLS },
            SettingRow(tk("HOTKEYS"), onOff(prefs.hotkeysEnabled), opensPage = true, subtitle = "Button combos for states, FF and more", labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.HOTKEY_COMBOS)) { screen = Screen.HOTKEYS },
            SettingRow(tk("QUICK MENU"), null, subtitle = "Actions on a held button", labelBadge = com.pokedaisy.app.companion.ui.quickMenuBadge(), opensPage = true) { screen = Screen.QUICK_MENU },
            // Controllers buzz as a battle starts, harder for a shiny foe (Rumble.kt); turned on, a taste of it.
            SettingRow(tk("RUMBLE"), onOff(prefs.rumble), subtitle = "Your controller buzzes when a battle starts",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.RUMBLE)) {
                prefs.rumble = !prefs.rumble
                if (prefs.rumble) Rumble.battle(this@SettingsActivity)
                revision++
            },
            // The on-screen buttons: when they show, layouts, size, extras, EDIT LAYOUT; the game picks it up on resume.
            SettingRow(tk("TOUCH CONTROLS"), prefs.touchControlsStyle.show.label, labelBadge = com.pokedaisy.app.companion.ui.touchControlsBadge(), opensPage = true, subtitle = "The on-screen buttons: layout, look, skins") { screen = Screen.TOUCH },
            groupTitle(tk("APP")),
            // Tap: look for a newer release on GitHub now.
            SettingRow(tk("VERSION"), if (updates.checking) tk("CHECKING…") else BuildConfig.VERSION_NAME) { updates.check(manual = true) },
            // Back to the library, which opens the first-time setup again.
            SettingRow(tk("RUN SETUP"), null, subtitle = "First-time setup again: folders, buttons, art") { prefs.setupRequested = true; finish() },
            // A check of everything a new setup trips on, with fixes and a report to paste for help (SetupDoctor).
            SettingRow(
                tk("SETUP DOCTOR"), null, subtitle = "Checks folders, saves, controllers and games", opensPage = true,
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SETUP_DOCTOR),
            ) { doctorSaid = null; screen = Screen.DOCTOR },
            // A bug report to paste: the version, the last game, the settings and the last steps (BugReport).
            SettingRow(
                tk("REPORT A BUG"), null, subtitle = "Copies what a bug report needs", opensPage = true,
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.REPORT_BUG),
            ) { bugSaid = null; screen = Screen.BUG },
            // Opt-in crash reports (CrashReports.kt); only in builds that can send them.
            SettingRow(tk("CRASH REPORTS"), onOff(prefs.crashReportsEnabled)) {
                CrashReports.setEnabled(prefs, !prefs.crashReportsEnabled)
                revision++
            }.takeIf { CrashReports.available },
            // A card now and then about a feature the player hasn't found (FeatureTips), in game.
            com.pokedaisy.app.companion.ui.tipsRow(prefs.tips) { on ->
                prefs.tips = on
                com.pokedaisy.app.companion.FeatureTips.scheduler?.enabled = on
                revision++
            },
            // POWER PROFILE (AUTO, PLUGGED, BATTERY, DOCKED) and EDIT PROFILES, as in the companion's SETTINGS.
            *com.pokedaisy.app.companion.ui.powerProfileRows(
                prefs.powerSetting, com.pokedaisy.app.companion.PowerNow.active,
                pick = {
                    selector = Selector(
                        tk("POWER PROFILE"), com.pokedaisy.app.companion.ui.powerSettingLabels(), prefs.powerSetting.label,
                        detail = { com.pokedaisy.app.companion.ui.powerSettingDetail(it) },
                    ) { l ->
                        com.pokedaisy.app.companion.ui.powerSettingOf(l)?.let {
                            prefs.powerSetting = it
                            com.pokedaisy.app.companion.PowerNow.setting = it
                        }
                    }
                },
                edit = { screen = Screen.POWER },
            ).toTypedArray(),
            // DATA PACKS: signed game data for hacks this version doesn't know (DataPacks), used from the next start.
            SettingRow(
                tk("DATA PACKS"),
                if (!prefs.dataPacks) tk("OFF")
                else com.pokedaisy.app.companion.data.DataPacks.active?.let { tr("ON, {0} GAMES", it.roms.size) } ?: tk("ON"),
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DATA_PACKS),
                subtitle = "Game data for new hacks, without an app update",
            ) {
                prefs.dataPacks = !prefs.dataPacks
                com.pokedaisy.app.companion.data.DataPacks.fetchIfDue(filesDir, prefs.dataPacks, force = true)
                Toast.makeText(this, tk(if (prefs.dataPacks) "DATA PACKS ON: USED FROM THE NEXT START" else "DATA PACKS OFF FROM THE NEXT START"), Toast.LENGTH_SHORT).show()
                revision++
            },
            // The GPL's notices and every bundled component's license.
            SettingRow(tk("LICENSES"), null, opensPage = true) { screen = Screen.LICENSES },
            // AUTO: the ROM's language in game, the device's here. Applies at once, both screens.
            SettingRow("LANGUAGE", L10n.settingLabel(prefs.appLanguage)) {
                val opts = L10n.options
                selector = Selector("LANGUAGE", opts.map { it.second }, opts.first { it.first == prefs.appLanguage }.second) { l ->
                    prefs.appLanguage = opts.first { it.second == l }.first
                    L10n.apply(prefs.appLanguage, null)
                }
            },
            // PokeDaisy's Discord server in the browser (or the Discord app).
            SettingRow(
                "DISCORD", null,
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DISCORD), labelIcon = { DiscordMark() },
            ) { openUrl(Discord.URL) },
            // The manual (docs/manual, served by the website), readable offline once fetched.
            SettingRow(tk("HELP"), null, opensPage = true) { screen = Screen.HELP },
        )
    }

    @Composable
    @OptIn(androidx.compose.ui.ExperimentalComposeUiApi::class) // Key.ButtonB / the keyboard controller, on older Compose
    private fun HomeScreen(m: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        LaunchedEffect(revision) { if (FeatureFlags.coop(this@SettingsActivity)) coop.loadPairs() }
        val rows = homeRows()
        // Search: every row whose name, value or keywords (SETTING_KEYWORDS: "rebind", "keybinds"...) match.
        val shown = filterRows(rows, searchQuery)
        // D-pad focus starts on the first setting (it used to land on the search box first), once per visit to Settings;
        // B / BACK in the search box comes back there too.
        val firstRow = remember { androidx.compose.ui.focus.FocusRequester() }
        androidx.compose.runtime.DisposableEffect(firstRow) {
            homeFirstRow = firstRow
            onDispose { if (homeFirstRow === firstRow) homeFirstRow = null; homeHasFocus = false }
        }
        // Once the window has the focus (asked before, it went nowhere). A new window starts in touch mode, where
        // nothing takes the focus and the first D-pad press only leaves touch mode: switch to keys first.
        val windowFocused = androidx.compose.ui.platform.LocalWindowInfo.current.isWindowFocused
        val inputMode = androidx.compose.ui.platform.LocalInputModeManager.current
        LaunchedEffect(windowFocused) {
            if (homeFocused || !windowFocused) return@LaunchedEffect
            androidx.compose.runtime.withFrameNanos { }
            inputMode.requestInputMode(androidx.compose.ui.input.InputMode.Keyboard)
            if (runCatching { firstRow.requestFocus() }.isSuccess) homeFocused = true
        }
        val keyboard = androidx.compose.ui.platform.LocalSoftwareKeyboardController.current
        Column(Modifier.fillMaxSize().onFocusChanged { homeHasFocus = it.hasFocus }) {
            OptionTextField(
                searchQuery, { searchQuery = it }, m,
                Modifier.fillMaxWidth().onPreviewKeyEvent { e ->
                    val back = e.key == androidx.compose.ui.input.key.Key.Back || e.key == androidx.compose.ui.input.key.Key.ButtonB
                    if (!back) return@onPreviewKeyEvent false
                    if (e.type == androidx.compose.ui.input.key.KeyEventType.KeyDown) {
                        keyboard?.hide()
                        runCatching { firstRow.requestFocus() }
                    }
                    true
                },
                placeholder = tr("SEARCH SETTINGS (e.g. KEY BINDINGS)"),
                leadingIcon = PixelIcons.search,
            )
            Spacer(Modifier.height(m.u * 4))
            RailedWindow(m, Modifier.fillMaxWidth().weight(1f), rail = shown.isNotEmpty()) {
                if (shown.isEmpty()) {
                    GbaText(
                        tr("NOTHING MATCHES \"{0}\"", searchQuery.trim()), OptionColors.muted, OptionColors.mutedShadow, m,
                        modifier = Modifier.padding(horizontal = m.u * 8, vertical = m.u * 4),
                    )
                } else if (searchQuery.isBlank()) {
                    GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() }, scroll = homeScroll, firstRowFocus = firstRow, groupTabs = true)
                } else {
                    GroupedRows(shown, m, cursor = -1, onClick = { shown[it].onClick() }, firstRowFocus = firstRow)
                }
            }
            Spacer(Modifier.height(m.u * 4))
            AboutFooter(m)
        }
    }

    /** SHADERS' rows (the pixel page and the looks' page). */
    private val smoothingAvailable by lazy { GlCaps.gles3(this) }

    private fun shaderRows(): List<SettingRow> {
        return listOf(
            // NONE / LCD grid / LCD PAPER / SCANLINES / CRT.
            // Each tap steps to the next filter, like the companion's.
            SettingRow(tk("FILTER"), prefs.screenFilter.label) {
                prefs.screenFilter = prefs.screenFilter.next()
                revision++
            },
            // SOFT / MEDIUM / STRONG, cycling too; greyed out for a filter with no grid.
            SettingRow(tk("GRID"), prefs.gridStrength.label, enabled = prefs.screenFilter.hasGrid) {
                if (prefs.screenFilter.hasGrid) {
                    prefs.gridStrength = prefs.gridStrength.next()
                    revision++
                }
            },
            // OFF / xBRZ / xBR / SCALEFX, cycling too: smooths the game's edges before FILTER (the game only).
            SettingRow(tk("SMOOTHING"), if (smoothingAvailable) prefs.smoothing.label else tk("N/A"), enabled = smoothingAvailable) {
                if (smoothingAvailable) {
                    prefs.smoothing = prefs.smoothing.next()
                    revision++
                }
            },
            // COLORS, as on the desktop: ORIGINAL, the GBA's own LCD (HANDHELD), OLED, the backlit SP, VBA; stacks with any filter.
            SettingRow(
                tk("COLORS"), tk(com.pokedaisy.app.companion.ScreenColors.name(prefs.screenColors)),
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SCREEN_COLORS),
            ) {
                prefs.screenColors = com.pokedaisy.app.companion.ScreenColors.next(prefs.screenColors)
                revision++
            },
            // The GBA's screen with no light of its own: white shows its backing, dark pixels cast a shadow; stacks too.
            SettingRow(
                tk("UNLIT SCREEN"), if (prefs.unlitScreen) tk("ON") else tk("OFF"),
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.UNLIT_SCREEN),
            ) {
                prefs.unlitScreen = !prefs.unlitScreen
                revision++
            },
            // FILTER and GBA COLORS over the companion too (and the status bar).
            SettingRow(tk("ON COMPANION"), if (prefs.companionShaders) tk("ON") else tk("OFF")) {
                prefs.companionShaders = !prefs.companionShaders
                revision++
            },
        )
    }

    /** SHADERS: what the game is drawn through, like the companion's page; the game picks it up on resume. */
    @Composable
    private fun ShadersScreen(m: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val rows = shaderRows()
        Column(Modifier.fillMaxWidth()) {
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() })
            }
        }
    }

    /** FIELD HUD's rows (the pixel page and the looks'). */
    private fun hudRows(): List<SettingRow> = com.pokedaisy.app.companion.ui.fieldHudRows(
        prefs.fieldHud, prefs.fieldHudStyle,
        setOn = { prefs.fieldHud = it; revision++ },
        setStyle = { prefs.fieldHudStyle = it; revision++ },
    )

    /** QUICK MENU's rows (the pixel page and the looks'). */
    private fun quickRows(): List<SettingRow> {
        val binding = Hotkeys.load(filesRoot).rawBindings[Hotkeys.Action.QUICK_MENU].orEmpty()
        return com.pokedaisy.app.companion.ui.quickMenuRows(
            prefs.quickMenuActions, binding.joinToString(", ") { it.replace("BUTTON_", "").replace('_', ' ') }, prefs.quickMenuStyle, prefs.quickMenuLabels,
            setShown = { prefs.quickMenuActions = it; revision++ },
            setStyle = { prefs.quickMenuStyle = it; revision++ },
            setLabels = { prefs.quickMenuLabels = it; revision++ },
            onHotkey = { screen = Screen.HOTKEYS },
            hold = prefs.quickMenuHold, setHold = { prefs.quickMenuHold = it; revision++ },
        )
    }

    /** FIELD HUD: the HUD over the overworld, like the companion's page; the game picks it up on resume. */
    @Composable
    private fun FieldHudScreen(m: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val rows = hudRows()
        Column(Modifier.fillMaxWidth()) {
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() })
            }
        }
    }

    /**
     * TOUCH CONTROLS: the companion's page (the preview, the rows); EDIT LAYOUT here moves the buttons over a stand-in of
     * the game's screen laid out for the way the phone is held now. The game picks it all up on resume.
     */
    private fun touchRows(): List<SettingRow> {
        val style = prefs.touchControlsStyle
        val skins = skinStore.list()
        return com.pokedaisy.app.companion.ui.touchControlsRows(
            style, set = { prefs.touchControlsStyle = it; revision++ },
            onEdit = { touchEditing = true },
            underGame = prefs.portraitCompanionUnderGame.takeIf { !usesSecondScreen },
            setUnderGame = { prefs.portraitCompanionUnderGame = it; revision++ },
            expand = aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE, touchShown = touchWouldShow(style),
            skins = skins, skinUi = touchSkinUi, onImportSkin = { pickSkin.launch(arrayOf("*/*")) },
            feel = { TouchHaptics.buzz(this, it) },
        )
    }

    /** TOUCH CONTROLS' live preview in the look's side card: this screen's layout with the controls, UPRIGHT /
     * SIDEWAYS under it, as the pixel page's. */
    @Composable
    private fun LookTouchPreview(t: com.pokedaisy.app.companion.ui.look.LookTheme) {
        val style = prefs.touchControlsStyle
        val skins = remember(revision) { skinStore.list() }
        val stage = touchStage(androidx.compose.ui.platform.LocalDensity.current.density)
        var other by remember { mutableStateOf(false) }
        val expand = aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE
        val shown = remember(stage, other, style, revision) {
            if (!other) stage else {
                val w = stage.h
                val upright = stage.w > stage.h
                val strip = if (expand && prefs.portraitCompanionUnderGame && touchWouldShow(style) && upright)
                    com.pokedaisy.app.companion.ui.TouchGeometry.naturalHeight(style, w, stage.dp, stage.gameBoy, stage.ds) else 0
                com.pokedaisy.app.companion.ui.simulateTouchStage(
                    w, stage.w, stage.dp, stage.gameAspect, portraitRatio = prefs.portraitCompanionRatio,
                    underGame = prefs.portraitCompanionUnderGame, gameBoy = stage.gameBoy, expand = expand, padStrip = strip,
                )
            }
        }
        val system = if (stage.ds) com.pokedaisy.app.companion.SkinSystem.DS else if (stage.gameBoy) com.pokedaisy.app.companion.SkinSystem.GB else com.pokedaisy.app.companion.SkinSystem.GBA
        val skin = style.skinFor(system)?.let { id -> skins.firstOrNull { it.id == id } }
        val shot by produceState<ImageBitmap?>(null) {
            value = withContext(Dispatchers.IO) {
                runCatching { newestStateThumb()?.let { BitmapFactory.decodeFile(it.path)?.asImageBitmap() } }.getOrNull()
            }
        }
        Column(Modifier.fillMaxSize().padding(t.em * 0.8f), horizontalAlignment = Alignment.CenterHorizontally) {
            Box(Modifier.weight(1f).fillMaxWidth()) {
                com.pokedaisy.app.companion.ui.TouchControlsPreview(shown, style, shot, Modifier.fillMaxSize(), skin = skin)
            }
            Spacer(Modifier.height(t.em * 0.6f))
            com.pokedaisy.app.companion.ui.look.LookButton(
                t, com.pokedaisy.app.companion.ui.look.sentenceCase(if (shown.portrait) tk("UPRIGHT") else tk("SIDEWAYS")) + "  \u203A", primary = false,
            ) { other = !other }
        }
    }

    /** TOUCH CONTROLS' skin pick-lists and questions in the look (the pixel page's [com.pokedaisy.app.companion.ui.TouchSkinDialogs]). */
    @Composable
    private fun LookTouchSkinDialogs(look: com.pokedaisy.app.companion.ui.look.RopeLook) {
        val ui = touchSkinUi
        val dark = com.pokedaisy.app.companion.ui.theme.DarkMode.on
        val style = prefs.touchControlsStyle
        val skins = remember(revision) { skinStore.list() }
        ui.picking?.let { system ->
            val options = listOf<com.pokedaisy.app.companion.InstalledSkin?>(null) + skins.filter { it.skin.system == system }
            val names = options.map { it?.skin?.name ?: tr("NONE") }
            val current = options.indexOfFirst { it?.id == style.skinFor(system) }.coerceAtLeast(0)
            com.pokedaisy.app.companion.ui.look.LookPicker(
                look, dark, if (system == com.pokedaisy.app.companion.SkinSystem.GBA) tk("GBA SKIN") else tk("GAME BOY SKIN"),
                names, names[current],
                onPick = { n -> prefs.touchControlsStyle = style.withSkin(system, options[names.indexOf(n)]?.id); ui.picking = null; revision++ },
                onDismiss = { ui.picking = null },
            )
        }
        if (ui.deleting && skins.isNotEmpty()) {
            val names = skins.map { "${it.skin.name} (${tr(it.skin.system?.label ?: "")})" }
            com.pokedaisy.app.companion.ui.look.LookPicker(
                look, dark, tk("DELETE SKIN"), names, names.first(),
                onPick = { n -> ui.confirmDelete = skins[names.indexOf(n)]; ui.deleting = false },
                onDismiss = { ui.deleting = false },
            )
        }
        ui.confirmDelete?.let { skin ->
            com.pokedaisy.app.companion.ui.look.LookConfirm(
                look, dark, tk("DELETE SKIN?"), tr("{0} goes from this device. Its file stays where you got it.", skin.skin.name), tk("DELETE"),
                onConfirm = {
                    skinStore.delete(skin.id)
                    val st = prefs.touchControlsStyle
                    prefs.touchControlsStyle = st.copy(skinGba = st.skinGba.takeIf { it != skin.id }, skinGb = st.skinGb.takeIf { it != skin.id })
                    ui.confirmDelete = null; revision++
                },
                onDismiss = { ui.confirmDelete = null },
            )
        }
        ui.notice?.let { (title, message) ->
            com.pokedaisy.app.companion.ui.look.LookConfirm(
                look, dark, title, message, tk("OK"), onConfirm = { ui.notice = null }, onDismiss = { ui.notice = null }, cancel = null,
            )
        }
    }

    @Composable
    private fun TouchScreen(m: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val style = prefs.touchControlsStyle
        val skins = remember(revision) { skinStore.list() }
        val rows = com.pokedaisy.app.companion.ui.touchControlsRows(
            style, set = { prefs.touchControlsStyle = it; revision++ },
            onEdit = { touchEditing = true },
            underGame = prefs.portraitCompanionUnderGame.takeIf { !usesSecondScreen },
            setUnderGame = { prefs.portraitCompanionUnderGame = it; revision++ },
            expand = aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE, touchShown = touchWouldShow(style),
            skins = skins, skinUi = touchSkinUi, onImportSkin = { pickSkin.launch(arrayOf("*/*")) },
            feel = { TouchHaptics.buzz(this, it) },
        )
        val shot by produceState<ImageBitmap?>(null) {
            value = withContext(Dispatchers.IO) {
                runCatching { newestStateThumb()?.let { BitmapFactory.decodeFile(it.path)?.asImageBitmap() } }.getOrNull()
            }
        }
        com.pokedaisy.app.companion.ui.TouchControlsPage(
            touchStage(androidx.compose.ui.platform.LocalDensity.current.density), style, shot, m, Modifier.fillMaxSize(),
            underGame = prefs.portraitCompanionUnderGame, portraitRatio = prefs.portraitCompanionRatio,
            expand = aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE, touchShown = touchWouldShow(style),
            skins = skins, skinUi = touchSkinUi, setStyle = { prefs.touchControlsStyle = it; revision++ },
            onDeleteSkin = { skin ->
                skinStore.delete(skin.id)
                val st = prefs.touchControlsStyle
                prefs.touchControlsStyle = st.copy(skinGba = st.skinGba.takeIf { it != skin.id }, skinGb = st.skinGb.takeIf { it != skin.id })
                revision++
            },
        ) { mod ->
            OptionListWindow(m, mod) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() })
            }
        }
    }

    /** Whether a game opened now would show the touch controls (SHOW, and AUTO's controller check). */
    private fun touchWouldShow(style: com.pokedaisy.app.companion.TouchControlsStyle) = when (style.show) {
        com.pokedaisy.app.companion.TouchShow.ALWAYS -> true
        com.pokedaisy.app.companion.TouchShow.NEVER -> false
        com.pokedaisy.app.companion.TouchShow.AUTO -> !Controllers.anyConnected()
    }

    /** This screen as the game's would be laid out (no game open here): its size, the companion's place upright,
     * EXPAND with UNDER GAME's strip for the controls. */
    private fun touchStage(density: Float): com.pokedaisy.app.companion.TouchStage {
        val style = prefs.touchControlsStyle
        val expand = aspectNow() == com.pokedaisy.app.companion.GameAspect.WIDE
        val w = rootSize.width.toFloat()
        val h = rootSize.height.toFloat()
        val strip = if (expand && h > w && prefs.portraitCompanionUnderGame && touchWouldShow(style))
            com.pokedaisy.app.companion.ui.TouchGeometry.naturalHeight(style, w, density) else 0
        return com.pokedaisy.app.companion.ui.simulateTouchStage(
            w, h, density,
            portraitRatio = prefs.portraitCompanionRatio, underGame = prefs.portraitCompanionUnderGame,
            expand = expand, padStrip = strip,
        )
    }

    /** QUICK MENU: which actions it shows, like the companion's page; its button is HOTKEYS' QUICK MENU. */
    @Composable
    private fun QuickMenuScreen(m: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val rows = quickRows()
        Column(Modifier.fillMaxWidth()) {
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() })
            }
        }
    }

    // ---- overlays -----------------------------------------------------------

    /** SCREEN > OVERLAY's imports (overlay/Overlays.kt), beside the game's other files. */
    private val overlayStore by lazy { OverlayStore(filesRoot) }
    private var overlayRemoveMode by mutableStateOf(false)
    /** An import's result to show (title, message). */
    private var overlayNotice by mutableStateOf<Pair<String, String>?>(null)
    /** A .cfg picked without its image: asks for it ([pickOverlayImage]); [overlayPending] holds what was picked. */
    private var overlayNeeds by mutableStateOf<OverlayStore.Result.NeedsImage?>(null)
    private var overlayPending: List<OverlayStore.Picked>? = null
    /** The imported overlay (id, label) REMOVE asks about. */
    private var removingOverlay by mutableStateOf<Pair<String, String>?>(null)
    /** REMOVE ALL's confirm is up. */
    private var removingAllOverlays by mutableStateOf(false)

    /** TOUCH CONTROLS > SKINS: the imported Delta skins, their pick-lists, IMPORT SKIN's file picker. */
    private val skinStore by lazy { com.pokedaisy.app.companion.DeltaSkinStore(java.io.File(filesDir, "skins")) }
    private val touchSkinUi = com.pokedaisy.app.companion.ui.TouchSkinUi()
    private val pickSkin = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri -> uri?.let { importSkin(it) } }

    /** IMPORT SKIN: the picked .deltaskin (or a zip of them) into files/skins/; one new skin is picked for its system. */
    private fun importSkin(uri: Uri) {
        Thread {
            val result = runCatching { contentResolver.openInputStream(uri)?.use { skinStore.import(it) } }.getOrNull()
                ?: com.pokedaisy.app.companion.DeltaSkinStore.ImportResult(emptyList(), listOf("it couldn't be opened"))
            runOnUiThread {
                val added = result.added
                if (added.size == 1) {
                    val skin = added.first()
                    skin.skin.system?.let { prefs.touchControlsStyle = prefs.touchControlsStyle.withSkin(it, skin.id) }
                }
                touchSkinUi.notice = when {
                    added.isEmpty() -> tk("NOT A SKIN WE CAN USE") to tr("Ropeaway reads Delta skins for GBA and Game Boy games: {0}", result.refused.joinToString("; "))
                    added.size == 1 -> tk("SKIN ADDED") to tr("{0} is on for {1} games.", added.first().skin.name, tr(added.first().skin.system?.label ?: ""))
                    else -> tk("SKINS ADDED") to tr("{0} skins added. Pick one under SKINS.", added.size)
                }
                revision++
            }
        }.start()
    }

    private val importOverlayFiles = registerForActivityResult(ActivityResultContracts.OpenMultipleDocuments()) { uris ->
        if (uris.isNotEmpty()) importOverlays(uris, emptyList())
    }
    private val pickOverlayImage = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        val pending = overlayPending
        overlayPending = null
        if (uri != null && pending != null) importOverlays(listOf(uri), pending)
    }

    /** OVERLAY's choices as rows (the pixel page and the looks'). */
    private fun overlayRows(): List<SettingRow> {
        val choices = overlayChoices(overlayStore)
        val current = choices.firstOrNull { it.first.key == prefs.overlay }?.first?.key ?: OverlayChoice.None.key
        val imported = choices.filter { it.first is OverlayChoice.Imported }
        fun pick(c: OverlayChoice): () -> Unit = { prefs.overlay = c.key; revision++ }
        return buildList {
            add(groupTitle(tk("BUILT-IN")))
            choices.filter { it.first !is OverlayChoice.Imported }.forEach { (c, label) ->
                add(SettingRow(label, tk("ON").takeIf { c.key == current }, onClick = pick(c)))
            }
            add(groupTitle(tk("IMPORTED")))
            if (imported.isEmpty()) add(SettingRow(tk("NONE YET: IMPORT FILE BELOW"), null, enabled = false) {})
            imported.forEach { (c, label) ->
                val id = (c as OverlayChoice.Imported).id
                if (overlayRemoveMode) add(SettingRow(label, tk("REMOVE")) { removingOverlay = id to label })
                else add(SettingRow(label, tk("ON").takeIf { c.key == current }, onClick = pick(c)))
            }
        }
    }

    /**
     * OVERLAY: NONE and the built-in frames, then the player's imports - tap one to use it (the game shows it at
     * once from the companion's SETTINGS, or when it next opens from here). IMPORT FILE takes RetroArch overlays
     * (.cfg + its PNG, a .zip of them) and PNGs; REMOVE turns the imports' taps into removes.
     */
    @Composable
    private fun OverlaysScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val imported = overlayChoices(overlayStore).filter { it.first is OverlayChoice.Imported }
        val rows = overlayRows()
        Column(Modifier.fillMaxSize()) {
            Hint(
                tr(
                    "A frame around the game. {0} and {1} are Ropeaway's own. {2} adds yours: a RetroArch overlay (.cfg with its PNG), a .zip of them, or a PNG with a see-through screen.",
                    tr("STICKER"), tr("BEZEL"), tr("IMPORT FILE"),
                ),
                m, small,
            )
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() })
            }
            Spacer(Modifier.height(m.u * 4))
            Row(horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                OptionButton(tk("IMPORT FILE"), m, emphasis = true, onClick = {
                    overlayRemoveMode = false
                    importOverlayFiles.launch(arrayOf("*/*"))
                })
                Spacer(Modifier.weight(1f))
                if (imported.isNotEmpty()) {
                    // REMOVE's mode: one tap per overlay, or all of them at once (asked first).
                    if (overlayRemoveMode) OptionButton(tk("REMOVE ALL"), m, onClick = { removingAllOverlays = true })
                    OptionButton(if (overlayRemoveMode) tk("DONE") else tk("REMOVE"), m, onClick = { overlayRemoveMode = !overlayRemoveMode })
                }
            }
        }
    }

    /** Reads the picked files (plus [earlier] ones, waiting for their image) and imports them, off the UI thread. */
    private fun importOverlays(uris: List<Uri>, earlier: List<OverlayStore.Picked>) {
        Thread {
            var tooBig = false
            val picked = earlier + uris.mapNotNull { uri ->
                val name = RomUris.displayName(this, uri) ?: uri.lastPathSegment?.substringAfterLast('/') ?: return@mapNotNull null
                val bytes = runCatching { contentResolver.openInputStream(uri)?.use { readCapped(it, MAX_OVERLAY_FILE) } }.getOrNull()
                if (bytes == null) { tooBig = true; return@mapNotNull null }
                // A real path lets a .cfg's images be read from beside it (with All files access).
                OverlayStore.Picked(name, bytes, RomUris.originalPath(this, uri)?.takeIf { it.startsWith("/") })
            }
            val result = when {
                picked.isNotEmpty() -> overlayStore.import(picked)
                tooBig -> OverlayStore.Result.Failed(OverlayStore.Reason.TOO_BIG)
                else -> OverlayStore.Result.Failed(OverlayStore.Reason.NOTHING_USABLE)
            }
            runOnUiThread { onOverlaysImported(result, picked) }
        }.start()
    }

    private fun onOverlaysImported(result: OverlayStore.Result, picked: List<OverlayStore.Picked>) {
        when (result) {
            is OverlayStore.Result.Imported -> {
                val skipped = if (result.skipped > 0) " " + tr("{0} couldn't be used: an image missing, or not a PNG.", result.skipped) else ""
                overlayNotice = if (result.ids.size == 1) {
                    // One new overlay: used at once.
                    val c = OverlayChoice.Imported(result.ids.first())
                    prefs.overlay = c.key
                    tk("OVERLAY ADDED") to tr("{0} is on. Games show it from now on.", overlayLabel(overlayChoices(overlayStore), c.key)) + skipped
                } else {
                    tk("OVERLAYS ADDED") to tr("{0} overlays added. Tap one to use it.", result.ids.size) + skipped
                }
            }
            is OverlayStore.Result.NeedsImage -> {
                overlayPending = picked
                overlayNeeds = result
            }
            is OverlayStore.Result.Failed -> overlayNotice = tk("NOT AN OVERLAY") to when (result.reason) {
                OverlayStore.Reason.TOO_BIG -> tr("That file is too big for an overlay.")
                OverlayStore.Reason.NOTHING_USABLE -> tr("Pick a RetroArch overlay (.cfg with its image), a .zip of them, or a PNG with a see-through screen.")
            }
        }
        revision++
    }

    /** All of [input], or null once it passes [limit] bytes. */
    private fun readCapped(input: java.io.InputStream, limit: Long): ByteArray? {
        val out = java.io.ByteArrayOutputStream()
        val buf = ByteArray(64 * 1024)
        while (true) {
            val n = input.read(buf)
            if (n < 0) return out.toByteArray()
            out.write(buf, 0, n)
            if (out.size() > limit) return null
        }
    }

    /** Version, the Discord and the repo, under the settings list. The credits, and PokeDaisy's 7(b) attribution,
     *  are on LICENSES (licensesHint). */
    @Composable
    private fun AboutFooter(m: GbaTextMetrics) {
        val small = rememberGbaTextMetrics(textScale = 1f)
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                modifier = Modifier.fillMaxWidth().padding(horizontal = m.u * 8, vertical = m.u * 3),
            ) {
                GbaText(
                    "ROPEAWAY ${BuildConfig.VERSION_NAME}",
                    OptionColors.label, OptionColors.labelShadow, small, modifier = Modifier.weight(1f),
                )
                FooterLink("Discord", m, small, icon = { DiscordMark() }) { openUrl(Discord.URL) }
                GbaText("  ·  ", OptionColors.label, OptionColors.labelShadow, small)
                FooterLink("GitHub", m, small, icon = { GitHubMark() }) { openUrl(REPO_URL) }
            }
        }
    }

    /** A pixel [icon] then [text] in the value red, the whole of it one tap target. */
    @Composable
    private fun FooterLink(
        text: String, m: GbaTextMetrics, small: GbaTextMetrics, modifier: Modifier = Modifier,
        icon: @Composable () -> Unit, onClick: () -> Unit,
    ) {
        Row(modifier.clickable(onClick = onClick), verticalAlignment = Alignment.CenterVertically) {
            Box(Modifier.size(small.lineHeight)) { icon() }
            Spacer(Modifier.width(m.u * 3))
            GbaText(text, OptionColors.value, OptionColors.valueShadow, small)
        }
    }

    private fun openUrl(url: String) {
        runCatching { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) }
            .onFailure { Toast.makeText(this, tr("No browser to open {0}", url), Toast.LENGTH_LONG).show() }
    }

    /** Explanatory text in its own small window, above a page's list. */
    @Composable
    private fun Hint(text: String, m: GbaTextMetrics, small: GbaTextMetrics) = com.pokedaisy.app.companion.ui.PageHint(text, m, small)

    // ---- RetroAchievements --------------------------------------------------

    /** Sign in / out of RetroAchievements. Only the token the server returns is
     * kept (Prefs); the password goes straight to the login call. */
    @Composable
    private fun AchievementsScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        val user by RetroAchievements.user.collectAsState()
        val signingIn by RetroAchievements.signingIn.collectAsState()
        val state by RetroAchievements.state.collectAsState()
        var name by remember { mutableStateOf(prefs.raUsername ?: "") }
        var password by remember { mutableStateOf("") }
        var error by remember { mutableStateOf<String?>(null) }
        val savedName = prefs.raUsername.takeIf { prefs.raToken != null }

        Column(modifier = Modifier.fillMaxWidth().verticalScroll(rememberScrollState())) {
            Hint(
                tr("Earn RetroAchievements (retroachievements.org) as you play. Unlocks pop up on the second screen, and its CHEEVOS tab (under MORE there) lists the game's set. Only ROMs RetroAchievements knows by their exact hash have achievements. Softcore only for now. Your password isn't stored: the app keeps the login token RetroAchievements sends back."),
                m, small,
            )
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(horizontal = m.u * 4)) {
                    val u = user
                    if (u != null || savedName != null) {
                        GbaText(tr("SIGNED IN AS"), OptionColors.label, OptionColors.labelShadow, m)
                        GbaText((u?.displayName ?: savedName!!).uppercase(), OptionColors.value, OptionColors.valueShadow, m)
                        GbaText(
                            when {
                                u != null -> tr("{0} SOFTCORE POINTS · {1} HARDCORE POINTS", u.softcoreScore, u.score)
                                state.offline -> tr("CAN'T REACH RetroAchievements RIGHT NOW · TRIED AGAIN BY ITSELF")
                                else -> tr("CONNECTING…")
                            },
                            OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 2,
                        )
                        Row(Modifier.padding(vertical = m.u * 4), horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                            if (u == null && state.offline) OptionButton(tk("TRY AGAIN"), m, onClick = { RetroAchievements.retry() })
                            OptionButton(tk("SIGN OUT"), m, onClick = { RetroAchievements.logout(); password = ""; revision++ })
                        }
                    } else {
                        GbaText(tr("USERNAME"), OptionColors.label, OptionColors.labelShadow, m, Modifier.padding(vertical = m.u * 2))
                        OptionTextField(name, { name = it; error = null }, small, placeholder = tr("retroachievements.org username"))
                        Spacer(Modifier.height(m.u * 4))
                        GbaText(tr("PASSWORD"), OptionColors.label, OptionColors.labelShadow, m, Modifier.padding(vertical = m.u * 2))
                        OptionTextField(password, { password = it; error = null }, small, placeholder = tr("password"), password = true)
                        error?.let {
                            GbaText(it.uppercase(), OptionColors.value, OptionColors.valueShadow, small, Modifier.padding(top = m.u * 4), maxLines = 3)
                        }
                        Row(Modifier.padding(vertical = m.u * 4), horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                            OptionButton(
                                if (signingIn) tk("SIGNING IN…") else tk("SIGN IN"), m, emphasis = true,
                                enabled = !signingIn && name.isNotBlank() && password.isNotEmpty(),
                                onClick = {
                                    error = null
                                    RetroAchievements.login(name, password) { ok, message ->
                                        runOnUiThread {
                                            if (ok) { password = ""; revision++ }
                                            else error = message ?: tr("Couldn't sign in")
                                        }
                                    }
                                },
                            )
                        }
                    }
                }
            }
        }
    }

    // ---- co-op --------------------------------------------------------------

    /** CO-OP's pages and their state (PAIR, PARTNERS, RELAY); internal for ui-preview's stand-in ([CoopSettingsPages.preview]). */
    internal val coop by lazy { CoopSettingsPages(this, { prefs }) { revision++ } }

    /** The CO-OP group, only while the co-op flag is on; the companion's SETTINGS has the same rows in the same place. */
    private fun coopRows(): List<SettingRow> {
        if (!FeatureFlags.coop(this)) return emptyList()
        fun onOff(on: Boolean) = if (on) tk("ON") else tk("OFF")
        return listOf(
            groupTitle(tk("CO-OP")),
            SettingRow(
                tk("PAIR"), null, labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.COOP),
                opensPage = true, subtitle = "Link one of your Emerald saves with a friend's",
            ) { openCoopPair(null) },
            SettingRow(tk("PARTNERS"), coop.pairs.size.takeIf { it > 0 }?.toString() ?: tk("NONE"), opensPage = true) { screen = Screen.COOP_PARTNERS },
            com.pokedaisy.app.companion.ui.nearbyRangeRow(
                prefs.coopNearbyRange,
                { title, choices, current, onPick -> selector = Selector(title, choices, current) { onPick(it); revision++ } },
            ) { prefs.coopNearbyRange = it },
            SettingRow(tk("RELAY"), CoopRelay.rowValue(prefs.coopRelayUrl, BuildConfig.COOP_RELAY_URL), opensPage = true) { screen = Screen.COOP_RELAY },
            SettingRow(tk("RELAY ONLY"), onOff(prefs.coopRelayOnly), subtitle = "Hide your IP address from your partner") {
                prefs.coopRelayOnly = !prefs.coopRelayOnly
                CoopSession.restart(this, prefs)
                revision++
            },
            // PLAY TOGETHER ONLY: no game runs behind this screen, so it only says it needs one (the row is the game's SETTINGS').
            *listOfNotNull(
                com.pokedaisy.app.companion.ui.coopLockRow(
                    com.pokedaisy.app.companion.coop.lock.CoopLockUi(refusal = com.pokedaisy.app.companion.coop.lock.LockRefusal.NOT_CONNECTED),
                    object : com.pokedaisy.app.companion.coop.lock.CoopLockActions {
                        override fun propose() {}
                        override fun accept() {}
                        override fun decline() {}
                        override fun turnOff() {}
                    },
                    "",
                ) {},
            ).toTypedArray(),
        )
    }

    private fun openCoopPair(ticket: String?) {
        coop.open(ticket)
        screen = if (ticket == null) Screen.COOP_PAIR else Screen.COOP_JOIN
    }

    // ---- cheats -------------------------------------------------------------

    /** The game CHEATS shows (its library menu's, else the last one played), its CRC once
     * worked out, and its cheats (cheats/Cheats.kt). */
    private var cheatRom by mutableStateOf<File?>(null)
    private var cheatCrc by mutableStateOf<String?>(null)
    /** The CHEATS page's game is a DS cart: Action Replay DS codes, checked as such (cheats.DsCheats). */
    private var cheatDs by mutableStateOf(false)
    private var cheatList by mutableStateOf<List<Cheat>>(emptyList())
    private var cheatRemoveMode by mutableStateOf(false)
    private var removingCheat by mutableStateOf<Int?>(null)
    /** REMOVE ALL's confirm is up (CHEATS). */
    private var removingAllCheats by mutableStateOf(false)
    /** A title + message to show over CHEATS (an import's result, a file that isn't one; internal for ui-preview). */
    internal var cheatNotice by mutableStateOf<Pair<String, String>?>(null)

    private fun cheatStore(): CheatStore? = cheatCrc?.let { CheatStore.forCrc(filesDir, it) }

    private fun saveCheats(list: List<Cheat>) {
        cheatStore()?.save(list)
        cheatList = list
    }

    /**
     * CHEATS: the master switch, which game, ADD CODE (typed) and IMPORT FILE (a
     * RetroArch .cht or mGBA .cheats), then the game's cheats - tap one to turn it on
     * or off; REMOVE turns the taps into removes. The game loads them when it starts
     * (and live from the companion's SETTINGS > CHEATS).
     */
    /** CHEATS' rows (switch, game, codes) and what its buttons need, shared by the pixel page and the look. */
    private class CheatsPage(val rows: List<SettingRow>, val ready: Boolean, val import: () -> Unit)

    @Composable
    private fun cheatsPage(): CheatsPage {
        @Suppress("UNUSED_EXPRESSION") revision
        // Not a 3DS game's: no cheats there yet, and its CRC would mean reading gigabytes.
        val games = remember { RomFolder.libraryRoms(this@SettingsActivity, prefs).filter { !com.pokedaisy.app.n3ds.N3dsCart.isCartName(it) } }
        val rom = cheatRom ?: remember(games) {
            prefs.lastRomPath?.let(::File)?.takeIf { it.isFile && !com.pokedaisy.app.n3ds.N3dsCart.isCartName(it) } ?: games.firstOrNull()
        }
        LaunchedEffect(rom) {
            cheatCrc = null
            cheatList = emptyList()
            val crc = rom?.let { withContext(Dispatchers.IO) { cheatCrcOf(it) } }
            cheatDs = rom != null && withContext(Dispatchers.IO) { runCatching { RomIdentity.isNds(rom) }.getOrDefault(false) }
            cheatCrc = crc
            cheatList = crc?.let { c -> withContext(Dispatchers.IO) { CheatStore.forCrc(filesDir, c).load() } }.orEmpty()
        }
        val importFile = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
            if (uri != null) importCheats(uri)
        }
        fun onOff(on: Boolean) = if (on) tk("ON") else tk("OFF")
        val master = prefs.cheatsEnabled
        val ready = rom != null && cheatCrc != null
        val rows = buildList {
            add(SettingRow(tk("CHEATS"), onOff(master), subtitle = "GameShark, Action Replay and CodeBreaker codes") { prefs.cheatsEnabled = !master; revision++ })
            add(SettingRow(tk("GAME"), rom?.let { GameTitles.label(this@SettingsActivity, prefs, it) } ?: tk("NONE")) {
                if (games.isEmpty()) return@SettingRow
                val labels = games.map { GameTitles.label(this@SettingsActivity, prefs, it) }
                val current = rom?.let { games.indexOf(it) }?.takeIf { it >= 0 }?.let { labels[it] } ?: ""
                selector = Selector(tk("GAME"), labels, current) { l -> cheatRom = games[labels.indexOf(l)]; cheatRemoveMode = false }
            })
            add(groupTitle(tk("CODES")))
            when {
                rom == null -> add(SettingRow(tk("NO GAMES IN THE LIBRARY"), null, enabled = false) {})
                cheatCrc == null -> add(SettingRow(tk("LOADING…"), null, enabled = false) {})
                cheatList.isEmpty() -> add(SettingRow(tk("NO CHEATS FOR THIS GAME"), null, enabled = false) {})
                else -> cheatList.forEachIndexed { i, c ->
                    if (cheatRemoveMode) add(SettingRow(c.name, tk("REMOVE")) { removingCheat = i })
                    // Greyed out with the master switch off, like HOTKEYS' binds.
                    else add(SettingRow(c.name, onOff(c.enabled), enabled = master) {
                        saveCheats(cheatList.toMutableList().also { it[i] = c.copy(enabled = !c.enabled) })
                    })
                }
            }
        }
        return CheatsPage(rows, ready) { importFile.launch(arrayOf("*/*")) }
    }

    @Composable
    private fun CheatsScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        val page = cheatsPage()
        val rows = page.rows
        val ready = page.ready
        Column(Modifier.fillMaxSize()) {
            Hint(
                tr("A cheat can break a save, so the save is backed up every time a game starts (RESTORE BACKUP in its library menu). Achievements pause while a cheat is on."),
                m, small,
            )
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() })
            }
            Spacer(Modifier.height(m.u * 4))
            // Under the list, like HIDDEN GAMES' SHOW ALL, so the cheats get its rows.
            Row(horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                OptionButton(tk("ADD CODE"), m, emphasis = true, enabled = ready, onClick = { cheatRemoveMode = false; screen = Screen.CHEAT_ADD })
                OptionButton(tk("IMPORT FILE"), m, enabled = ready, onClick = { page.import() })
                Spacer(Modifier.weight(1f))
                if (cheatList.isNotEmpty()) {
                    // REMOVE's mode: one tap per cheat, or all of them at once (asked first).
                    if (cheatRemoveMode) OptionButton(tk("REMOVE ALL"), m, onClick = { removingAllCheats = true })
                    OptionButton(if (cheatRemoveMode) tk("DONE") else tk("REMOVE"), m, onClick = { cheatRemoveMode = !cheatRemoveMode })
                }
            }
        }
    }

    /** ADD CODE in the look: a card with the name, the code (three lines), the type (not for DS) and ADD. */
    @Composable
    private fun LookCheatAdd(look: com.pokedaisy.app.companion.ui.look.RopeLook) {
        var name by remember { mutableStateOf("") }
        var code by remember { mutableStateOf("") }
        var type by remember { mutableStateOf(CheatType.AUTO) }
        var error by remember { mutableStateOf<String?>(null) }
        com.pokedaisy.app.companion.ui.look.LookForm(
            look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, tk("ADD CODE"),
            if (cheatDs) tr("Type or paste an Action Replay DS code, one line or many.")
            else tr("Type or paste a GameShark, Action Replay or CodeBreaker code, one line or many. AUTO works out which it is; pick the type when a code doesn't take."),
            listOf(
                com.pokedaisy.app.companion.ui.look.LookField(tr("NAME"), name, tr("e.g. INFINITE MONEY")) { name = it; error = null },
                com.pokedaisy.app.companion.ui.look.LookField(tr("CODE"), code, "XXXXXXXX YYYYYYYY", lines = 3) { code = it.uppercase(); error = null },
            ),
            confirm = tk("ADD"), confirmEnabled = code.isNotBlank(),
            onConfirm = {
                val lines = CheatCodes.normalize(code)
                val label = name.trim().ifEmpty { tr("CHEAT {0}", cheatList.size + 1) }
                val r = CheatCheck.check(Cheat(label, lines), type, ds = cheatDs)
                val ok = r.cheat
                if (ok == null) {
                    error = when {
                        r.bad.isEmpty() -> tr("That isn't a code.")
                        cheatDs -> tr("{0} isn't an Action Replay DS line.", r.bad.joinToString(", "))
                        type == CheatType.AUTO -> tr("mGBA can't read {0}.", r.bad.joinToString(", "))
                        else -> tr("mGBA can't read {0} as a {1} code.", r.bad.joinToString(", "), tr(type.label))
                    }
                } else {
                    saveCheats(cheatList + ok.copy(enabled = true))
                    screen = Screen.CHEATS
                }
            },
            onDismiss = { screen = Screen.CHEATS },
            error = error,
            extra = if (cheatDs) emptyList() else listOf(
                "${com.pokedaisy.app.companion.ui.look.sentenceCase(tk("TYPE"))}: ${tr(type.label)}" to {
                    val types = CheatType.entries
                    selector = Selector(tk("TYPE"), types.map { it.label }, type.label) { l -> type = types.first { it.label == l }; error = null }
                },
            ),
        )
    }

    /** IMPORT FILE: reads the picked file and adds its cheats (all OFF), saying what came in and what didn't. */
    private fun importCheats(uri: Uri) {
        val store = cheatStore() ?: return
        val name = uri.lastPathSegment?.substringAfterLast('/')?.substringBeforeLast('.')?.ifBlank { null } ?: tk("CHEAT")
        Thread {
            val text = runCatching {
                contentResolver.openInputStream(uri)?.use { it.readBytes().takeIf { b -> b.size <= MAX_CHEAT_FILE } }
            }.getOrNull()?.toString(Charsets.UTF_8)?.removePrefix("\uFEFF")
            val result = text?.let { store.import(it, name, ds = cheatDs) }
            val list = store.load()
            runOnUiThread {
                cheatList = list
                cheatNotice = cheatImportNotice(result)
            }
        }.start()
    }

    @Composable
    private fun CheatAddScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        var name by remember { mutableStateOf("") }
        var code by remember { mutableStateOf("") }
        var type by remember { mutableStateOf(CheatType.AUTO) }
        var error by remember { mutableStateOf<String?>(null) }
        Column(modifier = Modifier.fillMaxWidth().verticalScroll(rememberScrollState())) {
            Hint(
                if (cheatDs) tr("Type or paste an Action Replay DS code, one line or many.")
                else tr("Type or paste a GameShark, Action Replay or CodeBreaker code, one line or many. AUTO works out which it is; pick the type when a code doesn't take."),
                m, small,
            )
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(horizontal = m.u * 4)) {
                    GbaText(tr("NAME"), OptionColors.label, OptionColors.labelShadow, m, Modifier.padding(vertical = m.u * 2))
                    OptionTextField(name, { name = it; error = null }, small, placeholder = tr("e.g. INFINITE MONEY"))
                    Spacer(Modifier.height(m.u * 4))
                    GbaText(tr("CODE"), OptionColors.label, OptionColors.labelShadow, m, Modifier.padding(vertical = m.u * 2))
                    OptionTextField(code, { code = it.uppercase(); error = null }, small, placeholder = "XXXXXXXX YYYYYYYY", minLines = 3, code = true)
                    Spacer(Modifier.height(m.u * 2))
                    // Back by the list row's own inset, so TYPE lines up with NAME and CODE. A DS game has one kind of code.
                    if (!cheatDs) OptionLine(tk("TYPE"), type.label, selected = false, m, Modifier.offset(x = -m.u * 4), height = m.rowHeight * 1.2f) {
                        val types = CheatType.entries
                        selector = Selector(tk("TYPE"), types.map { it.label }, type.label) { l -> type = types.first { it.label == l }; error = null }
                    }
                    error?.let {
                        GbaText(it, OptionColors.value, OptionColors.valueShadow, small, Modifier.padding(top = m.u * 4), maxLines = 4)
                    }
                    Row(Modifier.padding(vertical = m.u * 4), horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                        OptionButton(tk("CANCEL"), m, onClick = { screen = Screen.CHEATS })
                        OptionButton(tk("ADD"), m, emphasis = true, enabled = code.isNotBlank(), onClick = {
                            val lines = CheatCodes.normalize(code)
                            val label = name.trim().ifEmpty { tr("CHEAT {0}", cheatList.size + 1) }
                            val r = CheatCheck.check(Cheat(label, lines), type, ds = cheatDs)
                            val ok = r.cheat
                            if (ok == null) {
                                error = when {
                                    r.bad.isEmpty() -> tr("That isn't a code.")
                                    cheatDs -> tr("{0} isn't an Action Replay DS line.", r.bad.joinToString(", "))
                                    type == CheatType.AUTO -> tr("mGBA can't read {0}.", r.bad.joinToString(", "))
                                    else -> tr("mGBA can't read {0} as a {1} code.", r.bad.joinToString(", "), tr(type.label))
                                }
                            } else {
                                // Typed in to be used: on (the master switch still decides).
                                saveCheats(cheatList + ok.copy(enabled = true))
                                screen = Screen.CHEATS
                            }
                        })
                    }
                }
            }
        }
    }

    // ---- hidden games -------------------------------------------------------

    /** Games hidden from the library (its menu's HIDE): tap one to show it again. */
    @Composable
    private fun HiddenScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val hidden = remember(revision) { RomFolder.hiddenRoms(this@SettingsActivity, prefs) }
        Column(modifier = Modifier.fillMaxWidth()) {
            Hint(tr("Games hidden from the library with HIDE in their menu. Tap one to show it in the library again."), m, small)
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                if (hidden.isEmpty()) {
                    GbaText(
                        tr("NO HIDDEN GAMES"), OptionColors.muted, OptionColors.mutedShadow, m,
                        modifier = Modifier.padding(horizontal = m.u * 8, vertical = m.u * 4),
                    )
                } else {
                    Column(Modifier.verticalScroll(rememberScrollState())) {
                        hidden.forEachIndexed { i, rom ->
                            OptionLine(
                                GameTitles.label(this@SettingsActivity, prefs, rom), tk("SHOW"), selected = false, m,
                                height = m.rowHeight * 1.2f, labelWeight = 0.8f, divider = i < hidden.lastIndex,
                            ) {
                                prefs.hiddenRoms = prefs.hiddenRoms - rom.absolutePath
                                revision++
                            }
                        }
                    }
                }
            }
            if (hidden.size > 1) {
                Spacer(Modifier.height(m.u * 4))
                Row {
                    Spacer(Modifier.weight(1f))
                    OptionButton(tk("SHOW ALL"), m, onClick = { prefs.hiddenRoms = emptySet(); revision++ })
                }
            }
        }
    }

    /** A hard-wrapped paragraph as running text; a "- " / "(a)" / "1." line starts a new one. */
    private fun reflow(p: String): List<String> {
        val out = mutableListOf<String>()
        for (line in p.lines().map { it.trim() }.filter { it.isNotEmpty() }) {
            if (out.isEmpty() || line.matches(Regex("^([-*•]|\\(?[a-z0-9]{1,3}[.)]).*"))) out += line
            else out[out.lastIndex] = out.last() + " " + line
        }
        return out
    }

    /** The build's licenses.txt as (title, paragraphs) parts: NOTICE, then each component's text ("=== " starts one). */
    private val licenseParts: List<Pair<String, List<String>>> by lazy {
        val text = runCatching { assets.open("licenses.txt").use { it.readBytes().decodeToString() } }.getOrNull()
            ?: "=== PokeDaisy\n\nGNU GPL v3 - https://github.com/lidor30/pokedaisy"
        text.split(Regex("(?m)^=== ")).filter { it.isNotBlank() }.map { part ->
            val title = part.substringBefore('\n').trim()
            // Paragraphs reflowed: the license files are hard-wrapped at ~70 columns.
            title to part.substringAfter('\n').trim().split(Regex("\n\\s*\n"))
                .flatMap { p -> reflow(p) }.filter { it.isNotBlank() }
        }
    }

    /** LICENSES' header, the app's credits: who Ropeaway credits for what, what is its own, the notices GPL-3.0
     *  section 0 asks of a program with menus (its copyright, NO WARRANTY, where the licenses are), where the source
     *  is, and last NOTICE's 7(b) attribution, word for word in capitals with its address (never translated). NOTICE
     *  follows in full below. */
    private fun licensesHint(): String = listOf(
        tr("Credit to Lidor Itzhari and PokeDaisy's contributors for the companion, the game data and much of this app, to the mGBA and melonDS teams for the emulators, and to every project below."),
        tr("Copyright (C) 2026 the Ropeaway contributors."),
        tr("Free software under the GNU GPL v3, with NO WARRANTY. The licenses are below."),
        tr("The Windows and Linux program, its 3DS and fan-game support and its looks are Ropeaway's own work."),
        tr("Source: {0}", REPO_URL),
        "BASED ON POKEDAISY BY LIDOR ITZHARI - HTTPS://POKEDAISY.COM",
    ).joinToString(" ")

    /** LICENSES: the build's licenses.txt (NOTICE, then each component's text; "=== " starts a part). */
    @Composable
    private fun LicensesScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        val parts = licenseParts
        Column(modifier = Modifier.fillMaxWidth()) {
            Hint(licensesHint(), m, small)
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                androidx.compose.foundation.lazy.LazyColumn(
                    contentPadding = androidx.compose.foundation.layout.PaddingValues(horizontal = m.u * 8, vertical = m.u * 4),
                ) {
                    parts.forEach { (title, paragraphs) ->
                        item {
                            GbaText(
                                title, OptionColors.value, OptionColors.valueShadow, m,
                                modifier = Modifier.padding(top = m.u * 4, bottom = m.u * 2),
                            )
                        }
                        paragraphs.forEach { p ->
                            item {
                                GbaText(
                                    p, OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE,
                                    modifier = Modifier.padding(bottom = m.u * 2),
                                )
                            }
                        }
                    }
                }
            }
        }
    }

    // ---- cover art (SteamGridDB) --------------------------------------------

    @Composable
    private fun CoverArtScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        var text by remember { mutableStateOf(prefs.steamGridDbApiKey ?: "") }
        var raText by remember { mutableStateOf(prefs.raWebApiKey ?: "") }
        val saved = prefs.steamGridDbApiKey != null || prefs.raWebApiKey != null

        Column(modifier = Modifier.fillMaxWidth().verticalScroll(rememberScrollState())) {
            Hint(
                tr("Library covers are fetched once per ROM and kept on-device — nothing is bundled in the app. RetroAchievements has box art for every game with a set, SteamGridDB icons for FireRed, Emerald and the supported hacks; box art wins where there are both. Each needs your own free key: tap GET KEY, copy it from that page, paste it below and tap SAVE. Long-press a game for REPLACE COVER to pick another."),
                m, small,
            )
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column {
                    KeyLabel(tr("{0} WEB API KEY", "RetroAchievements"), m, small) { openUrl(CoverArtSync.RA_KEY_PAGE) }
                    OptionTextField(raText, { raText = it }, small, placeholder = tr("paste key here"))
                    Spacer(Modifier.height(m.u * 4))
                    KeyLabel(tr("{0} API KEY", "SteamGridDB"), m, small) { openUrl(CoverArtSync.STEAMGRIDDB_KEY_PAGE) }
                    OptionTextField(text, { text = it }, small, placeholder = tr("paste key here"))
                    Spacer(Modifier.height(m.u * 4))
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                        OptionButton(
                            if (coverSync.running) tk("FETCHING…") else tk("SAVE"), m, emphasis = true, enabled = !coverSync.running,
                            onClick = {
                                prefs.steamGridDbApiKey = text
                                prefs.raWebApiKey = raText
                                revision++
                                startCoverSync(replace = false)
                            },
                        )
                        if (saved) {
                            OptionButton(
                                tk("CLEAR"), m, enabled = !coverSync.running,
                                onClick = { text = ""; raText = ""; prefs.steamGridDbApiKey = null; prefs.raWebApiKey = null; revision++ },
                            )
                            Spacer(Modifier.weight(1f))
                            OptionButton(tk("REPLACE ALL"), m, enabled = !coverSync.running, onClick = { confirmReplaceAll = true })
                        }
                    }
                }
            }

            Spacer(Modifier.height(m.u * 4))
            CoverSyncPanel(coverSync, m, small)
        }
    }

    // ---- ScreenScraper ------------------------------------------------------------

    /** Sign in / out of ScreenScraper, videos on / off, and a media pass over the library now. */
    @Composable
    private fun ScreenScraperScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        Column(modifier = Modifier.fillMaxWidth().verticalScroll(rememberScrollState())) {
            Hint(
                tr("ScreenScraper.fr has box art, screenshots, title screens, logos, videos and each game's story. With your free account, Ropeaway fetches them once per game and keeps them on the device. Its box art comes first for library covers, and with two screens the launcher shows the game you're on, in full, on the other one."),
                m, small,
            )
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(horizontal = m.u * 4)) {
                    ScreenScraperAccountPanel(
                        ssLogin, m, small,
                        onSignIn = { ssLogin.signIn(prefs, { r -> runOnUiThread { r() } }) { revision++; startCoverSync(replace = false) } },
                        onSignOut = { ssLogin.signOut(prefs); revision++ },
                        onSignUp = { openUrl(ScreenScraperClient.SIGN_UP_PAGE) },
                    )
                }
            }
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column {
                    // Videos are a few MB a game: the launcher plays them, nothing else needs them.
                    OptionLine(tk("DOWNLOAD VIDEOS"), if (prefs.screenScraperVideos) tk("ON") else tk("OFF"), selected = false, m, divider = true) {
                        prefs.screenScraperVideos = !prefs.screenScraperVideos
                        revision++
                    }
                    Row(
                        Modifier.fillMaxWidth().padding(m.u * 4),
                        horizontalArrangement = Arrangement.spacedBy(m.u * 4),
                    ) {
                        OptionButton(
                            if (coverSync.running) tk("FETCHING…") else tr("FETCH MEDIA NOW"), m, emphasis = true,
                            enabled = !coverSync.running && ssLogin.signedInAs != null,
                            onClick = { startCoverSync(replace = false) },
                        )
                        Spacer(Modifier.weight(1f))
                        OptionButton(
                            tk("REPLACE ALL"), m, enabled = !coverSync.running && ssLogin.signedInAs != null,
                            onClick = { confirmReplaceAll = true },
                        )
                    }
                }
            }
            Spacer(Modifier.height(m.u * 4))
            CoverSyncPanel(coverSync, m, small)
        }
    }

    /** Settings > ScreenScraper's sign-in (internal for ui-preview). */
    internal val ssLogin by lazy { ScreenScraperLogin.of(prefs) }

    /** A key field's title with GET KEY beside it, opening the site's page for that key. */
    @Composable
    private fun KeyLabel(label: String, m: GbaTextMetrics, small: GbaTextMetrics, onGetKey: () -> Unit) {
        Row(
            verticalAlignment = Alignment.CenterVertically,
            modifier = Modifier.padding(horizontal = m.u * 4, vertical = m.u * 2),
        ) {
            GbaText(label, OptionColors.label, OptionColors.labelShadow, m)
            Spacer(Modifier.width(m.u * 6))
            OptionButton(tr("GET KEY"), small, onClick = onGetKey)
        }
    }

    // On the activity so the REPLACE ALL confirm (drawn over the whole screen from Root) can start it.
    private val coverSync = CoverSync()
    private var confirmReplaceAll by mutableStateOf(false)

    private fun startCoverSync(replace: Boolean) = coverSync.start(this, prefs, replace)

    // ---- hotkeys / game buttons -------------------------------------------

    /** A hotkey bound to [keys] - asked first when other hotkeys have exactly that chord (MOVE takes it off them). */
    private fun bindHotkey(action: Hotkeys.Action, keys: List<Int>) {
        val taken = Hotkeys.clashes(Hotkeys.load(filesRoot).rawBindings, action, keys.map { Hotkeys.keyName(it) })
        if (taken.isEmpty()) Hotkeys.setBinding(filesRoot, action, keys)
        else hotkeyClash = HotkeyClash(action, keys, taken)
        revision++
    }

    @Composable
    private fun HotkeysScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        val hotkeys = remember(revision) { Hotkeys.load(filesRoot) }
        Column(modifier = Modifier.fillMaxWidth()) {
            Hint(
                tr("Tap a hotkey, then press one or more keys/buttons together and release — e.g. hold Select and tap R1 for a chord. BACK cancels."),
                m, small,
            )
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                Column(Modifier.verticalScroll(rememberScrollState())) {
                    // Off, the binds stay as they are, greyed out, and every key goes to the game.
                    val on = prefs.hotkeysEnabled
                    OptionLine(
                        tk("HOTKEYS"), if (on) tk("ON") else tk("OFF"), selected = false, m, height = m.rowHeight * 1.2f,
                        labelWeight = 0.5f, divider = true,
                    ) { capture.cancel(); prefs.hotkeysEnabled = !on; revision++ }
                    Hotkeys.Action.entries.forEachIndexed { i, action ->
                        KeyBindRow(
                            action.title, hotkeys.rawBindings[action], capture, m, small,
                            divider = i < Hotkeys.Action.entries.lastIndex, enabled = on, labelBadge = action.badge,
                        ) {
                            com.pokedaisy.app.companion.KeyCapture.Request(
                                action.title, chord = true,
                                onDone = { keys -> bindHotkey(action, keys) },
                                // CLEAR leaves it unbound ("-").
                                onClear = { Hotkeys.clearBinding(filesRoot, action); revision++ },
                            )
                        }
                    }
                }
            }
        }
    }

    @Composable
    private fun ControlsScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        val ctrls = remember(revision) { GbaControls.rawBindings(filesRoot) }
        Column(modifier = Modifier.fillMaxWidth()) {
            Hint(tr("Which physical button is each GBA button. The D-pad and analog stick are fixed."), m, small)
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                Column(Modifier.verticalScroll(rememberScrollState())) {
                    // Every game's buttons, then the DS games' and the GBA / Game Boy games' own.
                    GbaControls.Group.entries.forEach { group ->
                        com.pokedaisy.app.companion.ui.GroupTitleLine(group.title, m, first = group == GbaControls.Group.ALL)
                        val btns = GbaControls.Btn.entries.filter { it.group == group }
                        btns.forEachIndexed { i, btn ->
                            KeyBindRow(
                                btn.title, ctrls[btn], capture, m, small,
                                divider = i < btns.lastIndex,
                                subtitle = btn.subtitle, labelBadge = btn.badge,
                            ) { controlRequest(btn) }
                        }
                    }
                }
            }
        }
    }

    private fun controlRequest(btn: GbaControls.Btn) = com.pokedaisy.app.companion.KeyCapture.Request(
        btn.title, chord = false,
        onDone = { keys -> GbaControls.setBinding(filesRoot, btn, keys.first()); revision++ },
        onClear = if (btn.canClear) ({ GbaControls.clearBinding(filesRoot, btn); revision++ }) else null,
    )

    // ---- folders --------------------------------------------------------

    /** FOLDERS: a row for each kind of folder, each on its own page (it was one long page of all four). */
    private fun folderRows(): List<SettingRow> {
        @Suppress("UNUSED_EXPRESSION") folderTick
        val roms = prefs.romsFolders
        val extra = prefs.extraSaveDirs
        val states = statesDir.walkTopDown().filter { it.isFile }.sumOf { it.length() }
        return listOf(
            SettingRow(
                tk("ROMS FOLDERS"), if (roms.isEmpty()) tk("NONE") else roms.size.toString(), opensPage = true,
                subtitle = "Where the library finds your games", labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.ROMS_FOLDERS),
            ) { screen = Screen.ROMS_FOLDERS },
            SettingRow(
                tk("GAME SAVES"),
                when { prefs.savesBesideGame -> tk("BESIDE THE GAME"); prefs.savesDirOverride == null -> tk("DEFAULT"); else -> tk("CUSTOM") },
                opensPage = true, subtitle = "Where new saves go",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SAVES_BESIDE_GAME),
            ) {
                screen = Screen.SAVES_FOLDER
            },
            SettingRow(tk("ALSO LOOK IN"), if (extra.isEmpty()) tk("NONE") else extra.size.toString(), opensPage = true, subtitle = "More folders to find a game's save in") {
                screen = Screen.SAVE_SEARCH
            },
            SettingRow(
                tk("SAVE BACKUPS"), if (prefs.saveBackups) tk("ON") else tk("OFF"), opensPage = true,
                subtitle = "A copy of the save each time a game starts",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SAVE_BACKUPS),
            ) { screen = Screen.BACKUPS },
            syncFolderRow(),
            SettingRow(
                tk("UPDATE ES-DE"), if (prefs.esDeAutoExport) tk("ON") else tk("OFF"),
                subtitle = "Names and covers go to ES-DE each time your folders are checked",
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.ESDE_EXPORT),
            ) {
                prefs.esDeAutoExport = !prefs.esDeAutoExport
                folderTick++
            },
            SettingRow(tk("SAVE STATES"), humanSize(states), opensPage = true) { screen = Screen.STATES_FOLDER },
        )
    }

    private val statesDir by lazy { File(getExternalFilesDir(null), "states").apply { mkdirs() } }

    /** ROMS FOLDERS: the linked folders, each with its games' count. No file list or delete buttons here - those
     * are the player's own files, not ours. */
    @Composable
    private fun RomsFoldersScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        val tick = folderTick
        val pick = rememberLauncherForActivityResult(StorageAccess.PickFolder()) { uri ->
            val path = pickedFolder(uri) ?: return@rememberLauncherForActivityResult
            val folders = prefs.romsFolders
            val already = RomFolder.coveredBy(folders, path)
            if (already != null) {
                Toast.makeText(this, if (already == RomFolder.folderPath(path)) tr("That folder is already linked") else tr("Already linked through {0}", already), Toast.LENGTH_LONG).show()
                return@rememberLauncherForActivityResult
            }
            prefs.romsFolders = RomFolder.withFolder(folders, path)
            rescanRomsFolder()
        }
        val folders = remember(tick) { prefs.romsFolders }
        val counts = remember(tick, folders) { folders.associateWith { RomFolder.found(this@SettingsActivity, prefs, it).size } }
        Column(Modifier.fillMaxWidth().verticalScroll(rememberScrollState())) {
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(horizontal = m.u * 4)) {
                    GbaText(
                        tr("Link the folders you keep your games in: their supported ROMs join the library and play from there."),
                        OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE,
                    )
                    GbaText(
                        tr("You can add several. Picking just the folders with your games (gba, gbc, nds) is quicker to look through than one big folder of everything."),
                        OptionColors.muted, OptionColors.mutedShadow, small, maxLines = Int.MAX_VALUE, modifier = Modifier.padding(top = m.u * 2),
                    )
                    if (folders.isNotEmpty()) {
                        GbaText(
                            if (romsScanning) tr("LOOKING FOR GAMES…")
                            else tr("{0} GAME(S) IN THE LIBRARY · CHECKED FOR NEW ONES EACH TIME THE APP OPENS", counts.values.sum()),
                            OptionColors.muted, OptionColors.mutedShadow, small, maxLines = Int.MAX_VALUE, modifier = Modifier.padding(top = m.u * 2),
                        )
                    }
                    folders.forEach { d ->
                        Row(Modifier.fillMaxWidth().padding(top = m.u * 4), verticalAlignment = Alignment.CenterVertically) {
                            Column(Modifier.weight(1f)) {
                                GbaText(shortPath(d), OptionColors.label, OptionColors.labelShadow, small, maxLines = 2)
                                GbaText(tr("{0} GAME(S)", counts[d] ?: 0), OptionColors.muted, OptionColors.mutedShadow, small)
                            }
                            Spacer(Modifier.width(m.u * 4))
                            OptionButton(tk("REMOVE"), small, enabled = !romsScanning, onClick = {
                                prefs.romsFolders = prefs.romsFolders - d
                                RomFolder.forgetLater(this@SettingsActivity, d)
                                folderTick++
                            })
                        }
                    }
                    Row(
                        modifier = Modifier.padding(vertical = m.u * 4),
                        horizontalArrangement = Arrangement.spacedBy(m.u * 4),
                    ) {
                        OptionButton(if (folders.isEmpty()) tk("CHOOSE FOLDER") else tk("ADD FOLDER"), small, enabled = !romsScanning, onClick = { pickFolder(pick) })
                        if (folders.isNotEmpty()) {
                            OptionButton(tk("RESCAN"), small, enabled = !romsScanning, onClick = { rescanRomsFolder() })
                        }
                    }
                }
            }
        }
    }

    /** GAME SAVES' SAVES GO row (the pixel page and the looks'). */
    private fun savesGoRows(): List<SettingRow> {
        val beside = prefs.savesBesideGame
        return listOf(
            SettingRow(
                tk("SAVES GO"), if (beside) tk("BESIDE THE GAME") else tk("SAVES FOLDER"),
                labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SAVES_BESIDE_GAME),
                subtitle = if (beside) "Game.gba saves as Game.sav in the same folder" else "Every new save goes to the folder below",
            ) {
                selector = Selector(tk("SAVES GO"), listOf(tk("BESIDE THE GAME"), tk("SAVES FOLDER")), if (beside) tk("BESIDE THE GAME") else tk("SAVES FOLDER")) {
                    prefs.savesBesideGame = it == tk("BESIDE THE GAME")
                    revision++
                    folderTick++
                }
            },
        )
    }

    /** GAME SAVES: where new saves go. SAVES GO: beside each game's ROM (the default, like most emulators, so every
     * device pointed at the same synced ROMs folder shares one save), or the saves folder below (the app's own unless
     * the player picked one). A save found elsewhere is still played where it is ([SavesLocation.saveFor]). */
    @Composable
    private fun SavesFolderScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val tick = folderTick
        val savesDir = remember(tick) { SavesLocation.dir(this@SettingsActivity, prefs) }
        val pick = rememberLauncherForActivityResult(StorageAccess.PickFolder()) { uri ->
            val path = pickedFolder(uri) ?: return@rememberLauncherForActivityResult
            prefs.savesDirOverride = path
            prefs.savesBesideGame = false   // picking a folder means "my saves go here"
            folderTick++
        }
        val rows = savesGoRows()
        // GroupedRows scrolls by itself: it can't sit in a vertically scrolling Column (an infinite height crashes it),
        // so the saves folder goes in its footer, the way SAVE BACKUPS shows its folder.
        val ctx = LocalContext.current
        Column(Modifier.fillMaxWidth()) {
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() }, footer = {
                    Column(Modifier.padding(horizontal = m.u * 8).padding(top = m.u * 4)) {
                        GbaText(tr("SAVES FOLDER"), OptionColors.label, OptionColors.labelShadow, m)
                        GbaText(savesDir.absolutePath, OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 3)
                        Row(
                            modifier = Modifier.padding(vertical = m.u * 4),
                            horizontalArrangement = Arrangement.spacedBy(m.u * 4),
                        ) {
                            OptionButton(tk("CHANGE FOLDER"), small, onClick = { pickFolder(pick) })
                            if (prefs.savesDirOverride != null) {
                                OptionButton(tk("USE DEFAULT"), small, onClick = { prefs.savesDirOverride = null; folderTick++ })
                            }
                            OptionButton(tk("COPY PATH"), small, onClick = { copyPath(ctx, savesDir.absolutePath) })
                        }
                        GbaText(
                            tr("A save that is already somewhere else (beside the ROM, in this folder or in ALSO LOOK IN) keeps being played right there. Saves the app kept in its own folder move beside their game the next time it starts, and the old copy is kept."),
                            OptionColors.muted, OptionColors.mutedShadow, small, maxLines = Int.MAX_VALUE,
                            modifier = Modifier.padding(bottom = m.u * 4),
                        )
                    }
                })
            }
        }
    }

    /** ALSO LOOK IN's page. */
    @Composable
    private fun AlsoLookInScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        val pick = rememberLauncherForActivityResult(StorageAccess.PickFolder()) { uri ->
            val path = pickedFolder(uri) ?: return@rememberLauncherForActivityResult
            prefs.extraSaveDirs = prefs.extraSaveDirs + path
            folderTick++
        }
        Column(Modifier.fillMaxWidth().verticalScroll(rememberScrollState())) {
            AlsoLookInSection(folderTick, m, small, onAdd = { pickFolder(pick) })
        }
    }

    /** SAVE STATES: the app's own states, every file with its delete button. */
    @Composable
    private fun StatesFolderScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        Column(Modifier.fillMaxWidth().verticalScroll(rememberScrollState())) {
            FolderSection(null, statesDir, folderTick, m, small)
        }
    }

    /** SAVE BACKUPS' rows (the pixel page and the looks'). */
    private fun backupRows(): List<SettingRow> {
        val on = prefs.saveBackups
        val keep = prefs.saveBackupsKeep
        return listOf(
            SettingRow(tk("BACKUPS"), if (on) tk("ON") else tk("OFF"), subtitle = "A copy of the save each time a game starts") {
                prefs.saveBackups = !on
                backupsChanged()
            },
            SettingRow(tk("KEEP PER GAME"), keep.toString(), enabled = on, subtitle = "The oldest go when a new one is made") {
                selector = Selector(tk("KEEP PER GAME"), SaveBackups.KEEP_CHOICES.map { it.toString() }, keep.toString()) {
                    prefs.saveBackupsKeep = it.toInt()
                    backupsChanged()
                }
            },
        )
    }

    /** SAVE BACKUPS: the copy of the save each game's start takes ([SaveBackups]) - on or off, how many a game
     * keeps and where they go. The save editor backs up whatever this says. */
    @Composable
    private fun SaveBackupsScreen(m: GbaTextMetrics, small: GbaTextMetrics) {
        @Suppress("UNUSED_EXPRESSION") revision
        val tick = folderTick
        val pick = rememberLauncherForActivityResult(StorageAccess.PickFolder()) { uri ->
            val path = pickedFolder(uri) ?: return@rememberLauncherForActivityResult
            prefs.saveBackupsDir = path
            backupsChanged()
        }
        val on = prefs.saveBackups
        val folder = remember(tick) { prefs.saveBackupsDir }
        val rows = backupRows()
        val ctx = LocalContext.current
        Column(Modifier.fillMaxWidth()) {
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f, fill = false)) {
                GroupedRows(rows, m, cursor = -1, onClick = { rows[it].onClick() }, footer = {
                    // Level with the rows' labels.
                    Column(Modifier.padding(horizontal = m.u * 8).padding(top = m.u * 4)) {
                        GbaText(tr("BACKUP FOLDER"), OptionColors.label, OptionColors.labelShadow, m)
                        if (folder == null) {
                            GbaText(
                                tr("Beside each save, in a {0} folder.", SaveBackups.DIR_NAME),
                                OptionColors.muted, OptionColors.mutedShadow, small, maxLines = Int.MAX_VALUE,
                            )
                        } else {
                            GbaText(folder, OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 3)
                        }
                        GbaText(
                            tr("Backups made before a change stay where they are, and RESTORE BACKUP still finds them."),
                            OptionColors.muted, OptionColors.mutedShadow, small, maxLines = Int.MAX_VALUE,
                            modifier = Modifier.padding(top = m.u * 2),
                        )
                        Row(
                            modifier = Modifier.padding(vertical = m.u * 4),
                            horizontalArrangement = Arrangement.spacedBy(m.u * 4),
                        ) {
                            OptionButton(tk("CHANGE FOLDER"), small, enabled = on, onClick = { pickFolder(pick) })
                            if (folder != null) {
                                OptionButton(tk("USE DEFAULT"), small, enabled = on, onClick = { prefs.saveBackupsDir = null; backupsChanged() })
                                OptionButton(tk("COPY PATH"), small, onClick = { copyPath(ctx, folder) })
                            }
                        }
                    }
                })
            }
        }
    }

    /** SYNC FOLDER: OFF, or the folder each game's save is synced through ([SaveSync]); a tap picks a folder or turns
     * it off. */
    private fun syncFolderRow(): SettingRow {
        val dir = prefs.saveSyncDir
        return SettingRow(
            tk("SYNC FOLDER"), dir?.let { shortPath(it) } ?: tk("OFF"),
            subtitle = "Keeps each game's save in a folder another app syncs between your devices",
            labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.SAVE_SYNC),
        ) {
            val pick = if (dir == null) tk("CHOOSE FOLDER") else tk("CHANGE FOLDER")
            selector = Selector(
                tk("SYNC FOLDER"), listOf(pick, tk("OFF")), if (dir == null) tk("OFF") else pick,
                detail = {
                    if (it == tk("OFF")) tr("Saves stay on this device only")
                    else tr("Syncthing, or a cloud drive's folder")
                },
            ) {
                if (it == tk("OFF")) { prefs.saveSyncDir = null; folderTick++ } else pickFolder(pickSyncFolder)
            }
        }
    }

    /** A SAVE BACKUPS choice changed: the next game's start reads it from [SaveBackups.settings]. */
    private fun backupsChanged() {
        SaveBackups.settings = SaveBackups.Settings.from(prefs)
        revision++
        folderTick++
    }

    private var romsScanning by mutableStateOf(false)

    /** A folder added while a scan runs: scan again once it's done. */
    private var rescanAgain = false

    private fun rescanRomsFolder() {
        if (romsScanning) { rescanAgain = true; return }
        romsScanning = true
        folderTick++
        Thread({
            RomFolder.scan(this, prefs)
            runOnUiThread {
                romsScanning = false
                folderTick++
                if (rescanAgain) { rescanAgain = false; rescanRomsFolder() }
            }
        }, "pokedaisy-rom-scan").apply { isDaemon = true; start() }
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

    /** Needs "All files access" first (games and saves are opened by raw path,
     * which scoped storage otherwise blocks outside this app's own sandbox). */
    private fun pickFolder(launcher: androidx.activity.result.ActivityResultLauncher<Uri?>) {
        if (!StorageAccess.hasAllFilesAccess(this)) {
            StorageAccess.requestAllFilesAccess(this)
            Toast.makeText(this, tr("Grant \"All files access\", then tap the button again"), Toast.LENGTH_LONG).show()
            return
        }
        launcher.launch(null)
    }

    /** More folders a game's save is looked for in ([SavesLocation.saveFor]), e.g. RetroArch's per-core ones. */
    @Composable
    private fun AlsoLookInSection(tick: Int, m: GbaTextMetrics, small: GbaTextMetrics, onAdd: () -> Unit) {
        val dirs = remember(tick) { prefs.extraSaveDirs }
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(horizontal = m.u * 4)) {
                GbaText(
                    tr("A game's save found in one of these folders is played and saved right there, so another emulator keeps seeing it. New saves go to the GAME SAVES folder. A game can have its own folder too: SAVE FOLDER in its library menu."),
                    OptionColors.muted, OptionColors.mutedShadow, small, maxLines = Int.MAX_VALUE,
                )
                dirs.forEach { d ->
                    Row(Modifier.fillMaxWidth().padding(top = m.u * 3), verticalAlignment = Alignment.CenterVertically) {
                        GbaText(d, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 2)
                        Spacer(Modifier.width(m.u * 4))
                        OptionButton(tk("REMOVE"), small, onClick = { prefs.extraSaveDirs = prefs.extraSaveDirs - d; folderTick++ })
                    }
                }
                Row(modifier = Modifier.padding(vertical = m.u * 4)) {
                    OptionButton(tk("ADD FOLDER"), small, onClick = onAdd)
                }
            }
        }
    }

    @Composable
    private fun FolderSection(
        /** Null: the page's own title says what it is. */
        title: String?,
        dir: File,
        tick: Int,
        m: GbaTextMetrics,
        small: GbaTextMetrics,
        extraButtons: @Composable () -> Unit = {},
    ) {
        val ctx = LocalContext.current
        // Listed off the UI thread, sizes with it: a big synced saves folder walked during composition (and every file's
        // size read again on each recomposition) froze Settings until Android called it not responding (Crashlytics, 1.3.3).
        val listing by produceState<List<Pair<File, Long>>?>(null, tick, dir) {
            value = kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.IO) {
                // Hidden folders skipped: a synced saves folder's .stversions / .stfolder hold every old copy.
                dir.walkTopDown().onEnter { it == dir || !it.name.startsWith(".") }
                    .filter { it.isFile && !it.name.startsWith(".") }.sortedBy { it.relativeToOrSelf(dir).path }
                    .map { it to it.length() }.toList()
            }
        }
        val files = listing.orEmpty()
        val total = files.sumOf { it.second }
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(horizontal = m.u * 4)) {
                title?.let { GbaText(it, OptionColors.label, OptionColors.labelShadow, m) }
                GbaText(dir.absolutePath, OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 3)
                if (listing != null) {
                    GbaText(tr("{0} FILE(S) · {1}", files.size, humanSize(total)), OptionColors.muted, OptionColors.mutedShadow, small)
                }
                Row(
                    modifier = Modifier.padding(vertical = m.u * 4),
                    horizontalArrangement = Arrangement.spacedBy(m.u * 4),
                ) {
                    OptionButton(tk("COPY PATH"), small, onClick = { copyPath(ctx, dir.absolutePath) })
                    extraButtons()
                }

                if (listing == null) {
                    // Still listing: nothing yet.
                } else if (files.isEmpty()) {
                    GbaText(tr("(EMPTY)"), OptionColors.muted, OptionColors.mutedShadow, small)
                } else {
                    files.forEach { (f, size) ->
                        Row(
                            modifier = Modifier.fillMaxWidth().padding(top = m.u * 2),
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            GbaText(f.relativeToOrSelf(dir).path, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f))
                            GbaText(humanSize(size), OptionColors.muted, OptionColors.mutedShadow, small)
                            Box(
                                modifier = Modifier.clip(PixelRoundedShape(4.dp))
                                    .clickable { deletingFile = f }.padding(6.dp),
                            ) {
                                Icon(Icons.Filled.Delete, tr("Delete {0}", f.name), tint = OptionColors.value, modifier = Modifier.size(small.lineHeight))
                            }
                        }
                    }
                }
            }
        }
    }

    private fun copyPath(ctx: Context, path: String) {
        (ctx.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager)
            .setPrimaryClip(ClipData.newPlainText("folder", path))
        Toast.makeText(ctx, tr("Path copied"), Toast.LENGTH_SHORT).show()
    }

    companion object {
        private val FOLDER_PAGES = setOf(Screen.ROMS_FOLDERS, Screen.SAVES_FOLDER, Screen.SAVE_SEARCH, Screen.STATES_FOLDER, Screen.BACKUPS)
        val RATES = floatArrayOf(0f, 1.5f, 2f, 3f, 4f, 5f, 6f, 8f, 10f)
        const val REPO_URL = "https://github.com/otherwurld/ropeaway"
        /** A ROM path: open straight on that game's CHEATS (its library menu). */
        const val EXTRA_CHEATS_ROM = "cheats_rom"
        /** Opens one page alone ([SCREEN_HELP]: the manual); BACK finishes. */
        const val EXTRA_SCREEN = "screen"
        const val SCREEN_HELP = "HELP"
        /** Opened as the library's SETTINGS tab (its rail / bar, its header over HOME). */
        const val EXTRA_TAB = "tab"
        /** With [EXTRA_TAB]: the library's TOOLS hold a NEW tool. */
        const val EXTRA_TOOLS_NEW = "tools_new"
        /** The result's library place to show (a [com.pokedaisy.app.companion.ui.LibrarySection]'s name). */
        const val EXTRA_SECTION = "section"
        /** [EXTRA_SCREEN]: FOLDERS > ROMS FOLDERS alone (the library's + > MANAGE ROMS FOLDERS). */
        const val SCREEN_ROMS_FOLDERS = "ROMS_FOLDERS"
        /** Cheat files are text; anything bigger isn't one. */
        const val MAX_CHEAT_FILE = 1 shl 20
        /** Retail Emerald is 16 MB: the only size worth hashing for co-op. */
        const val EMERALD_ROM_BYTES = 16L * 1024 * 1024
        /** One picked overlay file at most (read into memory; a pack of a few 4K borders is ~20 MB). */
        const val MAX_OVERLAY_FILE = 64L * 1024 * 1024

        private val cheatCrcs = java.util.concurrent.ConcurrentHashMap<String, String>()

        /** [rom]'s CRC32 ([SaveStates.crc32], the key of its cheats like its states), remembered
         * by path + size + mtime. Not on the UI thread. */
        fun cheatCrcOf(rom: File): String? {
            val key = "${rom.absolutePath}|${rom.length()}|${rom.lastModified()}"
            cheatCrcs[key]?.let { return it }
            return runCatching { SaveStates.crc32(rom) }.getOrNull()?.also { cheatCrcs[key] = it }
        }

        /** What IMPORT FILE says once it's done (null: the file couldn't be read). */
        fun cheatImportNotice(r: CheatStore.Import?): Pair<String, String> = when {
            r == null -> tk("CAN'T READ THAT FILE") to tr("Pick a RetroArch .cht or an mGBA .cheats file.")
            r.added == 0 && r.badCheats == 0 && r.duplicates == 0 ->
                tk("NO CHEATS FOUND") to tr("That file has no cheats in a format Ropeaway reads (RetroArch .cht, mGBA .cheats).")
            else -> (if (r.added == 0) tk("NO CHEATS ADDED") else tr("{0} CHEATS ADDED", r.added)) to listOfNotNull(
                tr("They start OFF: tap one to turn it on.").takeIf { r.added > 0 },
                tr("{0} left out: mGBA can't read {1} of their code lines.", r.badCheats, r.badLines).takeIf { r.badCheats > 0 },
                tr("{0} were already in the list.", r.duplicates).takeIf { r.duplicates > 0 },
            ).joinToString(" ")
        }
        const val COFFEE_URL = "https://buymeacoffee.com/lidor30g"

        fun rateLabel(v: Float) = if (v <= 0f) tk("INFINITE") else if (v % 1f == 0f) "${v.toInt()}×" else "$v×"

        fun humanSize(bytes: Long): String = when {
            bytes >= 1 shl 20 -> "%.1f MB".format(bytes / 1048576.0)
            bytes >= 1 shl 10 -> "%.1f KB".format(bytes / 1024.0)
            else -> "$bytes B"
        }
    }
}

package com.pokedaisy.app.companion.ui

import com.pokedaisy.app.companion.SkinSystem

import com.pokedaisy.app.companion.NewFeatures
import com.pokedaisy.app.companion.zoomLabel

import com.pokedaisy.app.companion.data.LookChar
import com.pokedaisy.app.companion.ui.theme.DarkMode
import com.pokedaisy.app.companion.i18n.L10n
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.SideEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import com.pokedaisy.app.GbaControls
import com.pokedaisy.app.Hotkeys
import com.pokedaisy.app.companion.SCENE_SPEEDS
import com.pokedaisy.app.companion.data.WildEncounters
import com.pokedaisy.app.companion.COMPANION_TABS
import com.pokedaisy.app.companion.CompanionSettings
import com.pokedaisy.app.companion.KeyCapture
import com.pokedaisy.app.companion.BattleStyle
import com.pokedaisy.app.companion.FfMode
import com.pokedaisy.app.companion.GameAspect
import com.pokedaisy.app.companion.hasGrid
import com.pokedaisy.app.companion.next
import com.pokedaisy.app.companion.FfMusicMode
import com.pokedaisy.app.companion.MAX_BAR_TABS

private val FF_RATES = floatArrayOf(0f, 1.5f, 2f, 3f, 4f, 5f, 6f, 8f, 10f)

/** SETTINGS > STATUS BAR's choices: off, over the game, over the companion's tabs. */
internal val STATUS_BAR_PLACES = listOf(tk("OFF"), tk("GAME"), tk("COMPANION"))

internal fun statusBarLabel(on: Boolean, onCompanion: Boolean) = STATUS_BAR_PLACES[if (!on) 0 else if (onCompanion) 2 else 1]

internal enum class Page(val title: String) { HOME(tk("SETTINGS")), TABS(tk("TAB BAR")), HOME_TAB(tk("HOME TAB")), BUTTONS(tk("GAME BUTTONS")), HOTKEYS(tk("HOTKEYS")), SHADERS(tk("SHADERS")), FIELD_HUD(tk("HUD")), QUICK_MENU(tk("QUICK MENU")), TOUCH(tk("TOUCH CONTROLS")), SPEED(tk("SPEED OPTIONS")), DISPLAY(tk("DISPLAY OPTIONS")), CHEATS(tk("CHEATS")), TWEAKS(tk("TWEAKS")), COOP_PARTNERS(tk("PARTNERS")), HELP(tk("HELP")), POWER(tk("EDIT PROFILES")), OVERWORLD(tk("OVERWORLD DETAILS")), BATTLE(tk("BATTLE DETAILS")), CARDS(tk("CARD PLACES")) }

/** Where BACK from a page goes: SHADERS opens from DISPLAY OPTIONS, the rest from HOME. */
internal val Page.parent: Page get() = if (this == Page.SHADERS) Page.DISPLAY else Page.HOME

/**
 * The bottom-screen SETTINGS tab, laid out like FireRed's OPTION screen over
 * the game's own party-menu backdrop: every setting is a `LABEL  VALUE` row.
 * Tapping an on/off row flips it; rows with more choices (FF SPEED, FF MODE,
 * SHOW) open a pick-one list ([OptionSelector]) instead of stepping
 * through every value. Key bindings are two sub-pages ending in CANCEL, like
 * the game's own list; a tap on a binding waits for the keys themselves
 * ([CompanionSettings.keyCapture]: Screen-2 gets no key events, so the game's
 * activity takes them and asks for them over the game).
 *
 * TAB BAR picks which tabs sit on the tab bar (the rest open from the MORE
 * tab) and reports each change through [onTabsChanged]. CLOSE GAME / RESTART GAME are pinned under the scrolling list. Only the tabs this
 * game has ([availableTabs], ids) count towards the bar's [MAX_BAR_TABS].
 * The options come in titled groups (fast-forward, controls, companion, screen).
 */
@Composable
fun CompanionSettingsScreen(
    settings: CompanionSettings?,
    availableTabs: List<String> = COMPANION_TABS,
    onTabsChanged: (List<String>) -> Unit = {},
    /** A sub-page to open on (a [Page] name, "CHEATS") - for screenshot tests. */
    initialPage: String? = null,
    /** Where SETTINGS was (page, row, scroll), held by CompanionScreen so another tab and back keeps it. */
    ui: SettingsUiState = remember { SettingsUiState(initialPage) },
    /** The game's status bar is drawn over the companion's tabs (it shows the game and battery). */
    statusBarShown: Boolean = false,
    /** A ROM the app doesn't know: the game it's read as (BEST EFFORT), a GAME row at the top; [onPlaysAs] opens the picker. */
    playsAs: String? = null,
    /** AUTO (AutoCompanion.kt): the game is read from what the scan found in it, shown as PLAYS AS: AUTO. */
    auto: Boolean = false,
    onPlaysAs: () -> Unit = {},
) {
    val m = rememberGbaTextMetrics()
    var page by ui::page
    // Settings aren't Compose state: bump this after each change to redraw the values.
    var tick by remember { mutableStateOf(0) }
    // HOME starts with a group title, so its first row is index 1. HOME's cursor and
    // scroll outlive its sub-pages: coming back lands on the row that opened one.
    var homeCursor by ui::homeCursor
    // GAME BUTTONS opens on a group title (ALL GAMES): its cursor starts on the row under it, like HOME's.
    var pageCursor by remember(page) { mutableStateOf(if (page == Page.BUTTONS) 1 else 0) }
    val cursor = if (page == Page.HOME) homeCursor else pageCursor
    fun moveCursor(i: Int) { if (page == Page.HOME) homeCursor = i else pageCursor = i }
    val homeScroll = ui.homeScroll
    // GAME BUTTONS / HOTKEYS: a row waiting for keys. Leaving the page (or SETTINGS) stops waiting.
    val capture = settings?.keyCapture
    val capturing = capture?.request
    val capturedKeys = capture?.keys
    DisposableEffect(page, capture) { onDispose { capture?.cancel() } }
    // HOTKEYS: the column a row is waiting for keys for (true: the controller's), and whether a keyboard is connected
    // (SET KEYBOARD needs one).
    var hotkeyPad by remember { mutableStateOf(true) }
    val keyboard = settings?.hasKeyboard == true
    var confirm by remember { mutableStateOf<Confirm?>(null) }
    var selector by remember { mutableStateOf<Selector?>(null) }
    var levelUpStep by remember { mutableStateOf<LevelUpStep?>(null) }
    // TOUCH CONTROLS > SKINS: the imported skins (read on the way in) and their pick-list.
    val touchSkinUi = remember { TouchSkinUi() }
    val touchSkins = remember(settings, page) { if (page == Page.TOUCH) settings?.touchSkins.orEmpty() else emptyList() }

    // The games' own spelling: "POKéMON", not "POKÉMON".
    val gameName = settings?.gameName?.uppercase()?.replace('É', 'é') ?: ""
    Box(Modifier.fillMaxSize()) {
        Column(Modifier.fillMaxSize()) {
            // With the status bar over the tabs (STATUS BAR > COMPANION) it already shows the game and
            // the battery: HOME drops its title window, a sub-page keeps just its name and back arrow.
            val trailing = when {
                page == Page.TABS && settings != null -> "${barCount(settings, availableTabs)}/$MAX_BAR_TABS"
                statusBarShown -> null
                else -> gameName.ifEmpty { null }
            }
            if (!(statusBarShown && page == Page.HOME)) {
                // A sub-page's arrow (and BACK, through it) returns to the options.
                val titleM = rememberGbaTextMetrics()
                OptionTitleWindow(page.title, titleM, trailing = trailing, onBack = if (page != Page.HOME) ({ if (page != Page.HELP || !ui.docs.back()) page = page.parent }) else null) {
                    if (!statusBarShown) {
                        Spacer(Modifier.width(titleM.u * 8))
                        BatteryIndicator(titleM)
                    }
                }
                Spacer(Modifier.height(m.u * 4))
            }
            // While a row waits for keys: what to press (the game's screen asks for them too), CLEAR / CANCEL for a touch.
            if (capture != null && capturing != null && (page == Page.BUTTONS || page == Page.HOTKEYS)) {
                OptionListWindow(m, Modifier.fillMaxWidth()) {
                    KeyCaptureBar(capture, capturing, m, rememberGbaTextMetrics(1f), Modifier.padding(horizontal = m.u * 4, vertical = m.u * 2))
                }
                Spacer(Modifier.height(m.u * 4))
            }
            // CO-OP's LINK follows the link: re-read once a second while HOME shows (the retry countdown ticks too).
            if (settings != null && settings.coopEnabled && settings.coopLiveRefresh && page == Page.HOME) {
                LaunchedEffect(settings) { while (true) { kotlinx.coroutines.delay(1000); tick++ } }
            }
            // EDIT LAYOUT saves over the game, outside this page: its revision redraws TOUCH CONTROLS.
            val touchRevision = settings?.touchRevision ?: 0
            val rows = remember(settings, page, tick, availableTabs, playsAs, auto, capturing, capturedKeys, touchRevision, hotkeyPad, keyboard) {
                if (settings == null) return@remember listOf(SettingRow(tk("NO GAME RUNNING"), null) {})
                when (page) {
                    Page.HOME -> (playsAs?.let { game ->
                        listOf(groupTitle(tk("GAME")), SettingRow(tk("PLAYS AS"), game, subtitle = "Which game this ROM is read as", opensPage = true) { onPlaysAs() })
                    } ?: if (auto) listOf(
                        groupTitle(tk("GAME")),
                        SettingRow(
                            tk("PLAYS AS"), tk("AUTO"), subtitle = "PARTY and BAG, found in the hack itself",
                            labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.AUTO_COMPANION),
                        ) {},
                    ) else null).orEmpty() + homeRows(settings, barCount(settings, availableTabs), { tick++ }, { page = it }, { selector = it },
                        { c -> confirm = Confirm(c.title, c.message, c.confirmLabel, c.onConfirm).also { it.cancelLabel = c.cancelLabel; it.onCancel = c.onCancel } },
                        levelUp = { levelUpStep = it })
                    Page.TABS -> COMPANION_TABS.map { id ->
                        val shown = id in settings.companionTabs
                        // A tab this game doesn't have (DEX, GUIDE) keeps its setting for the games that do.
                        if (id !in availableTabs) return@map SettingRow(companionTabLabel(id), tk("N/A"), subtitle = NaReasons.TAB) {}
                        SettingRow(
                            companionTabLabel(id), if (shown) tk("SHOWN") else tk("HIDDEN"),
                            labelBadge = when (id) { "BOXES" -> NewFeatures.badge(NewFeatures.BOXES_TAB); "HUNT" -> NewFeatures.badge(NewFeatures.SHINY_HUNT); "MISSIONS" -> NewFeatures.badge(NewFeatures.MISSIONS); "FAME" -> NewFeatures.badge(NewFeatures.FAME); "JOURNEY" -> NewFeatures.badge(NewFeatures.JOURNEY); "WEEKLY" -> NewFeatures.badge(NewFeatures.WEEKLY); else -> null },
                        ) {
                            val now = settings.companionTabs
                            when {
                                shown -> setTabs(settings, now - id, onTabsChanged)
                                barCount(settings, availableTabs) >= MAX_BAR_TABS -> confirm = Confirm(
                                    tk("TAB BAR IS FULL"),
                                    tr("Up to {0} tabs fit next to SETTINGS. Hide one first - hidden tabs open from MORE.", MAX_BAR_TABS),
                                    tk("OK"), {},
                                )
                                else -> setTabs(settings, now + id, onTabsChanged)
                            }
                            tick++
                        }
                    } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.HOME_TAB -> homeTabRows(settings, availableTabs, { tick++ }) { selector = it } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    // Every game's buttons, then the game running's own group (TO COMPANION only with two screens).
                    Page.BUTTONS -> GbaControls.Group.entries.filter { it == GbaControls.Group.ALL || settings.buttonGroup.let { g -> g == null || g == it } }.flatMap { group ->
                        val btns = GbaControls.Btn.entries.filter {
                            it.group == group && (it != GbaControls.Btn.TO_COMPANION || settings.usesSecondScreen || settings.buttonGroup == null)
                        }
                        listOf(groupTitle(group.title)) + btns.map { btn ->
                            val title = btn.title
                            SettingRow(title, bindingValue(capture, title, settings.gbaControlBindings()[btn]), subtitle = btn.subtitle, labelBadge = btn.badge) {
                                capture?.toggle(title) {
                                    KeyCapture.Request(
                                        title, chord = false,
                                        onDone = { keys -> settings.setGbaControlBinding(btn, KeyCapture.keyName(keys.first())); tick++ },
                                        onClear = if (btn.canClear) ({ settings.clearGbaControlBinding(btn); tick++ }) else null,
                                    )
                                }
                            }
                        }
                    } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    // As Settings > HOTKEYS and the desktop's page: the jobs by group, each with two columns, the
                    // controller's and the keyboard's. A row asks SET CONTROLLER / SET KEYBOARD (with a keyboard) and CLEAR for
                    // a column that has some; what's pressed then replaces only that column. Off, the binds stay as they are,
                    // greyed out, and every key goes to the game.
                    Page.HOTKEYS -> listOf(
                        SettingRow(tk("HOTKEYS"), if (settings.hotkeysEnabled) tk("ON") else tk("OFF")) {
                            settings.setHotkeysEnabled(!settings.hotkeysEnabled); tick++
                        },
                    ) + Hotkeys.GROUPS.flatMap { (group, actions) ->
                        listOf(SettingRow(tk(group), null, header = true, columns = HOTKEY_COLUMNS) {}) + actions.map { action ->
                            val title = action.title
                            val chords = settings.hotkeyBindings()[action].orEmpty()
                            val columns = Hotkeys.columns(chords, "-", { Hotkeys.prettyChord(it).uppercase() }, " / ")
                            // While it waits: the keys held so far, in the column being set.
                            val shown = if (capture != null && capturing != null && capture.isFor(title))
                                columns.toMutableList().also { it[if (hotkeyPad) 0 else 1] = keyCaptureValue(capture, capturing) }
                            else columns
                            SettingRow(title, bindingValue(capture, title, chords), enabled = settings.hotkeysEnabled, labelBadge = action.badge, columns = shown) {
                                fun set(pad: Boolean) = capture?.toggle(title) {
                                    hotkeyPad = pad
                                    KeyCapture.Request(
                                        title, chord = true,
                                        onDone = { keys ->
                                            // A chord another hotkey already has exactly moves only on MOVE.
                                            val names = keys.map(KeyCapture::keyName)
                                            val taken = Hotkeys.clashes(settings.hotkeyBindings(), action, names)
                                            if (taken.isEmpty()) { settings.setHotkeyColumn(action, names); tick++ }
                                            else confirm = Confirm(
                                                tk("KEY IN USE"),
                                                tr("{0} is already {1}. Move it to {2}?", KeyCapture.chordLabel(keys), taken.joinToString(", ") { tr(it.title) }, tr(title)),
                                                tk("MOVE"),
                                            ) { settings.setHotkeyColumn(action, names, taken); tick++ }
                                        },
                                        // CLEAR empties the column being set.
                                        onClear = { settings.clearHotkeyColumn(action, pad); tick++ },
                                    )
                                }
                                // The keyboard's column shows either way (its keys are bound with no keyboard too).
                                val how = Hotkeys.edits(chords, keyboard, keyboardColumn = true)
                                // A second tap while it waits stops waiting, as before.
                                if (capture?.isFor(title) == true || how.size == 1) set(pad = true)
                                else selector = Selector(title, how.map { it.title }, "") { pick ->
                                    val e = how.first { it.title == pick }
                                    if (!e.clear) set(e.pad) else { settings.clearHotkeyColumn(action, e.pad); tick++ }
                                }
                            }
                        }
                    } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.SHADERS -> shaderRows(settings) { tick++ } + SettingRow(tk("CANCEL"), null) { page = Page.DISPLAY }
                    Page.OVERWORLD -> overworldDetailRows(settings) { tick++ } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.BATTLE -> battleDetailRows(settings) { tick++ } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.CARDS -> cardPlaceRows(settings) { tick++ } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.FIELD_HUD -> fieldHudRows(
                        settings.fieldHud, settings.fieldHudStyle,
                        setOn = { settings.setFieldHud(it); tick++ },
                        setStyle = { settings.setFieldHudStyle(it); tick++ },
                    ) + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.QUICK_MENU -> quickMenuRows(
                        settings.quickMenuActions, KeyCapture.labels(settings.hotkeyBindings()[Hotkeys.Action.QUICK_MENU]), settings.quickMenuStyle,
                        settings.quickMenuLabels,
                        setShown = { settings.setQuickMenuActions(it); tick++ },
                        setStyle = { settings.setQuickMenuStyle(it); tick++ },
                        setLabels = { settings.setQuickMenuLabels(it); tick++ },
                        onHotkey = { page = Page.HOTKEYS },
                        hold = settings.quickMenuHold, setHold = { settings.setQuickMenuHold(it); tick++ },
                    ) + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.TOUCH -> touchControlsRows(
                        settings.touchStyle, set = { settings.setTouchStyle(it); tick++ },
                        onEdit = settings::editTouchLayout,
                        underGame = settings.uprightUnderGame, setUnderGame = { settings.setPortraitUnderGame(it); tick++ },
                        expand = settings.gameAspect == GameAspect.WIDE && settings.wideSupported, touchShown = settings.touchControlsShown,
                        skins = touchSkins, skinUi = touchSkinUi,
                        skinSystem = settings.touchStage?.let { if (it.ds) SkinSystem.DS else if (it.gameBoy) SkinSystem.GB else SkinSystem.GBA } ?: SkinSystem.GBA,
                        feel = settings::feelVibration,
                    ) + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.SPEED -> speedRows(settings, { tick++ }, { selector = it }) + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.DISPLAY -> displayRows(settings, { tick++ }, { page = it }, { selector = it }) + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.CHEATS -> cheatRows(settings) { tick++ } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    // Small preferences, each on by default (CompanionTweaks).
                    Page.TWEAKS -> CompanionTweaks.Tweak.entries.map { t ->
                        // LIGHT COMPANION keeps the animations off whatever these say (CompanionTweaks.get).
                        val held = t.motion && com.pokedaisy.app.companion.LightCompanion.on
                        SettingRow(t.label, if (CompanionTweaks.stored(t)) tk("ON") else tk("OFF"),
                                   subtitle = if (held) "Off while LIGHT COMPANION is on" else t.description) {
                            CompanionTweaks[t] = !CompanionTweaks.stored(t)
                            settings.setTweak(t.key, CompanionTweaks.stored(t))
                            tick++
                        }
                    } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.COOP_PARTNERS -> coopPartnerRows(settings.coopPairs) { p ->
                        confirm = Confirm(tk("UNPAIR"), tr("Unpair {0}? You'll need a new invite to play together again.", p.partner.name), tk("UNPAIR")) {
                            settings.coopUnpair(p.ownSave); tick++
                        }
                    } + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.POWER -> editProfilesRows(settings::powerValues, { p, v -> settings.setPowerValues(p, v); tick++ },
                        com.pokedaisy.app.companion.PowerNow.active) + SettingRow(tk("CANCEL"), null) { page = Page.HOME }
                    Page.HELP -> emptyList()
                }
            }
            // A page of its own each time: the rows sit in slots by position, so the row the D-pad had focused on HOME
            // (HUD) kept the focus in the next page's row at the same place - near the bottom of SETTINGS > HUD - while the
            // white cursor showed its top row: DOWN went nowhere, UP walked up from the bottom.
            androidx.compose.runtime.key(page) {
                // HELP: the manual, read from the docs API (no search box: the bottom screen can't host a keyboard).
                if (page == Page.HELP) {
                    val context = androidx.compose.ui.platform.LocalContext.current
                    val source = remember { DocsSources.of(context) }
                    DocsReader(ui.docs, m, source, Modifier.fillMaxWidth().weight(1f), searchable = false)
                } else if (page == Page.TOUCH && settings != null) {
                    // The preview beside / above the rows; it follows each change (tick).
                    @Suppress("UNUSED_EXPRESSION") tick
                    @Suppress("UNUSED_EXPRESSION") touchRevision
                    val style = settings.touchStyle
                    val density = androidx.compose.ui.platform.LocalDensity.current.density
                    val stage = settings.touchStage ?: remember(density) { simulateTouchStage(2400f, 1080f, density.coerceAtLeast(2f)) }
                    val shot = remember(settings) { settings.touchPreviewShot() }
                    TouchControlsPage(
                        stage, style, shot, m, Modifier.fillMaxWidth().weight(1f), underGame = settings.uprightUnderGame == true,
                        expand = settings.gameAspect == GameAspect.WIDE && settings.wideSupported, touchShown = settings.touchControlsShown,
                        skins = touchSkins, skinUi = touchSkinUi, setStyle = { settings.setTouchStyle(it); tick++ },
                    ) { mod ->
                        OptionListWindow(m, mod) {
                            GroupedRows(rows, m, cursor, onClick = { i -> moveCursor(i); rows[i].onClick() }, onFocused = ::moveCursor)
                        }
                    }
                } else DenseText {
                    // The lists a font pixel smaller where there's room (the Thor): more rows on screen. The title keeps its size.
                    val m = rememberGbaTextMetrics()
                    RailedWindow(m, Modifier.fillMaxWidth().weight(1f), rail = page == Page.HOME) {
                    // Rows share out the window's height (big touch targets) down
                    // to a floor, past which the list scrolls instead.
                    // SHADERS too: OptionRows shares the window out, so its 4 rows came out taller than SETTINGS'.
                    // TWEAKS: OptionRows has no subtitle line for each tweak's description; CHEATS' master switch has one too.
                    if (rows.any { it.header } || page == Page.SHADERS || page == Page.DISPLAY || page == Page.TWEAKS || page == Page.CHEATS) {
                        // The row the page was opened for (SWAP SCREENS after the swap): the cursor onto it, scrolled to.
                        val reveal = if (page == Page.HOME) ui.revealRow?.let { r -> rows.indexOfFirst { !it.header && it.label == r } } ?: -1 else -1
                        if (reveal >= 0 && homeCursor != reveal) SideEffect { homeCursor = reveal }
                        GroupedRows(rows, m, cursor, onClick = { i -> moveCursor(i); rows[i].onClick() }, scroll = if (page == Page.HOME) homeScroll else rememberScrollState(),
                            // Cheat names are the player's own, often long: more room before ON / OFF.
                            // HOTKEYS: room for two columns of buttons after the name.
                            labelWeight = when (page) { Page.TWEAKS -> 0.8f; Page.CHEATS -> 0.75f; Page.HOTKEYS -> 0.4f; else -> 0.58f }, reveal = reveal, onRevealed = { ui.revealRow = null },
                            onFocused = ::moveCursor, groupTabs = page == Page.HOME,
                            // Actions, not settings: pinned under the list, out of the way of the options and never a scroll away.
                            pinned = if (page == Page.HOME && settings != null) { {
                                // A summary-window line sets them apart from the rows above.
                                Separator(m, Modifier.fillMaxWidth().padding(start = m.u * 4, end = m.u * 4, top = m.u * 2))
                                // Room around them, so they don't read as one more row of the list.
                                Row(
                                    horizontalArrangement = Arrangement.spacedBy(m.u * 8),
                                    modifier = Modifier.padding(start = m.u * 10, end = m.u * 10, top = m.u * 6, bottom = if (settings.canCloseCompanion) m.u * 4 else m.u * 6),
                                ) {
                                    OptionButton(tk("CLOSE GAME"), m, modifier = Modifier.weight(1f), onClick = {
                                        confirm = Confirm(
                                            tk("CLOSE GAME?"),
                                            if (settings.autoResume) tr("Returns to the ROM list. Progress is saved automatically.")
                                            else tr("Returns to the ROM list. RESUME GAMES is off: progress since your last in-game save will be lost."),
                                            tk("CLOSE"), settings::closeGame,
                                        )
                                    })
                                    OptionButton(tk("RESTART GAME"), m, emphasis = true, modifier = Modifier.weight(1f), onClick = {
                                        confirm = Confirm(
                                            tk("RESTART GAME?"),
                                            if (settings.autoResume) tr("Reboots the game and reloads its save from disk. Unsaved progress is lost.")
                                            else tr("Reboots the game and reloads its save from disk. Progress since your last in-game save will be lost."),
                                            tk("RESTART"), settings::restartGame,
                                        )
                                    })
                                }
                                // Its screen for other apps while the game keeps running; BACK on the game reopens it. Closed while
                                // swapped, this companion is the one over the game: OPEN COMPANION puts it back on its own screen.
                                if (settings.canCloseCompanion) {
                                    val closed = settings.companionClosed
                                    OptionButton(
                                        tk(if (closed) "OPEN COMPANION" else "CLOSE COMPANION"), m,
                                        modifier = Modifier.fillMaxWidth().padding(start = m.u * 10, end = m.u * 10, bottom = m.u * 6),
                                        onClick = if (closed) settings::openCompanion else settings::closeCompanion,
                                    )
                                }
                            } } else null,
                        )
                    } else {
                        OptionRows(
                            rows.mapIndexed { i, row -> Triple(row.label, row.value) { moveCursor(i); row.onClick() } },
                            m, Modifier.fillMaxSize(), selected = cursor, minRow = m.rowHeight * 1.2f,
                            // Cheat names are the player's own, often long: more room before ON / OFF.
                            labelWeight = if (page == Page.CHEATS) 0.75f else 0.58f,
                            valueBadge = { rows[it].badge },
                            enabled = { rows[it].enabled },
                            labelBadge = { rows[it].labelBadge },
                            onFocused = ::moveCursor,
                        )
                    }
                }
                }
            }
        }

        selector?.takeIf { it.tiles }?.let { sel ->
            PlayerLookPicker(
                sel.title, settings?.playerLookOwn, sel.options.drop(1), sel.current.takeIf { it != sel.options.first() }, m,
                onPick = { sel.onPick(it ?: sel.options.first()); selector = null; tick++ },
                onDismiss = { selector = null },
                label = { settings?.playerLookLabel(it) ?: it },
            )
        }
        selector?.takeIf { it.dsLayouts }?.let { sel ->
            DsLayoutPicker(
                com.pokedaisy.app.companion.DsLayout.entries.firstOrNull { it.label == sel.current } ?: com.pokedaisy.app.companion.DsLayout.ONE_SCREEN, m,
                onPick = { sel.onPick(it.label); selector = null; tick++ },
                onDismiss = { selector = null },
                auto = sel.dsAuto, autoOn = sel.current == AUTO_PICK,
                onAuto = { sel.onPick(AUTO_PICK); selector = null; tick++ },
            )
        }
        selector?.takeIf { it.companionViews }?.let { sel ->
            CompanionViewPicker(
                com.pokedaisy.app.companion.CompanionView.entries.firstOrNull { it.label == sel.current } ?: com.pokedaisy.app.companion.CompanionView.DEFAULT, m,
                onPick = { sel.onPick(it.label); selector = null; tick++ },
                onDismiss = { selector = null },
            )
        }
        selector?.takeIf { it.opensAs }?.let { sel ->
            OpensAsPicker(
                com.pokedaisy.app.companion.OpensAs.entries.firstOrNull { it.label == sel.current },
                sel.options.mapNotNull { l -> com.pokedaisy.app.companion.OpensAs.entries.firstOrNull { it.label == l } }, m,
                onPick = { sel.onPick(it.label); selector = null; tick++ },
                onDismiss = { selector = null },
            )
        }
        selector?.slider?.let { read ->
            // Read after every change (tick), so the pop-up shows the value it just moved to.
            val (value, slider) = tick.let { read() }
            OptionSliderPopup(selector!!.title, value, slider, m, onDismiss = { selector = null })
        }
        selector?.takeIf { !it.tiles && !it.dsLayouts && !it.companionViews && !it.opensAs && it.slider == null }?.let { sel ->
            OptionSelector(
                sel.title, sel.options, sel.current, { it }, m,
                onPick = { sel.onPick(it); selector = null; tick++ },
                onDismiss = { selector = null },
                badge = sel.badge, note = sel.note, detail = sel.detail,
            )
        }
        levelUpStep?.let { step -> settings?.let { LevelUpAllFlow(it, step, m) { next -> levelUpStep = next } } }
        confirm?.let { c ->
            OptionConfirm(
                c.title, c.message, c.confirmLabel, m,
                onConfirm = { confirm = null; c.action() }, onDismiss = { confirm = null },
                onCancel = { confirm = null; c.onCancel() },
                cancelLabel = c.cancelLabel ?: tk("CANCEL"),
            )
        }
    }
}

/**
 * SETTINGS' place - the page, HOME's highlighted row and its scroll - kept outside the tab
 * (CompanionScreen remembers it), so a visit to MAP and back lands where the player was.
 */
class SettingsUiState(initialPage: String? = null, initialRow: String? = null) {
    internal var page by mutableStateOf(Page.entries.firstOrNull { it.name == initialPage } ?: Page.HOME)
    /** HOME's row (by its English label) to open on, its cursor there and scrolled to (null once done). */
    internal var revealRow by mutableStateOf(initialRow)
    // HOME starts with a group title, so its first row is index 1.
    internal var homeCursor by mutableStateOf(1)
    internal val homeScroll = androidx.compose.foundation.ScrollState(0)
    /** HELP's page and place in the manual. */
    internal val docs = DocsUiState()
}

/** How many chips the player's pick puts in this game's tab bar. */
private fun homeTabRows(s: CompanionSettings, available: List<String>, changed: () -> Unit, select: (Selector) -> Unit): List<SettingRow> {
    val home = com.pokedaisy.app.companion.HomeTab
    val on = home.cards(s.homeCards)
    val order = on + com.pokedaisy.app.companion.HomeCard.entries.filter { it !in on }
    val cards = order.map { card ->
        val shown = card in on
        SettingRow(card.label, if (shown) tk("SHOWN") else tk("HIDDEN"), subtitle = when (card) {
            com.pokedaisy.app.companion.HomeCard.PARTY -> "Tap a POKéMON for its summary"
            com.pokedaisy.app.companion.HomeCard.MAP -> "The map round you and where you are"
            com.pokedaisy.app.companion.HomeCard.TRAINER -> "Play time, badges, the POKéDEX"
        }) {
            val ids = on.map { it.id }
            val options = listOfNotNull(
                if (shown) tk("HIDE") else tk("SHOW"),
                tk("MOVE UP").takeIf { shown && ids.indexOf(card.id) > 0 },
                tk("MOVE DOWN").takeIf { shown && ids.indexOf(card.id) < ids.size - 1 },
            )
            select(Selector(card.label, options, "") { pick ->
                s.setHomeCards(when (pick) {
                    tk("MOVE UP") -> home.move(ids, card.id, -1)
                    tk("MOVE DOWN") -> home.move(ids, card.id, 1)
                    else -> home.toggle(ids, card.id)
                })
                changed()
            })
        }
    }
    val places = home.places(s.homeShortcuts)
    // The actions by their English names (the rows translate them), the tabs by the game's own words.
    val actions = com.pokedaisy.app.companion.QuickAction.entries.filter { (s.quickActions as? QuickActions)?.offered(it) == true }
    val label = { id: String -> home.actionOf(id)?.label ?: companionTabLabel(id) }
    val shortcuts = places.mapIndexed { i, id ->
        val action = home.actionOf(id)
        val here = if (action != null) action in actions else id in available
        SettingRow(
            tr("SHORTCUT {0}", i + 1), if (id.isEmpty()) tk("EMPTY") else if (here) label(id) else tk("N/A")
        ) {
            // Mystery Dungeon's own tabs only where the game has them, as in TAB BAR; the actions this device's quick menu has.
            val labels = home.shortcutTargets.filter { t ->
                home.actionOf(t)?.let { it in actions } ?: ((t != "DUNGEON" && t != "JOBS") || t in available)
            }.associateBy(label)
            select(Selector(
                tr("SHORTCUT {0}", i + 1), listOf(tk("EMPTY")) + labels.keys, if (id.isEmpty()) tk("EMPTY") else label(id),
            ) { pick ->
                val to = labels[pick].orEmpty()
                // One already in another place moves here (each once).
                s.setHomeShortcuts(places.mapIndexed { j, old -> if (j == i) to else if (to.isNotEmpty() && old == to) "" else old })
                changed()
            })
        }
    }
    return listOf(groupTitle(tk("CARDS"))) + cards + listOf(groupTitle(tk("SHORTCUTS"))) + shortcuts +
        SettingRow(tk("RESET TO DEFAULTS"), null) {
            s.setHomeCards(home.DEFAULT_CARDS); s.setHomeShortcuts(home.DEFAULT_SHORTCUTS); changed()
        }
}

private fun barCount(s: CompanionSettings, available: List<String>) = s.companionTabs.count { it in available }

/** Saves [tabs] in [COMPANION_TABS] order and tells the tab bar. */
private fun setTabs(s: CompanionSettings, tabs: List<String>, changed: (List<String>) -> Unit) {
    val ordered = COMPANION_TABS.filter { it in tabs }
    s.setCompanionTabs(ordered)
    changed(ordered)
}

/** WIDE on a game it doesn't know yet (it shows as ORIGINAL there). */
private fun wideBadge(s: CompanionSettings, aspect: GameAspect): String? = when {
    aspect != GameAspect.WIDE -> null
    !s.wideSupported -> tk("NOT YET")
    else -> tk("BETA")   // still not perfect (the user's call)
}

/** HOTKEYS' column titles, over each group's rows (the desktop's and Settings > HOTKEYS' Controller and Keyboard). */
private val HOTKEY_COLUMNS = listOf(tk("CONTROLLER"), tk("KEYBOARD"))

/** A pick-one list for a multi-choice setting; [options] are display labels. */
private class Selector(
    val title: String,
    val options: List<String>,
    val current: String,
    val badge: (String) -> String? = { null },
    /** PLAYER LOOK's tiles ([PlayerLookPicker]): [options] are OFF then the heroes' names. */
    val tiles: Boolean = false,
    /** A few words above the options ([OptionSelector]'s note), or null. */
    val note: String? = null,
    /** DS LAYOUT's pick-list with its miniatures ([DsLayoutPicker]): [options] are the layouts' labels. */
    val dsLayouts: Boolean = false,
    /** ... with an AUTO line first showing this, AUTO's pick ([AUTO_PICK] is [current] while it follows AUTO). */
    val dsAuto: com.pokedaisy.app.companion.DsLayout? = null,
    /** COMPANION VIEW's pick-list with its miniatures ([CompanionViewPicker]): [options] are the views' labels. */
    val companionViews: Boolean = false,
    /** COMPANION OPENS AS' pick-list with its miniatures ([OpensAsPicker]): [options] are the offered choices' labels. */
    val opensAs: Boolean = false,
    /** A slider setting's pop-up ([OptionSliderPopup]) instead of a list: its value and slider, read fresh on each change. */
    val slider: (() -> Pair<String, SettingSlider>)? = null,
    /** A line under an option ([OptionSelector]'s detail), or null. */
    val detail: (String) -> String? = { null },
    val onPick: (String) -> Unit,
)

private class Confirm(val title: String, val message: String, val confirmLabel: String, val action: () -> Unit) {
    /** YES / NO style confirms name their buttons; [onCancel] runs on NO only (BACK just closes it). */
    var cancelLabel: String? = null
    var onCancel: () -> Unit = {}
}

/**
 * COMPANION VIEW's rows. With the game's levels ([CompanionSettings.layoutWhere]): LAYOUT FOR (the level the rows
 * change), COMPANION VIEW at that level with where its value is set (that level, or one above it it follows) and the
 * view in use when a more specific level has its own, and FOLLOW ... AGAIN while the level has its own. The desktop's
 * SETTINGS has the same rows (3ds/core/pd_ui_settings.c).
 */
private fun companionViewRows(s: CompanionSettings, changed: () -> Unit, select: (Selector) -> Unit): List<SettingRow> {
    val inUse = s.companionView ?: return emptyList()
    val where = s.layoutWhere
    val level = if (where != null && com.pokedaisy.app.companion.LayoutScopes.there(s.layoutLevel, where)) s.layoutLevel
    else com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL
    val (shown, at) = s.companionViewAt(level) ?: (inUse to com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL)
    fun name(l: com.pokedaisy.app.companion.LayoutScopes.Level) = where?.let { com.pokedaisy.app.companion.LayoutScopes.levelName(l, it) } ?: ""
    val usedFrom = s.companionViewAt(com.pokedaisy.app.companion.LayoutScopes.Level.GAME)?.second ?: at
    val fan = where?.profile == com.pokedaisy.app.companion.LayoutScopes.Profile.FAN
    val subtitle = when {
        where == null -> "The game alone, or wings beside it"
        usedFrom.ordinal > level.ordinal -> "Set at ${name(at)}. In use: ${name(usedFrom)}, ${inUse.label}"
        else -> "Set at ${name(at)}"
    }
    return listOfNotNull(
        where?.let { w ->
            SettingRow(
                tk("LAYOUT FOR"), name(level), labelBadge = NewFeatures.badge(NewFeatures.LAYOUT_SCOPES),
                subtitle = "Global, this console or this game"
            ) { s.setLayoutLevel(com.pokedaisy.app.companion.LayoutScopes.next(level, w)); changed() }
        },
        // OVERWORLD and BATTLE say what a Game Boy, GBA or DS game shows: COMPANION VIEW is left for PC fan games.
        SettingRow(
            tk("COMPANION VIEW"), shown.label,
            labelBadge = NewFeatures.badge(NewFeatures.COMPANION_VIEWS), subtitle = subtitle,
        ) {
            select(Selector(tk("COMPANION VIEW"), com.pokedaisy.app.companion.CompanionView.LISTED.map { it.label }, shown.label, companionViews = true) { l ->
                s.setCompanionView(com.pokedaisy.app.companion.CompanionView.entries.first { it.label == l })
            })
        }.takeIf { fan },
        where?.takeIf { fan && level != com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL && at == level }?.let { w ->
            SettingRow("FOLLOW ${com.pokedaisy.app.companion.LayoutScopes.levelName(com.pokedaisy.app.companion.LayoutScopes.above(level, w), w)} AGAIN", null,
                subtitle = "Let go of this level's own COMPANION VIEW") { s.followAboveAgain(); changed() }
        },
    ) + opensRows(s, level, changed, select)
}

/**
 * OVERWORLD's rows: the look at LAYOUT FOR's level with where it is set, FOLLOW ... AGAIN while the level has its own,
 * and DETAILS (how many are on), which opens OVERWORLD DETAILS. The desktop's SETTINGS has the same rows
 * (3ds/core/pd_ui_settings.c, linux/main.c ROW_OVERWORLD).
 */
private fun overworldRows(s: CompanionSettings, changed: () -> Unit, navigate: (Page) -> Unit, select: (Selector) -> Unit): List<SettingRow> {
    val key = com.pokedaisy.app.companion.LayoutScopes.Key.OVERWORLD
    val where = s.layoutWhere ?: com.pokedaisy.app.companion.LayoutScopes.Where.GLOBAL
    val level = if (com.pokedaisy.app.companion.LayoutScopes.there(s.layoutLevel, where)) s.layoutLevel
    else com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL
    val (v, at) = s.overworldAt(key, level) ?: return emptyList()
    val (used, usedFrom) = s.overworldAt(key, com.pokedaisy.app.companion.LayoutScopes.Level.GAME) ?: (v to at)
    fun name(l: com.pokedaisy.app.companion.LayoutScopes.Level) = com.pokedaisy.app.companion.LayoutScopes.levelName(l, where)
    val auto = s.overworldAuto
    val shown = com.pokedaisy.app.companion.Overworld.of(v, auto)
    fun named(id: Int) = autoName(com.pokedaisy.app.companion.Overworld.entries.firstOrNull { it.id == id }?.label, auto.label)
    val subtitle = when {
        s.layoutWhere == null -> "What shows while you walk"
        usedFrom.ordinal > level.ordinal -> "Set at ${name(at)}. In use: ${name(usedFrom)}, ${named(used)}"
        else -> "Set at ${name(at)}"
    }
    val offered = com.pokedaisy.app.companion.Overworld.entries.filter { com.pokedaisy.app.companion.Overworld.offered(it, s.overworldTwoScreens) }
    val details = s.overworldAt(com.pokedaisy.app.companion.LayoutScopes.Key.OW_DETAILS, level)?.first ?: 0
    return listOfNotNull(
        SettingRow(tk("OVERWORLD"), named(v), labelBadge = NewFeatures.badge(NewFeatures.OVERWORLD), subtitle = subtitle) {
            select(Selector(
                tk("OVERWORLD"), offered.map { it.label }, if (v == com.pokedaisy.app.companion.LayoutScopes.AUTO) "" else shown.label,
                detail = { l -> offered.firstOrNull { it.label == l }?.subtitle },
            ) { l -> s.setOverworld(key, offered.first { it.label == l }.id) })
        },
        SettingRow(
            "FOLLOW ${name(com.pokedaisy.app.companion.LayoutScopes.above(level, where, key))} AGAIN", null,
            subtitle = "Let go of this level's own OVERWORLD",
        ) { s.setOverworld(key, null); changed() }.takeIf { at == level },
        SettingRow(
            tk("DETAILS"), "${Integer.bitCount(details)} ${tr("ON")}", opensPage = true,
            subtitle = "Which details show, and on which wing",
        ) { navigate(Page.OVERWORLD) },
    )
}

/**
 * OVERWORLD DETAILS: each detail OFF or the wing it's on (KEPT: it stays there). A tap steps OFF, shown, kept on the
 * other wing, OFF (the desktop's ROW_OW_DETAIL0 rows); BALANCE ALL AUTOMATICALLY lets every kept one go.
 */
internal fun overworldDetailRows(s: CompanionSettings, changed: () -> Unit): List<SettingRow> {
    val dKey = com.pokedaisy.app.companion.LayoutScopes.Key.OW_DETAILS
    val sKey = com.pokedaisy.app.companion.LayoutScopes.Key.OW_SIDES
    val where = s.layoutWhere ?: com.pokedaisy.app.companion.LayoutScopes.Where.GLOBAL
    val level = if (com.pokedaisy.app.companion.LayoutScopes.there(s.layoutLevel, where)) s.layoutLevel
    else com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL
    val details = s.overworldAt(dKey, level)?.first ?: return emptyList()
    val sides = s.overworldAt(sKey, level)?.first ?: 0
    val split = com.pokedaisy.app.companion.OwSplit.split(details, sides)
    fun wingName(side: com.pokedaisy.app.companion.OwSide) = if (side == com.pokedaisy.app.companion.OwSide.LEFT) tk("LEFT") else tk("RIGHT")
    val rows = com.pokedaisy.app.companion.OwDetail.entries.map { d ->
        val on = details and d.bit != 0
        val kept = com.pokedaisy.app.companion.OwSplit.sideOf(sides, d)
        val wing = split.sideOf(d)
        val value = when {
            !on -> tk("OFF")
            kept != com.pokedaisy.app.companion.OwSide.AUTO -> "${tr(wingName(wing))}, ${tr("KEPT")}"
            else -> wingName(wing)
        }
        SettingRow(d.label, value) {
            when {
                !on -> {
                    s.setOverworld(sKey, com.pokedaisy.app.companion.OwSplit.withSide(sides, d, com.pokedaisy.app.companion.OwSide.AUTO))
                    s.setOverworld(dKey, details or d.bit)
                }
                kept == com.pokedaisy.app.companion.OwSide.AUTO -> {
                    val other = if (wing == com.pokedaisy.app.companion.OwSide.LEFT) com.pokedaisy.app.companion.OwSide.RIGHT else com.pokedaisy.app.companion.OwSide.LEFT
                    s.setOverworld(sKey, com.pokedaisy.app.companion.OwSplit.move(sides, d, other))
                }
                else -> {
                    s.setOverworld(sKey, com.pokedaisy.app.companion.OwSplit.withSide(sides, d, com.pokedaisy.app.companion.OwSide.AUTO))
                    s.setOverworld(dKey, details and d.bit.inv())
                }
            }
            changed()
        }
    }
    val balance = SettingRow(tk("BALANCE ALL AUTOMATICALLY"), null, subtitle = "Pick a detail again to keep it on the other wing") {
        s.setOverworld(sKey, com.pokedaisy.app.companion.OwSplit.BALANCE_ALL); changed()
    }.takeIf { com.pokedaisy.app.companion.OwSplit.anyPinned(details, sides) }
    // QUICK SET: the next ready-made list (the desktop's ROW_OW_SET), every detail back on automatic.
    val set = SettingRow(
        tk("QUICK SET"), com.pokedaisy.app.companion.OwSet.of(details)?.label ?: tk("MINE"),
        subtitle = "Explorer, Nuzlocke, Collector or Minimal: a list of details to start from",
        labelBadge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.WING_CARDS),
    ) {
        s.setOverworld(sKey, com.pokedaisy.app.companion.OwSplit.BALANCE_ALL)
        s.setOverworld(dKey, com.pokedaisy.app.companion.OwSet.next(details).details)
        changed()
    }
    return listOf(set) + rows + listOfNotNull(balance)
}

/**
 * BATTLE's rows: the look at LAYOUT FOR's level with where it is set, FOLLOW ... AGAIN while the level has its own, and
 * BATTLE DETAILS (BATTLE WINGS) or CARD PLACES (FULL SCREEN CARDS). The desktop's SETTINGS has the same rows
 * (3ds/core/pd_ui_settings.c, linux/main.c ROW_BATTLE).
 */
private fun battleRows(s: CompanionSettings, changed: () -> Unit, navigate: (Page) -> Unit, select: (Selector) -> Unit): List<SettingRow> {
    val key = com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE
    // A PC fan game keeps COMPANION VIEW.
    if (s.layoutWhere?.profile == com.pokedaisy.app.companion.LayoutScopes.Profile.FAN) return emptyList()
    val where = s.layoutWhere ?: com.pokedaisy.app.companion.LayoutScopes.Where.GLOBAL
    val level = if (com.pokedaisy.app.companion.LayoutScopes.there(s.layoutLevel, where)) s.layoutLevel
    else com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL
    val (v, at) = s.battleAt(key, level) ?: return emptyList()
    val (used, usedFrom) = s.battleAt(key, com.pokedaisy.app.companion.LayoutScopes.Level.GAME) ?: (v to at)
    fun name(l: com.pokedaisy.app.companion.LayoutScopes.Level) = com.pokedaisy.app.companion.LayoutScopes.levelName(l, where)
    val auto = s.battleAuto
    val shown = com.pokedaisy.app.companion.Battle.of(v, auto)
    fun named(id: Int) = autoName(com.pokedaisy.app.companion.Battle.entries.firstOrNull { it.id == id }?.label, auto.label)
    val subtitle = when {
        s.layoutWhere == null -> "What shows in a battle"
        usedFrom.ordinal > level.ordinal -> "Set at ${name(at)}. In use: ${name(usedFrom)}, ${named(used)}"
        else -> "Set at ${name(at)}"
    }
    val looks = com.pokedaisy.app.companion.Battle.entries
    val details = s.battleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BT_DETAILS, level)?.first ?: 0
    return listOfNotNull(
        SettingRow(tk("BATTLE"), named(v), labelBadge = (NewFeatures.badge(NewFeatures.BATTLE) ?: NewFeatures.badge(NewFeatures.BATTLE_BOXES)), subtitle = subtitle) {
            select(Selector(
                tk("BATTLE"), looks.map { it.label }, if (v == com.pokedaisy.app.companion.LayoutScopes.AUTO) "" else shown.label,
                detail = { l -> looks.firstOrNull { it.label == l }?.subtitle },
            ) { l -> s.setBattle(key, looks.first { it.label == l }.id) })
        },
        SettingRow(
            "FOLLOW ${name(com.pokedaisy.app.companion.LayoutScopes.above(level, where, key))} AGAIN", null,
            subtitle = "Let go of this level's own BATTLE",
        ) { s.setBattle(key, null); changed() }.takeIf { at == level },
        SettingRow(
            tk("BATTLE DETAILS"), "${Integer.bitCount(details)} ${tr("ON")}", opensPage = true,
            subtitle = "Which details show, and on which wing",
        ) { navigate(Page.BATTLE) }.takeIf { shown == com.pokedaisy.app.companion.Battle.WINGS },
        SettingRow(tk("CARD PLACES"), null, opensPage = true, subtitle = "Where each card goes") { navigate(Page.CARDS) }
            .takeIf { shown == com.pokedaisy.app.companion.Battle.CARDS },
    )
}

/**
 * BATTLE DETAILS: each detail OFF or the wing it's on (KEPT: it stays there), as OVERWORLD DETAILS (the desktop's
 * ROW_BT_DETAIL0 rows); BALANCE ALL AUTOMATICALLY lets every kept one go.
 */
internal fun battleDetailRows(s: CompanionSettings, changed: () -> Unit): List<SettingRow> {
    val dKey = com.pokedaisy.app.companion.LayoutScopes.Key.BT_DETAILS
    val sKey = com.pokedaisy.app.companion.LayoutScopes.Key.BT_SIDES
    val where = s.layoutWhere ?: com.pokedaisy.app.companion.LayoutScopes.Where.GLOBAL
    val level = if (com.pokedaisy.app.companion.LayoutScopes.there(s.layoutLevel, where)) s.layoutLevel
    else com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL
    val details = s.battleAt(dKey, level)?.first ?: return emptyList()
    val sides = s.battleAt(sKey, level)?.first ?: 0
    val split = com.pokedaisy.app.companion.BtSplit.split(details, sides)
    fun wingName(side: com.pokedaisy.app.companion.OwSide) = if (side == com.pokedaisy.app.companion.OwSide.LEFT) tk("LEFT") else tk("RIGHT")
    val rows = com.pokedaisy.app.companion.BtDetail.entries.map { d ->
        val on = details and d.bit != 0
        val kept = com.pokedaisy.app.companion.BtSplit.sideOf(sides, d)
        val wing = split.sideOf(d)
        val value = when {
            !on -> tk("OFF")
            kept != com.pokedaisy.app.companion.OwSide.AUTO -> "${tr(wingName(wing))}, ${tr("KEPT")}"
            else -> wingName(wing)
        }
        SettingRow(d.label, value) {
            when {
                !on -> {
                    s.setBattle(sKey, com.pokedaisy.app.companion.BtSplit.move(sides, d, com.pokedaisy.app.companion.OwSide.AUTO))
                    s.setBattle(dKey, details or d.bit)
                }
                kept == com.pokedaisy.app.companion.OwSide.AUTO -> {
                    val other = if (wing == com.pokedaisy.app.companion.OwSide.LEFT) com.pokedaisy.app.companion.OwSide.RIGHT else com.pokedaisy.app.companion.OwSide.LEFT
                    s.setBattle(sKey, com.pokedaisy.app.companion.BtSplit.move(sides, d, other))
                }
                else -> {
                    s.setBattle(sKey, com.pokedaisy.app.companion.BtSplit.move(sides, d, com.pokedaisy.app.companion.OwSide.AUTO))
                    s.setBattle(dKey, details and d.bit.inv())
                }
            }
            changed()
        }
    }
    val balance = SettingRow(tk("BALANCE ALL AUTOMATICALLY"), null, subtitle = "Pick a detail again to keep it on the other wing") {
        s.setBattle(sKey, 0); changed()
    }.takeIf { com.pokedaisy.app.companion.BtSplit.anyPinned(details, sides) }
    return rows + listOfNotNull(balance)
}

/**
 * CARD PLACES: each card with its place; a tap steps it to the next place, swapping with a card already there (as a
 * drag does). PUT THE CARDS BACK while one has moved (the desktop's ROW_BT_CARD0 rows).
 */
internal fun cardPlaceRows(s: CompanionSettings, changed: () -> Unit): List<SettingRow> {
    val key = com.pokedaisy.app.companion.LayoutScopes.Key.BT_CARDS
    val where = s.layoutWhere ?: com.pokedaisy.app.companion.LayoutScopes.Where.GLOBAL
    val level = if (com.pokedaisy.app.companion.LayoutScopes.there(s.layoutLevel, where)) s.layoutLevel
    else com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL
    val cards = s.battleAt(key, level)?.first ?: return emptyList()
    val rows = com.pokedaisy.app.companion.BtCard.entries.map { c ->
        val at = com.pokedaisy.app.companion.BtCards.slotOf(cards, c)
        SettingRow(c.label, at.label) { s.setBattle(key, com.pokedaisy.app.companion.BtCards.put(cards, c, at.next())); changed() }
    }
    val back = SettingRow(tk("PUT THE CARDS BACK"), null, subtitle = "Every card where it starts") {
        s.setBattle(key, com.pokedaisy.app.companion.BtCards.DEFAULT); changed()
    }.takeIf { com.pokedaisy.app.companion.BtCards.moved(cards) }
    return rows + listOfNotNull(back)
}

/** A pick-list's AUTO line ([Selector.dsAuto]), as its picked label. */
private const val AUTO_PICK = "\u0000AUTO"

/** A layout value as its row names it: [label], or (it follows AUTO) AUTO's with what AUTO picks ("AUTO: WINGS"). */
internal fun autoName(label: String?, auto: String): String = label ?: (tk("AUTO") + ": " + auto)

/** COMPANION OPENS AS' value as its row names it: AUTO's with what AUTO picks ("AUTO: SIDE PANEL, RIGHT"). */
private fun opensName(v: Int, auto: com.pokedaisy.app.companion.OpensAs): String =
    autoName(com.pokedaisy.app.companion.OpensAs.of(v)?.label, auto.label)

/**
 * AUTO LAYOUT: the kind of device the AUTO layout sees here (PHONE SIDEWAYS, TABLET SIDEWAYS, UPRIGHT, TWO SCREENS, TV),
 * a line to read while COMPANION OPENS AS, OVERWORLD, BATTLE, DS LAYOUT or ASPECT follows AUTO. The desktop has the same row
 * (3ds/core/pd_ui_settings.c auto_layout_row).
 */
private fun autoLayoutRow(s: CompanionSettings): SettingRow? {
    val game = com.pokedaisy.app.companion.LayoutScopes.Level.GAME
    val follows = listOf(
        s.overworldAt(com.pokedaisy.app.companion.LayoutScopes.Key.OVERWORLD, game),
        s.battleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, game).takeIf { s.layoutWhere?.profile != com.pokedaisy.app.companion.LayoutScopes.Profile.FAN },
        s.opensAt(game),
    ).any { it?.second == com.pokedaisy.app.companion.LayoutScopes.Level.AUTO } ||
        s.dsLayout != null && s.dsLayoutFollowsAuto || s.gameAspectFollowsAuto
    if (!follows) return null
    return SettingRow(
        tk("AUTO LAYOUT"), tk(s.autoDevice.word), enabled = false,
        labelBadge = NewFeatures.badge(NewFeatures.AUTO_LAYOUT), subtitle = "What AUTO picks for, from this screen",
    ) {}
}

/**
 * COMPANION OPENS AS' rows under COMPANION VIEW's, at LAYOUT FOR's [level]: its value there with where it is set (that
 * level, one above it it follows, or AUTO) and the one in use when a more specific level has its own; FOLLOW ... AGAIN
 * while the level has its own (Global too: FOLLOW AUTO AGAIN); PANEL LOOK with a side panel in use. The desktop's
 * SETTINGS has the same rows (3ds/core/pd_ui_settings.c companion_view_rows).
 */
private fun opensRows(
    s: CompanionSettings, level: com.pokedaisy.app.companion.LayoutScopes.Level, changed: () -> Unit, select: (Selector) -> Unit,
): List<SettingRow> {
    val (v, at) = s.opensAt(level) ?: return emptyList()
    val where = s.layoutWhere ?: com.pokedaisy.app.companion.LayoutScopes.Where.GLOBAL
    val auto = s.opensAuto
    val (used, usedFrom) = s.opensAt(com.pokedaisy.app.companion.LayoutScopes.Level.GAME) ?: (v to at)
    fun name(l: com.pokedaisy.app.companion.LayoutScopes.Level) = com.pokedaisy.app.companion.LayoutScopes.levelName(l, where)
    val subtitle = when {
        usedFrom.ordinal > level.ordinal -> "Set at ${name(at)}. In use: ${name(usedFrom)}, ${opensName(used, auto)}"
        else -> "Set at ${name(at)}"
    }
    val inUse = com.pokedaisy.app.companion.OpensAs.of(used) ?: auto
    return listOfNotNull(
        SettingRow(
            tk("COMPANION OPENS AS"), opensName(v, auto),
            labelBadge = NewFeatures.badge(NewFeatures.OPENS_AS), subtitle = subtitle,
        ) {
            val current = com.pokedaisy.app.companion.OpensAs.of(v)?.label ?: ""
            select(Selector(tk("COMPANION OPENS AS"), s.opensOffered.map { it.label }, current, opensAs = true) { l ->
                s.setOpensAs(com.pokedaisy.app.companion.OpensAs.entries.first { it.label == l }.id)
            })
        },
        SettingRow(
            "FOLLOW ${name(com.pokedaisy.app.companion.LayoutScopes.above(level, where, com.pokedaisy.app.companion.LayoutScopes.Key.OPENS))} AGAIN", null,
            subtitle = "Let go of this level's own COMPANION OPENS AS",
        ) { s.setOpensAs(null); changed() }.takeIf { at == level },
        SettingRow(tk("PANEL LOOK"), if (s.panelGlass) tk("GLASS") else tk("SOLID"), subtitle = "Glass: see-through over the game, which keeps its place") {
            s.setPanelGlass(!s.panelGlass); changed()
        }.takeIf { inUse.side },
    )
}

private fun homeRows(
    s: CompanionSettings,
    barTabs: Int,
    changed: () -> Unit,
    navigate: (Page) -> Unit,
    select: (Selector) -> Unit,
    askLock: (CoopLockAsk) -> Unit = {},
    levelUp: (LevelUpStep) -> Unit = {},
): List<SettingRow> {
    fun onOff(on: Boolean) = if (on) tk("ON") else tk("OFF")
    val rateLabels = FF_RATES.map(::rateLabel)
    // MAKEOVER: the game's look from other games (the user's call: its own group, first and standing out, only in a
    // game it works in).
    val looks = s.playerLookSupported
    val makeover = if (!looks && !s.dayNightSupported && !s.followerSupported) emptyList() else listOfNotNull(
        featuredGroupTitle(tk("MAKEOVER"), if (looks) "Other games' looks in this one" else "A fresh look for this game"),
        // Another game's hero for the player (PlayerLook.kt: their sprites from the player's own ROM of that game,
        // patched into this one in memory). The heroes' names are the games' own, so they aren't translated.
        if (!looks) null else SettingRow(
            tk("PLAYER LOOK"),
            if (s.playerLooks.isEmpty()) tk("N/A") else s.playerLook?.let { s.playerLookLabel(it) } ?: tk("OFF"),
            enabled = s.playerLooks.isNotEmpty(),
            labelBadge = NewFeatures.badge(NewFeatures.PLAYER_LOOK),
            // No description line; only why it's greyed out.
            subtitle = if (s.playerLooks.isEmpty()) "Needs FireRed, LeafGreen, Ruby, Sapphire or Emerald too" else null,
        ) {
            // Tiles with each hero's sprite (PlayerLookPicker), not a list of names.
            if (s.playerLooks.isNotEmpty()) {
                val off = tk("OFF")
                select(Selector(tk("PLAYER LOOK"), listOf(off) + s.playerLooks, s.playerLook ?: off, tiles = true) { s.setPlayerLook(it.takeIf { l -> l != off }) })
            }
        },
        // The rival of the other gender (Emerald, Ruby, Sapphire) wears the same game's other hero.
        if (looks && s.rivalLookSupported) {
            val on = s.rivalLook && s.playerLook != null
            SettingRow(
                tk("RIVAL LOOK"), if (s.playerLook == null) tk("N/A") else onOff(s.rivalLook), enabled = s.playerLook != null,
                labelBadge = NewFeatures.badge(NewFeatures.RIVAL_LOOK),
                subtitle = if (s.playerLook == null) "Pick a PLAYER LOOK first" else null,
            ) { if (s.playerLook != null) { s.setRivalLook(!s.rivalLook); changed() } }
        } else null,
        // Another game's dialogue box and letters (TextLook.kt). One style kept: a flip; more: a pick-list.
        if (looks && s.textLooks.isNotEmpty()) {
            val off = tk("OFF")
            SettingRow(
                tk("TEXT LOOK"), s.textLook ?: off, labelBadge = NewFeatures.badge(NewFeatures.TEXT_LOOK),
            ) {
                if (s.textLooks.size == 1) s.setTextLook(if (s.textLook == null) s.textLooks[0] else null).also { changed() }
                else select(Selector(tk("TEXT LOOK"), listOf(off) + s.textLooks, s.textLook ?: off) { s.setTextLook(it.takeIf { l -> l != off }) })
            }
        } else null,
        // The party's lead walking behind the player (pk_wide.c's follower: a hack's following Pokémon, MonArt).
        if (s.followerSupported) {
            SettingRow(
                tk("FOLLOWER"), if (s.followerReady) onOff(s.follower) else tk("N/A"), enabled = s.followerReady,
                labelBadge = NewFeatures.badge(NewFeatures.FOLLOWER),
                subtitle = if (s.followerReady) null else "Needs a game with following Pokémon too",
            ) { if (s.followerReady) { s.setFollower(!s.follower); changed() } }
        } else null,
        // Who follows when the lead has no sprite (a later generation's, a hack's own creature).
        if (s.followerSupported && s.followerReady && s.follower) {
            SettingRow(
                tk("IF NO SPRITE"), if (s.followerHighest) tk("HIGHEST LEVEL") else tk("NONE"),
                labelBadge = NewFeatures.badge(NewFeatures.FOLLOWER_FALLBACK),
                subtitle = "When your first Pokémon has no sprite",
            ) { s.setFollowerHighest(!s.followerHighest); changed() }
        } else null,
        // The overworld by the device's clock (DayNight.kt): every GBA game but those with their own.
        if (s.dayNightSupported) {
            SettingRow(tk("DAY AND NIGHT"), onOff(s.dayNight), labelBadge = NewFeatures.badge(NewFeatures.DAY_NIGHT)) {
                s.setDayNight(!s.dayNight); changed()
            }
        } else null,
    )
    return makeover + listOfNotNull(
        groupTitle(tk("FF / SPEED")),
        // On / off - the group's title already says fast-forward.
        SettingRow("FF", onOff(s.ffToggled)) { s.setFfToggled(!s.ffToggled); changed() },
        SettingRow(tk("FF SPEED"), rateLabel(s.ffMaxSpeed)) {
            select(Selector(tk("FF SPEED"), rateLabels, rateLabel(s.ffMaxSpeed)) { s.setFfMaxSpeed(FF_RATES[rateLabels.indexOf(it)]) })
        },
        // The game's own pace, kept per game: slow-motion that stays (0.5x, 0.25x) up to 4x. FF, when on, wins.
        SettingRow(tk("GAME SPEED"), speedLabel(s.gameSpeed), subtitle = "The pace with FF off, kept per game") {
            val speeds = s.gameSpeeds
            val labels = speeds.map(::speedLabel)
            select(Selector(tk("GAME SPEED"), labels, speedLabel(s.gameSpeed)) { l -> s.setGameSpeed(speeds[labels.indexOf(l)]) })
        },
        // Keeps the last ~20 s; the REWIND HOLD hotkey plays them backwards.
        if (s.rewindSupported) {
            SettingRow(tk("REWIND"), onOff(s.rewind)) { s.setRewind(!s.rewind); changed() }
        } else null,
        // SCENE SPEEDS, FF MODE and FF MUSIC: set once and rarely touched, on their own page.
        SettingRow(tk("SPEED OPTIONS"), null, subtitle = "Scene speeds, FF mode and FF music", opensPage = true) { navigate(Page.SPEED) },
        groupTitle(tk("SOUND")),
        // The game's loudness under the device's own volume (100% = the device's); MUTE GAME keeps it for after.
        SettingRow(tk("GAME VOLUME"), gameVolumeLabel(s.gameVolume),
            labelBadge = NewFeatures.badge(NewFeatures.GAME_VOLUME),
            slider = gameVolumeSlider(s.gameVolume) { s.setGameVolume(it); changed() }) {
            // A tap opens it in a pop-up with a bigger bar (the user's call).
            select(Selector(tk("GAME VOLUME"), emptyList(), "", slider = {
                gameVolumeLabel(s.gameVolume) to gameVolumeSlider(s.gameVolume) { s.setGameVolume(it); changed() }
            }) {})
        },
        SettingRow(tk("MUTE GAME"), onOff(s.gameMuted),
            labelBadge = NewFeatures.badge(NewFeatures.MUTE_BUTTON) ?: NewFeatures.badge(NewFeatures.GAME_VOLUME)) { s.setGameMuted(!s.gameMuted); changed() },
        // Equalizer apps and the like on the game's sound (AudioEffects): the game's tracks take it at their next start.
        SettingRow(tk("AUDIO EFFECTS"), onOff(s.audioEffects),
            labelBadge = NewFeatures.badge(NewFeatures.AUDIO_EFFECTS),
            subtitle = "For equalizer apps, on the next start") { s.setAudioEffects(!s.audioEffects); changed() },
        groupTitle(tk("GAMEPLAY")),
        // The game's own switch for random encounters (WildEncounters.kt): ON (the game's rate) or OFF.
        SettingRow(tk("WILD ENCOUNTERS"), if (s.wildEncountersSupported) wildEncountersLabel(s.wildEncounters) else tk("N/A"),
            enabled = s.wildEncountersSupported, subtitle = if (s.wildEncountersSupported) null else NaReasons.WILD) {
            if (s.wildEncountersSupported) { s.setWildEncounters(if (s.wildEncounters == 0) 100 else 0); changed() }
        },
        // A text box's words appear at once, nothing else sped up (InstantText.kt: the game's text routine patched).
        SettingRow(
            tk("INSTANT TEXT"), if (s.instantTextSupported) onOff(s.instantText) else tk("N/A"),
            enabled = s.instantTextSupported, labelBadge = NewFeatures.badge(NewFeatures.INSTANT_TEXT),
            subtitle = if (s.instantTextSupported) null else NaReasons.TEXT,
        ) {
            if (s.instantTextSupported) { s.setInstantText(!s.instantText); changed() }
        },
        // A TM stays in the bag after it teaches a move, as an HM does (ReusableTms.kt: the ROM's own check patched).
        // A game whose own TMs never run out (ReusableTms.BUILT_IN) shows ON, greyed, and says so.
        SettingRow(
            tk("REUSABLE TMS"),
            when { s.reusableTmsBuiltIn -> tk("ON"); s.reusableTmsSupported -> onOff(s.reusableTms); else -> tk("N/A") },
            enabled = s.reusableTmsSupported && !s.reusableTmsBuiltIn,
            labelBadge = NewFeatures.badge(NewFeatures.REUSABLE_TMS),
            subtitle = when { s.reusableTmsBuiltIn -> "This game's TMs never run out"; s.reusableTmsSupported -> null; else -> NaReasons.TMS },
        ) {
            if (s.reusableTmsSupported) { s.setReusableTms(!s.reusableTms); changed() }
        },
        // The game's own BATTLE SCENE kept OFF, so moves skip their animations (BattleScene.kt): retail Gen 3 carts only.
        SettingRow(
            tk("SKIP ANIMATIONS"), if (s.skipBattleAnimsSupported) onOff(s.skipBattleAnims) else tk("N/A"),
            enabled = s.skipBattleAnimsSupported, labelBadge = NewFeatures.badge(NewFeatures.SKIP_ANIMS),
            subtitle = if (s.skipBattleAnimsSupported) "Battles without move animations" else NaReasons.SKIP_ANIMS,
        ) {
            if (s.skipBattleAnimsSupported) { s.setSkipBattleAnims(!s.skipBattleAnims); changed() }
        },
        // A Pokémon that evolves by trading evolves from its summary, through the game's own evolution (TradeEvolution.kt).
        SettingRow(
            tk("TRADE EVOS"), if (s.tradeEvolutionsSupported) onOff(s.tradeEvolutions) else tk("N/A"),
            enabled = s.tradeEvolutionsSupported, labelBadge = NewFeatures.badge(NewFeatures.TRADE_EVOLUTIONS),
            subtitle = if (s.tradeEvolutionsSupported) "Evolve without a trade" else NaReasons.TRADE_EVOS,
        ) {
            if (s.tradeEvolutionsSupported) { s.setTradeEvolutions(!s.tradeEvolutions); changed() }
        },
        // A PIN on GUIDE > HERE's and the HUD's wild rows (grass, surf, rock smash, rods): the next wild one that way is the pick (WildPin.kt). OFF hides them.
        SettingRow(
            tk("WILD PIN"), if (s.wildPinSupported) onOff(s.wildPin) else tk("N/A"), enabled = s.wildPinSupported,
            labelBadge = NewFeatures.badge(NewFeatures.WILD_PIN),
            subtitle = if (s.wildPinSupported) "Pick the next wild POKéMON from HERE" else NaReasons.WILD_PIN,
        ) {
            if (s.wildPinSupported) { s.setWildPin(!s.wildPin); changed() }
        },
        // A line on the game screen when a wild one the Pokédex hasn't caught shows up, once a battle (UncaughtAlert.kt).
        SettingRow(
            tk("UNCAUGHT ALERT"), if (s.uncaughtAlertSupported) onOff(s.uncaughtAlert) else tk("N/A"),
            enabled = s.uncaughtAlertSupported, labelBadge = NewFeatures.badge(NewFeatures.UNCAUGHT_ALERT),
            subtitle = "Says so when a wild one you haven't caught shows up",
        ) {
            if (s.uncaughtAlertSupported) { s.setUncaughtAlert(!s.uncaughtAlert); changed() }
        },
        // For runs with a level rule: party levels past the next boss's top level show orange, NEXT BOSS names the cap (LevelCap.kt).
        SettingRow(
            tk("LEVEL CAP"), if (s.levelCapSupported) onOff(s.levelCap) else tk("N/A"), enabled = s.levelCapSupported,
            labelBadge = NewFeatures.badge(NewFeatures.LEVEL_CAP),
            subtitle = if (s.levelCapSupported) null else NaReasons.LEVEL_CAP,
        ) {
            if (s.levelCapSupported) { s.setLevelCap(!s.levelCap); changed() }
        },
        // An Egg's summary gets HATCH: it hatches on the next step, the game's own hatch (QuickHatch.kt).
        SettingRow(
            tk("QUICK HATCH"), if (s.quickHatchSupported) onOff(s.quickHatch) else tk("N/A"),
            enabled = s.quickHatchSupported, labelBadge = NewFeatures.badge(NewFeatures.QUICK_HATCH),
            subtitle = if (s.quickHatchSupported) "Hatch an Egg on your next step" else NaReasons.QUICK_HATCH,
        ) {
            if (s.quickHatchSupported) { s.setQuickHatch(!s.quickHatch); changed() }
        },
        // The party and PC brought up to one level, in steps of pop-ups (LevelUpAllFlow.kt; LevelUpAll.kt writes the game).
        SettingRow(
            tk("LEVEL UP ALL"), if (s.levelUpAllSupported) null else tk("N/A"),
            enabled = s.levelUpAllSupported, labelBadge = NewFeatures.badge(NewFeatures.LEVEL_UP_ALL),
            subtitle = if (s.levelUpAllSupported) "Your party and PC up to one level" else NaReasons.LEVEL_UP_ALL,
            opensPage = s.levelUpAllSupported,
        ) {
            if (s.levelUpAllSupported) startLevelUp(s, levelUp)
        },
        // A new wild foe made shiny at these odds before its battle draws it (ShinyOdds.kt; the versions it knows by hash).
        SettingRow(
            tk("SHINY ODDS"), if (s.shinyOddsSupported) shinyOddsLabel(s.shinyOdds) else tk("N/A"),
            enabled = s.shinyOddsSupported, labelBadge = NewFeatures.badge(NewFeatures.SHINY_ODDS) ?: NewFeatures.badge(NewFeatures.DS_SHINY_ODDS),
            subtitle = if (s.shinyOddsSupported) null else NaReasons.SHINY,
        ) {
            if (s.shinyOddsSupported) {
                val odds = s.shinyOddsChoices
                val labels = odds.map(::shinyOddsLabel)
                select(
                    Selector(tk("SHINY ODDS"), labels, shinyOddsLabel(s.shinyOdds), note = SHINY_ODDS_NOTE) { l ->
                        s.setShinyOdds(odds[labels.indexOf(l)])
                    },
                )
            }
        },
        // The NUZLOCKE tab and its tracker for this game (Nuzlocke.kt): first encounter per area, fainted = out of the run.
        SettingRow(
            tk("NUZLOCKE"), if (s.nuzlockeSupported) onOff(s.nuzlocke) else tk("N/A"), enabled = s.nuzlockeSupported,
            labelBadge = NewFeatures.badge(NewFeatures.NUZLOCKE),
            subtitle = if (s.nuzlockeSupported) tk("Track a run: one catch per area, a faint is final") else NaReasons.NUZLOCKE,
        ) {
            if (s.nuzlockeSupported) { s.setNuzlocke(!s.nuzlocke); changed() }
        },
        // A state kept by itself before a NEXT BOSS battle, a legendary or a shiny foe; STATES lists them (SafetyNet.kt).
        SettingRow(
            tk("SAFETY NET"), if (s.safetyNetSupported) onOff(s.safetyNet) else tk("N/A"), enabled = s.safetyNetSupported,
            labelBadge = NewFeatures.badge(NewFeatures.SAFETY_NET),
            subtitle = if (s.safetyNetSupported) null else NaReasons.SAFETY_NET,
        ) {
            if (s.safetyNetSupported) { s.setSafetyNet(!s.safetyNet); changed() }
        },
        // A state kept by itself after each big moment (a badge, a new area...); a question at the start when it's
        // further on than the save (Autosave.kt).
        SettingRow(
            tk("AUTOSAVE"), if (s.autosaveSupported) onOff(s.autosave) else tk("N/A"), enabled = s.autosaveSupported,
            labelBadge = NewFeatures.badge(NewFeatures.AUTOSAVE),
            subtitle = if (s.autosaveSupported) null else NaReasons.AUTOSAVE,
        ) {
            if (s.autosaveSupported) { s.setAutosave(!s.autosave); changed() }
        },
        // B held for the player while walking on the field; holding it walks. Never on a bike or in a menu.
        // A game that runs by itself (GAMES_WITH_OWN_AUTO_RUN) shows ON, greyed, and says so: flipping B there would walk.
        SettingRow(
            tk("AUTO-RUN"),
            when { s.autoRunBuiltIn -> tk("ON"); s.fieldReadable -> onOff(s.autoRun); else -> tk("N/A") },
            enabled = s.fieldReadable && !s.autoRunBuiltIn,
            subtitle = when { s.autoRunBuiltIn -> "This game has its own auto-run"; s.fieldReadable -> null; else -> NaReasons.FIELD },
        ) { if (s.fieldReadable) { s.setAutoRun(!s.autoRun); changed() } },
        // Every map lets the player run (buildings too); FireRed / Emerald engines.
        SettingRow(tk("RUN INDOORS"), if (s.runIndoorsSupported) onOff(s.runIndoors) else tk("N/A"), enabled = s.runIndoorsSupported,
            subtitle = if (s.runIndoorsSupported) null else NaReasons.FIELD) { if (s.runIndoorsSupported) { s.setRunIndoors(!s.runIndoors); changed() } },
        // This game's cheats on / off (the codes are typed or imported in the top screen's Settings).
        SettingRow(tk("CHEATS"), cheatsValue(s), opensPage = true) { navigate(Page.CHEATS) },
        groupTitle(tk("SCREEN")),
        // DOCKED (the desktop's SETTINGS > SCREEN row): playing on a TV or monitor with a controller. AUTO says what it
        // decided; ON and OFF hold it.
        s.docked?.let { d ->
            SettingRow(
                tk("DOCKED"), com.pokedaisy.app.companion.Docked.rowValue(d, s.dockedNow),
                labelBadge = NewFeatures.badge(NewFeatures.DOCKED), subtitle = "On a TV with a controller",
            ) {
                val all = com.pokedaisy.app.companion.DockedSetting.entries
                select(
                    Selector(tk("DOCKED"), all.map { it.label }, d.label, detail = { l -> all.first { it.label == l }.subtitle }) { l ->
                        s.setDocked(all.first { it.label == l }); changed()
                    },
                )
            }
        },
        // UI SIZE ON TV: the wings, HUD and panel bigger (or smaller) while docked, the handheld's size left alone.
        s.docked?.takeIf { it != com.pokedaisy.app.companion.DockedSetting.OFF }?.let {
            val sizes = com.pokedaisy.app.companion.UiSizeTv.entries
            SettingRow(tk("UI SIZE ON TV"), s.uiSizeTv.label, subtitle = "The companion's size on a TV") {
                select(
                    Selector(tk("UI SIZE ON TV"), sizes.map { it.label }, s.uiSizeTv.label, detail = { l -> sizes.first { it.label == l }.subtitle }) { l ->
                        s.setUiSizeTv(sizes.first { it.label == l }); changed()
                    },
                )
            }
        },
        // The game at the GBA's 3:2, stretched to fill the top screen, or WIDE (the overworld drawn past
        // its edges); WIDE is tagged BETA, or NOT YET on a game it doesn't know (which shows it as ORIGINAL).
        // AUTO (until one is picked): EXPAND where the AUTO layout picks it, ORIGINAL with wings for a game EXPAND
        // doesn't know ("AUTO: ORIGINAL", and why).
        SettingRow(
            tk("ASPECT"), autoName(aspectLabel(s.gameAspect).takeIf { !s.gameAspectFollowsAuto }, aspectLabel(s.gameAspect)),
            wideBadge(s, s.gameAspect), labelBadge = NewFeatures.badge(NewFeatures.AUTO_SCREENS),
            subtitle = s.gameAspectAutoReason?.takeIf { s.gameAspectFollowsAuto } ?: "Original shape, stretched, or more of the map",
        ) {
            val aspects = GameAspect.entries
            select(
                Selector(
                    tk("ASPECT"), aspects.map { it.label }, if (s.gameAspectFollowsAuto) "" else s.gameAspect.label,
                    badge = { l -> wideBadge(s, aspects.first { it.label == l }) },
                ) { l -> s.setGameAspect(aspects.first { it.label == l }) },
            )
        },
        SettingRow(tk("FOLLOW AUTO AGAIN"), null, subtitle = tk("Let go of your own ASPECT")) { s.followAutoAspect(); changed() }
            .takeIf { !s.gameAspectFollowsAuto },
        // EXPAND only: the zoom step from a list, for a device with no right stick (R3 is the ZOOM hotkey).
        s.zoomSteps.takeIf { s.wideInUse && it.size > 1 }?.let { steps ->
            val labels = steps.map(::zoomLabel)
            val now = labels.getOrElse(s.zoomLevel) { labels[0] }
            SettingRow(
                tk("ZOOM"), now, subtitle = "How much of the map you see",
                labelBadge = NewFeatures.badge(NewFeatures.ZOOM_SETTING),
            ) { select(Selector(tk("ZOOM"), labels, now) { l -> s.setZoomLevel(labels.indexOf(l)); changed() }) }
        },
        // EXPAND only, on a game WIDE knows (elsewhere it shows as ORIGINAL and the camera never runs): whether a
        // conversation, sign, menu or picture over the field pulls the zoom in (battles always do).
        SettingRow(tk("AUTO ZOOM IN"), onOff(s.expandZoomOnText)) { s.setExpandZoomOnText(!s.expandZoomOnText); changed() }
            .takeIf { s.wideInUse },
        // EXPAND only, GBA games: zoomed out, the game's START menu at the screen's edge, bigger.
        SettingRow(
            tk("MENU ON THE SIDE"), onOff(s.expandSideMenu), subtitle = "Zoomed out, the game's menus sit at the edges",
            labelBadge = NewFeatures.badge(NewFeatures.SIDE_MENU),
        ) { s.setExpandSideMenu(!s.expandSideMenu); changed() }
            .takeIf { s.sideMenuShown },
        // EXPAND only, on a game WIDE knows: the right stick moves the view.
        SettingRow(
            tk("LOOK AROUND"), onOff(s.lookAround), subtitle = "The right stick moves the view",
            labelBadge = NewFeatures.badge(NewFeatures.LOOK_AROUND),
        ) { s.setLookAround(!s.lookAround); changed() }
            .takeIf { s.wideInUse },
        // A DS game: its 3D at 2x to 8x the DS's own on the GPU, or ORIGINAL (the CPU's, pixel for pixel).
        s.dsResolution?.let { scale ->
            SettingRow(
                tk("DS RESOLUTION"), if (s.dsGpuAvailable) dsResolutionHeldLabel(scale, s.dsResolutionHeld) else tk("N/A"), enabled = s.dsGpuAvailable,
                labelBadge = NewFeatures.badge(NewFeatures.DS_RESOLUTION),
            ) {
                if (!s.dsGpuAvailable) return@SettingRow
                val labels = dsResolutionLabels()
                select(Selector(tk("DS RESOLUTION"), labels, dsResolutionLabel(scale)) { l -> s.setDsResolution(labels.indexOf(l) + 1); changed() })
            }
        },
        // A DS game on two screens: its bottom one swaps between the companion and the touch screen (BottomSwap).
        s.bottomSwap?.let { on ->
            SettingRow(
                tk("SWAP BY ITSELF"), onOff(on), labelBadge = NewFeatures.badge(NewFeatures.BOTTOM_SWAP),
                subtitle = "Bottom screen: the companion while you walk, the touch screen when the game needs it",
            ) { s.setBottomSwap(!on); changed() }
        },
        // A DS game: its CPU at twice the DS's clock, so the game's own slow frames go (HeartGold walking).
        s.dsCpuBoost?.let { on ->
            SettingRow(
                tk("DS CPU BOOST"), onOff(on), labelBadge = NewFeatures.badge(NewFeatures.DS_CPU_BOOST), subtitle = "Fewer slowdowns in DS games",
            ) { s.setDsCpuBoost(!on); changed() }
        },
        // A DS game on one screen held sideways: where its two screens go (DsLayout), picked from miniatures.
        // DOCKED (a TV or monitor with a controller): its own DS LAYOUT then, DS LAYOUT ON TV, as the desktop's row.
        // AUTO (until one is picked): the AUTO layout's, by the game and the screen ("AUTO: WINGS"; its TV column docked).
        s.dsLayout?.let { layout ->
            val title = if (s.dsLayoutOnTv) tk("DS LAYOUT ON TV") else tk("DS LAYOUT")
            val auto = s.dsLayoutFollowsAuto
            SettingRow(
                title, autoName(layout.label.takeIf { !auto }, layout.label),
                labelBadge = NewFeatures.badge(NewFeatures.AUTO_SCREENS) ?: NewFeatures.badge(if (s.dsLayoutOnTv) NewFeatures.DOCKED else NewFeatures.DS_WINGS),
                subtitle = s.dsLayoutAutoReason?.takeIf { auto } ?: "Where a DS game's two screens go",
            ) {
                select(Selector(title, com.pokedaisy.app.companion.DsLayout.entries.map { it.label }, if (auto) AUTO_PICK else layout.label, dsLayouts = true, dsAuto = layout) { l ->
                    if (l == AUTO_PICK) s.followAutoDsLayout()
                    else s.setDsLayout(com.pokedaisy.app.companion.DsLayout.entries.first { it.label == l })
                })
            }
        },
        SettingRow(tk("FOLLOW AUTO AGAIN"), null, subtitle = tk("Let go of your own DS LAYOUT")) { s.followAutoDsLayout(); changed() }
            .takeIf { s.dsLayout != null && !s.dsLayoutFollowsAuto },
        // DS WING SIDE (the desktop's row): the touch screen, the party or the left half in the left wing.
        s.dsLayout?.takeIf { it.hasWingSide }?.let {
            SettingRow(
                tk("DS WING SIDE"), if (s.dsWingLeft) tk("TOUCH LEFT") else tk("TOUCH RIGHT"),
                labelBadge = NewFeatures.badge(NewFeatures.OVERWORLD), subtitle = "Which wing the touch screen goes in",
            ) { s.setDsWingLeft(!s.dsWingLeft); changed() }
        },
        // AUTO LAYOUT: the kind of device AUTO picks for, while a layout row follows it.
        autoLayoutRow(s),
        // OVERWORLD: what shows while you walk (the game alone, the HUD's details, the wings), and which details.
        *overworldRows(s, changed, navigate, select).toTypedArray<SettingRow?>(),
        // BATTLE: what shows in a battle (the battle wings, the four cards, or as on the field), and its details or the
        // cards' places.
        *battleRows(s, changed, navigate, select).toTypedArray<SettingRow?>(),
        // The party, a minimap, the balls and BAG / WILD over the game on the field: its own page (layout, look, size, parts).
        SettingRow(tk("HUD"), onOff(s.fieldHud), labelBadge = NewFeatures.badge(NewFeatures.HUD), opensPage = true, subtitle = "Party, minimap and bag over the game") { navigate(Page.FIELD_HUD) },
        // One screen: FIGHT, POKéMON and RUN in the room beside a battle (BattleButtons).
        SettingRow(
            tk("BATTLE BUTTONS"), onOff(s.battleButtons), subtitle = "FIGHT, POKéMON and RUN beside a battle",
            labelBadge = NewFeatures.badge(NewFeatures.BATTLE_BUTTONS),
        ) { s.setBattleButtons(!s.battleButtons); changed() }.takeIf { !s.usesSecondScreen },
        // STATUS BAR, SHADERS, OVERLAY (and an upright phone's COMPANION): on their own page.
        SettingRow(tk("DISPLAY OPTIONS"), null, subtitle = "Status bar, shaders, overlay", opensPage = true) { navigate(Page.DISPLAY) },
        // One screen sideways: where the game, the companion and the wings go (the desktop's seven views), picked from
        // miniatures; this companion follows at once.
        // LAYOUT FOR (LayoutScopes): the level COMPANION VIEW is changed at, Global, this console's profile or this game.
        *companionViewRows(s, changed, select).toTypedArray<SettingRow?>(),
        // The wings' width against the game's size (BATTLE WINGS, WINGS while their wings can show; a DS game's WINGS and
        // TOUCH PIECES).
        (s.wingsShown && (s.battleAt(com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE, com.pokedaisy.app.companion.LayoutScopes.Level.GAME)?.first?.let { com.pokedaisy.app.companion.Battle.of(it, s.battleAuto) } == com.pokedaisy.app.companion.Battle.WINGS ||
            s.overworldAt(com.pokedaisy.app.companion.LayoutScopes.Key.OVERWORLD, com.pokedaisy.app.companion.LayoutScopes.Level.GAME)?.first?.let { com.pokedaisy.app.companion.Overworld.of(it, s.overworldAuto) } == com.pokedaisy.app.companion.Overworld.WINGS) ||
            s.dsLayout?.usesWingRoom == true).takeIf { it }?.let {
            SettingRow(
                tk("WING ROOM"), s.wingRoom.label,
                labelBadge = NewFeatures.badge(NewFeatures.WING_ROOM) ?: NewFeatures.badge(NewFeatures.COMPANION_VIEWS), subtitle = "How wide the wings are beside the game",
            ) { s.setWingRoom(s.wingRoom.next()); changed() }
        },
        // A foldable half open: the game on one side of the hinge, the companion on the other.
        s.foldLayout?.let { fold ->
            SettingRow(
                tk("FOLD LAYOUT"), onOff(fold), labelBadge = NewFeatures.badge(NewFeatures.FOLD_LAYOUT),
                subtitle = "Half open: the game on one side of the fold",
            ) { s.setFoldLayout(!fold); changed() }
        },
        // The white tab at the screen's right edge that opens it (BACK and the HUD's COMPANION still do).
        s.companionTab?.let { tab ->
            SettingRow(
                tk("COMPANION BUTTON"), onOff(tab),
                labelBadge = NewFeatures.badge(NewFeatures.COMPANION_TAB), subtitle = "The tab at the right edge that opens it",
            ) { s.setCompanionTab(!tab); changed() }
        },
        // Two screens: the game and the companion trade screens (this companion moves with them).
        SettingRow(tk("SWAP SCREENS"), onOff(s.swapScreens)) { s.setSwapScreens(!s.swapScreens); changed() }
            .takeIf { s.usesSecondScreen },
        // Two screens played on one: the second is free for other apps, the companion opens over the game.
        SettingRow(
            tk("SINGLE SCREEN"), onOff(s.singleScreen), subtitle = "Second screen free; companion over the game",
            labelBadge = NewFeatures.badge(NewFeatures.SINGLE_SCREEN),
        ) { s.setSingleScreen(!s.singleScreen); changed() }.takeIf { s.hasSecondScreen },
        // The app's and the companion's colours (the limited-time themes only in their dates): both screens at once.
        com.pokedaisy.app.companion.ui.theme.availableThemes().let { themes ->
            val now = com.pokedaisy.app.companion.ui.theme.AppColors.theme
            SettingRow(
                tk("THEME"), now.label, labelBadge = NewFeatures.badge(NewFeatures.THEMES) ?: NewFeatures.badge(NewFeatures.ROPE_LOOKS),
            ) {
                select(Selector(
                    tk("THEME"), themes.map { it.label }, now.label,
                    badge = { l -> tk("LIMITED").takeIf { themes.firstOrNull { it.label == l }?.season != null } },
                ) { l -> themes.firstOrNull { it.label == l }?.let { s.setAppTheme(it.id); com.pokedaisy.app.companion.ui.theme.AppColors.applyTheme(it) } })
            }
        },
        // OFF / ON / AUTO (the device's), cycled on a tap so each look shows at once: both screens switch together.
        SettingRow(tk("DARK MODE"), DarkMode.setting.label) {
            val pick = DarkMode.setting.next()
            DarkMode.setting = pick
            s.setDarkMode(pick.ordinal)
            changed()
        },
        // The game's frames per second and the app's CPU share, in the game's corner.
        SettingRow(tk("FPS / CPU"), onOff(s.showPerformance), subtitle = "Speed and CPU use in the game's corner") { s.setShowPerformance(!s.showPerformance); changed() },
        groupTitle(tk("COMPANION")),
        // Move effectiveness and the foe's weak-to/resists during battle.
        // Off: the battle buttons alone - no INFO, SUGGESTIONS or move ratings. The rows about them go with it.
        SettingRow(
            tk("BATTLE INFO"), onOff(s.battleInfo), subtitle = "INFO, SUGGESTIONS and move ratings",
            labelBadge = NewFeatures.badge(NewFeatures.BATTLE_INFO) ?: NewFeatures.badge(NewFeatures.DAMAGE_RANGES),
        ) { s.setBattleInfo(!s.battleInfo); changed() },
        SettingRow(tk("BATTLE HINTS"), onOff(s.showHints), subtitle = "Move ratings and the best pick in battle") { s.setShowHints(!s.showHints); changed() }
            .takeIf { s.battleInfo },
        // The battle controls' action menu shows the moves: one tap picks FIGHT and the move.
        // What the BATTLE tab shows first: the battle buttons, or INFO (its own buttons lead back).
        SettingRow(
            tk("BATTLE VIEW"), if (s.battleInfoFirst) tk("INFO") else tk("BUTTONS"), subtitle = "What the BATTLE tab opens on",
            labelBadge = NewFeatures.badge(NewFeatures.BATTLE_VIEW),
        ) { s.setBattleInfoFirst(!s.battleInfoFirst); changed() }.takeIf { s.battleInfo },
        SettingRow(tk("ONE-TAP MOVES"), onOff(s.oneTapMoves), subtitle = "Your moves right on the battle menu") { s.setOneTapMoves(!s.oneTapMoves); changed() },
        // The battle buttons' look: GEN 4 (coloured buttons) or GEN 5 (dark plates round a red and white ball).
        SettingRow(
            tk("BATTLE STYLE"), s.battleStyle.label, subtitle = "The battle buttons' look",
            labelBadge = NewFeatures.badge(NewFeatures.BATTLE_STYLE),
        ) {
            val styles = BattleStyle.entries
            select(Selector(tk("BATTLE STYLE"), styles.map { it.label }, s.battleStyle.label) { l -> s.setBattleStyle(styles.first { it.label == l }) })
        },
        // A STATS page in battle INFO with the foe's IVs / EVs / nature.
        SettingRow(tk("FOE IVS"), onOff(s.showFoeIvs), subtitle = "The foe's hidden stats in battle") { s.setShowFoeIvs(!s.showFoeIvs); changed() }
            .takeIf { s.battleInfo },
        // SPOILERS: this game's, HIDE = the DEX and GUIDE keep to what the game has shown so far (Spoilers.kt).
        SettingRow(
            tk("SPOILERS"), if (com.pokedaisy.app.companion.Spoilers.hiding) tk("HIDE") else tk("SHOW"),
            subtitle = "Hide what the game hasn't shown you yet", labelBadge = NewFeatures.badge(NewFeatures.SPOILER_FREE),
        ) { com.pokedaisy.app.companion.Spoilers.set(!com.pokedaisy.app.companion.Spoilers.hiding); changed() },
        SettingRow(
            tk("BATTLE FOCUS"), onOff(s.battleFocus), subtitle = "Battle info on one page, no scrolling",
            labelBadge = NewFeatures.badge(NewFeatures.BATTLE_FOCUS),
        ) { s.setBattleFocus(!s.battleFocus); changed() },
        SettingRow(tk("TAB BAR"), tr("{0} TABS", barTabs), labelBadge = NewFeatures.badge(NewFeatures.MORE_TAB) ?: NewFeatures.badge(NewFeatures.BOXES_TAB) ?: NewFeatures.badge(NewFeatures.SHINY_HUNT) ?: NewFeatures.badge(NewFeatures.MISSIONS), opensPage = true, subtitle = "Which tabs sit next to the gear") { navigate(Page.TABS) },
        SettingRow(
            tk("HOME TAB"), tr("{0} CARDS", com.pokedaisy.app.companion.HomeTab.cards(s.homeCards).size), opensPage = true,
            labelBadge = NewFeatures.badge(NewFeatures.HOME_TAB), subtitle = "Its cards and shortcuts",
        ) { navigate(Page.HOME_TAB) },
        // The game's menu click on every companion button.
        SettingRow(tk("CLICK SOUND"), onOff(s.clickSound)) { s.setClickSound(!s.clickSound); changed() },
        // Small on / off preferences: the icons' bounce, the map cursor's blink, tab slides, the battle jump.
        SettingRow(tk("TWEAKS"), null, opensPage = true, subtitle = "Small animations and the battle jump") { navigate(Page.TWEAKS) },
    ) + coopRows(s, changed, navigate, pick = { title, choices, current, onPick -> select(Selector(title, choices, current) { onPick(it); changed() }) }, askLock = askLock) + listOfNotNull(
        groupTitle(tk("CONTROLS")),
        SettingRow(tk("GAME BUTTONS"), null, subtitle = "Key bindings: which button presses A, B, START...", opensPage = true) { navigate(Page.BUTTONS) },
        SettingRow(
            tk("HOTKEYS"), onOff(s.hotkeysEnabled), opensPage = true, subtitle = "Button combos for states, FF and more",
            labelBadge = NewFeatures.badge(NewFeatures.COMPANION_HOTKEY_COLUMNS),
        ) { navigate(Page.HOTKEYS) },
        // PC, FLY, a Repel, the bike, a rod, states, FF... on a held button (L3 by default): its own page.
        SettingRow(tk("QUICK MENU"), null, subtitle = "Actions on a held button", labelBadge = quickMenuBadge(), opensPage = true) { navigate(Page.QUICK_MENU) },
        // The on-screen buttons: when they show, layouts, size, extras, EDIT LAYOUT - its own page, with a preview.
        SettingRow(tk("TOUCH CONTROLS"), s.touchStyle.show.label, labelBadge = touchControlsBadge(), opensPage = true, subtitle = "The on-screen buttons: layout, look, skins") { navigate(Page.TOUCH) },
        groupTitle(tk("APP")),
        // THIS GAME ONLY: the running game's own settings from here on (GameOnly), as on the desktop.
        s.thisGameOnly?.let { on ->
            SettingRow(
                tk("THIS GAME ONLY"), onOff(on), subtitle = "This game keeps its own settings",
                labelBadge = NewFeatures.badge(NewFeatures.THIS_GAME_ONLY),
            ) { s.setThisGameOnly(!on); changed() }
        },
        // A card now and then about a feature the player hasn't found (FeatureTips).
        tipsRow(s.tips) { s.setTips(it); changed() },
    ) + powerProfileRows(
        s.powerSetting, com.pokedaisy.app.companion.PowerNow.active,
        // POWER PROFILE: AUTO, then the three profiles, each with a line on what it does (the desktop's words).
        pick = {
            select(Selector(tk("POWER PROFILE"), powerSettingLabels(), s.powerSetting.label, detail = ::powerSettingDetail) { l ->
                powerSettingOf(l)?.let { s.setPowerSetting(it); changed() }
            })
        },
        edit = { navigate(Page.POWER) },
    ) + listOfNotNull(
        // WHERE WAS I? over the game after a break of an hour or more (Recap.kt), as on the desktop.
        SettingRow(
            tk("RECAP ON START"), onOff(s.recapOnStart),
            labelBadge = NewFeatures.badge(NewFeatures.RECAP),
        ) { s.setRecapOnStart(!s.recapOnStart); changed() },
        // WEEKLY CHALLENGES: the WEEKLY tab and its download (Weekly.kt), as on the desktop.
        SettingRow(
            tk("WEEKLY CHALLENGES"), onOff(s.weeklyChallenges),
            labelBadge = NewFeatures.badge(NewFeatures.WEEKLY),
        ) { s.setWeeklyChallenges(!s.weeklyChallenges); changed() },
        // AUTO: the ROM's own language. Applies at once, both screens.
        SettingRow("LANGUAGE", L10n.settingLabel(s.appLanguage)) {
            val opts = L10n.options
            select(Selector("LANGUAGE", opts.map { it.second }, opts.first { it.first == s.appLanguage }.second) { l ->
                s.setAppLanguage(opts.first { it.second == l }.first)
            })
        },
        // PokeDaisy's Discord server, opened in the browser (or the Discord app) on the main screen.
        SettingRow(
            "DISCORD", null,
            labelBadge = NewFeatures.badge(NewFeatures.DISCORD), labelIcon = { DiscordMark() },
        ) { s.openDiscord() },
        // The manual: every tab and setting explained (served by the website, kept for offline reading).
        SettingRow(tk("HELP"), null, opensPage = true) { navigate(Page.HELP) },
    )
}

/** The CO-OP group: LINK (companion only, the state and why), PAIR (top screen), PARTNERS, RELAY (top screen) and RELAY ONLY. */
internal fun coopRows(
    s: CompanionSettings, changed: () -> Unit, navigate: (Page) -> Unit,
    pick: (title: String, choices: List<String>, current: String, onPick: (String) -> Unit) -> Unit,
    /** Shows PLAY TOGETHER ONLY's confirm (the screen draws it); the row is hidden while the settings carry no lock state. */
    askLock: (CoopLockAsk) -> Unit = {},
): List<SettingRow> {
    if (!s.coopEnabled) return emptyList()
    val state = s.coopState
    val pairs = s.coopPairs
    val partnerName = when (state) {
        is com.pokedaisy.app.companion.coop.CoopState.Off -> null
        is com.pokedaisy.app.companion.coop.CoopState.Connecting -> state.partner.name
        is com.pokedaisy.app.companion.coop.CoopState.Connected -> state.partner.name
        is com.pokedaisy.app.companion.coop.CoopState.Disconnected -> state.partner.name
    }
    val why = when (state) {
        is com.pokedaisy.app.companion.coop.CoopState.Off -> when (state.reason) {
            com.pokedaisy.app.companion.coop.CoopOffReason.NOT_PAIRED -> "Pair it on the top screen: CO-OP"
            com.pokedaisy.app.companion.coop.CoopOffReason.CHEATS_ON -> "Turn cheats off to play together"
            com.pokedaisy.app.companion.coop.CoopOffReason.NOT_EMERALD -> "Co-op needs English Pokémon Emerald."
            else -> null
        }
        is com.pokedaisy.app.companion.coop.CoopState.Disconnected -> when (state.reason) {
            com.pokedaisy.app.companion.coop.CoopDropReason.CLOSED, com.pokedaisy.app.companion.coop.CoopDropReason.NETWORK -> {
                val secs = ((state.retryAtMs - System.currentTimeMillis() + 999) / 1000).coerceAtLeast(0)
                tr("{0}: trying again in {1} s", state.partner.name, secs.toString())
            }
            else -> partnerName
        }
        else -> partnerName
    }
    return listOf(
        groupTitle(tk("CO-OP")),
        SettingRow(tk("LINK"), coopLinkLabel(state), subtitle = why) {},
        SettingRow(tk("PAIR"), null, enabled = false, labelBadge = NewFeatures.badge(NewFeatures.COOP), subtitle = "On the top screen: Settings > CO-OP") {},
        SettingRow(tk("PARTNERS"), if (pairs.isEmpty()) tk("NONE") else pairs.size.toString(), opensPage = true) { navigate(Page.COOP_PARTNERS) },
        nearbyRangeRow(s.coopNearbyRange, pick) { s.coopNearbyRange = it },
        SettingRow(tk("RELAY"), s.coopRelayValue, enabled = false, subtitle = "Change it in Settings on the top screen") {},
        SettingRow(tk("RELAY ONLY"), if (s.coopRelayOnly) tk("ON") else tk("OFF")) { s.setCoopRelayOnly(!s.coopRelayOnly); changed() },
    ) + listOfNotNull(
        coopLockRow(s.coopLock, s.coopLockActions, partnerName ?: "", askLock),
    )
}

/** NEARBY RANGE (both screens): how far away a partner's battle can be joined from, in steps. */
internal val COOP_NEARBY_RANGES = listOf(2, 4, 8, 16, 32)

internal fun nearbyRangeRow(
    current: Int,
    pick: (title: String, choices: List<String>, current: String, onPick: (String) -> Unit) -> Unit,
    set: (Int) -> Unit,
): SettingRow {
    val labels = COOP_NEARBY_RANGES.map { tr("{0} STEPS", it) }
    val now = tr("{0} STEPS", if (current in COOP_NEARBY_RANGES) current else 8)
    return SettingRow(tk("NEARBY RANGE"), now, labelBadge = NewFeatures.badge(NewFeatures.COOP), subtitle = "How close you must be to join") {
        pick(tk("NEARBY RANGE"), labels, now) { l -> set(COOP_NEARBY_RANGES[labels.indexOf(l)]) }
    }
}

/** CHEATS' value on the options: OFF, or how many of this game's cheats are on. */
private fun cheatsValue(s: CompanionSettings): String =
    if (!s.cheatsEnabled) tk("OFF") else tr("{0} ON", s.cheats.count { it.enabled })

/**
 * CHEATS: the master switch, then one row per cheat of this game, each flipping
 * live (the game loads it on the next frame). Adding codes needs a keyboard, so
 * that's the top screen's Settings > CHEATS; with none yet, this page says so.
 */
private fun cheatRows(s: CompanionSettings, changed: () -> Unit): List<SettingRow> {
    fun onOff(on: Boolean) = if (on) tk("ON") else tk("OFF")
    val master = s.cheatsEnabled
    val cheats = s.cheats
    return listOf(SettingRow(tk("CHEATS"), onOff(master), subtitle = "GameShark, Action Replay and CodeBreaker codes") { s.setCheatsEnabled(!master); changed() }) +
        if (cheats.isEmpty()) {
            listOf(
                SettingRow(tk("NO CHEATS FOR THIS GAME"), null, enabled = false) {},
                SettingRow(tk("ADD THEM IN SETTINGS ON THE TOP SCREEN"), null, enabled = false) {},
            )
        } else {
            // Greyed out with the master switch off, like HOTKEYS' binds.
            cheats.mapIndexed { i, c ->
                SettingRow(c.name, onOff(c.enabled), enabled = master) { s.setCheatEnabled(i, !c.enabled); changed() }
            }
        }
}


/** SPEED OPTIONS: SCENE SPEEDS, then how fast-forward behaves and sounds. */
private fun speedRows(s: CompanionSettings, changed: () -> Unit, select: (Selector) -> Unit): List<SettingRow> =
    listOf(groupTitle(tk("SCENE SPEEDS"))) + sceneRows(s, changed, select) + listOf(
        groupTitle(tk("FAST-FORWARD")),
        // SMART: menus (party, bag, ... in battle too) and the region map at 1x; NORMAL: fast everywhere.
        SettingRow(tk("FF MODE"), s.ffMode.label, subtitle = "SMART slows down for menus and the map") {
            val modes = FfMode.entries
            select(Selector(tk("FF MODE"), modes.map { it.label }, s.ffMode.label) { l -> s.setFfMode(modes.first { it.label == l }); changed() })
        },
        // STEADY / SPED-UP / OFF (FfMusicMode's order).
        SettingRow(tk("FF MUSIC"), s.ffMusicMode.label, subtitle = "What you hear while fast-forwarding") {
            val modes = FfMusicMode.entries
            select(Selector(tk("FF MUSIC"), modes.map { it.label }, s.ffMusicMode.label) { l -> s.setFfMusicMode(modes.first { it.label == l }); changed() })
        },
        groupTitle(tk("SLOW MOTION")),
        // SLOWMO HOLD's, SLOW TOGGLE's and the QUICK MENU's SLOW pace: 0.75x, 0.5x or 0.25x (the desktop's SLOW SPEED).
        slowSpeedLabel(s.slowSpeed).let { now ->
            SettingRow(tk("SLOW SPEED"), now, subtitle = "How slow SLOW and SLOWMO HOLD play",
                labelBadge = NewFeatures.badge(NewFeatures.SLOW_MOTION)) {
                val labels = com.pokedaisy.app.companion.SLOW_SPEEDS.map(::slowSpeedLabel)
                select(Selector(tk("SLOW SPEED"), labels, now) { l ->
                    s.setSlowSpeed(com.pokedaisy.app.companion.SLOW_SPEEDS[labels.indexOf(l)]); changed()
                })
            }
        },
    )

private fun slowSpeedLabel(v: Float) = "${v.toString().removeSuffix(".0")}x"

/** DISPLAY OPTIONS: what's around the game (the status bar, the shaders, an overlay) and an upright phone's companion. */
private fun displayRows(s: CompanionSettings, changed: () -> Unit, navigate: (Page) -> Unit, select: (Selector) -> Unit): List<SettingRow> =
    listOfNotNull(
        // Game, location, money, clock and battery: OFF, over the game, or over these tabs.
        SettingRow(tk("STATUS BAR"), statusBarLabel(s.statusBar, s.statusBarOnCompanion), subtitle = "Place, money, clock and battery") {
            select(Selector(tk("STATUS BAR"), STATUS_BAR_PLACES, statusBarLabel(s.statusBar, s.statusBarOnCompanion)) {
                val i = STATUS_BAR_PLACES.indexOf(it)
                if (i > 0) s.setStatusBarOnCompanion(i == 2)
                s.setStatusBar(i > 0)
            })
        },
        // FILTER (LCD / LCD PAPER / SCANLINES / CRT) and GBA COLORS, on their own page.
        SettingRow(tk("SHADERS"), s.screenFilter.label, opensPage = true, subtitle = "LCD, CRT and scanline looks, smoothing") { navigate(Page.SHADERS) },
        // A frame around the game: NONE, the built-in ones, the player's imports (added on the top screen). Live. Only
        // where it shows (not held upright, with WIDE in use or on a DS game's layouts).
        s.overlayChoices.takeIf { it.isNotEmpty() && s.overlayApplies }?.let { choices ->
            val current = choices.firstOrNull { it.first == s.overlay }?.second ?: choices.first().second
            SettingRow(tk("OVERLAY"), current, subtitle = "A frame around the game") {
                select(Selector(tk("OVERLAY"), choices.map { it.second }, current) { l ->
                    choices.firstOrNull { it.second == l }?.let { s.setOverlay(it.first) }
                })
            }
        },
        // A slow device: the companion redrawn less, without animations, so the game's buttons don't wait on it.
        lightCompanionRow({ title, choices, current, onPick -> select(Selector(title, choices, current) { onPick(it); changed() }) }) { s.setLightCompanion(it) },
        // A phone upright: the companion along the screen's bottom, or right under the game (the touch controls below it).
        s.portraitUnderGame?.let { under ->
            uprightCompanionRow(under, s.gameAspect == GameAspect.WIDE && s.wideSupported, s.touchControlsShown) { s.setPortraitUnderGame(it); changed() }
        },
    )

/** SCENE SPEEDS (GitHub #43 / #85): each one SAME (GAME SPEED's) or 1x ... 4x, while FF is off; it applies at once. */
private fun sceneRows(s: CompanionSettings, changed: () -> Unit, select: (Selector) -> Unit): List<SettingRow> {
    val labels = SCENE_SPEEDS.map(::sceneSpeedLabel)
    fun row(label: String, value: Float, enabled: Boolean = true, set: (Float) -> Unit) =
        SettingRow(label, if (enabled) sceneSpeedLabel(value) else tk("N/A"), enabled = enabled, subtitle = if (enabled) null else NaReasons.SCENE) {
            if (enabled) select(Selector(label, labels, sceneSpeedLabel(value)) { l -> set(SCENE_SPEEDS[labels.indexOf(l)]); changed() })
        }
    return listOf(
        // The whole battle: its text, its animations, the turns (its bag and party screens are MENU's).
        row(tk("BATTLE SPEED"), s.battleSpeed, set = s::setBattleSpeed),
        // A text box (or the START menu) up on the field: the words come out that much faster.
        row(tk("TEXT SPEED"), s.textSpeed, s.fieldReadable, s::setTextSpeed),
        // Menu screens: the party, the bag, the summary, the PC, the region map...
        row(tk("MENU SPEED"), s.menuSpeed, set = s::setMenuSpeed),
        // Riding a bike / surfing on the field: the whole game at that speed meanwhile (the player's own state, read
        // where the game's player struct is found - N/A until then).
        row(tk("BIKE SPEED"), s.bikeSpeed, s.fieldMovesReadable, s::setBikeSpeed),
        row(tk("SURF SPEED"), s.surfSpeed, s.fieldMovesReadable, s::setSurfSpeed),
    )
}

private fun sceneSpeedLabel(v: Float) = if (v <= 0f) tk("SAME") else speedLabel(v)

/** SHADERS: what the game is drawn through - flips live, the game shows it at once. */
private fun shaderRows(s: CompanionSettings, changed: () -> Unit): List<SettingRow> {
    return listOfNotNull(
        // NONE / LCD grid / LCD PAPER / SCANLINES / CRT.
        // Each tap steps to the next filter, so the game shows each look in turn.
        SettingRow(tk("FILTER"), s.screenFilter.label) { s.setScreenFilter(s.screenFilter.next()); changed() },
        // SOFT / MEDIUM / STRONG, cycling too; greyed out for a filter with no grid.
        SettingRow(tk("GRID"), s.gridStrength.label, enabled = s.screenFilter.hasGrid) {
            if (s.screenFilter.hasGrid) { s.setGridStrength(s.gridStrength.next()); changed() }
        },
        // OFF / xBRZ / xBR / SCALEFX, cycling too: smooths the game's edges before FILTER (the game only). Not on a DS
        // game drawn on the GPU, which skips it.
        SettingRow(tk("SMOOTHING"), if (s.smoothingAvailable) s.smoothing.label else tk("N/A"), enabled = s.smoothingAvailable) {
            if (s.smoothingAvailable) { s.setSmoothing(s.smoothing.next()); changed() }
        }.takeIf { s.smoothingApplies },
        // COLORS, as on the desktop: ORIGINAL, the GBA's own LCD (HANDHELD), OLED, the backlit SP, VBA; stacks with any filter.
        SettingRow(
            tk("COLORS"), tk(com.pokedaisy.app.companion.ScreenColors.name(s.screenColors)),
            labelBadge = NewFeatures.badge(NewFeatures.SCREEN_COLORS),
        ) { s.setScreenColors(com.pokedaisy.app.companion.ScreenColors.next(s.screenColors)); changed() },
        // The GBA's screen with no light of its own: white shows its backing, dark pixels cast a shadow; stacks too.
        SettingRow(tk("UNLIT SCREEN"), if (s.unlitScreen) tk("ON") else tk("OFF"), labelBadge = NewFeatures.badge(NewFeatures.UNLIT_SCREEN)) {
            s.setUnlitScreen(!s.unlitScreen); changed()
        },
        // FILTER and GBA COLORS over this screen too (and the status bar).
        SettingRow(tk("ON COMPANION"), if (s.companionShaders) tk("ON") else tk("OFF")) { s.setCompanionShaders(!s.companionShaders); changed() },
    )
}


private fun rateLabel(v: Float) = if (v <= 0f) tk("INFINITE") else speedLabel(v)

/** 2×, 1.5×, 0.25× (Pixel Operator has no ½ / ¼). */
internal fun speedLabel(v: Float) = (if (v % 1f == 0f) "${v.toInt()}" else "$v") + "×"

/** A binding row's value: its keys, or (while it waits) what to press and the keys held so far. */
private fun bindingValue(capture: KeyCapture?, title: String, keys: List<String>?): String {
    val r = capture?.request?.takeIf { capture.isFor(title) } ?: return KeyCapture.labels(keys)
    return keyCaptureValue(capture, r)
}

/** A tap on a binding row: waits for its keys, or stops waiting when it already was. */
private fun KeyCapture.toggle(title: String, request: () -> KeyCapture.Request) {
    if (isFor(title)) cancel() else start(request())
}

/** WILD ENCOUNTERS' value: ON (the game's own rate) or OFF. */
/** GAME VOLUME's value (both screens): "100%" .. "0%". */
internal fun gameVolumeLabel(percent: Int) = "$percent%"

/** GAME VOLUME's slider (both screens): 0 - 100% in [com.pokedaisy.app.GameVolume.STEP]s, [set] on every move. */
internal fun gameVolumeSlider(percent: Int, set: (Int) -> Unit) =
    SettingSlider(percent, 0..100, com.pokedaisy.app.GameVolume.STEP, set)

internal fun wildEncountersLabel(percent: Int) = if (percent == 0) tk("OFF") else tk("ON")

/** SHINY ODDS' value: NORMAL (the game's own 1 in 8192), else "1 IN n". */
private fun shinyOddsLabel(odds: Int): String =
    if (odds >= com.pokedaisy.app.companion.data.ShinyOdds.NORMAL) tk("NORMAL") else tr("1 IN {0}", odds)

/** SHINY ODDS' pick-list disclaimer: what a save checker may say, and the achievements' pause. */
private const val SHINY_ODDS_NOTE = "Save checkers may flag these shinies. Achievements pause."

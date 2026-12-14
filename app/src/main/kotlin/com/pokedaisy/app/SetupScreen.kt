package com.pokedaisy.app

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.remember
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.ui.draw.clip
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.KeyCapture
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.AppBackdrop
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.KeyBindRow
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionLine
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionTextField
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.companion.ui.SettingRow
import com.pokedaisy.app.companion.ui.keyCaptureHint
import com.pokedaisy.app.companion.ui.keyCaptureValue
import com.pokedaisy.app.companion.ui.look.LookButton
import com.pokedaisy.app.companion.ui.look.LookField
import com.pokedaisy.app.companion.ui.look.LookPara
import com.pokedaisy.app.companion.ui.look.LookProgress
import com.pokedaisy.app.companion.ui.look.LookRow
import com.pokedaisy.app.companion.ui.look.LookSetupFrame
import com.pokedaisy.app.companion.ui.look.LookSubhead
import com.pokedaisy.app.companion.ui.look.LookText
import com.pokedaisy.app.companion.ui.look.LookTheme
import com.pokedaisy.app.companion.ui.look.RopeLook
import com.pokedaisy.app.companion.ui.look.sentenceCase
import androidx.compose.ui.graphics.ImageBitmap

/**
 * First-time setup, on the library's screen: link ROMs folders, pick where saves
 * go, check the buttons, sign in to ScreenScraper (game media), add a cover key - each one
 * skippable, each one also in Settings.
 * [LibraryActivity] owns the folder pickers and background work and feeds this.
 */
internal class SetupState {
    enum class Step { LOOK, ROMS, SAVES, BUTTONS, MEDIA, COVERS }

    /** The steps shown: GAME MEDIA only while ScreenScraper is on. */
    val steps: List<Step> = Step.entries.filter { it != Step.MEDIA || ScreenScraperClient.enabled }
    var step by mutableStateOf(Step.LOOK)
    /** PICK A LOOK: the theme id picked (Prefs.appTheme), the classic one or one of Ropeaway's three looks. */
    var look by mutableIntStateOf(30)
    val index get() = steps.indexOf(step)
    /** Opened by Settings' RUN SETUP: BACK on the first step returns there. */
    var fromSettings by mutableStateOf(false)
    /** Whether BACK has somewhere to go: an earlier step, or Settings. */
    val canGoBack get() = index > 0 || fromSettings
    /** False until All files access is granted - picking a folder asks for it first. */
    var hasAccess by mutableStateOf(true)
    /** The folder pick waiting on Android's All files access page, resumed on return. */
    var awaitingAccess: Step? = null

    /** The linked ROMs folders, as [Prefs.romsFolders] has them. */
    var romsFolders by mutableStateOf<List<String>>(emptyList())
    var scanning by mutableStateOf(false)
    var checked by mutableIntStateOf(0)
    var toCheck by mutableIntStateOf(0)
    /** Names of the supported games in [romsFolders]; null until a scan finishes. */
    var found by mutableStateOf<List<String>?>(null)

    /** Null = the app's own saves folder. */
    var savesDir by mutableStateOf<String?>(null)
    /** Saves go beside each ROM ([Prefs.savesBesideGame]); [savesDir] is then only where older saves are looked for. */
    var savesBeside by mutableStateOf(true)
    var suggestions by mutableStateOf<List<SavesLocation.Suggestion>>(emptyList())

    /** GAME BUTTONS: each GBA button's keys as bound now, read again after every change. */
    var buttons by mutableStateOf<Map<GbaControls.Btn, List<String>>>(emptyMap())
    /** GAME BUTTONS: the row waiting for a button press (every key goes to it meanwhile). */
    val capture = KeyCapture()

    /** GAME MEDIA: the ScreenScraper sign-in (its media pass runs in [covers]). */
    var ssLogin by mutableStateOf(ScreenScraperLogin())

    var apiKey by mutableStateOf("")
    var raKey by mutableStateOf("")
    var keySaved by mutableStateOf(false)
    /** COVER ART: the keys as last saved (Prefs), so each row can say SAVED, or that what's typed isn't yet. */
    var savedApiKey by mutableStateOf("")
    var savedRaKey by mutableStateOf("")
    /** A key typed or pasted that SAVE (or NEXT) hasn't stored yet. */
    val keysChanged get() = apiKey.trim() != savedApiKey || raKey.trim() != savedRaKey
    val covers = CoverSync()
}

@Composable
internal fun SetupScreen(
    s: SetupState,
    m: GbaTextMetrics,
    small: GbaTextMetrics,
    onChooseRoms: () -> Unit,
    /** REMOVE on one of the ROMS step's folders. */
    onRemoveRoms: (String) -> Unit = {},
    onChooseSaves: () -> Unit,
    /** (beside each ROM, else the saves folder: the app's own when null). */
    onUseSaves: (Boolean, String?) -> Unit,
    onOpenPage: (String) -> Unit,
    onSaveKey: () -> Unit,
    onBack: () -> Unit,
    onNext: () -> Unit,
    /** GAME BUTTONS: what binding [GbaControls.Btn] does once its button is pressed (the step's rows bind in place). */
    buttonRequest: (GbaControls.Btn) -> KeyCapture.Request = { KeyCapture.Request(it.title, chord = false, onDone = {}) },
    onScreenScraperSignIn: () -> Unit = {},
    onScreenScraperSignOut: () -> Unit = {},
    /** PICK A LOOK: a theme id (one of Ropeaway's three looks). */
    onPickLook: (Int) -> Unit = {},
    /** The look setup is drawn in (the one picked), or null for the pixel OPTION windows. */
    look: RopeLook? = null,
    dark: Boolean = false,
    logo: ImageBitmap? = null,
) {
    val steps = s.steps
    if (look != null) {
        LookSetup(
            s, look, dark, logo, onChooseRoms, onRemoveRoms, onChooseSaves, onUseSaves, onOpenPage, onSaveKey, onBack, onNext, buttonRequest, onPickLook,
            onScreenScraperSignIn, onScreenScraperSignOut,
        )
        return
    }
    Box(Modifier.fillMaxSize()) {
        AppBackdrop()
        Column(Modifier.fillMaxSize().padding(16.dp)) {
            OptionTitleWindow(
                tr("WELCOME TO ROPEAWAY"), m,
                trailing = "${s.index + 1} / ${steps.size}",
                onBack = if (s.canGoBack) onBack else null,
            )
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
                Column(Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(horizontal = m.u * 4)) {
                    when (s.step) {
                        SetupState.Step.LOOK -> LookStep(s, m, small, s.index + 1, steps.size, onPickLook)
                        SetupState.Step.ROMS -> RomsStep(s, m, small, onChooseRoms, onRemoveRoms)
                        SetupState.Step.SAVES -> SavesStep(s, m, small, onChooseSaves, onUseSaves)
                        SetupState.Step.BUTTONS -> ButtonsStep(s, m, small, buttonRequest)
                        SetupState.Step.MEDIA -> ScreenScraperSetupStep(
                            s.ssLogin, s.covers, m, small,
                            onSignIn = onScreenScraperSignIn, onSignOut = onScreenScraperSignOut,
                            onSignUp = { onOpenPage(ScreenScraperClient.SIGN_UP_PAGE) },
                        )
                        SetupState.Step.COVERS -> CoversStep(s, m, small, onOpenPage, onSaveKey)
                    }
                }
            }
            Spacer(Modifier.height(m.u * 4))
            Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                if (s.canGoBack) {
                    OptionButton(tr("BACK"), m, enabled = !s.scanning, modifier = Modifier.widthIn(min = 160.dp), onClick = onBack)
                }
                Spacer(Modifier.weight(1f))
                val skipping = skipping(s)
                OptionButton(
                    nextLabel(s),
                    m, emphasis = !skipping, enabled = !s.scanning,
                    modifier = Modifier.widthIn(min = 160.dp),
                    onClick = onNext,
                )
            }
        }
    }
}

/** NEXT's job on this step: SKIP while nothing was done on an optional one, DONE on the last. */
private fun skipping(s: SetupState) = when (s.step) {
    SetupState.Step.LOOK -> false
    SetupState.Step.ROMS -> s.romsFolders.isEmpty()
    SetupState.Step.SAVES -> false
    SetupState.Step.BUTTONS -> false
    SetupState.Step.MEDIA -> s.ssLogin.signedInAs == null
    SetupState.Step.COVERS -> !s.keySaved && !(s.keysChanged && (s.apiKey.isNotBlank() || s.raKey.isNotBlank()))
}

private fun nextLabel(s: SetupState) = when {
    skipping(s) -> tr("SKIP")
    s.step == s.steps.last() -> tr("DONE")
    else -> tr("NEXT|continue")
}

@Composable
private fun Heading(text: String, m: GbaTextMetrics) {
    GbaText(text, OptionColors.label, OptionColors.labelShadow, m, Modifier.padding(top = m.u * 2, bottom = m.u * 2))
}

@Composable
private fun Para(text: String, small: GbaTextMetrics, muted: Boolean = false) {
    GbaText(
        text,
        if (muted) OptionColors.muted else OptionColors.label,
        if (muted) OptionColors.mutedShadow else OptionColors.labelShadow,
        small, maxLines = Int.MAX_VALUE, modifier = Modifier.padding(bottom = small.u * 4),
    )
}

/** PICK A LOOK, as on the desktop's GET STARTED: each look shown as a small card drawn in it. */
@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun LookStep(s: SetupState, m: GbaTextMetrics, small: GbaTextMetrics, number: Int, count: Int, onPick: (Int) -> Unit) {
    Heading(tr("PICK A LOOK"), m)
    Para(tr("Step {0} of {1}. How the app looks outside a game. SETTINGS > THEME changes it later.", number, count), small)
    val looks = com.pokedaisy.app.companion.ui.look.RopeLook.entries
    androidx.compose.foundation.layout.FlowRow(
        horizontalArrangement = Arrangement.spacedBy(m.u * 4),
        verticalArrangement = Arrangement.spacedBy(m.u * 4),
        modifier = Modifier.padding(bottom = m.u * 4),
    ) {
        for (look in looks) {
            LookChoice(look.id, s.look == look.id, onPick) {
                com.pokedaisy.app.companion.ui.look.LookSample(look)
            }
        }
    }
}

@Composable
private fun LookChoice(id: Int, on: Boolean, onPick: (Int) -> Unit, content: @Composable () -> Unit) {
    val shape = androidx.compose.foundation.shape.RoundedCornerShape(14.dp)
    Box(
        Modifier.width(160.dp).height(112.dp)
            .border(if (on) 4.dp else 1.dp, if (on) OptionColors.value else OptionColors.muted, shape)
            .padding(if (on) 4.dp else 1.dp)
            .clip(shape)
            .clickable { onPick(id) },
    ) { content() }
}

@Composable
private fun RomsStep(s: SetupState, m: GbaTextMetrics, small: GbaTextMetrics, onChoose: () -> Unit, onRemove: (String) -> Unit) {
    Heading(tr("YOUR ROMS FOLDERS"), m)
    Para(
        tr("Pick the folders you keep your games in. Ropeaway adds every game from them that the second screen supports, plays them right where they are (nothing is copied), and looks for new ones each time you open the app."),
        small,
    )
    Para(
        tr("You can add several. Picking just the folders with your games (gba, gbc, nds) is quicker to look through than one big folder of everything."),
        small, muted = true,
    )
    if (!s.hasAccess) {
        Para(
            tr("Android asks you to allow All files access first, so Ropeaway can open games and saves outside its own folder. Turn it on and come back here."),
            small, muted = true,
        )
    }
    s.romsFolders.forEach { folder ->
        Row(Modifier.fillMaxWidth().padding(bottom = m.u * 3), verticalAlignment = Alignment.CenterVertically) {
            GbaText(shortPath(folder), OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 2)
            Spacer(Modifier.width(m.u * 4))
            OptionButton(tr("REMOVE"), small, enabled = !s.scanning, onClick = { onRemove(folder) })
        }
    }
    OptionButton(if (s.romsFolders.isEmpty()) tr("CHOOSE FOLDER") else tr("ADD FOLDER"), m, emphasis = s.romsFolders.isEmpty(), enabled = !s.scanning, onClick = onChoose)
    Spacer(Modifier.height(m.u * 4))
    if (s.romsFolders.isNotEmpty()) {
        RomsFound(s, m, small)
        Spacer(Modifier.height(m.u * 4))
    }
    Para(
        tr("This is optional: skip it and add games one at a time with + in the library. You can add folders later with + or in SETTINGS > FOLDERS."),
        small, muted = true,
    )
}

/** The ROMS step's scan: its progress, then the games it found. */
@Composable
private fun RomsFound(s: SetupState, m: GbaTextMetrics, small: GbaTextMetrics) {
    val found = s.found
    when {
        s.scanning -> {
            GbaText(tr("LOOKING FOR GAMES… {0} / {1}", s.checked, s.toCheck), OptionColors.label, OptionColors.labelShadow, m)
            Spacer(Modifier.height(m.u * 3))
            SyncProgressBar(if (s.toCheck > 0) s.checked.toFloat() / s.toCheck else 0f, m)
        }
        found == null -> {}
        found.isEmpty() -> Para(
            tr("No supported games in there. Add another folder, or skip and add games with + later."), small,
        )
        else -> {
            GbaText(if (found.size == 1) tr("FOUND 1 GAME") else tr("FOUND {0} GAMES", found.size), OptionColors.value, OptionColors.valueShadow, m)
            Spacer(Modifier.height(m.u * 2))
            // Two columns: the landscape screen fits more games without scrolling.
            found.chunked(2).forEach { pair ->
                Row(Modifier.fillMaxWidth().padding(vertical = small.u), horizontalArrangement = Arrangement.spacedBy(m.u * 8)) {
                    pair.forEach { GbaText(it, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f)) }
                    if (pair.size == 1) Spacer(Modifier.weight(1f))
                }
            }
        }
    }
}

@Composable
private fun SavesStep(
    s: SetupState,
    m: GbaTextMetrics,
    small: GbaTextMetrics,
    onChoose: () -> Unit,
    onUse: (Boolean, String?) -> Unit,
) {
    Heading(tr("GAME SAVES"), m)
    Para(
        tr("Where should your saves go? Beside each game, a game's save sits next to its ROM with the same name (Game.gba, Game.sav), the way most emulators keep it, so every device that plays the same synced ROMs folder shares one save. If you'd rather keep saves in a folder of their own (RetroArch's, for one), pick it: a game finds its save by the ROM's file name (.sav or .srm)."),
        small,
    )
    val listed = s.suggestions.map { it.dir.absolutePath }
    OptionLine(tr("BESIDE THE GAME"), tr("DEFAULT"), selected = s.savesBeside, m, labelWeight = 0.75f, divider = true) { onUse(true, null) }
    OptionLine(tr("KEEP THEM IN ROPEAWAY"), null, selected = !s.savesBeside && s.savesDir == null, m, labelWeight = 0.75f, divider = true) { onUse(false, null) }
    s.suggestions.forEach { sug ->
        OptionLine(
            shortPath(sug.dir.absolutePath), if (sug.saves == 1) tr("1 SAVE") else tr("{0} SAVES", sug.saves),
            selected = !s.savesBeside && s.savesDir == sug.dir.absolutePath, m, labelWeight = 0.75f, divider = true,
        ) { onUse(false, sug.dir.absolutePath) }
    }
    s.savesDir?.takeIf { it !in listed && !s.savesBeside }?.let { dir ->
        OptionLine(shortPath(dir), null, selected = true, m, labelWeight = 0.75f, divider = true) { }
    }
    OptionLine(tr("CHOOSE ANOTHER FOLDER…"), null, selected = false, m, onClick = onChoose)
    Spacer(Modifier.height(m.u * 4))
    if (!s.hasAccess) {
        Para(tr("Choosing a folder asks for All files access first, as games and saves are opened by path."), small, muted = true)
    }
    Para(tr("You can change this later in SETTINGS > FOLDERS."), small, muted = true)
}

/** GAME BUTTONS (key bindings): what each GBA button is now; a tap on one waits for the device's button, right here. */
@Composable
private fun ButtonsStep(s: SetupState, m: GbaTextMetrics, small: GbaTextMetrics, request: (GbaControls.Btn) -> KeyCapture.Request) {
    Heading(tr("GAME BUTTONS"), m)
    Para(
        tr("Which button on your device presses each GBA button - key bindings, or remapping, in other emulators. Check A and B first: some devices print them the other way round."),
        small,
    )
    Para(tr("To change one, tap it and press the button you want for it. The D-pad and analog stick are fixed."), small, muted = true)
    GbaControls.Group.entries.forEach { group ->
        com.pokedaisy.app.companion.ui.GroupTitleLine(group.title, m, first = group == GbaControls.Group.ALL)
        val btns = GbaControls.Btn.entries.filter { it.group == group }
        btns.forEachIndexed { i, btn ->
            KeyBindRow(
                btn.title, s.buttons[btn], s.capture, m, small, divider = i < btns.lastIndex, subtitle = btn.subtitle,
            ) { request(btn) }
        }
    }
    Spacer(Modifier.height(m.u * 4))
    Para(tr("You can change this later in SETTINGS > GAME BUTTONS."), small, muted = true)
}

@Composable
private fun CoversStep(
    s: SetupState,
    m: GbaTextMetrics,
    small: GbaTextMetrics,
    onOpenPage: (String) -> Unit,
    onSaveKey: () -> Unit,
) {
    Heading(tr("COVER ART (OPTIONAL)"), m)
    Para(
        tr("Library covers are box art from RetroAchievements, or icons from SteamGridDB for games it doesn't have. Each needs your own free key: open the site, copy the key and paste it below - one is enough."),
        small,
    )
    Para(tr("Skip this if you like - you can add a key any time in SETTINGS > COVER ART."), small, muted = true)
    // One service at a time: its key field across the width, the page to get one under it.
    for ((site, page, ra) in listOf(
        Triple("RetroAchievements", CoverArtSync.RA_KEY_PAGE, true),
        Triple("SteamGridDB", CoverArtSync.STEAMGRIDDB_KEY_PAGE, false),
    )) {
        Spacer(Modifier.height(m.u * 4))
        Para(tr("{0} KEY", site.uppercase()), small)
        if (ra) OptionTextField(s.raKey, { s.raKey = it.trim() }, m, Modifier.fillMaxWidth(), placeholder = tr("paste key here"))
        else OptionTextField(s.apiKey, { s.apiKey = it.trim() }, m, Modifier.fillMaxWidth(), placeholder = tr("paste key here"))
        Spacer(Modifier.height(m.u * 2))
        OptionButton(tr("GET A FREE KEY"), m, onClick = { onOpenPage(page) })
    }
    Spacer(Modifier.height(m.u * 4))
    Row {
        Spacer(Modifier.weight(1f))
        OptionButton(
            if (s.covers.running) tr("FETCHING…") else tr("SAVE"), m, emphasis = true,
            enabled = !s.covers.running && (s.apiKey.isNotBlank() || s.raKey.isNotBlank()), onClick = onSaveKey,
        )
    }
    if (s.covers.running || s.covers.log.isNotEmpty()) {
        Spacer(Modifier.height(m.u * 6))
        CoverSyncStatus(s.covers, m)
    }
}

// ---- setup in one of Ropeaway's looks (the desktop's GET STARTED pages) ----------------------------------------

/** What each look is, under its name: the desktop's PICK A LOOK rows. */
private fun lookLine(l: RopeLook) = when (l) {
    RopeLook.STICKER -> tr("CREAM, SAGE AND INK")
    RopeLook.HANDHELD -> tr("PURPLE SHELL, GREEN SCREEN")
    RopeLook.NIGHT -> tr("DIM AND WARM, FOR THE DARK")
}

@Composable
private fun LookSetup(
    s: SetupState,
    look: RopeLook,
    dark: Boolean,
    logo: ImageBitmap?,
    onChooseRoms: () -> Unit,
    onRemoveRoms: (String) -> Unit,
    onChooseSaves: () -> Unit,
    onUseSaves: (Boolean, String?) -> Unit,
    onOpenPage: (String) -> Unit,
    onSaveKey: () -> Unit,
    onBack: () -> Unit,
    onNext: () -> Unit,
    buttonRequest: (GbaControls.Btn) -> KeyCapture.Request,
    onPickLook: (Int) -> Unit,
    onSsSignIn: () -> Unit,
    onSsSignOut: () -> Unit,
) {
    val step = tr("Step {0} of {1}.", s.index + 1, s.steps.size)
    val (title, hint) = when (s.step) {
        SetupState.Step.LOOK -> tr("PICK A LOOK") to tr("Step {0} of {1}. How the app looks outside a game. SETTINGS > THEME changes it later.", s.index + 1, s.steps.size)
        SetupState.Step.ROMS -> tr("YOUR ROMS FOLDERS") to step + " " + tr("Pick the folders you keep your games in. Ropeaway adds every game from them that the second screen supports, plays them right where they are (nothing is copied), and looks for new ones each time you open the app.")
        SetupState.Step.SAVES -> tr("GAME SAVES") to step + " " + tr("You can change this later in SETTINGS > FOLDERS.")
        SetupState.Step.BUTTONS -> tr("GAME BUTTONS") to step + " " + tr("To change one, tap it and press the button you want for it. The D-pad and analog stick are fixed.")
        SetupState.Step.MEDIA -> tr("GAME MEDIA (OPTIONAL)") to step + " " + tr("Skip this if you like - sign in any time in SETTINGS > SCREENSCRAPER.")
        SetupState.Step.COVERS -> tr("COVER ART (OPTIONAL)") to step + " " + tr("Skip this if you like - you can add a key any time in SETTINGS > COVER ART.")
    }
    val skip = skipping(s)
    LookSetupFrame(
        look, dark, logo, title, hint,
        back = if (s.canGoBack) sentenceCase(tr("BACK")) else null,
        next = sentenceCase(nextLabel(s)), nextPrimary = !skip, enabled = !s.scanning,
        onBack = onBack, onNext = onNext,
    ) { t ->
        when (s.step) {
            SetupState.Step.LOOK -> RopeLook.entries.forEach { l ->
                LookRow(t, SettingRow(tr(l.label.uppercase()), lookLine(l)) { onPickLook(l.id) }, selected = s.look == l.id)
            }
            SetupState.Step.ROMS -> LookRomsStep(t, s, onChooseRoms, onRemoveRoms)
            SetupState.Step.SAVES -> LookSavesStep(t, s, onChooseSaves, onUseSaves)
            SetupState.Step.BUTTONS -> LookButtonsStep(t, s, buttonRequest)
            SetupState.Step.MEDIA -> LookMediaStep(t, s, onSsSignIn, onSsSignOut) { onOpenPage(ScreenScraperClient.SIGN_UP_PAGE) }
            SetupState.Step.COVERS -> LookCoversStep(t, s, onOpenPage, onSaveKey)
        }
    }
}

/** GAME MEDIA in a look: what ScreenScraper brings, the sign-in (or who is signed in), then the media pass. */
@Composable
private fun LookMediaStep(t: LookTheme, s: SetupState, onSignIn: () -> Unit, onSignOut: () -> Unit, onSignUp: () -> Unit) {
    val login = s.ssLogin
    LookPara(t, tr("ScreenScraper.fr has box art, screenshots, title screens, logos, videos and each game's story. Sign in with your free account and Ropeaway fetches them for every game: covers in the library, and with two screens, everything about the game you're on on the other screen."))
    val name = login.signedInAs
    if (name != null) {
        LookRow(t, SettingRow(sentenceCase(tr("SIGNED IN AS")) + " " + name, tk("SIGN OUT"), onClick = onSignOut))
        login.info?.let { i -> LookPara(t, sentenceCase(tr("{0} OF {1} REQUESTS USED TODAY", i.requestsToday, i.maxRequestsPerDay)), muted = true) }
    } else {
        Row(
            Modifier.fillMaxWidth().padding(horizontal = t.em * 0.8f, vertical = t.em * 0.3f),
            horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f),
        ) {
            LookField(t, login.user, { login.user = it; login.error = null; login.errorDetail = null }, sentenceCase(tr("USERNAME")), Modifier.weight(1f))
            LookField(t, login.password, { login.password = it; login.error = null; login.errorDetail = null }, sentenceCase(tr("PASSWORD")), Modifier.weight(1f), password = true)
        }
        login.error?.let { LookPara(t, sentenceCase(it)) }
        login.errorDetail?.let { LookPara(t, it, muted = true) }
        if (!ScreenScraperClient.hasDeveloperLogin && login.error == null) {
            LookPara(t, tr("This build has no ScreenScraper developer login, so ScreenScraper may refuse to sign in. Release builds have one."), muted = true)
        }
        Row(
            Modifier.fillMaxWidth().padding(horizontal = t.em * 0.8f, vertical = t.em * 0.3f),
            verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f),
        ) {
            LookButton(t, sentenceCase(tr("NO ACCOUNT? SIGN UP")), primary = false, onClick = onSignUp)
            Spacer(Modifier.weight(1f))
            LookButton(t, sentenceCase(if (login.signingIn) tk("SIGNING IN…") else tk("SIGN IN")), primary = true) {
                if (login.canSignIn) onSignIn()
            }
        }
    }
    if (s.covers.running || s.covers.log.isNotEmpty()) {
        LookSubhead(t, coverSyncText(s.covers))
        LookProgress(t, if (s.covers.total > 0) s.covers.index.toFloat() / s.covers.total else 0f)
    }
}

@Composable
private fun LookRomsStep(t: LookTheme, s: SetupState, onChoose: () -> Unit, onRemove: (String) -> Unit) {
    LookPara(t, tr("You can add several. Picking just the folders with your games (gba, gbc, nds) is quicker to look through than one big folder of everything."), muted = true)
    if (!s.hasAccess) {
        LookPara(t, tr("Android asks you to allow All files access first, so Ropeaway can open games and saves outside its own folder. Turn it on and come back here."), muted = true)
    }
    s.romsFolders.forEach { folder ->
        LookRow(t, SettingRow(shortPath(folder), tr("REMOVE"), enabled = !s.scanning) { onRemove(folder) })
    }
    LookRow(
        t, SettingRow(if (s.romsFolders.isEmpty()) tr("CHOOSE FOLDER") else tr("ADD FOLDER"), null, enabled = !s.scanning, opensPage = true, onClick = onChoose),
        selected = s.romsFolders.isEmpty(),
    )
    val found = s.found
    when {
        s.romsFolders.isEmpty() -> {}
        s.scanning -> {
            LookSubhead(t, tr("LOOKING FOR GAMES… {0} / {1}", s.checked, s.toCheck))
            LookProgress(t, if (s.toCheck > 0) s.checked.toFloat() / s.toCheck else 0f)
        }
        found == null -> {}
        found.isEmpty() -> LookPara(t, tr("No supported games in there. Add another folder, or skip and add games with + later."))
        else -> {
            LookSubhead(t, if (found.size == 1) tr("FOUND 1 GAME") else tr("FOUND {0} GAMES", found.size))
            found.chunked(2).forEach { pair ->
                Row(Modifier.fillMaxWidth().padding(horizontal = t.em * 0.8f, vertical = t.em * 0.1f), horizontalArrangement = Arrangement.spacedBy(t.em)) {
                    pair.forEach { LookText(t, it, 0.85f, Modifier.weight(1f)) }
                    if (pair.size == 1) Spacer(Modifier.weight(1f))
                }
            }
        }
    }
    Spacer(Modifier.height(t.em * 0.5f))
    LookPara(t, tr("This is optional: skip it and add games one at a time with + in the library. You can add folders later with + or in SETTINGS > FOLDERS."), muted = true)
}

@Composable
private fun LookSavesStep(t: LookTheme, s: SetupState, onChoose: () -> Unit, onUse: (Boolean, String?) -> Unit) {
    LookPara(t, tr("Where should your saves go? Beside each game, a game's save sits next to its ROM with the same name (Game.gba, Game.sav), the way most emulators keep it, so every device that plays the same synced ROMs folder shares one save. If you'd rather keep saves in a folder of their own (RetroArch's, for one), pick it: a game finds its save by the ROM's file name (.sav or .srm)."))
    val listed = s.suggestions.map { it.dir.absolutePath }
    LookRow(t, SettingRow(tr("BESIDE THE GAME"), tr("DEFAULT")) { onUse(true, null) }, selected = s.savesBeside)
    LookRow(t, SettingRow(tr("KEEP THEM IN ROPEAWAY"), null) { onUse(false, null) }, selected = !s.savesBeside && s.savesDir == null)
    s.suggestions.forEach { sug ->
        LookRow(
            t, SettingRow(shortPath(sug.dir.absolutePath), if (sug.saves == 1) tr("1 SAVE") else tr("{0} SAVES", sug.saves)) { onUse(false, sug.dir.absolutePath) },
            selected = !s.savesBeside && s.savesDir == sug.dir.absolutePath,
        )
    }
    s.savesDir?.takeIf { it !in listed && !s.savesBeside }?.let { dir ->
        LookRow(t, SettingRow(shortPath(dir), null) {}, selected = true)
    }
    LookRow(t, SettingRow(tr("CHOOSE ANOTHER FOLDER…"), null, opensPage = true, onClick = onChoose))
    if (!s.hasAccess) {
        Spacer(Modifier.height(t.em * 0.4f))
        LookPara(t, tr("Choosing a folder asks for All files access first, as games and saves are opened by path."), muted = true)
    }
}

@Composable
private fun LookButtonsStep(t: LookTheme, s: SetupState, request: (GbaControls.Btn) -> KeyCapture.Request) {
    LookPara(t, tr("Which button on your device presses each GBA button - key bindings, or remapping, in other emulators. Check A and B first: some devices print them the other way round."))
    GbaControls.Group.entries.forEach { group ->
        LookSubhead(t, tr(group.title))
        GbaControls.Btn.entries.filter { it.group == group }.forEach { btn ->
            val r = s.capture.request?.takeIf { s.capture.isFor(btn.title) }
            LookRow(
                t,
                SettingRow(
                    tr(btn.title), if (r != null) keyCaptureValue(s.capture, r) else KeyCapture.labels(s.buttons[btn]), subtitle = btn.subtitle,
                ) { if (r != null) s.capture.cancel() else s.capture.start(request(btn)) },
                selected = r != null, rawValue = r == null || s.capture.keys.isNotEmpty(),
            )
            if (r != null) {
                LookPara(t, keyCaptureHint(r))
                Row(Modifier.padding(start = t.em * 0.8f, bottom = t.em * 0.5f), horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f)) {
                    if (r.onClear != null) LookButton(t, sentenceCase(tr("CLEAR {0}", tr(r.title))), primary = false, onClick = s.capture::clear)
                    LookButton(t, sentenceCase(com.pokedaisy.app.companion.i18n.tk("CANCEL")), primary = r.onClear == null, onClick = s.capture::cancel)
                }
            }
        }
    }
}

/** One cover service on the COVER ART step: what it is, why you'd want it, where its key is. */
private class KeyService(
    val site: String, val why: String, val where: String, val page: String,
    val value: String, val saved: String, val set: (String) -> Unit,
)

/** What a key's row says about it: nothing typed, saved, typed but not saved, or not shaped like a key. */
private enum class KeyState { EMPTY, SAVED, UNSAVED, ODD }

private fun keyState(k: KeyService): KeyState {
    val v = k.value.trim()
    return when {
        v.isEmpty() && k.saved.isEmpty() -> KeyState.EMPTY
        v == k.saved -> KeyState.SAVED
        !looksLikeKey(v) && v.isNotEmpty() -> KeyState.ODD
        else -> KeyState.UNSAVED
    }
}

/** Both sites hand out 32 letters and digits; anything far off is most likely a pasted page or a username. */
internal fun looksLikeKey(v: String) = v.length in 20..64 && v.all { it.isLetterOrDigit() }

/**
 * COVER ART in a look: a short line on what the keys are for, then a card per service (its name and state, why it
 * helps, a key field across the card, masked with SHOW and PASTE, and GET A FREE KEY), side by side when there's room,
 * then SAVE. NEXT saves what's typed too, so a key is never left behind.
 */
@Composable
private fun LookCoversStep(t: LookTheme, s: SetupState, onOpenPage: (String) -> Unit, onSaveKey: () -> Unit) {
    LookPara(t, tr("Covers for your library. Add one key or both: they're free, and stay on this device."))
    val services = listOf(
        KeyService(
            "RetroAchievements", tr("Real box art for the original games, matched by the ROM itself."),
            tr("On the site: Settings, then Authentication, then Web API key."), CoverArtSync.RA_KEY_PAGE,
            s.raKey, s.savedRaKey,
        ) { s.raKey = it },
        KeyService(
            "SteamGridDB", tr("Art for ROM hacks and the games RetroAchievements doesn't have."),
            tr("On the site: Preferences, then API, then Generate API key."), CoverArtSync.STEAMGRIDDB_KEY_PAGE,
            s.apiKey, s.savedApiKey,
        ) { s.apiKey = it },
    )
    BoxWithConstraints(Modifier.fillMaxWidth().padding(horizontal = t.em * 0.5f)) {
        if (maxWidth > t.em * 30f) {
            Row(Modifier.fillMaxWidth().height(IntrinsicSize.Min), horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f)) {
                services.forEach { KeyCard(t, it, onOpenPage, Modifier.weight(1f).fillMaxHeight()) }
            }
        } else {
            Column(verticalArrangement = Arrangement.spacedBy(t.em * 0.6f)) {
                services.forEach { KeyCard(t, it, onOpenPage, Modifier.fillMaxWidth()) }
            }
        }
    }
    val canSave = !s.covers.running && s.keysChanged && (s.apiKey.isNotBlank() || s.raKey.isNotBlank() || s.keySaved)
    Row(
        Modifier.fillMaxWidth().padding(horizontal = t.em * 0.8f, vertical = t.em * 0.6f),
        verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f),
    ) {
        val note = when {
            s.covers.running -> coverSyncText(s.covers)
            s.keysChanged -> tr("Not saved yet. Next saves it too.")
            s.keySaved -> tr("Saved. Covers come in as the library fills.")
            else -> tr("No key? Skip: you can add one later.")
        }
        LookText(t, sentenceCase(note), 0.8f, Modifier.weight(1f), alpha = 0.75f, maxLines = 2)
        LookButton(
            t, sentenceCase(if (s.covers.running) tr("FETCHING…") else if (!s.keysChanged && s.keySaved) tr("SAVED") else tr("SAVE KEYS")),
            primary = canSave,
        ) { if (canSave) onSaveKey() }
    }
    if (s.covers.running || s.covers.log.isNotEmpty()) {
        LookProgress(t, if (s.covers.total > 0) s.covers.index.toFloat() / s.covers.total else 0f)
    }
}

@Composable
private fun KeyCard(t: LookTheme, k: KeyService, onOpenPage: (String) -> Unit, modifier: Modifier) {
    val c = t.c
    var show by remember { mutableStateOf(false) }
    val clip = LocalClipboardManager.current
    val state = keyState(k)
    val shape = RoundedCornerShape(t.em * c.radius * 0.8f)
    Column(
        modifier.clip(shape).background(c.ink.copy(alpha = 0.05f))
            .border(maxOf(1f, t.em.value * c.edgeW).dp, if (state == KeyState.SAVED) c.accent else c.edge, shape)
            .padding(t.em * 0.8f),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            LookText(t, k.site, 1.05f, Modifier.weight(1f), bold = true)
            KeyBadge(t, state)
        }
        Spacer(Modifier.height(t.em * 0.25f))
        LookText(t, k.why, 0.8f, alpha = 0.75f, maxLines = 3)
        Spacer(Modifier.height(t.em * 0.7f))
        LookText(t, tr("{0} key", k.site), 0.75f, bold = true, alpha = 0.67f)
        Spacer(Modifier.height(t.em * 0.3f))
        LookField(t, k.value, { k.set(it.trim()) }, tr("Paste your key here"), Modifier.fillMaxWidth(), password = !show)
        if (state == KeyState.ODD) {
            Spacer(Modifier.height(t.em * 0.25f))
            LookText(t, tr("That doesn't look like a key: it's 32 letters and numbers."), 0.75f, maxLines = 2)
        }
        Spacer(Modifier.height(t.em * 0.5f))
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(t.em * 0.45f)) {
            LookButton(t, sentenceCase(tr("PASTE")), primary = false) { clip.getText()?.text?.trim()?.takeIf { it.isNotEmpty() }?.let(k.set) }
            LookButton(t, sentenceCase(if (show) tr("HIDE") else tr("SHOW")), primary = false) { show = !show }
            Spacer(Modifier.weight(1f))
        }
        Spacer(Modifier.height(t.em * 0.5f))
        LookButton(t, sentenceCase(tr("GET A FREE KEY")) + " \u2197", primary = state == KeyState.EMPTY, Modifier.fillMaxWidth(), fill = true) { onOpenPage(k.page) }
        Spacer(Modifier.height(t.em * 0.3f))
        LookText(t, k.where, 0.72f, alpha = 0.6f, maxLines = 2)
    }
}

/** The small tag in a key card's corner. */
@Composable
private fun KeyBadge(t: LookTheme, state: KeyState) {
    val c = t.c
    val (label, on) = when (state) {
        KeyState.EMPTY -> tr("NOT SET") to false
        KeyState.SAVED -> tr("\u2713 SAVED") to true
        KeyState.UNSAVED -> tr("NOT SAVED") to false
        KeyState.ODD -> tr("CHECK KEY") to false
    }
    val shape = RoundedCornerShape(t.em)
    Box(
        Modifier.clip(shape).background(if (on) c.accent else c.ink.copy(alpha = 0.1f)).padding(horizontal = t.em * 0.55f, vertical = t.em * 0.15f),
    ) { LookText(t, sentenceCase(label), 0.7f, color = if (on) c.onAccent else c.ink, bold = true) }
}

/** A folder as the player knows it: internal storage's prefix dropped, an SD card named as one. */
internal fun shortPath(path: String): String = when {
    path.startsWith("/storage/emulated/0/") -> path.removePrefix("/storage/emulated/0/")
    path.startsWith("/storage/") -> tr("SD CARD") + "/" + path.removePrefix("/storage/").substringAfter('/')
    else -> path
}

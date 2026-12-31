package com.pokedaisy.app.fangame

import android.app.Activity
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.os.Handler
import android.os.HandlerThread
import android.os.Looper
import android.system.Os
import android.view.InputDevice
import android.view.KeyEvent
import android.view.ViewGroup
import android.widget.RelativeLayout
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyListState
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.ComposeView
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.dp
import androidx.lifecycle.setViewTreeLifecycleOwner
import androidx.lifecycle.setViewTreeViewModelStoreOwner
import androidx.savedstate.setViewTreeSavedStateRegistryOwner
import com.hatkid.mkxpz.GameCompanion
import com.pokedaisy.app.ComposeHostOwner
import com.pokedaisy.app.Hotkeys
import com.pokedaisy.app.Prefs
import com.pokedaisy.app.companion.AutoDeviceSignals
import com.pokedaisy.app.companion.AutoDevices
import com.pokedaisy.app.companion.AutoGame
import com.pokedaisy.app.companion.AutoLayout
import com.pokedaisy.app.companion.CompanionViewLayout
import com.pokedaisy.app.companion.LayoutScopes
import com.pokedaisy.app.companion.NewFeatures
import com.pokedaisy.app.companion.OpensAs
import com.pokedaisy.app.companion.data.FanBook
import com.pokedaisy.app.companion.data.FanGameJson
import com.pokedaisy.app.companion.data.FanState
import com.pokedaisy.app.companion.i18n.L10n
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.look.FanCompanionButton
import com.pokedaisy.app.companion.ui.look.FanGamePanel
import com.pokedaisy.app.companion.ui.look.FanTab
import com.pokedaisy.app.companion.ui.look.FanWing
import com.pokedaisy.app.companion.ui.look.FanWingSide
import com.pokedaisy.app.companion.ui.look.RopeLook
import com.pokedaisy.app.companion.ui.theme.DarkMode
import java.io.File

/**
 * FAN GAMES' companion over a game on the mkxp-z player (fangame/, MainActivity asks [GameCompanion.Hook]): the
 * look's panel (look/FanGamePanel.kt) sliding over the game's right side, and a COMPANION chip beside the player's
 * menu button that opens it. linux/pc_companion.rb runs inside the game and writes its files where the player said
 * (POKEDAISY_PC_OUT and POKEDAISY_PC_BOOK, fangame/README.md "The companion"); this reads them on a thread of its own,
 * the state twice a second and the book every 15 seconds, as the desktop does.
 *
 * A controller: SELECT opens and closes it; while it's open L / R (or L2 / R2) turn its pages, up and down scroll, B
 * closes it, and the game gets no buttons. Back closes it before it opens the player's menu. While it's
 * closed, L2 / R2 are the player's ZOOM (fangame FanZoom.java).
 *
 * The desktop's views (FanLayout.kt): WINGS, the default, puts the game between two wings (look/FanGamePanel.kt
 * FanWing: the party left, the battle's foes or the map's facts right); FULL SCREEN gives the game the whole screen on
 * the map and the wings back in a battle; PANEL ONLY is the panel alone. The chip beside COMPANION and the DISPLAY
 * LAYOUT hotkey (R3) step through them, kept for every game in files/fan_view.txt (AUTO, the first chip, until one is
 * picked: FanLayout). The wings are drawn under the
 * touch buttons, the panel and its chips over them.
 *
 * Where the panel opens is the app's SETTINGS > COMPANION OPENS AS, as for every other game ([opensNow]: Global's,
 * else the AUTO layout's; LAYOUT FOR has no FAN RPG level on Android yet): a side panel on the right or the left with the game moved aside
 * ([FanLayout.beside]; PANEL LOOK > GLASS leaves the game in place, the panel see-through), a window over the dimmed
 * game, or the whole screen.
 *
 * Two screens (the AYN Thor, the Retroid Pocket Duo; [FanSecondScreen]): the panel
 * fills the second screen all the time and the game has the main one whole, no wings, no chip. SELECT then hands the
 * controller to the panel (a line around it) and back.
 */
class MkxpCompanion : GameCompanion {
    private val open = mutableStateOf(false)
    private val tab = mutableStateOf(FanTab.PARTY)
    private val state = mutableStateOf<FanState?>(null)
    private val book = mutableStateOf<FanBook?>(null)
    private val icons = mutableStateMapOf<String, ImageBitmap>()
    private val lists = FanTab.entries.associateWith { LazyListState() }
    private val main = Handler(Looper.getMainLooper())
    private var thread: HandlerThread? = null
    private var owner: ComposeHostOwner? = null
    private var view: ComposeView? = null
    private var wingsView: ComposeView? = null
    private var scrollPx = 200f

    // ---- the views ----
    /** The view in use ([FanLayout.inUse]) and the one picked by hand (null: it follows AUTO, by the screen). */
    private val fanView = mutableStateOf(FanView.DEFAULT)
    private val fanPick = mutableStateOf<FanView?>(null)
    private val place = mutableStateOf<FanPlace?>(null)
    private val dot = mutableStateOf(false)
    /** COMPANION OPENS AS for this opening, and PANEL LOOK's GLASS (read again each time the panel opens). */
    private val opens = mutableStateOf(OpensAs.SIDE_RIGHT)
    private val glass = mutableStateOf(false)
    private var prefs: Prefs? = null
    /** The touch-button editor is up (its Cancel and Save are where the button would be). */
    private val hidden = mutableStateOf(false)
    private val wingLists = FanWingSide.entries.associateWith { LazyListState() }
    private var area: GameCompanion.GameArea? = null
    private var root: RelativeLayout? = null
    private var filesDir: File? = null

    // ---- two screens ----
    /** The companion is on the second screen ([FanSecondScreen]): the game keeps the whole of its own. */
    private val second = mutableStateOf(false)
    /** The controller is the second screen's panel's (SELECT). */
    private val steered = mutableStateOf(false)
    private var presentation: FanSecondScreen? = null
    private var look = RopeLook.STICKER
    private var placed: FanRect? = null
    private var hotkeys: Hotkeys? = null
    /** DISPLAY LAYOUT's keys bound alone (R3): the game never gets them. */
    private var layoutKeys: Set<Int> = emptySet()

    override fun attach(activity: Activity, layout: RelativeLayout, gameDir: File): Boolean {
        val out = Os.getenv("POKEDAISY_PC_OUT")?.takeIf { it.isNotBlank() } ?: return false
        val bookPath = Os.getenv("POKEDAISY_PC_BOOK")?.takeIf { it.isNotBlank() }
        val prefs = Prefs(activity)
        this.prefs = prefs
        L10n.apply(prefs.appLanguage, null)
        DarkMode.load(activity)
        // The older themes keep the app's OPTION look; the panel has only the new looks, so they get STICKER.
        val look = RopeLook.of(prefs.appTheme) ?: RopeLook.STICKER
        this.look = look
        // The button's dot: the companion or its views are new and it hasn't been opened since (FanLayout.OPENED).
        dot.value = (NewFeatures.isNew(NewFeatures.FANGAME_COMPANION) || NewFeatures.isNew(NewFeatures.FANGAME_WINGS)) &&
            !File(activity.filesDir, FanLayout.OPENED).isFile
        filesDir = activity.filesDir
        fanPick.value = FanLayout.loadPick(activity.filesDir)
        hotkeys = try { Hotkeys.load(activity.filesDir) } catch (_: Exception) { null }
        layoutKeys = hotkeys?.rawBindings?.get(Hotkeys.Action.DISPLAY_LAYOUT).orEmpty()
            .filter { '+' !in it }.mapNotNull { keyCode(it) }.toSet()
        scrollPx = activity.resources.displayMetrics.heightPixels / 5f

        val o = ComposeHostOwner().apply { create(); resume() }
        owner = o
        // Compose looks for the owners from the window's root, the player's own (plain Activity) one.
        activity.window.decorView.let {
            it.setViewTreeLifecycleOwner(o)
            it.setViewTreeSavedStateRegistryOwner(o)
            it.setViewTreeViewModelStoreOwner(o)
        }
        val v = ComposeView(activity).apply {
            setViewTreeLifecycleOwner(o)
            setViewTreeSavedStateRegistryOwner(o)
            setViewTreeViewModelStoreOwner(o)
            setContent { Overlay(look) }
        }
        view = v
        // The wings: right above the game's surface (the layout's first view), under the touch buttons.
        val w = ComposeView(activity).apply {
            setViewTreeLifecycleOwner(o)
            setViewTreeSavedStateRegistryOwner(o)
            setViewTreeViewModelStoreOwner(o)
            setContent { Wings(look) }
        }
        wingsView = w
        layout.addView(w, minOf(1, layout.childCount),
            RelativeLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        layout.addView(v, RelativeLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        root = layout
        layout.addOnLayoutChangeListener { _, l, t, r, b, ol, ot, or, ob ->
            if (r - l != or - ol || b - t != ob - ot) main.post { relayout() }
        }
        startReading(File(out), bookPath?.let(::File), gameDir)
        // Attached in the activity's onCreate: its start brings the second screen.
        presentation = FanSecondScreen(activity, prefs, { ctx -> ComposeView(ctx).apply { setContent { SecondScreen() } } }) { on ->
            second.value = on
            steered.value = false
            if (on) { open.value = false; opened() }
            relayout()
        }
        return true
    }

    // ---- the second screen ----

    /** The panel on a screen of its own: no close button, no VIEW row (the game has its screen whole). */
    @androidx.compose.runtime.Composable
    private fun SecondScreen() {
        FanGamePanel(
            look, DarkMode.on, state.value, book.value, tab.value,
            onTab = { tab.value = it }, onClose = null, modifier = Modifier.fillMaxSize(),
            icons = icons, lists = lists, steered = steered.value,
        )
    }

    override fun setGameArea(area: GameCompanion.GameArea) {
        this.area = area
        relayout()
    }

    /** The game's place for the view and what the game shows now (FanLayout.place), given to the player when it
     *  changed. */
    private fun relayout() {
        val layout = root ?: return
        val ow = layout.width
        val oh = layout.height
        if (ow <= 0 || oh <= 0) return
        val s = state.value
        // The view that follows AUTO is worked out for the screen as it is now (a turn, a size change).
        fanView.value = FanLayout.inUse(fanPick.value, autoFan(ow, oh))
        val onMap = s == null || FanLayout.mapShown(s.battle, s.scene, s.wideShown)
        val p = if (second.value) FanLayout.full(ow, oh)
        else if (open.value && opens.value.side && !glass.value) {
            FanLayout.beside(ow, oh, CompanionViewLayout.panelWidth(ow, oh), opens.value == OpensAs.SIDE_LEFT)
        } else FanLayout.place(fanView.value, ow, oh, onMap, s?.screenW ?: 0, s?.screenH ?: 0)
        place.value = p
        if (p.game != placed) {
            placed = p.game
            area?.place(p.game.x, p.game.y, p.game.w, p.game.h)
        }
    }

    /** The next view (the chip, DISPLAY LAYOUT), kept for next time. */
    private fun nextView() = setView(fanView.value.next())

    /** Picks [v] by hand (null: FOLLOW AUTO AGAIN), kept for every fan game. */
    private fun setView(v: FanView?) {
        fanPick.value = v
        if (v != null) fanView.value = v
        filesDir?.let { FanLayout.savePick(it, v) }
        relayout()
    }

    /** The AUTO layout's view for a fan game with a companion on a [w] x [h] screen (wings sideways, full screen
     * upright). */
    private fun autoFan(w: Int, h: Int) =
        AutoLayout.resolve(AutoGame.FAN, AutoDevices.detect(AutoDeviceSignals(w, h))).fan

    private fun viewName(v: FanView): String = when (v) {
        FanView.WINGS -> tr("WINGS")
        FanView.FULL_SCREEN -> tr("FULL SCREEN")
        FanView.PANEL -> tr("PANEL ONLY")
    }

    /** The two wings in the room beside the game (none when FanLayout gives the game the whole screen). */
    @androidx.compose.runtime.Composable
    private fun Wings(look: RopeLook) {
        val p = place.value ?: return
        if (!p.wings) return
        val dark = DarkMode.on
        BoxWithConstraints(Modifier.fillMaxSize()) {
            val px = with(LocalDensity.current) { 1f / density }
            val right = (constraints.maxWidth - p.game.right).coerceAtLeast(0)
            Row(Modifier.fillMaxSize()) {
                FanWing(
                    look, dark, state.value, FanWingSide.LEFT,
                    Modifier.width((p.game.x * px).dp), icons = icons, list = wingLists[FanWingSide.LEFT],
                )
                Box(Modifier.width((p.game.w * px).dp))
                FanWing(
                    look, dark, state.value, FanWingSide.RIGHT,
                    Modifier.width((right * px).dp), icons = icons, list = wingLists[FanWingSide.RIGHT],
                )
            }
        }
    }

    @androidx.compose.runtime.Composable
    private fun Overlay(look: RopeLook) {
        val dark = DarkMode.on
        BoxWithConstraints(Modifier.fillMaxSize()) {
            if (!open.value && !hidden.value && !second.value) {
                // Beside the player's menu button (40 dp at 6 dp from the top, centred): the same kind of button. Over
                // the game's picture it's faded as that one is; in a letterbox above the picture, at full strength.
                val p = place.value
                val s = state.value
                val bottom = with(LocalDensity.current) { 46.dp.toPx() }
                val dim = p == null || FanLayout.pictureTop(p.game, s?.screenW ?: 0, s?.screenH ?: 0) < bottom
                Box(Modifier.offset(x = maxWidth / 2 + 26.dp, y = 6.dp)) {
                    FanCompanionButton(look, dark, dot.value, dim) { openPanel() }
                }
            }
            // COMPANION OPENS AS: the side panel's width (the desktop's), the window's 4:3 at 84% of the height, or all.
            val px = with(LocalDensity.current) { 1f / density }
            val ow = constraints.maxWidth
            val oh = constraints.maxHeight
            val o = opens.value
            val left = o == OpensAs.SIDE_LEFT
            val window = o == OpensAs.OVERLAY
            if (window) {
                AnimatedVisibility(open.value, Modifier.fillMaxSize(), enter = fadeIn(), exit = fadeOut()) {
                    val dimTap = remember { MutableInteractionSource() }
                    Box(Modifier.fillMaxSize().background(DIM).clickable(dimTap, null) { closePanel() })
                }
            }
            val (pw, ph) = when {
                o.side -> CompanionViewLayout.panelWidth(ow, oh) to oh
                window -> windowSize(ow, oh)
                else -> ow to oh
            }
            AnimatedVisibility(
                open.value,
                Modifier.align(if (left) Alignment.CenterStart else if (o.side) Alignment.CenterEnd else Alignment.Center),
                enter = if (o.side) slideInHorizontally { if (left) -it else it } else fadeIn(),
                exit = if (o.side) slideOutHorizontally { if (left) -it else it } else fadeOut(),
            ) {
                val tap = remember { MutableInteractionSource() }
                FanGamePanel(
                    look, dark, state.value, book.value, tab.value,
                    onTab = { tab.value = it },
                    onClose = { closePanel() },
                    // Taps on the panel stay on it (the game's touch buttons are under it).
                    modifier = Modifier.size((pw * px).dp, (ph * px).dp)
                        .then(if (o.side && glass.value) Modifier.alpha(GLASS_ALPHA) else Modifier).clickable(tap, null) {},
                    icons = icons,
                    lists = lists,
                    // AUTO first ("AUTO: WINGS"), then the views to pick by hand.
                    views = listOf(tr("AUTO") + ": " + viewName(fanView.value)) + FanView.entries.map(::viewName),
                    view = fanPick.value?.let { it.ordinal + 1 } ?: 0,
                    onView = { setView(if (it == 0) null else FanView.entries[it - 1]) },
                )
            }
        }
    }

    override fun onKey(event: KeyEvent): Boolean {
        val pad = event.isFromSource(InputDevice.SOURCE_GAMEPAD) || event.isFromSource(InputDevice.SOURCE_JOYSTICK) ||
            event.isFromSource(InputDevice.SOURCE_DPAD) || KeyEvent.isGamepadButton(event.keyCode)
        if (!pad || view == null) return false
        val down = event.action == KeyEvent.ACTION_DOWN
        val first = down && event.repeatCount == 0
        // DISPLAY LAYOUT (R3 by default, the player's HOTKEYS): the next view. Its key never reaches the game.
        hotkeys?.let { h ->
            if (down && event.repeatCount > 0) return@let
            var fired = false
            for (e in h.onKey(event.keyCode, down)) if (e.action == Hotkeys.Action.DISPLAY_LAYOUT) {
                fired = true
                if (e.pressed && !second.value) nextView()
            }
            if (fired || event.keyCode in layoutKeys) return true
        }
        when (event.keyCode) {
            KeyEvent.KEYCODE_BUTTON_SELECT -> {
                if (first) {
                    if (second.value) steered.value = !steered.value
                    else if (open.value) closePanel() else openPanel()
                }
                return true
            }
        }
        if (!isOpen()) return false
        when (event.keyCode) {
            KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_L2 -> if (first) step(-1)
            KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_R2 -> if (first) step(1)
            KeyEvent.KEYCODE_DPAD_UP -> if (down) lists[tab.value]?.dispatchRawDelta(-scrollPx)
            KeyEvent.KEYCODE_DPAD_DOWN -> if (down) lists[tab.value]?.dispatchRawDelta(scrollPx)
            KeyEvent.KEYCODE_DPAD_LEFT -> if (first) step(-1)
            KeyEvent.KEYCODE_DPAD_RIGHT -> if (first) step(1)
            KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_START -> if (first) onBack()
        }
        // While it's open the controller is the panel's: the game gets none of its buttons.
        return true
    }

    override fun setControlsHidden(hidden: Boolean) {
        this.hidden.value = hidden
        if (hidden) closePanel()
    }

    /** Opens the panel where COMPANION OPENS AS says; the first time, the button's dot goes for good. */
    private fun openPanel() {
        opensNow().let { (o, g) -> opens.value = o; glass.value = g }
        open.value = true
        relayout()
        opened()
    }

    /** The companion has been seen: its button's dot goes for good. */
    private fun opened() {
        if (dot.value) {
            dot.value = false
            filesDir?.let { try { File(it, FanLayout.OPENED).writeText("1") } catch (_: Exception) {} }
        }
    }

    private fun step(by: Int) {
        val all = FanTab.entries
        tab.value = all[(all.indexOf(tab.value) + by + all.size) % all.size]
    }

    override fun isOpen(): Boolean = view != null && (open.value || steered.value)

    /** The player's own features' NEW tags (its menu's Zoom in: "fangame_zoom", Wide view: "fangame_wide"). */
    override fun isNew(id: String): Boolean =
        (id == NewFeatures.FANGAME_ZOOM || id == NewFeatures.FANGAME_WIDE) && NewFeatures.isNew(id)

    override fun onBack(): Boolean {
        if (steered.value) { steered.value = false; return true }
        if (!open.value) return false
        closePanel()
        return true
    }

    /** Closes the panel; the game gets its place back. */
    private fun closePanel() {
        if (!open.value) return
        open.value = false
        relayout()
    }

    /**
     * COMPANION OPENS AS for a fan game: Global's (LAYOUT FOR has no FAN RPG level here yet), else the AUTO layout's pick for
     * this screen (a side panel held sideways). SECOND SCREEN with no second screen now is a side panel. And PANEL LOOK.
     */
    private fun opensNow(): Pair<OpensAs, Boolean> {
        val p = prefs ?: return OpensAs.SIDE_RIGHT to false
        val r = root
        val auto = {
            val device = AutoDevices.detect(AutoDeviceSignals(r?.width ?: 0, r?.height ?: 0))
            OpensAs.fromAuto(AutoLayout.resolve(AutoGame.FAN, device).opensAs)
        }
        val o = OpensAs.of(p.opensAt(LayoutScopes.Level.GLOBAL, LayoutScopes.Where(LayoutScopes.Profile.FAN, null)).first) ?: auto()
        return (if (o == OpensAs.SECOND_SCREEN) OpensAs.SIDE_RIGHT else o) to p.panelGlass
    }

    override fun detach() {
        presentation?.release()
        presentation = null
        thread?.quitSafely()
        thread = null
        owner?.destroy()
        owner = null
        view = null
        wingsView = null
        root = null
        area = null
    }

    // ---- the companion's files ----

    private fun startReading(out: File, bookFile: File?, gameDir: File) {
        val t = HandlerThread("fangame-companion").apply { start() }
        thread = t
        val h = Handler(t.looper)
        var stateSeen = -1L
        var bookSeen = -1L
        var ticks = 0
        val loaded = HashMap<String, ImageBitmap?>()
        val tick = object : Runnable {
            override fun run() {
                val stamp = out.lastModified() xor out.length()
                if (stamp != stateSeen && out.isFile) {
                    stateSeen = stamp
                    FanGameJson.state(read(out))?.let { s ->
                        val wanted = (s.party + s.foes).map { it.icon }.filter { it.isNotBlank() && it !in loaded }
                        val fresh = wanted.distinct().associateWith { icon(gameDir, it) }
                        loaded.putAll(fresh)
                        if (loaded.size > 120) loaded.clear()
                        main.post {
                            fresh.forEach { (k, b) -> if (b != null) icons[k] = b }
                            state.value = s
                            relayout()
                        }
                    }
                }
                // The book: every 15 seconds (it's written that often), and as soon as it's first there.
                if (bookFile != null && (ticks % BOOK_TICKS == 0 || bookSeen == -1L)) {
                    val b = bookFile.lastModified() xor bookFile.length()
                    if (b != bookSeen && bookFile.isFile) {
                        bookSeen = b
                        FanGameJson.book(read(bookFile))?.let { main.post { book.value = it } }
                    }
                }
                ticks++
                h.postDelayed(this, STATE_MS)
            }
        }
        h.post(tick)
    }

    private fun read(f: File): String? = try { f.readText() } catch (_: Exception) { null }

    companion object {
        /** OVERLAY's dim over the game. */
        private val DIM = Color(0x73000000)
        /** PANEL LOOK > GLASS: the side panel see-through. */
        private const val GLASS_ALPHA = 0.88f

        /** OVERLAY's window on an [ow] x [oh] screen: 4:3 at about 84% of the height, no wider than 90% of it (the
         * desktop's companion window). */
        fun windowSize(ow: Int, oh: Int): Pair<Int, Int> {
            var h = oh * 84 / 100 / 3 * 3
            var w = h * 4 / 3
            if (w > ow * 90 / 100) {
                w = ow * 90 / 100 / 4 * 4
                h = w * 3 / 4
            }
            return w to h
        }

        /** A hotkey file's key name ("BUTTON_THUMBR") as its key code, as Hotkeys reads it. */
        private fun keyCode(name: String): Int? = runCatching {
            KeyEvent::class.java.getField("KEYCODE_" + name.trim().uppercase()).getInt(null)
        }.getOrNull()

        private const val STATE_MS = 500L
        private const val BOOK_TICKS = 30 // 15 s

        /** The game's party icon: its first frame (Essentials' icons are two square frames side by side). */
        fun icon(gameDir: File, rel: String): ImageBitmap? {
            val base = if (File(rel).isAbsolute) File(rel) else File(gameDir, rel)
            val f = listOf(base, File(base.path + ".png"), File(base.path + ".PNG")).firstOrNull { it.isFile } ?: return null
            val bmp = try { BitmapFactory.decodeFile(f.path) } catch (_: Throwable) { null } ?: return null
            var side = minOf(bmp.width, bmp.height)
            if (side > 64 && side % 64 == 0 && bmp.width % 64 == 0 && bmp.height % 64 == 0) side = 64
            val frame = if (side == bmp.width && side == bmp.height) bmp else Bitmap.createBitmap(bmp, 0, 0, side, side)
            return frame.asImageBitmap()
        }
    }
}

package com.pokedaisy.app.n3ds

import android.content.res.Configuration
import android.os.Bundle
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.ComposeView
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import com.pokedaisy.app.Controllers
import com.pokedaisy.app.DualScreenPresentation
import com.pokedaisy.app.FeatureFlags
import com.pokedaisy.app.GameVolume
import com.pokedaisy.app.GbaControls
import com.pokedaisy.app.GbaInput
import com.pokedaisy.app.Prefs
import com.pokedaisy.app.SavesLocation
import com.pokedaisy.app.Screens
import com.pokedaisy.app.TouchControlsView
import com.pokedaisy.app.companion.DsLayout
import com.pokedaisy.app.companion.TouchButton
import com.pokedaisy.app.companion.TouchShow
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionConfirm
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.ui.rememberGbaTextMetrics
import com.pokedaisy.app.companion.ui.theme.AppTheme
import java.io.File

/**
 * A 3DS game on Azahar ([N3dsSession]), started from the library. On a device with a second screen (the Thor, the
 * Retroid Pocket Duo) the top screen fills this one and the touch screen the other; on one screen both are drawn on it,
 * the way DS LAYOUT says (held upright, one over the other). The player's GAME BUTTONS (their DS map: X and Y), the left
 * stick as the circle pad, and the touch controls when no controller is there. BACK (or the touch controls' MENU) opens
 * the game's menu: RESUME, SAVE STATE, LOAD STATE, EXIT GAME.
 *
 * The save is beside the game ([N3dsSaves]): handed to Azahar before the boot, taken back when the app goes to the
 * background and when the game ends.
 */
class N3dsActivity : ComponentActivity() {
    private lateinit var prefs: Prefs
    private lateinit var rom: File
    private lateinit var root: File
    private var titleId = 0L
    private var session: N3dsSession? = null
    private var handOff: N3dsSaves.HandOff? = null
    private var presentation: DualScreenPresentation? = null
    private val input = GbaInput().apply { ds = true }
    private var touchControls: TouchControlsView? = null
    private var menu by mutableStateOf(false)
    private var notice by mutableStateOf<String?>(null)
    /** The take-backs, one at a time (one on pause may still be waiting when EXIT GAME's comes). */
    private val saves = java.util.concurrent.Executors.newSingleThreadExecutor { r -> Thread(r, "pokedaisy-n3ds-save") }
    /** EXIT GAME pressed: the game is shutting down and its save going back. */
    private var leaving = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        prefs = Prefs(this)
        com.pokedaisy.app.companion.i18n.L10n.apply(prefs.appLanguage, null)
        GameVolume.load(prefs)
        input.setControls(GbaControls.load(getExternalFilesDir(null) ?: filesDir))
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        goImmersive()
        root = N3dsSaves.root(this)
        rom = File(intent?.getStringExtra(EXTRA_ROM).orEmpty())
        // From here to the game's first frame, a crash in the player marks it on the 3DS card (N3dsHealth).
        N3dsHealth.starting(filesDir, version)
        val why = refusal()
        if (why != null) {
            if (N3dsHealth.problem(filesDir, version) == N3dsHealth.Problem.CRASH) N3dsHealth.clear(filesDir)
            Toast.makeText(this, why, Toast.LENGTH_LONG).show()
            finish()
            return
        }
        val save = SavesLocation.saveFor(this, prefs, rom)
        when (val r = N3dsSaves.handIn(root, titleId, save, rom)) {
            is N3dsSaves.In.Refused -> {
                N3dsHealth.clear(filesDir)
                Toast.makeText(this, refusedText(r.reason), Toast.LENGTH_LONG).show()
                finish()
                return
            }
            is N3dsSaves.In.Ready -> {
                handOff = r.handOff
                if (r.earlier == N3dsSaves.Out.BOTH_CHANGED) notice = bothChanged()
            }
        }
        val s = startSession()
        // Views, not Compose, under the menu: a touch the touch controls let through (passMisses) has to reach the game
        // below, which only the view system's dispatch does. The menu's Compose view is there only while it shows.
        val over = ComposeView(this).apply { setContent { AppTheme { Overlay() } } }
        overlay = over
        setContentView(FrameLayout(this).apply {
            setBackgroundColor(android.graphics.Color.BLACK)
            addView(s.topView, FrameLayout.LayoutParams(-1, -1))
            addView(touchControlsView(this@N3dsActivity), FrameLayout.LayoutParams(-1, -1))
            addView(over, FrameLayout.LayoutParams(-1, -1))
        })
        syncOverlay()
    }

    private var overlay: ComposeView? = null

    /** The menu or a notice over the game; nothing over it otherwise. */
    private fun syncOverlay() {
        overlay?.visibility = if (menu || notice != null) View.VISIBLE else View.GONE
    }

    /** Why this file can't play, or null when it can. */
    private fun refusal(): String? {
        if (!N3dsNative.available) {
            if (!FeatureFlags.n3ds()) return tr("Ropeaway doesn't play this 3DS game yet.")
            // In this APK, yet it didn't load: the player, not the game. The card says so from now on.
            N3dsHealth.failed(filesDir, version, N3dsHealth.Problem.LOAD)
            return playerFailed()
        }
        val header = rom.takeIf { it.isFile }?.let(N3dsCart::header) ?: return tr("Ropeaway doesn't play this 3DS game yet.")
        if (!header.decrypted) return tr("This 3DS game is encrypted. Ropeaway plays decrypted dumps only.")
        if (!N3dsCart.supportedTitle(header.titleId)) return tr("Ropeaway doesn't play this 3DS game yet.")
        titleId = header.titleId
        return null
    }

    private val version get() = com.pokedaisy.app.BuildConfig.VERSION_CODE.toLong()

    private fun playerFailed() = tr("The 3DS player couldn't start on this device. The rest of Ropeaway is unaffected.")

    private fun refusedText(reason: N3dsSaves.Reason) = when (reason) {
        N3dsSaves.Reason.NOT_THIS_GAME -> tr("This save isn't one of this game's, so the game didn't start. Your save is unchanged.")
        N3dsSaves.Reason.NO_FORMAT -> tr("This game's save has no format file, so it didn't start.")
        N3dsSaves.Reason.CANT_WRITE -> tr("Your save couldn't be copied for the game, so it didn't start. It is unchanged.")
    }

    private fun bothChanged() = tr("Your save changed while the game ran, so it was kept. The game's save is in the 3DS backups.")

    private fun startSession(): N3dsSession {
        val second = Screens.second(this)
        val upright = resources.configuration.orientation == Configuration.ORIENTATION_PORTRAIT
        val layout = when {
            upright -> N3dsNative.LAYOUT_STACKED
            else -> when (prefs.dsLayout) {
                DsLayout.SIDE_BY_SIDE -> N3dsNative.LAYOUT_SIDE_BY_SIDE
                DsLayout.STACKED -> N3dsNative.LAYOUT_STACKED
                else -> N3dsNative.LAYOUT_LARGE_SMALL
            }
        }
        val s = N3dsSession(this, rom, input, root, layout, wantsTouchSurface = { presentation != null }, onEnded = ::ended,
            healthDir = filesDir, version = version)
        session = s
        if (second != null) {
            presentation = DualScreenPresentation(this, second) { ctx ->
                FrameLayout(ctx).apply {
                    setBackgroundColor(android.graphics.Color.BLACK)
                    (s.touchView.parent as? ViewGroup)?.removeView(s.touchView)
                    addView(s.touchView, FrameLayout.LayoutParams(-1, -1).apply { gravity = android.view.Gravity.CENTER })
                }
            }.also { p -> runCatching { p.show() }.onFailure { presentation = null } }
        }
        s.start()
        return s
    }

    @Composable
    private fun Overlay() {
        val m = rememberGbaTextMetrics()
        Box(Modifier.fillMaxSize()) {
            if (menu) {
                BackHandler { closeMenu() }
                OptionSelector(
                    N3dsCart.title(titleId) ?: rom.nameWithoutExtension, MenuItem.entries, MenuItem.RESUME, { tr(it.label) }, m,
                    onPick = ::pick, onDismiss = ::closeMenu,
                )
            }
            notice?.let { text ->
                OptionConfirm(
                    N3dsCart.title(titleId) ?: rom.nameWithoutExtension, text, tk("OK"), m,
                    onConfirm = ::closeNotice, onDismiss = ::closeNotice, cancelLabel = null,
                )
            }
        }
    }

    private fun closeNotice() {
        notice = null
        syncOverlay()
    }

    private enum class MenuItem(val label: String) { RESUME(tk("RESUME")), SAVE_STATE(tk("SAVE STATE")), LOAD_STATE(tk("LOAD STATE")), EXIT(tk("EXIT GAME")) }

    private fun touchControlsView(ctx: android.content.Context): View = TouchControlsView(ctx).apply {
        touchControls = this
        dsButtons = true
        // Over both screens on one: a touch on no button goes on to the game's touch screen below.
        passMisses = true
        onMask = { bits, turbo -> input.setTouchBits(bits, turbo) }
        onAction = { button, down ->
            when (button) {
                TouchButton.QUICK_MENU -> if (down) runOnUiThread { openMenu() }
                TouchButton.SAVE_STATE -> if (down) runOnUiThread { saveState() }
                TouchButton.LOAD_STATE -> if (down) runOnUiThread { loadState() }
                // A tap turns fast forward (flat out) on or off; its word lit while it's on.
                TouchButton.FF -> if (down) runOnUiThread { ff = !ff; session?.setSpeed(if (ff) 0 else 100); ffOn = ff }
                else -> Unit
            }
        }
        syncTouchControls()
    }

    private var ff = false

    private fun syncTouchControls() {
        val tc = touchControls ?: return
        val style = prefs.touchControlsStyle
        val show = when (style.show) {
            TouchShow.ALWAYS -> true
            TouchShow.NEVER -> false
            TouchShow.AUTO -> !Controllers.anyConnected()
        }
        tc.style = style
        tc.portrait = resources.configuration.orientation == Configuration.ORIENTATION_PORTRAIT
        tc.gameAspect = 5f / 3f
        tc.unavailable = setOf(TouchButton.ZOOM, TouchButton.REWIND)
        tc.visibility = if (show) View.VISIBLE else View.GONE
        if (!show) input.setTouchBits(0)
    }

    private fun pick(item: MenuItem) {
        menu = false
        syncOverlay()
        when (item) {
            MenuItem.RESUME -> closeMenu()
            MenuItem.SAVE_STATE -> { saveState(); closeMenu() }
            MenuItem.LOAD_STATE -> { loadState(); closeMenu() }
            MenuItem.EXIT -> leave()
        }
    }

    private fun openMenu() {
        if (leaving || menu) return
        menu = true
        syncOverlay()
        input.releaseAll()
        session?.releaseTouch()
        session?.setPaused(true)
    }

    private fun closeMenu() {
        menu = false
        syncOverlay()
        if (!leaving) session?.setPaused(false)
    }

    /** One state per game, kept with Azahar's files (a state holds the running game, never the save). */
    private fun stateFile() = File(root, "states/${rom.nameWithoutExtension}.state")

    private fun saveState() {
        session?.saveState(stateFile()) { ok -> toast(if (ok) tr("Saved slot {0}", 1) else tr("Slot {0}: save failed", 1)) }
    }

    private fun loadState() {
        val f = stateFile()
        if (!f.isFile) return toast(tr("Slot {0}: nothing to load", 1))
        session?.loadState(f) { ok -> toast(if (ok) tr("Loaded slot {0}", 1) else tr("Slot {0}: nothing to load", 1)) }
    }

    private fun toast(text: String) = Toast.makeText(this, text, Toast.LENGTH_SHORT).show()

    /** EXIT GAME: the game stops, its save goes back beside it, then back to the library. */
    private fun leave() {
        if (leaving) return
        leaving = true
        val s = session ?: return finish()
        s.stop { finishGame() }
    }

    /** The game stopped by itself ([status] Azahar's: 0 = after [leave]). */
    private fun ended(status: Int) {
        if (leaving) return
        leaving = true
        val text = when (status) {
            0 -> null
            N3dsNative.STATUS_DEVICE_LOST -> tr("The graphics driver stopped the 3DS game. Open it again to go on.")
            N3dsNative.STATUS_PLAYER_FAILED -> playerFailed()
            else -> tr("The 3DS game couldn't start (error {0}).", status)
        }
        text?.let { Toast.makeText(this, it, Toast.LENGTH_LONG).show() }
        session?.stop { finishGame() } ?: finishGame()
    }

    private fun finishGame() {
        val h = handOff
        if (h == null) { finish(); return }
        saves.execute {
            val out = N3dsSaves.takeBack(root, N3dsSaves.current(root, titleId) ?: h, final = true)
            runOnUiThread {
                when (out) {
                    N3dsSaves.Out.BOTH_CHANGED -> Toast.makeText(this, bothChanged(), Toast.LENGTH_LONG).show()
                    N3dsSaves.Out.FAILED -> Toast.makeText(this, tr("Your save couldn't be copied back. The game's save is in the 3DS backups."), Toast.LENGTH_LONG).show()
                    else -> Unit
                }
                finish()
            }
        }
    }

    override fun onResume() {
        super.onResume()
        OptionColors.inGame = true
        goImmersive()
        syncTouchControls()
        if (!menu && !leaving) session?.start()
    }

    override fun onPause() {
        super.onPause()
        input.releaseAll()
        session?.releaseTouch()
        if (leaving) return
        session?.setPaused(true)
        // The game's save so far goes back beside it now: the app may not come back (closed from the recents list).
        val h = handOff ?: return
        saves.execute {
            // The game thread takes the pause between two frames; a save the game was writing just now may span a few
            // more, so wait until its file has been still for a moment (the final take-back at EXIT GAME follows anyway).
            Thread.sleep(PAUSE_SETTLE_MS)
            val main = N3dsSaves.mainFile(root, titleId)
            val until = System.currentTimeMillis() + SAVE_STILL_WAIT_MS
            while (System.currentTimeMillis() - main.lastModified() < SAVE_STILL_MS && System.currentTimeMillis() < until) Thread.sleep(200)
            N3dsSaves.takeBack(root, N3dsSaves.current(root, titleId) ?: h, final = false)
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        presentation?.dismiss()
        presentation = null
        // Closed without EXIT GAME (the recents list): stop the game; its save went back on pause, and a hand-off still
        // open is taken back the next time the game starts.
        if (!leaving) session?.stop()
    }

    override fun onConfigurationChanged(newConfig: Configuration) {
        super.onConfigurationChanged(newConfig)
        syncTouchControls()
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        if (event.action != KeyEvent.ACTION_DOWN && event.action != KeyEvent.ACTION_UP) return super.dispatchKeyEvent(event)
        val down = event.action == KeyEvent.ACTION_DOWN
        if (menu || notice != null || leaving) return super.dispatchKeyEvent(event)
        if (event.keyCode == KeyEvent.KEYCODE_BACK || event.keyCode == KeyEvent.KEYCODE_BUTTON_MODE ||
            event.keyCode == KeyEvent.KEYCODE_BUTTON_THUMBL) {
            if (!down) openMenu()
            return true
        }
        if (down && event.repeatCount > 0) return input.buttonFor(event.keyCode) != null || super.dispatchKeyEvent(event)
        if (input.onKey(event.keyCode, down)) {
            if (touchControls?.visibility == View.VISIBLE && prefs.touchControlsStyle.show == TouchShow.AUTO) syncTouchControls()
            return true
        }
        return super.dispatchKeyEvent(event)
    }

    override fun dispatchGenericMotionEvent(event: MotionEvent): Boolean {
        if (menu || notice != null || leaving || !event.isFromSource(InputDevice.SOURCE_JOYSTICK)) return super.dispatchGenericMotionEvent(event)
        session?.onMotion(event)
        return true
    }

    private fun goImmersive() {
        WindowCompat.setDecorFitsSystemWindows(window, false)
        WindowCompat.getInsetsController(window, window.decorView).apply {
            systemBarsBehavior = WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            hide(WindowInsetsCompat.Type.systemBars())
        }
    }

    companion object {
        const val EXTRA_ROM = "rom"
        private const val PAUSE_SETTLE_MS = 300L
        private const val SAVE_STILL_MS = 1500L
        private const val SAVE_STILL_WAIT_MS = 6000L
    }
}

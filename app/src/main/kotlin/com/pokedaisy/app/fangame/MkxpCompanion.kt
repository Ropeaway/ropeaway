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
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyListState
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.ComposeView
import androidx.compose.ui.unit.dp
import androidx.lifecycle.setViewTreeLifecycleOwner
import androidx.lifecycle.setViewTreeViewModelStoreOwner
import androidx.savedstate.setViewTreeSavedStateRegistryOwner
import com.hatkid.mkxpz.GameCompanion
import com.pokedaisy.app.ComposeHostOwner
import com.pokedaisy.app.Prefs
import com.pokedaisy.app.companion.NewFeatures
import com.pokedaisy.app.companion.data.FanBook
import com.pokedaisy.app.companion.data.FanGameJson
import com.pokedaisy.app.companion.data.FanState
import com.pokedaisy.app.companion.i18n.L10n
import com.pokedaisy.app.companion.ui.look.FanGameChip
import com.pokedaisy.app.companion.ui.look.FanGamePanel
import com.pokedaisy.app.companion.ui.look.FanTab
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
 * closes it, and the game gets no buttons. Back closes it before it opens the player's menu.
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
    private var scrollPx = 200f

    override fun attach(activity: Activity, layout: RelativeLayout, gameDir: File): Boolean {
        val out = Os.getenv("POKEDAISY_PC_OUT")?.takeIf { it.isNotBlank() } ?: return false
        val bookPath = Os.getenv("POKEDAISY_PC_BOOK")?.takeIf { it.isNotBlank() }
        val prefs = Prefs(activity)
        L10n.apply(prefs.appLanguage, null)
        DarkMode.load(activity)
        // The older themes keep the app's OPTION look; the panel has only the new looks, so they get STICKER.
        val look = RopeLook.of(prefs.appTheme) ?: RopeLook.STICKER
        val chipNew = NewFeatures.isNew(NewFeatures.FANGAME_COMPANION)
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
            setContent { Overlay(look, chipNew) }
        }
        view = v
        layout.addView(v, RelativeLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        startReading(File(out), bookPath?.let(::File), gameDir)
        return true
    }

    @androidx.compose.runtime.Composable
    private fun Overlay(look: RopeLook, chipNew: Boolean) {
        val dark = DarkMode.on
        BoxWithConstraints(Modifier.fillMaxSize()) {
            if (!open.value) {
                // Beside the player's menu button (40 dp, top centre).
                Box(Modifier.offset(x = maxWidth / 2 + 26.dp, y = 8.dp)) {
                    FanGameChip(look, dark, chipNew) { open.value = true }
                }
            }
            val w = (maxWidth * 0.42f).coerceIn(260.dp, 440.dp).coerceAtMost(maxWidth)
            AnimatedVisibility(
                open.value,
                Modifier.align(Alignment.CenterEnd),
                enter = slideInHorizontally { it },
                exit = slideOutHorizontally { it },
            ) {
                val tap = remember { MutableInteractionSource() }
                FanGamePanel(
                    look, dark, state.value, book.value, tab.value,
                    onTab = { tab.value = it },
                    onClose = { open.value = false },
                    // Taps on the panel stay on it (the game's touch buttons are under it).
                    modifier = Modifier.width(w).fillMaxHeight().clickable(tap, null) {},
                    icons = icons,
                    lists = lists,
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
        when (event.keyCode) {
            KeyEvent.KEYCODE_BUTTON_SELECT -> {
                if (first) open.value = !open.value
                return true
            }
        }
        if (!open.value) return false
        when (event.keyCode) {
            KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_L2 -> if (first) step(-1)
            KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_R2 -> if (first) step(1)
            KeyEvent.KEYCODE_DPAD_UP -> if (down) lists[tab.value]?.dispatchRawDelta(-scrollPx)
            KeyEvent.KEYCODE_DPAD_DOWN -> if (down) lists[tab.value]?.dispatchRawDelta(scrollPx)
            KeyEvent.KEYCODE_DPAD_LEFT -> if (first) step(-1)
            KeyEvent.KEYCODE_DPAD_RIGHT -> if (first) step(1)
            KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_START -> if (first) open.value = false
        }
        // While it's open the controller is the panel's: the game gets none of its buttons.
        return true
    }

    private fun step(by: Int) {
        val all = FanTab.entries
        tab.value = all[(all.indexOf(tab.value) + by + all.size) % all.size]
    }

    override fun onBack(): Boolean {
        if (!open.value) return false
        open.value = false
        return true
    }

    override fun detach() {
        thread?.quitSafely()
        thread = null
        owner?.destroy()
        owner = null
        view = null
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

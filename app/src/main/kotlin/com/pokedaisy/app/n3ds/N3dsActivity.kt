package com.pokedaisy.app.n3ds

import android.content.res.Configuration
import android.os.Bundle
import android.view.Gravity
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
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.requiredSize
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.wrapContentSize
import androidx.compose.runtime.produceState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clipToBounds
import androidx.compose.ui.graphics.TransformOrigin
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.layout.layout
import androidx.compose.ui.platform.ComposeView
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.Constraints
import androidx.compose.ui.unit.IntOffset
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import com.pokedaisy.app.Controllers
import com.pokedaisy.app.DualScreenPresentation
import com.pokedaisy.app.FeatureFlags
import com.pokedaisy.app.GameVolume
import com.pokedaisy.app.GbaControls
import com.pokedaisy.app.GbaInput
import com.pokedaisy.app.Hotkeys
import com.pokedaisy.app.MgbaCore
import com.pokedaisy.app.Prefs
import com.pokedaisy.app.SavesLocation
import com.pokedaisy.app.Screens
import com.pokedaisy.app.SidePanel
import com.pokedaisy.app.TouchControlsView
import com.pokedaisy.app.companion.AutoDeviceSignals
import com.pokedaisy.app.companion.AutoDevices
import com.pokedaisy.app.companion.AutoGame
import com.pokedaisy.app.companion.AutoLayout
import com.pokedaisy.app.companion.AutoSupport
import com.pokedaisy.app.companion.LayoutScopes
import com.pokedaisy.app.companion.N3dsCompanion
import com.pokedaisy.app.BottomFlipTab
import com.pokedaisy.app.companion.BottomSwap
import com.pokedaisy.app.companion.NewFeatures
import com.pokedaisy.app.companion.OpensAs
import com.pokedaisy.app.companion.TouchButton
import com.pokedaisy.app.companion.hasGrid
import com.pokedaisy.app.companion.next
import com.pokedaisy.app.companion.TouchShow
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.CompanionBack
import com.pokedaisy.app.companion.ui.CompanionKeys
import com.pokedaisy.app.companion.ui.GameStatusBar
import com.pokedaisy.app.companion.ui.MenuKey
import com.pokedaisy.app.companion.ui.N3dsCompanionScreen
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.N3dsFactsWing
import com.pokedaisy.app.companion.ui.N3dsLayoutPicker
import com.pokedaisy.app.companion.ui.N3dsPartyWing
import com.pokedaisy.app.companion.ui.N3dsWingMon
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionConfirm
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.ui.rememberGbaTextMetrics
import com.pokedaisy.app.companion.ui.statusBarLabel
import com.pokedaisy.app.companion.ui.theme.AppTheme
import java.io.File
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

/**
 * A 3DS game on Azahar ([N3dsSession]), started from the library. On a device with a second screen (the Thor, the
 * Retroid Pocket Duo) the top screen fills this one and the touch screen the other; on one screen each is on a surface
 * of its own, placed where 3DS LAYOUT says ([N3dsPlacer], the desktop's layouts), with the party and the trainer's facts
 * in the wings of WINGS and TOUCH IN WING ([N3dsGen6]). DISPLAY LAYOUT (R3) steps to the next layout, TOUCH SCREEN (L2)
 * brings the touch screen in or out. The player's GAME BUTTONS (their DS map: X and Y), the left stick as the circle pad,
 * and the touch controls when no controller is there. BACK (or the touch controls' MENU) opens the game's menu: RESUME,
 * COMPANION, 3DS LAYOUT, SHADERS (FILTER, GRID, SMOOTHING, STATUS BAR: [N3dsLook]), SAVE STATE, LOAD STATE, EXIT GAME.
 *
 * COMPANION (the menu's, the COMPANION hotkey, the open tab on the screen's edge) opens the companion panel
 * ([N3dsCompanionScreen], [N3dsCompanion]) where COMPANION OPENS AS says, through the GBA / DS player's [SidePanel]: a
 * solid side panel moves the screens into the room it leaves ([gameArea]). The game runs on under it; the panel has the
 * game's buttons while it's a window (OVERLAY, FULL SCREEN, a side panel not locked open), as in the GBA / DS player.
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
    /** The game menu's 3DS LAYOUT pick-list is open. */
    private var picker by mutableStateOf(false)
    /** The game menu's SHADERS list is open. */
    private var lookList by mutableStateOf(false)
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
        // DOCKED (companion.Docked): 3DS LAYOUT ON TV while on a TV with a controller.
        readDocked()
        layout = layoutNow()
        hotkeys = Hotkeys.load(getExternalFilesDir(null) ?: filesDir)
        val s = startSession()
        // Views, not Compose, under the menu: a touch the touch controls let through (passMisses) has to reach the game
        // below, which only the view system's dispatch does. The menu's Compose view is there only while it shows; the
        // wings' is under the screens (it takes no touches, and none of the screens' room).
        val over = ComposeView(this).apply { setContent { AppTheme { Overlay() } } }
        overlay = over
        val view = FrameLayout(this).apply {
            setBackgroundColor(android.graphics.Color.BLACK)
            // The room the screens have: the companion's side panel sets its margins ([SidePanel]'s game view).
            addView(View(this@N3dsActivity).also { area ->
                gameArea = area
                area.addOnLayoutChangeListener { _, l, t, r, b, oldL, oldT, oldR, oldB ->
                    if (l != oldL || r != oldR || t != oldT || b != oldB) post { applyLayout(); syncLook() }
                }
            }, FrameLayout.LayoutParams(-1, -1))
            if (presentation == null) {
                addView(ComposeView(this@N3dsActivity).apply { setContent { AppTheme { Wings() } } }.also { wingsView = it },
                    FrameLayout.LayoutParams(-1, -1))
            }
            addView(s.topView, FrameLayout.LayoutParams(-1, -1))
            if (presentation == null) {
                // Over the top screen's surface where they meet (PICTURE IN PICTURE, the floating touch screen).
                s.touchView.setZOrderMediaOverlay(true)
                (s.touchView.parent as? ViewGroup)?.removeView(s.touchView)
                addView(s.touchView, FrameLayout.LayoutParams(N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H))
            }
            // SHADERS > FILTER over the screens, under the floating touch screen's frame.
            addView(N3dsLookView(this@N3dsActivity).also { lookView = it }, FrameLayout.LayoutParams(-1, -1))
            if (presentation == null) {
                addView(N3dsFrameView(this@N3dsActivity).also { frame = it }, FrameLayout.LayoutParams(-1, -1))
                // ONE SCREEN's battle strip and X / Y's X menu column, over the top screen.
                addView(N3dsStripView(this@N3dsActivity).also { v -> stripView = v; v.onTap = this@N3dsActivity::stripTap }, FrameLayout.LayoutParams(-1, -1))
                // Ultra Sun / Ultra Moon's battle buttons and X menu (FullDex's), over the top screen.
                addView(N3dsUsumView(this@N3dsActivity).also { v -> usumView = v; v.onTap = { t -> usumFromMenu = xmenu.up; stripTap(t) } }, FrameLayout.LayoutParams(-1, -1))
                // DOCKED's stylus pointer, over the touch screen wherever it's placed.
                addView(N3dsStylusView(this@N3dsActivity).also { stylusView = it }, FrameLayout.LayoutParams(-1, -1))
            }
            addView(ComposeView(this@N3dsActivity).apply { setContent { AppTheme { StatusBar() } } }.also { statusView = it },
                FrameLayout.LayoutParams(-1, -1))
            addView(touchControlsView(this@N3dsActivity), FrameLayout.LayoutParams(-1, -1))
            addView(over, FrameLayout.LayoutParams(-1, -1))
            // A tap outside a floating touch screen puts it away.
            setOnTouchListener { _, e -> outsideTouch(e) }
            addOnLayoutChangeListener { _, l, t, r, b, oldL, oldT, oldR, oldB ->
                if (r - l != oldR - oldL || b - t != oldB - oldT) post { applyLayout(); syncLook() }
            }
        }
        stage = view
        s.touchFilter = ::touchScreenTouch
        s.topTouch = ::outsideTouch
        setContentView(view)
        stripGame = if (presentation == null) N3dsStrip.gameFor(titleId) else null
        smGame = N3dsUsum.isSm(titleId)
        usumGame = presentation == null && (smGame || N3dsUsum.isUsum(titleId))
        if (stripGame != null || usumGame) startStripReader()
        makeSidePanel(view)
        syncOverlay()
        syncLook()
    }

    // ---- 3DS LAYOUT ------------------------------------------------------------------------------------------------

    private var stage: FrameLayout? = null
    private var frame: N3dsFrameView? = null
    private var wingsView: ComposeView? = null
    private lateinit var hotkeys: Hotkeys
    private var layout = N3dsScreenLayout.DEFAULT
    /** The touch screen asked for by hand (TOUCH SCREEN, a tap on ONE SCREEN's side panel). */
    private var touchByHand = false
    /** TOUCH IN WING's touch screen grown by a tap on it. */
    private var wingGrown = false
    private val peek = N3dsTouchPeek()
    /** Where everything is now (the wings' panels read it). */
    private var placement by mutableStateOf(N3dsPlacement())
    /** A gesture on the touch screen's surface the activity took (its press grew the touch screen): its moves and its
     * let-go are the activity's too. */
    private var swallowing = false

    /** The screens placed for [layout] on this screen, each surface moved there (one with no room is moved off the
     * screen, never dropped: Azahar keeps drawing to it). */
    private fun applyLayout() {
        val view = stage ?: return
        val s = session ?: return
        if (view.width <= 0 || view.height <= 0) return
        // 3DS LAYOUT that follows AUTO: its pick for the screen as it is now (a turn, a display or a controller).
        layoutNow().let { now ->
            if (now != layout) {
                layout = now
                touchByHand = false
                wingGrown = false
            }
        }
        // Azahar holds its surfaces through the boot: a move now would hold the UI thread until it's done, so it waits.
        if ((placedOnce || presentation != null) && s.started && !s.showing) {
            if (!movePending) { movePending = true; view.postDelayed({ movePending = false; applyLayout() }, BOOT_WAIT_MS) }
            return
        }
        // The room a solid companion side panel leaves ([gameArea]'s margins), the rest of the screen otherwise.
        val (ml, mr) = room()
        val roomW = (view.width - ml - mr).coerceAtLeast(1)
        if (presentation != null) {
            // The top screen fills this one (the touch screen is on the second): beside a solid panel, in what it leaves.
            fitTop(s.topView, ml, mr)
            return
        }
        // X / Y and ORAS's touch-screen pages (the party, the bag...) show beside the game on ONE SCREEN and WINGS while
        // they're up; Ultra Sun / Ultra Moon's alone (their top screen shows a backdrop).
        val oneUp = layout == N3dsScreenLayout.ONE_SCREEN || layout == N3dsScreenLayout.WINGS
        val p = N3dsCompanion.shifted(N3dsPlacer.place(
            if (pageUp && oneUp && !usumGame) N3dsScreenLayout.SIDE_BY_SIDE else layout, roomW, view.height,
            swapped = pageUp && oneUp && usumGame,
            touchWanted = touchByHand || wingGrown, growBeside = prefs.dsTouchGrowsBeside, room = N3dsWingRoom.AUTO,
        ), ml)
        if (!p.used.winged) wingGrown = false
        placement = p
        moveTo(s.topView, p.top, view)
        moveTo(s.touchView, if (p.touch.shown) p.touch else p.side, view)
        frame?.show(p)
        stripWanted = (stripGame != null || usumGame) && oneUp
        if (!stripWanted || (p.touch.shown && !pageUp)) stripView?.hide()
        if (!stripWanted || p.touch.shown) usumView?.hide()
        wingsView?.visibility = if (p.used.winged) View.VISIBLE else View.GONE
        syncLook()
        // The game boots once its surfaces are where the layout puts them (moved later, they'd wait on the boot).
        if (!placedOnce) {
            placedOnce = true
            // A moment for the surfaces to take their new sizes first.
            if (!menu && !leaving) view.postDelayed({ if (!menu && !leaving) s.start() }, FIRST_PLACE_MS)
        }
    }

    /** The top screen on a device with a second screen: the whole of this one, or beside a solid companion panel. */
    private fun fitTop(v: View, ml: Int, mr: Int) {
        val lp = v.layoutParams as? FrameLayout.LayoutParams ?: return
        if (lp.width == -1 && lp.height == -1 && lp.leftMargin == ml && lp.rightMargin == mr) return
        lp.width = -1
        lp.height = -1
        lp.gravity = Gravity.TOP or Gravity.START
        lp.leftMargin = ml
        lp.rightMargin = mr
        lp.topMargin = 0
        v.layoutParams = lp
        syncLook()
    }

    /** The first [applyLayout] is done (the game may start); a move waits for the boot to end ([movePending]). */
    private var placedOnce = false
    private var movePending = false

    private fun moveTo(v: View, b: N3dsBox, parent: View) {
        val lp = v.layoutParams as? FrameLayout.LayoutParams ?: return
        val box = if (b.shown) b else N3dsBox(parent.width + 16, 0, lp.width.takeIf { it > 0 } ?: N3dsPlacer.TOUCH_W,
            lp.height.takeIf { it > 0 } ?: N3dsPlacer.TOUCH_H)
        if (lp.gravity == Gravity.TOP or Gravity.START && lp.leftMargin == box.x && lp.topMargin == box.y &&
            lp.width == box.w && lp.height == box.h) return
        lp.gravity = Gravity.TOP or Gravity.START
        lp.leftMargin = box.x
        lp.topMargin = box.y
        lp.width = box.w
        lp.height = box.h
        v.layoutParams = lp
    }

    /** DISPLAY LAYOUT (R3) or the pick-list: [next] from now on, kept for the next 3DS game too (3DS LAYOUT ON TV's while
     * docked, so the TV and the handheld each keep their pick). */
    private fun setLayout(next: N3dsScreenLayout, say: Boolean) {
        if (next == layout && prefs.n3dsLayoutIdFor(docked) != LayoutScopes.AUTO) return
        layout = next
        prefs.setN3dsLayoutFor(docked, next)
        touchByHand = false
        wingGrown = false
        stylusTouchIn = false
        session?.releaseTouch()
        applyLayout()
        if (say) toast(tr(if (docked) "3DS LAYOUT ON TV" else "3DS LAYOUT") + ": " + tr(next.label))
    }

    // ---- ONE SCREEN's battle strip, X menu and pages (N3dsStrip, the desktop's n3ds_strip.h) ----------------------

    /** X / Y or Omega Ruby / Alpha Sapphire on this screen alone (not a second display): their strip's tables. */
    private var stripGame: N3dsStrip.Game? = null
    private var stripView: N3dsStripView? = null
    /** ONE SCREEN or WINGS: the touch screen is read about twelve times a second ([startStripReader]). */
    @Volatile private var stripWanted = false
    /** The screen shown (after two reads that match; gone after three that don't), and the reads since. */
    private var stripScreen = -1
    private var stripHits = 0
    private var stripMisses = 0
    /** A strip button opened a touch-screen page (BAG, POKEMON): the touch screen floats in until the battle menu is back;
     * [stripLeft]: the menu went away since the press. */
    private var stripOpened = false
    private var stripLeft = false
    /** The colours came back red for blue (a renderer's own byte order): learned from the first screen found that way. */
    private var stripSwapRB = false
    /** A touch-screen page is up (two reads with its bar; gone 400 ms after the last), shown beside the game. */
    private var pageUp = false
    private var pageHits = 0
    private var pageSeenAt = 0L

    /** The touch screen read off the game thread while [stripWanted]: Azahar's screenshot of it at its own 320 x 240
     * (it blocks for a frame), then handed to [stripRead] on the UI thread. Ends with the activity. */
    private fun startStripReader() {
        Thread({
            while (!leaving && !isDestroyed) {
                try { Thread.sleep(STRIP_READ_MS) } catch (_: InterruptedException) { break }
                val s = session ?: continue
                if (!stripWanted || menu || !s.showing) continue
                val px = runCatching { N3dsNative.screenshot(N3dsPlacer.TOUCH_W, N3dsPlacer.TOUCH_H, true) }.getOrNull() ?: continue
                runOnUiThread { stripRead(px) }
            }
        }, "pokedaisy-n3ds-strip").apply { isDaemon = true }.start()
    }

    private fun swapRB(px: IntArray) = IntArray(px.size) { i ->
        val p = px[i]
        (p and 0xFF00FF00.toInt()) or (p shr 16 and 0xFF) or (p and 0xFF shl 16)
    }

    private fun stripRead(raw: IntArray) {
        if (usumGame) { usumRead(raw); return }
        val g = stripGame ?: return
        if (!stripWanted || leaving) return
        val w = N3dsPlacer.TOUCH_W
        val h = N3dsPlacer.TOUCH_H
        var px = if (stripSwapRB) swapRB(raw) else raw
        var s = N3dsStrip.detect(g, px, w, h)
        if (s < 0 && !stripSwapRB) {
            val other = swapRB(raw)
            val t = N3dsStrip.detect(g, other, w, h)
            if (t >= 0) { stripSwapRB = true; px = other; s = t }
        }
        val battle = N3dsStrip.battle(g, s)
        // The pages: beside the game while one is up.
        val now = android.os.SystemClock.uptimeMillis()
        if (!battle && N3dsStrip.page(g, px, w, h)) {
            pageSeenAt = now
            if (!pageUp && ++pageHits >= 2) {
                pageUp = true
                // The page a strip button or an X menu option opened: its float isn't wanted under it.
                stripOpened = false
                touchByHand = false
                stripView?.hide()
                applyLayout()
            }
        } else if (pageUp && (battle || now - pageSeenAt >= PAGE_GONE_MS)) {
            pageUp = false
            pageHits = 0
            applyLayout()
        } else if (!pageUp) {
            pageHits = 0
        }
        // The strip: shown after two reads that match, gone after three that don't (a message plays).
        if (s >= 0) {
            stripMisses = 0
            if (++stripHits >= 2) stripScreen = s
            if (stripOpened && stripLeft && stripScreen == s) {
                stripOpened = false
                touchByHand = false
                applyLayout()
            }
        } else {
            // The page is up once the menu has been gone a moment: the next battle menu puts the touch screen away.
            if (++stripMisses >= 6 && stripOpened) stripLeft = true
            if (stripMisses >= 3) { stripScreen = -1; stripHits = 0 }
        }
        val p = placement
        if (stripScreen < 0 || pageUp || p.touch.shown || !p.top.shown) { stripView?.hide(); return }
        val v = stripView ?: return
        val lay = N3dsStrip.place(g, stripScreen, p.top, v.width)
        if (!lay.shown) { v.hide(); return }
        // A cut-to-shape screen (the command menu): its buttons along their own edges, nothing else.
        val cut = N3dsStrip.mask(g.screens[stripScreen], px, w, h)?.let { m ->
            android.graphics.Bitmap.createBitmap(IntArray(w * h) { i -> if (m[i]) px[i] or 0xFF000000.toInt() else 0 }, w, h,
                android.graphics.Bitmap.Config.ARGB_8888)
        }
        v.show(g, lay, android.graphics.Bitmap.createBitmap(px, w, h, android.graphics.Bitmap.Config.ARGB_8888), cut)
    }

    // ---- Ultra Sun / Ultra Moon (N3dsUsum, the desktop's n3ds_usum*.h) -------------------------------------------

    private var usumGame = false
    /** Sun / Moon: the same screens with other art. */
    private var smGame = false
    private var usumView: N3dsUsumView? = null
    /** The battle screen shown (kept a moment while a message plays), and the touch screen it was cut from. */
    private var usumScene = N3dsUsum.Scene()
    private var usumKnownAt = 0L
    private var usumPic: android.graphics.Bitmap? = null
    /** The X menu shown, and its art from the last read where all six options came out clean. */
    private var xmenu = N3dsUsum.XMenu()
    private var xmKnownAt = 0L
    private var xmArt: android.graphics.Bitmap? = null
    private var xmMask: android.graphics.Bitmap? = null
    private var xmRaw: android.graphics.Bitmap? = null
    /** The float a press opened came from the X menu (it ends when the menu is back), not a battle button. */
    private var usumFromMenu = false

    private fun usumRead(raw: IntArray) {
        if (!stripWanted || leaving) return
        val w = N3dsPlacer.TOUCH_W
        val h = N3dsPlacer.TOUCH_H
        var px = if (stripSwapRB) swapRB(raw) else raw
        var f = N3dsUsum.Frame(px, w, h)
        var s = N3dsUsum.readScene(f, smGame)
        var m = if (s.battle) N3dsUsum.XMenu() else N3dsUsum.readXMenu(f, smGame)
        var page = if (s.battle) N3dsUsum.Page.NONE else N3dsUsum.readPage(f, smGame)
        if (!stripSwapRB && !s.battle && !m.up && page == N3dsUsum.Page.NONE) {
            // the colours may have come back red for blue: learned from the first screen found that way
            val other = swapRB(raw)
            val g = N3dsUsum.Frame(other, w, h)
            val t = N3dsUsum.readScene(g, smGame)
            val tm = if (t.battle) N3dsUsum.XMenu() else N3dsUsum.readXMenu(g, smGame)
            val tp = if (t.battle) N3dsUsum.Page.NONE else N3dsUsum.readPage(g, smGame)
            if (t.battle || tm.up || tp != N3dsUsum.Page.NONE) { stripSwapRB = true; px = other; f = g; s = t; m = tm; page = tp }
        }
        val now = android.os.SystemClock.uptimeMillis()
        // The pages: the touch screen alone while one is up.
        if (page != N3dsUsum.Page.NONE) {
            pageSeenAt = now
            if (!pageUp && ++pageHits >= 2) {
                pageUp = true
                stripOpened = false
                touchByHand = false
                usumView?.hide()
                applyLayout()
            }
        } else if (pageUp && (s.battle || now - pageSeenAt >= PAGE_GONE_MS)) {
            pageUp = false
            pageHits = 0
            applyLayout()
        } else if (!pageUp) {
            pageHits = 0
        }
        // The X menu: its art kept from the last clean read; gone a moment after the last read that saw it.
        if (m.up) {
            val art = N3dsUsum.xmenuArt(px, w, h, m)
            if (m.clean) {
                xmArt = android.graphics.Bitmap.createBitmap(art, w, h, android.graphics.Bitmap.Config.ARGB_8888)
                xmMask = android.graphics.Bitmap.createBitmap(IntArray(art.size) { art[it] or 0xFFFFFF }, w, h, android.graphics.Bitmap.Config.ARGB_8888)
                xmRaw = android.graphics.Bitmap.createBitmap(px, w, h, android.graphics.Bitmap.Config.ARGB_8888)
            }
            if (m.sel < 0 && xmenu.up) m.sel = xmenu.sel  // the cursor sliding: keep its last place
            xmenu = m
            xmKnownAt = now
            if (usumFromMenu && stripOpened && stripLeft) { stripOpened = false; touchByHand = false; applyLayout() }  // back from the page
        } else if (now - xmKnownAt >= STRIP_READ_MS * 8) {
            if (usumFromMenu && stripOpened) stripLeft = true  // the page is up
            xmenu = N3dsUsum.XMenu()
        }
        // The battle: kept while the arrow bobs or a message plays.
        if (s.sel < 0 && s.state == usumScene.state) s.sel = usumScene.sel
        if (s.battle) {
            usumScene = s
            usumKnownAt = now
            usumFrame = f
            usumPic = android.graphics.Bitmap.createBitmap(px, w, h, android.graphics.Bitmap.Config.ARGB_8888)
            stripMisses = 0
            if (!usumFromMenu && stripOpened && stripLeft) { stripOpened = false; touchByHand = false; applyLayout() }
        } else {
            if (!usumFromMenu && stripOpened && ++stripMisses >= 6) stripLeft = true
            if (now - usumKnownAt >= STRIP_READ_MS * 3) usumScene = N3dsUsum.Scene()
        }
        val p = placement
        val v = usumView ?: return
        if (pageUp || p.touch.shown || !p.top.shown) { v.hide(); return }
        showUsumBattle(v, p.top)
        v.showMenu(if (xmenu.up && xmArt != null) N3dsUsum.placeXMenu(xmenu, p.top) else N3dsUsum.XLayout(), xmArt, xmMask, xmRaw,
            p.top.h / 720f)
    }

    /** The touch screen as last read in a battle ([usumPic]'s pixels). */
    private var usumFrame: N3dsUsum.Frame? = null
    /** Reads in a row whose moves couldn't be made out (they slide in and out): the last buttons stay for a moment, then
     * they show as GAME ART. */
    private var lookMisses = 0
    private var lookState = N3dsUsum.State.NONE
    private val lookSettle = N3dsUsumLook.Settle()

    /** Sun .. Ultra Moon's battle buttons in the player's BATTLE BUTTON LOOK. */
    private fun showUsumBattle(v: N3dsUsumView, top: N3dsBox) {
        val f = usumFrame
        val pic = usumPic
        val scene = lookSettle.feed(usumScene, android.os.SystemClock.uptimeMillis())
        if (!scene.battle || f == null || pic == null) {
            lookMisses = 0
            lookState = N3dsUsum.State.NONE
            v.hideBattle()
            return
        }
        lookMisses = if (N3dsUsumLook.readable(f, scene)) 0 else lookMisses + 1
        if (lookMisses in 1..3) {
            if (lookState != scene.state) v.hideBattle()  // sliding in: nothing to show yet
            return
        }
        val look = if (lookMisses > 0) N3dsButtonLook.ART else prefs.n3dsButtonLook
        lookState = scene.state
        v.showBattle(N3dsUsumLook.place(scene, top, look), pic, f, N3dsUsumLook.key(f, scene, top, look))
    }

    /** A press on a strip piece: that point of the touch screen pressed for a few frames. BAG and POKEMON's page brings
     * the touch screen in (a field page shows beside the game instead, once it's read). */
    private fun stripTap(t: N3dsStrip.Tap) {
        val s = session ?: return
        if (!s.stylusTouch(t.x, t.y, N3dsNative.TOUCH_DOWN)) return
        stage?.postDelayed({ session?.stylusTouch(t.x, t.y, N3dsNative.TOUCH_UP) }, STRIP_TAP_MS)
        if (t.opensTouch) {
            stripOpened = true
            stripLeft = false
            stripMisses = 0
            touchByHand = true
            applyLayout()
        }
    }

    // ---- DOCKED (companion.Docked, the desktop's docked.h) ---------------------------------------------------------

    /** DOCKED now: SETTINGS > DOCKED, AUTO deciding from this game's screen (a TV box, a monitor it was moved to) and
     * whether a controller is connected. */
    private var docked = false

    private fun readDocked(): Boolean {
        com.pokedaisy.app.companion.Docked.uiSizeTv = prefs.uiSizeTv
        val now = com.pokedaisy.app.companion.Docked.resolve(
            prefs.docked, com.pokedaisy.app.companion.DockSignals(Screens.gameOnExternal(this, null), Controllers.anyConnected()),
        )
        com.pokedaisy.app.companion.Docked.now = now
        val changed = now != docked
        docked = now
        return changed
    }

    /** A controller or a screen came or went: DOCKED read again; a change brings the TV's (or the handheld's) 3DS
     * LAYOUT and says so, as the desktop's DOCKED: / HANDHELD: notice. */
    private fun recheckDocked() {
        if (!readDocked()) return
        if (!docked) hideStylus()
        val next = layoutNow()
        layout = next
        touchByHand = false
        wingGrown = false
        stylusTouchIn = false
        session?.releaseTouch()
        applyLayout()
        toast(com.pokedaisy.app.companion.Docked.notice(docked, tr(next.label)))
    }

    private val dockWatch = object : android.hardware.input.InputManager.InputDeviceListener,
        android.hardware.display.DisplayManager.DisplayListener {
        override fun onInputDeviceAdded(deviceId: Int) = recheckDocked()
        override fun onInputDeviceRemoved(deviceId: Int) = recheckDocked()
        override fun onInputDeviceChanged(deviceId: Int) {}
        override fun onDisplayAdded(displayId: Int) = recheckDocked()
        override fun onDisplayRemoved(displayId: Int) = recheckDocked()
        override fun onDisplayChanged(displayId: Int) = recheckDocked()
    }

    /** DOCKED's controller stylus (companion.Stylus) on the touch screen's 320 x 240 pixels. */
    private val stylus = com.pokedaisy.app.companion.Stylus(320, 240)
    private var stylusView: N3dsStylusView? = null
    private var stylusX = 0f
    private var stylusY = 0f
    private var stylusAt = 0L
    private var stylusTicking = false
    /** The touch screen brought in for the pointer (ONE SCREEN's floats in, as TOUCH SCREEN brings it): it goes again as
     * the pointer fades. */
    private var stylusTouchIn = false

    /** The stylus works now: docked, the 3DS LAYOUT on this screen, nothing over the game. */
    private val stylusActive get() = docked && presentation == null && !menu && !picker && !lookList && notice == null && !leaving

    private fun stylusStick(x: Float, y: Float) {
        stylusX = x
        stylusY = y
        val pushed = com.pokedaisy.app.companion.Stylus.curve(x) != 0f || com.pokedaisy.app.companion.Stylus.curve(y) != 0f
        if (stylusActive && pushed && !stylusTicking) {
            stylusTicking = true
            stylusAt = android.os.SystemClock.uptimeMillis()
            window.decorView.post(stylusFrame)
        }
    }

    private val stylusFrame = object : Runnable {
        override fun run() {
            val now = android.os.SystemClock.uptimeMillis()
            if (!stylusActive) { stylusTicking = false; hideStylus(); return }
            val dt = now - stylusAt
            stylusAt = now
            if (stylus.move(stylusX, stylusY, dt, now) && stylus.down) session?.stylusTouch(stylus.px, stylus.py, N3dsNative.TOUCH_MOVE)
            showStylus(now)
            val pushed = com.pokedaisy.app.companion.Stylus.curve(stylusX) != 0f || com.pokedaisy.app.companion.Stylus.curve(stylusY) != 0f
            if (pushed || stylus.shown(now)) window.decorView.postDelayed(this, STYLUS_FRAME_MS) else stylusTicking = false
        }
    }

    /** The pointer drawn over the touch screen (brought in for it when the layout keeps it away), or put away. */
    private fun showStylus(now: Long) {
        val shown = stylus.shown(now)
        if (shown && !placement.touch.shown && !touchIn) { stylusTouchIn = true; setTouchIn(true) }
        if (!shown && stylusTouchIn) { stylusTouchIn = false; if (touchIn) setTouchIn(false) }
        val box = placement.touch.takeIf { it.shown }
        stylusView?.show(if (shown && box != null) box else null, stylus.px, stylus.py, stylus.down)
    }

    private fun hideStylus() {
        if (stylus.down) session?.stylusTouch(stylus.px, stylus.py, N3dsNative.TOUCH_UP)
        stylus.hide()
        if (stylusTouchIn) { stylusTouchIn = false; if (touchIn) setTouchIn(false) }
        stylusView?.show(null, 0, 0, false)
    }

    /** R3 on the stylus's showing pointer: a press on the touch screen there, never DISPLAY LAYOUT's step (as the
     * desktop's: only the press itself decides). True: the stylus took it. */
    private fun stylusR3(down: Boolean, repeat: Boolean): Boolean {
        if (!stylusActive && !stylus.down) return false
        val now = android.os.SystemClock.uptimeMillis()
        if (!stylus.r3(down, repeat, now)) return false
        if (!repeat) {
            session?.stylusTouch(stylus.px, stylus.py, if (down) N3dsNative.TOUCH_DOWN else N3dsNative.TOUCH_UP)
            showStylus(now)
            if (!stylusTicking) { stylusTicking = true; stylusAt = now; window.decorView.post(stylusFrame) }
        }
        return true
    }

    /** The touch screen in or out by hand (TOUCH SCREEN); TOUCH IN WING's grows instead. */
    private fun setTouchIn(on: Boolean) {
        if (placement.used == N3dsScreenLayout.TOUCH_IN_WING) wingGrown = on else touchByHand = on
        if (!on) touchByHand = false
        session?.releaseTouch()
        applyLayout()
    }

    private val touchIn get() = touchByHand || wingGrown

    /** A touch on the touch screen's surface: a press on TOUCH IN WING's small touch screen grows it, one on ONE
     * SCREEN's side panel brings it in over the game; neither reaches the game. True: taken. */
    private fun touchScreenTouch(e: MotionEvent): Boolean {
        if (e.actionMasked == MotionEvent.ACTION_DOWN) {
            val p = placement
            swallowing = when {
                p.used == N3dsScreenLayout.TOUCH_IN_WING && !wingGrown -> { wingGrown = true; applyLayout(); true }
                p.side.shown && !p.touch.shown -> { touchByHand = true; applyLayout(); true }
                else -> false
            }
        }
        val taken = swallowing
        if (e.actionMasked == MotionEvent.ACTION_UP || e.actionMasked == MotionEvent.ACTION_CANCEL) swallowing = false
        return taken
    }

    /** A touch outside the screens' surfaces or on the top screen: a press there puts a floating (or grown) touch
     * screen away. */
    private fun outsideTouch(e: MotionEvent): Boolean {
        if (e.actionMasked != MotionEvent.ACTION_DOWN || !touchIn) return false
        touchByHand = false
        wingGrown = false
        session?.releaseTouch()
        applyLayout()
        return true
    }

    // ---- the wings' panels -----------------------------------------------------------------------------------------

    /** What the panels show, read from the game ([N3dsGen6]) every second or so while a wing layout is up. */
    private class WingData(
        val read: Boolean = false, val party: List<N3dsWingMon> = emptyList(), val facts: List<Pair<String, String>> = emptyList(),
        /** Where the trainer is, for the status bar. */
        val place: String? = null,
    )
    private var wing by mutableStateOf(WingData())
    @Volatile private var wingsOn = false
    private var reader: Thread? = null

    @Composable
    private fun Wings() {
        val p = placement
        if (!p.used.winged) return
        val w = wing
        val m = rememberGbaTextMetrics()
        val facts = w.facts.ifEmpty { listOf(tk("GAME") to (N3dsCart.title(titleId) ?: rom.nameWithoutExtension)) }
        Box(Modifier.fillMaxSize()) {
            if (p.party.shown) ScaledWing(p.party, m) { N3dsPartyWing(w.party, !w.read, m) }
            if (p.facts.shown) ScaledWing(p.facts, m) { N3dsFactsWing(facts, m) }
        }
    }

    /** A panel at [box] (the screen's pixels), drawn at the companion's size for 150 of its pixels across and scaled to
     * the wing's width (as the desktop's wings), cut at the wing's edges. */
    @Composable
    private fun ScaledWing(box: N3dsBox, m: GbaTextMetrics, content: @Composable () -> Unit) {
        val d = LocalDensity.current
        val design = with(d) { (m.u * WING_DESIGN_W).toPx() }
        val k = (box.w / design).coerceIn(0.25f, 2f)
        Box(Modifier.offset { IntOffset(box.x, box.y) }.size(with(d) { box.w.toDp() }, with(d) { box.h.toDp() }).clipToBounds()) {
            Box(
                Modifier.wrapContentSize(Alignment.TopStart, unbounded = true)
                    .requiredSize(with(d) { (box.w / k).toDp() }, with(d) { (box.h / k).toDp() })
                    .graphicsLayer { scaleX = k; scaleY = k; transformOrigin = TransformOrigin(0f, 0f) },
            ) { content() }
        }
    }

    /** The reads run while a wing layout, the status bar or the companion panel ([panelUp]) is up on a game [N3dsGen6]
     * knows, and stop with them. */
    private fun syncWingReads() {
        wingsOn = (placement.used.winged || statusOn || panelUp || bottomUp) && !leaving && N3dsGen6.configFor(titleId) != null
        if (!wingsOn || reader?.isAlive == true) return
        val config = N3dsGen6.configFor(titleId) ?: return
        val cart = N3dsGen6.layoutFor(titleId) ?: return
        val title = N3dsCart.title(titleId) ?: rom.nameWithoutExtension
        val file = rom
        reader = Thread({
            var tables: N3dsGen6.Tables? = null
            var language = -1
            var icons: Array<IntArray?>? = null
            var triedIcons = false
            val ranges = N3dsGen6.ranges(config)
            while (wingsOn) {
                val s = session
                if (s != null && s.started && !menu) {
                    val sample = N3dsGen6.read(config, runCatching { N3dsNative.readMemory(ranges) }.getOrNull())
                    if (sample.valid) {
                        // The names come in the save's language: read again when it's another.
                        if (tables == null || sample.language != language) {
                            language = sample.language
                            tables = N3dsGen6.loadTables(file, cart, language)
                        }
                        if (!triedIcons) { triedIcons = true; icons = N3dsGen6.loadIcons(file, cart) }
                        val data = wingData(sample, tables, icons, cart, title)
                        val panel = com.pokedaisy.app.n3ds.N3dsCompanionData.view(title, true, sample, tables, icons, cart.eggIcon)
                        runOnUiThread { wing = data; companionView = panel }
                    }
                }
                try { Thread.sleep(WING_READ_MS) } catch (_: InterruptedException) { break }
            }
        }, "pokedaisy-n3ds-wings").also { it.isDaemon = true; it.start() }
    }

    private fun wingData(s: N3dsGen6.Sample, t: N3dsGen6.Tables?, icons: Array<IntArray?>?, cart: N3dsGen6.Layout, title: String) = WingData(
        read = true,
        party = s.party.map { m ->
            N3dsWingMon(
                name = m.nickname.ifEmpty { t?.species(m.species) ?: "#${m.species}" },
                level = m.level, hp = m.hp, maxHp = m.maxHp, egg = m.egg,
                icon = icons?.getOrNull(if (m.egg) cart.eggIcon else m.species),
            )
        },
        facts = listOf(
            tk("GAME") to title,
            tk("TRAINER") to s.trainer.ifEmpty { "-" },
            tk("PLACE") to (t?.place(s.zone) ?: "-"),
            tk("PARTY") to s.party.size.toString(),
            tk("BAG") to tr("{0} ITEMS", s.bagItems),
        ),
        place = t?.place(s.zone),
    )

    // ---- the companion panel ([N3dsCompanionScreen]) ---------------------------------------------------------------

    /** The room the screens have: a full-size view whose side margins a solid side panel sets (SidePanel's game view). */
    private var gameArea: View? = null
    private var sidePanel: SidePanel? = null
    private val panelBack = CompanionBack()
    private val panelKeys = CompanionKeys()
    /** What the panel shows, from the same reads as the wings ([syncWingReads]). */
    private var companionView by mutableStateOf(N3dsCompanion.View())
    /** The panel is open (the reads run for it). */
    private val panelUp: Boolean get() = sidePanel?.let { it.enabled && !it.closed.value } == true
    /** Keys pressed while the panel had the buttons: kept from the game until let go. */
    private val menuHeld = HashSet<Int>()
    /** The D-pad hat's directions held while the panel has the buttons (each one that comes on is a press). */
    private var menuHat = 0

    /** The [SidePanel] over the screens, on both a one-screen and a two-screen device (the second screen is the touch
     * screen's): the GBA / DS player's, as COMPANION OPENS AS says for a 3DS game. */
    private fun makeSidePanel(root: FrameLayout) {
        val area = gameArea ?: return
        val tc = touchControls ?: return
        val title = N3dsCart.title(titleId) ?: rom.nameWithoutExtension
        companionView = N3dsCompanion.View(known = N3dsGen6.configFor(titleId) != null, title = title)
        // No click: a 3DS game's own sounds aren't rendered from its cart (GameClickSound is a GBA ROM's).
        val click: () -> Unit = {}
        val sp = SidePanel(
            root, area, tc, prefs, panelBack, panelKeys, click,
            companion = { N3dsCompanionScreen(companionView, back = panelBack, keys = panelKeys, clickSound = click) },
            onWindow = ::onPanelWindow,
        )
        sp.opensNow = { opensInUse() to prefs.panelGlass }
        sidePanel = sp
        sp.setEnabled(true)
        // The reads follow the panel opening and closing, however it does (a tab, the menu, the hotkey, BACK).
        panelWatch.launch {
            androidx.compose.runtime.snapshotFlow { sp.closed.value }.collect { syncWingReads() }
        }
    }

    /** Watches the panel's state on the UI thread; cancelled with the activity. */
    private val panelWatch = kotlinx.coroutines.CoroutineScope(androidx.compose.ui.platform.AndroidUiDispatcher.Main)

    /** COMPANION OPENS AS for a 3DS game (LAYOUT FOR's 3DS level, else the AUTO layout's pick), as this player shows it. */
    private fun opensInUse(): OpensAs {
        val set = prefs.opensFor(LayoutScopes.Where(LayoutScopes.Profile.N3DS, null))
        return N3dsCompanion.shown(OpensAs.of(set) ?: opensAuto())
    }

    /** The AUTO layout's pick for a 3DS game on this screen (the desktop's auto_layout_resolve). */
    private fun opensAuto(): OpensAs = OpensAs.fromAuto(autoPicks().opensAs)

    /** What the AUTO layout picks for this 3DS game on this screen: held as it is, the second screen it uses, and a TV
     * while DOCKED (its TV column, as 3DS LAYOUT ON TV's). Worked out each time it's asked. */
    private fun autoPicks(): com.pokedaisy.app.companion.AutoPicks {
        val dm = resources.displayMetrics
        val device = AutoDevices.detect(
            AutoDeviceSignals(
                dm.widthPixels, dm.heightPixels, resources.configuration.smallestScreenWidthDp, presentation != null,
                gameOnExternal = docked, controller = docked,
            ),
        )
        val known = N3dsGen6.configFor(titleId) != null
        return AutoLayout.resolve(AutoGame.N3DS, device, AutoSupport(n3dsGen6 = known))
    }

    /** 3DS LAYOUT in use (3DS LAYOUT ON TV's while docked): the pick, or AUTO's while it follows AUTO. */
    private fun layoutNow(): N3dsScreenLayout = prefs.n3dsLayoutFor(docked, autoPicks().n3ds)

    /** The COMPANION hotkey: the panel opens, or closes when it's open (a side panel locked open too). */
    private fun toggleCompanion() {
        val sp = sidePanel ?: return
        if (sp.closed.value) sp.openPanel() else sp.closePanel()
    }

    /** The panel took the game's buttons (true) or gave them back: nothing stays held in the game, which runs on. */
    private fun onPanelWindow(open: Boolean) {
        input.releaseAll()
        menuHat = 0
        if (open) {
            session?.releaseStick()
            session?.releaseTouch()
        }
    }

    /**
     * A key while the panel has the game's buttons ([SidePanel.windowOpen]): the game's buttons (the player's map) steer
     * it (B its back, START closes it, L / R the tabs), BACK is its back, and the game gets none of them until they're
     * let go ([menuHeld]). The hotkeys hear every key (COMPANION closes it). Null: not the panel's (it's closed and the key
     * wasn't pressed in it).
     */
    private fun panelTakes(event: KeyEvent): Boolean? {
        val sp = sidePanel ?: return null
        val code = event.keyCode
        val down = event.action == KeyEvent.ACTION_DOWN
        if (!sp.windowOpen) {
            if (code !in menuHeld) return null
            if (!down) menuHeld.remove(code)
            return true
        }
        if (code == KeyEvent.KEYCODE_BACK || code == KeyEvent.KEYCODE_BUTTON_MODE) {
            if (!down && !event.isCanceled) sp.onBack()
            return true
        }
        // A key that's no game button (a hotkey's own, the volume) goes on as before ([layoutHotkey] hears it there).
        val key = menuKeyFor(input.buttonFor(code) ?: 0) ?: return null
        if (::hotkeys.isInitialized) {
            var closing = false
            for (e in hotkeys.onKey(code, down)) if (e.action == Hotkeys.Action.COMPANION) { closing = true; if (e.pressed) sp.closeWindow() }
            if (closing) return true
        }
        if (!down) {
            menuHeld.remove(code)
            return true
        }
        val first = event.repeatCount == 0
        // A key held from before the panel opened: its repeats aren't presses.
        if (first) menuHeld.add(code) else if (code !in menuHeld) return true
        sp.menuKey(key, repeat = !first)
        return true
    }

    /** A joystick's D-pad / stick while the panel has the buttons: each direction that comes on is a press. */
    private fun panelMotion(event: MotionEvent) {
        val sp = sidePanel ?: return
        var bits = GbaInput.motionBits(event) ?: return
        if (sp.menuStick(event.getAxisValue(MotionEvent.AXIS_X), event.getAxisValue(MotionEvent.AXIS_Y))) {
            val hx = event.getAxisValue(MotionEvent.AXIS_HAT_X)
            val hy = event.getAxisValue(MotionEvent.AXIS_HAT_Y)
            bits = (if (hx < -0.5f) MgbaCore.Key.LEFT else 0) or (if (hx > 0.5f) MgbaCore.Key.RIGHT else 0) or
                (if (hy < -0.5f) MgbaCore.Key.UP else 0) or (if (hy > 0.5f) MgbaCore.Key.DOWN else 0)
        }
        val pressed = bits and menuHat.inv()
        menuHat = bits
        menuKeyFor(pressed)?.let { sp.menuKey(it) }
    }

    /** The panel's key for a button bit (a diagonal counts as its up / down), as the GBA / DS player's. */
    private fun menuKeyFor(bits: Int): MenuKey? = when {
        bits and MgbaCore.Key.UP != 0 -> MenuKey.UP
        bits and MgbaCore.Key.DOWN != 0 -> MenuKey.DOWN
        bits and MgbaCore.Key.LEFT != 0 -> MenuKey.LEFT
        bits and MgbaCore.Key.RIGHT != 0 -> MenuKey.RIGHT
        bits and MgbaCore.Key.A != 0 -> MenuKey.A
        bits and MgbaCore.Key.B != 0 -> MenuKey.B
        bits and MgbaCore.Key.L != 0 -> MenuKey.L
        bits and MgbaCore.Key.R != 0 -> MenuKey.R
        bits and MgbaCore.Key.START != 0 -> MenuKey.START
        bits and MgbaCore.Key.SELECT != 0 -> MenuKey.SELECT
        bits and MgbaCore.Key.X != 0 -> MenuKey.X
        bits and MgbaCore.Key.Y != 0 -> MenuKey.Y
        else -> null
    }

    /** [gameArea]'s side margins (left, right): the room a solid side panel takes. */
    private fun room(): Pair<Int, Int> =
        (gameArea?.layoutParams as? FrameLayout.LayoutParams)?.let { it.leftMargin to it.rightMargin } ?: (0 to 0)

    // ---- SHADERS and the status bar ([N3dsLook]) -------------------------------------------------------------------

    private var lookView: N3dsLookView? = null
    private var secondLook: N3dsLookView? = null
    private var statusView: ComposeView? = null
    /** STATUS BAR is on (GAME, or COMPANION: a 3DS game has no companion, so it's over the game too). */
    private var statusOn by mutableStateOf(false)
    /** The top screen's picture on this screen, which the status bar sits on. */
    private var topPicture by mutableStateOf(N3dsBox.NONE)

    /** FILTER over each screen's picture, SMOOTHING into Azahar, the status bar in or out: from the prefs, which the
     * game menu's SHADERS and SETTINGS > SHADERS / STATUS BAR set. */
    private fun syncLook() {
        val pattern = N3dsLook.patternFor(prefs.screenFilter, prefs.gridStrength)
        val view = stage
        val top: N3dsBox
        val mine = ArrayList<N3dsLookView.Screen>()
        if (presentation == null) {
            val p = placement
            top = N3dsLook.fit(p.top, N3dsLook.TOP_W, N3dsLook.H)
            mine += N3dsLookView.Screen(top, N3dsLook.TOP_W)
            mine += N3dsLookView.Screen(N3dsLook.fit(if (p.touch.shown) p.touch else p.side, N3dsLook.TOUCH_W, N3dsLook.H), N3dsLook.TOUCH_W)
        } else {
            val (ml, mr) = room()
            top = if (view != null && view.width > ml + mr) N3dsLook.fit(N3dsBox(ml, 0, view.width - ml - mr, view.height), N3dsLook.TOP_W, N3dsLook.H) else N3dsBox.NONE
            mine += N3dsLookView.Screen(top, N3dsLook.TOP_W)
        }
        lookView?.show(pattern, mine)
        secondLook?.let { v ->
            val b = if (v.width > 0) N3dsLook.fit(N3dsBox(0, 0, v.width, v.height), N3dsLook.TOUCH_W, N3dsLook.H) else N3dsBox.NONE
            v.show(pattern, listOf(N3dsLookView.Screen(b, N3dsLook.TOUCH_W)))
        }
        session?.setTextureFilter(N3dsLook.textureFilterFor(prefs.smoothing))
        topPicture = top
        statusOn = prefs.statusBar
        statusView?.visibility = if (statusOn) View.VISIBLE else View.GONE
        syncWingReads()
    }

    /** The status bar over the top screen's picture, or just above it when there's room ([N3dsLook.statusBarY]). */
    @Composable
    private fun StatusBar() {
        val b = topPicture
        if (!statusOn || !b.shown) return
        val time by produceState(clockText()) {
            while (true) {
                kotlinx.coroutines.delay(60_000L - System.currentTimeMillis() % 60_000L)
                value = clockText()
            }
        }
        Box(
            Modifier.fillMaxSize().layout { measurable, constraints ->
                val bar = measurable.measure(Constraints.fixedWidth(b.w))
                layout(constraints.maxWidth, constraints.maxHeight) { bar.place(b.x, N3dsLook.statusBarY(b.y, bar.height)) }
            },
        ) {
            GameStatusBar(
                gameName = N3dsCart.title(titleId) ?: rom.nameWithoutExtension,
                location = wing.place,
                money = null,
                time = time,
            )
        }
    }

    private fun clockText(): String = android.text.format.DateFormat.getTimeFormat(this).format(java.util.Date())

    /** The game menu's SHADERS rows: each tap steps to the next value, as SETTINGS > SHADERS' do. */
    private enum class LookRow(val label: String) { FILTER(tk("FILTER")), GRID(tk("GRID")), SMOOTHING(tk("SMOOTHING")), STATUS_BAR(tk("STATUS BAR")) }

    private var lookRow by mutableStateOf(LookRow.FILTER)
    /** Bumped on each change, so the rows' values redraw. */
    private var lookRev by mutableStateOf(0)

    private fun lookValue(row: LookRow): String = when (row) {
        LookRow.FILTER -> tr(prefs.screenFilter.label)
        LookRow.GRID -> if (prefs.screenFilter.hasGrid) tr(prefs.gridStrength.label) else tr("N/A")
        LookRow.SMOOTHING -> tr(prefs.smoothing.label)
        LookRow.STATUS_BAR -> tr(statusBarLabel(prefs.statusBar, false))
    }

    private fun stepLook(row: LookRow) {
        when (row) {
            LookRow.FILTER -> prefs.screenFilter = prefs.screenFilter.next()
            LookRow.GRID -> if (prefs.screenFilter.hasGrid) prefs.gridStrength = prefs.gridStrength.next()
            LookRow.SMOOTHING -> prefs.smoothing = prefs.smoothing.next()
            // OFF or GAME here: COMPANION has nothing to sit on in a 3DS game.
            LookRow.STATUS_BAR -> { prefs.statusBarOnCompanion = false; prefs.statusBar = !prefs.statusBar }
        }
        lookRow = row
        lookRev++
        syncLook()
    }

    private fun closeLookList() {
        lookList = false
        closeMenu()
    }

    private var overlay: ComposeView? = null

    /** The menu or a notice over the game; nothing over it otherwise. */
    private fun syncOverlay() {
        overlay?.visibility = if (menu || picker || lookList || notice != null) View.VISIBLE else View.GONE
    }

    /** Why this file can't play, or null when it can. */
    private fun refusal(): String? {
        if (!N3dsNative.available(core)) {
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
        // The second screen, or none with SINGLE SCREEN on (the GBA / DS player's rule): then 3DS LAYOUT places both
        // screens on this one, and no presentation is made.
        val second = Screens.forGame(this, prefs)
        // The touch screen always on a surface of its own (the second display's, or one this screen places by 3DS LAYOUT);
        // Azahar's own one-surface layout only if that surface never came.
        val s = N3dsSession(this, rom, input, root, N3dsNative.LAYOUT_STACKED, wantsTouchSurface = { true }, onEnded = ::ended,
            healthDir = filesDir, version = version, core = core)
        session = s
        s.resolution = Prefs(this).n3dsResolution
        if (second != null) {
            presentation = DualScreenPresentation(this, second) { ctx ->
                FrameLayout(ctx).apply {
                    setBackgroundColor(android.graphics.Color.BLACK)
                    (s.touchView.parent as? ViewGroup)?.removeView(s.touchView)
                    addView(s.touchView, FrameLayout.LayoutParams(-1, -1).apply { gravity = android.view.Gravity.CENTER })
                    addView(N3dsLookView(ctx).also { secondLook = it }, FrameLayout.LayoutParams(-1, -1))
                    addView(bottomCompanionView(ctx), FrameLayout.LayoutParams(-1, -1))
                    addView(BottomFlipTab(ctx, ::flipBottom).also { it.layoutParams = it.place() })
                    addOnLayoutChangeListener { _, l, t, r, b, oldL, oldT, oldR, oldB ->
                        if (r - l != oldR - oldL || b - t != oldB - oldT) post { syncLook() }
                    }
                }
            }.also { p -> runCatching { p.show() }.onFailure { presentation = null } }
        }
        // On one screen the game starts once 3DS LAYOUT has placed its surfaces ([applyLayout]).
        if (presentation != null) {
            syncBottom()
            startSceneReader()
            s.start()
        }
        return s
    }

    // ---- the second screen: the touch screen, or the companion over it (companion.BottomSwap) ----------------------

    private lateinit var bottomSwap: BottomSwap
    private val bottomBack = CompanionBack()
    /** The companion over the touch screen, whose surface stays under it at its size: Azahar keeps drawing there. */
    private var bottomCompanion: View? = null
    @Volatile private var bottomUp = false

    private fun bottomCompanionView(ctx: android.content.Context): View {
        bottomSwap = BottomSwap(prefs.bottomSwapAuto, prefs.n3dsBottomCompanion)
        return FrameLayout(ctx).apply {
            // A touch the companion has no use for isn't the game's.
            isClickable = true
            visibility = View.GONE
            addView(ComposeView(ctx).apply { setContent { N3dsCompanionScreen(companionView, back = bottomBack) } }, FrameLayout.LayoutParams(-1, -1))
            bottomCompanion = this
        }
    }

    /** TOUCH SCREEN (L2) or the edge tab. */
    private fun flipBottom() {
        if (bottomSwap.show(!bottomSwap.companion)) prefs.n3dsBottomCompanion = bottomSwap.kept
        syncBottom()
    }

    private fun syncBottom() {
        val v = bottomCompanion ?: return
        val on = bottomSwap.companion
        if (on == bottomUp) return
        bottomUp = on
        v.visibility = if (on) View.VISIBLE else View.GONE
        if (on) session?.releaseTouch()
        syncWingReads()
    }

    /** What the game's screens show, read about ten times a second while SWAP BY ITSELF is on ([N3dsScene]). */
    private fun startSceneReader() {
        val c = N3dsScene.configFor(titleId) ?: return
        Thread({
            val watch = N3dsScene.Watch(c)
            val read = { r: IntArray -> runCatching { N3dsNative.readMemory(r) }.getOrNull() }
            var module = 0
            var tries = 0
            while (!leaving && !isDestroyed) {
                try { Thread.sleep(if (module == 0) MODULE_WAIT_MS else N3dsScene.READ_MS) } catch (_: InterruptedException) { break }
                val s = session ?: continue
                if (!s.showing || menu || !bottomSwap.auto) continue
                if (module == 0) {
                    // An update's code moved it: looked for until found, then given up (the bottom screen flips by hand).
                    module = N3dsScene.findModule(c, read) ?: 0
                    if (module == 0 && ++tries >= MODULE_TRIES) break
                    continue
                }
                val names = runCatching { N3dsNative.modules(module) }.getOrNull() ?: continue
                val field = names.split('\n').contains(c.fieldModule)
                val scene = N3dsScene.sceneOf(c, names, if (field) N3dsScene.menuBytes(c, read) else null)
                if (!watch.feed(scene, android.os.SystemClock.uptimeMillis() - s.xPressedAt)) continue
                val touch = watch.scene != N3dsScene.Scene.FIELD
                runOnUiThread { if (!leaving && !isDestroyed) { bottomSwap.want(touch); syncBottom() } }
            }
        }, "pokedaisy-n3ds-scene").apply { isDaemon = true }.start()
    }

    @Composable
    private fun Overlay() {
        val m = rememberGbaTextMetrics()
        Box(Modifier.fillMaxSize()) {
            if (menu) {
                BackHandler { closeMenu() }
                OptionSelector(
                    N3dsCart.title(titleId) ?: rom.nameWithoutExtension, MenuItem.entries, MenuItem.RESUME,
                    { if (it == MenuItem.LAYOUT && docked) tr("3DS LAYOUT ON TV") else tr(it.label) }, m,
                    onPick = ::pick, onDismiss = ::closeMenu,
                    badge = {
                        when (it) {
                            MenuItem.SHADERS -> NewFeatures.badge(NewFeatures.N3DS_LOOK)
                            MenuItem.COMPANION -> NewFeatures.badge(NewFeatures.N3DS_COMPANION)
                            else -> null
                        }
                    },
                )
            }
            if (lookList) {
                BackHandler { closeLookList() }
                // Taken into the label, so each change redraws the rows' values.
                val rev = lookRev
                OptionSelector(
                    tr("SHADERS"), LookRow.entries, lookRow, { rev.let { _ -> tr(it.label) + ": " + lookValue(it) } }, m,
                    onPick = ::stepLook, onDismiss = ::closeLookList,
                )
            }
            if (picker) {
                BackHandler { closePicker() }
                N3dsLayoutPicker(
                    layout, m, onPick = { setLayout(it, say = false); closePicker() }, onDismiss = ::closePicker,
                    auto = autoPicks().n3ds, autoOn = prefs.n3dsLayoutIdFor(docked) == LayoutScopes.AUTO,
                    onAuto = {
                        // FOLLOW AUTO AGAIN: the AUTO layout's pick from now on.
                        prefs.setN3dsLayoutFor(docked, null)
                        applyLayout()
                        closePicker()
                    },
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

    private enum class MenuItem(val label: String) { RESUME(tk("RESUME")), COMPANION(tk("COMPANION")), LAYOUT(tk("3DS LAYOUT")), SHADERS(tk("SHADERS")), SAVE_STATE(tk("SAVE STATE")), LOAD_STATE(tk("LOAD STATE")), EXIT(tk("EXIT GAME")) }

    /** The pick-list closed: back to the game. */
    private fun closePicker() {
        picker = false
        closeMenu()
    }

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
            // The game goes on, the panel opens over it or beside it.
            MenuItem.COMPANION -> { closeMenu(); sidePanel?.openPanel() }
            // The pick-list over the paused game; the game goes on when it closes.
            MenuItem.LAYOUT -> { picker = true; syncOverlay() }
            // The look's rows over the paused game; each change shows on it at once.
            MenuItem.SHADERS -> { lookList = true; syncOverlay() }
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
        if (!leaving && !picker && !lookList) session?.setPaused(false)
    }

    /** One state per game, kept with Azahar's files (a state holds the running game, never the save). */
    private fun stateFile() = File(root, "states/${core.stateName(rom.nameWithoutExtension)}")

    /** 3DS CORE as this game started. */
    private val core by lazy { prefs.n3dsCore.runs() }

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
        getSystemService(android.hardware.input.InputManager::class.java)?.registerInputDeviceListener(dockWatch, null)
        getSystemService(android.hardware.display.DisplayManager::class.java)?.registerDisplayListener(dockWatch, null)
        recheckDocked()
        // TOUCH SCREEN (L2) is this game's while it shows, and DS LAYOUT steps 3DS LAYOUT as DISPLAY LAYOUT does.
        Hotkeys.dsActive = { it == Hotkeys.Action.TOUCH_SCREEN || it == Hotkeys.Action.DS_LAYOUT }
        goImmersive()
        syncTouchControls()
        // SETTINGS > COMPANION OPENS AS or PANEL LOOK changed in the library meanwhile.
        sidePanel?.refreshOpens()
        syncLook()
        // SWAP BY ITSELF changed in the library meanwhile.
        if (presentation != null) { bottomSwap.auto = prefs.bottomSwapAuto; syncBottom() }
        if (!menu && !leaving && (presentation != null || placedOnce)) session?.start()
    }

    override fun onPause() {
        super.onPause()
        runCatching { getSystemService(android.hardware.input.InputManager::class.java)?.unregisterInputDeviceListener(dockWatch) }
        runCatching { getSystemService(android.hardware.display.DisplayManager::class.java)?.unregisterDisplayListener(dockWatch) }
        hideStylus()
        Hotkeys.dsActive = { false }
        input.releaseAll()
        menuHeld.clear()
        menuHat = 0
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
        wingsOn = false
        panelWatch.cancel()
        sidePanel?.setEnabled(false)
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
        // A list over the game (the menu, 3DS LAYOUT's, SHADERS') takes the keys: BACK closes it, never opens the menu under it.
        if (menu || picker || lookList || notice != null || leaving) return super.dispatchKeyEvent(event)
        panelTakes(event)?.let { return it }
        if (event.keyCode == KeyEvent.KEYCODE_BACK || event.keyCode == KeyEvent.KEYCODE_BUTTON_MODE ||
            event.keyCode == KeyEvent.KEYCODE_BUTTON_THUMBL) {
            if (!down) openMenu()
            return true
        }
        if (down && event.repeatCount > 0) return input.buttonFor(event.keyCode) != null || super.dispatchKeyEvent(event)
        // DOCKED's stylus first: R3 on its showing pointer presses the touch screen, never steps 3DS LAYOUT.
        if (event.keyCode == KeyEvent.KEYCODE_BUTTON_THUMBR && stylusR3(down, event.repeatCount > 0)) return true
        if (layoutHotkey(event.keyCode, down)) return true
        if (input.onKey(event.keyCode, down)) {
            if (touchControls?.visibility == View.VISIBLE && prefs.touchControlsStyle.show == TouchShow.AUTO) syncTouchControls()
            return true
        }
        return super.dispatchKeyEvent(event)
    }

    /** HOTKEYS' DISPLAY LAYOUT (R3) and DS LAYOUT: the next 3DS LAYOUT; TOUCH SCREEN (L2): the touch screen in or out
     * (a tap), or in while held (a hold). Only these: every other key goes on to the game as before. True: taken. */
    private fun layoutHotkey(keyCode: Int, down: Boolean): Boolean {
        if (!::hotkeys.isInitialized) return false
        var taken = false
        for (e in hotkeys.onKey(keyCode, down)) when (e.action) {
            Hotkeys.Action.DISPLAY_LAYOUT, Hotkeys.Action.DS_LAYOUT -> {
                taken = true
                if (e.pressed && presentation == null) setLayout(layout.step(1), say = true)
            }
            // The companion panel in (or out, from a side panel locked open: the game has the buttons then).
            Hotkeys.Action.COMPANION -> {
                taken = true
                if (e.pressed) toggleCompanion()
            }
            Hotkeys.Action.TOUCH_SCREEN -> {
                taken = true
                // Two screens: the bottom one flips between the touch screen and the companion.
                if (presentation != null) { if (e.pressed) flipBottom(); continue }
                val now = android.os.SystemClock.uptimeMillis()
                val next = if (e.pressed) peek.press(now, touchIn) else peek.release(now, touchIn)
                if (next != touchIn) setTouchIn(next)
            }
            else -> Unit
        }
        return taken
    }

    override fun dispatchGenericMotionEvent(event: MotionEvent): Boolean {
        if (menu || picker || lookList || notice != null || leaving || !event.isFromSource(InputDevice.SOURCE_JOYSTICK)) return super.dispatchGenericMotionEvent(event)
        if (sidePanel?.windowOpen == true) { panelMotion(event); return true }
        session?.onMotion(event)
        // Docked, the right stick is the stylus (companion.Stylus). Most pads report it as Z / RZ, some as RX / RY.
        if (docked) {
            fun axis(a: Int, b: Int) = event.getAxisValue(a).let { v -> if (kotlin.math.abs(v) > 0.05f) v else event.getAxisValue(b) }
            stylusStick(axis(MotionEvent.AXIS_Z, MotionEvent.AXIS_RX), axis(MotionEvent.AXIS_RZ, MotionEvent.AXIS_RY))
        }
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
        /** How often the wings' panels read the game. */
        private const val WING_READ_MS = 1500L
        /** How long a layout change waits for the boot before trying again. */
        private const val BOOT_WAIT_MS = 500L
        /** How often DOCKED's stylus moves while the stick is pushed (about a frame). */
        private const val STYLUS_FRAME_MS = 16L
        private const val FIRST_PLACE_MS = 120L
        /** The wing panels' width at the companion's size, in its pixels (the desktop's). */
        private const val WING_DESIGN_W = 150
        private const val PAUSE_SETTLE_MS = 300L
        /** The strip's reads of the touch screen, and how long its press lasts (about six frames). */
        private const val STRIP_READ_MS = 80L
        /** The static module's looked for this often, this many times ([startSceneReader]). */
        private const val MODULE_WAIT_MS = 1000L
        private const val MODULE_TRIES = 60
        private const val STRIP_TAP_MS = 100L
        /** X / Y's page beside the game goes this long after the last read that showed it (its pages slide). */
        private const val PAGE_GONE_MS = 400L
        private const val SAVE_STILL_MS = 1500L
        private const val SAVE_STILL_WAIT_MS = 6000L
    }
}

/** DOCKED's stylus pointer over the 3DS touch screen ([box], in this view's pixels; null: none), drawn as the DS's is. */
private class N3dsStylusView(context: android.content.Context) : View(context) {
    private var box: N3dsBox? = null
    private var x = 0
    private var y = 0
    private var down = false
    private val ring = android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG).apply { style = android.graphics.Paint.Style.STROKE }
    private val dot = android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG)

    init { setWillNotDraw(false) }

    fun show(box: N3dsBox?, x: Int, y: Int, down: Boolean) {
        if (box == this.box && x == this.x && y == this.y && down == this.down) return
        this.box = box
        this.x = x
        this.y = y
        this.down = down
        invalidate()
    }

    override fun onDraw(canvas: android.graphics.Canvas) {
        val b = box ?: return
        val k = b.w / 320f
        val cx = b.x + (x + 0.5f) * k
        val cy = b.y + (y + 0.5f) * (b.h / 240f)
        val r = 5f * k
        ring.strokeWidth = 3f * k
        ring.color = 0xCC000000.toInt()
        canvas.drawCircle(cx, cy, r, ring)
        ring.strokeWidth = 1.5f * k
        ring.color = 0xFFFFFFFF.toInt()
        canvas.drawCircle(cx, cy, r, ring)
        dot.color = if (down) 0xFFFFFFFF.toInt() else 0xCCFFFFFF.toInt()
        canvas.drawCircle(cx, cy, if (down) r * 0.7f else k, dot)
    }
}

package com.pokedaisy.app

import android.content.Context
import android.view.Gravity
import android.view.View
import android.widget.FrameLayout
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.mutableStateOf
import androidx.compose.ui.platform.ComposeView
import com.pokedaisy.app.companion.CompanionViewLayout
import com.pokedaisy.app.companion.ui.CompanionBack
import com.pokedaisy.app.companion.ui.CompanionKeys
import com.pokedaisy.app.companion.ui.LocalClickSound
import com.pokedaisy.app.companion.ui.MenuKey
import com.pokedaisy.app.companion.ui.SidePanelCloseTab
import com.pokedaisy.app.companion.ui.SidePanelHandle
import com.pokedaisy.app.companion.ui.SidePanelHost
import com.pokedaisy.app.companion.ui.SidePanelOpenTab
import com.pokedaisy.app.companion.ui.COMPACT_TEXT_INCHES
import kotlin.math.abs
import kotlin.math.roundToInt

/**
 * The companion on a device with one screen (no second display for
 * [DualScreenPresentation]), held sideways, as SETTINGS > COMPANION OPENS AS says ([Prefs.companionOpensAs], the one
 * in use given by [opensNow]; the game's own place in BATTLE WINGS and WINGS is [CompanionWings']):
 *
 * **OVERLAY**: a BACK tap opens the companion in the middle of the screen, over the game (which
 * keeps running under a dim), with an X at its top right. While it's open the game's buttons drive it
 * ([menuKey]: L / R step tabs, B is the companion's back and closes it with nothing left to go back from, START
 * closes it) and the game gets none; closed, they're the game's again. A tap on the dim closes it too.
 *
 * **FULL SCREEN**: as the window, filling the screen.
 *
 * **SIDE PANEL, RIGHT** (the AUTO layout's usual pick) **and LEFT**: a panel on that side of the game's screen. A BACK
 * tap slides it in and the game moves aside, at the largest size that fits in what's left (the game's side margin,
 * which [GameStageLayout] honours), so nothing covers it; PANEL LOOK > GLASS ([Prefs.panelGlass]) leaves the game in
 * its place with the panel see-through over it. Opened unlocked, the game's buttons are the panel's, as the window's
 * ([menuKey]); the tab on its edge locks it open (it stays beside the game, which gets its buttons back, when BACK
 * would close it) and unlocks it again. Dragging that tab sideways
 * resizes the panel (the width is a fraction of the screen, snapped so the game
 * lands on a whole-number scale when it's close; until then the desktop's share, [CompanionViewLayout.panelWidth]). Locked or not and the width
 * are remembered ([Prefs.sidePanelDocked], [Prefs.sidePanelWidth]); a locked
 * panel comes back with the game.
 *
 * BACK with the panel open is the companion's back ([back]); with nothing left
 * to go back from, it closes an unlocked panel (a locked one stays). Two more
 * tabs for touch: one on the screen's edge (the panel's side), bottom, opens a closed panel;
 * one outside the panel's bottom inner corner closes it, locked or not. While
 * locked, both are see-through ([LOCKED_TAB_ALPHA]) - they sit over the letterbox
 * then. The touch controls stay on the game's side whenever the panel is open.
 * Open and unlocked, a tap on the game (or the FIELD HUD over it) closes it and goes on to the HUD, unless the touch
 * pad is up.
 * While the FIELD HUD is on screen it carries the open button itself, beside BAG and WILD ([tabInHud]): the edge
 * tab steps aside then.
 *
 * **Book mode** ([book], SETTINGS > FOLD LAYOUT): a foldable half open like a book. The side panel is the right page,
 * locked from the hinge to the screen's edge whatever COMPANION OPENS AS, the lock or the width say, the game on the left
 * page; no tabs, and BACK is only ever the companion's own.
 */
class SidePanel(
    private val root: FrameLayout,
    private val game: View,
    private val touchControls: View,
    private val prefs: Prefs,
    private val back: CompanionBack,
    /** The window's keys ([menuKey]); the companion inside registers on them. */
    private val keys: CompanionKeys,
    private val clickSound: () -> Unit,
    private val companion: @Composable () -> Unit,
    /** The panel and its tabs go right above this view (the FIELD HUD, itself above the touch controls). */
    private val under: View = touchControls,
    /** The window opened (true: the game's buttons are the companion's now) or closed. */
    private val onWindow: (Boolean) -> Unit = {},
    /** A solid side panel opened (true: called before the game moves aside, so the wings can go first) or closed
     * (false: after the game has its whole screen back). */
    private val onSide: (Boolean) -> Unit = {},
) {
    private val context: Context get() = root.context

    /** No second screen: the companion lives here. */
    var enabled = false
        private set
    private var open = false
    private val docked = mutableStateOf(prefs.sidePanelDocked)
    /** The window on a tall screen ([COMPACT_TEXT_INCHES]): the companion's main text a step smaller (Compose state, set
     * in [apply]). Not the side panel: its [sidePanelDensity] already sets its text smaller than the window's. */
    private val compactText = mutableStateOf(false)

    /** COMPANION OPENS AS in use, as this screen can show it (no SECOND SCREEN here) - Compose state: the panel draws it. */
    private val opens = mutableStateOf(com.pokedaisy.app.companion.OpensAs.SIDE_RIGHT)
    /** PANEL LOOK > GLASS (Compose state). */
    private val glass = mutableStateOf(prefs.panelGlass)
    /** The COMPANION OPENS AS in use for the game running (LAYOUT FOR's levels and the AUTO layout, the activity's) and
     * PANEL LOOK's GLASS. */
    var opensNow: () -> Pair<com.pokedaisy.app.companion.OpensAs, Boolean> = { com.pokedaisy.app.companion.OpensAs.SIDE_RIGHT to prefs.panelGlass }
    /** The width the player dragged the panel to, or null: COMPANION OPENS AS' own (42% of a wide screen, 46% else). */
    private var fraction: Float? = prefs.sidePanelWidth?.coerceIn(MIN_FRACTION, MAX_FRACTION)

    /** On and closed: a tap could open it (the FIELD HUD's button for it shows then). Compose state. */
    val closed = mutableStateOf(false)

    /** The companion opens with the game's buttons (OVERLAY, FULL SCREEN, and a side panel not locked open; Compose
     * state): TO COMPANION (X) opens it, and the HUD keeps its COMPANION button while it's up. */
    val windowMode: Boolean get() = takesButtons

    /**
     * The companion fills the screen (Compose state): the game's screen of a two-screen device whose companion was closed
     * while swapped - the companion's own screen-sized look, as a window (its keys, B / START / the X close it) whatever
     * COMPANION VIEW says.
     */
    private val fullScreen = mutableStateOf(false)

    /**
     * Book mode: where a foldable's hinge runs down the screen (px, left to right of it, in the root's coordinates), or
     * null. See the class comment.
     */
    var book: IntRange?
        // Compose state: the panel's content reads [isWindow].
        get() = bookState.value
        set(v) {
            if (bookState.value == v) return
            bookState.value = v
            if (enabled) {
                open = v != null || (!isWindow && isDocked)
                apply()
            }
        }

    private val bookState = mutableStateOf<IntRange?>(null)

    /** Opens as a window - OVERLAY, FULL SCREEN, or [fullScreen] - with the game's buttons; never in book mode. */
    private val isWindow: Boolean get() = (!opens.value.side || fullScreen.value) && book == null

    /** The window fills the screen: COMPANION OPENS AS > FULL SCREEN, or [fullScreen]'s screen-sized look. */
    private val windowFull: Boolean get() = fullScreen.value || opens.value == com.pokedaisy.app.companion.OpensAs.FULL_SCREEN

    /** SIDE PANEL, LEFT (not in book mode, whose page is always the right one): the panel and its tabs on the left. */
    private val left: Boolean get() = opens.value == com.pokedaisy.app.companion.OpensAs.SIDE_LEFT && book == null

    /** The side panel see-through over the game, which keeps its place (PANEL LOOK > GLASS; never in book mode). */
    private val glassPanel: Boolean get() = glass.value && book == null

    /** The game's side margin is the side panel's: set back to 0 when it no longer is. */
    private var gameMarginSet = false
    /** A solid side panel is open ([onSide] told). */
    private var sideTold = false

    /** Locked open beside the game (the lock tab's, or book mode's). */
    private val isDocked: Boolean get() = docked.value || book != null

    fun setFullScreen(on: Boolean) {
        if (fullScreen.value == on) return
        fullScreen.value = on
        if (enabled) { open = book != null || (!isWindow && isDocked); apply() }
    }

    /** Over the game where a touch could land on it: the window, or a GLASS panel (a solid one sits beside the game, the
     * touch controls moved clear of it). TouchInputWindows step aside meanwhile. */
    val overGame: Boolean get() = enabled && open && (isWindow || glassPanel)

    /** A solid side panel is open: the game has moved aside ([CompanionWings] steps aside meanwhile). */
    val solidOpen: Boolean get() = sideTold

    /** The companion has the game's buttons while open: the window, or a side panel that isn't locked open. */
    private val takesButtons: Boolean get() = isWindow || (!isDocked && book == null)

    /** The window (or an unlocked side panel) is up: the game's buttons are the companion's ([menuKey]). */
    var windowOpen = false
        private set

    /** SETTINGS > COMPANION BUTTON: the edge tab that opens it shows at all ([Prefs.companionTab]). */
    var openTabShown = prefs.companionTab
        set(v) {
            if (field == v) return
            field = v
            apply()
        }

    /** The FIELD HUD has the open button on screen: the edge tab steps aside. */
    var tabInHud = false
        set(v) {
            if (field == v) return
            field = v
            apply()
        }

    private var panel: View? = null
    /** Over the game and the HUD while the panel is open and unlocked: a tap there closes it ([catchOutside]). */
    private var outside: View? = null
    private var handle: View? = null
    private var openTab: View? = null
    private var closeTab: View? = null
    private var lastRootWidth = 0

    private val rootWidth get() = root.width.takeIf { it > 0 } ?: context.resources.displayMetrics.widthPixels
    private val rootHeight get() = root.height.takeIf { it > 0 } ?: context.resources.displayMetrics.heightPixels
    private val panelWidth get() = book?.let { (rootWidth - it.last).coerceAtLeast(0) } ?: fraction?.let { (rootWidth * it).roundToInt() }
        ?: CompanionViewLayout.panelWidth(rootWidth, rootHeight)

    private val relayout = View.OnLayoutChangeListener { _, l, _, r, _, _, _, _, _ ->
        if (r - l != lastRootWidth) {
            lastRootWidth = r - l
            root.post { apply() }
        }
    }

    /** On with no second screen, off when one shows up (the companion moves there). */
    fun setEnabled(on: Boolean) {
        if (on == enabled) return
        enabled = on
        if (on) {
            docked.value = prefs.sidePanelDocked
            opensNow().let { (o, g) -> opens.value = o; glass.value = g }
            open = book != null || (!isWindow && isDocked)
            outside = View(context).apply { setOnTouchListener { _, e -> catchOutside(e) } }
                .also { root.addView(it, root.indexOfChild(under) + 1, FrameLayout.LayoutParams(-1, -1)) }
            val at = root.indexOfChild(under) + 2
            panel = CompanionColors.track(ComposeView(context)).apply {
                setContent {
                    CompositionLocalProvider(LocalClickSound provides clickSound) {
                        SidePanelHost(
                            isWindow, fullScreen = windowFull, onClose = ::hide, keys = keys, focusKeys = ::focusKey, compactText = compactText.value,
                            glass = !isWindow && glassPanel,
                            buttons = takesButtons,
                            content = companion,
                        )
                    }
                }
            }.also { root.addView(it, at, FrameLayout.LayoutParams(panelWidth, -1, if (left) Gravity.START else Gravity.END)) }
            handle = DragFrame(context, vertical = false, ::onDragStart, ::onDrag, ::onDragEnd).apply {
                addView(CompanionColors.track(ComposeView(context)).apply {
                    setContent {
                        CompositionLocalProvider(LocalClickSound provides clickSound) {
                            SidePanelHandle(docked.value, ::toggleDock)
                        }
                    }
                })
            }.also {
                root.addView(it, at + 1, FrameLayout.LayoutParams(-2, -2, Gravity.TOP or Gravity.END).apply {
                    topMargin = (HANDLE_TOP_DP * context.resources.displayMetrics.density).roundToInt()
                })
            }
            val bottom = (TAB_MARGIN_DP * context.resources.displayMetrics.density).roundToInt()
            closeTab = tabView { SidePanelCloseTab(::hide) }.also {
                root.addView(it, at + 2, FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM or Gravity.END).apply { bottomMargin = bottom })
            }
            openTab = tabView { SidePanelOpenTab(::show) }.also {
                root.addView(it, at + 3, FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM or Gravity.END).apply { bottomMargin = bottom })
            }
            // Each on the panel's side ([apply] keeps it there).
            for (v in listOfNotNull(panel, handle, closeTab, openTab)) setSide(v)
            // Laid out again at the root's next size: turned on mid-rotation (sideways after upright), the root still has
            // the old width here, and a width remembered from an earlier time on would skip the relayout that fixes it.
            lastRootWidth = 0
            root.addOnLayoutChangeListener(relayout)
        } else {
            root.removeOnLayoutChangeListener(relayout)
            for (v in listOfNotNull(outside, panel, handle, closeTab, openTab)) root.removeView(v)
            outside = null
            panel = null
            handle = null
            closeTab = null
            openTab = null
            open = false
        }
        apply()
    }

    private fun tabView(content: @Composable () -> Unit) = CompanionColors.track(ComposeView(context)).apply {
        setContent { CompositionLocalProvider(LocalClickSound provides clickSound, content = content) }
    }

    /** A BACK tap; false = not ours (no side panel - the second screen's companion takes it). */
    fun onBack(): Boolean {
        if (!enabled) return false
        if (book != null) {
            // The right page is always there: BACK is the companion's alone.
            back.back()
            return true
        }
        when {
            !open -> show()
            back.back() -> Unit
            isWindow || !isDocked -> hide()
        }
        return true
    }

    /**
     * One of the game's buttons while the window is open (a press, or a held direction repeating): B is BACK, START
     * closes it, the rest go to the companion ([CompanionKeys]: L / R step tabs).
     */
    fun menuKey(key: MenuKey, repeat: Boolean = false) {
        if (!windowOpen) return
        when (key) {
            MenuKey.B -> if (!repeat) onBack()
            MenuKey.START -> if (!repeat) hide()
            else -> keys.key(key, repeat)
        }
    }

    /** The left stick while the window is open, for a screen that steers with it ([CompanionKeys.stick]). */
    fun menuStick(x: Float, y: Float): Boolean = windowOpen && keys.stick(x, y)

    /** Closes the window (a battle pick, FLY: the game's to see); the side panel stays. */
    fun closeWindow() {
        if (windowOpen) hide()
    }

    /** SETTINGS > COMPANION OPENS AS or PANEL LOOK, at once ([opensNow]'s; the companion asking stays open, as a window
     * it was or as a panel it becomes). */
    fun refreshOpens() {
        val (o, g) = opensNow()
        if (opens.value == o && glass.value == g) return
        val wasWindow = isWindow
        if (open && wasWindow != (!o.side || fullScreen.value) && book == null) {
            // Window to panel or back while open: closed first (its buttons, its margins), then opened the new way.
            hide()
            opens.value = o
            glass.value = g
            for (v in listOfNotNull(panel, handle, closeTab, openTab)) { v.animate().cancel(); setSide(v) }
            apply()
            show()
            return
        }
        opens.value = o
        glass.value = g
        for (v in listOfNotNull(panel, handle, closeTab, openTab)) setSide(v)
        apply()
    }

    /**
     * A touch on the game (or its HUD) while the panel is open and unlocked: closes it, and the touch goes on to what's
     * under it - a HUD item (the map, a party member...) opens right after. Not with the touch controls showing - its
     * buttons are how the game is played then.
     */
    private fun catchOutside(e: android.view.MotionEvent): Boolean {
        // The panel's own empty spots (nothing to tap there) let the touch through to here: inside it, it stays open.
        val onPanel = panel?.let { if (left) e.x <= it.right + it.translationX else e.x >= it.left + it.translationX } == true
        if (!onPanel && touchControls.visibility != View.VISIBLE && e.actionMasked == android.view.MotionEvent.ACTION_DOWN) hide()
        return false
    }

    /** A D-pad direction or A that nothing in the window's companion took: to Compose's focus in its view
     * ([sendFocusKey]). */
    private fun focusKey(key: MenuKey, repeat: Boolean, start: () -> Unit): Boolean {
        val view = panel ?: return false
        return sendFocusKey(view, key, repeat, start)
    }

    /** Opens it (the FIELD HUD's button). */
    fun openPanel() = show()

    /** Closes the panel, a side panel locked open too (a 3DS game's COMPANION hotkey: in and out). */
    fun closePanel() = hide()

    private fun show() {
        if (open) return
        // COMPANION OPENS AS as it is now (the AUTO layout's pick can change once the game is known).
        opensNow().let { (o, g) -> opens.value = o; glass.value = g }
        for (v in listOfNotNull(panel, handle, closeTab, openTab)) setSide(v)
        open = true
        apply()
        if (isWindow) {
            panel?.let { v ->
                // Out of touch mode at once: the first D-pad press moves the cursor (Android would eat it to leave
                // touch mode), and the rows can take the focus.
                v.requestFocusFromTouch()
                v.alpha = 0f
                v.animate().alpha(1f).setDuration(FADE_MS).setUpdateListener { punchThrough() }.withEndAction(null).start()
            }
            return
        }
        if (takesButtons) panel?.requestFocusFromTouch()
        val w = if (left) -panelWidth.toFloat() else panelWidth.toFloat()
        for (v in listOfNotNull(panel, handle, closeTab)) {
            v.translationX = w
            v.animate().translationX(0f).setDuration(SLIDE_MS).setUpdateListener { punchThrough() }.withEndAction(null).start()
        }
    }

    private fun hide() {
        if (!open || book != null) return
        open = false
        if (isWindow) {
            // The buttons are the game's again now; the window fades out over it. Its focus goes: the next opening
            // starts from the cursor, and nothing in it stays lit.
            syncWindow()
            panel?.findFocus()?.clearFocus()
            panel?.animate()?.alpha(0f)?.setDuration(FADE_MS)?.setUpdateListener { punchThrough() }
                ?.withEndAction { if (!open) apply() }?.start()
            return
        }
        // The game and the touch controls take the whole screen (and the buttons) back now; the panel slides out over them.
        syncWindow()
        panel?.findFocus()?.clearFocus()
        outside?.visibility = View.GONE
        if (gameMarginSet) setSideMargin(game, 0)
        gameMarginSet = false
        setSideMargin(touchControls, 0)
        val w = (panelWidth.toFloat() + (handle?.width ?: 0)) * if (left) -1 else 1
        for (v in listOfNotNull(panel, handle, closeTab)) {
            v.animate().translationX(w).setDuration(SLIDE_MS).setUpdateListener { punchThrough() }
                .withEndAction { if (!open) apply() }.start()
        }
    }

    /**
     * The game is a SurfaceView: the window leaves a hole over it, minus the
     * views drawn on top - measured where they were at the last layout. A
     * translation alone doesn't lay out again, so a sliding panel (and its tab)
     * stayed hidden over the game where it hadn't been yet.
     */
    private fun punchThrough() {
        panel?.let { root.requestTransparentRegion(it) }
    }

    private fun toggleDock() {
        docked.value = !docked.value
        prefs.sidePanelDocked = docked.value
        // Locked: the game gets its buttons back (the panel stays, for touch); unlocked: the panel takes them again.
        if (docked.value) panel?.findFocus()?.clearFocus() else if (open) panel?.requestFocusFromTouch()
        apply()
    }

    /** Tells [onWindow] when the companion takes the game's buttons ([takesButtons]) or gives them back. */
    private fun syncWindow() {
        val up = enabled && open && takesButtons
        if (up == windowOpen) return
        windowOpen = up
        onWindow(up)
    }

    /** The screen's height (its short side) in inches, from the root's size (the whole screen: the game is full screen)
     * and its dpi. */
    private fun screenHeightInches(): Float {
        val dm = context.resources.displayMetrics
        return minOf(rootWidth / dm.xdpi, rootHeight / dm.ydpi)
    }

    /** The game's picture (240 x 160, a Game Boy's 160 x 144) when it fits its area, so a solid side panel can leave it a
     * whole-number scale, centred in what's left (as the desktop's layout); null when it fills (STRETCH, WIDE) or for a
     * DS game. */
    var frameNow: () -> Pair<Int, Int>? = { null }

    /** Lays everything out for the current state. */
    private fun apply() {
        syncWindow()
        compactText.value = isWindow && screenHeightInches() >= COMPACT_TEXT_INCHES
        val w = panelWidth
        val shown = enabled && open
        val win = isWindow
        // The window: the panel's view is the whole screen (its dim), the companion drawn in the middle, no tabs.
        val side = shown && !win
        val tabs = side && book == null
        // A solid side panel moves the game aside: the wings go first ([onSide]), and come back once it has closed.
        val solid = side && !glassPanel
        if (solid && !sideTold) { sideTold = true; onSide(true) }
        outside?.visibility = if (side && !isDocked) View.VISIBLE else View.GONE
        panel?.apply {
            visibility = if (shown) View.VISIBLE else View.GONE
            translationX = 0f
            translationY = 0f
            alpha = 1f
            layoutParams = layoutParams.apply { width = if (win) FrameLayout.LayoutParams.MATCH_PARENT else w }
        }
        handle?.apply {
            visibility = if (tabs) View.VISIBLE else View.GONE
            translationX = 0f
            setSideMargin(this, w)
        }
        closeTab?.apply {
            visibility = if (tabs) View.VISIBLE else View.GONE
            translationX = 0f
            alpha = if (docked.value) LOCKED_TAB_ALPHA else 1f
            setSideMargin(this, w)
        }
        closed.value = enabled && !open
        openTab?.apply {
            visibility = if (enabled && !open && !tabInHud && openTabShown && book == null) View.VISIBLE else View.GONE
            alpha = if (docked.value && !win) LOCKED_TAB_ALPHA else 1f
        }
        // Book mode: the game's page ends at the hinge, not at the companion's edge.
        val gameEdge = book?.let { (rootWidth - it.first).coerceAtLeast(0) } ?: w
        // The game's margins are CompanionWings' in the views with wings, which step aside for a solid panel (onSide):
        // only an open solid panel's (or putting it back) here. GLASS leaves the game where it is.
        val gameMargin = if (side && (book != null || !glassPanel)) gameEdge else 0
        // The largest whole scale in what the panel leaves, the rest split either side of the game.
        val slack = if (gameMargin > 0 && book == null) frameNow()?.let { (fw, fh) ->
            val area = rootWidth - gameMargin
            val n = CompanionViewLayout.fitScale(area, rootHeight, fw, fh)
            ((area - fw * n) / 2).coerceAtLeast(0)
        } ?: 0 else 0
        if (gameMargin > 0 || gameMarginSet) {
            setSideMargin(game, gameMargin + slack, slack)
            gameMarginSet = gameMargin > 0
        }
        setSideMargin(touchControls, if (side) gameEdge else 0)
        if (!solid && sideTold) { sideTold = false; onSide(false) }
    }

    /** [v]'s margin on the panel's side ([left] or right), the other side's [other]. */
    private fun setSideMargin(v: View, margin: Int, other: Int = 0) {
        val lp = v.layoutParams as FrameLayout.LayoutParams
        val l = if (left) margin else other
        val r = if (left) other else margin
        if (lp.leftMargin == l && lp.rightMargin == r) return
        lp.leftMargin = l
        lp.rightMargin = r
        v.layoutParams = lp
    }

    /** The panel, its handle and tabs on the panel's side of the screen. */
    private fun setSide(v: View) {
        val lp = v.layoutParams as? FrameLayout.LayoutParams ?: return
        val g = (lp.gravity and Gravity.VERTICAL_GRAVITY_MASK) or (if (left) Gravity.START else Gravity.END)
        if (lp.gravity == g) return
        lp.gravity = g
        v.layoutParams = lp
    }

    // --- resizing by the tab -------------------------------------------------

    private var dragStartWidth = 0

    private fun onDragStart() {
        dragStartWidth = panelWidth
    }

    private fun onDrag(dx: Float) {
        if (book != null) return
        fraction = ((dragStartWidth + if (left) dx else -dx) / rootWidth).coerceIn(MIN_FRACTION, MAX_FRACTION)
        apply()
    }

    private fun onDragEnd() {
        if (book != null) return
        // A game area within a few pixels of a whole-number scale snaps to it (half a 1080p
        // screen is exactly 4x already).
        val area = rootWidth - panelWidth
        val n = (area / GBA_W.toFloat()).roundToInt()
        if (n >= 1 && GBA_H * n <= rootHeight && abs(GBA_W * n - area) <= SNAP_PX) {
            fraction = ((rootWidth - GBA_W * n).toFloat() / rootWidth).coerceIn(MIN_FRACTION, MAX_FRACTION)
        }
        prefs.sidePanelWidth = fraction
        apply()
    }

    private companion object {
        const val MIN_FRACTION = 0.3f
        const val MAX_FRACTION = 0.75f
        const val HANDLE_TOP_DP = 12
        const val TAB_MARGIN_DP = 12
        /** The open / close tabs while the panel is locked: there, but out of the way. */
        const val LOCKED_TAB_ALPHA = 0.35f
        const val SLIDE_MS = 160L
        const val FADE_MS = 120L
        const val GBA_W = 240
        const val GBA_H = 160
        const val SNAP_PX = 48
    }
}

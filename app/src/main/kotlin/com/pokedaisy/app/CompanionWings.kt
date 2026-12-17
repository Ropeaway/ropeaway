package com.pokedaisy.app

import android.animation.Animator
import android.animation.AnimatorListenerAdapter
import android.animation.ValueAnimator
import android.view.View
import android.view.animation.LinearInterpolator
import android.widget.FrameLayout
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.mutableStateOf
import androidx.compose.ui.platform.ComposeView
import com.pokedaisy.app.companion.CompanionView
import com.pokedaisy.app.companion.CompanionViewLayout
import com.pokedaisy.app.companion.ViewPlacement
import com.pokedaisy.app.companion.ViewRect
import com.pokedaisy.app.companion.ViewState
import com.pokedaisy.app.companion.ui.LocalClickSound
import com.pokedaisy.app.companion.ui.WingPane

/**
 * The wings on one screen held sideways (BATTLE's BATTLE WINGS in a battle, OVERWORLD's WINGS off one): the game at a
 * whole-number scale in the middle ([CompanionViewLayout], the desktop's view_layout.c), the party in the left wing, the
 * battle or the map in the right one, and a line of facts above and below the game where the rows there are worth it.
 * The game's view gets margins for its place ([GameStageLayout] fits it there); a change of layout (a battle starting)
 * eases over [CompanionViewLayout.ANIMATION_MS], as on the desktop.
 *
 * Off ([active] false: two screens, a phone upright, a fold, a DS game, a SKIN, a solid side panel open) or in a view
 * with no wings, it leaves the game's margins alone, so [SidePanel]'s panel keeps its own. Where the companion opens is
 * [SidePanel]'s (COMPANION OPENS AS).
 */
class CompanionWings(
    private val root: FrameLayout,
    private val game: View,
    /** The wings go right above this view (the game, under the HUD and the touch controls). */
    private val above: View,
    private val clickSound: () -> Unit,
    /** A wing's content: the companion's panes ([com.pokedaisy.app.companion.ui.CompanionWingPane]). */
    private val pane: @Composable (WingPane) -> Unit,
) {
    /** Whether the FIELD HUD may show over the game, told on every change ([CompanionViewLayout.hudAllowed]). */
    var onHud: (Boolean) -> Unit = {}
    private val context get() = root.context

    /** One screen held sideways, a GBA or Game Boy game, no fold or SKIN in charge of the game's place. */
    var active = false
        set(v) {
            if (field == v) return
            field = v
            apply(animate = false)
        }

    private var view = CompanionView.DEFAULT
    private var battle = false
    private var companionOpen = false
    private var stretch = false
    private var wingRoom = com.pokedaisy.app.companion.WingRoom.AUTO
    private var overworld: com.pokedaisy.app.companion.Overworld? = null
    private var battleLook: com.pokedaisy.app.companion.Battle? = null
    private var frameW = 240
    private var frameH = 160

    private val views = HashMap<WingPane, View>()
    private var shown: ViewPlacement? = null
    /** The strip under the game is up (it shows the money, badges and time, so OVERWORLD's wings leave them out). */
    val barUnder = mutableStateOf(false)
    private var target: ViewPlacement? = null
    /** The layout last worked out, wings or none (null: off): where a change of layout eases from. */
    private var laid: ViewPlacement? = null
    private var animator: ValueAnimator? = null
    /** The game's margins are ours (set for a layout with wings): they go back to 0 when the wings go. */
    private var ownMargins = false
    private var lastW = 0
    private var lastH = 0

    private val relayout = View.OnLayoutChangeListener { _, l, t, r, b, _, _, _, _ ->
        if (r - l != lastW || b - t != lastH) root.post { apply(animate = false) }
    }

    init {
        root.addOnLayoutChangeListener(relayout)
    }

    /** What the layout depends on; [animate] eases into the new one. */
    fun update(
        view: CompanionView, battle: Boolean, companionOpen: Boolean, frameW: Int, frameH: Int,
        stretch: Boolean, wingRoom: com.pokedaisy.app.companion.WingRoom,
        overworld: com.pokedaisy.app.companion.Overworld? = null, animate: Boolean = true,
        battleLook: com.pokedaisy.app.companion.Battle? = null,
    ) {
        if (view == this.view && battle == this.battle && companionOpen == this.companionOpen && frameW == this.frameW &&
            frameH == this.frameH && stretch == this.stretch && wingRoom == this.wingRoom && overworld == this.overworld &&
            battleLook == this.battleLook) return
        this.overworld = overworld
        this.battleLook = battleLook
        this.view = view
        this.battle = battle
        this.companionOpen = companionOpen
        this.frameW = frameW
        this.frameH = frameH
        this.stretch = stretch
        this.wingRoom = wingRoom
        apply(animate)
    }

    /** The layout for the screen as it is now (null: off, or no room yet). */
    private fun placement(open: Boolean = companionOpen): ViewPlacement? {
        if (!active) return null
        val w = root.width
        val h = root.height
        if (w <= 0 || h <= 0) return null
        return CompanionViewLayout.layout(view, ViewState(w, h, frameW, frameH, open, battle, wingRoom = wingRoom, stretch = stretch, overworld = overworld, battleLook = battleLook))
    }

    /** The FIELD HUD may show over the game: false while the wings are up (they show the party already). */
    private var hud = true
        set(v) {
            if (field == v) return
            field = v
            onHud(v)
        }

    private fun apply(animate: Boolean) {
        val sameSize = root.width == lastW && root.height == lastH
        lastW = root.width
        lastH = root.height
        val now = placement()
        val to = now?.takeIf { it.hasWings }
        // Where the screen is now: the wings shown (part way, mid-ease), or the layout without them.
        val from = shown ?: laid.takeIf { sameSize }
        laid = now
        target = to
        hud = CompanionViewLayout.hudAllowed(to)
        animator?.cancel()
        animator = null
        val ease = if (animate) CompanionViewLayout.easeBetween(from, now) else null
        if (ease == null) {
            if (to == null) clear() else show(to)
            return
        }
        animator = ValueAnimator.ofInt(0, 1000).apply {
            duration = CompanionViewLayout.ANIMATION_MS.toLong()
            interpolator = LinearInterpolator() // the layout's own ease (smoothstep)
            addUpdateListener { show(CompanionViewLayout.lerp(ease.first, ease.second, it.animatedValue as Int)) }
            // Wings going: once they have shrunk away, the game's place is the stage's own again.
            if (to == null) addListener(object : AnimatorListenerAdapter() {
                private var cancelled = false
                override fun onAnimationCancel(animation: Animator) { cancelled = true }
                override fun onAnimationEnd(animation: Animator) { if (!cancelled) clear() }
            })
            start()
        }
    }

    /** No wings: their views gone, the game's margins back to the stage's. */
    private fun clear() {
        shown = null
        barUnder.value = false
        for (v in views.values) v.visibility = View.GONE
        if (ownMargins) {
            ownMargins = false
            setMargins(ViewRect.NONE, 0, 0)
        }
    }

    private fun show(p: ViewPlacement) {
        shown = p
        barUnder.value = !p.bottom.empty
        ownMargins = true
        setMargins(p.game, root.width, root.height)
        place(WingPane.LEFT, p.left)
        place(WingPane.RIGHT, p.right)
        place(WingPane.TOP, p.top)
        place(WingPane.BOTTOM, p.bottom)
    }

    private fun place(which: WingPane, r: ViewRect) {
        if (r.empty) {
            views[which]?.visibility = View.GONE
            return
        }
        val v = views.getOrPut(which) {
            CompanionColors.track(ComposeView(context)).apply {
                setContent { CompositionLocalProvider(LocalClickSound provides clickSound) { pane(which) } }
            }.also { root.addView(it, root.indexOfChild(above) + 1, FrameLayout.LayoutParams(0, 0)) }
        }
        v.visibility = View.VISIBLE
        val lp = v.layoutParams as FrameLayout.LayoutParams
        if (lp.leftMargin == r.x && lp.topMargin == r.y && lp.width == r.w && lp.height == r.h) return
        lp.leftMargin = r.x
        lp.topMargin = r.y
        lp.width = r.w
        lp.height = r.h
        v.layoutParams = lp
    }

    /** The game's view in [g] of a [w] x [h] screen (NONE: the whole screen again). */
    private fun setMargins(g: ViewRect, w: Int, h: Int) {
        val lp = game.layoutParams as FrameLayout.LayoutParams
        val l = if (g.empty) 0 else g.x
        val t = if (g.empty) 0 else g.y
        val r = if (g.empty) 0 else (w - g.right).coerceAtLeast(0)
        val b = if (g.empty) 0 else (h - g.bottom).coerceAtLeast(0)
        if (lp.leftMargin == l && lp.topMargin == t && lp.rightMargin == r && lp.bottomMargin == b) return
        lp.setMargins(l, t, r, b)
        game.layoutParams = lp
    }
}

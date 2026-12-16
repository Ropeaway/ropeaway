package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.i18n.tk

/**
 * SETTINGS > COMPANION VIEW ([com.pokedaisy.app.Prefs.companionView]): where the game, the companion and the panels
 * beside the game go on one screen held sideways - the desktop's seven views (linux/view_layout.h), with the same ids
 * (never renumber them). [CompanionViewLayout] places them, in screen pixels.
 */
enum class CompanionView(val id: Int, val label: String, val subtitle: String) {
    /** Walking: the game fills the screen; a battle: the party and the battle in wings beside it; the companion a window. */
    BATTLE_WINGS(0, tk("BATTLE WINGS"), tk("Party and battle beside the game in a battle")),
    /** The companion as a window in the middle, over the dimmed game. */
    WINDOW(1, tk("WINDOW"), tk("The companion in a window over the game")),
    /** The companion slides in from the right; locked, it keeps the game beside it. */
    SIDE_PANEL(2, tk("SIDE PANEL"), tk("The companion slides in from the right")),
    /** The party on the left, the map (a battle in one) on the right, all the time. */
    WINGS(3, tk("WINGS"), tk("Party and map beside the game, all the time")),
    /** The companion slides up over the bottom of the game, see-through. */
    GLASS_DRAWER(4, tk("GLASS DRAWER"), tk("A see-through sheet over the bottom of the game")),
    /** Open: the game two sizes smaller, the companion beside it and the party on its other side. */
    STEP_BACK(5, tk("STEP BACK"), tk("The game steps back, the companion around it")),
    /** The game always fills the screen; a battle gets the look's cards over its edges. */
    FULL_SCREEN(6, tk("FULL SCREEN"), tk("The game full screen, battle cards in a battle")),
    ;

    /** The companion opens as the window in the middle of the screen. */
    val opensAsWindow get() = this == BATTLE_WINGS || this == WINDOW || this == WINGS || this == FULL_SCREEN

    /** The next view, in the settings' order (the DISPLAY LAYOUT hotkey). */
    fun next(): CompanionView = entries[(ordinal + 1) % entries.size]

    companion object {
        /** What a player had before there was one COMPANION VIEW: WINDOW by default. */
        val DEFAULT = WINDOW

        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: DEFAULT

        /** The old two switches (companion_window, companion_full_screen) as one view. */
        fun fromLegacy(window: Boolean, fullScreen: Boolean) = when {
            fullScreen -> FULL_SCREEN
            window -> WINDOW
            else -> SIDE_PANEL
        }
    }
}

/** SETTINGS > WING ROOM ([com.pokedaisy.app.Prefs.wingRoom]): how wide the wings are against how large the game is. */
enum class WingRoom(val id: Int, val label: String) {
    GAME_FIRST(0, tk("GAME FIRST")),
    BALANCED(1, tk("BALANCED")),
    WINGS_FIRST(2, tk("WINGS FIRST")),
    AUTO(3, tk("AUTO")),
    ;

    fun next(): WingRoom = entries[(ordinal + 1) % entries.size]

    companion object {
        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: AUTO
    }
}

/** A rectangle in screen pixels ([w] = 0 or [h] = 0: none). */
data class ViewRect(val x: Int, val y: Int, val w: Int, val h: Int) {
    val right get() = x + w
    val bottom get() = y + h
    val empty get() = w <= 0 || h <= 0

    companion object {
        val NONE = ViewRect(0, 0, 0, 0)

        fun of(x: Int, y: Int, w: Int, h: Int) = ViewRect(x, y, w.coerceAtLeast(0), h.coerceAtLeast(0))
    }
}

/** What the screen knows this frame (the desktop's struct view_state). */
data class ViewState(
    val screenW: Int,
    val screenH: Int,
    /** The game's own picture: 240 x 160 (GBA), 160 x 144 (Game Boy). */
    val frameW: Int = 240,
    val frameH: Int = 160,
    /** The companion is open (it has the buttons). */
    val companionOpen: Boolean = false,
    val battle: Boolean = false,
    /** SIDE PANEL: the panel locked beside the game. */
    val panelLocked: Boolean = false,
    val wingRoom: WingRoom = WingRoom.GAME_FIRST,
    /** STRETCH (ASPECT > STRETCH): the game may lose its shape by up to [CompanionViewLayout.STRETCH_PERCENT]. */
    val stretch: Boolean = false,
    /** FULL SCREEN: the battle cards put away. */
    val cardsHidden: Boolean = false,
)

/** Where everything goes (the desktop's struct view_layout). */
data class ViewPlacement(
    /** The game's own picture. */
    val game: ViewRect = ViewRect.NONE,
    /** Its whole-number scale. */
    val scale: Int = 1,
    /** EXPAND (WIDE) may fill the screen around it. */
    val expand: Boolean = false,
    /** The FIELD HUD may show. */
    val hud: Boolean = false,
    /** The game is dimmed (a window over it). */
    val dim: Boolean = false,
    /** The wings: the party, and the battle or the map. */
    val left: ViewRect = ViewRect.NONE,
    val right: ViewRect = ViewRect.NONE,
    /** The info strips above and below the game. */
    val top: ViewRect = ViewRect.NONE,
    val bottom: ViewRect = ViewRect.NONE,
    /** The open companion's own place (none: a window, or STEP BACK's right wing). */
    val companion: ViewRect = ViewRect.NONE,
    /** Drawn see-through (GLASS DRAWER). */
    val companionGlass: Boolean = false,
    /** Comes in from its edge (SIDE PANEL from the right, GLASS DRAWER from the bottom). */
    val companionSlides: Boolean = false,
    /** FULL SCREEN: the battle cards show. */
    val cards: Boolean = false,
) {
    /** Any wing or strip on screen. */
    val hasWings get() = !left.empty || !right.empty || !top.empty || !bottom.empty

    /** Where the open companion goes: its own rectangle, or STEP BACK's right wing. */
    val companionPlace get() = if (!companion.empty) companion else right
}

/**
 * The desktop's linux/view_layout.c, line for line: pure arithmetic, tested by CompanionViewLayoutTest as
 * test_view_layout.c tests the C. The game always sits at a whole-number scale (STRETCH: up to 5% off its shape) and
 * stays centred, except in SIDE PANEL locked.
 */
object CompanionViewLayout {
    /** The share of the width each wing keeps at least (BATTLE WINGS, WINGS), WING ROOM's GAME FIRST. */
    const val WING_MIN_PERCENT = 12
    /** AUTO: WINGS FIRST when the game it leaves still fills this much of the screen's height. */
    const val WING_ROOM_AUTO_PERCENT = 80
    const val STRETCH_PERCENT = 5
    /** Strips go above and below the game only with this share of the height free each side... */
    const val STRIP_MIN_PERCENT = 8
    /** ...or this much room, whichever is less. */
    const val STRIP_MIN_PX = 48
    /** GLASS DRAWER's sheet: this share of the screen's height, from the bottom. */
    const val DRAWER_PERCENT = 46
    /** How long a change of layout eases, ms. */
    const val ANIMATION_MS = 400

    /** The largest whole scale for a [frameW] x [frameH] game in [w] x [h]; at least 1. */
    fun fitScale(w: Int, h: Int, frameW: Int, frameH: Int): Int {
        if (frameW <= 0 || frameH <= 0) return 1
        return minOf(w / frameW, h / frameH).coerceAtLeast(1)
    }

    /** The largest whole scale leaving at least [minPercent] of the width free each side. */
    fun wingScale(screenW: Int, screenH: Int, frameW: Int, frameH: Int, minPercent: Int): Int {
        val room = screenW - 2 * ((screenW * minPercent + 99) / 100)
        return fitScale(room, screenH, frameW, frameH)
    }

    /** Each wing's least share of the width, per mille: GAME FIRST the old 12%, BALANCED ~240 px of 1920, WINGS FIRST ~320. */
    fun wingRoomPermille(room: WingRoom) = when (room) {
        WingRoom.WINGS_FIRST -> 167
        WingRoom.BALANCED -> 125
        else -> WING_MIN_PERCENT * 10
    }

    private fun wingMin(sw: Int, room: WingRoom) = (sw * wingRoomPermille(room) + 999) / 1000

    /** AUTO as what it picks for this screen and game: WINGS FIRST when the game still fills 80% of the height. */
    fun wingRoomPick(room: WingRoom, sw: Int, sh: Int, fw: Int, fh: Int): WingRoom {
        if (room != WingRoom.AUTO) return room
        val scale = fitScale(sw - 2 * wingMin(sw, WingRoom.WINGS_FIRST), sh, fw, fh)
        return if (fh * scale * 100 >= sh * WING_ROOM_AUTO_PERCENT) WingRoom.WINGS_FIRST else WingRoom.BALANCED
    }

    /**
     * The FIELD HUD with the wings at [p] (null: no wings, the game's place left alone): as the desktop's view_layout
     * says, never while wings are up (the party would be both in a wing and over the game).
     */
    fun hudAllowed(p: ViewPlacement?): Boolean = p == null || p.hud

    /**
     * The two layouts to ease between when [before] becomes [after], as the desktop eases them: wings coming (a battle
     * in BATTLE WINGS, STEP BACK opening) grow out of the layout without them, wings going shrink back into it. Null:
     * nothing to ease (the wings off on either side, no wings on either side, or no change).
     */
    fun easeBetween(before: ViewPlacement?, after: ViewPlacement?): Pair<ViewPlacement, ViewPlacement>? {
        if (before == null || after == null || before == after) return null
        if (!before.hasWings && !after.hasWings) return null
        return before to after
    }

    /** The layout of [view] for [s]. */
    fun layout(view: CompanionView, s: ViewState): ViewPlacement {
        val sw = s.screenW
        val sh = s.screenH
        return when (view) {
            CompanionView.BATTLE_WINGS -> (if (s.battle) wings(s) else full(s)).let { if (s.companionOpen) windowOver(it, s) else it }
            CompanionView.WINDOW -> full(s).let { if (s.companionOpen) windowOver(it, s) else it }
            CompanionView.SIDE_PANEL -> if (s.panelLocked) {
                // The game in the left half, the panel keeping the right half.
                val half = sw / 2
                placeGame(ViewPlacement(), fitScale(half, sh, s.frameW, s.frameH), 0, 0, half, sh, s.frameW, s.frameH)
                    .copy(companion = ViewRect.of(half, 0, sw - half, sh), companionSlides = true)
            } else {
                full(s).let {
                    if (s.companionOpen) it.copy(companion = ViewRect.of(sw / 2, 0, sw - sw / 2, sh), companionSlides = true, hud = false)
                    else it
                }
            }
            CompanionView.WINGS -> wings(s).let { if (s.companionOpen) windowOver(it, s) else it }
            CompanionView.GLASS_DRAWER -> full(s).let {
                if (!s.companionOpen) it
                else {
                    val h = sh * DRAWER_PERCENT / 100
                    it.copy(companion = ViewRect.of(0, sh - h, sw, h), companionGlass = true, companionSlides = true, hud = false)
                }
            }
            CompanionView.STEP_BACK -> if (!s.companionOpen) full(s) else {
                val scale = (fitScale(sw, sh, s.frameW, s.frameH) - 2).coerceAtLeast(1)
                wingsAround(placeGame(ViewPlacement(), scale, 0, 0, sw, sh, s.frameW, s.frameH), sw, sh)
            }
            // The game never moves; a battle's cards come up over its edges, the companion as a window.
            CompanionView.FULL_SCREEN -> full(s).copy(cards = s.battle && !s.companionOpen && !s.cardsHidden)
                .let { if (s.companionOpen) windowOver(it, s) else it }
        }
    }

    // STRETCH: the placed game grown, each way on its own, by up to STRETCH_PERCENT into the room it has.
    private fun stretchGame(p: ViewPlacement, x0: Int, y0: Int, w0: Int, h0: Int): ViewPlacement {
        val g = p.game
        val w = minOf(g.w * (100 + STRETCH_PERCENT) / 100, w0)
        val h = minOf(g.h * (100 + STRETCH_PERCENT) / 100, h0)
        return p.copy(game = ViewRect.of(x0 + (w0 - w) / 2, y0 + (h0 - h) / 2, w, h))
    }

    // The game at SCALE, centred in the area x0..x0+w0 by y0..y0+h0.
    private fun placeGame(p: ViewPlacement, scale: Int, x0: Int, y0: Int, w0: Int, h0: Int, fw: Int, fh: Int) =
        p.copy(scale = scale, game = ViewRect.of(x0 + (w0 - fw * scale) / 2, y0 + (h0 - fh * scale) / 2, fw * scale, fh * scale))

    // The companion as a window: about 84% of the height, 4:3, no wider than 90% of the screen. (Android draws its own
    // window, companionWindowSize; this one is the desktop's, for the layout's own sake.)
    private fun companionWindow(sw: Int, sh: Int): ViewRect {
        var h = sh * 84 / 100 / 3 * 3
        var w = h * 4 / 3
        if (w > sw * 90 / 100) {
            w = sw * 90 / 100 / 4 * 4
            h = w * 3 / 4
        }
        return ViewRect.of((sw - w) / 2, (sh - h) / 2, w, h)
    }

    // Panels in the columns beside the game, strips above and below it when the rows there are worth it.
    private fun wingsAround(p: ViewPlacement, sw: Int, sh: Int): ViewPlacement {
        val g = p.game
        val above = g.y
        val below = sh - g.y - g.h
        val min = minOf((sh * STRIP_MIN_PERCENT + 99) / 100, STRIP_MIN_PX)
        val strips = above >= min && below >= min
        return p.copy(
            left = ViewRect.of(0, 0, g.x, sh),
            right = ViewRect.of(g.x + g.w, 0, sw - g.x - g.w, sh),
            top = if (strips) ViewRect.of(g.x, 0, g.w, above) else ViewRect.NONE,
            bottom = if (strips) ViewRect.of(g.x, g.y + g.h, g.w, below) else ViewRect.NONE,
        )
    }

    private fun wings(s: ViewState): ViewPlacement {
        val pick = wingRoomPick(s.wingRoom, s.screenW, s.screenH, s.frameW, s.frameH)
        val side = wingMin(s.screenW, pick)
        val room = s.screenW - 2 * side
        var p = placeGame(ViewPlacement(), fitScale(room, s.screenH, s.frameW, s.frameH), 0, 0, s.screenW, s.screenH, s.frameW, s.frameH)
        if (s.stretch) p = stretchGame(p, side, 0, room, s.screenH)
        return wingsAround(p, s.screenW, s.screenH)
    }

    private fun full(s: ViewState): ViewPlacement {
        var p = placeGame(ViewPlacement(), fitScale(s.screenW, s.screenH, s.frameW, s.frameH), 0, 0, s.screenW, s.screenH, s.frameW, s.frameH)
        if (s.stretch) p = stretchGame(p, 0, 0, s.screenW, s.screenH)
        return p.copy(expand = true, hud = true)
    }

    private fun windowOver(p: ViewPlacement, s: ViewState) =
        p.copy(companion = companionWindow(s.screenW, s.screenH), dim = true, hud = false)

    // Smoothstep on 0..1000.
    private fun ease(t: Int): Int {
        if (t <= 0) return 0
        if (t >= 1000) return 1000
        val x = t.toLong()
        return (x * x * (3000 - 2 * x) / 1000000).toInt()
    }

    private fun mix(a: Int, b: Int, t: Int) = a + ((b - a).toLong() * t / 1000).toInt()

    /** A rectangle [t] of the way (0..1000) from [a] to [b], eased in and out; one appearing or going grows from / shrinks
     * to its own middle. */
    fun lerp(a: ViewRect, b: ViewRect, t: Int): ViewRect {
        val e = ease(t)
        val from = if (a.empty) ViewRect(b.x + b.w / 2, b.y + b.h / 2, 0, 0) else a
        val to = if (b.empty) ViewRect(from.x + from.w / 2, from.y + from.h / 2, 0, 0) else b
        return ViewRect(mix(from.x, to.x, e), mix(from.y, to.y, e), mix(from.w, to.w, e), mix(from.h, to.h, e))
    }

    /** The whole layout [t] of the way from [a] to [b] (rectangles only; the flags are [b]'s). */
    fun lerp(a: ViewPlacement, b: ViewPlacement, t: Int) = b.copy(
        game = lerp(a.game, b.game, t), left = lerp(a.left, b.left, t), right = lerp(a.right, b.right, t),
        top = lerp(a.top, b.top, t), bottom = lerp(a.bottom, b.bottom, t), companion = lerp(a.companion, b.companion, t),
    )
}

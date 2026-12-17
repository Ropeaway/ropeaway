package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.i18n.tk

/**
 * SETTINGS > COMPANION VIEW ([com.pokedaisy.app.Prefs.companionView]): what shows while you play on one screen held
 * sideways - the game alone, or the wings beside it - the desktop's views (linux/view_layout.h), with the same ids
 * (never renumber them). Where the open companion goes is COMPANION OPENS AS' ([OpensAs]). [CompanionViewLayout] places
 * them, in screen pixels.
 */
enum class CompanionView(val id: Int, val label: String, val subtitle: String, val listed: Boolean = true) {
    /** Walking: the game fills the screen; a battle: the party and the battle in wings beside it. */
    BATTLE_WINGS(0, tk("BATTLE WINGS"), tk("Party and battle beside the game in a battle")),
    /** The game alone (it was WINDOW, when the view said how the companion opened too). */
    WINDOW(1, tk("GAME ONLY"), tk("The game alone while you play")),
    /** Moved to COMPANION OPENS AS > SIDE PANEL, RIGHT ([OpensAs.move]); kept for its id, laid out as GAME ONLY. */
    SIDE_PANEL(2, tk("SIDE PANEL"), tk("The companion slides in from the right"), listed = false),
    /** The party on the left, the map (a battle in one) on the right, all the time. */
    WINGS(3, tk("WINGS"), tk("Party and map beside the game, all the time")),
    /** Moved to the side panel's GLASS look ([OpensAs.move]); kept for its id, laid out as GAME ONLY. */
    GLASS_DRAWER(4, tk("GLASS DRAWER"), tk("A see-through sheet over the bottom of the game"), listed = false),
    /** Moved to COMPANION OPENS AS > SIDE PANEL, RIGHT ([OpensAs.move]); kept for its id, laid out as GAME ONLY. */
    STEP_BACK(5, tk("STEP BACK"), tk("The game steps back, the companion around it"), listed = false),
    /** The game always fills the screen; a battle gets the look's cards over its edges. */
    FULL_SCREEN(6, tk("FULL SCREEN"), tk("The game full screen, battle cards in a battle")),
    ;

    /** The next listed view, in the settings' order (the DISPLAY LAYOUT hotkey); a moved-away view goes to GAME ONLY. */
    fun next(): CompanionView = LISTED.indexOf(this).let { if (it < 0) WINDOW else LISTED[(it + 1) % LISTED.size] }

    companion object {
        /** A view with no saved one: GAME ONLY. */
        val DEFAULT = WINDOW

        /** The views COMPANION VIEW offers, in order (the desktop's pd_views_listed). */
        val LISTED = entries.filter { it.listed }

        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: DEFAULT

        /** The old two switches (companion_window, companion_full_screen) as one view. */
        fun fromLegacy(window: Boolean, fullScreen: Boolean) = when {
            fullScreen -> FULL_SCREEN
            window -> WINDOW
            else -> SIDE_PANEL
        }
    }
}

/**
 * SETTINGS > COMPANION OPENS AS ([com.pokedaisy.app.Prefs.companionOpensAs]): where the open companion goes, in every
 * COMPANION VIEW. The desktop's ids and order (3ds/core/pd_ui.h enum pd_opens_as, [AutoOpensAs]); never renumber
 * them. No value of its own ([AUTO]) follows the AUTO layout's pick. Held upright the companion sits under the game
 * whatever this says.
 */
enum class OpensAs(val id: Int, val label: String, val subtitle: String) {
    SIDE_RIGHT(0, tk("SIDE PANEL, RIGHT"), tk("The game moves left, the companion beside it")),
    SIDE_LEFT(1, tk("SIDE PANEL, LEFT"), tk("The game moves right, the companion beside it")),
    OVERLAY(2, tk("OVERLAY"), tk("A window over the dimmed game")),
    FULL_SCREEN(3, tk("FULL SCREEN"), tk("The companion takes the whole screen")),
    SECOND_SCREEN(4, tk("SECOND SCREEN"), tk("The companion on your second screen, all the time")),
    ;

    /** A side panel: PANEL LOOK applies. */
    val side get() = this == SIDE_RIGHT || this == SIDE_LEFT

    /** A view of the old kind moved once ([move]): the view it keeps, the opening it had (null: none to move), GLASS. */
    data class Moved(val view: CompanionView, val opens: OpensAs?, val glass: Boolean)

    companion object {
        /** No value of its own: the AUTO layout picks. */
        const val AUTO = LayoutScopes.AUTO

        fun of(id: Int): OpensAs? = entries.firstOrNull { it.id == id }

        /** What the AUTO layout's pick means here: UNDER THE GAME (upright) has its own layout, a side panel sideways. */
        fun fromAuto(a: AutoOpensAs): OpensAs = of(a.id) ?: SIDE_RIGHT

        /**
         * The one-time move of a COMPANION VIEW saved before COMPANION OPENS AS (the desktop's pd_opens_move): WINDOW
         * opens as OVERLAY, SIDE PANEL and STEP BACK as SIDE PANEL, RIGHT, GLASS DRAWER as SIDE PANEL, RIGHT with the
         * GLASS look; those views become GAME ONLY. The wings and FULL SCREEN keep their view and had no opening of
         * their own (the window), so nothing moves.
         */
        fun move(view: CompanionView): Moved = when (view) {
            CompanionView.WINDOW -> Moved(CompanionView.WINDOW, OVERLAY, false)
            CompanionView.SIDE_PANEL, CompanionView.STEP_BACK -> Moved(CompanionView.WINDOW, SIDE_RIGHT, false)
            CompanionView.GLASS_DRAWER -> Moved(CompanionView.WINDOW, SIDE_RIGHT, true)
            else -> Moved(view, null, false)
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
    /** A side panel locked open: it stays beside the game with the companion closed. */
    val panelLocked: Boolean = false,
    val wingRoom: WingRoom = WingRoom.GAME_FIRST,
    /** STRETCH (ASPECT > STRETCH): the game may lose its shape by up to [CompanionViewLayout.STRETCH_PERCENT]. */
    val stretch: Boolean = false,
    /** FULL SCREEN: the battle cards put away. */
    val cardsHidden: Boolean = false,
    /** COMPANION OPENS AS in use (OVERLAY here, the window every view had before it, for the older callers). */
    val opensAs: OpensAs = OpensAs.OVERLAY,
    /** PANEL LOOK: GLASS (a side panel see-through over the game, which keeps its place). */
    val panelGlass: Boolean = false,
    /** OVERWORLD in use: what shows off a battle (null: COMPANION VIEW decides, as before). */
    val overworld: Overworld? = null,
    /** BATTLE in use: what shows in a battle (null: COMPANION VIEW decides, as fan games still do). */
    val battleLook: Battle? = null,
)

/** The edge the open companion comes in from. */
enum class ViewFrom { MIDDLE, RIGHT, LEFT, BOTTOM }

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
    /** The open companion's own place (none: on the second screen). */
    val companion: ViewRect = ViewRect.NONE,
    /** Drawn see-through (PANEL LOOK > GLASS). */
    val companionGlass: Boolean = false,
    /** Comes in from its edge ([companionFrom]): a side panel, or under the game upright. */
    val companionSlides: Boolean = false,
    val companionFrom: ViewFrom = ViewFrom.MIDDLE,
    /** COMPANION OPENS AS > SECOND SCREEN: the companion is on the other screen, all the time. */
    val companionSecond: Boolean = false,
    /** FULL SCREEN CARDS (or COMPANION VIEW's FULL SCREEN): the battle cards show. */
    val cards: Boolean = false,
) {
    /** Any wing or strip on screen. */
    val hasWings get() = !left.empty || !right.empty || !top.empty || !bottom.empty

    /** Where the open companion goes. */
    val companionPlace get() = companion
}

/**
 * The desktop's linux/view_layout.c, line for line: pure arithmetic, tested by CompanionViewLayoutTest as
 * test_view_layout.c tests the C. The game always sits at a whole-number scale (STRETCH: up to 5% off its shape) and
 * stays centred, except beside a side panel.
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
    /** A side panel's share of the width: on 16:9 and wider screens... */
    const val PANEL_PERCENT_WIDE = 42
    /** ...and on narrower ones, so the game keeps a size worth playing at. */
    const val PANEL_PERCENT = 46
    /** Held upright: the game at the top in this share of the height, the companion under it. */
    const val UNDER_GAME_PERCENT = 55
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
     * in BATTLE WINGS, a side panel opening) grow out of the layout without them, wings going shrink back into it. Null:
     * nothing to ease (the wings off on either side, no wings on either side, or no change).
     */
    fun easeBetween(before: ViewPlacement?, after: ViewPlacement?): Pair<ViewPlacement, ViewPlacement>? {
        if (before == null || after == null || before == after) return null
        if (!before.hasWings && !after.hasWings) return null
        return before to after
    }

    /** A side panel's width on a [sw] x [sh] screen (the desktop's view_panel_width). */
    fun panelWidth(sw: Int, sh: Int) = sw * (if (sw * 10 > sh * 17) PANEL_PERCENT_WIDE else PANEL_PERCENT) / 100

    /** The layout of [view] for [s], with the companion where COMPANION OPENS AS ([ViewState.opensAs]) puts it. */
    fun layout(view: CompanionView, s: ViewState): ViewPlacement {
        val upright = s.screenH > s.screenW
        // Held upright the companion sits under the game, whatever the setting says (but on the second screen).
        if (upright && s.opensAs != OpensAs.SECOND_SCREEN) {
            // No wings upright: OVERWORLD's WINGS shows the game with its details over it, BATTLE WINGS as the field.
            val shown = s.copy(
                overworld = s.overworld?.let { if (it == Overworld.WINGS) Overworld.DETAILS else it },
                battleLook = s.battleLook?.let { if (it == Battle.WINGS) Battle.SAME else it },
            )
            return if (s.companionOpen) underGame(s) else closed(CompanionView.WINDOW, shown)
        }
        val p = closed(view, s).copy(companionSecond = s.opensAs == OpensAs.SECOND_SCREEN)
        if (!s.companionOpen && !(s.opensAs.side && s.panelLocked)) return p
        val q = p.copy(cards = false)
        return when (s.opensAs) {
            OpensAs.SIDE_RIGHT, OpensAs.SIDE_LEFT -> sidePanel(q, s, s.opensAs == OpensAs.SIDE_LEFT)
            OpensAs.FULL_SCREEN -> q.copy(companion = ViewRect.of(0, 0, s.screenW, s.screenH), hud = false)
            // The game stays as it is here, not dimmed: the companion is on the other screen.
            OpensAs.SECOND_SCREEN -> q.copy(hud = false)
            OpensAs.OVERLAY -> windowOver(q, s)
        }
    }

    // What shows while the companion is closed: BATTLE's in a battle, OVERWORLD's off one, else VIEW's game, wings and
    // cards (the desktop's closed()).
    private fun closed(view: CompanionView, s: ViewState): ViewPlacement {
        val bt = s.battleLook
        if (bt != null && s.battle) return when (bt) {
            Battle.WINGS -> wings(s)
            // The game never moves; four cards come up over it, each in its place.
            Battle.CARDS -> full(s).copy(cards = !s.cardsHidden)
            // SAME AS OVERWORLD: the battle looks like the field.
            Battle.SAME -> closed(view, s.copy(battle = false))
        }
        val ow = s.overworld
        if (ow != null && !s.battle) return (if (ow == Overworld.WINGS) wings(s) else full(s)).copy(hud = ow.hud)
        return closedView(view, s)
    }

    private fun closedView(view: CompanionView, s: ViewState): ViewPlacement = when (view) {
        CompanionView.BATTLE_WINGS -> if (s.battle) wings(s) else full(s)
        CompanionView.WINGS -> wings(s)
        // The game never moves; a battle's cards come up over its edges.
        CompanionView.FULL_SCREEN -> full(s).copy(cards = s.battle && !s.cardsHidden)
        else -> full(s) // GAME ONLY, and the views moved to COMPANION OPENS AS
    }

    // A side panel on the right (or the left): the game at the largest whole size in what it leaves, nothing over it;
    // with the GLASS look the game keeps its place and the panel is see-through over it.
    private fun sidePanel(p: ViewPlacement, s: ViewState, left: Boolean): ViewPlacement {
        val sw = s.screenW
        val sh = s.screenH
        val pw = panelWidth(sw, sh)
        val base = if (s.panelGlass) p.copy(companionGlass = true)
        else placeGame(ViewPlacement(), fitScale(sw - pw, sh, s.frameW, s.frameH), if (left) pw else 0, 0, sw - pw, sh, s.frameW, s.frameH)
        return base.copy(
            companion = ViewRect.of(if (left) 0 else sw - pw, 0, pw, sh), companionSlides = true,
            companionFrom = if (left) ViewFrom.LEFT else ViewFrom.RIGHT, hud = false, cards = false,
        )
    }

    // Held upright: the game at the top, as big as fits in UNDER_GAME_PERCENT of the height, the companion under it.
    private fun underGame(s: ViewState): ViewPlacement {
        val scale = fitScale(s.screenW, s.screenH * UNDER_GAME_PERCENT / 100, s.frameW, s.frameH)
        val gh = s.frameH * scale
        return placeGame(ViewPlacement(), scale, 0, 0, s.screenW, gh, s.frameW, s.frameH).copy(
            companion = ViewRect.of(0, gh, s.screenW, s.screenH - gh), companionSlides = true, companionFrom = ViewFrom.BOTTOM,
        )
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

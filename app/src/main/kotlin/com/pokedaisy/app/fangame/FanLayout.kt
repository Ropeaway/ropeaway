package com.pokedaisy.app.fangame

import java.io.File

/**
 * FAN GAMES' views on Android, the desktop's (linux/pc_game.c pc_layout_for and pc_full_layout, linux/pc_wings.c):
 * where the mkxp-z player's picture goes on the screen and whether the wings beside it show. Pure layout math, no
 * Android, so the unit tests run it as is (FanLayoutTest). MkxpCompanion moves the player's surface to [FanPlace.game]
 * and draws the wings in what's left.
 */
enum class FanView(val key: String) {
    /** The game between two wings all the time: the party on the left, the battle's foes or the map's facts right. */
    WINGS("wings"),

    /** The game fills the screen on the map; a battle (or a scene other than the map) goes back between the wings. */
    FULL_SCREEN("full"),

    /** The game fills the screen, the companion only in its panel (the view before the wings came). */
    PANEL("panel");

    /** The DISPLAY LAYOUT hotkey's next view. */
    fun next(): FanView = entries[(ordinal + 1) % entries.size]

    companion object {
        /** WINGS, as the desktop's default. */
        val DEFAULT = WINGS

        fun of(key: String?): FanView = entries.firstOrNull { it.key == key?.trim() } ?: DEFAULT
    }
}

/** A rectangle in screen pixels. */
data class FanRect(val x: Int, val y: Int, val w: Int, val h: Int) {
    val right: Int get() = x + w
}

/** Where the game's picture goes ([game]), and each wing's width when the wings show ([wing] 0: no wings). */
data class FanPlace(val game: FanRect, val wing: Int) {
    val wings: Boolean get() = wing > 0
}

object FanLayout {
    /** Most Essentials games draw 512 x 384. */
    const val GAME_W = 512
    const val GAME_H = 384

    /** A wing is never narrower than this share of the screen's height (the desktop's BALANCED: a fifth). */
    private const val WING_MIN_PCT = 20

    /** Nor narrower than this, in pixels: a party card needs the room. */
    private const val WING_MIN_PX = 160

    /**
     * WINGS on an [ow] x [oh] screen for a game drawing [bw] x [bh]: as tall as the screen when that leaves each wing
     * a fifth of the screen's height (a phone held sideways: 2400 x 1080 gives a 1440 x 1080 game and 480 pixel
     * wings), else the desktop's BALANCED rule, the largest size in quarter steps of the game's own that leaves the
     * wings that much and a bar a twentieth of the height above and below (1920 x 1200: 1408 x 1056, 256 pixel wings).
     * A screen too narrow for either (one held upright) gets the game full width and no wings.
     */
    fun wings(ow: Int, oh: Int, bw: Int = GAME_W, bh: Int = GAME_H): FanPlace {
        if (ow <= 0 || oh <= 0) return FanPlace(FanRect(0, 0, maxOf(ow, 0), maxOf(oh, 0)), 0)
        val (gw0, gh0) = if (bw > 0 && bh > 0) bw to bh else GAME_W to GAME_H
        val wingMin = maxOf(oh * WING_MIN_PCT / 100, WING_MIN_PX)
        // GAME FIRST: the full height.
        val tallW = (oh.toLong() * gw0 / gh0).toInt()
        if ((ow - tallW) / 2 >= wingMin) return centred(ow, oh, tallW, oh)
        // BALANCED: q quarters of the game's own size, 10x down to 1x.
        val barMin = oh * 5 / 100
        for (q in 40 downTo 4) {
            val w = gw0 * q / 4
            val h = gh0 * q / 4
            if ((ow - w) / 2 >= wingMin && (oh - h) / 2 >= barMin) return centred(ow, oh, w, h)
        }
        return full(ow, oh)
    }

    /** The game alone on the whole screen (the player letterboxes its picture inside), no wings. */
    fun full(ow: Int, oh: Int): FanPlace =
        FanPlace(FanRect(0, 0, maxOf(ow, 0), maxOf(oh, 0)), 0)

    /** Beside a solid side panel [pw] wide on the right (or [left]), as COMPANION OPENS AS' SIDE PANEL puts it: the game
     * alone in what's left (the player letterboxes its picture inside), no wings. */
    fun beside(ow: Int, oh: Int, pw: Int, left: Boolean): FanPlace {
        val w = (ow - pw.coerceIn(0, maxOf(ow, 0))).coerceAtLeast(0)
        return FanPlace(FanRect(if (left) ow - w else 0, 0, w, maxOf(oh, 0)), 0)
    }

    private fun centred(ow: Int, oh: Int, w: Int, h: Int): FanPlace {
        val x = (ow - w) / 2
        return FanPlace(FanRect(x, (oh - h) / 2, w, h), x)
    }

    /**
     * The place for [view]: WINGS always between the wings; FULL SCREEN the whole screen while [onMap] (the map with
     * no battle, [mapShown]), the wings back otherwise; PANEL the whole screen.
     */
    fun place(view: FanView, ow: Int, oh: Int, onMap: Boolean, bw: Int = GAME_W, bh: Int = GAME_H): FanPlace =
        when (view) {
            FanView.WINGS -> wings(ow, oh, bw, bh)
            FanView.FULL_SCREEN -> if (onMap) full(ow, oh) else wings(ow, oh, bw, bh)
            FanView.PANEL -> full(ow, oh)
        }

    /**
     * FULL SCREEN's map: no battle, and the game's scene is the map (Essentials' Scene_Map; a blank scene, an older
     * companion that doesn't say, counts as the map). With WIDE VIEW the companion says outright when the wide map
     * shows ([wideShown]), as on the desktop.
     */
    fun mapShown(battle: Boolean, scene: String, wideShown: Boolean): Boolean {
        if (battle) return false
        if (wideShown) return true
        return scene.isBlank() || scene == "Scene_Map"
    }

    // ---- the setting: one file in the app's files/, so the player's process and the app's both read it fresh ----

    /**
     * The top of the game's picture on the screen: mkxp-z fits a [bw] x [bh] picture (none: 512 x 384) in [game] and
     * centres it, so a taller area leaves a letterbox above it. The companion's button sits there at full strength
     * when it fits, faded over the picture when it doesn't.
     */
    fun pictureTop(game: FanRect, bw: Int = GAME_W, bh: Int = GAME_H): Int {
        val (gw, gh) = if (bw > 0 && bh > 0) bw to bh else GAME_W to GAME_H
        if (game.w <= 0 || game.h <= 0) return game.y
        // Fit by width when the area is taller than the picture's shape (gw/gh), else the picture takes the full height.
        val h = if (game.w.toLong() * gh < game.h.toLong() * gw) (game.w.toLong() * gh / gw).toInt() else game.h
        return game.y + (game.h - h) / 2
    }

    /** Marks that the companion has been opened once (its button's NEW dot goes then). */
    const val OPENED = "fangame_companion_opened"

    /** The view as picked by hand, or "auto" (AutoFollow.FAN_AUTO): the AUTO layout picks it by the screen. */
    const val FILE = "fan_view.txt"

    /** The file from before AUTO: its WINGS was the default, not a pick (the one-time move, [loadPick]). */
    const val OLD_FILE = "fangame_view.txt"

    /** The view picked by hand, or null: it follows AUTO (the default). The first time, the view from before AUTO moves
     * over: WINGS (the old default) follows AUTO, FULL SCREEN and PANEL ONLY stay picks. */
    fun loadPick(filesDir: File): FanView? {
        val saved = runCatching { File(filesDir, FILE).takeIf { it.isFile }?.readText()?.trim() }.getOrNull()
            ?: moved(runCatching { File(filesDir, OLD_FILE).takeIf { it.isFile }?.readText()?.trim() }.getOrNull())
                .also { savePick(filesDir, it?.let(FanView::of)) }
        return FanView.entries.firstOrNull { it.key == saved }
    }

    /** The one-time move of a view saved before AUTO: the old default (or none) follows AUTO, any other stays. */
    fun moved(old: String?): String? = if (com.pokedaisy.app.companion.AutoFollow.fanMoves(old)) null else FanView.of(old).key

    /** Keeps [view] (null: follows AUTO again). */
    fun savePick(filesDir: File, view: FanView?) {
        runCatching { File(filesDir, FILE).writeText(view?.key ?: com.pokedaisy.app.companion.AutoFollow.FAN_AUTO) }
    }

    /** The view in use: [pick], or the AUTO layout's [auto] (the same keys) while it follows AUTO. */
    fun inUse(pick: FanView?, auto: com.pokedaisy.app.companion.AutoFanView?): FanView =
        pick ?: FanView.of(com.pokedaisy.app.companion.AutoFollow.fan(com.pokedaisy.app.companion.AutoFollow.FAN_AUTO, auto).key)
}

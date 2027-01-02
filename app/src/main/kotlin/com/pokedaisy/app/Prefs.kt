package com.pokedaisy.app

import android.content.Context
import com.pokedaisy.app.companion.FfMode
import com.pokedaisy.app.companion.GameAspect
import com.pokedaisy.app.companion.GridStrength
import com.pokedaisy.app.companion.ScreenFilter
import com.pokedaisy.app.companion.Smoothing
import com.pokedaisy.app.companion.FfMusicMode

/** Tiny SharedPreferences wrapper for app-level state. */
class Prefs(context: Context) : com.pokedaisy.app.companion.LayoutScopes.Store {
    // THIS GAME ONLY: a running game with its own settings reads and writes them in its own store (GameOnly).
    private val p = GameOnly.Store(context.getSharedPreferences(GameOnly.MAIN, Context.MODE_PRIVATE))

    init {
        if (!p.getBoolean("opens_moved", false)) moveOpens()
        if (!p.getBoolean("overworld_moved", false)) moveOverworld()
        if (!p.getBoolean("ow_new_details_added", false)) addNewWingDetails()
        if (!p.getBoolean("battle_moved", false)) moveBattle()
        if (!p.getBoolean("bt_new_details_added", false)) addNewBattleDetails()
        if (!p.getBoolean("auto_moved", false)) moveAuto()
        if (!p.getBoolean("auto_moved_3", false)) moveAutoScreens()
    }

    var lastRomPath: String?
        get() = p.getString("last_rom", null)
        set(v) = p.edit().putString("last_rom", v).apply()

    /**
     * Play history, most-recent-first, capped at [RECENT_CAP] ROM paths —
     * backs the Library screen's "Recently Played" row. Deliberately kept
     * separate from [lastRomPath] (which only ever tracks the single most
     * recent play, for the row's "PLAYING" badge) since the two have
     * different callers and different lifetimes.
     */
    fun recentRomPaths(): List<String> =
        p.getString("recent_roms", null)?.split("\n")?.filter { it.isNotBlank() } ?: emptyList()

    fun pushRecentRom(path: String) {
        val updated = (listOf(path) + recentRomPaths().filter { it != path }).take(RECENT_CAP)
        p.edit().putString("recent_roms", updated.joinToString("\n")).putLong("played_$path", System.currentTimeMillis()).apply()
    }

    /** When the ROM at [path] was last started (the library's LAST PLAYED order); 0 = never, or before this was kept. */
    fun romLastPlayed(path: String): Long = p.getLong("played_$path", 0L)

    /** The library's order: a [LibrarySort] id (NAME, LAST PLAYED, DATE ADDED). */
    var librarySort: Int
        get() = p.getInt("library_sort", 0)   // LibrarySort.NAME
        set(v) = p.edit().putInt("library_sort", v).apply()

    /** The library's quick view: a [LibraryView] id (ALL, FAVORITES, RECENT, a console, HACKS). */
    var libraryView: Int
        get() = p.getInt("library_view", 0)   // LibraryView.ALL
        set(v) = p.edit().putInt("library_view", v).apply()

    /** 0 = list, 1 = grid — Library screen's view-mode toggle. */
    var libraryViewMode: Int
        get() = p.getInt("library_view_mode", 0)
        set(v) = p.edit().putInt("library_view_mode", v).apply()

    /** Ropeaway's HOME: Shelves (0), Grid (1) or List (2), as the desktop's LIBRARY VIEW. */
    var homeView: Int
        get() = p.getInt("home_view", 0)
        set(v) = p.edit().putInt("home_view", v).apply()

    /** HOME's SHELF LOOK: the Shelves' games as cartridges on a plank (true) or as box art covers (false, the default), as
     * the desktop's SETTINGS > SCREEN > SHELF LOOK. */
    var homeCarts: Boolean
        get() = p.getBoolean("home_carts", false)
        set(v) = p.edit().putBoolean("home_carts", v).apply()

    /** HOME's SORT AND GROUP for a view (Shelves 0, Grid 1, List 2): [LibraryArrange.Arrange.encode]'s words. */
    fun homeArrange(view: Int): String? = p.getString("home_arrange_$view", null)
    fun setHomeArrange(view: Int, words: String) = p.edit().putString("home_arrange_$view", words).apply()

    /** HOME's ORIGINALS tab look: 0 Plain, 1 By generation, 2 Complete (the desktop's DATA/originals-look.txt). */
    var originalsLook: Int
        get() = p.getInt("home_originals_look", 1).coerceIn(0, 2)
        set(v) = p.edit().putInt("home_originals_look", v).apply()

    /** Where a shelf's Show all opens: Grid (1) or List (2), the last of them used. */
    var homeListView: Int
        get() = p.getInt("home_list_view", 1)
        set(v) = p.edit().putInt("home_list_view", v).apply()

    /** Whether a ROM's cover (keyed by file name, like [romDisplayName]) was
     * explicitly picked by the user rather than auto-captured — a manual
     * cover is never overwritten by a later auto-capture backfill. */
    fun romCoverManual(file: java.io.File): Boolean = p.getBoolean("cover_manual_${file.name}", false)
    fun setRomCoverManual(file: java.io.File, manual: Boolean) =
        p.edit().putBoolean("cover_manual_${file.name}", manual).apply()

    /** Where an automatic cover came from ([CoverArtSync.Source] name), for INFO; null = unknown (older covers). */
    fun romCoverSource(file: java.io.File): String? = p.getString("cover_source_${file.name}", null)
    fun setRomCoverSource(file: java.io.File, source: String?) = p.edit().apply {
        if (source == null) remove("cover_source_${file.name}") else putString("cover_source_${file.name}", source)
    }.apply()

    /** RetroAchievements account (achievements/RetroAchievements.kt): the username and the
     * login token the server returned - never the password. Both null = signed out. */
    var raUsername: String?
        get() = p.getString("ra_username", null)
        set(v) = p.edit().putString("ra_username", v).apply()
    var raToken: String?
        get() = p.getString("ra_token", null)
        set(v) = p.edit().putString("ra_token", v).apply()

    /** Fast-forward speed cap. 0 = unlimited. */
    var ffMaxSpeed: Float
        get() = p.getFloat("ff_max_speed", 2f)
        set(v) = p.edit().putFloat("ff_max_speed", v).apply()

    /** What fast-forward sounds like. Before the modes it was an on/off
     * "ff_music_enabled": on was today's STEADY, off stays OFF. */
    var ffMusicMode: FfMusicMode
        get() = p.getString("ff_music_mode", null)?.let { n -> FfMusicMode.entries.firstOrNull { it.name == n } }
            ?: if (p.getBoolean("ff_music_enabled", true)) FfMusicMode.STEADY else FfMusicMode.OFF
        set(v) = p.edit().putString("ff_music_mode", v.name).apply()

    /** Where fast-forward applies: SMART (1x on menus and the region map) or NORMAL. */
    /** REWIND: the last ~20 s kept for the rewind hotkey (memory and a little CPU while on). */
    var rewind: Boolean
        get() = p.getBoolean("rewind", false)
        set(v) = p.edit().putBoolean("rewind", v).apply()

    var ffMode: FfMode
        get() = p.getString("ff_mode", null)?.let { n -> FfMode.entries.firstOrNull { it.name == n } } ?: FfMode.SMART
        set(v) = p.edit().putString("ff_mode", v.name).apply()

    /** What FfMenuWatch learned for a ROM (by CRC): its field's and battle's gMain.callback2, 0 = not yet. */
    fun ffMenuCallbacks(romKey: String): Pair<Long, Long> {
        // v2: before it, the scan could settle on a task's slot instead of gMain (FireRed),
        // and what it learned there is wrong - not carried over.
        val v = p.getString("ff_menu_cb2_v2_$romKey", null)?.split(',') ?: return 0L to 0L
        return (v.getOrNull(0)?.toLongOrNull() ?: 0L) to (v.getOrNull(1)?.toLongOrNull() ?: 0L)
    }

    fun setFfMenuCallbacks(romKey: String, field: Long, battle: Long) =
        p.edit().putString("ff_menu_cb2_v2_$romKey", "$field,$battle").apply()

    /** Fast-forward on/off, remembered across launches (restored alongside
     * [ffMaxSpeed] on every engine creation - fresh boot or resume-from-state
     * alike, since neither carries this Kotlin-side field on its own). */
    var ffToggled: Boolean
        get() = p.getBoolean("ff_toggled", false)
        set(v) = p.edit().putBoolean("ff_toggled", v).apply()

    /** SCENE SPEEDS (GitHub #43 / #85): a battle's / a field text box's / a menu screen's speed while fast-forward is
     * off; 0 = SAME (GAME SPEED's, like the field). Every game. */
    var battleSpeed: Float
        get() = p.getFloat("scene_speed_battle", 0f)
        set(v) = p.edit().putFloat("scene_speed_battle", v).apply()
    var textSpeed: Float
        get() = p.getFloat("scene_speed_text", 0f)
        set(v) = p.edit().putFloat("scene_speed_text", v).apply()
    var menuSpeed: Float
        get() = p.getFloat("scene_speed_menu", 0f)
        set(v) = p.edit().putFloat("scene_speed_menu", v).apply()

    /** SCENE SPEEDS' BIKE / SURF SPEED: riding a bike, surfing (0 = SAME). */
    var bikeSpeed: Float
        get() = p.getFloat("scene_speed_bike", 0f)
        set(v) = p.edit().putFloat("scene_speed_bike", v).apply()
    var surfSpeed: Float
        get() = p.getFloat("scene_speed_surf", 0f)
        set(v) = p.edit().putFloat("scene_speed_surf", v).apply()

    /** AUTO-RUN: B held for the player while walking on the field (holding it walks). */
    var autoRun: Boolean
        get() = p.getBoolean("auto_run", false)
        set(v) = p.edit().putBoolean("auto_run", v).apply()

    /** RUN INDOORS: every map lets the player run (gMapHeader.allowRunning). */
    var runIndoors: Boolean
        get() = p.getBoolean("run_indoors", false)
        set(v) = p.edit().putBoolean("run_indoors", v).apply()

    /** WILD ENCOUNTERS: the percent of wild encounters left - 100 = the game's own rate (ON), 0 = none (OFF). The
     * setting is ON / OFF now (the user's call): a 75 / 50 / 25 % saved before reads as ON, with nothing left to change it. */
    var wildEncounters: Int
        get() = if (p.getInt("wild_encounters", 100) == 0) 0 else 100
        set(v) = p.edit().putInt("wild_encounters", v).apply()

    /** QUICK HATCH: an Egg in the party gets a HATCH button on its summary, which hatches it on the next step (QuickHatch.kt). */
    var quickHatch: Boolean
        get() = p.getBoolean("quick_hatch", false)
        set(v) = p.edit().putBoolean("quick_hatch", v).apply()
    /** UNCAUGHT ALERT: a line on the game screen when a wild Pokémon the Pokédex hasn't caught shows up (UncaughtAlert.kt). */
    var uncaughtAlert: Boolean
        get() = p.getBoolean("uncaught_alert", false)
        set(v) = p.edit().putBoolean("uncaught_alert", v).apply()
    /** SPOILERS for a ROM (CRC32 key, [com.pokedaisy.app.companion.Spoilers]): 0 SHOW (also never set), 1 HIDE. */
    /** SHINY HUNT's log for a ROM (CRC32 key, [com.pokedaisy.app.companion.ShinyHunts]; HuntLog.encode's text). */
    fun huntsFor(romKey: String): String? = p.getString("hunts_$romKey", null)
    fun setHuntsFor(romKey: String, log: String) = p.edit().putString("hunts_$romKey", log).apply()

    fun spoilersFor(romKey: String): Int = p.getInt("spoilers_$romKey", -1)
    fun setSpoilersFor(romKey: String, value: Int) = p.edit().putInt("spoilers_$romKey", value).apply()
    /** What the player tapped open while hiding spoilers in that ROM: [com.pokedaisy.app.companion.Spoilers]' keys, one a line. */
    fun spoilerShownFor(romKey: String): String = p.getString("spoiler_shown_$romKey", null) ?: ""
    fun setSpoilerShownFor(romKey: String, keys: String) = p.edit().putString("spoiler_shown_$romKey", keys).apply()
    /** The species the companion has read in that ROM (party, boxes, battles), comma separated: they count as seen. */
    fun spoilerSeenFor(romKey: String): String = p.getString("spoiler_seen_$romKey", null) ?: ""
    fun setSpoilerSeenFor(romKey: String, ids: String) = p.edit().putString("spoiler_seen_$romKey", ids).apply()

    /** TRADE EVOLUTIONS: a Pokémon that evolves by trading can evolve from its summary (TradeEvolution.kt). */
    var tradeEvolutions: Boolean
        get() = p.getBoolean("trade_evolutions", false)
        set(v) = p.edit().putBoolean("trade_evolutions", v).apply()

    /** REUSABLE TMS: a TM stays in the bag after it teaches a move, as an HM does (ReusableTms.kt). */
    var reusableTms: Boolean
        get() = p.getBoolean("reusable_tms", false)
        set(v) = p.edit().putBoolean("reusable_tms", v).apply()

    /** CONTROLS > RUMBLE (off at first): the controllers buzz as a battle starts, harder for a shiny foe (Rumble.kt). */
    var rumble: Boolean
        get() = p.getBoolean("rumble", false)
        set(v) = p.edit().putBoolean("rumble", v).apply()

    /** SKIP ANIMATIONS: the game's own BATTLE SCENE kept OFF, so moves don't play their animations (BattleScene.kt). */
    var skipBattleAnims: Boolean
        get() = p.getBoolean("skip_battle_anims", false)
        set(v) = p.edit().putBoolean("skip_battle_anims", v).apply()

    /** SPEED OPTIONS > SLOW SPEED: the pace of SLOWMO HOLD, SLOW TOGGLE and the QUICK MENU's SLOW (0.75, 0.5 or 0.25). */
    var slowSpeed: Float
        get() = p.getFloat("slow_speed", 0.5f).takeIf { it in com.pokedaisy.app.companion.SLOW_SPEEDS } ?: 0.5f
        set(v) = p.edit().putFloat("slow_speed", v).apply()

    /** INSTANT TEXT: a text box's words appear at once (InstantText.kt). */
    var instantText: Boolean
        get() = p.getBoolean("instant_text", false)
        set(v) = p.edit().putBoolean("instant_text", v).apply()

    /** GAMEPLAY > WILD PIN (ON by default): the PIN on HERE's and the HUD's WILD rows ([com.pokedaisy.app.companion.data.WildPin]). */
    var wildPin: Boolean
        get() = p.getBoolean("wild_pin", true)
        set(v) = p.edit().putBoolean("wild_pin", v).apply()
    /** GAMEPLAY > LEVEL CAP (OFF by default): party levels past the next boss's top level show orange ([com.pokedaisy.app.companion.LevelCap]). */
    var levelCap: Boolean
        get() = p.getBoolean("level_cap", false)
        set(v) = p.edit().putBoolean("level_cap", v).apply()
    /** GAMEPLAY > SAFETY NET ([SafetyNet]): -1 not chosen (ON, OFF in a game with NUZLOCKE on), 0 OFF, 1 ON - the
     * desktop's settings.ini `safetynet`. */
    var safetyNet: Int
        get() = p.getInt("safety_net", -1).takeIf { it in -1..1 } ?: -1
        set(v) = p.edit().putInt("safety_net", v.coerceIn(-1, 1)).apply()
    /** GAMEPLAY > AUTOSAVE ([Autosave]): a state kept by itself after each big moment, ON at first - the desktop's
     * settings.ini `autosave`. */
    var autosave: Boolean
        get() = p.getBoolean("autosave", true)
        set(v) = p.edit().putBoolean("autosave", v).apply()

    /** SHINY ODDS: a wild foe is shiny 1 in this many ([com.pokedaisy.app.companion.data.ShinyOdds]; NORMAL 8192 = the
     * game's own odds). Read through [com.pokedaisy.app.companion.data.ShinyOdds.choices]: a value no choice has counts as
     * NORMAL (PokeDaisyActivity.shinyOddsPref). */
    var shinyOdds: Int
        get() = p.getInt("shiny_odds", com.pokedaisy.app.companion.data.ShinyOdds.NORMAL)
        set(v) = p.edit().putInt("shiny_odds", v).apply()

    /** PLAYER LOOK per ROM (keyed by CRC32): the hero the player wears ([com.pokedaisy.app.companion.data.LookChar]'s
     * name), null = the game's own. */
    fun playerLookFor(romKey: String): String? = p.getString("player_look_$romKey", null)
    fun setPlayerLookFor(romKey: String, look: String?) = p.edit().putString("player_look_$romKey", look).apply()

    /** FOLLOWER: the party's lead Pokémon walks behind the player (every game it works in; off to start with). */
    var follower: Boolean
        get() = p.getBoolean("follower", false)
        set(v) = p.edit().putBoolean("follower", v).apply()

    /** FOLLOWER's IF NO SPRITE: true (the default), the highest-level party Pokémon that has a sprite walks behind the
     * player when the lead has none; false, nobody does. */
    var followerHighest: Boolean
        get() = p.getBoolean("follower_highest", true)
        set(v) = p.edit().putBoolean("follower_highest", v).apply()

    /** DAY AND NIGHT: the overworld tinted by the device's clock (every GBA game; off to start with). */
    var dayNight: Boolean
        get() = p.getBoolean("day_night", false)
        set(v) = p.edit().putBoolean("day_night", v).apply()

    /** TEXT LOOK per ROM: the style worn (a LookEngine name, "FIRERED" / "EMERALD"), null = the game's own. */
    fun textLookFor(romKey: String): String? = p.getString("text_look_$romKey", null)
    fun setTextLookFor(romKey: String, style: String?) = p.edit().putString("text_look_$romKey", style).apply()

    /** RIVAL LOOK: the rival of the other gender wears the other hero of the player's look's game (every game). */
    var rivalLook: Boolean
        get() = p.getBoolean("rival_look", true)
        set(v) = p.edit().putBoolean("rival_look", v).apply()

    /** Remembered speed-cycle index per ROM (keyed by CRC32). */
    /** GAME SPEED from HOME (an index into the engine's speed steps): the pace of a game that has no pick of its own. */
    var defaultSpeedIndex: Int
        get() = p.getInt("default_speed_index", 0)
        set(v) = p.edit().putInt("default_speed_index", v).apply()
    fun speedIndexFor(romKey: String): Int = p.getInt("speed_$romKey", defaultSpeedIndex)
    fun setSpeedIndexFor(romKey: String, index: Int) = p.edit().putInt("speed_$romKey", index).apply()

    /** The ZOOM step the player last picked on this ROM (WideCamera.level: 0 = 1x), put back when it's played again. */
    fun zoomLevelFor(romKey: String): Int = p.getInt("zoom_$romKey", 0)
    fun setZoomLevelFor(romKey: String, level: Int) = p.edit().putInt("zoom_$romKey", level).apply()

    /** The ITEMS tab's starred items per ROM (keyed by CRC32, like [speedIndexFor]): the game's item ids. */
    fun favoriteItemsFor(romKey: String): Set<Int> =
        p.getString("favorite_items_$romKey", null)?.split(",")?.mapNotNull { it.toIntOrNull() }?.toSet() ?: emptySet()
    fun setFavoriteItemsFor(romKey: String, ids: Set<Int>) =
        p.edit().putString("favorite_items_$romKey", ids.sorted().joinToString(",")).apply()

    /** SETTINGS > NUZLOCKE per ROM (keyed by CRC32), and its run ([com.pokedaisy.app.companion.data.NuzlockeRun.encode]). */
    fun nuzlockeFor(romKey: String): Boolean = p.getBoolean("nuzlocke_$romKey", false)
    fun setNuzlockeFor(romKey: String, on: Boolean) = p.edit().putBoolean("nuzlocke_$romKey", on).apply()
    fun nuzlockeRunFor(romKey: String): String? = p.getString("nuzlocke_run_$romKey", null)
    fun setNuzlockeRunFor(romKey: String, run: String) = p.edit().putString("nuzlocke_run_$romKey", run).apply()

    /** On-screen controls: 0 = auto (only if no gamepad), 1 = always, 2 = never. */
    var touchControlsMode: Int
        get() = p.getInt("touch_controls", 0)
        set(v) = p.edit().putInt("touch_controls", v).apply()

    /** The extras there were before ZOOM and REWIND (a set saved then didn't say which it knew). */
    private val EXTRAS_BEFORE_ZOOM = setOf("FF", "QUICK_MENU", "TURBO_A", "TURBO_B", "SAVE_STATE", "LOAD_STATE")

    /** SETTINGS > TOUCH CONTROLS: when they show ([touchControlsMode]), the layout, size, opacity, extras and the
     * player's own layouts per orientation ([com.pokedaisy.app.companion.TouchLayout.encode]). */
    var touchControlsStyle: com.pokedaisy.app.companion.TouchControlsStyle
        get() {
            val d = com.pokedaisy.app.companion.TouchControlsStyle()
            fun <T : Enum<T>> pick(all: Array<T>, key: String, default: T) = p.getString(key, null)?.let { n -> all.firstOrNull { it.name == n } } ?: default
            val oldVibration = p.getInt("touch_vibration_level", if (p.getBoolean("touch_vibration", false)) 1 else 0)
            return com.pokedaisy.app.companion.TouchControlsStyle(
                show = com.pokedaisy.app.companion.TouchShow.entries.getOrElse(touchControlsMode) { d.show },
                preset = pick(com.pokedaisy.app.companion.TouchPreset.values(), "touch_preset", d.preset),
                size = pick(com.pokedaisy.app.companion.TouchSize.values(), "touch_size", d.size),
                look = pick(com.pokedaisy.app.companion.TouchLook.values(), "touch_look", d.look),
                colors = pick(com.pokedaisy.app.companion.TouchColors.values(), "touch_colors", d.colors),
                skinGba = p.getString("touch_skin_gba", null),
                skinGb = p.getString("touch_skin_gb", null),
                position = pick(com.pokedaisy.app.companion.TouchPosition.values(), "touch_position", d.position),
                opacity = p.getInt("touch_opacity", d.opacity),
                extras = p.getString("touch_extras", null)?.let { s ->
                    val saved = s.split(',').mapNotNull { n -> com.pokedaisy.app.companion.TouchButton.values().firstOrNull { it.name == n && it.extra } }.toSet()
                    // Extras that came after this set was saved (ZOOM, REWIND) start as their default, on.
                    val known = p.getString("touch_extras_known", null)?.split(',')?.toSet() ?: EXTRAS_BEFORE_ZOOM
                    saved + d.extras.filter { it.name !in known }
                } ?: d.extras,
                xyButtons = p.getBoolean("touch_xy", d.xyButtons),
                eightWay = p.getBoolean("touch_eight_way", d.eightWay),
                fadeIdle = p.getBoolean("touch_fade_idle", d.fadeIdle),
                // VIBRATION was one row of OFF / LIGHT / MEDIUM / STRONG (touch_vibration_level), and a switch before that.
                vibrate = p.getBoolean("touch_vibrate", oldVibration > 0),
                vibrationStrength = p.getInt("touch_vibration_strength", if (oldVibration > 0) oldVibration else d.vibrationStrength),
                useCustom = p.getBoolean("touch_use_custom", d.useCustom),
                portrait = com.pokedaisy.app.companion.TouchLayout.decode(p.getString("touch_layout_portrait", null)),
                landscape = com.pokedaisy.app.companion.TouchLayout.decode(p.getString("touch_layout_landscape", null)),
            )
        }
        set(v) {
            touchControlsMode = v.show.ordinal
            p.edit()
                .putString("touch_preset", v.preset.name)
                .putString("touch_size", v.size.name)
                .putString("touch_look", v.look.name)
                .putString("touch_colors", v.colors.name)
                .putString("touch_skin_gba", v.skinGba)
                .putString("touch_skin_gb", v.skinGb)
                .putString("touch_position", v.position.name)
                .putInt("touch_opacity", v.opacity)
                .putString("touch_extras", v.extras.joinToString(",") { it.name })
                .putString("touch_extras_known", com.pokedaisy.app.companion.TouchButton.extras.joinToString(",") { it.name })
                .putBoolean("touch_xy", v.xyButtons)
                .putBoolean("touch_eight_way", v.eightWay)
                .putBoolean("touch_fade_idle", v.fadeIdle)
                .putBoolean("touch_vibrate", v.vibrate)
                .putInt("touch_vibration_strength", v.vibrationStrength)
                .putBoolean("touch_use_custom", v.useCustom)
                .putString("touch_layout_portrait", v.portrait.encode())
                .putString("touch_layout_landscape", v.landscape.encode())
                .apply()
        }

    /** Whether battle-only strategic hints (move effectiveness chips, the
     * foe's Weak-to/Resists/Immune-to summary) are shown. On by default -
     * this is an opt-out for players who'd rather figure matchups out
     * themselves. Doesn't affect the Party tab's own matchup display (that's
     * dex info, not battle metagaming) or move Power (shown regardless). */
    var showHints: Boolean
        get() = p.getBoolean("show_hints", true)
        set(v) = p.edit().putBoolean("show_hints", v).apply()

    /** BATTLE INFO: off leaves only the battle buttons - no INFO, SUGGESTIONS or move ratings. On by default. */
    var battleInfo: Boolean
        get() = p.getBoolean("battle_info", true)
        set(v) = p.edit().putBoolean("battle_info", v).apply()

    /** BATTLE VIEW: the BATTLE tab opens on INFO instead of the battle buttons (GitHub #106). Off by default. */
    var battleInfoFirst: Boolean
        get() = p.getBoolean("battle_info_first", false)
        set(v) = p.edit().putBoolean("battle_info_first", v).apply()

    /** GAME NAMES: the library names games by their file (GitHub #124); a RENAME still wins. Off by default. */
    var libraryFileNames: Boolean
        get() = p.getBoolean("library_file_names", false)
        set(v) = p.edit().putBoolean("library_file_names", v).apply()

    /** SUPPORTED ONLY: the library leaves out games the companion can't read (GitHub discussion #302). Off by default. */
    var librarySupportedOnly: Boolean
        get() = p.getBoolean("library_supported_only", false)
        set(v) = p.edit().putBoolean("library_supported_only", v).apply()

    /** SYSTEMS ON HOME: the systems turned off, by [LibrarySystems.System]'s names (ANDROID is [androidGames]'s). */
    var librarySystemsOff: Set<String>
        get() = p.getString("library_systems_off", null)?.split(",")?.filter { it.isNotBlank() }?.toSet() ?: emptySet()
        set(v) = p.edit().putString("library_systems_off", v.joinToString(",")).apply()

    /** LOOK AROUND: EXPAND's right stick moves the view (GitHub #109). On by default. */
    var lookAround: Boolean
        get() = p.getBoolean("look_around", true)
        set(v) = p.edit().putBoolean("look_around", v).apply()

    /** ONE-TAP MOVES: the battle controls' action menu shows the moves where FIGHT is, a tap
     * picking FIGHT and the move in one go. Off by default. */
    var oneTapMoves: Boolean
        get() = p.getBoolean("one_tap_moves", false)
        set(v) = p.edit().putBoolean("one_tap_moves", v).apply()

    /** BATTLE STYLE: the battle controls' look, a [com.pokedaisy.app.companion.BattleStyle] id (0 = GEN 4, the old one). */
    var battleStyle: Int
        get() = p.getInt("battle_style", 0)
        set(v) = p.edit().putInt("battle_style", v).apply()

    /** The Library's one-time BATTLE STYLE pick has been answered (or dismissed). */
    var battleStyleAsked: Boolean
        get() = p.getBoolean("battle_style_asked", false)
        set(v) = p.edit().putBoolean("battle_style_asked", v).apply()

    /** Whether battle INFO offers the foe's IVs / EVs / nature (its STATS page).
     * Off by default - it's the one thing the game itself never tells you.
     * The party summary's own STATS page shows regardless. */
    var showFoeIvs: Boolean
        get() = p.getBoolean("show_foe_ivs", false)
        set(v) = p.edit().putBoolean("show_foe_ivs", v).apply()

    /** Whether battle INFO opens with FOE DETAILS (the foe's side widened, GitHub #34) -
     * its button's last state, kept across battles. */
    var foeDetails: Boolean
        get() = p.getBoolean("foe_details", false)
        set(v) = p.edit().putBoolean("foe_details", v).apply()

    /** SETTINGS > BATTLE FOCUS: shows battle INFO as a single page with no scrolling (BattleFocusScreen). Off by default. */
    var battleFocus: Boolean
        get() = p.getBoolean("battle_focus", false)
        set(v) = p.edit().putBoolean("battle_focus", v).apply()

    /** The CHEATS master switch (cheats/Cheats.kt): off, no cheat reaches the game,
     * whatever each one is set to. Off by default. */
    var cheatsEnabled: Boolean
        get() = p.getBoolean("cheats_enabled", false)
        set(v) = p.edit().putBoolean("cheats_enabled", v).apply()

    /** Co-op relay override ([com.pokedaisy.app.companion.coop.CoopRelay]): null = the build's relay. */
    var coopRelayUrl: String?
        get() = p.getString("coop_relay_url", null)
        set(v) = p.edit().putString("coop_relay_url", v).apply()

    /** Co-op NEARBY RANGE: how many steps away a partner's battle can be joined from. */
    var coopNearbyRange: Int
        get() = p.getInt("coop_nearby_range", 8)
        set(v) = p.edit().putInt("coop_nearby_range", v).apply()

    /** Co-op RELAY ONLY: no direct paths, no mDNS; tickets carry the relay alone. */
    var coopRelayOnly: Boolean
        get() = p.getBoolean("coop_relay_only", false)
        set(v) = p.edit().putBoolean("coop_relay_only", v).apply()

    /** The app's language: "AUTO" (the ROM's, or the device's in the Library) or
     * an AppLanguage code ("EN", "JA", ...) - see [com.pokedaisy.app.companion.i18n.L10n]. */
    var appLanguage: String
        get() = p.getString("app_language", null) ?: com.pokedaisy.app.companion.i18n.LANGUAGE_AUTO
        set(v) = p.edit().putString("app_language", v).apply()

    /**
     * Whether launching a game picks up where it was left (the suspend state written when it
     * closed, else the newest slot). Off, a launch boots the cart from its save - the title
     * screen - and only a game that's still open (back from HOME) carries on from memory.
     */
    var autoResume: Boolean
        get() = p.getBoolean("auto_resume", true)
        set(v) = p.edit().putBoolean("auto_resume", v).apply()

    /** A SETTINGS > TWEAKS switch (CompanionTweaks), on unless turned off. */
    fun tweak(key: String): Boolean = p.getBoolean("tweak_$key", true)
    fun setTweak(key: String, on: Boolean) = p.edit().putBoolean("tweak_$key", on).apply()

    /** Whether the companion's buttons play the game's click (GameClickSound). */
    var clickSound: Boolean
        get() = p.getBoolean("click_sound", true)
        set(v) = p.edit().putBoolean("click_sound", v).apply()

    /** SETTINGS > SOUND > GAME VOLUME ([GameVolume]): the game's loudness in percent of the device's volume, 100 default. */
    var gameVolume: Int
        get() = p.getInt("game_volume", 100).coerceIn(0, 100)
        set(v) = p.edit().putInt("game_volume", v.coerceIn(0, 100)).apply()

    /** SETTINGS > SOUND > MUTE GAME and the MUTE hotkey ([GameVolume]): the game silent, GAME VOLUME kept for after. */
    var gameMuted: Boolean
        get() = p.getBoolean("game_muted", false)
        set(v) = p.edit().putBoolean("game_muted", v).apply()

    /** SETTINGS > SOUND > AUDIO EFFECTS ([AudioEffects]): the game's sound through the device's audio effects, off by default. */
    var audioEffects: Boolean
        get() = p.getBoolean("audio_effects", false)
        set(v) = p.edit().putBoolean("audio_effects", v).apply()

    /** Whether the emulator hotkeys ([com.pokedaisy.app.Hotkeys]) fire at all; off, every key goes to the game. */
    var hotkeysEnabled: Boolean
        get() = p.getBoolean("hotkeys_enabled", true)
        set(v) = p.edit().putBoolean("hotkeys_enabled", v).apply()

    /** SETTINGS > FPS / CPU: the game's frames per second and the app's CPU share over the game's corner. */
    var showPerformance: Boolean
        get() = p.getBoolean("show_performance", false)
        set(v) = p.edit().putBoolean("show_performance", v).apply()

    /** When each NEW-tagged feature was first seen (companion.NewFeatures), by id: "id:millis,id:millis". */
    var newFeatureSince: Map<String, Long>
        get() = p.getString("new_feature_since", null).orEmpty().split(',').mapNotNull { e ->
            val i = e.lastIndexOf(':')
            if (i <= 0) null else e.substring(i + 1).toLongOrNull()?.let { e.substring(0, i) to it }
        }.toMap()
        set(v) = p.edit().putString("new_feature_since", v.entries.joinToString(",") { "${it.key}:${it.value}" }).apply()

    /** TIPS (SETTINGS > APP, companion.FeatureTips): a card now and then about a feature the player hasn't found. */
    var tips: Boolean
        get() = p.getBoolean("tips", true)
        set(v) = p.edit().putBoolean("tips", v).apply()

    /** SETTINGS > APP > DATA PACKS: download signed game data for hacks the app doesn't know yet (DataPacks). */
    var dataPacks: Boolean
        get() = p.getBoolean("data_packs", true)
        set(v) = p.edit().putBoolean("data_packs", v).apply()

    /** APP > RECAP ON START (ON by default): WHERE WAS I? after a break ([com.pokedaisy.app.companion.Recap]). */
    var recapOnStart: Boolean
        get() = p.getBoolean("recap_on_start", true)
        set(v) = p.edit().putBoolean("recap_on_start", v).apply()

    /** APP > WEEKLY CHALLENGES (ON by default): the WEEKLY tab and its download ([com.pokedaisy.app.companion.Weekly]). */
    var weeklyChallenges: Boolean
        get() = p.getBoolean("weekly_challenges", true)
        set(v) = p.edit().putBoolean("weekly_challenges", v).apply()

    /** When the game [romKey] was last played (epoch ms, its last pause), 0 = never. */
    fun lastPlayedFor(romKey: String): Long = p.getLong("last_played_$romKey", 0L)
    fun setLastPlayedFor(romKey: String, at: Long) = p.edit().putLong("last_played_$romKey", at).apply()

    /** What companion.TipScheduler remembers: field play time, when the last card went, each tip's history. */
    val tipStore: com.pokedaisy.app.companion.TipStore = object : com.pokedaisy.app.companion.TipStore {
        override var fieldMillis: Long
            get() = p.getLong("tip_field_ms", 0)
            set(v) = p.edit().putLong("tip_field_ms", v).apply()
        override var lastClosedAt: Long
            get() = p.getLong("tip_last_closed", -1)
            set(v) = p.edit().putLong("tip_last_closed", v).apply()
        override var records: Map<com.pokedaisy.app.companion.TipId, com.pokedaisy.app.companion.TipRecord>
            // "key:shows:lastShownAt:done" per tip.
            get() = p.getString("tip_records", null).orEmpty().split(',').mapNotNull { e ->
                val f = e.split(':')
                val id = com.pokedaisy.app.companion.TipId.of(f[0]) ?: return@mapNotNull null
                if (f.size != 4) return@mapNotNull null
                id to com.pokedaisy.app.companion.TipRecord(f[1].toIntOrNull() ?: 0, f[2].toLongOrNull() ?: -1, f[3] == "1")
            }.toMap()
            set(v) = p.edit().putString(
                "tip_records",
                v.entries.joinToString(",") { (id, r) -> "${id.key}:${r.shows}:${r.lastShownAt}:${if (r.done) 1 else 0}" },
            ).apply()
    }

    /** BATTLE BUTTONS (companion.ui.BattleButtons): one screen, FIGHT, POKéMON and RUN beside a battle. */
    var battleButtons: Boolean
        get() = p.getBoolean("battle_buttons", true)
        set(v) = p.edit().putBoolean("battle_buttons", v).apply()

    /** FIELD HUD (companion.ui.FieldHud): the party, minimap, Poké Balls, BAG and WILD buttons over the overworld. */
    var fieldHud: Boolean
        get() = p.getBoolean("field_hud", true)
        set(v) = setFieldHud(v, com.pokedaisy.app.companion.Overworld.DEFAULT)

    /** The HUD's switch, Global's OVERWORLD following it (the desktop's pd_ow_from_hud): on, the details; off, GAME
     * ONLY. [auto]: the look an OVERWORLD that follows AUTO shows now; a switch that already says what it shows leaves
     * it following AUTO. */
    fun setFieldHud(v: Boolean, auto: com.pokedaisy.app.companion.Overworld) {
        val ow = com.pokedaisy.app.companion.Overworld.of(overworld, auto)
        val e = p.edit().putBoolean("field_hud", v)
        if (v && !ow.hud) e.putInt("overworld", com.pokedaisy.app.companion.Overworld.DETAILS.id)
        if (!v && ow.hud) e.putInt("overworld", com.pokedaisy.app.companion.Overworld.GAME_ONLY.id)
        e.apply()
    }

    /** The QUICK MENU's actions the player keeps (SETTINGS > QUICK MENU), by name; every one by default but
     * [com.pokedaisy.app.companion.QuickAction.OFF_AT_FIRST] (see [com.pokedaisy.app.companion.quickShownFrom]). */
    var quickMenuActions: Set<com.pokedaisy.app.companion.QuickAction>
        get() = com.pokedaisy.app.companion.quickShownFrom(p.getString("quick_menu_hidden", null), p.getString("quick_menu_on", null))
        set(v) {
            val (hidden, on) = com.pokedaisy.app.companion.quickStored(v)
            p.edit().putString("quick_menu_hidden", hidden).putString("quick_menu_on", on).apply()
        }

    /** QUICK MENU > OPEN: HOLD (shown while the button is held, the aimed tile used as it's let go) or PRESS (default). */
    var quickMenuHold: Boolean
        get() = p.getBoolean("quick_menu_hold", false)
        set(v) = p.edit().putBoolean("quick_menu_hold", v).apply()

    /** QUICK MENU > STYLE: RING (default) / GRID; anything else stored (an AUTO from a test build) reads as RING. */
    var quickMenuStyle: com.pokedaisy.app.companion.QuickMenuStyle
        get() = p.getString("quick_menu_style", null)?.let { n -> com.pokedaisy.app.companion.QuickMenuStyle.entries.firstOrNull { it.name == n } }
            ?: com.pokedaisy.app.companion.QuickMenuStyle.RING
        set(v) = p.edit().putString("quick_menu_style", v.name).apply()

    /** QUICK MENU > LABELS: each action's name under its icon (ON) or icons alone. */
    var quickMenuLabels: Boolean
        get() = p.getBoolean("quick_menu_labels", true)
        set(v) = p.edit().putBoolean("quick_menu_labels", v).apply()

    /** WILD ENCOUNTERS as it was before the QUICK MENU turned it OFF, to put back. */
    var wildEncountersBeforeOff: Int
        get() = p.getInt("wild_encounters_before_off", 100)
        set(v) = p.edit().putInt("wild_encounters_before_off", v).apply()

    /** The FIELD HUD's LAYOUT / LOOK / SIZE and the parts switched off (SETTINGS > HUD), by name. */
    var fieldHudStyle: com.pokedaisy.app.companion.FieldHudStyle
        get() {
            fun <T : Enum<T>> pick(all: Array<T>, key: String, default: T) = p.getString(key, null)?.let { n -> all.firstOrNull { it.name == n } } ?: default
            val d = com.pokedaisy.app.companion.FieldHudStyle()
            return com.pokedaisy.app.companion.FieldHudStyle(
                layout = pick(com.pokedaisy.app.companion.FieldHudLayout.values(), "field_hud_layout", d.layout),
                look = pick(com.pokedaisy.app.companion.FieldHudLook.values(), "field_hud_look", d.look),
                size = pick(com.pokedaisy.app.companion.FieldHudSize.values(), "field_hud_size", d.size),
                hidden = hudHidden(),
            )
        }
        set(v) {
            putHudHidden(
                p.edit().putString("field_hud_layout", v.layout.name).putString("field_hud_look", v.look.name)
                    .putString("field_hud_size", v.size.name),
                v.hidden,
            ).putInt("overworld_details", v.details).apply() // OVERWORLD's details follow the parts
        }

    // The HUD's hidden parts: field_hud_hidden for the parts on at first, field_hud_on (the ones turned on) for
    // FieldHudPart.OFF_AT_FIRST, so a part added later starts as it should.
    private fun hudHidden(): Set<com.pokedaisy.app.companion.FieldHudPart> {
        fun parts(key: String) = p.getString(key, null).orEmpty().split(',')
            .mapNotNull { n -> com.pokedaisy.app.companion.FieldHudPart.entries.firstOrNull { it.name == n } }.toSet()
        val off = com.pokedaisy.app.companion.FieldHudPart.OFF_AT_FIRST
        return (parts("field_hud_hidden") - off) + (off - parts("field_hud_on"))
    }

    private fun putHudHidden(e: GameOnly.Editor, hidden: Set<com.pokedaisy.app.companion.FieldHudPart>) = e
        .putString("field_hud_hidden", (hidden - com.pokedaisy.app.companion.FieldHudPart.OFF_AT_FIRST).joinToString(",") { it.name })
        .putString("field_hud_on", (com.pokedaisy.app.companion.FieldHudPart.OFF_AT_FIRST - hidden).joinToString(",") { it.name })

    /** Whether the game has a status bar on top (game, location, money, clock, battery). */
    var statusBar: Boolean
        get() = p.getBoolean("status_bar", false)
        set(v) = p.edit().putBoolean("status_bar", v).apply()

    /** The status bar over the companion's tabs instead of over the game (CompanionStatusBar). */
    var statusBarOnCompanion: Boolean
        get() = p.getBoolean("status_bar_on_companion", false)
        set(v) = p.edit().putBoolean("status_bar_on_companion", v).apply()

    /** How the game sits on the top screen: the GBA's 3:2, stretched to fill it, or WIDE (more of the
     * map at the sides). Before WIDE this was a boolean, "stretch_game", which still picks STRETCH. */
    var gameAspect: GameAspect
        get() = com.pokedaisy.app.companion.AutoFollow.aspect(gameAspectPick, autoExpand = false)
        set(v) { gameAspectPick = v }

    /** ASPECT as the player picked it; null (the default): it follows AUTO, EXPAND where the AUTO layout picks it
     * ([com.pokedaisy.app.companion.AutoFollow.aspect]). Setting null follows AUTO again. */
    var gameAspectPick: GameAspect?
        get() = GameAspect.entries.firstOrNull { it.name == p.getString("game_aspect", null) }
            ?: if (p.getBoolean("stretch_game", false)) GameAspect.STRETCH else null
        set(v) = p.edit().apply { if (v == null) remove("game_aspect") else putString("game_aspect", v.name) }.remove("stretch_game").apply()

    /** ASPECT in use: the pick, or AUTO's (EXPAND when [autoExpand]). */
    fun gameAspectFor(autoExpand: Boolean) = com.pokedaisy.app.companion.AutoFollow.aspect(gameAspectPick, autoExpand)

    /** SCREEN > DS RESOLUTION: a DS game's 3D at this many times the DS's own (2-8: the GPU renderer,
     * nds/pk_nds_gl.h) or the DS's own on the CPU (1, the default: melonDS's software renderer, pixel for pixel). */
    /** DS CPU BOOST: the emulated ARM9 at twice the DS's clock (MgbaCore.pkNdsCpuBoost), on unless turned off. */
    var dsCpuBoost: Boolean
        get() = p.getBoolean("ds_cpu_boost", true)
        set(v) = p.edit().putBoolean("ds_cpu_boost", v).apply()

    var dsResolution: Int
        get() = p.getInt("ds_resolution", 1).coerceIn(1, DS_RESOLUTION_MAX)
        set(v) = p.edit().putInt("ds_resolution", v.coerceIn(1, DS_RESOLUTION_MAX)).apply()

    /** SCREEN > BY CONSOLE > 3DS > 3DS RESOLUTION: a 3DS game's 3D at this many times the 3DS's own (1: ORIGINAL), from
     * the next 3DS game opened. */
    var n3dsResolution: Int
        get() = p.getInt("n3ds_resolution", N3DS_RESOLUTION_DEFAULT).coerceIn(1, N3DS_RESOLUTION_MAX)
        set(v) = p.edit().putInt("n3ds_resolution", v.coerceIn(1, N3DS_RESOLUTION_MAX)).apply()

    /** SCREEN > BY CONSOLE > 3DS > 3DS CORE: AZAHAR (the default) or AZAHAR RF, from the next 3DS game opened. */
    var n3dsCore: com.pokedaisy.app.companion.N3dsCore
        get() = com.pokedaisy.app.companion.N3dsCore.of(p.getInt("n3ds_core", 0))
        set(v) = p.edit().putInt("n3ds_core", v.id).apply()

    /** APP > POWER PROFILE: AUTO (the default) or the profile held ([com.pokedaisy.app.companion.PowerSetting.id]). */
    var powerSetting: com.pokedaisy.app.companion.PowerSetting
        get() = com.pokedaisy.app.companion.PowerSetting.of(p.getInt("power_profile", 0))
        set(v) = p.edit().putInt("power_profile", v.id).apply()

    /** APP > EDIT PROFILES: [profile]'s values, as the desktop's settings.ini line ("300,2,1,1"; its defaults until changed). */
    fun powerValues(profile: com.pokedaisy.app.companion.PowerProfile): com.pokedaisy.app.companion.PowerValues =
        com.pokedaisy.app.companion.PowerProfiles.decode(p.getString("power_${profile.key}", null), profile)

    fun setPowerValues(profile: com.pokedaisy.app.companion.PowerProfile, v: com.pokedaisy.app.companion.PowerValues) =
        p.edit().putString("power_${profile.key}", com.pokedaisy.app.companion.PowerProfiles.encode(v)).apply()

    /** SCREEN > DS LAYOUT: where a DS game's two screens go on one screen held sideways
     * ([com.pokedaisy.app.companion.DsLayout] id), or [com.pokedaisy.app.companion.LayoutScopes.AUTO] (the default):
     * the AUTO layout's pick ([dsLayoutFor]). Setting AUTO follows it again. */
    var dsLayoutId: Int
        get() = autoId("ds_layout") { id -> com.pokedaisy.app.companion.DsLayout.entries.any { it.id == id } }
        set(v) = putAutoId("ds_layout", v) { id -> com.pokedaisy.app.companion.DsLayout.entries.any { it.id == id } }

    /** SETTINGS > DS WING SIDE (the desktop's, ds-settings.ini wingside): TOUCH LEFT turns DS LAYOUT's wing layouts
     * round ([com.pokedaisy.app.companion.DsLayouts.arrange]); TOUCH RIGHT, the default, as before. */
    var dsWingLeft: Boolean
        get() = p.getBoolean("ds_wing_left", false)
        set(v) = p.edit().putBoolean("ds_wing_left", v).apply()

    /** SCREEN > 3DS LAYOUT: where a 3DS game's top and touch screens go on one screen
     * ([com.pokedaisy.app.n3ds.N3dsScreenLayout] id, the desktop's numbers), or
     * [com.pokedaisy.app.companion.LayoutScopes.AUTO] (the default): the AUTO layout's pick ([n3dsLayoutFor]). */
    var n3dsLayoutId: Int
        get() = autoId("n3ds_layout") { id -> com.pokedaisy.app.n3ds.N3dsScreenLayout.entries.any { it.id == id } }
        set(v) = putAutoId("n3ds_layout", v) { id -> com.pokedaisy.app.n3ds.N3dsScreenLayout.entries.any { it.id == id } }

    /** A layout id saved under [key], or AUTO when none (or none [valid]) is. */
    private fun autoId(key: String, valid: (Int) -> Boolean): Int =
        p.getInt(key, com.pokedaisy.app.companion.LayoutScopes.AUTO).takeIf(valid) ?: com.pokedaisy.app.companion.LayoutScopes.AUTO

    /** Saves [v] under [key], or (AUTO, or no layout) takes it away so it follows AUTO again. */
    private fun putAutoId(key: String, v: Int, valid: (Int) -> Boolean) =
        p.edit().apply { if (valid(v)) putInt(key, v) else remove(key) }.apply()

    /** SETTINGS > SCREEN > DOCKED ([com.pokedaisy.app.companion.DockedSetting], the desktop's numbers): AUTO, ON, OFF. */
    var docked: com.pokedaisy.app.companion.DockedSetting
        get() = com.pokedaisy.app.companion.DockedSetting.of(p.getInt("docked", 0))
        set(v) = p.edit().putInt("docked", v.id).apply()

    /** UI SIZE ON TV ([com.pokedaisy.app.companion.UiSizeTv]): the companion's size while docked, LARGE to begin with. */
    var uiSizeTv: com.pokedaisy.app.companion.UiSizeTv
        get() = com.pokedaisy.app.companion.UiSizeTv.of(p.getInt("ui_size_docked", com.pokedaisy.app.companion.UiSizeTv.LARGE.id))
        set(v) = p.edit().putInt("ui_size_docked", v.id).apply()

    /** DS LAYOUT ON TV: DOCKED's own DS LAYOUT, so the TV and the handheld each keep their pick (the desktop's
     * dockedlayout). AUTO to begin with: the AUTO layout's TV pick (WINGS, the top screen as large as it goes, the touch
     * screen when the game wants it; TOUCH IN WING for a game whose touch screen isn't followed). */
    var dsLayoutTvId: Int
        get() = autoId("ds_layout_docked") { id -> com.pokedaisy.app.companion.DsLayout.entries.any { it.id == id } }
        set(v) = putAutoId("ds_layout_docked", v) { id -> com.pokedaisy.app.companion.DsLayout.entries.any { it.id == id } }

    /** 3DS LAYOUT ON TV: DOCKED's own 3DS LAYOUT (the desktop's dockedlayout); AUTO to begin with (ONE SCREEN, AUTO's
     * TV pick). */
    var n3dsLayoutTvId: Int
        get() = autoId("n3ds_layout_docked") { id -> com.pokedaisy.app.n3ds.N3dsScreenLayout.entries.any { it.id == id } }
        set(v) = putAutoId("n3ds_layout_docked", v) { id -> com.pokedaisy.app.n3ds.N3dsScreenLayout.entries.any { it.id == id } }

    /** DS LAYOUT's saved id (AUTO: follows it), or DS LAYOUT ON TV's while [docked]. */
    fun dsLayoutIdFor(docked: Boolean) = if (docked) dsLayoutTvId else dsLayoutId

    /** DS LAYOUT in use, or DS LAYOUT ON TV's while [docked]: the pick, or [auto] (the AUTO layout's, its TV column
     * while docked) while it follows AUTO. */
    fun dsLayoutFor(docked: Boolean, auto: com.pokedaisy.app.companion.DsLayout?) =
        com.pokedaisy.app.companion.AutoFollow.ds(dsLayoutIdFor(docked), auto)

    /** Picks [v] (null: follows AUTO again). */
    fun setDsLayoutFor(docked: Boolean, v: com.pokedaisy.app.companion.DsLayout?) {
        val id = v?.id ?: com.pokedaisy.app.companion.LayoutScopes.AUTO
        if (docked) dsLayoutTvId = id else dsLayoutId = id
    }

    /** 3DS LAYOUT's saved id (AUTO: follows it), or 3DS LAYOUT ON TV's while [docked]. */
    fun n3dsLayoutIdFor(docked: Boolean) = if (docked) n3dsLayoutTvId else n3dsLayoutId

    /** 3DS LAYOUT in use, or ON TV's while [docked]: the pick, or [auto] while it follows AUTO. */
    fun n3dsLayoutFor(docked: Boolean, auto: com.pokedaisy.app.n3ds.N3dsScreenLayout?) =
        com.pokedaisy.app.companion.AutoFollow.n3ds(n3dsLayoutIdFor(docked), auto)

    /** Picks [v] (null: follows AUTO again). */
    fun setN3dsLayoutFor(docked: Boolean, v: com.pokedaisy.app.n3ds.N3dsScreenLayout?) {
        val id = v?.id ?: com.pokedaisy.app.companion.LayoutScopes.AUTO
        if (docked) n3dsLayoutTvId = id else n3dsLayoutId = id
    }

    /** BY CONSOLE > 3DS > BATTLE BUTTON LOOK: how ONE SCREEN draws Sun, Moon, Ultra Sun and Ultra Moon's battle buttons. */
    var n3dsButtonLook: com.pokedaisy.app.n3ds.N3dsButtonLook
        get() = com.pokedaisy.app.n3ds.N3dsButtonLook.of(p.getString("n3ds_button_look", null))
        set(v) = p.edit().putString("n3ds_button_look", v.name).apply()

    /** SCREEN > TOUCH GROWS: how a tap grows DS LAYOUT TOUCH IN WING's touch screen: false OVER THE GAME (the floating
     * touch window, the default), true BESIDE THE GAME (the game a little smaller, the touch screen larger beside it). */
    var dsTouchGrowsBeside: Boolean
        get() = p.getBoolean("ds_touch_grows_beside", false)
        set(v) = p.edit().putBoolean("ds_touch_grows_beside", v).apply()

    /** BY CONSOLE > DS > MENU AT THE EDGE: ONE SCREEN's column of the game's own menu buttons at the right edge while the
     * player walks (EmulatorEngine.dsEdge). On by default. */
    var dsEdgeMenu: Boolean
        get() = p.getBoolean("ds_edge_menu", true)
        set(v) = p.edit().putBoolean("ds_edge_menu", v).apply()

    /** EXPAND > AUTO ZOOM IN: whether a conversation, a sign, a menu or a picture over the field pulls the zoomed-out
     * view in to 1x (battles always do). On by default. */
    var expandZoomOnText: Boolean
        get() = p.getBoolean("expand_zoom_on_text", true)
        set(v) = p.edit().putBoolean("expand_zoom_on_text", v).apply()

    /** EXPAND > MENU ON THE SIDE: zoomed out, a GBA game's START menu is drawn at the screen's right edge, bigger,
     * instead of mid-screen; with [expandZoomOnText] off, every box the game draws over the field (pk_wide_side_menu).
     * On by default. */
    var expandSideMenu: Boolean
        get() = p.getBoolean("expand_side_menu", true)
        set(v) = p.edit().putBoolean("expand_side_menu", v).apply()

    /** SCREEN > OVERLAY: the frame around the game, an [com.pokedaisy.app.overlay.OverlayChoice.key] - "" (none, the
     * default), a built-in frame ("builtin:STICKER") or an imported overlay ("user:<its folder>"). */
    var overlay: String
        get() = p.getString("overlay", null) ?: ""
        set(v) = p.edit().putString("overlay", v).apply()

    /** SHADERS > COLORS, as on the desktop: ORIGINAL, HANDHELD (the GBA's own LCD, [ScreenShaders.GBA_COLOR]; what
     * GBA COLORS ON was), OLED, BACKLIT, VBA ([com.pokedaisy.app.companion.ScreenColors.NAMES]). */
    var screenColors: Int
        get() = p.getInt("screen_colors", -1).takeIf { it in com.pokedaisy.app.companion.ScreenColors.NAMES.indices }
            ?: if (p.getBoolean("gba_colors", false)) com.pokedaisy.app.companion.ScreenColors.HANDHELD else com.pokedaisy.app.companion.ScreenColors.ORIGINAL
        set(v) = p.edit().putInt("screen_colors", v.coerceIn(com.pokedaisy.app.companion.ScreenColors.NAMES.indices)).putBoolean("gba_colors", v == com.pokedaisy.app.companion.ScreenColors.HANDHELD).apply()

    /** COLORS on HANDHELD: the game's colours as the GBA's own LCD showed them ([ScreenShaders.GBA_COLOR]). */
    var gbaColors: Boolean
        get() = screenColors == com.pokedaisy.app.companion.ScreenColors.HANDHELD
        set(v) { screenColors = if (v) com.pokedaisy.app.companion.ScreenColors.HANDHELD else com.pokedaisy.app.companion.ScreenColors.ORIGINAL }

    /** SHADERS > UNLIT SCREEN: the GBA's screen with no light of its own - white is its backing ([ScreenShaders.UNLIT]). */
    var unlitScreen: Boolean
        get() = p.getBoolean("unlit_screen", false)
        set(v) = p.edit().putBoolean("unlit_screen", v).apply()

    /** The screen effect over the game: LCD grid, scanlines or CRT ([ScreenShaders.effectFor]). */
    var screenFilter: ScreenFilter
        get() = ScreenFilter.entries.firstOrNull { it.name == p.getString("screen_filter", null) } ?: ScreenFilter.NONE
        set(v) = p.edit().putString("screen_filter", v.name).apply()

    /** DISPLAY OPTIONS > LIGHT COMPANION: AUTO / ON / OFF ([com.pokedaisy.app.companion.LightCompanionMode.id]). */
    var lightCompanion: Int
        get() = p.getInt("light_companion", 0)
        set(v) = p.edit().putInt("light_companion", v).apply()

    /** LIGHT COMPANION's AUTO saw this device's buttons come late ([com.pokedaisy.app.companion.LightCompanion.noteKeyDelay]):
     * it starts light from then on. A new key: the old one was also set by the volume keys, which Android always holds back
     * (a fast device read as slow). */
    var lightCompanionMeasured: Boolean
        get() = p.getBoolean("light_companion_measured_v2", false)
        set(v) = p.edit().putBoolean("light_companion_measured_v2", v).apply()

    /** Whether SHADERS (filter and GBA COLORS) also draw over the companion and status bar ([CompanionColors]). */
    var companionShaders: Boolean
        get() = p.getBoolean("companion_shaders", true)
        set(v) = p.edit().putBoolean("companion_shaders", v).apply()

    /** LCD / LCD PAPER's grid strength ([ScreenShaders.gridFor]). */
    var gridStrength: GridStrength
        get() = GridStrength.entries.firstOrNull { it.name == p.getString("grid_strength", null) } ?: GridStrength.MEDIUM
        set(v) = p.edit().putString("grid_strength", v.name).apply()

    /** SHADERS > SMOOTHING: xBRZ / xBR / ScaleFX over the game ([ScreenShaders.smoothingPasses]). */
    var smoothing: Smoothing
        get() = Smoothing.entries.firstOrNull { it.name == p.getString("smoothing", null) } ?: Smoothing.OFF
        set(v) = p.edit().putString("smoothing", v.name).apply()

    /** Two screens: the game on the second display and the companion on the main one -
     * for a device whose main display is its bottom screen (see PokeDaisyActivity.syncPresentation). */
    var swapScreens: Boolean
        get() = p.getBoolean("swap_screens", false)
        set(v) = p.edit().putBoolean("swap_screens", v).apply()

    /** SWAP SCREENS while the second screen is an external one (a TV over HDMI or cast - [Screens.isExternal]): its own
     * setting, on by default - the game on the TV, the companion in hand (GitHub #138: Smart View on a Galaxy Flip put
     * the companion on the TV). Kept apart, so a Thor's choice and a TV's don't overwrite each other. */
    var swapScreensExternal: Boolean
        get() = p.getBoolean("swap_screens_external", true)
        set(v) = p.edit().putBoolean("swap_screens_external", v).apply()

    /** Two screens: play on one anyway - the second is left free for other apps and the companion opens over the
     * game, as on a one-screen device (see PokeDaisyActivity.syncPresentation). A player's request: multitask
     * without closing PokéDaisy. */
    var singleScreen: Boolean
        get() = p.getBoolean("single_screen", false)
        set(v) = p.edit().putBoolean("single_screen", v).apply()

    /** A DS game on two screens: the bottom display shows the companion instead of the DS touch screen (its own
     * one button under both, COMPANION / GAME SCREEN, or BACK switch back and forth; kept). */
    var dsBottomCompanion: Boolean
        get() = p.getBoolean("ds_bottom_companion", false)
        set(v) = p.edit().putBoolean("ds_bottom_companion", v).apply()

    /** The same for a 3DS game (n3ds.N3dsActivity), where nothing swaps by itself. */
    var n3dsBottomCompanion: Boolean
        get() = p.getBoolean("n3ds_bottom_companion", false)
        set(v) = p.edit().putBoolean("n3ds_bottom_companion", v).apply()

    /** SWAP BY ITSELF ([com.pokedaisy.app.companion.BottomSwap]): a DS or 3DS game's bottom screen shows the companion
     * while the player walks and the touch screen when the game needs it. */
    var bottomSwapAuto: Boolean
        get() = p.getBoolean("bottom_swap_auto", true)
        set(v) = p.edit().putBoolean("bottom_swap_auto", v).apply()

    /** Single-screen devices: the companion's side panel is locked beside the game (see [SidePanel]). */
    var sidePanelDocked: Boolean
        get() = p.getBoolean("side_panel_docked", false)
        set(v) = p.edit().putBoolean("side_panel_docked", v).apply()

    /** Single-screen devices: the side panel's width, as a fraction of the screen's (see [SidePanel]); null until the
     * player drags it, when COMPANION OPENS AS' side panel takes the desktop's share (`CompanionViewLayout.panelWidth`). */
    var sidePanelWidth: Float?
        get() = if (p.contains("side_panel_width")) p.getFloat("side_panel_width", 0.5f) else null
        set(v) = p.edit().apply { if (v == null) remove("side_panel_width") else putFloat("side_panel_width", v) }.apply()

    /**
     * One screen held sideways: SETTINGS > COMPANION VIEW, where the game, the companion and the wings go (the desktop's
     * seven views, [com.pokedaisy.app.companion.CompanionView] by id; see [SidePanel] and [CompanionWings]). Before there
     * was one setting it was two switches, companion_window (WINDOW, or off: SIDE PANEL) and companion_full_screen (FULL
     * SCREEN): a player who never picked a view since keeps what those said.
     */
    var companionView: com.pokedaisy.app.companion.CompanionView
        get() = if (p.contains("companion_view")) com.pokedaisy.app.companion.CompanionView.of(p.getInt("companion_view", 1))
        else com.pokedaisy.app.companion.CompanionView.fromLegacy(
            p.getBoolean("companion_window", true), p.getBoolean("companion_full_screen", false),
        )
        set(v) = p.edit().putInt("companion_view", v.id).remove("companion_window").remove("companion_full_screen").apply()

    // LAYOUT FOR (companion/LayoutScopes.kt): COMPANION VIEW Global ([companionView]), for a console profile
    // (companion_view_<profile>) or for one game (companion_view_<crc>), the most specific one winning.
    override fun layoutInt(key: String): Int? = if (p.contains(key)) p.getInt(key, 0) else null
    override fun setLayoutInt(key: String, v: Int?) {
        p.edit().apply { if (v == null) remove(key) else putInt(key, v) }.apply()
    }

    /** COMPANION VIEW at [level] for [where] (its own, or the level above's) and the level it comes from. */
    fun companionViewAt(
        level: com.pokedaisy.app.companion.LayoutScopes.Level, where: com.pokedaisy.app.companion.LayoutScopes.Where,
    ): Pair<com.pokedaisy.app.companion.CompanionView, com.pokedaisy.app.companion.LayoutScopes.Level> =
        com.pokedaisy.app.companion.LayoutScopes.valueAt(this, com.pokedaisy.app.companion.LayoutScopes.Key.VIEW, level, where, companionView.id)
            .let { (id, from) -> com.pokedaisy.app.companion.CompanionView.of(id) to from }

    /** The COMPANION VIEW a game of [where] uses. */
    fun companionViewFor(where: com.pokedaisy.app.companion.LayoutScopes.Where) =
        companionViewAt(com.pokedaisy.app.companion.LayoutScopes.Level.GAME, where).first

    /** Sets COMPANION VIEW at [level] (null on a profile or game: it follows the level above again). */
    fun setCompanionViewAt(
        level: com.pokedaisy.app.companion.LayoutScopes.Level, where: com.pokedaisy.app.companion.LayoutScopes.Where,
        v: com.pokedaisy.app.companion.CompanionView?,
    ) {
        if (level == com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL) v?.let { companionView = it }
        else com.pokedaisy.app.companion.LayoutScopes.set(this, com.pokedaisy.app.companion.LayoutScopes.Key.VIEW, level, where, v?.id)
    }

    /**
     * One screen held sideways: SETTINGS > COMPANION OPENS AS, where the open companion goes in every COMPANION VIEW
     * ([com.pokedaisy.app.companion.OpensAs] by id), Global's; [com.pokedaisy.app.companion.OpensAs.AUTO] (the
     * default): it follows the AUTO layout's pick. A profile's or a game's own is LAYOUT FOR's (companion_opens_<id>).
     */
    var companionOpensAs: Int
        get() = p.getInt("companion_opens", com.pokedaisy.app.companion.OpensAs.AUTO)
            .takeIf { com.pokedaisy.app.companion.OpensAs.of(it) != null } ?: com.pokedaisy.app.companion.OpensAs.AUTO
        set(v) = p.edit().apply {
            if (com.pokedaisy.app.companion.OpensAs.of(v) == null) remove("companion_opens") else putInt("companion_opens", v)
        }.apply()

    /** COMPANION OPENS AS at [level] for [where] ([com.pokedaisy.app.companion.OpensAs.AUTO] while it follows AUTO) and
     * the level it comes from. */
    fun opensAt(
        level: com.pokedaisy.app.companion.LayoutScopes.Level, where: com.pokedaisy.app.companion.LayoutScopes.Where,
    ): Pair<Int, com.pokedaisy.app.companion.LayoutScopes.Level> =
        com.pokedaisy.app.companion.LayoutScopes.valueAt(this, com.pokedaisy.app.companion.LayoutScopes.Key.OPENS, level, where, companionOpensAs)

    /** The COMPANION OPENS AS a game of [where] has ([com.pokedaisy.app.companion.OpensAs.AUTO]: the AUTO layout's). */
    fun opensFor(where: com.pokedaisy.app.companion.LayoutScopes.Where) =
        opensAt(com.pokedaisy.app.companion.LayoutScopes.Level.GAME, where).first

    /** Sets COMPANION OPENS AS at [level] (null: that level follows the one above again, Global the AUTO layout). */
    fun setOpensAt(
        level: com.pokedaisy.app.companion.LayoutScopes.Level, where: com.pokedaisy.app.companion.LayoutScopes.Where, v: Int?,
    ) {
        if (level == com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL) companionOpensAs = v ?: com.pokedaisy.app.companion.OpensAs.AUTO
        else com.pokedaisy.app.companion.LayoutScopes.set(this, com.pokedaisy.app.companion.LayoutScopes.Key.OPENS, level, where, v)
    }

    /**
     * SETTINGS > OVERWORLD, Global's ([com.pokedaisy.app.companion.Overworld] by id): what shows while you walk. Its
     * details ([overworldDetails]) and the wings' pins ([overworldSides]) go with it; a profile's or a game's own are
     * LAYOUT FOR's (overworld_<id>, overworld_details_<id>, overworld_sides_<id>). The HUD's switch and parts follow
     * Global's, and change it back. [com.pokedaisy.app.companion.LayoutScopes.AUTO] (the default): the look follows
     * the AUTO layout's pick.
     */
    var overworld: Int
        get() = p.getInt("overworld", com.pokedaisy.app.companion.LayoutScopes.AUTO)
            .takeIf { id -> com.pokedaisy.app.companion.Overworld.entries.any { it.id == id } } ?: com.pokedaisy.app.companion.LayoutScopes.AUTO
        set(v) {
            if (com.pokedaisy.app.companion.Overworld.entries.none { it.id == v }) {
                p.edit().remove("overworld").apply() // follows AUTO again
                return
            }
            val ow = com.pokedaisy.app.companion.Overworld.of(v)
            p.edit().putInt("overworld", ow.id).putBoolean("field_hud", ow.hud).apply()
        }

    var overworldDetails: Int
        get() = p.getInt("overworld_details", com.pokedaisy.app.companion.OwDetail.DEFAULT) and com.pokedaisy.app.companion.OwDetail.ALL
        set(v) {
            val d = v and com.pokedaisy.app.companion.OwDetail.ALL
            putHudHidden(p.edit().putInt("overworld_details", d), hudHiddenWith(d)).apply()
        }

    var overworldSides: Int
        get() = p.getInt("overworld_sides", 0) and (com.pokedaisy.app.companion.OwDetail.SIDES_COUNT - 1)
        set(v) = p.edit().putInt("overworld_sides", v and (com.pokedaisy.app.companion.OwDetail.SIDES_COUNT - 1)).apply()

    private fun hudHiddenWith(details: Int) =
        com.pokedaisy.app.companion.FieldHudStyle(hidden = hudHidden()).withDetails(details).hidden

    private fun owGlobal(key: com.pokedaisy.app.companion.LayoutScopes.Key) = when (key) {
        com.pokedaisy.app.companion.LayoutScopes.Key.OW_DETAILS -> overworldDetails
        com.pokedaisy.app.companion.LayoutScopes.Key.OW_SIDES -> overworldSides
        else -> overworld
    }

    /** OVERWORLD's [key] (the look, its details or the pins) at [level] for [where], and the level it comes from. */
    fun overworldAt(
        key: com.pokedaisy.app.companion.LayoutScopes.Key, level: com.pokedaisy.app.companion.LayoutScopes.Level,
        where: com.pokedaisy.app.companion.LayoutScopes.Where,
    ): Pair<Int, com.pokedaisy.app.companion.LayoutScopes.Level> =
        com.pokedaisy.app.companion.LayoutScopes.valueAt(this, key, level, where, owGlobal(key))

    /** The OVERWORLD value of [key] a game of [where] uses. */
    fun overworldFor(key: com.pokedaisy.app.companion.LayoutScopes.Key, where: com.pokedaisy.app.companion.LayoutScopes.Where) =
        overworldAt(key, com.pokedaisy.app.companion.LayoutScopes.Level.GAME, where).first

    /** Sets OVERWORLD's [key] at [level] (null on a profile or game: it follows the level above again). */
    fun setOverworldAt(
        key: com.pokedaisy.app.companion.LayoutScopes.Key, level: com.pokedaisy.app.companion.LayoutScopes.Level,
        where: com.pokedaisy.app.companion.LayoutScopes.Where, v: Int?,
    ) {
        if (level != com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL) {
            com.pokedaisy.app.companion.LayoutScopes.set(this, key, level, where, v)
            return
        }
        if (v == null) {
            // FOLLOW AUTO AGAIN: Global's look follows the AUTO layout (its details and pins stay its own).
            if (key == com.pokedaisy.app.companion.LayoutScopes.Key.OVERWORLD) overworld = com.pokedaisy.app.companion.LayoutScopes.AUTO
            return
        }
        when (key) {
            com.pokedaisy.app.companion.LayoutScopes.Key.OW_DETAILS -> overworldDetails = v
            com.pokedaisy.app.companion.LayoutScopes.Key.OW_SIDES -> overworldSides = v
            else -> overworld = v
        }
    }

    /** The HUD a game of [where] shows, OVERWORLD's: on with SINGLE SCREEN WITH DETAILS (and BOTH SCREENS), its parts the
     * details there. [auto]: the look AUTO picks for it, while OVERWORLD follows AUTO. */
    fun fieldHudFor(
        where: com.pokedaisy.app.companion.LayoutScopes.Where,
        auto: com.pokedaisy.app.companion.Overworld = com.pokedaisy.app.companion.Overworld.DEFAULT,
    ): Pair<Boolean, com.pokedaisy.app.companion.FieldHudStyle> {
        val ow = com.pokedaisy.app.companion.Overworld.of(overworldFor(com.pokedaisy.app.companion.LayoutScopes.Key.OVERWORLD, where), auto)
        return ow.hud to fieldHudStyle.withDetails(overworldFor(com.pokedaisy.app.companion.LayoutScopes.Key.OW_DETAILS, where))
    }

    /** The one-time move to OVERWORLD ([com.pokedaisy.app.companion.Overworld.move], the desktop's pd_overworld_move):
     * WINGS from COMPANION VIEW's WINGS, else the HUD's switch; the details from the HUD's parts. */
    /**
     * NEXT LEADER and WEAK TO came after the details lists people have saved (Global's, a profile's, a game's): they're
     * turned on once in each, as the desktop does when it reads an older list.
     */
    private fun addNewWingDetails() {
        val e = p.edit()
        for ((k, v) in p.all)
            if ((k == "overworld_details" || k.startsWith("overworld_details_")) && v is Int)
                e.putInt(k, (v or com.pokedaisy.app.companion.OwDetail.NEW) and com.pokedaisy.app.companion.OwDetail.ALL)
        e.putBoolean("ow_new_details_added", true).apply()
    }

    /** YOUR SIDE and SPEED joined BATTLE WINGS' first list when the wings were filled: turned on once in saved lists. */
    private fun addNewBattleDetails() {
        val e = p.edit()
        for ((k, v) in p.all)
            if ((k == "battle_details" || k.startsWith("battle_details_")) && v is Int)
                e.putInt(k, (v or com.pokedaisy.app.companion.BtDetail.NEW) and com.pokedaisy.app.companion.BtDetail.ALL)
        e.putBoolean("bt_new_details_added", true).apply()
    }

    private fun moveOverworld() {
        val e = p.edit()
        if (!p.contains("overworld")) {
            val ow = com.pokedaisy.app.companion.Overworld.move(companionView, p.getBoolean("field_hud", true))
            e.putInt("overworld", ow.id).putBoolean("field_hud", ow.hud) // the HUD's switch follows, as on the desktop
        }
        if (!p.contains("overworld_details")) {
            e.putInt("overworld_details", com.pokedaisy.app.companion.FieldHudStyle(hidden = hudHidden()).details)
        }
        e.putBoolean("overworld_moved", true).apply()
    }

    /**
     * SETTINGS > BATTLE, Global's ([com.pokedaisy.app.companion.Battle] by id): what shows around the game in a battle.
     * BATTLE WINGS' details ([battleDetails]) and pins ([battleSides]) and FULL SCREEN CARDS' places ([battleCards]) go
     * with it; a profile's or a game's own are LAYOUT FOR's (battle_<id>, battle_details_<id>, ...).
     * [com.pokedaisy.app.companion.LayoutScopes.AUTO] (the default): the look follows the AUTO layout's pick.
     */
    var battle: Int
        get() = p.getInt("battle", com.pokedaisy.app.companion.LayoutScopes.AUTO)
            .takeIf { id -> com.pokedaisy.app.companion.Battle.entries.any { it.id == id } } ?: com.pokedaisy.app.companion.LayoutScopes.AUTO
        set(v) = p.edit().apply {
            if (com.pokedaisy.app.companion.Battle.entries.any { it.id == v }) putInt("battle", v) else remove("battle")
        }.apply()

    var battleDetails: Int
        get() = p.getInt("battle_details", com.pokedaisy.app.companion.BtDetail.DEFAULT) and com.pokedaisy.app.companion.BtDetail.ALL
        set(v) = p.edit().putInt("battle_details", v and com.pokedaisy.app.companion.BtDetail.ALL).apply()

    var battleSides: Int
        get() = p.getInt("battle_sides", 0) and (com.pokedaisy.app.companion.BtDetail.SIDES_COUNT - 1)
        set(v) = p.edit().putInt("battle_sides", v and (com.pokedaisy.app.companion.BtDetail.SIDES_COUNT - 1)).apply()

    var battleCards: Int
        get() = p.getInt("battle_cards", 0).takeIf { it in 0 until com.pokedaisy.app.companion.BtCards.COUNT } ?: 0
        set(v) = p.edit().putInt("battle_cards", if (v in 0 until com.pokedaisy.app.companion.BtCards.COUNT) v else 0).apply()

    private fun btGlobal(key: com.pokedaisy.app.companion.LayoutScopes.Key) = when (key) {
        com.pokedaisy.app.companion.LayoutScopes.Key.BT_DETAILS -> battleDetails
        com.pokedaisy.app.companion.LayoutScopes.Key.BT_SIDES -> battleSides
        com.pokedaisy.app.companion.LayoutScopes.Key.BT_CARDS -> battleCards
        else -> battle
    }

    /** BATTLE's [key] (the look, the details, the pins or the card places) at [level] for [where], and its level. */
    fun battleAt(
        key: com.pokedaisy.app.companion.LayoutScopes.Key, level: com.pokedaisy.app.companion.LayoutScopes.Level,
        where: com.pokedaisy.app.companion.LayoutScopes.Where,
    ): Pair<Int, com.pokedaisy.app.companion.LayoutScopes.Level> =
        com.pokedaisy.app.companion.LayoutScopes.valueAt(this, key, level, where, btGlobal(key))

    /** The BATTLE value of [key] a game of [where] uses. */
    fun battleFor(key: com.pokedaisy.app.companion.LayoutScopes.Key, where: com.pokedaisy.app.companion.LayoutScopes.Where) =
        battleAt(key, com.pokedaisy.app.companion.LayoutScopes.Level.GAME, where).first

    /** Sets BATTLE's [key] at [level] (null on a profile or game: it follows the level above again). */
    fun setBattleAt(
        key: com.pokedaisy.app.companion.LayoutScopes.Key, level: com.pokedaisy.app.companion.LayoutScopes.Level,
        where: com.pokedaisy.app.companion.LayoutScopes.Where, v: Int?,
    ) {
        if (level != com.pokedaisy.app.companion.LayoutScopes.Level.GLOBAL) {
            com.pokedaisy.app.companion.LayoutScopes.set(this, key, level, where, v)
            return
        }
        if (v == null) {
            // FOLLOW AUTO AGAIN: Global's look follows the AUTO layout (its details, pins and card places stay).
            if (key == com.pokedaisy.app.companion.LayoutScopes.Key.BATTLE) battle = com.pokedaisy.app.companion.LayoutScopes.AUTO
            return
        }
        when (key) {
            com.pokedaisy.app.companion.LayoutScopes.Key.BT_DETAILS -> battleDetails = v
            com.pokedaisy.app.companion.LayoutScopes.Key.BT_SIDES -> battleSides = v
            com.pokedaisy.app.companion.LayoutScopes.Key.BT_CARDS -> battleCards = v
            else -> battle = v
        }
    }

    /**
     * The one-time move to BATTLE ([com.pokedaisy.app.companion.Battle.move], the desktop's pd_battle_move): Global's
     * COMPANION VIEW gives Global's BATTLE, and a profile's or a game's own view gives that level's own BATTLE. COMPANION
     * VIEW itself stays (fan games still use it).
     */
    private fun moveBattle() {
        val e = p.edit()
        if (!p.contains("battle") && (p.contains("companion_view") || p.contains("companion_window") || p.contains("companion_full_screen"))) {
            e.putInt("battle", com.pokedaisy.app.companion.Battle.move(companionView).id)
        }
        for ((k, v) in p.all) {
            if (!k.startsWith("companion_view_") || v !is Int) continue
            val level = k.removePrefix("companion_view_")
            if (!p.contains("battle_$level")) e.putInt("battle_$level", com.pokedaisy.app.companion.Battle.move(com.pokedaisy.app.companion.CompanionView.of(v)).id)
        }
        e.putBoolean("battle_moved", true).apply()
    }

    /**
     * The one-time move to the AUTO layout (the desktop's pd_auto_move): Global's OVERWORLD and BATTLE were saved with
     * their old defaults, SINGLE SCREEN WITH DETAILS and BATTLE WINGS, before AUTO; those weren't picks, so they follow
     * AUTO now. Any other look, and a profile's or a game's own, stays the player's.
     */
    private fun moveAuto() {
        val e = p.edit()
        if (com.pokedaisy.app.companion.Overworld.followsAutoAfterMove(p.getInt("overworld", -1))) e.remove("overworld")
        if (com.pokedaisy.app.companion.Battle.followsAutoAfterMove(p.getInt("battle", -1))) e.remove("battle")
        e.putBoolean("auto_moved", true).apply()
    }

    /**
     * The one-time move to AUTO for DS LAYOUT, 3DS LAYOUT and ASPECT (the desktop's pd_auto_move): the old defaults
     * saved before AUTO (ONE SCREEN, BOTH SCREENS, ORIGINAL) weren't picks, so they follow AUTO now. Any other value,
     * and DS / 3DS LAYOUT ON TV (only ever saved by a pick), stays the player's. The fan game view moves in FanLayout.
     */
    private fun moveAutoScreens() {
        val e = p.edit()
        if (com.pokedaisy.app.companion.AutoFollow.dsMoves(p.getInt("ds_layout", com.pokedaisy.app.companion.LayoutScopes.AUTO))) e.remove("ds_layout")
        if (com.pokedaisy.app.companion.AutoFollow.n3dsMoves(p.getInt("n3ds_layout", com.pokedaisy.app.companion.LayoutScopes.AUTO))) e.remove("n3ds_layout")
        val aspect = GameAspect.entries.firstOrNull { it.name == p.getString("game_aspect", null) }
        if (com.pokedaisy.app.companion.AutoFollow.aspectMoves(aspect)) e.remove("game_aspect")
        if (aspect == null && !p.getBoolean("stretch_game", true)) e.remove("stretch_game")
        e.putBoolean("auto_moved_3", true).apply()
    }

    /** COMPANION OPENS AS' side panels: PANEL LOOK > GLASS, see-through over the game, which keeps its place (SOLID: the
     * game moves aside). One setting for every game, as on the desktop. */
    var panelGlass: Boolean
        get() = p.getBoolean("panel_glass", false)
        set(v) = p.edit().putBoolean("panel_glass", v).apply()

    /**
     * The one-time move to COMPANION OPENS AS ([com.pokedaisy.app.companion.OpensAs.move]): a COMPANION VIEW saved
     * before it (or the two switches before that) that said how the companion opened gives that opening to COMPANION
     * OPENS AS and becomes GAME ONLY; a profile's or a game's own view moves into that level's own. A player who never
     * picked a view has nothing to move and gets the AUTO layout.
     */
    private fun moveOpens() {
        val e = p.edit()
        if (p.contains("companion_view") || p.contains("companion_window") || p.contains("companion_full_screen")) {
            val m = com.pokedaisy.app.companion.OpensAs.move(companionView)
            e.putInt("companion_view", m.view.id).remove("companion_window").remove("companion_full_screen")
            if (!p.contains("companion_opens")) m.opens?.let { e.putInt("companion_opens", it.id) }
            if (m.glass) e.putBoolean("panel_glass", true)
        }
        for ((k, v) in p.all) {
            if (!k.startsWith("companion_view_") || v !is Int) continue
            val m = com.pokedaisy.app.companion.OpensAs.move(com.pokedaisy.app.companion.CompanionView.of(v))
            val opens = m.opens ?: continue
            val level = k.removePrefix("companion_view_")
            e.putInt(k, m.view.id)
            if (!p.contains("companion_opens_$level")) e.putInt("companion_opens_$level", opens.id)
        }
        e.putBoolean("opens_moved", true).apply()
    }

    /** COMPANION VIEW's wings (BATTLE WINGS, WINGS): how wide they are against how large the game is (SETTINGS > WING
     * ROOM, the desktop's; [com.pokedaisy.app.companion.WingRoom] by id, AUTO by default). */
    var wingRoom: com.pokedaisy.app.companion.WingRoom
        get() = com.pokedaisy.app.companion.WingRoom.of(p.getInt("wing_room", com.pokedaisy.app.companion.WingRoom.AUTO.id))
        set(v) = p.edit().putInt("wing_room", v.id).apply()

    /** One screen held sideways: the white tab at the bottom of the screen's right edge that opens the companion (SETTINGS >
     * COMPANION BUTTON). Off, BACK and the HUD's COMPANION button still open it. */
    var companionTab: Boolean
        get() = p.getBoolean("companion_tab", true)
        set(v) = p.edit().putBoolean("companion_tab", v).apply()

    /** A phone held upright: the companion right under the game, the touch controls at the screen's bottom, instead of
     * the companion along the bottom (SETTINGS > COMPANION; see [PortraitPanel]). A DS game's touch screen takes the
     * companion's place. On by default since 1.3.2 (the user's call): only a player who picked AT BOTTOM keeps it. */
    var portraitCompanionUnderGame: Boolean
        get() = p.getBoolean("portrait_companion_under_game", true)
        set(v) = p.edit().putBoolean("portrait_companion_under_game", v).apply()

    /** SETTINGS > FOLD LAYOUT: a foldable half open lays the game and the companion out on either side of its hinge
     * (TABLETOP: game above, companion below; BOOK: game left, companion right). On by default. */
    var foldLayout: Boolean
        get() = p.getBoolean("fold_layout", true)
        set(v) = p.edit().putBoolean("fold_layout", v).apply()

    /** This device has reported a hinge (a foldable): FOLD LAYOUT's row shows on both screens. */
    var foldSeen: Boolean
        get() = p.getBoolean("fold_seen", false)
        set(v) = p.edit().putBoolean("fold_seen", v).apply()

    /** A phone held upright in a DS game: the touch screen's slot (where the companion goes) as a ratio of the screen's
     * width, kept apart from [portraitCompanionRatio]. 0.76: the DS screen (4:3) over its COMPANION switch, with the touch
     * controls still getting the space below on a 18.5:9 phone (PortraitLayout.padInGap; 0.8 missed it by a few px). */
    var portraitDsRatio: Float
        get() = p.getFloat("portrait_ds_ratio", 0.76f)
        set(v) = p.edit().putFloat("portrait_ds_ratio", v).apply()

    /** A phone held upright: the companion's height, as a ratio of the screen's width (see [PortraitPanel]). */
    /** Upright: the companion hidden under its grip, the game alone (GitHub #125). */
    var portraitCompanionHidden: Boolean
        get() = p.getBoolean("portrait_companion_hidden", false)
        set(v) = p.edit().putBoolean("portrait_companion_hidden", v).apply()

    var portraitCompanionRatio: Float
        // PortraitLayout.DEFAULT_RATIO: the Thor bottom screen's shape (spelled out: ui-preview's data module has no UI).
        get() = p.getFloat("portrait_companion_ratio", 1080f / 1240f)
        set(v) = p.edit().putFloat("portrait_companion_ratio", v).apply()

    /** The companion tabs shown in the bottom screen's tab bar (see
     * [com.pokedaisy.app.companion.COMPANION_TABS]); the rest are
     * reached from its SETTINGS tab. */
    var companionTabs: List<String>
        get() = p.getString("companion_tabs", null)?.split(",")?.filter { it.isNotBlank() }
            ?: com.pokedaisy.app.companion.DEFAULT_COMPANION_TABS
        set(v) = p.edit().putString("companion_tabs", v.joinToString(",")).apply()

    /** HOME TAB's cards, in order ([com.pokedaisy.app.companion.HomeTab]); every game shares them. */
    var homeCards: List<String>
        get() = p.getString("home_cards", null)?.split(",")?.filter { it.isNotBlank() }
            ?: com.pokedaisy.app.companion.HomeTab.DEFAULT_CARDS
        set(v) = p.edit().putString("home_cards", v.joinToString(",")).apply()

    /** HOME TAB's shortcuts, place by place ("" = an empty place). */
    var homeShortcuts: List<String>
        get() = p.getString("home_shortcuts", null)?.split(",")
            ?: com.pokedaisy.app.companion.HomeTab.DEFAULT_SHORTCUTS
        set(v) = p.edit().putString("home_shortcuts", v.joinToString(",")).apply()

    /** Games whose GUIDE notice ("written with AI help, may be wrong") was accepted. */
    fun guideNoticeAccepted(game: String): Boolean = game in guideNoticeGames()
    fun acceptGuideNotice(game: String) =
        p.edit().putString("guide_notice_ok", (guideNoticeGames() + game).joinToString(",")).apply()
    private fun guideNoticeGames(): Set<String> =
        p.getString("guide_notice_ok", null)?.split(",")?.filter { it.isNotBlank() }?.toSet() ?: emptySet()

    /** Display-only ROM name override (keyed by file name); null = use the file name. */
    fun romDisplayName(file: java.io.File): String? = p.getString("romname_${file.name}", null)
    fun setRomDisplayName(file: java.io.File, name: String?) = p.edit().apply {
        if (name.isNullOrBlank()) remove("romname_${file.name}") else putString("romname_${file.name}", name.trim())
    }.apply()

    /**
     * Where the ROM was imported *from* (its original on-device path, best-effort
     * resolved from the picker's content:// URI), so the library can show that
     * instead of the copy under this app's private storage. Null if unknown (e.g.
     * a file dropped directly into the roms/ folder, or picked from a provider
     * with no real filesystem path, like Drive).
     */
    fun romSourcePath(file: java.io.File): String? = p.getString("romsrc_${file.name}", null)
    fun setRomSourcePath(file: java.io.File, path: String?) = p.edit().apply {
        if (path.isNullOrBlank()) remove("romsrc_${file.name}") else putString("romsrc_${file.name}", path)
    }.apply()

    /** Custom folder for game saves (.sav/.srm); null = the app's own files/saves/. */
    var savesDirOverride: String?
        get() = p.getString("saves_dir_override", null)
        set(v) = p.edit().putString("saves_dir_override", v).apply()

    /** Settings > FOLDERS > GAME SAVES > SAVES GO: a new save goes beside its game's ROM (`Game.gba` -> `Game.sav`,
     * the way mGBA, melonDS and most emulators keep it), or in the saves folder ([savesDirOverride]). Beside by
     * default, unless the player had already picked a saves folder. See [SavesLocation.saveFor]. */
    var savesBesideGame: Boolean
        get() = p.getBoolean("saves_beside_game", savesDirOverride.isNullOrBlank())
        set(v) = p.edit().putBoolean("saves_beside_game", v).apply()

    /** More folders to look for a game's save in, after [savesDirOverride] (Settings > FOLDERS >
     * ALSO LOOK IN; see [SavesLocation.saveFor]). New saves still go where SAVES GO says. */
    var extraSaveDirs: List<String>
        get() = p.getString("extra_save_dirs", null)?.split('\n')?.filter { it.isNotBlank() }.orEmpty()
        set(v) = p.edit().putString("extra_save_dirs", v.distinct().joinToString("\n")).apply()

    /** Settings > FOLDERS > SAVE BACKUPS: a backup of the save each time a game starts ([SaveBackups]). */
    /** ADD PC GAMES: the PC's name as Artemis lists it, for the next games added (LinkedGames). */
    var pcHostName: String
        get() = p.getString("pc_host_name", null).orEmpty()
        set(v) = p.edit().putString("pc_host_name", v.trim()).apply()

    /** SETTINGS > LIBRARY > ANDROID GAMES: the device's installed games on Home, opened in their own app (LinkedGames). */
    var androidGames: Boolean
        get() = p.getBoolean("android_games", true)
        set(v) = p.edit().putBoolean("android_games", v).apply()

    /** EXPORT TO ES-DE after every library scan, quietly (EsDeExport; Home > TOOLS, SETTINGS > FOLDERS > UPDATE ES-DE). */
    var esDeAutoExport: Boolean
        get() = p.getBoolean("es_de_auto_export", false)
        set(v) = p.edit().putBoolean("es_de_auto_export", v).apply()

    var saveBackups: Boolean
        get() = p.getBoolean("save_backups", true)
        set(v) = p.edit().putBoolean("save_backups", v).apply()

    /** SAVE BACKUPS' folder for every game's backups; null = a pokedaisy-backups folder beside each save. */
    var saveBackupsDir: String?
        get() = p.getString("save_backups_dir", null)
        set(v) = p.edit().putString("save_backups_dir", v).apply()

    /** FOLDERS > SYNC FOLDER: a folder another app syncs between devices; each game's save is copied there when it
     * closes and offered when it starts ([SaveSync]). Null: off. */
    var saveSyncDir: String?
        get() = p.getString("save_sync_dir", null)?.takeIf { it.isNotBlank() }
        set(v) = p.edit().putString("save_sync_dir", v).apply()

    /** SAVE BACKUPS > KEEP PER GAME: how many backups a game keeps, newest first. */
    var saveBackupsKeep: Int
        get() = p.getInt("save_backups_keep", 10)   // SaveBackups.KEEP
        set(v) = p.edit().putInt("save_backups_keep", v).apply()

    /** [file]'s own save folder (the library menu's SAVE FOLDER); null = [SavesLocation.saveFor]'s search. */
    fun romSaveDir(file: java.io.File): String? = p.getString("romsavedir_${file.name}", null)
    fun setRomSaveDir(file: java.io.File, path: String?) = p.edit().apply {
        if (path.isNullOrBlank()) remove("romsavedir_${file.name}") else putString("romsavedir_${file.name}", path)
    }.apply()

    /** The player's own ROMs folders (first-time setup, the library's +, Settings > FOLDERS > ROMS FOLDERS): their
     * supported games are listed in the library and played in place, and they are rescanned for new ones whenever
     * the library opens. Several, so a player can link just `gba`, `gbc`, `nds` instead of a whole frontend tree,
     * which takes long to look through. Before there could be more than one it was `roms_folder`, read once here. */
    var romsFolders: List<String>
        get() = p.getString("roms_folders", null)?.split('\n')?.filter { it.isNotBlank() }
            ?: listOfNotNull(p.getString("roms_folder", null))
        set(v) = p.edit().putString("roms_folders", v.distinct().joinToString("\n")).remove("roms_folder").apply()

    /** ROMs the player hid from the library (by path; the library menu's HIDE,
     * undone in Settings > HIDDEN GAMES). The file stays where it is, its name,
     * cover and saves too; a folder rescan just doesn't add it back. */
    var hiddenRoms: Set<String>
        get() = p.getString("hidden_roms", null)?.split("\n")?.filter { it.isNotBlank() }?.toSet() ?: emptySet()
        set(v) = p.edit().putString("hidden_roms", v.joinToString("\n")).apply()

    /** The player's favorite games (by path): first in the library whatever its order, a star on each. */
    var favoriteRoms: Set<String>
        get() = p.getString("favorite_roms", null)?.split("\n")?.filter { it.isNotBlank() }?.toSet() ?: emptySet()
        set(v) = p.edit().putString("favorite_roms", v.joinToString("\n")).apply()

    /** PLAYER: FULLDEX (FullDexPlayer): the games (by path) the player plays in their own FullDex app. */
    var fullDexRoms: Set<String>
        get() = p.getString("fulldex_roms", null)?.split("\n")?.filter { it.isNotBlank() }?.toSet() ?: emptySet()
        set(v) = p.edit().putString("fulldex_roms", v.joinToString("\n")).apply()

    /** FullDex's SAVES FOLDER (its own setting, on shared storage), so a save goes over and back; null = not told. */
    var fullDexSavesDir: String?
        get() = p.getString("fulldex_saves_dir", null)
        set(v) = p.edit().putString("fulldex_saves_dir", v).apply()

    /** Crash reports (CrashReports.kt): off until the player opts in. */
    var crashReportsEnabled: Boolean
        get() = p.getBoolean("crash_reports_enabled", false)
        set(v) = p.edit().putBoolean("crash_reports_enabled", v).apply()

    /** The one-time "send crash reports?" ask was shown (answered or not) - never again. */
    var crashReportsAsked: Boolean
        get() = p.getBoolean("crash_reports_asked", false)
        set(v) = p.edit().putBoolean("crash_reports_asked", v).apply()

    /** App opens (process starts) so far - the ask waits for the third. */
    var appOpenCount: Int
        get() = p.getInt("app_open_count", 0)
        set(v) = p.edit().putInt("app_open_count", v).apply()

    /** First-time setup finished or skipped; it only shows while this is false and the library is empty. */
    /** The version whose WHAT'S NEW ([com.pokedaisy.app.companion.WhatsNew]) the Library last showed, or that was
     *  installed fresh (nothing to tell then); null before any. */
    var whatsNewSeen: String?
        get() = p.getString("whats_new_seen", null)
        set(v) = p.edit().putString("whats_new_seen", v).apply()

    /** How long games have run in front, not asleep, on this device (ms): only for the support window's timing. */
    var playMillis: Long
        get() = p.getLong("play_millis", 0L)
        set(v) = p.edit().putLong("play_millis", v).apply()

    /** [playMillis] at which the support window ([com.pokedaisy.app.companion.SupportAsk]) is due; REMIND ME LATER moves it. */
    var supportAskAt: Long
        get() = p.getLong("support_ask_at", com.pokedaisy.app.companion.SupportAsk.FIRST_ASK)
        set(v) = p.edit().putLong("support_ask_at", v).apply()

    /** The support window was answered for good: NO THANKS, or a site picked. */
    var supportAskDone: Boolean
        get() = p.getBoolean("support_ask_done", false)
        set(v) = p.edit().putBoolean("support_ask_done", v).apply()

    /** The Library's one-time EXPAND introduction ([com.pokedaisy.app.companion.ui.ExpandIntro]) has been answered. */
    var expandIntroSeen: Boolean
        get() = p.getBoolean("expand_intro_seen", false)
        set(v) = p.edit().putBoolean("expand_intro_seen", v).apply()

    /** EXPAND's one-time offer in a game it knows (the companion's ExpandIntro) has been answered. */
    var expandGameOfferSeen: Boolean
        get() = p.getBoolean("expand_game_offer_seen", false)
        set(v) = p.edit().putBoolean("expand_game_offer_seen", v).apply()

    var setupDone: Boolean
        get() = p.getBoolean("setup_done", false)
        set(v) = p.edit().putBoolean("setup_done", v).apply()

    /** Settings' RUN SETUP: the library shows setup again the next time it comes back. */
    var setupRequested: Boolean
        get() = p.getBoolean("setup_requested", false)
        set(v) = p.edit().putBoolean("setup_requested", v).apply()

    /** A ThemeSpec.id (Theme.kt's APP_THEMES / SEASONAL_THEMES): 30 = STICKER, the default (DEFAULT_THEME_ID, spelled
     * out: ui-preview's data module has no UI). Only Ropeaway's looks (30-32) are left: every older theme (the
     * game-named ones, PokéDaisy's own, its colour and holiday themes; removed 2026-12-12) reads as the default. */
    var appTheme: Int
        get() = p.getInt("app_theme", 30).let { if (it in 30..32) it else 30 }
        set(v) = p.edit().putInt("app_theme", v).apply()

    /** The theme worn before a limited-time one was picked: back to it once that one's dates are over. */
    var themeBeforeSeasonal: Int
        get() = p.getInt("theme_before_seasonal", 30).let { if (it in 30..32) it else 30 }
        set(v) = p.edit().putInt("theme_before_seasonal", v).apply()

    /** Limited-time themes whose "it's here" popup has shown, as "<theme id>:<first day of its window>" (once a year each). */
    var seasonalThemesShown: Set<String>
        get() = p.getString("seasonal_themes_shown", null)?.split("\n")?.filter { it.isNotBlank() }?.toSet() ?: emptySet()
        set(v) = p.edit().putString("seasonal_themes_shown", v.joinToString("\n")).apply()

    /** SETTINGS > DARK MODE: 0 off (the default: the OPTION screen's white windows), 1 on, 2 AUTO (the device's
     * own light / dark setting). See DarkMode (companion/ui/theme/DarkMode.kt). */
    var darkMode: Int
        get() = p.getInt("dark_mode", 0)
        set(v) = p.edit().putInt("dark_mode", v).apply()

    /** SETTINGS > FONT TYPE: CLEAN (true) puts the companion's words in an easier to read font
     * ([com.pokedaisy.app.companion.ui.theme.CompanionFont]); PIXEL (false) keeps the pixel letters. The desktop's
     * settings.ini font=*clean is the same. */
    /** MY LOOK > APP BACKGROUND: PICTURE (true) or DEFAULT (false), the picture kept either way. */
    var lookAppBackground: Boolean
        get() = p.getBoolean("look_app_bg", true)
        set(v) = p.edit().putBoolean("look_app_bg", v).apply()

    /** MY LOOK > COMPANION BACKGROUND: DEFAULT (0), PICTURE (1) or SAME AS APP (2) ([com.pokedaisy.app.companion.ui.look.LookPictures]). */
    var lookCompanionBackground: Int
        get() = p.getInt("look_companion_bg", 0)
        set(v) = p.edit().putInt("look_companion_bg", v).apply()

    var companionFontClean: Boolean
        get() = p.getBoolean("companion_font_clean", false)
        set(v) = p.edit().putBoolean("companion_font_clean", v).apply()

    /** SETTINGS > MENU SCALE: the home screen, menus and settings in the app's look, in percent (90 to 150 by tens,
     * 100 the usual; RopeScale). The desktop's settings.ini menuscale= is the same. */
    var menuScale: Int
        get() = p.getInt("menu_scale", 100).let { if (it in 90..150 && it % 10 == 0) it else 100 }
        set(v) = p.edit().putInt("menu_scale", v).apply()

    /** User-supplied SteamGridDB API key (Settings > Cover Art) — see
     * [SteamGridDbClient]. Null/blank = cover-art fetching is off; nothing is
     * ever bundled in the APK, only fetched live and cached under
     * `files/covers/` once a key is set. */
    var steamGridDbApiKey: String?
        get() = p.getString("steamgriddb_api_key", null)
        set(v) = p.edit().putString("steamgriddb_api_key", v?.trim()?.takeIf { it.isNotEmpty() }).apply()

    /** The player's RetroAchievements *Web API* key (retroachievements.org > Settings - not
     * the sign-in token), entered in Settings > Cover Art: box art covers
     * ([RetroAchievements.gameBoxArtUrl]). Null = none. */
    var raWebApiKey: String?
        get() = p.getString("ra_web_api_key", null)
        set(v) = p.edit().putString("ra_web_api_key", v?.trim()?.takeIf { it.isNotEmpty() }).apply()

    /** The player's screenscraper.fr account (Settings > ScreenScraper, setup, the update's popup;
     * read as `screenScraperAccount`, ScreenScraperClient.kt). Its API has no login token, so the
     * password is kept here (private prefs) and sent with each call; never logged. */
    var screenScraperUser: String?
        get() = p.getString("ss_user", null)
        set(v) = p.edit().putString("ss_user", v?.trim()?.takeIf { it.isNotEmpty() }).apply()
    var screenScraperPassword: String?
        get() = p.getString("ss_password", null)
        set(v) = p.edit().putString("ss_password", v?.takeIf { it.isNotEmpty() }).apply()

    /** ScreenScraper also downloads each game's video (a few MB each) for the launcher's media screen. */
    var screenScraperVideos: Boolean
        get() = p.getBoolean("ss_videos", true)
        set(v) = p.edit().putBoolean("ss_videos", v).apply()

    /** The update's "set up ScreenScraper?" popup has been shown (whatever the answer): only once. */
    var screenScraperAsked: Boolean
        get() = p.getBoolean("ss_asked", false)
        set(v) = p.edit().putBoolean("ss_asked", v).apply()

    /** With a second screen, the library is the launcher: the game list on one screen, the focused
     * game's media on the other ([LauncherScreen]). Off = the classic library on the main screen. */
    var dualScreenLauncher: Boolean
        get() = p.getBoolean("dual_screen_launcher", true)
        set(v) = p.edit().putBoolean("dual_screen_launcher", v).apply()

    /** The launcher's X: the game list on the second screen and the media on the main one. */
    var launcherSwapped: Boolean
        get() = p.getBoolean("launcher_swapped", false)
        set(v) = p.edit().putBoolean("launcher_swapped", v).apply()

    private companion object {
        const val RECENT_CAP = 10   // more than the 3 shown, so deleted ROMs don't starve the row
    }
}

/** DS RESOLUTION's highest scale ([Prefs.dsResolution]). */
const val DS_RESOLUTION_MAX = 8

/** 3DS RESOLUTION's highest scale ([Prefs.n3dsResolution]) and where it starts. */
const val N3DS_RESOLUTION_MAX = 6
const val N3DS_RESOLUTION_DEFAULT = 3

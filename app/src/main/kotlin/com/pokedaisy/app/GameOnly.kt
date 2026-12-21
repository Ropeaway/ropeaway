package com.pokedaisy.app

import android.content.Context
import android.content.SharedPreferences

/**
 * THIS GAME ONLY (the companion's SETTINGS > APP), as on the desktop: the game that's running gets its own settings.
 * Turned on, the settings as they stand are copied into a store of the game's own (`game_only_<id>`), and while that
 * game runs every setting [Prefs] reads or writes goes to it; your other games keep your usual ones. What isn't a
 * setting of the game's stays shared ([isShared]): your buttons, hotkeys, touch controls, rumble, power profile,
 * RESUME GAMES, RECAP ON START, the library and HOME, accounts, folders and everything the app keeps per game or per
 * file (play history, hunts, covers, nuzlocke runs...). Turned off, the game's store is forgotten.
 */
object GameOnly {
    /** The running game's id (its CRC), set by the game screen while it runs; null outside a game. */
    @Volatile var gameId: String? = null
        private set

    /** The running game's own store while THIS GAME ONLY is on for it, else null. */
    @Volatile private var store: SharedPreferences? = null

    private fun main(context: Context) = context.getSharedPreferences(MAIN, Context.MODE_PRIVATE)
    private fun storeOf(context: Context, id: String) = context.getSharedPreferences("game_only_$id", Context.MODE_PRIVATE)
    private fun flag(id: String) = "game_only_on_$id"

    /** A game starts: its own settings come into use when THIS GAME ONLY is on for it. */
    fun begin(context: Context, id: String) {
        gameId = id
        store = if (main(context).getBoolean(flag(id), false)) storeOf(context, id) else null
    }

    /** The game ends: back to the usual settings. */
    fun end() {
        gameId = null
        store = null
    }

    /** Whether THIS GAME ONLY is on for the running game. */
    fun isOn(): Boolean = store != null

    /** THIS GAME ONLY for the running game: on copies the usual settings into its own store; off forgets that store. */
    fun set(context: Context, on: Boolean) {
        val id = gameId ?: return
        val m = main(context)
        val s = storeOf(context, id)
        if (on) {
            val e = s.edit()
            for ((k, v) in m.all) {
                if (isShared(k)) continue
                when (v) {
                    is Boolean -> e.putBoolean(k, v)
                    is Int -> e.putInt(k, v)
                    is Long -> e.putLong(k, v)
                    is Float -> e.putFloat(k, v)
                    is String -> e.putString(k, v)
                }
            }
            e.apply()
            m.edit().putBoolean(flag(id), true).apply()
            store = s
        } else {
            store = null
            val e = s.edit()
            for (k in s.all.keys) e.remove(k)
            e.apply()
            m.edit().remove(flag(id)).apply()
        }
    }

    /** The store a key is read from and written to: the game's own for its settings while on, else [main]. */
    internal fun storeFor(main: SharedPreferences, key: String): SharedPreferences =
        store?.takeIf { !isShared(key) } ?: main

    /** Keys that are the same for every game, THIS GAME ONLY or not (the desktop's list, and the app's own records). */
    fun isShared(key: String): Boolean =
        key in SHARED || SHARED_PREFIXES.any { key.startsWith(it) }

    const val MAIN = "pokedaisy"

    private val SHARED = setOf(
        "last_rom", "recent_roms", "app_language", "rumble", "auto_resume", "recap_on_start", "weekly_challenges", "hotkeys_enabled",
        "extra_save_dirs", "fold_seen", "ow_new_details_added", "opens_moved", "overworld_moved", "battle_moved",
        "auto_moved", "auto_moved_3", "saves_beside_game", "app_open_count", "play_millis", "favorite_roms", "hidden_roms",
        "seasonal_themes_shown", "theme_before_seasonal", "data_packs", "dual_screen_launcher", "launcher_swapped",
        "guide_notice_ok", "light_companion_measured_v2", "battle_style_asked", "docked", "ui_size_docked",
    )

    private val SHARED_PREFIXES = listOf(
        // the desktop's shared settings: buttons, hotkeys, touch controls, power profile, updates
        "touch_", "hotkey", "keys_", "power_", "update",
        // the library, HOME, accounts, folders, setup, tips and NEW tags
        "library_", "home_", "ra_", "ss_", "steamgriddb", "roms_", "save_", "saves_", "fulldex", "setup_", "tip",
        "new_feature", "whats_new", "expand_", "crash_reports", "support_ask", "coop_",
        // what the app keeps per game or per file
        "game_only_", "played_", "last_played_", "cover_", "favorite_items_", "hunts_", "nuzlocke", "romname_",
        "romsavedir_", "romsrc_", "spoiler", "player_look_", "text_look_", "ff_menu_", "play_status", "missions",
    )

    /** [Prefs]' view of its file: each key from [storeFor]'s store. */
    class Store(private val main: SharedPreferences) {
        fun getString(k: String, d: String?): String? = storeFor(main, k).getString(k, d)
        fun getInt(k: String, d: Int): Int = storeFor(main, k).getInt(k, d)
        fun getLong(k: String, d: Long): Long = storeFor(main, k).getLong(k, d)
        fun getFloat(k: String, d: Float): Float = storeFor(main, k).getFloat(k, d)
        fun getBoolean(k: String, d: Boolean): Boolean = storeFor(main, k).getBoolean(k, d)
        fun contains(k: String): Boolean = storeFor(main, k).contains(k)
        /** Every key as it reads now: the usual ones, the game's own over them. */
        val all: Map<String, *> get() {
            val out = HashMap<String, Any?>(main.all)
            store?.all?.forEach { (k, v) -> if (!isShared(k)) out[k] = v }
            return out
        }
        fun edit() = Editor(main)
    }

    /** Writes, each to its key's store ([storeFor]) when applied. */
    class Editor(private val main: SharedPreferences) {
        private val ops = ArrayList<Pair<String, (SharedPreferences.Editor) -> Unit>>()
        private fun op(k: String, f: (SharedPreferences.Editor) -> Unit): Editor { ops += k to f; return this }
        fun putString(k: String, v: String?) = op(k) { it.putString(k, v) }
        fun putInt(k: String, v: Int) = op(k) { it.putInt(k, v) }
        fun putLong(k: String, v: Long) = op(k) { it.putLong(k, v) }
        fun putFloat(k: String, v: Float) = op(k) { it.putFloat(k, v) }
        fun putBoolean(k: String, v: Boolean) = op(k) { it.putBoolean(k, v) }
        fun remove(k: String) = op(k) { it.remove(k) }
        fun apply() { write(commit = false) }
        fun commit(): Boolean = write(commit = true)
        private fun write(commit: Boolean): Boolean {
            val editors = LinkedHashMap<SharedPreferences, SharedPreferences.Editor>()
            for ((k, f) in ops) f(editors.getOrPut(storeFor(main, k)) { storeFor(main, k).edit() })
            ops.clear()
            var ok = true
            for (e in editors.values) if (commit) ok = e.commit() && ok else e.apply()
            return ok
        }
    }
}

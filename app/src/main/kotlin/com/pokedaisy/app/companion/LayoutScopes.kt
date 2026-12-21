package com.pokedaisy.app.companion

/**
 * LAYOUT FOR: the layout settings (COMPANION VIEW, COMPANION OPENS AS, OVERWORLD and BATTLE with their details, pins and card places) can be set Global, for a console
 * profile (GBA, GB/GBC, NDS, 3DS, FAN RPG) or for one game, and the most specific level that has a value wins. A level
 * with no value of its own follows the level above it, and can be made to follow it again.
 *
 * The desktop keeps the same levels, ids and order (3ds/core/pd_layout_scope.h). Here each level is a preference key:
 * Global is the setting's own key ([Key.pref], `companion_view`), a profile's adds its id (`companion_view_gba`) and a
 * game's its CRC, as `zoom_<crc>` does (`companion_view_1a2b3c4d`). A player's COMPANION VIEW from before stays Global:
 * Android never kept one per game, so nothing has to move.
 */
object LayoutScopes {
    enum class Profile(val id: String, val label: String) {
        GBA("gba", "GBA"), GB("gb", "GB/GBC"), NDS("nds", "NDS"), N3DS("3ds", "3DS"), FAN("fan", "FAN RPG"),
    }

    /** The levels, least specific first. [AUTO] sits above Global for a key whose Global can follow it ([Key.autoAbove]):
     * the AUTO layout's pick, which the app works out; it is never one of LAYOUT FOR's levels. */
    enum class Level(val id: String) { AUTO("auto"), GLOBAL("global"), PROFILE("profile"), GAME("game") }

    /** A layout setting: its id (the desktop's) and its Global preference key; [count] values, 0 until [count].
     * [autoAbove]: Global has no value of its own until one is picked, and follows AUTO (COMPANION OPENS AS, OVERWORLD,
     * BATTLE). */
    enum class Key(val id: String, val pref: String, val count: Int, val autoAbove: Boolean = false) {
        VIEW("view", "companion_view", CompanionView.entries.size),
        OPENS("opens", "companion_opens", OpensAs.entries.size, autoAbove = true),
        /** OVERWORLD ([Overworld] by id), its details (a bit per [OwDetail]) and the wings' pins (two bits a detail). */
        OVERWORLD("overworld", "overworld", Overworld.entries.size, autoAbove = true),
        OW_DETAILS("details", "overworld_details", OwDetail.ALL + 1),
        OW_SIDES("sides", "overworld_sides", OwDetail.SIDES_COUNT),
        /** BATTLE ([Battle] by id), BATTLE WINGS' details (a bit per [BtDetail]), their pins (two bits a detail) and
         * FULL SCREEN CARDS' places ([BtCards]). */
        BATTLE("battle", "battle", Battle.entries.size, autoAbove = true),
        BT_DETAILS("battle_details", "battle_details", BtDetail.ALL + 1),
        BT_SIDES("battle_sides", "battle_sides", BtDetail.SIDES_COUNT),
        BT_CARDS("cards", "battle_cards", BtCards.COUNT),
    }

    /** A value that follows AUTO (a key with [Key.autoAbove] that no level has one of): the AUTO layout's pick shows. */
    const val AUTO = -1

    /** Where the levels are: the game's profile (null in the library's Global) and its CRC (null with no game). */
    data class Where(val profile: Profile?, val game: String?) {
        companion object {
            val GLOBAL = Where(null, null)
        }
    }

    /** The stored values: a preference by key (null: not there). [com.pokedaisy.app.Prefs] is one. */
    interface Store {
        fun layoutInt(key: String): Int?
        fun setLayoutInt(key: String, v: Int?)
    }

    /** The profile of a game type: both 3DS players share the 3DS profile. */
    fun profileOf(kind: ScreenRows.Kind): Profile = when (kind) {
        ScreenRows.Kind.GBA -> Profile.GBA
        ScreenRows.Kind.GB -> Profile.GB
        ScreenRows.Kind.NDS -> Profile.NDS
        ScreenRows.Kind.N3DS, ScreenRows.Kind.NATIVE_3DS -> Profile.N3DS
        ScreenRows.Kind.FAN -> Profile.FAN
    }

    /** The preference key a level keeps [key] under; null for a level that isn't there. */
    fun prefKey(key: Key, level: Level, where: Where): String? = when (level) {
        Level.AUTO -> null
        Level.GLOBAL -> key.pref
        Level.PROFILE -> where.profile?.let { "${key.pref}_${it.id}" }
        Level.GAME -> where.game?.takeIf { it.isNotEmpty() }?.let { "${key.pref}_$it" }
    }

    fun there(level: Level, where: Where) = prefKey(Key.VIEW, level, where) != null

    /** LAYOUT FOR's levels, in order: Global, the profile with one, the game with one. */
    fun levels(where: Where): List<Level> = Level.entries.filter { it != Level.AUTO && there(it, where) }

    /** LAYOUT FOR's next level, round again. */
    fun next(level: Level, where: Where): Level = levels(where).let { l -> l[(l.indexOf(level).coerceAtLeast(0) + 1) % l.size] }

    /** What a level is called on screen: GLOBAL, GBA PROFILE, THIS GAME. */
    fun levelName(level: Level, where: Where): String = when {
        level == Level.AUTO -> "AUTO"
        level == Level.PROFILE && where.profile != null -> "${where.profile.label} PROFILE"
        level == Level.GAME -> "THIS GAME"
        else -> "GLOBAL"
    }

    /** The level FOLLOW ... AGAIN names for [level]: the one right above it that is there (AUTO above Global, for a key
     * that can follow it). */
    fun above(level: Level, where: Where, key: Key = Key.VIEW): Level = when {
        level == Level.GAME && where.profile != null -> Level.PROFILE
        level == Level.GLOBAL && key.autoAbove -> Level.AUTO
        else -> Level.GLOBAL
    }

    /** A level's own value of [key], null when it follows (Global: [global], its setting as read; for a key that can
     * follow AUTO, null while it does). */
    fun own(store: Store, key: Key, level: Level, where: Where, global: Int): Int? = when (level) {
        Level.AUTO -> null
        Level.GLOBAL -> global.takeIf { !key.autoAbove || it in 0 until key.count }
        else -> prefKey(key, level, where)?.let { store.layoutInt(it) }?.takeIf { it in 0 until key.count }
    }

    /** The value [level] gives (its own, or the one above's) and the level it comes from: for a key that can follow
     * AUTO, [AUTO] from [Level.AUTO] when no level has one. */
    fun valueAt(store: Store, key: Key, level: Level, where: Where, global: Int): Pair<Int, Level> {
        for (l in Level.entries.reversed()) {
            if (l.ordinal > level.ordinal || l == Level.AUTO) continue
            own(store, key, l, where, global)?.let { return it to l }
        }
        return if (key.autoAbove) AUTO to Level.AUTO else global to Level.GLOBAL
    }

    /** The value in use: the most specific level that has one. */
    fun inUse(store: Store, key: Key, where: Where, global: Int) = valueAt(store, key, Level.GAME, where, global)

    /** Sets a profile's or game's own value (null: it follows the level above again). Global is the setting's own. */
    fun set(store: Store, key: Key, level: Level, where: Where, v: Int?) {
        if (level == Level.GLOBAL) return
        val k = prefKey(key, level, where) ?: return
        store.setLayoutInt(k, v?.takeIf { it in 0 until key.count })
    }

    /** The level LAYOUT FOR starts at in a game: where the COMPANION VIEW in use comes from, so a change shows at once. */
    fun startLevel(store: Store, where: Where, global: Int): Level = inUse(store, Key.VIEW, where, global).second
}

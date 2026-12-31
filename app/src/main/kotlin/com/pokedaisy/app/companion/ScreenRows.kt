package com.pokedaisy.app.companion

/**
 * SCREEN rows per game type: which display and layout rows do something for which kind of game, so SETTINGS shows a
 * row only where it works (a GBA game has no DS LAYOUT). The desktop keeps a table with the same ids
 * (3ds/core/pd_screen_rows.h), each app marking where its own players read a row. Hidden rows keep their saved values:
 * this only decides what is drawn.
 *
 * The library's SETTINGS has no running game, so it asks with the kinds of game the library holds ([kindOf]); a game's
 * own SETTINGS asks with that game's kind. The rows marked ONLY SOMETIMES in the display audit (AUTO ZOOM IN, LOOK
 * AROUND, OVERLAY, SMOOTHING, WING ROOM) also need the running game's state, which [CompanionSettings] says.
 */
object ScreenRows {
    enum class Kind(val id: String) { GBA("gba"), GB("gb"), NDS("nds"), N3DS("n3ds"), NATIVE_3DS("native"), FAN("fan") }

    enum class Row(val id: String, val kinds: Set<Kind>) {
        DS_RESOLUTION("ds_resolution", setOf(Kind.NDS)),
        DS_CPU_BOOST("ds_cpu_boost", setOf(Kind.NDS)),
        DS_LAYOUT("ds_layout", setOf(Kind.NDS)),
        // The 3DS player on Azahar; the native one has its own fixed layout.
        N3DS_LAYOUT("n3ds_layout", setOf(Kind.N3DS)),
        N3DS_RESOLUTION("n3ds_resolution", setOf(Kind.N3DS)),
        N3DS_CORE("n3ds_core", setOf(Kind.N3DS)),
        TOUCH_GROWS("touch_grows", setOf(Kind.NDS, Kind.N3DS)),
        AUTO_ZOOM("auto_zoom", setOf(Kind.GBA, Kind.GB, Kind.NDS)),
        LOOK_AROUND("look_around", setOf(Kind.GBA, Kind.GB, Kind.NDS)),
        OVERLAY("overlay", setOf(Kind.GBA, Kind.GB, Kind.NDS)),
        SMOOTHING("smoothing", setOf(Kind.GBA, Kind.GB, Kind.NDS)),
        // The 3DS player keeps its wings at AUTO.
        WING_ROOM("wing_room", setOf(Kind.GBA, Kind.GB, Kind.NDS)),
    }

    /** Whether [row] does something for any of [kinds]. No kinds known (an empty library): every row, as before. */
    fun shown(row: Row, kinds: Set<Kind>): Boolean = kinds.isEmpty() || kinds.any { it in row.kinds }

    /** The kinds of game in a library of (file name, is a folder) entries; empty (every row) when one can't be told
     * from its name, such as a zip, or when the library is empty. */
    fun libraryKinds(entries: List<Pair<String, Boolean>>): Set<Kind> {
        val kinds = entries.map { (name, dir) -> kindOf(name, dir) }
        return if (null in kinds) emptySet() else kinds.filterNotNull().toSet()
    }

    /** The kind of game a library entry is, by its file (a folder is a fan game); null for one it can't tell. */
    fun kindOf(name: String, isDirectory: Boolean): Kind? = if (isDirectory) Kind.FAN else when (name.substringAfterLast('.', "").lowercase()) {
        "gba", "agb", "bin" -> Kind.GBA
        "gb", "gbc" -> Kind.GB
        "nds" -> Kind.NDS
        "3ds", "cci" -> Kind.N3DS
        else -> null
    }
}

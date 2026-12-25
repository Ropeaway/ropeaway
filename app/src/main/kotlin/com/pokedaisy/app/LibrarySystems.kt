package com.pokedaisy.app

/**
 * SETTINGS > LIBRARY > SYSTEMS ON HOME: which systems' games Home lists, for good (FILTER narrows one view for now).
 * A system turned off leaves Home whole: its games, its tab, search and the launcher's list. Files, saves, covers and
 * play time stay as they are. The desktop's page is the same (linux/main.c, systems_screen).
 */
object LibrarySystems {
    /** The page's rows, consoles first, oldest first ([LibraryOrder]'s tabs). */
    enum class System(val category: RomCategory, val label: String, val app: Boolean = false) {
        GB(RomCategory.GB, "GAME BOY"),
        GBC(RomCategory.GBC, "GAME BOY COLOR"),
        GBA(RomCategory.GBA, "GAME BOY ADVANCE"),
        NDS(RomCategory.NDS, "DS"),
        N3DS(RomCategory.N3DS, "3DS"),
        SWITCH(RomCategory.SWITCH, "NINTENDO SWITCH"),
        FAN(RomCategory.PC, "FAN GAMES"),
        ANDROID(RomCategory.ANDROID, "ANDROID GAMES", app = true),
        STREAM(RomCategory.STREAM, "GAMES ON YOUR PC", app = true),
        CLOUD(RomCategory.CLOUD, "GEFORCE NOW", app = true),
    }

    /** The systems off, from the saved names ([Prefs.librarySystemsOff]) and ANDROID GAMES' own switch. */
    fun off(saved: Set<String>, androidGames: Boolean): Set<RomCategory> =
        System.entries.filter { if (it == System.ANDROID) !androidGames else it.name in saved }.mapTo(HashSet()) { it.category }

    /** [platform] shows on Home. Null (the title pass hasn't read the file yet) shows. */
    fun shows(platform: RomCategory?, off: Set<RomCategory>): Boolean = platform == null || platform !in off

    /** The row's value: how many of the systems are on ("7 / 10"), or null for all of them. */
    fun count(off: Set<RomCategory>): String? = if (off.isEmpty()) null else "${System.entries.size - off.size} / ${System.entries.size}"
}

package com.pokedaisy.app

/**
 * SETTINGS > APP > SETUP DOCTOR: one page that checks what a new setup trips on (game folders and file access, where
 * saves go, free space, controllers, the graphics, games the companion doesn't know, cover art, updates) and says,
 * row by row, all right / worth a look / a problem, with a fix where the app can make one. COPY REPORT puts the lot on
 * the clipboard as text to paste in a help channel: file names, SHA-1s and folders only (the home folder as ~), never
 * a ROM's or a save's contents.
 *
 * The model only (no Android calls: unit-tested, and drawn by ui-preview): [SetupDoctorFacts] gathers the [Facts] on
 * the device. The desktop's linux/setup_doctor.c words its rows, summary and report the same way.
 */
object SetupDoctor {
    enum class Status { OK, WARN, BAD, INFO }

    enum class Group(val title: String) {
        GAMES("Games"), SAVES("Saves and folders"), CONTROLS("Controls"), SCREEN("Screen"), SYSTEMS("Consoles"), APP("App"),
    }

    /** What picking a row does: the activity knows how. */
    enum class Fix { NONE, FOLDERS, ALL_FILES, PLAY_ONLY, COVERS, COVER_KEYS, SAVES_FOLDER, UPDATE }

    data class Check(
        val group: Group, val status: Status, val label: String, val value: String,
        val fix: Fix = Fix.NONE, val fixWord: String = "", val detail: String = "",
    ) {
        val fixable get() = fix != Fix.NONE && fixWord.isNotEmpty()
    }

    /** A game in the report's list: its file, its folder (home as ~), its SHA-1 ("" when it wasn't worked out). */
    data class Game(val file: String, val folder: String, val sha1: String = "")

    /** A game folder as the device sees it. */
    data class Folder(val path: String, val exists: Boolean, val readable: Boolean)

    /** What the device says, gathered off the UI thread ([SetupDoctorFacts.gather]). */
    data class Facts(
        val folders: List<Folder> = emptyList(),
        /** Android 11 and newer: All files access, which reading a folder by its path needs. */
        val allFilesAccess: Boolean = true,
        val games: Int = 0,
        val gba: Int = 0, val gb: Int = 0, val ds: Int = 0,
        val fullySupported: Int = 0, val partly: Int = 0,
        val playOnly: List<Game> = emptyList(),
        val withoutCover: Int = 0,
        val coverKeySaved: Boolean = false,
        val savesFolder: String = "", val savesWritable: Boolean = true, val savesCustom: Boolean = false,
        val freeMb: Long = -1,
        val controllers: List<String> = emptyList(),
        val glEs: String = "", val gles3: Boolean = true, val gles32: Boolean = true,
        val screens: Int = 1,
        val fanGamesBuiltIn: Boolean = false,
        val version: String = "", val android: String = "",
        val updateAvailable: String? = null, val checkingUpdates: Boolean = false,
        val raSignedIn: Boolean = false,
    )

    const val DOT_OK = 0xFF3E9B5A
    const val DOT_WARN = 0xFFD99A2B
    const val DOT_BAD = 0xFFD2483F
    const val DOT_INFO = 0xFF9A9A9A

    fun dotColor(s: Status): Long = when (s) {
        Status.OK -> DOT_OK
        Status.WARN -> DOT_WARN
        Status.BAD -> DOT_BAD
        Status.INFO -> DOT_INFO
    }

    /** Every row, in the page's order. */
    fun checks(f: Facts): List<Check> = buildList {
        val g = Group.GAMES
        // ---- Games ----
        val missing = f.folders.filter { !it.exists }
        val unreadable = f.folders.filter { it.exists && !it.readable }
        when {
            f.folders.isEmpty() -> add(
                if (f.games > 0) Check(g, Status.OK, "Game folders", "None added",
                    detail = "Your games were added one by one. Add a folder in ROMS FOLDERS to play everything in it.")
                else Check(g, Status.BAD, "Game folders", "None added", Fix.FOLDERS, "Add",
                    "Add the folder your games are in: Ropeaway looks through it and the folders inside it."),
            )
            unreadable.isNotEmpty() && !f.allFilesAccess -> add(Check(g, Status.BAD, "File access", "Not allowed", Fix.ALL_FILES, "Allow",
                "Android needs All files access before Ropeaway can read your game folders. Allow it, then come back."))
            missing.isNotEmpty() -> add(Check(g, Status.BAD, "Game folders", "${missing.size} of ${f.folders.size} missing", Fix.FOLDERS, "Fix",
                "Not found: ${missing.first().path}. An SD card that isn't in, or a folder that moved: add it again or remove it."))
            unreadable.isNotEmpty() -> add(Check(g, Status.BAD, "Game folders", "${unreadable.size} can't be read", Fix.FOLDERS, "Fix",
                "Ropeaway can't read ${unreadable.first().path}. Pick the folder again in ROMS FOLDERS."))
            else -> add(Check(g, Status.OK, "Game folders", plural(f.folders.size, "folder") + ", all found"))
        }
        if (f.games == 0) add(Check(g, Status.BAD, "Games found", "None yet", Fix.FOLDERS, "Add",
            "Ropeaway plays .gba, .gb, .gbc and .nds files. Add the folder they are in."))
        else {
            val kinds = listOf(f.gba to "GBA", f.gb to "GB", f.ds to "DS").filter { it.first > 0 }.joinToString(", ") { "${it.first} ${it.second}" }
            add(Check(g, Status.OK, "Games found", "${f.games}: $kinds"))
            add(Check(g, Status.OK, "Companion", "${f.fullySupported} full, ${f.partly} partly"))
        }
        if (f.playOnly.isNotEmpty()) add(Check(g, Status.WARN, "Play only", plural(f.playOnly.size, "game"), Fix.PLAY_ONLY, "List",
            "These play, but the companion doesn't know them yet: no PARTY, BAG or GUIDE. A hack's new version or an unknown hack. COPY REPORT lists their SHA-1s to ask for support."))
        if (f.games > 0) add(
            when {
                f.withoutCover == 0 -> Check(g, Status.OK, "Cover art", "Every game has some")
                f.coverKeySaved -> Check(g, Status.WARN, "Cover art", "${f.withoutCover} without", Fix.COVERS, "Fetch",
                    "Looks for the missing covers now with your saved keys.")
                else -> Check(g, Status.WARN, "Cover art", "${f.withoutCover} without", Fix.COVER_KEYS, "Set up",
                    "Covers come with a free RetroAchievements or SteamGridDB key: COVER ART has where to get one.")
            },
        )
        // ---- Saves and folders ----
        val s = Group.SAVES
        add(
            if (f.savesWritable) Check(s, Status.OK, "Saves", if (f.savesCustom) "Your folder, writable" else "Beside each game, writable")
            else Check(s, Status.BAD, "Saves", "Can't write", Fix.SAVES_FOLDER, "Fix",
                if (f.savesCustom) "${f.savesFolder} can't be written, so games can't save. Pick another folder in GAME SAVES."
                else "Saves go beside their game, but ${f.savesFolder} can't be written (an SD card's folder often can't). Pick a saves folder in GAME SAVES."),
        )
        add(
            when {
                f.freeMb < 0 -> Check(s, Status.INFO, "Free space", "Unknown")
                f.freeMb < 1024 -> Check(s, if (f.freeMb < 200) Status.BAD else Status.WARN, "Free space", sizeWords(f.freeMb),
                    detail = "Little room left: states and backups need space, and a full storage can cut a save short.")
                else -> Check(s, Status.OK, "Free space", sizeWords(f.freeMb))
            },
        )
        // ---- Controls ----
        val c = Group.CONTROLS
        add(
            when (f.controllers.size) {
                0 -> Check(c, Status.INFO, "Controller", "Touch only",
                    detail = "No controller found. The touch buttons play; pair a pad and it is picked up as it connects.")
                1 -> Check(c, Status.OK, "Controller", f.controllers[0])
                else -> Check(c, Status.OK, "Controllers", "${f.controllers.size}: ${f.controllers[0]} and more")
            },
        )
        // ---- Screen ----
        val sc = Group.SCREEN
        add(
            if (f.gles3) Check(sc, Status.OK, "Graphics", f.glEs.ifEmpty { "OpenGL ES 3" })
            else Check(sc, Status.WARN, "Graphics", f.glEs.ifEmpty { "OpenGL ES 2" },
                detail = "An older GPU: SHADERS > SMOOTHING and the DS's sharper resolution are off. Games still play."),
        )
        add(Check(sc, Status.INFO, "Screens", if (f.screens >= 2) "${f.screens}: the companion gets its own" else "1"))
        // ---- Consoles ----
        val y = Group.SYSTEMS
        add(Check(y, Status.OK, "GBA and Game Boy", "Built in, no BIOS file needed"))
        add(
            if (f.gles32 || f.ds == 0) Check(y, Status.OK, "DS", "Built in, no BIOS or firmware needed")
            else Check(y, Status.OK, "DS", "Built in, standard resolution"),
        )
        add(Check(y, Status.INFO, "3DS", "Windows and Linux only"))
        add(Check(y, if (f.fanGamesBuiltIn) Status.OK else Status.INFO, "PC fan games", if (f.fanGamesBuiltIn) "Built in" else "Not in this build"))
        // ---- App ----
        val a = Group.APP
        add(Check(a, Status.INFO, "Version", "${f.version} on ${f.android}"))
        add(
            when {
                f.updateAvailable != null -> Check(a, Status.WARN, "Updates", "${f.updateAvailable} is out", Fix.UPDATE, "Update",
                    "A newer Ropeaway is out: problems may be fixed in it already.")
                f.checkingUpdates -> Check(a, Status.OK, "Updates", "Checking")
                else -> Check(a, Status.OK, "Updates", "Up to date")
            },
        )
        add(Check(a, Status.INFO, "RetroAchievements", if (f.raSignedIn) "Signed in" else "Not signed in"))
    }

    /** The page's top line: "All clear", or "1 problem and 2 things to look at. 2 can be fixed here: pick the row." */
    fun summary(checks: List<Check>): String {
        val bad = checks.count { it.status == Status.BAD }
        val warn = checks.count { it.status == Status.WARN }
        val fixable = checks.count { (it.status == Status.BAD || it.status == Status.WARN) && it.fixable }
        if (bad == 0 && warn == 0) return "All clear: everything Ropeaway needs is in place."
        val parts = listOfNotNull(
            if (bad > 0) "$bad problem" + (if (bad == 1) "" else "s") else null,
            if (warn > 0) "$warn thing" + (if (warn == 1) "" else "s") + " to look at" else null,
        ).joinToString(" and ")
        return if (fixable > 0) "$parts. $fixable can be fixed here: pick the row." else "$parts. Pick a row to see what to do."
    }

    /** The worst status in a group (INFO rows don't count): its title's dot. */
    fun worst(checks: List<Check>, group: Group): Status? =
        checks.filter { it.group == group && it.status != Status.INFO }.maxByOrNull { it.status.rank }?.status

    private val Status.rank get() = when (this) { Status.OK -> 0; Status.WARN -> 1; Status.BAD -> 2; Status.INFO -> -1 }

    private fun mark(s: Status) = when (s) { Status.OK -> "[ok]"; Status.WARN -> "[!!]"; Status.BAD -> "[XX]"; Status.INFO -> "[--]" }

    /** The report as text for a help channel, in a ``` block: the same layout as the desktop's (linux/setup_doctor.c). */
    fun report(checks: List<Check>, head: String, playOnly: List<Game>, listMax: Int = 64): String = buildString {
        append("```\nRopeaway setup report\n")
        if (head.isNotEmpty()) append(head).append('\n')
        append(summary(checks)).append('\n')
        for (group in Group.entries) {
            val rows = checks.filter { it.group == group }
            if (rows.isEmpty()) continue
            append('\n').append(group.title).append('\n')
            rows.forEach { append(mark(it.status)).append(' ').append(it.label).append(": ").append(it.value).append('\n') }
        }
        if (playOnly.isNotEmpty()) {
            append("\nGames with no companion (file, SHA-1, folder) (${playOnly.size}):\n")
            playOnly.take(listMax).forEach { append("  ${it.file}  ${it.sha1.ifEmpty { "-" }}  ${it.folder}\n") }
            if (playOnly.size > listMax) append("  ... and ${playOnly.size - listMax} more\n")
        }
        append("```\n")
    }

    /** PATH with HOME at its start written as "~" (a report never names the user's account or storage). */
    fun tilde(path: String, home: String?): String {
        val h = home?.trimEnd('/', '\\').orEmpty()
        if (h.isEmpty() || !path.startsWith(h, ignoreCase = true)) return path
        val rest = path.substring(h.length)
        return if (rest.isEmpty() || rest[0] == '/' || rest[0] == '\\') "~$rest" else path
    }

    fun sizeWords(mb: Long): String = when {
        mb < 0 -> "unknown"
        mb < 1024 -> "$mb MB"
        else -> String.format(java.util.Locale.ROOT, "%.1f GB", mb / 1024.0)
    }

    private fun plural(n: Int, word: String) = "$n $word" + if (n == 1) "" else "s"
}

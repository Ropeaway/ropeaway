package com.pokedaisy.app

import java.io.File

/**
 * Games Home lists that live in another app: Android games installed on the device (and, later, GeForce NOW games
 * and games streamed from the player's PC). Each is a small text file in the app's own storage, a ".ropelink", so
 * Home treats it like any other game file: its name, cover, favorite, PLAY STATUS, hiding and sorting all work by path.
 * Nothing in the player's folders is touched.
 * The Android side (listing the installed games, their covers, opening one) is [AndroidGames].
 *
 * Speed: [AndroidGames.syncAndroid] runs on the folder check's thread, writes a link and its cover only for an app it hasn't seen,
 * and reads nothing over the network. Home reads the links from disk with the rest of the library.
 */
object LinkedGames {
    const val EXT = "ropelink"

    /** Where the game plays. [id] is what the link file keeps (stable, never renamed). */
    enum class Kind(val id: String, val category: RomCategory) {
        ANDROID("android", RomCategory.ANDROID),
        /** A game on the player's PC, streamed with Artemis (Moonlight's fork) from Apollo / Vibepollo / Sunshine. */
        PC("pc", RomCategory.STREAM),
        /** A shortcut another app pinned to Ropeaway as the home screen (HOME SCREEN MODE): a GeForce NOW game, a PC
         * game from Artemis, or any app's. Opened through Android's LauncherApps by its package and id. */
        SHORTCUT("shortcut", RomCategory.ANDROID),
    }

    /** What a pinned shortcut is, by the app that made it and its target ([intentHint]: its activity or package as
     * far as Android shows it): GeForce NOW games are CLOUD, Artemis's PC games STREAM, the rest ANDROID. Pure. */
    fun shortcutCategory(pkg: String, intentHint: String = ""): RomCategory {
        val all = "$pkg $intentHint".lowercase()
        return when {
            "geforce" in all || "nvidia" in all || "gfn" in all -> RomCategory.CLOUD
            "limelight" in all || "moonlight" in all || "artemis" in all -> RomCategory.STREAM
            else -> RomCategory.ANDROID
        }
    }

    /** A link: its kind, the name Home shows and what opening it needs ([fields]: an Android game's package and
     * activity). [auto]: made by [AndroidGames.syncAndroid] (removed again when the app is uninstalled). */
    data class Link(val kind: Kind, val title: String, val fields: Map<String, String>, val auto: Boolean = false) {
        val pkg get() = fields["package"].orEmpty()
        val activity get() = fields["activity"].orEmpty()
        /** A PC game's: the PC's name as Artemis lists it, and the game's name as the PC's host lists it. */
        val host get() = fields["host"].orEmpty()
        val app get() = fields["app"].orEmpty()
        /** A pinned shortcut's id, and what it is ([shortcutCategory], kept as its name). */
        val shortcutId get() = fields["shortcut"].orEmpty()
        val category: RomCategory get() =
            if (kind == Kind.SHORTCUT) RomCategory.entries.firstOrNull { it.name == fields["category"] } ?: RomCategory.ANDROID else kind.category
    }

    /** ADD PC GAMES' list: one game a line, trimmed, blank lines and repeats (any case) left out, in the order typed. */
    fun gameLines(text: String): List<String> =
        text.lineSequence().map { it.trim() }.filter { it.isNotEmpty() }.distinctBy { it.lowercase() }.take(500).toList()

    fun dir(filesDir: File) = File(filesDir, "linked-games")

    fun isLinkName(f: File) = f.name.endsWith(".$EXT", ignoreCase = true)

    /** The link files, alphabetical by file name. Cheap: one folder listing. */
    fun files(filesDir: File): List<File> =
        dir(filesDir).listFiles { f -> f.isFile && isLinkName(f) }?.sortedBy { it.name } ?: emptyList()

    /** [text] as a link, null when it isn't one (an unknown kind, no title). */
    fun parse(text: String): Link? {
        val map = LinkedHashMap<String, String>()
        for (line in text.lineSequence()) {
            val eq = line.indexOf('=')
            if (eq <= 0) continue
            map[line.substring(0, eq).trim()] = line.substring(eq + 1).trim()
        }
        val kind = Kind.entries.firstOrNull { it.id == map["kind"] } ?: return null
        val title = map["title"]?.takeIf { it.isNotEmpty() } ?: return null
        val auto = map["auto"] == "1"
        return Link(kind, title, map.filterKeys { it != "kind" && it != "title" && it != "auto" }, auto)
    }

    /** [link] as its file's text (one key=value a line; values have no line breaks). */
    fun format(link: Link): String = buildString {
        append("kind=").append(link.kind.id).append('\n')
        append("title=").append(clean(link.title)).append('\n')
        if (link.auto) append("auto=1\n")
        for ((k, v) in link.fields) append(k).append('=').append(clean(v)).append('\n')
    }

    private fun clean(s: String) = s.replace('\n', ' ').replace('\r', ' ').trim()

    private class Cached(val modified: Long, val size: Long, val link: Link?)
    private val cache = HashMap<String, Cached>()

    /** [f]'s link, kept in memory by its size and time (Home asks for it often). */
    fun read(f: File): Link? {
        if (!isLinkName(f)) return null
        val modified = f.lastModified()
        val size = f.length()
        synchronized(cache) { cache[f.absolutePath]?.takeIf { it.modified == modified && it.size == size }?.let { return it.link } }
        val link = runCatching { parse(f.readText()) }.getOrNull()
        synchronized(cache) { cache[f.absolutePath] = Cached(modified, size, link) }
        return link
    }

    /** The file name for [kind]'s [key] (a package name...): letters, digits, dots and dashes only. */
    fun fileName(kind: Kind, key: String) = "${kind.id}-${key.replace(Regex("[^A-Za-z0-9._-]"), "_")}.$EXT"

    /** Writes [link] as [name] in [dir], through a temporary file, and reads it back. */
    fun write(dir: File, name: String, link: Link): File? {
        dir.mkdirs()
        val out = File(dir, name)
        val tmp = File(dir, "$name.tmp")
        val text = format(link)
        return runCatching {
            tmp.writeText(text)
            if (tmp.readText() != text) { tmp.delete(); return null }
            if (!tmp.renameTo(out)) { out.delete(); if (!tmp.renameTo(out)) return null }
            out
        }.getOrNull()
    }

    /** One app to list: its package, launcher activity and name. */
    data class App(val pkg: String, val activity: String, val title: String)

    /** Which links [AndroidGames.syncAndroid] should keep: [games] (the installed games, never this app) against the auto links on
     * disk ([have]: file name to package). Returns the games to add and the file names to remove. Pure. */
    fun plan(games: List<App>, have: Map<String, String>, self: String): Pair<List<App>, List<String>> {
        val want = games.filter { it.pkg != self }.distinctBy { it.pkg }
        val wantPkgs = want.map { it.pkg }.toSet()
        val havePkgs = have.values.toSet()
        return want.filter { it.pkg !in havePkgs } to have.filterValues { it !in wantPkgs }.keys.sorted()
    }

}

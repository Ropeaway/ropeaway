package com.pokedaisy.app

import java.io.File
import java.nio.ByteBuffer
import java.nio.charset.Charset

/**
 * An RPG Maker fan game in a folder of the player's own, for the main library: the same test TOOLS > FAN GAMES' Play
 * from a folder uses (the fangame module's GameInfo.looksLikeGame and GameLibrary.scanFolder, which FanGameFolderTest
 * holds this to), its name from Game.ini, and a picture of its own for a cover. Reads only: a game's files are never
 * copied or changed. Plain JVM (no Android), so ui-preview builds it as it is.
 */
object FanGameFolder {
    /** How far under a linked folder a game is looked for, as Play from a folder does. */
    const val DEPTH = 2

    /** [dir] is a game: Game.ini or mkxp.json, an encrypted archive, or the scripts in Data. */
    fun looksLikeGame(dir: File?): Boolean {
        if (dir == null || !dir.isDirectory) return false
        if (File(dir, "Game.ini").isFile || File(dir, "mkxp.json").isFile) return true
        if (File(dir, "Game.rgssad").isFile || File(dir, "Game.rgss2a").isFile || File(dir, "Game.rgss3a").isFile) return true
        val data = File(dir, "Data")
        return File(data, "Scripts.rxdata").isFile || File(data, "xScripts.rxdata").isFile ||
            File(data, "Scripts.rvdata").isFile || File(data, "Scripts.rvdata2").isFile
    }

    /** The games in [root]: itself if it is one, else its folders [depth] levels down. Hidden folders are skipped,
     * and nothing under a game is looked at (its own folders are its files). */
    fun find(root: File, depth: Int = DEPTH): List<File> = ArrayList<File>().also { walk(root, depth, it) }

    private fun walk(dir: File, depth: Int, out: MutableList<File>) {
        if (!dir.isDirectory || dir.name.startsWith(".")) return
        if (looksLikeGame(dir)) { out += dir; return }
        if (depth <= 0) return
        dir.listFiles()?.filter { it.isDirectory }?.sortedBy { it.name.lowercase() }?.forEach { walk(it, depth - 1, out) }
    }

    /** The game's name: Game.ini's Title, "OneShot" for OneShot, else its folder's name. Cached by Game.ini's date. */
    fun title(dir: File): String {
        val ini = File(dir, "Game.ini")
        val stamp = if (ini.isFile) ini.lastModified() else 0L
        titles[dir.absolutePath]?.takeIf { it.first == stamp }?.let { return it.second }
        val title = readIni(ini, "Title")?.trim()?.takeIf { it.isNotEmpty() }?.let(::shownTitle)
            ?: "OneShot".takeIf { isOneShot(dir) }
            ?: dir.name
        titles[dir.absolutePath] = stamp to title
        return title
    }

    /**
     * A Game.ini title as the library shows it: "Pokémon" spelled the games' way, no version at the end, an all-caps
     * title in title case ("Pokemon Rejuvenation 14.0", "Pokemon: Eon Guardians", "POKEMON DESOLATION" ->
     * "Pokémon Rejuvenation", "Pokémon Eon Guardians", "Pokémon Desolation").
     */
    internal fun shownTitle(title: String): String {
        var t = title.trim().replace(Regex("""\s+(?:[vV]\d+(?:\.\d+)*[a-z]?|\d+(?:\.\d+)+[a-z]?)$"""), "")
        if (t.none { it.isLowerCase() }) t = t.lowercase().split(' ').joinToString(" ") { w -> w.replaceFirstChar { it.uppercase() } }
        val rest = t.replace(Regex("""(?i)^pok[eé]mon[\s:\-_]*"""), "")
        return when {
            rest.isBlank() -> title.trim()
            rest != t -> "Pokémon $rest"
            else -> t
        }
    }

    private val titles = java.util.concurrent.ConcurrentHashMap<String, Pair<Long, String>>()

    /** OneShot (Steam / itch): no Game.ini, its scripts in Data/xScripts.rxdata, its own exe or wallpaper beside. */
    private fun isOneShot(dir: File): Boolean =
        File(dir, "Data/xScripts.rxdata").isFile && (File(dir, "oneshot.exe").isFile || File(dir, "Wallpaper").isDirectory ||
            File(dir, "_______.exe").isFile || File(dir, "steamshim.exe").isFile)

    /** The id FAN GAMES keeps a game played in place by (its saves, settings and icon): its folder's name, tidied. */
    fun id(dir: File): String = dir.name.replace(Regex("[^A-Za-z0-9._-]"), "_")

    /**
     * A picture for the game's card, or null: its title screen (Graphics/Titles/Title.png), an icon.png beside it, then
     * the icon FAN GAMES took from its .exe once ([filesDir]/icons). Never bigger than 4 MB.
     */
    fun cover(filesDir: File, dir: File): File? {
        val titles = File(dir, "Graphics/Titles").listFiles()
            ?.filter { it.isFile && it.extension.equals("png", true) && it.nameWithoutExtension.equals("title", true) }
            .orEmpty()
        val own = titles + listOf(File(dir, "icon.png"), File(dir, "Graphics/Icons/icon.png"))
        return (own + File(File(filesDir, "icons"), "${id(dir)}.png"))
            .firstOrNull { it.isFile && it.length() in 1..(4L shl 20) }
    }

    /** Game.ini's [key] in its [Game] section (UTF-8, Shift_JIS or Windows text, as the player reads it). */
    internal fun readIni(ini: File, key: String): String? {
        if (!ini.isFile || ini.length() > 1L shl 20) return null
        val raw = runCatching { ini.readBytes() }.getOrNull()?.let { if (it.size > 64 * 1024) it.copyOf(64 * 1024) else it } ?: return null
        var inGame = false
        for (line in decode(raw).lineSequence().map { it.trim() }) {
            if (line.startsWith("[")) { inGame = line.equals("[Game]", true); continue }
            if (!inGame) continue
            val eq = line.indexOf('=')
            if (eq > 0 && line.substring(0, eq).trim().equals(key, true)) return line.substring(eq + 1).trim()
        }
        return null
    }

    private fun decode(raw: ByteArray): String {
        val start = if (raw.size >= 3 && raw[0] == 0xEF.toByte() && raw[1] == 0xBB.toByte() && raw[2] == 0xBF.toByte()) 3 else 0
        // "Pok\u00e9mon" saved in the Windows code page (Keishou, Floral Tempus) also reads as Shift_JIS: take it as that.
        val pokemon1252 = String(raw, start, raw.size - start, Charsets.ISO_8859_1).contains("ok\u00e9mon", ignoreCase = true)
        for (cs in if (pokemon1252) listOf("UTF-8", "windows-1252") else listOf("UTF-8", "Shift_JIS", "windows-1252")) {
            runCatching { return Charset.forName(cs).newDecoder().decode(ByteBuffer.wrap(raw, start, raw.size - start)).toString() }
        }
        return String(raw, start, raw.size - start, Charsets.ISO_8859_1)
    }
}

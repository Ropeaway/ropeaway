package com.pokedaisy.app

import android.content.Context
import com.pokedaisy.app.companion.ui.look.GAME_BUILDS
import com.pokedaisy.app.companion.ui.look.RopeGameInfo
import java.io.File

/**
 * Which build of a game each file is (gamedata/info/builds.toml, the desktop's game_build_find): a ROM by its whole
 * SHA-1, a PC fan game's folder by the size of its scripts. The card shows that version, and NEW VERSION shows when
 * GAME INFO (or a DATA PACK's newer entry) knows a newer one. A ROM's hash is kept by path, size and time
 * (`rom-builds.tsv`), so each file is read once; [scan] runs off the UI thread.
 */
object GameBuilds {
    /** A ROM worth hashing: the carts whose builds are listed (3DS and Switch games never are). */
    private val HASHED = setOf("gb", "gbc", "gba", "nds")
    private const val MAX_BYTES = 600L shl 20

    private class Entry(val size: Long, val modified: Long, val fingerprint: String)

    private var loaded: MutableMap<String, Entry>? = null

    /** The fingerprint builds.toml would list [file] under, or null (not read yet, or nothing to go by). */
    fun fingerprint(context: Context, file: File): String? =
        if (file.isDirectory) pcFingerprint(file)
        else synchronized(this) { cache(context)[file.absolutePath]?.takeIf { it.size == file.length() && it.modified == file.lastModified() } }
            ?.fingerprint?.ifEmpty { null }

    /** [file]'s version, when builds.toml knows its build: (game info id, version). */
    fun build(context: Context, file: File): Pair<String, String>? = fingerprint(context, file)?.let { GAME_BUILDS[it] }

    /** The version to show for [file]: its build's, else a fan game's own version.txt. */
    fun version(context: Context, file: File): String? =
        build(context, file)?.second ?: if (file.isDirectory) fileVersion(file) else null

    /** NEW VERSION: the newer version GAME INFO knows for [file]'s game (its build's entry, else the one [label] names). */
    fun newerVersion(context: Context, file: File, label: String): String? {
        val b = build(context, file)
        val have = b?.second ?: (if (file.isDirectory) fileVersion(file) else null) ?: return null
        val info = b?.let { byId(it.first, label) } ?: RopeGameInfo.find(label)
        return PatchNaming.newerVersion(have, info?.version)
    }

    /** The entry with [id]: through [label] (so a DATA PACK's newer entry wins) when it's that game, else the built-in one. */
    private fun byId(id: String, label: String): RopeGameInfo? =
        RopeGameInfo.find(label)?.takeIf { it.id == id }
            ?: com.pokedaisy.app.companion.ui.look.GAME_INFO.firstOrNull { it.id == id }?.let { built -> RopeGameInfo.find(built.names.first())?.takeIf { it.id == id } ?: built }

    /** Hashes the ROMs not hashed yet (a pass at a time); true when one is new. */
    fun scan(context: Context, files: List<File>): Boolean = synchronized(passLock) {
        val snapshot = synchronized(this) { HashMap(cache(context)) }
        var changed = false
        for (f in files) {
            if (!f.isFile || f.extension.lowercase() !in HASHED) continue
            val known = snapshot[f.absolutePath]
            if (known != null && known.size == f.length() && known.modified == f.lastModified()) continue
            val sha1 = if (f.length() <= MAX_BYTES) RomIdentity.sha1(f).orEmpty() else ""
            synchronized(this) { cache(context)[f.absolutePath] = Entry(f.length(), f.lastModified(), sha1) }
            changed = true
        }
        val gone = snapshot.keys.filter { !File(it).isFile }
        val pruned = gone.isNotEmpty() && synchronized(this) { cache(context).keys.removeAll(gone.toSet()) }
        if (changed || pruned) save(context, synchronized(this) { HashMap(cache(context)) })
        changed
    }

    private val passLock = Any()

    /** A fan game's fingerprint: the size of Data/Scripts.rxdata when it holds the scripts (10 KB or more; a few games
     * keep a stub that loads a folder), else of its encrypted archive. */
    internal fun pcFingerprint(dir: File): String? {
        val scripts = File(dir, "Data/Scripts.rxdata")
        if (scripts.isFile && scripts.length() >= 10240) return "scripts:${scripts.length()}"
        for (name in listOf("Game.rgssad", "Game.rgss2a", "Game.rgss3a")) {
            val a = File(dir, name)
            if (a.isFile && a.length() > 0) return "rgssad:${a.length()}"
        }
        return null
    }

    /** version.txt's first line, when it is a bare version ("6.0.0", "v1.2"). */
    internal fun fileVersion(dir: File): String? = runCatching {
        File(dir, "version.txt").takeIf { it.isFile && it.length() < 4096 }?.bufferedReader()?.use { it.readLine() }
    }.getOrNull()?.trimStart('\uFEFF')?.trim()?.removePrefix("v")?.removePrefix("V")
        ?.takeIf { Regex("""\d[\d.]*\d|\d""").matches(it) && it.length < 32 }

    @Synchronized private fun cache(context: Context): MutableMap<String, Entry> = loaded ?: load(context).also { loaded = it }

    private fun cacheFile(context: Context) = File(context.filesDir, "rom-builds.tsv")

    private fun load(context: Context): MutableMap<String, Entry> {
        val map = HashMap<String, Entry>()
        runCatching {
            cacheFile(context).takeIf { it.isFile }?.forEachLine { line ->
                val p = line.split('\t')
                if (p.size != 4) return@forEachLine
                map[p[0]] = Entry(p[1].toLongOrNull() ?: return@forEachLine, p[2].toLongOrNull() ?: return@forEachLine, p[3])
            }
        }
        return map
    }

    private fun save(context: Context, entries: Map<String, Entry>) {
        val f = cacheFile(context)
        val tmp = File(f.parentFile, "${f.name}.tmp")
        runCatching {
            tmp.writeText(entries.entries.filter { '\t' !in it.key && '\n' !in it.key }
                .joinToString("") { (path, e) -> "$path\t${e.size}\t${e.modified}\t${e.fingerprint}\n" })
            tmp.renameTo(f)
        }
    }
}

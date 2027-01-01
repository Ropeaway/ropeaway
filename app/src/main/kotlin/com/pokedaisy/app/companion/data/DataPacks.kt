package com.pokedaisy.app.companion.data

import java.io.File
import java.net.HttpURLConnection
import java.net.URL

/**
 * DATA PACKS: a signed text file of game data the app downloads (datapacks/README.md has the format), so a hack that
 * only needs data, not code, works without a new app release. Kept in the app's files (datapacks/pack.txt + pack.sig),
 * checked against [PUBLIC_KEY] every time it's read, used from the next start after a download (a running game's data
 * never changes under it), and asked by [Poller] only about a ROM nothing built in knows: built-in data always wins.
 * The desktop host's twin is linux/datapack.c with 3ds/core/pd_pack.c.
 */
object DataPacks {
    /** The Ed25519 public key packs are signed with: the desktop's POCKET_DATAPACK_KEY (linux/datapack.c), the same. */
    const val PUBLIC_KEY = "22936677366dd8ab44bd2fe44bfa2b6efa1d9dca61dbb96b6e2e741cf42b2615"
    const val URL_BASE = "https://raw.githubusercontent.com/otherwurld/ropeaway/datapacks/"
    const val FORMAT = 1
    const val FILE_MAX = 256 * 1024
    private const val CHECK_EVERY_MS = 6 * 60 * 60 * 1000L

    data class Rom(
        val sha1: String,
        val title: String,
        val engine: GameKind,
        val config: String,
        val sets: List<Pair<String, Long>>,
        val needs: String,
        val verified: Boolean,
        val androidKind: String,
    )

    /** GAME INFO for one game (gamedata/info/games.toml's fields): a new game, or a fix to a built-in entry's words.
     * RopeGameInfo.find asks these before its built-in list. */
    data class Info(val id: String, val fields: Map<String, String>, val names: List<String>, val tags: List<String>)

    data class Pack(val serial: Long, val needs: String, val roms: List<Rom>, val skipped: Int, val infos: List<Info> = emptyList())

    /** The pack in use (null: none) and the app's version, set once at start ([load]). */
    @Volatile var active: Pack? = null
        private set
    @Volatile var appVersion: String = ""
        private set
    /** True once after a download kept a newer pack (used from the next start). */
    @Volatile var landed = false

    // ---- the format (3ds/core/pd_pack.c reads it the same way) ----

    private val SHA1 = Regex("[0-9a-f]{40}")
    private val NAME = Regex("[A-Za-z0-9_]{1,47}")
    private val VERSION = Regex("[0-9.]{1,15}")
    private val PLAIN = Regex("[a-z0-9]{1,47}")
    /** An info entry's text keys and their byte limits (3ds/core/pd_pack.h's struct pd_pack_info). */
    private val INFO_SIZES = mapOf("title" to 96, "kind" to 16, "system" to 16, "base" to 64, "region" to 96,
        "author" to 64, "version" to 32, "status" to 16, "difficulty" to 16, "creatures" to 16, "starters" to 96,
        "synopsis" to 448)

    /** The info entry for a plain name, when the pack this app runs suits its version. */
    fun findInfo(plainName: String): Info? {
        val p = active ?: return null
        if (p.needs.isNotEmpty() && versionCmp(appVersion, p.needs) < 0) return null
        return p.infos.firstOrNull { plainName in it.names }
    }

    private fun number(s: String): Long? {
        val neg = s.startsWith("-")
        val t = if (neg) s.substring(1) else s
        val v = when {
            t.startsWith("0x") || t.startsWith("0X") -> t.substring(2).toULongOrNull(16)?.toLong()
            t.length > 1 && t.startsWith("0") -> t.substring(1).toULongOrNull(8)?.toLong()
            else -> t.toULongOrNull()?.toLong()
        } ?: return null
        return if (neg) -v else v
    }

    /** The pack in [text], or null when it isn't one of a format this app reads. Entries it can't read are left out whole. */
    fun parse(text: String): Pack? {
        if (text.length > FILE_MAX) return null
        var header = false
        var serial = 0L
        var needs = ""
        val roms = ArrayList<Rom>()
        var skipped = 0
        var cur: MutableMap<String, Any>? = null
        var bad = false
        val infos = ArrayList<Info>()
        var info: MutableMap<String, String>? = null
        var infoNames = ArrayList<String>()
        var infoTags = ArrayList<String>()
        var infoBad = false
        fun finishInfo() {
            val c = info ?: return
            info = null
            val ok = !infoBad && listOf("title", "region", "synopsis").all { !c[it].isNullOrEmpty() } && infoNames.isNotEmpty()
            if (!ok || infos.any { it.id == c["id"] } || infos.size >= 256) skipped++
            else infos += Info(c.getValue("id"), c.toMap(), infoNames.toList(), infoTags.toList())
        }
        fun finish() {
            val c = cur ?: return
            cur = null
            @Suppress("UNCHECKED_CAST")
            val rom = if (bad) null else runCatching {
                Rom(c["sha1"] as String, c["title"] as String, c["engine"] as GameKind, c["config"] as String,
                    (c["sets"] as List<Pair<String, Long>>), (c["needs"] as? String).orEmpty(), c["verified"] == true,
                    (c["androidKind"] as? String).orEmpty())
            }.getOrNull()
            if (rom == null || roms.any { it.sha1 == rom.sha1 } || roms.size >= 512) skipped++ else roms += rom
        }
        for (raw in text.split('\n')) {
            val line = raw.trim()
            if (line.isEmpty() || line.startsWith("#")) continue
            val sp = line.indexOfFirst { it == ' ' || it == '\t' }
            val key = if (sp < 0) line else line.substring(0, sp)
            val value = if (sp < 0) "" else line.substring(sp + 1).trim()
            if (!header) {
                if (key != "ropeaway-datapack" || value.toIntOrNull() != FORMAT) return null
                header = true
                continue
            }
            if (raw.toByteArray().size >= 512) { if (cur != null) bad = true; if (info != null) infoBad = true; continue }
            if (key == "info") { // before the first rom, so apps that don't read info skip its lines
                finish(); finishInfo()
                info = mutableMapOf("id" to value)
                infoNames = ArrayList(); infoTags = ArrayList()
                infoBad = !NAME.matches(value)
                continue
            }
            val inf = info
            if (inf != null && key != "rom") {
                when (key) {
                    "names" -> for (n in value.split(Regex("[ \t]+")).filter { it.isNotEmpty() }) {
                        if (infoNames.size >= 12 || !PLAIN.matches(n)) infoBad = true else infoNames += n
                    }
                    "tags" -> for (t in value.split(',').map { it.trim() }.filter { it.isNotEmpty() }) {
                        if (infoTags.size >= 6 || t.toByteArray().size >= 24) infoBad = true else infoTags += t
                    }
                    in INFO_SIZES -> if (value.toByteArray().size >= INFO_SIZES.getValue(key)) infoBad = true else inf[key] = value
                }
                continue
            }
            val c = cur
            if (key == "rom") {
                finishInfo()
                finish()
                cur = mutableMapOf("sha1" to value, "sets" to ArrayList<Pair<String, Long>>())
                bad = !SHA1.matches(value)
            } else if (c == null) {
                when (key) {
                    "serial" -> serial = number(value)?.takeIf { it > 0 } ?: return null
                    "needs" -> needs = value.takeIf { VERSION.matches(it) } ?: return null
                }
            } else when (key) {
                "title" -> if (value.isEmpty() || value.toByteArray().size >= 96) bad = true else c["title"] = value
                "engine" -> when (value) {
                    "firered" -> c["engine"] = GameKind.FIRERED
                    "emerald" -> c["engine"] = GameKind.EMERALD
                    else -> bad = true
                }
                "config" -> if (NAME.matches(value)) c["config"] = value else bad = true
                "set" -> {
                    val parts = value.split(Regex("[ \t]+"), limit = 2)
                    val n = parts.getOrNull(1)?.let(::number)
                    @Suppress("UNCHECKED_CAST")
                    val sets = c["sets"] as ArrayList<Pair<String, Long>>
                    if (n == null || !NAME.matches(parts[0]) || parts[0].length >= 40 || sets.size >= 48) bad = true
                    else sets += parts[0] to n
                }
                "needs" -> if (VERSION.matches(value)) c["needs"] = value else bad = true
                "verified" -> c["verified"] = value == "yes"
                "android-kind" -> c["androidKind"] = value
            }
        }
        finish()
        finishInfo()
        if (!header || serial <= 0) return null
        return Pack(serial, needs, roms, skipped, infos)
    }

    /** a < b: negative, equal 0, a > b: positive, comparing "x.y.z" numerically; "" or "dev" (not a number) is newest. */
    fun versionCmp(a: String, b: String): Int {
        val na = a.firstOrNull()?.isDigit() == true
        val nb = b.firstOrNull()?.isDigit() == true
        if (!na || !nb) return if (na == nb) 0 else if (na) -1 else 1
        val x = a.substringBefore('-').split('.')
        val y = b.substringBefore('-').split('.')
        for (i in 0 until maxOf(x.size, y.size)) {
            val p = x.getOrNull(i)?.toIntOrNull() ?: 0
            val q = y.getOrNull(i)?.toIntOrNull() ?: 0
            if (p != q) return p.compareTo(q)
        }
        return 0
    }

    private fun unhex(s: String): ByteArray? {
        val t = s.trim()
        if (t.length % 2 != 0) return null
        return runCatching { ByteArray(t.length / 2) { t.substring(2 * it, 2 * it + 2).toInt(16).toByte() } }.getOrNull()
    }

    /** Whether [sigHex] (128 hex digits) is [keyHex]'s signature of [text]'s bytes. A key of zeros: never. */
    fun signed(text: ByteArray, sigHex: String, keyHex: String = PUBLIC_KEY): Boolean {
        val key = unhex(keyHex)?.takeIf { k -> k.size == 32 && k.any { it.toInt() != 0 } } ?: return false
        val sig = unhex(sigHex)?.takeIf { it.size == 64 } ?: return false
        return Ed25519.verify(sig, text, key)
    }

    /** The entry for a ROM's SHA-1 that this app version reads, or null. */
    fun find(pack: Pack?, sha1: String?, version: String): Rom? {
        if (pack == null || sha1 == null) return null
        if (pack.needs.isNotEmpty() && versionCmp(version, pack.needs) < 0) return null
        val r = pack.roms.firstOrNull { it.sha1 == sha1 } ?: return null
        return r.takeIf { it.needs.isEmpty() || versionCmp(version, it.needs) >= 0 }
    }

    /** The entry's config: its gamedata base with its `set`s, or null when this app lacks the base or a field. */
    fun configFor(rom: Rom): NativeConfig? {
        var cfg = PACK_CONFIGS[rom.config]?.invoke() ?: return null
        for ((field, value) in rom.sets) cfg = cfg.withPackField(field, value) ?: return null
        return cfg
    }

    /** What [Poller] reads a ROM nothing built in knows with: the entry, its kind and its config; null when none. */
    fun match(sha1: String?): Triple<Rom, GameKind, NativeConfig>? {
        val rom = find(active, sha1, appVersion) ?: return null
        val cfg = configFor(rom) ?: return null
        val kind = rom.androidKind.takeIf { it.isNotEmpty() }
            ?.let { k -> runCatching { GameKind.valueOf(k) }.getOrNull() } ?: rom.engine
        return Triple(rom, kind, cfg)
    }

    // ---- kept files ----

    enum class Kept { KEPT, SAME, UNSIGNED, BAD, IO }

    private fun dir(files: File) = File(files, "datapacks")

    private fun readKept(files: File, keyHex: String): Pack? {
        val d = dir(files)
        val text = runCatching { File(d, "pack.txt").takeIf { it.length() <= FILE_MAX }?.readBytes() }.getOrNull() ?: return null
        val sig = runCatching { File(d, "pack.sig").readText() }.getOrNull() ?: return null
        if (!signed(text, sig, keyHex)) return null
        return parse(String(text, Charsets.UTF_8))
    }

    /** Keeps [text] + [sig] when signed by [keyHex], a pack, and newer (by serial) than the kept one. */
    fun keep(files: File, text: ByteArray, sig: String, keyHex: String = PUBLIC_KEY): Kept {
        if (text.size > FILE_MAX || !signed(text, sig, keyHex)) return Kept.UNSIGNED
        val fresh = parse(String(text, Charsets.UTF_8)) ?: return Kept.BAD
        val old = readKept(files, keyHex)
        if (old != null && fresh.serial <= old.serial) return Kept.SAME
        val d = dir(files)
        return runCatching {
            d.mkdirs()
            // The signature first: a pack.txt without its own pack.sig reads as unsigned and is never used.
            write(File(d, "pack.sig"), sig.trim().toByteArray())
            write(File(d, "pack.txt"), text)
            Kept.KEPT
        }.getOrDefault(Kept.IO)
    }

    private fun write(f: File, bytes: ByteArray) {
        val tmp = File(f.parentFile, f.name + ".part")
        tmp.writeBytes(bytes)
        if (!tmp.renameTo(f)) {
            f.delete()
            check(tmp.renameTo(f))
        }
    }

    /** Reads the kept pack (checked again) as the one in use, or none when [enabled] is false. Once at start. */
    fun load(files: File, enabled: Boolean, version: String, keyHex: String = PUBLIC_KEY) {
        appVersion = version
        active = if (enabled) readKept(files, keyHex) else null
    }

    private fun get(url: String, max: Int): ByteArray? = runCatching {
        val c = (URL(url).openConnection() as HttpURLConnection).apply {
            connectTimeout = 10_000
            readTimeout = 15_000
            setRequestProperty("User-Agent", "Ropeaway")
        }
        try {
            if (c.responseCode != 200) return@runCatching null
            c.inputStream.use { s ->
                val out = java.io.ByteArrayOutputStream()
                val buf = ByteArray(16 * 1024)
                while (true) {
                    val n = s.read(buf)
                    if (n < 0) break
                    out.write(buf, 0, n)
                    if (out.size() > max) return@runCatching null
                }
                out.toByteArray()
            }
        } finally {
            c.disconnect()
        }
    }.getOrNull()

    /** The background download: at most every six hours, or now when [force]; off the UI thread. */
    fun fetchIfDue(files: File, enabled: Boolean, force: Boolean = false) {
        if (!enabled || PUBLIC_KEY.all { it == '0' }) return
        val stamp = File(dir(files), "checked")
        if (!force && System.currentTimeMillis() - stamp.lastModified() in 0 until CHECK_EVERY_MS) return
        Thread({
            val text = get(URL_BASE + "pack.txt", FILE_MAX) ?: return@Thread
            val sig = get(URL_BASE + "pack.sig", 1024)?.toString(Charsets.US_ASCII) ?: return@Thread
            if (keep(files, text, sig) == Kept.KEPT) landed = true
            runCatching { dir(files).mkdirs(); stamp.writeBytes(ByteArray(0)); stamp.setLastModified(System.currentTimeMillis()) }
        }, "ropeaway-datapack").apply { isDaemon = true; start() }
    }
}

package com.pokedaisy.app

import java.io.File

/**
 * PATCH A ROM's new game, made ready (the desktop's linux/patch_naming.c, the same rules): its NAME
 * ("Pokemon - <Title>", the library's naming), the version the patch says it is, the record of where each patched game
 * came from ([Record], `patched.ini`), and the NEW VERSION decision. Offline only: nothing here downloads anything or
 * points anywhere. No Android imports: GAME INFO comes in as [titleOf] / [versionOf].
 */
object PatchNaming {
    /** "Pokemon - <Title>", plain ASCII, " - " between, no version, date or region tag. Title is GAME INFO's
     * ([titleOf] a name as the list shows it -> its title, null when unknown) for the first of [patch] (the patch's
     * file name), [meta] (a BPS patch's metadata: its <title> or <name>, or a short line) and [makes] (an xdelta
     * patch's target file name) that it knows; else [patch]'s name cleaned as the list cleans a ROM's. */
    fun suggest(patch: String?, meta: String?, makes: String?, titleOf: (String) -> String?): String {
        val known = listOfNotNull(
            patch?.takeIf { it.isNotEmpty() }?.let { displayName(leaf(it), true) },
            metaTitle(meta)?.let { displayName("$it.gba", true) },
            makes?.takeIf { it.isNotEmpty() }?.let { displayName(leaf(it), true) },
        ).firstNotNullOfOrNull { n -> n.takeIf { it.isNotEmpty() }?.let(titleOf) }
        val title = known ?: displayName(leaf(patch?.ifEmpty { null } ?: "patched"), false)
        val clean = clean("Pokemon - $title")
        return if (clean == null || clean == "Pokemon -" || clean == "Pokemon") "Pokemon - Patched" else clean
    }

    /** A name made safe as a file name: characters a file name can't hold as spaces, spaces trimmed and single,
     * plain ASCII ("é" as "e"). Null when nothing is left. */
    fun clean(name: String): String? {
        val sb = StringBuilder()
        for (c0 in name) {
            val c = when (c0) {
                'é' -> 'e'
                'É' -> 'E'
                else -> c0
            }
            if (c.code >= 0x80) continue
            val ch = if (c in "<>:\"/\\|?*" || c.code < 32) ' ' else c // "A:B" stays two words
            if (ch == ' ' && (sb.isEmpty() || sb.last() == ' ')) continue
            sb.append(ch)
        }
        while (sb.isNotEmpty() && (sb.last() == ' ' || sb.last() == '.')) sb.setLength(sb.length - 1) // Windows won't keep them
        return sb.toString().ifEmpty { null }
    }

    /** The file name of [path]. */
    private fun leaf(path: String) = path.substringAfterLast('/').substringAfterLast('\\')

    /** A BPS metadata string's title: inside <title> or <name>, else the text itself when it is one short line. */
    internal fun metaTitle(meta: String?): String? {
        if (meta.isNullOrEmpty()) return null
        for ((open, close) in listOf("<title>" to "</title>", "<name>" to "</name>")) {
            val s = meta.indexOf(open)
            val e = if (s >= 0) meta.indexOf(close, s) else -1
            if (s >= 0 && e >= 0) return meta.substring(s + open.length, e).ifEmpty { null }
        }
        if ('<' in meta || '\n' in meta || '\r' in meta || meta.length > 80 || meta.any { it.code < 32 }) return null
        return meta
    }

    private val NUMBERING = Regex("""^\d{1,5}\s*-\s+""")
    private val TAGS = Regex("""[(\[][^)\]]*[)\]]""")
    private val VERSION_WORD = Regex("""^(v\d+(\.\d+)*[a-z]?|\d+\.\d+(\.\d+)*[a-z]?|ver\.?)$""", RegexOption.IGNORE_CASE)

    /** A file name as the list shows it, the way the desktop's game_display_name does: no extension, dump numbering,
     * (tags) / [tags] or versions, "_" or " - " between words, each lower-case word capitalised. With [pokemon],
     * "Pokémon " first when the name had it; without, the "Pokemon" word dropped (the caller puts it back). */
    internal fun displayName(file: String, pokemon: Boolean): String {
        var s = file
        val dot = s.lastIndexOf('.')
        if (dot > 0 && s.length - dot <= 8 && s.substring(dot + 1).none { it.isDigit() }) s = s.substring(0, dot)
        s = s.replace('_', ' ').replace(NUMBERING, "").replace(TAGS, " ")
        val words = s.split(Regex("""\s+-\s+|[\s:,]+""")).map { it.trim() }.filter { it.isNotEmpty() }
            .filterNot { VERSION_WORD.matches(it) }
        var hadPokemon = false
        val kept = words.filterIndexed { i, w ->
            val p = w.lowercase().replace('é', 'e') == "pokemon"
            if (p && i == 0) hadPokemon = true
            !(p && i == 0)
        }.map { w -> if (w == w.lowercase()) w.replaceFirstChar { it.uppercaseChar() } else w }
        val title = kept.joinToString(" ")
        return if (pokemon && hadPokemon && title.isNotEmpty()) "Pokémon $title" else title
    }

    /* --- versions --- */

    const val STAGE_ALPHA = 0
    const val STAGE_BETA = 1
    const val STAGE_RC = 2
    const val STAGE_RELEASE = 3

    /** A version as a patch's name or metadata spells it ("v1.2", "1.2.0", "Version 2", "Beta 3", "v2.0 Beta 1"):
     * its numbers (at most 4), its stage, whether its number was a release number (a dot or a "v") and its text. */
    data class Version(val parts: List<Int>, val stage: Int, val dotted: Boolean, val text: String)

    private fun stageOf(w: String) = when (w.lowercase()) {
        "alpha" -> STAGE_ALPHA
        "beta", "demo" -> STAGE_BETA
        "rc" -> STAGE_RC
        else -> -1
    }

    private fun numbers(s: String, at: Int): Pair<List<Int>, Int>? {
        val parts = ArrayList<Int>()
        var p = at
        while (p < s.length && s[p].isDigit() && parts.size < 4) {
            val start = p
            while (p < s.length && s[p].isDigit()) p++
            parts += s.substring(start, p).take(6).toInt().coerceAtMost(99999)
            if (p + 1 < s.length && s[p] == '.' && s[p + 1].isDigit()) p++ else break
        }
        return if (parts.isEmpty()) null else parts to p
    }

    /** The first version in [s] (a path's folder and a file's extension left out), or null. */
    fun findVersion(s: String?): Version? {
        if (s.isNullOrEmpty()) return null
        var buf = leaf(s)
        val dot = buf.lastIndexOf('.')
        if (dot >= 0 && dot + 1 < buf.length && !buf[dot + 1].isDigit() && buf.length - dot <= 7) buf = buf.substring(0, dot)
        var parts: List<Int> = emptyList()
        var stage = STAGE_RELEASE
        var dotted = false
        var start = -1
        var stop = -1
        var have = false
        var p = 0
        while (p < buf.length) {
            while (p < buf.length && !buf[p].isLetterOrDigit()) p++
            val w = p
            while (p < buf.length && buf[p].isLetter() && buf[p].code < 0x80) p++
            val word = buf.substring(w, p)
            val st = stageOf(word)
            if (st >= 0) {
                stage = st
                val wend = p
                while (p < buf.length && (buf[p] == ' ' || buf[p] == '_')) p++
                if (!have && p < buf.length && buf[p].isDigit()) {
                    val (n, e) = numbers(buf, p)!!
                    if (start < 0) start = w
                    parts = n
                    dotted = false
                    have = true
                    stop = e
                    p = e
                } else if (have) {
                    stop = wend
                } else {
                    if (start < 0) start = w
                    stop = wend
                    have = true // a bare "Beta": a stage, no number
                }
                continue
            }
            if (have) { // the first version only (a stage word after it still counts)
                while (p < buf.length && (buf[p].isLetterOrDigit() || buf[p] == '.')) p++
                continue
            }
            val vee = word.length == 1 && (word[0] == 'v' || word[0] == 'V')
            val verWord = word.equals("ver", true) || word.equals("version", true)
            val digitNext = p < buf.length && buf[p].isDigit()
            val digitAfter = p + 1 < buf.length && buf[p + 1].isDigit()
            if ((vee || (verWord && p < buf.length && (buf[p] == ' ' || buf[p] == '.'))) && (digitNext || digitAfter)) {
                val q = if (digitNext) p else p + 1
                val r = numbers(buf, q)
                if (r != null) {
                    parts = r.first
                    dotted = true
                    start = w
                    stop = r.second
                    p = r.second
                    have = true
                    continue
                }
            }
            if (word.isEmpty() && p < buf.length && buf[p].isDigit()) { // "1.2.0": a number needs a dot, not a title's "2"
                val (n, e) = numbers(buf, p)!!
                if (buf.substring(p, e).contains('.')) {
                    parts = n
                    dotted = true
                    start = p
                    stop = e
                    have = true
                }
                p = e
                continue
            }
            if (word.isEmpty() && p < buf.length) p++
        }
        if (!have) return null
        return Version(parts, stage, dotted, buf.substring(start, stop))
    }

    /** 1: [a] is newer, -1: [b] is, 0: the same, -2: they can't be compared (then no NEW VERSION is shown). A beta's
     * count ("Beta 3") is older than any release number ("1.0"); numbers are compared part by part. */
    fun compare(a: Version, b: Version): Int {
        val aNum = a.parts.isNotEmpty()
        val bNum = b.parts.isNotEmpty()
        val aCount = aNum && !a.dotted && a.stage != STAGE_RELEASE
        val bCount = bNum && !b.dotted && b.stage != STAGE_RELEASE
        if (aCount && b.dotted && b.stage == STAGE_RELEASE) return -1
        if (bCount && a.dotted && a.stage == STAGE_RELEASE) return 1
        if (!aNum || !bNum) return if (aNum || bNum) -2 else if (a.stage == b.stage) 0 else -2
        if (aCount != bCount) return -2
        for (i in 0 until maxOf(a.parts.size, b.parts.size)) {
            val x = a.parts.getOrElse(i) { 0 }
            val y = b.parts.getOrElse(i) { 0 }
            if (x != y) return if (x > y) 1 else -1
        }
        return if (a.stage == b.stage) 0 else if (a.stage > b.stage) 1 else -1
    }

    /** NEW VERSION: [known] (GAME INFO's `version` for the game) when it is newer than [recorded] (the record's);
     * null when either is missing or they can't be compared. */
    fun newerVersion(recorded: String?, known: String?): String? {
        if (recorded.isNullOrEmpty() || known.isNullOrEmpty()) return null
        val have = findVersion(recorded) ?: return null
        val k = findVersion(known) ?: return null
        return known.takeIf { compare(k, have) == 1 }
    }

    /* --- patched.ini --- */

    /** One patched game: its file name (the section), the patch's file name and SHA-1, the version the patch gave
     * ("" none), the game it went on (SHA-1) and the date (YYYY-MM-DD). */
    data class Record(
        val file: String, val patch: String, val patchSha1: String, val version: String, val baseSha1: String, val date: String,
    )

    const val MAX_RECORDS = 512

    /** [ini] read (a missing file: none). */
    fun load(ini: File): List<Record> {
        val text = runCatching { ini.readText() }.getOrNull() ?: return emptyList()
        val out = ArrayList<Record>()
        var cur: MutableMap<String, String>? = null
        var file = ""
        fun flush() {
            cur?.let { m ->
                out += Record(file, m["patch"].orEmpty(), m["patch_sha1"].orEmpty(), m["version"].orEmpty(), m["base_sha1"].orEmpty(), m["date"].orEmpty())
            }
        }
        for (raw in text.lines()) {
            val line = raw.trimEnd()
            if (line.startsWith("[")) {
                flush()
                val end = line.lastIndexOf(']')
                if (end > 0 && out.size < MAX_RECORDS) {
                    file = line.substring(1, end)
                    cur = HashMap()
                } else cur = null
                continue
            }
            val eq = line.indexOf('=')
            if (eq < 0 || line.startsWith("#")) continue
            cur?.put(line.substring(0, eq), line.substring(eq + 1))
        }
        flush()
        return out
    }

    private fun lineSafe(s: String) = s.none { it == '\n' || it == '\r' || it == '[' || it == ']' }

    /** [r] added, or put in place of its file's record, and the list written to [ini] safely (a temp file, then
     * renamed over it). False when a field can't be written or the write failed. */
    fun put(ini: File, r: Record): Boolean {
        if (r.file.isEmpty() || !lineSafe(r.file) || !lineSafe(r.patch) || !lineSafe(r.version)) return false
        val list = load(ini).toMutableList()
        val i = list.indexOfFirst { it.file == r.file }
        if (i >= 0) list[i] = r else {
            if (list.size >= MAX_RECORDS) list.removeAt(0) // the oldest goes
            list += r
        }
        val text = buildString {
            append("# PATCH A ROM: where each patched game came from (NEW VERSION compares its version with GAME INFO's).\n")
            for (e in list) {
                append("[${e.file}]\npatch=${e.patch}\npatch_sha1=${e.patchSha1}\nversion=${e.version}\n")
                append("base_sha1=${e.baseSha1}\ndate=${e.date}\n\n")
            }
        }
        val tmp = File(ini.parentFile, "${ini.name}.tmp")
        return runCatching {
            ini.parentFile?.mkdirs()
            tmp.writeText(text)
            if (!tmp.renameTo(ini)) {
                ini.delete()
                if (!tmp.renameTo(ini)) error("rename")
            }
            true
        }.getOrElse { tmp.delete(); false }
    }
}

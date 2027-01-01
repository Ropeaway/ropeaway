package com.pokedaisy.app

/**
 * REPORT A BUG (SETTINGS > APP, and SETUP DOCTOR's Report a bug): a report ready to paste in a bug, the same layout as
 * the desktop's (linux/bug_report.c). Two questions to answer, then a ``` block: the version and device, the last game
 * (file, size, folder, SHA-1), SETUP DOCTOR's summary with only the rows that aren't all right, the settings set, and
 * the last [MAX_STEPS] steps taken in the app. Built on [SetupDoctor]: the same checks, the same rule that nothing
 * private goes in (home as ~, never a ROM's or a save's contents, no keys or sign-ins).
 *
 * The steps live in memory only, for this run of the app: screens opened, settings changed, games started.
 */
object BugReport {
    const val MAX_STEPS = 40
    const val ISSUES_URL = "https://github.com/otherwurld/ropeaway/issues/new"

    class Step(val text: String, var atMs: Long, var times: Int)

    /** The app's steps, oldest first (the last [MAX_STEPS]). */
    class Steps(private val home: String? = null) {
        private val list = ArrayDeque<Step>()
        val count get() = synchronized(list) { list.size }

        /** Adds a step at [atMs] (since the app started). Control bytes go, a tab reads " - ", home becomes ~; the same
         *  text as the last step only counts it again. */
        fun note(atMs: Long, raw: String) {
            val clean = raw.map { if (it == '\t') " - " else if (it < ' ') "" else it.toString() }.joinToString("").trimEnd()
            if (clean.isEmpty()) return
            val text = tildeAll(clean, home).take(STEP_LEN)
            synchronized(list) {
                val last = list.lastOrNull()
                if (last != null && last.text == text) {
                    last.times++; last.atMs = atMs; return
                }
                list.addLast(Step(text, atMs, 1))
                while (list.size > MAX_STEPS) list.removeFirst()
            }
        }

        fun snapshot(): List<Step> = synchronized(list) { list.map { Step(it.text, it.atMs, it.times) } }

        /** One a line: "  12:03  Opened Settings (x2)". */
        fun text(): String = buildString {
            snapshot().forEach { s ->
                append("  ").append(clock(s.atMs)).append("  ").append(s.text)
                if (s.times > 1) append(" (x").append(s.times).append(')')
                append('\n')
            }
        }
    }

    private const val STEP_LEN = 119

    /** The run's steps (the app fills them; see PokeDaisyApp). */
    @Volatile var steps = Steps()
    private val started = System.currentTimeMillis()
    fun note(text: String) = steps.note(System.currentTimeMillis() - started, text)

    fun clock(ms: Long): String {
        val s = ms / 1000
        return if (s >= 3600) String.format(java.util.Locale.ROOT, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60)
        else String.format(java.util.Locale.ROOT, "%02d:%02d", s / 60, s % 60)
    }

    /** TEXT with every HOME (a whole folder: then a slash or the end) as ~. */
    fun tildeAll(text: String, home: String?): String {
        val h = home?.trimEnd('/', '\\').orEmpty()
        if (h.length < 2) return text
        val out = StringBuilder()
        var i = 0
        while (i < text.length) {
            val end = i + h.length
            if (text.regionMatches(i, h, 0, h.length, ignoreCase = true) && (end == text.length || text[end] == '/' || text[end] == '\\')) {
                out.append('~'); i = end
            } else out.append(text[i++])
        }
        return out.toString()
    }

    /** A setting's key that never goes in a report: keys, sign-ins, tokens, and the app's own bookkeeping. */
    private val PRIVATE = Regex("(?i)(key|token|pass|secret|login|user|auth|cookie|session|email|mail)")
    private val BOOKKEEPING = Regex("(?i)(^last_played_|^recent_|_moved(_\\d+)?$|count$|^seen_|^new_|^tip|_since$|_at$|^last_rom$|^setup_)")

    /** The settings set ([prefs]: every saved key and value), sorted, private and bookkeeping keys left out, long values
     *  cut, paths with home as ~. */
    fun settings(prefs: Map<String, *>, home: String?): List<String> =
        prefs.entries.filter { !PRIVATE.containsMatchIn(it.key) && !BOOKKEEPING.containsMatchIn(it.key) }
            .sortedBy { it.key }
            .map { (k, v) ->
                val value = tildeAll(v.toString().replace('\n', ' '), home)
                "$k=" + if (value.length > 80) value.take(77) + "..." else value
            }

    /** A saved key that makes a step (a report shows it, or it's the game played). */
    fun reportable(key: String?): Boolean =
        key != null && (key == "last_rom" || (!PRIVATE.containsMatchIn(key) && !BOOKKEEPING.containsMatchIn(key)))

    /** The step a saved setting makes: "Started Emerald.gba" for the game played, "Setting speed=2" for one a report
     *  shows, null for a private or bookkeeping key (or one removed). */
    fun settingStep(key: String?, value: Any?, home: String?): String? {
        if (key == null || value == null) return null
        if (key == "last_rom") return "Started " + value.toString().substringAfterLast('/')
        return settings(mapOf(key to value), home).firstOrNull()?.let { "Setting $it" }
    }

    /** The last game's line: "Emerald.gba (GBA), 16 MB, in ~/roms, SHA-1 ..." ("" none). */
    fun gameLine(file: String, folder: String, sizeMb: Long, sha1: String): String {
        if (file.isEmpty()) return ""
        val kind = file.substringAfterLast('.', "").uppercase().take(8)
        return buildString {
            append(file)
            if (kind.isNotEmpty()) append(" (").append(kind).append(')')
            if (sizeMb >= 0) append(", ").append(SetupDoctor.sizeWords(maxOf(1, sizeMb)))
            if (folder.isNotEmpty()) append(", in ").append(folder)
            if (sha1.isNotEmpty()) append(", SHA-1 ").append(sha1)
        }
    }

    private fun mark(s: SetupDoctor.Status) = if (s == SetupDoctor.Status.BAD) "[XX]" else "[!!]"

    /** The report: the questions, then the facts in one ``` block (the desktop's layout). */
    fun report(head: String, game: String, checks: List<SetupDoctor.Check>?, settings: List<String>, steps: Steps): String = buildString {
        append("What happened:\n\n\nWhat you expected instead:\n\n\n")
        append("```\nRopeaway bug report\n").append(head).append('\n')
        if (game.isNotEmpty()) append("Last game: ").append(game).append('\n')
        else append("Game: none played yet\n")
        if (checks != null) {
            append("\nSetup: ").append(SetupDoctor.summary(checks)).append('\n')
            checks.filter { it.status == SetupDoctor.Status.WARN || it.status == SetupDoctor.Status.BAD }
                .forEach { append("  ").append(mark(it.status)).append(' ').append(it.label).append(": ").append(it.value).append('\n') }
        }
        if (settings.isEmpty()) append("\nSettings: all at the defaults\n")
        else {
            append("\nSettings set (").append(settings.size).append(")\n")
            settings.forEach { append("  ").append(it).append('\n') }
        }
        if (steps.count > 0) append("\nLast steps (oldest first, time since the app started)\n").append(steps.text())
        append("```\n")
    }

    /** The GitHub bug form with the title and the version filled in. */
    fun issueUrl(title: String, version: String): String {
        fun enc(s: String) = java.net.URLEncoder.encode(s, "UTF-8").replace("+", "%20")
        return "$ISSUES_URL?template=bug_report.yml&title=${enc(title)}&app_version=${enc(version)}"
    }
}

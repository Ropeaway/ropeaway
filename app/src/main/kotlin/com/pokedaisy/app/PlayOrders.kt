package com.pokedaisy.app

import com.pokedaisy.app.companion.ui.look.GAME_PLAY_ORDER_TEXT
import com.pokedaisy.app.companion.ui.look.RopeGameInfo
import java.io.File

/**
 * PLAY ORDERS: the order a player means to play their games in, as the desktop's linux/play_order.c has it (the same
 * file format, questions and prompt; PlayOrdersTest checks the same cases as its test_play_order.c). The built-in one
 * (gamedata/info/play_order.txt) and the player's own, made with MAKE A PLAY ORDER: a few questions, a prompt for an AI
 * chat built from the answers and the games in the library, and the chat's answer pasted back (or asked for straight
 * away with the player's own Claude key).
 *
 * A play order file (UTF-8 text; what the prompt asks the chat to write):
 * ```
 * ROPEAWAY PLAY ORDER
 * NAME: Story climb
 * ABOUT: Oldest engines first, the best stories saved for last.
 * PHASE: Retro foundations | Simple engines, so nothing later feels like a step back.
 * 1. Light Platinum | A gentle start on a simple engine.
 * SKIP: Crown | Only two gyms so far.
 * END
 * ```
 * Anything before the ROPEAWAY PLAY ORDER line and after END is left out; a text without that line is read whole.
 */
object PlayOrders {
    data class Game(val title: String, val plain: String, val why: String, val phase: Int)
    data class Phase(val name: String, val why: String)
    data class Order(
        val name: String = "",
        val about: String = "",
        val phases: List<Phase> = emptyList(),
        val games: List<Game> = emptyList(),
        val skipped: List<Game> = emptyList(),
    )

    const val MAX_GAMES = 400
    const val MAX_PHASES = 12

    private fun field(line: String, word: String): String? =
        if (line.length > word.length && line[word.length] == ':' && line.regionMatches(0, word, 0, word.length, ignoreCase = true))
            line.substring(word.length + 1).trim() else null

    private fun splitBar(s: String): Pair<String, String> {
        val bar = s.indexOf('|')
        return if (bar < 0) s.trim() to "" else s.substring(0, bar).trim() to s.substring(bar + 1).trim()
    }

    /** A game line's title without its number ("12.", "12)", "#12"), bullet or markdown bold. */
    private fun gameStart(line: String): String {
        var s = line.trimStart(' ', '\t')
        if (s.startsWith("•")) s = s.substring(1)
        else if (s.length > 1 && s[0] in "-*+" && s[1] == ' ') s = s.substring(2)
        val hash = s.startsWith("#")
        var d = if (hash) 1 else 0
        if (d < s.length && s[d].isDigit()) {
            while (d < s.length && s[d].isDigit()) d++
            if (d < s.length && s[d] in ".):") s = s.substring(d + 1)
            else if (hash && d < s.length && s[d] == ' ') s = s.substring(d)
        }
        return s.trimStart(' ', '*', '_')
    }

    private fun isHeader(line: String) = RopeGameInfo.plain(line) == "ropeawayplayorder"

    fun parse(text: String?): Order {
        if (text == null) return Order()
        val lines = text.split('\n')
        val start = lines.indexOfFirst { isHeader(it.trim().take(95)) }.let { if (it < 0) 0 else it + 1 }
        var name = ""; var about = ""
        val phases = mutableListOf<Phase>()
        val games = mutableListOf<Game>()
        val skipped = mutableListOf<Game>()
        var phase = -1
        for (raw in lines.drop(start)) {
            val line = raw.trim()
            // A line starting with # is a note, unless it's a heading holding a field ("## PHASE: x") or a number ("#4").
            val hashed = line.startsWith("#") && !(line.length > 1 && line[1].isDigit())
            var l = if (hashed) line.trimStart('#') else line
            l = l.trimStart(' ', '*').replace("**", "")
            if (l.isEmpty() || l.startsWith("```") || isHeader(l)) continue
            val isField = listOf("NAME", "ABOUT", "PHASE", "SKIP").any { field(l, it) != null }
            if (hashed && !isField) continue
            if (l.equals("END", ignoreCase = true)) break
            val nameField = field(l, "NAME")
            val aboutField = field(l, "ABOUT")
            val phaseField = field(l, "PHASE")
            if (nameField != null) { name = nameField.take(63); continue }
            if (aboutField != null) { about = aboutField; continue }
            if (phaseField != null) {
                if (phases.size < MAX_PHASES) {
                    val (n, w) = splitBar(phaseField)
                    phases += Phase(n.take(63), w)
                    phase = phases.size - 1
                }
                continue
            }
            val skip = field(l, "SKIP")
            var (title, why) = splitBar(skip ?: gameStart(l))
            title = title.trimEnd('*', '"').trimStart('"')
            val plain = RopeGameInfo.plain(title)
            if (plain.isEmpty()) continue
            val g = Game(title, plain, why, phase)
            if (skip != null) { if (skipped.size < MAX_GAMES) skipped += g }
            else if (games.size < MAX_GAMES && games.none { it.plain == plain }) games += g
        }
        return Order(name, about, phases, games, skipped)
    }

    /** [o] as a file's text. */
    fun text(o: Order): String = buildString {
        append("ROPEAWAY PLAY ORDER\n")
        if (o.name.isNotEmpty()) append("NAME: ${o.name}\n")
        if (o.about.isNotEmpty()) append("ABOUT: ${o.about}\n")
        var phase = -1
        o.games.forEachIndexed { i, g ->
            if (g.phase != phase && g.phase in o.phases.indices) {
                phase = g.phase
                val p = o.phases[phase]
                append(if (p.why.isNotEmpty()) "PHASE: ${p.name} | ${p.why}\n" else "PHASE: ${p.name}\n")
            }
            append(if (g.why.isNotEmpty()) "${i + 1}. ${g.title} | ${g.why}\n" else "${i + 1}. ${g.title}\n")
        }
        for (g in o.skipped) append(if (g.why.isNotEmpty()) "SKIP: ${g.title} | ${g.why}\n" else "SKIP: ${g.title}\n")
        append("END\n")
    }

    /** Where a game stands in [o], first 0, -1 when it isn't in it. [keys]: the plain names it goes by. */
    fun rank(o: Order, keys: List<String>): Int = o.games.indexOfFirst { g -> keys.any { it.isNotEmpty() && it == g.plain } }

    /** A library game's keys: its name in the list, and its game info's id, title and names, made plain. */
    fun keys(listName: String, info: RopeGameInfo?): List<String> = buildList {
        add(RopeGameInfo.plain(listName))
        if (info != null) {
            add(RopeGameInfo.plain(info.id)); add(RopeGameInfo.plain(info.title)); addAll(info.names)
        }
    }

    /** The file a play order called [name] is kept in ("Story climb" -> "story-climb.txt"). */
    fun fileName(name: String): String {
        val words = Regex("[A-Za-z0-9]+").findAll(name).map { it.value.lowercase() }.toList()
        val base = words.joinToString("-").take(48).trimEnd('-')
        return if (base.isEmpty()) "play-order.txt" else "$base.txt"
    }

    // ---- MAKE A PLAY ORDER's questions ----

    data class Question(val topic: String, val ask: String, val options: List<String>, val builtIn: Int)

    val QUESTIONS = listOf(
        Question("How the order builds up", "How should the order build up?",
            listOf("Save the best for last", "Best games first", "Oldest games first", "Mix it up so it never feels samey"), 0),
        Question("Phases", "Play in phases?",
            listOf("Phases that climb in graphics, comfort and story", "Phases by region or generation", "Phases by console",
                "No phases, one list"), 0),
        Question("What matters most", "What matters most to you?", listOf("Graphics", "Story", "Quality of life", "Challenge"), 0),
        Question("What matters next", "And after that?", listOf("Graphics", "Story", "Quality of life", "Challenge"), 1),
        Question("Fakemon (made-up creatures)", "New, made-up creatures (Fakemon)?",
            listOf("As few as possible", "A few are fine", "Love them", "Only official ones"), 0),
        Question("How many kinds of creatures", "How many kinds of creatures?",
            listOf("A smaller, older set (fewer newer generations)", "Every generation", "Doesn't matter"), 0),
        Question("Sequels and series", "Sequels and series?", listOf("Keep them in order", "Doesn't matter"), 0),
        Question("Unfinished games (betas, demos, episodic)", "Unfinished games (betas, demos)?",
            listOf("Leave them out", "Put them at the end", "Treat them like the rest"), 0),
        Question("Two games that tell the same story", "Two games that tell the same story?",
            listOf("Keep only the better one", "Keep both"), 0),
        Question("Close-to-original upgrades of the same region", "Several upgrades of the same region?",
            listOf("Only the best one for each region", "Play every one", "Skip them, new stories only"), 0),
        Question("The official games", "The official games?",
            listOf("Leave them out, I replay them on the side", "Mix them in", "Start with them"), 0),
        Question("Difficulty", "Difficulty?",
            listOf("Start easy, get harder", "Keep it easy", "Hard from the start", "Keep difficulty hacks out, for replays"), 3),
        Question("Consoles", "Consoles?",
            listOf("Two tracks: handheld games and big-screen PC games side by side", "One console at a time", "Doesn't matter"), 0),
        Question("Game length", "Game length?", listOf("Short games first", "Long games first", "Doesn't matter"), 2),
        Question("Games I don't have yet", "Games you don't have yet?", listOf("Only my games", "Also suggest games worth getting"), 1),
    )

    fun builtInAnswers(): IntArray = IntArray(QUESTIONS.size) { QUESTIONS[it].builtIn }

    /** A library game as the prompt lists it. */
    data class Listed(
        val title: String, val system: String = "", val kind: String = "", val base: String = "", val region: String = "",
        val status: String = "", val difficulty: String = "", val creatures: String = "", val tags: String = "",
        val about: String = "",
    )

    fun listed(title: String, system: String, kind: String, info: RopeGameInfo?): Listed =
        if (info == null) Listed(title, system, kind)
        else Listed(title, info.system.ifEmpty { system }, info.kind, info.base, info.region, info.status, info.difficulty,
            info.creatures, info.tags.joinToString(", "), info.synopsis)

    /** The prompt for an AI chat: [answers] (one per question, -1 = no answer), [extra] and the library's [games]. */
    fun prompt(answers: IntArray, extra: String, games: List<Listed>): String = buildString {
        append("Plan the order I play my Pokemon games in. Below are my preferences, every game I can play, and the exact ")
        append("format your answer must use: I will paste your answer straight into the Ropeaway app.\n\nMY PREFERENCES\n")
        QUESTIONS.forEachIndexed { q, question ->
            val a = answers.getOrElse(q) { -1 }
            append("- ${question.topic}: ${question.options.getOrNull(a) ?: "no preference"}\n")
        }
        val suggest = answers.getOrElse(QUESTIONS.size - 1) { -1 } == 1
        if (extra.isNotEmpty()) append("- Also: $extra\n")
        append("\nHOW TO BUILD IT\n")
        append("1. Follow my preferences. Where they don't decide, use what you know about each game: its graphics, ")
        append("story, quality of life, difficulty, how finished it is and how many made-up creatures it has.\n")
        append("2. Copy each title exactly as MY GAMES writes it.\n")
        append("3. Give every game one short reason (under 20 words) for its place.\n")
        append("4. If I asked for phases, start each phase with a PHASE line (at most 10 phases).\n")
        append("5. Put a game my preferences rule out on a SKIP line with the reason, so I know it wasn't forgotten.\n")
        append("6. Never use the | character inside a title or a reason.\n")
        if (suggest) append("7. You may add games I don't have, where they fit, with their usual English title.\n")
        append("\nMY GAMES (title | console | kind | built on | region | status | difficulty | creatures | tags | about)\n")
        for (g in games) {
            // The first sentence of the write-up is enough to place a game.
            val dot = g.about.indexOf(". ")
            var about = (if (dot >= 0) g.about.substring(0, dot + 1) else g.about).trim()
            if (about.length > 199) about = about.substring(0, 199)
            about = about.replace('|', ' ').replace('\n', ' ')
            append("- ${g.title} | ${g.system} | ${g.kind} | ${g.base} | ${g.region} | ${g.status} | ${g.difficulty} | ")
            append("${g.creatures} | ${g.tags} | $about\n")
        }
        append("\nANSWER FORMAT\nReply with one plain text code block and nothing else inside it, exactly like this:\n\n")
        append("ROPEAWAY PLAY ORDER\nNAME: <a short name for this order, under 30 letters>\n")
        append("ABOUT: <one sentence on the idea behind it>\nPHASE: <phase name> | <what this phase is about>\n")
        append("1. <title> | <why it goes here>\n2. <title> | <why it goes here>\n")
        append("PHASE: <next phase name> | <what this phase is about>\n3. <title> | <why it goes here>\n")
        append("SKIP: <title> | <why it's left out>\nEND\n\n")
        append("Number the games 1, 2, 3 and on across the whole list. Leave out the PHASE lines if I didn't ask for phases.\n")
    }

    // ---- ASK CLAUDE NOW ----

    const val CLAUDE_URL = "https://api.anthropic.com/v1/messages"
    const val CLAUDE_MODEL = "claude-sonnet-5-5"

    fun claudeRequest(prompt: String): String = buildString {
        append("{\"model\":\"$CLAUDE_MODEL\",\"max_tokens\":16000,\"messages\":[{\"role\":\"user\",\"content\":\"")
        for (c in prompt) when {
            c == '"' || c == '\\' -> append('\\').append(c)
            c == '\n' -> append("\\n")
            c < ' ' -> append(String.format("\\u%04x", c.code))
            else -> append(c)
        }
        append("\"}]}")
    }

    private fun jsonString(s: String, from: Int): String {
        val out = StringBuilder()
        var i = from
        while (i < s.length && s[i] != '"') {
            val c = s[i++]
            if (c != '\\') { out.append(c); continue }
            if (i >= s.length) break
            when (val e = s[i++]) {
                'n' -> out.append('\n'); 't' -> out.append('\t'); 'r' -> out.append('\r'); 'b', 'f' -> {}
                'u' -> {
                    val u = s.substring(i, minOf(i + 4, s.length)).toIntOrNull(16) ?: break
                    i += 4
                    out.append(u.toChar()) // a surrogate pair's halves come one after the other
                }
                else -> out.append(e)
            }
        }
        return out.toString()
    }

    /** The string value of the first "[key]": at or after [from], or null. */
    private fun jsonValue(s: String, from: Int, key: String): String? {
        val k = "\"$key\""
        var p = s.indexOf(k, from)
        while (p >= 0) {
            var v = p + k.length
            while (v < s.length && s[v].isWhitespace()) v++
            if (v < s.length && s[v] == ':') {
                v++
                while (v < s.length && s[v].isWhitespace()) v++
                return if (v < s.length && s[v] == '"') jsonString(s, v + 1) else null
            }
            p = s.indexOf(k, p + 1)
        }
        return null
    }

    /** The answer's text, or null and the API's own message in [Answer.error]. */
    data class Answer(val text: String?, val error: String)

    fun claudeAnswer(json: String?): Answer {
        if (json == null) return Answer(null, "")
        val content = json.indexOf("\"content\"")
        if (content >= 0) {
            val all = StringBuilder()
            var found = false
            var p = json.indexOf("\"type\"", content)
            while (p >= 0) {
                if (jsonValue(json, p, "type") == "text") {
                    jsonValue(json, p, "text")?.let { all.append(it); found = true }
                }
                p = json.indexOf("\"type\"", p + 1)
            }
            if (found) return Answer(all.toString(), "")
        }
        val err = json.indexOf("\"error\"")
        return Answer(null, (if (err >= 0) jsonValue(json, err, "message") else null) ?: "The answer had no text in it.")
    }

    /** A key as pasted, trimmed; null when it doesn't look like one. */
    fun keyClean(s: String?): String? {
        val k = s.orEmpty().filterNot { it.isWhitespace() }
        return k.takeIf { it.length in 20..198 && it.all { c -> c.isLetterOrDigit() && c.code < 128 || c == '-' || c == '_' } }
    }

    // ---- Where they're kept: [dir] (the app's files/play-orders), one file each; active.txt names the one in use. ----

    class Store(val dir: File) {
        fun files(): List<String> = dir.listFiles().orEmpty()
            .filter { it.isFile && it.name.endsWith(".txt", true) && it.name !in setOf("active.txt", "prompt.txt") }
            .map { it.name }.sortedBy { it.lowercase() }

        private fun ok(file: String) = file.isNotEmpty() && '/' !in file && '\\' !in file && file != "." && file != ".."

        /** [file] ("" = the built-in order) read; null when it can't be read or lists nothing. */
        fun load(file: String): Order? {
            if (file.isEmpty()) return parse(GAME_PLAY_ORDER_TEXT)
            if (!ok(file)) return null
            val o = parse(runCatching { File(dir, file).readText() }.getOrNull() ?: return null)
            if (o.games.isEmpty()) return null
            return if (o.name.isEmpty()) o.copy(name = file.substringBeforeLast('.')) else o
        }

        private fun write(file: File, text: String): Boolean = runCatching {
            dir.mkdirs()
            val tmp = File(file.path + ".part")
            tmp.writeText(text)
            if (!tmp.renameTo(file)) { file.delete(); check(tmp.renameTo(file)) }
        }.isSuccess

        fun save(file: String, o: Order): Boolean = ok(file) && write(File(dir, file), text(o)).also { changed() }

        /** [o] kept under a name made from its name; the file's name, or null. */
        fun saveNew(o: Order): String? {
            val base = fileName(o.name).removeSuffix(".txt")
            for (k in 1 until 100) {
                val f = if (k == 1) "$base.txt" else "$base-$k.txt"
                if (!File(dir, f).exists()) return f.takeIf { save(it, o) }
            }
            return null
        }

        fun delete(file: String): Boolean {
            if (!ok(file)) return false
            if (active() == file) setActive("")
            changed()
            return File(dir, file).delete() || !File(dir, file).exists()
        }

        /** The file in use ("" = the built-in order; a file that's gone counts as that too). */
        fun active(): String {
            val f = runCatching { File(dir, "active.txt").readText().lineSequence().first().trim() }.getOrDefault("")
            return if (ok(f) && File(dir, f).isFile) f else ""
        }

        fun setActive(file: String): Boolean = write(File(dir, "active.txt"), (if (ok(file)) file else "") + "\n").also { changed() }

        private var current: Order? = null
        /** The order in use, read once and kept until it changes (the built-in one when its file is gone). */
        fun current(): Order = current ?: (load(active()) ?: parse(GAME_PLAY_ORDER_TEXT)).also { current = it }
        fun changed() { current = null }
    }
}

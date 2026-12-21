package com.pokedaisy.app.companion

import androidx.compose.runtime.mutableStateOf
import com.pokedaisy.app.companion.data.SnapshotView
import java.io.File
import java.net.HttpURLConnection
import java.net.URL

/**
 * WEEKLY CHALLENGES (the WEEKLY tab), as the desktop host has it (3ds/core/pd_challenge.c, linux/challenges.c): a few
 * goals a week from a plain text file the app downloads (challenges/weekly.txt in the repository, the same file the
 * desktop reads), checked against the save here. A goal counts JOURNEY's lines ([Journey.Log.total]) from the moment the
 * player picks START, and may carry limits (no partner above a level, a small party, a play time budget). Nothing is
 * sent anywhere. The file lives in `challenges/weekly.txt`, each game's progress beside it as `<crc>.txt`.
 */
object Weekly {
    const val URL = "https://raw.githubusercontent.com/kinetic-hq/weekly-challenges/main/weekly.txt"
    const val FILE_MAX = 256 * 1024
    private const val MAX = 6
    private const val FRESH_SECONDS = 6 * 3600L

    const val BADGES = 0
    const val CATCHES = 1
    const val BOSSES = 2
    const val SHINIES = 3
    private val GOAL_KEY = listOf("badges", "catches", "bosses", "shinies")
    private val GOAL_KIND = listOf(Journey.BADGE, Journey.CATCH, Journey.BOSS, Journey.SHINY)

    const val OPEN = 0
    const val ACTIVE = 1
    const val DONE = 2
    const val FAILED = 3

    data class Challenge(
        val id: String,
        val title: String,
        val goal: Int,
        val count: Int,
        /** The highest level a partner may reach while it runs (0 = no limit). */
        val cap: Int = 0,
        /** The most partners in the party while it runs (0 = no limit). */
        val party: Int = 0,
        /** Play hours it may take from START (0 = no limit). */
        val hours: Int = 0,
        val state: Int = OPEN,
        /** JOURNEY's lines of the goal's kind ever written, at START. */
        val base: Int = 0,
        /** The save's play time at START (-1 = the game doesn't show it). */
        val startMinutes: Int = -1,
        val progress: Int = 0,
        /** Why it ended early. */
        val why: String = "",
    )

    data class Week(val week: String, val from: Long, val to: Long, val list: List<Challenge>)

    /** This week's challenges for the running game (null = no file, or no block for this week). */
    val week = mutableStateOf<Week?>(null)
    /** SETTINGS > APP > WEEKLY CHALLENGES. */
    val enabled = mutableStateOf(true)

    @Volatile private var dir: File? = null
    @Volatile private var crc: String? = null
    /** The tab's START (or TRY AGAIN), done at the next sample; -1 = none. */
    @Volatile private var startAsked = -1
    @Volatile private var fetching = false

    /** UTC midnight of a YYYY-MM-DD date in unix seconds, or -1. */
    fun day(d: String): Long {
        if (d.length != 10 || d[4] != '-' || d[7] != '-') return -1
        return runCatching { java.time.LocalDate.parse(d).toEpochDay() * 86400L }.getOrDefault(-1L)
            .takeIf { it >= 0 && d.substring(0, 4).toInt() in 2000..2200 } ?: -1
    }

    /** Whether [text] looks like a weekly file at all (its "v1" line). */
    fun fileOk(text: String): Boolean {
        if (text.length < 3 || text.length > FILE_MAX || text.contains('\u0000')) return false
        val first = text.lineSequence().map { it.trim() }.firstOrNull { it.isNotEmpty() && !it.startsWith("#") }
        return first == "v1"
    }

    private fun number(v: String, lo: Int, hi: Int): Int = v.trim().toIntOrNull()?.takeIf { it in lo..hi } ?: -1

    /** The week of [text] that holds [now]; null when there is none. */
    fun parse(text: String, now: Long): Week? {
        if (!fileOk(text)) return null
        var inWeek = false
        var name = ""
        var from = 0L
        val list = mutableListOf<Challenge>()
        for (raw in text.lineSequence()) {
            val line = raw.take(159).map { if (it.code in 32..126) it else ' ' }.joinToString("").trimEnd()
            if (line.isEmpty() || line.startsWith("#")) continue
            val sp = line.indexOf(' ').takeIf { it > 0 } ?: continue
            val key = line.substring(0, sp)
            val v = line.substring(sp + 1).trimStart()
            if (key == "week") {
                if (inWeek) break
                val f = day(v)
                if (f >= 0 && now >= f && now < f + 7 * 86400L) { inWeek = true; name = v; from = f }
                continue
            }
            if (!inWeek) continue
            if (key == "challenge") {
                if (list.size >= MAX || v.isEmpty()) continue
                val id = v.filter { it.isLetterOrDigit() || it == '-' || it == '_' }.take(31)
                list += Challenge(id, id, -1, 0)
                continue
            }
            val i = list.lastIndex.takeIf { it >= 0 } ?: continue
            val c = list[i]
            list[i] = when (key) {
                "title" -> c.copy(title = v.take(39))
                "goal" -> {
                    val parts = v.split(' ', limit = 2)
                    val g = GOAL_KEY.indexOf(parts[0])
                    val n = number(parts.getOrElse(1) { "" }, 1, 99)
                    if (g >= 0 && n > 0) c.copy(goal = g, count = n) else c
                }
                "cap" -> c.copy(cap = number(v, 1, 100).coerceAtLeast(0))
                "party" -> c.copy(party = number(v, 1, 6).coerceAtLeast(0))
                "hours" -> c.copy(hours = number(v, 1, 999).coerceAtLeast(0))
                else -> c
            }
        }
        val kept = list.filter { it.goal >= 0 && it.id.isNotEmpty() }
        return if (kept.isEmpty()) null else Week(name, from, from + 7 * 86400L, kept)
    }

    fun daysLeft(w: Week, now: Long): Int = if (now >= w.to) 0 else ((w.to - now + 86399) / 86400).toInt()

    /** The rules of one as short lines ("EARN 1 BADGE", "PARTY OF 3 AT MOST" ...). English keys with their numbers. */
    fun rules(c: Challenge): List<Pair<String, Int>> = buildList {
        val one = c.count == 1
        add(when (c.goal) {
            BADGES -> if (one) "EARN {0} BADGE" else "EARN {0} BADGES"
            CATCHES -> if (one) "CATCH {0} NEW KIND" else "CATCH {0} NEW KINDS"
            BOSSES -> if (one) "BEAT {0} BOSS" else "BEAT {0} BOSSES"
            else -> if (one) "FIND {0} SHINY" else "FIND {0} SHINIES"
        } to c.count)
        if (c.cap > 0) add("NO PARTNER ABOVE LV {0}" to c.cap)
        if (c.party > 0) add((if (c.party == 1) "ONE PARTNER ONLY" else "PARTY OF {0} AT MOST") to c.party)
        if (c.hours > 0) add((if (c.hours == 1) "WITHIN {0} HOUR OF PLAY" else "WITHIN {0} HOURS OF PLAY") to c.hours)
    }

    /** The tab's START / TRY AGAIN for challenge [index]. */
    fun start(index: Int) {
        startAsked = index
    }

    /** One sample: START if asked, then each running challenge's progress and limits. Returns the week and the
     * challenge that just finished (true = DONE, false = ended early), if any. */
    fun sample(w: Week, j: Journey.Log, snap: SnapshotView, asked: Int): Pair<Week, Pair<Challenge, Boolean>?> {
        val card = snap.trainerCard
        val now = if (card != null) card.hours * 60 + card.minutes else -1
        val list = w.list.toMutableList()
        if (asked in list.indices && list[asked].state != DONE) {
            val c = list[asked]
            list[asked] = c.copy(state = ACTIVE, base = j.total(GOAL_KIND[c.goal]), progress = 0, startMinutes = now, why = "")
        }
        val members = snap.party.filter { !it.isEgg && it.species != 0 }
        val top = members.maxOfOrNull { it.level } ?: 0
        var ended: Pair<Challenge, Boolean>? = null
        for (i in list.indices) {
            var c = list[i]
            if (c.state != ACTIVE) continue
            c = c.copy(progress = (j.total(GOAL_KIND[c.goal]) - c.base).coerceIn(0, c.count))
            var why = ""
            if (c.cap > 0 && top > c.cap) why = "A partner reached Lv $top"
            else if (c.party > 0 && members.size > c.party) why = "${members.size} partners in the party"
            else if (c.hours > 0 && c.startMinutes >= 0 && now >= 0) {
                // A smaller play time is another save, or the clock went round: the budget starts over from here.
                if (now < c.startMinutes) c = c.copy(startMinutes = now)
                if (now - c.startMinutes > c.hours * 60) why = "Out of play time"
            }
            if (c.progress >= c.count) { c = c.copy(state = DONE, why = ""); ended = c to true }
            else if (why.isNotEmpty()) { c = c.copy(state = FAILED, why = why); ended = c to false }
            list[i] = c
        }
        return w.copy(list = list) to ended
    }

    fun encodeProgress(w: Week): String = buildString {
        append("v1\nweek\t${w.week}\n")
        for (c in w.list) if (c.state != OPEN) append("p\t${c.id}\t${c.state}\t${c.base}\t${c.startMinutes}\t${c.progress}\t${c.why}\n")
    }

    /** [text]'s progress into [w]'s matching challenges; last week's progress is set aside. */
    fun decodeProgress(w: Week, text: String): Week {
        if (!text.startsWith("v1\n")) return w
        val lines = text.lines()
        if (lines.none { it == "week\t${w.week}" }) return w
        val byId = lines.filter { it.startsWith("p\t") }.map { it.split('\t') }.filter { it.size >= 6 }.associateBy { it[1] }
        return w.copy(list = w.list.map { c ->
            val f = byId[c.id] ?: return@map c
            val st = f[2].toIntOrNull()?.takeIf { it in OPEN..FAILED } ?: return@map c
            c.copy(state = st, base = f[3].toIntOrNull() ?: 0, startMinutes = f[4].toIntOrNull() ?: -1,
                progress = (f[5].toIntOrNull() ?: 0).coerceIn(0, c.count), why = f.getOrElse(6) { "" })
        })
    }

    /** A game starts: this week's challenges with its progress; a download in the background when the file is old. */
    fun begin(folder: File, game: String, on: Boolean) {
        dir = folder
        crc = game
        startAsked = -1
        enabled.value = on
        reload()
        if (on) fetch(folder)
    }

    fun end() {
        crc = null
        week.value = null
    }

    fun setEnabled(on: Boolean) {
        enabled.value = on
        val d = dir ?: return
        if (on) { reload(); fetch(d) }
    }

    private fun reload() {
        val d = dir ?: return
        val game = crc ?: return
        val text = runCatching { File(d, "weekly.txt").takeIf { it.isFile && it.length() <= FILE_MAX }?.readText() }.getOrNull()
        val w = text?.let { parse(it, System.currentTimeMillis() / 1000) }
        week.value = w?.let { wk -> runCatching { File(d, "$game.txt").takeIf { it.isFile }?.readText() }.getOrNull()?.let { decodeProgress(wk, it) } ?: wk }
    }

    private fun fetch(d: File) {
        val f = File(d, "weekly.txt")
        if (f.isFile && System.currentTimeMillis() - f.lastModified() in 0 until FRESH_SECONDS * 1000) return
        if (fetching) return
        fetching = true
        Thread({
            try {
                val c = URL(URL).openConnection() as HttpURLConnection
                c.connectTimeout = 10_000
                c.readTimeout = 15_000
                val body = c.inputStream.use { s ->
                    val out = java.io.ByteArrayOutputStream()
                    val buf = ByteArray(8192)
                    while (out.size() <= FILE_MAX) { val n = s.read(buf); if (n < 0) break; out.write(buf, 0, n) }
                    if (out.size() > FILE_MAX) null else out.toString("UTF-8")
                }
                c.disconnect()
                if (c.responseCode == 200 && body != null && fileOk(body)) {
                    d.mkdirs()
                    val part = File(d, "weekly.txt.part")
                    part.writeText(body)
                    if (part.renameTo(f) || run { f.delete(); part.renameTo(f) }) reload()
                }
            } catch (_: Throwable) {
            } finally {
                fetching = false
            }
        }, "ropeaway-weekly").apply { isDaemon = true }.start()
    }

    /** The save in [snap] into this week's challenges; the one that just ended, if any (true = DONE). Emu thread. */
    fun onSample(snap: SnapshotView): Pair<Challenge, Boolean>? {
        val w = week.value ?: return null
        val d = dir ?: return null
        val game = crc ?: return null
        if (!enabled.value || !snap.connected || snap.unsupported || snap.auto) return null
        val j = Journey.log.value
        if (!j.primed) return null
        val asked = startAsked
        startAsked = -1
        val (after, ended) = sample(w, j, snap, asked)
        if (after != w) {
            week.value = after
            runCatching { d.mkdirs(); File(d, "$game.txt").writeText(encodeProgress(after)) }
        }
        return ended
    }
}

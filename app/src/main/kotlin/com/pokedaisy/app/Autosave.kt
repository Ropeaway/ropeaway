package com.pokedaisy.app

import java.io.File

/**
 * AUTOSAVE (SETTINGS > GAMEPLAY): a state kept by itself after each big moment of a run (a badge, a new Pokemon, a
 * trainer beaten, a new area, the Hall of Fame, and every ten minutes of play), so a game closed without saving in the
 * game (a crash, a flat battery, a forgotten SAVE) loses nothing. When the game starts again and the autosave is
 * further on than the save, a card shows the two side by side (when, play time, badges, place, party) and asks:
 * RESTORE AUTOSAVE or PLAY FROM SAVE. Pure, the desktop's linux/autosave.c in Kotlin: when to keep one, its label, its
 * summary file and when to ask (AutosaveTest, the same cases as linux/test_autosave.c). The files are beside the safety
 * net's ([SaveStates.autosaveFile]).
 */
object Autosave {
    /** On the field this long first (a door's fade, a cut scene's last step). */
    const val SETTLE_MS = 1500L
    /** Two autosaves this far apart at least. */
    const val GAP_MS = 30_000L
    /** A new area alone: one every two minutes at most. */
    const val AREA_GAP_MS = 120_000L
    /** Play this long without a save or an autosave keeps one anyway. */
    const val PLAY_MS = 10L * 60 * 1000
    /** The autosave counts as newer than the save past this many seconds. */
    const val NEWER_S = 10L
    const val PARTY = 6
    /** The summary's arg as the desktop keeps it (char[48]). */
    private const val ARG_MAX = 47

    /** What a state was kept after; the summary file's word is [key]. Ordered: the bigger moment wins. */
    enum class Kind(val key: String) {
        NONE(""),
        /** Ten minutes of play. */
        PLAYED("PLAYED"),
        /** A new area (arg: its name). */
        AREA("AREA"),
        /** A new Pokemon in the POKEDEX (caught, hatched, evolved, traded; arg: the newest in the party). */
        CAUGHT("CAUGHT"),
        /** A trainer's battle won. */
        TRAINER("TRAINER"),
        /** A new badge. */
        BADGE("BADGE"),
        /** The Hall of Fame. */
        CHAMPION("CHAMPION");

        companion object {
            fun of(key: String?): Kind = entries.firstOrNull { it != NONE && it.key == key } ?: NONE
        }
    }

    /** Whether AUTOSAVE runs: the setting (ON at first), never during RetroAchievements hardcore or link play. */
    fun on(setting: Boolean, hardcore: Boolean, linked: Boolean): Boolean = setting && !hardcore && !linked

    /** What the app saw this sample. */
    data class Seen(
        /** ms. */
        val now: Long,
        /** The snapshot read, with a party. */
        val valid: Boolean = false,
        /** Standing on the field, free to walk (where a state is safe to keep). */
        val field: Boolean = false,
        /** A battle is on ... */
        val battle: Boolean = false,
        /** ... a trainer's. */
        val trainer: Boolean = false,
        /** A Pokemon of the party still standing. */
        val partyAlive: Boolean = false,
        /** -1 = not known. */
        val badges: Int = -1,
        /** The POKEDEX's caught count, -1 = not known. */
        val caught: Int = -1,
        /** -1 = not known. */
        val mapsec: Int = -1,
        /** Its name, null / "" = not known. */
        val place: String? = null,
        /** The party's last Pokemon's name (CAUGHT's label). */
        val newest: String? = null,
        /** In the Hall of Fame. */
        val champion: Boolean = false,
        /** The game's own save writes so far. */
        val saves: Int = 0,
    )

    /** The watch between samples (emu thread). */
    /** [tickCapMs]: the most one sample's gap counts toward [PLAY_MS]. The desktop samples 4 times a second and counts a
     * second at most (a pause, a long gap); the app's companion samples once a second, every 2 s on HALF redraw. */
    class Watch(val tickCapMs: Long = 1000L) {
        var primed = false
        var badges = -1
        var caught = -1
        var mapsec = -1
        var champion = false
        var battle = false
        var trainer = false
        var saves = 0
        var pending = Kind.NONE
        var pendingArg = ""
        /** The last autosave or the game's last save, 0 = none yet. */
        var lastAt = 0L
        /** Standing on the field since, 0 = not now. */
        var fieldSince = 0L
        var playMs = 0L
        var tickAt = 0L

        fun reset() {
            primed = false
            badges = -1; caught = -1; mapsec = -1
            champion = false; battle = false; trainer = false
            saves = 0
            pending = Kind.NONE; pendingArg = ""
            lastAt = 0L; fieldSince = 0L; playMs = 0L; tickAt = 0L
        }
    }

    /** The kind to keep now and its detail (NONE: nothing now). */
    data class Keep(val kind: Kind, val arg: String = "")

    private fun nonZero(now: Long) = if (now != 0L) now else 1L

    private fun note(w: Watch, k: Kind, arg: String?) {
        if (k <= w.pending) return // the bigger moment names the autosave (a badge over the area it was won in)
        w.pending = k
        w.pendingArg = (arg ?: "").take(ARG_MAX)
    }

    /**
     * One sample: what happened since the last is noted (the biggest moment waits for the field), and the kind to keep
     * now (NONE every other time). The game saving by itself clears what waits: it's in the save. Call [kept] once the
     * state is written (or it's tried again after [GAP_MS]).
     */
    fun check(w: Watch, s: Seen): Keep {
        if (!w.primed) {
            if (!s.valid) return Keep(Kind.NONE)
            w.reset()
            w.primed = true
            w.badges = s.badges
            w.caught = s.caught
            w.mapsec = s.mapsec
            w.champion = s.champion
            w.battle = s.battle
            w.trainer = s.battle && s.trainer
            w.saves = s.saves
            w.lastAt = nonZero(s.now) // a new area just after the start waits its gap like any other
            w.tickAt = s.now
            return Keep(Kind.NONE)
        }
        if (s.saves != w.saves) { // the game saved: what waited is in the save now
            w.saves = s.saves
            w.pending = Kind.NONE
            w.pendingArg = ""
            w.playMs = 0
            w.lastAt = nonZero(s.now)
        }
        if (s.valid) {
            if (s.battle) {
                w.battle = true
                w.trainer = w.trainer || s.trainer
            } else if (w.battle) {
                if (w.trainer && s.partyAlive) note(w, Kind.TRAINER, null)
                w.battle = false
                w.trainer = false
            }
            if (s.badges >= 0) {
                if (w.badges >= 0 && s.badges > w.badges) note(w, Kind.BADGE, null)
                w.badges = s.badges
            }
            if (s.caught >= 0) {
                if (w.caught >= 0 && s.caught > w.caught) note(w, Kind.CAUGHT, s.newest)
                w.caught = s.caught
            }
            if (s.champion && !w.champion) note(w, Kind.CHAMPION, null)
            w.champion = s.champion
            if (!s.battle && s.mapsec >= 0) {
                if (w.mapsec >= 0 && s.mapsec != w.mapsec && !s.place.isNullOrEmpty()) note(w, Kind.AREA, s.place)
                w.mapsec = s.mapsec
            }
            if (!s.battle) { // play time counts on the field and in its menus (a pause, a long gap counts a second at most)
                val d = s.now - w.tickAt
                w.playMs += if (d > w.tickCapMs || d < 0L) minOf(1000L, w.tickCapMs) else d
            }
        }
        w.tickAt = s.now
        if (w.playMs >= PLAY_MS) note(w, Kind.PLAYED, null)
        w.fieldSince = if (s.field && s.valid) (if (w.fieldSince != 0L) w.fieldSince else nonZero(s.now)) else 0L
        if (w.pending == Kind.NONE || w.fieldSince == 0L || s.now - w.fieldSince < SETTLE_MS) return Keep(Kind.NONE)
        val gap = if (w.pending == Kind.AREA) AREA_GAP_MS else GAP_MS
        if (w.lastAt != 0L && s.now - w.lastAt < gap) return Keep(Kind.NONE)
        w.lastAt = nonZero(s.now) // tried now: a write that fails is tried again a gap later
        return Keep(w.pending, w.pendingArg)
    }

    /** The state was written: nothing waits, the play clock starts again. */
    fun kept(w: Watch, now: Long) {
        w.pending = Kind.NONE
        w.pendingArg = ""
        w.playMs = 0
        w.lastAt = nonZero(now)
    }

    /**
     * What a save or an autosave holds: the save slots' summary ([`when`] seconds since 1970, 0 never; -1 = not known),
     * the party's lines ("NAME\tLV 31") and, for an autosave, what it was kept after. [saveTime] is the save file's date
     * as it was (an autosave: the save then; a save: the save it describes); [declined]: PLAY FROM SAVE was picked over
     * it, not asked again.
     */
    data class Info(
        val `when`: Long = 0L,
        val hours: Int = -1,
        val minutes: Int = -1,
        val badges: Int = -1,
        val party: Int = -1,
        val topLevel: Int = -1,
        val dex: Int = -1,
        val champion: Int = -1,
        val trainer: String = "",
        val place: String = "",
        val boss: String = "",
        val partyLines: List<String> = emptyList(),
        val kind: Kind = Kind.NONE,
        val arg: String = "",
        val saveTime: Long = 0L,
        val declined: Boolean = false,
    )

    // Values keep to one line: a line break would start a key of its own.
    private fun line(key: String, value: String) = "$key=" + value.replace('\n', ' ').replace('\r', ' ') + "\n"

    /** The summary file's text, the desktop's .autosave.ini / .saved.ini format. */
    fun format(a: Info): String = buildString {
        append("when=${a.`when`}\nsavetime=${a.saveTime}\nhours=${a.hours}\nminutes=${a.minutes}\nbadges=${a.badges}\n")
        append("party=${a.party}\ntoplevel=${a.topLevel}\ndex=${a.dex}\nchampion=${a.champion}\n")
        append(line("kind", a.kind.key))
        append(line("arg", a.arg))
        append(line("trainer", a.trainer))
        append(line("place", a.place))
        append(line("boss", a.boss))
        a.partyLines.take(PARTY).forEachIndexed { i, mon -> append(line("mon$i", mon)) }
        if (a.declined) append("declined=1\n")
    }

    /** [format]'s text read back; null when it says no date (nothing there). */
    fun parse(text: String): Info? {
        var a = Info()
        val mons = arrayOfNulls<String>(PARTY)
        for (raw in text.split('\n')) {
            val l = raw.trimEnd('\r')
            val eq = l.indexOf('=')
            if (eq < 0) continue
            val k = l.substring(0, eq)
            val v = l.substring(eq + 1)
            fun num() = v.trim().toIntOrNull() ?: 0
            fun big() = v.trim().toLongOrNull() ?: 0L
            a = when (k) {
                "when" -> a.copy(`when` = big())
                "savetime" -> a.copy(saveTime = big())
                "hours" -> a.copy(hours = num())
                "minutes" -> a.copy(minutes = num())
                "badges" -> a.copy(badges = num())
                "party" -> a.copy(party = num())
                "toplevel" -> a.copy(topLevel = num())
                "dex" -> a.copy(dex = num())
                "champion" -> a.copy(champion = num())
                "kind" -> a.copy(kind = Kind.of(v))
                "arg" -> a.copy(arg = v)
                "trainer" -> a.copy(trainer = v)
                "place" -> a.copy(place = v)
                "boss" -> a.copy(boss = v)
                "declined" -> a.copy(declined = num() != 0)
                else -> {
                    if (k.length == 4 && k.startsWith("mon") && k[3] in '0' until '0' + PARTY) mons[k[3] - '0'] = v
                    a
                }
            }
        }
        val count = mons.indexOfLast { it != null } + 1
        if (count > 0) a = a.copy(partyLines = List(count) { mons[it].orEmpty() })
        return a.takeIf { it.`when` > 0 }
    }

    /** Writes [a] to [file] through a temporary file and a rename: a write cut short never leaves half a summary. */
    fun write(file: File, a: Info): Boolean = runCatching {
        val tmp = File(file.path + ".tmp")
        tmp.writeText(format(a))
        if (!tmp.renameTo(file)) {
            file.delete()
            if (!tmp.renameTo(file)) {
                tmp.delete()
                return false
            }
        }
        true
    }.getOrDefault(false)

    /** [file]'s summary, or null with none. */
    fun read(file: File): Info? = runCatching { if (file.isFile) parse(file.readText()) else null }.getOrNull()

    private fun minutesOf(a: Info): Int = if (a.hours >= 0 && a.minutes >= 0) a.hours * 60 + a.minutes else -1

    /**
     * Whether to ask at the start: an autosave there (with a state), not declined, newer than the save file ([saveTime],
     * seconds, 0 none) by more than [NEWER_S] and than the state the app would resume from ([resumeTime], 0 none: that
     * one is the newer place), and not behind the save in play time when both are known.
     */
    fun ask(a: Info?, haveState: Boolean, saveTime: Long, resumeTime: Long, save: Info?): Boolean {
        if (a == null || !haveState || a.declined || a.`when` <= 0) return false
        if (saveTime != 0L && a.`when` <= saveTime + NEWER_S) return false // saved in the game since: the save has it all
        if (resumeTime != 0L && resumeTime + NEWER_S >= a.`when`) return false // left properly since: the resume is newer
        val am = minutesOf(a)
        val sm = save?.let(::minutesOf) ?: -1
        return am < 0 || sm < 0 || am >= sm
    }

    /** The card's facts for one side: badges, play time, party, place ("?" when not known). */
    data class Side(val badges: String, val time: String, val party: String, val place: String)

    fun side(a: Info): Side {
        val badges = if (a.badges >= 0) a.badges.toString() else "?"
        val time = if (a.hours >= 0) "%d H %02d M".format(a.hours, maxOf(a.minutes, 0)) else "?"
        val count = if (a.partyLines.isNotEmpty()) a.partyLines.size else a.party
        val party = when {
            count > 0 && a.topLevel > 0 -> "$count, TOP LV ${a.topLevel}"
            count > 0 -> "$count"
            else -> "?"
        }
        return Side(badges, time, party, a.place.ifEmpty { "?" })
    }

    /** Which side is further on, for the card's green: 1 the autosave, -1 the save, 0 can't tell. */
    fun further(autosave: Info, save: Info): Int {
        if (autosave.badges >= 0 && save.badges >= 0 && autosave.badges != save.badges) return if (autosave.badges > save.badges) 1 else -1
        val am = minutesOf(autosave)
        val sm = minutesOf(save)
        if (am >= 0 && sm >= 0 && am != sm) return if (am > sm) 1 else -1
        if (autosave.dex >= 0 && save.dex >= 0 && autosave.dex != save.dex) return if (autosave.dex > save.dex) 1 else -1
        if (autosave.`when` != 0L && save.`when` != 0L && autosave.`when` != save.`when`) return if (autosave.`when` > save.`when`) 1 else -1
        return 0
    }

    /** When a summary was made, as the desktop's library_ago says it: an English key and its number for tr(). */
    fun agoKey(then: Long, now: Long): Pair<String, Long>? {
        if (then <= 0) return null
        val d = now - then
        return when {
            d < 60 -> "JUST NOW" to 0L
            d < 3600 -> "{0} MIN AGO" to d / 60
            d < 86400 -> "{0} H AGO" to d / 3600
            d < 2 * 86400 -> "YESTERDAY" to 0L
            d < 14 * 86400 -> "{0} DAYS AGO" to d / 86400
            d < 70 * 86400 -> "{0} WEEKS AGO" to d / (7 * 86400)
            else -> "LONG AGO" to 0L
        }
    }
}

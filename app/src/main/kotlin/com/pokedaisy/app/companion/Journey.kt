package com.pokedaisy.app.companion

import androidx.compose.runtime.mutableStateOf
import com.pokedaisy.app.companion.data.PokedexSource
import com.pokedaisy.app.companion.data.SnapshotView
import com.pokedaisy.app.companion.data.gameGuide
import com.pokedaisy.app.companion.data.guideId
import com.pokedaisy.app.companion.data.speciesName
import java.io.File

/**
 * JOURNEY (the JOURNEY tab), as the desktop host has it (3ds/core/pd_journey.c): a timeline the save writes as it's
 * played - each badge, each GUIDE boss beaten, each new catch, each shiny that joins the party, each NUZLOCKE partner
 * that falls, becoming champion. Each sample is compared with the last one kept and a line goes on for what's new. One
 * text file a game (`journey/<crc>.txt`), in the desktop's format. WEEKLY CHALLENGES count its lines ([total]).
 */
object Journey {
    const val START = 0
    const val BADGE = 1
    const val BOSS = 2
    const val CATCH = 3
    const val SHINY = 4
    const val FALLEN = 5
    const val CHAMPION = 6
    const val KINDS = 7

    /** Lines kept; past that the oldest catches go first. */
    const val MAX = 400
    /** More new catches than this in one sample is another save, not a catch. */
    private const val BURST = 6
    private const val TEXT = 47

    data class Event(val at: Long, val hours: Int, val minutes: Int, val kind: Int, val title: String, val detail: String)

    /** One game's journey: its lines (oldest first) and what the last sample showed. */
    data class Log(
        val events: List<Event> = emptyList(),
        val primed: Boolean = false,
        val badges: Int = 0,
        val bosses: Set<Int> = emptySet(),
        val caught: Set<Int> = emptySet(),
        val shinies: List<Long> = emptyList(),
        val fallenCount: Int = 0,
        val champion: Boolean = false,
        val dropped: IntArray = IntArray(KINDS),
    ) {
        fun count(kind: Int): Int = if (kind !in 0 until KINDS) events.size else events.count { it.kind == kind }
        /** Lines of a kind ever written, the ones dropped when it was full too. */
        fun total(kind: Int): Int = if (kind !in 0 until KINDS) count(kind) else count(kind) + dropped[kind]
        override fun equals(other: Any?) = other is Log && events == other.events && primed == other.primed &&
            badges == other.badges && bosses == other.bosses && caught == other.caught && shinies == other.shinies &&
            fallenCount == other.fallenCount && champion == other.champion && dropped.contentEquals(other.dropped)
        override fun hashCode() = events.hashCode()
    }

    /** The running game's journey (the tab reads it). */
    val log = mutableStateOf(Log())

    @Volatile private var file: File? = null

    fun begin(dir: File, crc: String) {
        val f = File(dir, "$crc.txt")
        file = f
        log.value = runCatching { if (f.isFile) decode(f.readText()) else null }.getOrNull() ?: Log()
    }

    fun end() {
        file = null
    }

    private val ORDINAL = listOf("First", "Second", "Third", "Fourth", "Fifth", "Sixth", "Seventh", "Eighth")

    private fun clip(s: String) = s.replace('\t', ' ').replace('\n', ' ').replace('\r', ' ').take(TEXT)

    /** The save in [snap] into the running game's journey; returns the lines it added. Emu thread. */
    fun onSample(snap: SnapshotView, now: Long = System.currentTimeMillis() / 1000): List<Event> {
        val f = file ?: return emptyList()
        if (!snap.connected || snap.unsupported || snap.auto) return emptyList()
        val before = log.value
        val after = sample(before, snap, now) ?: return emptyList()
        if (after == before) return emptyList()
        log.value = after
        runCatching { f.parentFile?.mkdirs(); f.writeText(encode(after)) }
        return after.events.filter { it !in before.events }
    }

    /** [j] after one sample; null when the save can't be read yet. */
    fun sample(j: Log, snap: SnapshotView, now: Long): Log? {
        val p = snap.progress ?: return null
        val card = snap.trainerCard
        val guide = gameGuide(guideId(snap.game, snap.guideTables))
        val bossList = guide?.bosses.orEmpty()
        val badges = (card?.badges ?: 0) and 0xFF
        val bosses = bossList.indices.filter { bossList[it].isDone(p) }.toSet()
        val dex = snap.pokedex
        val caught = dex?.caught ?: j.caught
        val champion = Fame.sampleOf(snap)?.champion != null
        val where = snap.location.mapSecName.takeIf { it.isNotEmpty() }.orEmpty()
        val hours = card?.hours ?: 0
        val minutes = card?.minutes ?: 0
        val events = j.events.toMutableList()
        val dropped = j.dropped.copyOf()
        fun add(kind: Int, title: String, detail: String) {
            if (events.size >= MAX) {
                val drop = events.indexOfFirst { it.kind == CATCH }.coerceAtLeast(0)
                events[drop].kind.takeIf { it in 0 until KINDS }?.let { dropped[it]++ }
                events.removeAt(drop)
            }
            events += Event(now, hours, minutes, kind, clip(title), clip(detail))
        }
        val nuz = if (Nuzlocke.on) Nuzlocke.run.mons else null
        val dead = nuz?.filter { it.dead }.orEmpty()
        val newCatches = (caught - j.caught).size
        val lost = (j.badges and badges.inv()) != 0 || (j.bosses - bosses).isNotEmpty()
        if (!j.primed || lost || newCatches > BURST) {
            val fresh = !j.primed && j.events.isEmpty()
            if (fresh || lost) add(START, if (fresh) "Journey log started" else "Another save", where)
            val shinies = snap.party.filter { it.shiny && !it.isEgg }.map { it.personality }
            return Log(events, true, badges, bosses, caught, shinies, dead.size, champion, dropped)
        }
        // Badges, counted as they come (the fourth badge earned, whichever gym gave it).
        var had = Integer.bitCount(j.badges)
        for (i in 0 until 8) if ((badges shr i and 1) != 0 && (j.badges shr i and 1) == 0) {
            add(BADGE, "${ORDINAL[had.coerceAtMost(7)]} badge", where)
            had++
        }
        // Bosses beaten.
        for (i in bosses.sorted()) if (i !in j.bosses) bossList.getOrNull(i)?.let { add(BOSS, "Beat ${it.title}", it.where) }
        // New catches, by dex number.
        if (dex != null) for (n in (caught - j.caught).sorted()) {
            val name = runCatching { PokedexSource.speciesFor(dex.tables, n).takeIf { it > 0 }?.let(::speciesName) }.getOrNull()
            add(CATCH, if (name != null && !name.startsWith("Species#")) "Caught $name" else "Caught No. $n", where)
        }
        // A shiny in the party not seen before.
        val shinies = j.shinies.toMutableList()
        for (m in snap.party.take(6)) {
            if (!m.shiny || m.isEgg || m.personality in shinies) continue
            shinies += m.personality
            add(SHINY, "${if (shinies.size == 1) "First shiny:" else "Shiny:"} ${m.shownName}", "Lv${m.level}")
        }
        // NUZLOCKE: partners fallen since.
        var fallen = j.fallenCount
        if (nuz != null) {
            dead.drop(j.fallenCount).forEach { m ->
                add(FALLEN, "${m.name} fell", if (m.diedIn.isNotEmpty()) "Lv${m.diedLevel}, ${m.diedIn}" else "Lv${m.diedLevel}")
            }
            fallen = dead.size
        }
        if (champion && !j.champion) add(CHAMPION, "Became champion", "Hall of Fame")
        return Log(events, true, badges, bosses, caught, shinies, fallen, champion, dropped)
    }

    private fun hex(set: Set<Int>, bytes: Int, base: Int): String {
        val b = ByteArray(bytes)
        for (n in set) { val i = n - base; if (i in 0 until bytes * 8) b[i / 8] = (b[i / 8].toInt() or (1 shl (i % 8))).toByte() }
        return b.joinToString("") { "%02x".format(it.toInt() and 0xFF) }
    }

    private fun unhex(s: String, base: Int): Set<Int> = buildSet {
        for (i in 0 until s.length / 2) {
            val v = s.substring(2 * i, 2 * i + 2).toIntOrNull(16) ?: continue
            for (b in 0 until 8) if (v shr b and 1 != 0) add(i * 8 + b + base)
        }
    }

    /** The desktop's text: "v1", the state, then one "e\t..." line per event. Bosses by index, catches by number. */
    fun encode(j: Log): String = buildString {
        append("v1\n")
        if (j.primed) {
            append("state\t${j.badges}\t${j.fallenCount}\t${if (j.champion) 1 else 0}\n")
            append("bosses\t${hex(j.bosses, 16, 0)}\n")
            append("caught\t${hex(j.caught, maxOf(128, ((j.caught.maxOrNull() ?: 0) + 7) / 8), 1)}\n")
            append("shinies")
            j.shinies.forEach { append("\t%08x".format(it and 0xFFFFFFFFL)) }
            append("\n")
        }
        if (j.dropped.any { it != 0 }) append("dropped" + j.dropped.joinToString("") { "\t$it" } + "\n")
        j.events.forEach { e -> append("e\t${e.at}\t${e.hours}\t${e.minutes}\t${e.kind}\t${e.title}\t${e.detail}\n") }
    }

    fun decode(text: String): Log? {
        if (!text.startsWith("v1")) return null
        var j = Log()
        val events = mutableListOf<Event>()
        for (raw in text.lineSequence()) {
            val f = raw.trimEnd('\r').split('\t')
            when (f[0]) {
                "state" -> if (f.size >= 4) j = j.copy(primed = true, badges = f[1].toIntOrNull() ?: 0,
                    fallenCount = f[2].toIntOrNull() ?: 0, champion = f[3] == "1")
                "dropped" -> j = j.copy(dropped = IntArray(KINDS) { k -> f.getOrNull(k + 1)?.toIntOrNull()?.coerceAtLeast(0) ?: 0 })
                "bosses" -> j = j.copy(bosses = unhex(f.getOrElse(1) { "" }, 0))
                "caught" -> j = j.copy(caught = unhex(f.getOrElse(1) { "" }, 1))
                "shinies" -> j = j.copy(shinies = f.drop(1).mapNotNull { it.toLongOrNull(16) })
                "e" -> if (f.size >= 6 && events.size < MAX) events += Event(
                    f[1].toLongOrNull() ?: 0, f[2].toIntOrNull() ?: 0, f[3].toIntOrNull() ?: 0,
                    (f[4].toIntOrNull() ?: 0).takeIf { it in 0 until KINDS } ?: START, f[5], f.getOrElse(6) { "" },
                )
            }
        }
        return j.copy(events = events)
    }
}

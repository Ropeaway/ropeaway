package com.pokedaisy.app.companion

import androidx.compose.runtime.mutableStateOf
import com.pokedaisy.app.companion.data.SnapshotView
import com.pokedaisy.app.companion.data.gameGuide
import com.pokedaisy.app.companion.data.guideId
import java.io.File

/**
 * HALL OF FAME (the FAME tab), as the desktop host has it (3ds/core/pd_fame.c): every game played in one place, how far
 * each save got (badges, the GUIDE's bosses beaten, the POKéDEX, play time), a DONE figure, and the day it became
 * champion with its team then. One record a game, kept as text in `fame/<crc>.txt` in the same format as the desktop's,
 * so a record can move between the two. Samples come from the game's loop ([onSample], emu thread); the tab reads
 * [records] (Compose state). The desktop's champion picture isn't taken here.
 */
object Fame {
    data class Mon(val name: String, val level: Int)

    data class Record(
        val crc: String,
        val game: String = "",
        val firstSeen: Long = 0,
        val lastPlayed: Long = 0,
        /** Of 8; -1 = not known for this game. */
        val badges: Int = -1,
        val bosses: Int = 0,
        /** 0 = no GUIDE bosses. */
        val bossTotal: Int = 0,
        val dexCaught: Int = 0,
        /** 0 = no POKéDEX read. */
        val dexTotal: Int = 0,
        val hours: Int = 0,
        val minutes: Int = 0,
        val champion: Boolean = false,
        /** Unix seconds; 0 = not seen happening. */
        val championAt: Long = 0,
        val championHours: Int = 0,
        val championMinutes: Int = 0,
        /** The party as it is, until the champion's (then kept). */
        val team: List<Mon> = emptyList(),
        val hasThumb: Boolean = false,
    ) {
        /** 0-100: champion 30, the bosses (else the badges) 40, the POKéDEX 30; a part the game lacks hands its share on. */
        val percent: Int get() {
            var share = 30.0
            var done = if (champion) 30.0 else 0.0
            if (bossTotal > 0) { share += 40; done += 40.0 * bosses / bossTotal }
            else if (badges >= 0) { share += 40; done += 40.0 * badges / 8 }
            if (dexTotal > 0) { share += 30; done += 30.0 * dexCaught / dexTotal }
            return (100.0 * done / share + 0.5).toInt().coerceIn(0, 100)
        }
    }

    /** What one sample of a save shows (built from a [SnapshotView] by [sampleOf]). */
    data class Sample(
        val badges: Int,
        val bosses: Int,
        val bossTotal: Int,
        val dexCaught: Int,
        val dexTotal: Int,
        val hours: Int,
        val minutes: Int,
        /** The champion's play time (h, m), or null = not champion. */
        val champion: Pair<Int, Int>?,
        val team: List<Mon>,
    )

    const val CHANGED = 1
    const val NEW_CHAMPION = 2

    /** Every record, newest played first (the tab's list). */
    val records = mutableStateOf<List<Record>>(emptyList())
    /** The running game's crc, or null. */
    val current = mutableStateOf<String?>(null)

    @Volatile private var folder: File? = null
    private var lastWritten = 0L

    /** "Pokémon FireRed" -> "FireRed"; a hack's own title stays. */
    fun gameName(title: String): String {
        for (p in listOf("Pokémon ", "Pokemon ")) if (title.startsWith(p) && title.length > p.length) return title.substring(p.length)
        return title
    }

    /** A game starts: its record (if any) and every other one load from [dir]. */
    fun begin(dir: File, crc: String) {
        folder = dir
        current.value = crc
        records.value = load(dir)
    }

    fun end() {
        current.value = null
    }

    fun load(dir: File): List<Record> =
        (dir.listFiles { f -> f.name.endsWith(".txt") }.orEmpty()).mapNotNull { f ->
            runCatching { decode(f.name.removeSuffix(".txt"), f.readText()) }.getOrNull()
        }.sortedWith(compareByDescending<Record> { it.lastPlayed }.thenBy { it.game })

    /** The save in [snap] into the running game's record; true when it just became champion. Emu thread. */
    fun onSample(snap: SnapshotView, title: String, now: Long = System.currentTimeMillis() / 1000): Boolean {
        val crc = current.value ?: return false
        val dir = folder ?: return false
        if (!snap.connected || snap.unsupported || snap.auto) return false
        val sample = sampleOf(snap) ?: return false
        val list = records.value
        val before = list.firstOrNull { it.crc == crc } ?: Record(crc, game = gameName(title), firstSeen = now)
        val (rec, bits) = update(before.copy(game = before.game.ifEmpty { gameName(title) }), sample, now)
        // Written on a change, and every few minutes for LAST PLAYED.
        if (bits != 0 || now - lastWritten >= 300) {
            lastWritten = now
            runCatching { dir.mkdirs(); File(dir, "$crc.txt").writeText(encode(rec)) }
        }
        records.value = (list.filter { it.crc != crc } + rec).sortedWith(compareByDescending<Record> { it.lastPlayed }.thenBy { it.game })
        return bits and NEW_CHAMPION != 0
    }

    fun sampleOf(snap: SnapshotView): Sample? {
        val card = snap.trainerCard
        val p = snap.progress
        val guide = if (p != null) gameGuide(guideId(snap.game, snap.guideTables)) else null
        val bosses = guide?.bosses.orEmpty()
        val dex = snap.pokedex
        val dexTotal = dex?.let { if (it.national) it.tables.nationalCount else it.tables.regionalCount } ?: 0
        if (card == null && p == null && dex == null) return null
        val champion = when {
            card != null && card.hofDebut != 0 -> (card.hofDebut ushr 16) to ((card.hofDebut shr 8) and 0xFF)
            p != null && bosses.isNotEmpty() -> {
                val b = bosses.firstOrNull { it.title.startsWith("CHAMPION", ignoreCase = true) } ?: bosses.last()
                if (b.isDone(p)) (card?.hours ?: 0) to (card?.minutes ?: 0) else null
            }
            else -> null
        }
        return Sample(
            badges = card?.let { Integer.bitCount(it.badges).coerceAtMost(8) } ?: -1,
            bosses = if (p == null) 0 else bosses.count { it.isDone(p) },
            bossTotal = bosses.size,
            dexCaught = if (dexTotal > 0) dex?.caught?.size ?: 0 else 0,
            dexTotal = dexTotal,
            hours = card?.hours ?: 0,
            minutes = card?.minutes ?: 0,
            champion = champion,
            team = snap.party.take(6).map { Mon(if (it.isEgg) "EGG" else it.shownName, if (it.isEgg) 0 else it.level) },
        )
    }

    /** The record after [s]; returns it and [CHANGED] / [NEW_CHAMPION] bits. */
    fun update(rec: Record, s: Sample, now: Long): Pair<Record, Int> {
        var r = rec.copy(
            badges = s.badges, bosses = s.bosses, bossTotal = s.bossTotal, dexCaught = s.dexCaught, dexTotal = s.dexTotal,
            hours = if (s.hours != 0 || s.minutes != 0) s.hours else rec.hours,
            minutes = if (s.hours != 0 || s.minutes != 0) s.minutes else rec.minutes,
        )
        var bits = 0
        val ch = s.champion
        if (ch != null && !r.champion) {
            r = r.copy(champion = true, championAt = now, championHours = ch.first, championMinutes = ch.second, team = s.team)
            bits = bits or NEW_CHAMPION
        } else if (!r.champion && s.team.isNotEmpty()) {
            r = r.copy(team = s.team)
        }
        // Another save in the same game, started over: the record follows it.
        if (ch == null && r.champion && r.badges <= 0 && r.bosses == 0) {
            r = r.copy(champion = false, championAt = 0, championHours = 0, championMinutes = 0, hasThumb = false, team = s.team)
        }
        if (r != rec) bits = bits or CHANGED
        r = r.copy(lastPlayed = now, firstSeen = if (r.firstSeen == 0L) now else r.firstSeen)
        return r to bits
    }

    private fun clean(s: String) = s.replace('\t', ' ').replace('\n', ' ').replace('\r', ' ')

    /** The desktop's text: "v1", then a "key\tvalue" line each. */
    fun encode(r: Record): String = buildString {
        append("v1\n")
        append("game\t${clean(r.game)}\n")
        append("seen\t${r.firstSeen}\t${r.lastPlayed}\n")
        append("badges\t${r.badges}\n")
        append("bosses\t${r.bosses}\t${r.bossTotal}\n")
        append("dex\t${r.dexCaught}\t${r.dexTotal}\n")
        append("time\t${r.hours}\t${r.minutes}\n")
        if (r.champion) append("champion\t${r.championAt}\t${r.championHours}\t${r.championMinutes}\n")
        r.team.take(6).forEach { append("mon\t${clean(it.name)}\t${it.level}\n") }
        append("thumb\t${if (r.hasThumb) 1 else 0}\n")
    }

    fun decode(crc: String, text: String): Record? {
        if (!text.startsWith("v1")) return null
        var r = Record(crc)
        val team = mutableListOf<Mon>()
        for (raw in text.lineSequence()) {
            val f = raw.trimEnd('\r').split('\t')
            fun n(i: Int) = f.getOrNull(i)?.trim()?.toLongOrNull() ?: 0L
            r = when (f[0]) {
                "game" -> r.copy(game = f.getOrElse(1) { "" })
                "seen" -> r.copy(firstSeen = n(1), lastPlayed = n(2))
                "badges" -> r.copy(badges = n(1).toInt())
                "bosses" -> r.copy(bosses = n(1).toInt(), bossTotal = n(2).toInt())
                "dex" -> r.copy(dexCaught = n(1).toInt(), dexTotal = n(2).toInt())
                "time" -> r.copy(hours = n(1).toInt(), minutes = n(2).toInt())
                "champion" -> r.copy(champion = true, championAt = n(1), championHours = n(2).toInt(), championMinutes = n(3).toInt())
                "mon" -> { if (team.size < 6 && f.size > 1) team += Mon(f[1], n(2).toInt()); r }
                "thumb" -> r.copy(hasThumb = n(1) != 0L)
                else -> r
            }
        }
        return r.copy(team = team)
    }
}

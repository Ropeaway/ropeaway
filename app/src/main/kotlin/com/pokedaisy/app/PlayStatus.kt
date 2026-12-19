package com.pokedaisy.app

import java.io.File

/**
 * PLAY STATUS: where each game stands for the player: NEW, UP NEXT, PLAYING, ON HOLD, DONE or DROPPED. The desktop's
 * linux/play_status.c is the same rules and the same file: change one, change both (PlayStatusTest and
 * test_play_status.c check the same cases).
 *
 * The player sets it from a game's menu (STATUS); two moves happen by themselves:
 *  - NEW, UP NEXT or ON HOLD becomes PLAYING after an hour of real play since the status was set (each press to the
 *    next counts, two minutes at most, so a game left idle on its menu stops counting) and, where the companion reads
 *    the POKEDEX, at least 3 caught.
 *  - Anything but DROPPED becomes DONE when the Hall of Fame is entered while you play.
 * DONE and DROPPED never move by themselves. Setting a status starts its hour again.
 *
 * Kept in ropeaway-status.txt in the folder that holds the game (a fan game: the folder that holds its folder), a line
 * a game by its file name, so a synced games folder carries it to every device; [dataFile] keeps a copy by the whole
 * path for a folder that can't be written. The newest line (its stamp) wins; a sync tool's conflict copies
 * (ropeaway-status.sync-conflict-*.txt) are merged in, then removed on the next write.
 */
object PlayStatus {
    const val NEW = 0
    const val UP_NEXT = 1
    const val PLAYING = 2
    const val ON_HOLD = 3
    const val DONE = 4
    const val DROPPED = 5
    const val COUNT = 6

    const val FILE = "ropeaway-status.txt"
    const val DATA = "play-status.txt"
    const val AUTO_MINUTES = 60
    const val AUTO_CAUGHT = 3
    const val IDLE_MS = 120_000L

    val WORDS = listOf("new", "up-next", "playing", "on-hold", "done", "dropped")
    val NAMES = listOf("NEW", "UP NEXT", "PLAYING", "ON HOLD", "DONE", "DROPPED")
    val TITLES = listOf("New", "Up next", "Playing", "On hold", "Done", "Dropped")
    val HINTS = listOf("NOT STARTED", "PLAY IT SOON", "ON IT NOW", "PAUSED FOR NOW", "FINISHED", "NOT GOING BACK")

    fun of(word: String): Int = WORDS.indexOf(word)

    data class Record(
        val game: String,
        val status: Int = NEW,
        val set: Long = 0,        // seconds, 0 = never
        val byHand: Boolean = false,
        val minutes: Int = 0,     // real play since it was set
        val caught: Int = -1,     // -1 = not known
        val stamp: Long = 0,      // the line's last change (seconds): the newest wins
    )

    // ---------------------------------------------------------------- the file

    fun parseLine(line: String): Record? {
        val f = line.trimEnd('\r').split('\t')
        if (f.size < 7 || f[0].isEmpty() || line.startsWith("#")) return null
        val status = of(f[1]).takeIf { it >= 0 } ?: return null
        return Record(
            game = f[0], status = status, set = f[2].toLongOrNull() ?: 0, byHand = f[3] == "hand",
            minutes = (f[4].toIntOrNull() ?: 0).coerceAtLeast(0), caught = (f[5].toIntOrNull() ?: -1).coerceAtLeast(-1),
            stamp = f[6].trim().toLongOrNull() ?: 0,
        )
    }

    /** [r] into [book] over an older line of its game (a newer one there stays). */
    fun merge(book: MutableMap<String, Record>, r: Record) {
        val had = book[r.game]
        if (had == null || r.stamp >= had.stamp) book[r.game] = r
    }

    fun parse(book: MutableMap<String, Record>, text: String?) {
        text?.lineSequence()?.forEach { line -> parseLine(line)?.let { merge(book, it) } }
    }

    fun text(book: Map<String, Record>): String = buildString {
        append("# Ropeaway's play status: one line a game (file, status, set, by, minutes, caught, stamp).\n")
        append("# Both apps keep it; a synced folder carries it to your other devices.\n")
        for (r in book.values.sortedBy { it.game }) {
            if (r.game.isEmpty() || '\t' in r.game || '\n' in r.game) continue
            append("${r.game}\t${WORDS.getOrElse(r.status) { WORDS[0] }}\t${r.set}\t${if (r.byHand) "hand" else "auto"}\t${r.minutes}\t${r.caught}\t${r.stamp}\n")
        }
    }

    // ---------------------------------------------------------------- the rules

    /** The player picks [status]: set now, its hour starts again. */
    fun set(r: Record, status: Int, now: Long, byHand: Boolean): Record =
        if (status !in 0 until COUNT) r else r.copy(status = status, set = now, byHand = byHand, minutes = 0, stamp = now)

    /** After [minutes] more of real play, [caught] seen (-1 not known) and whether the Hall of Fame was just entered: the
     * record kept (minutes and caught always) and the status it moved to by itself, or -1. */
    fun auto(r0: Record, minutes: Int, caught: Int, hallOfFame: Boolean, now: Long): Pair<Record, Int> {
        var r = r0
        if (minutes > 0) r = r.copy(minutes = r.minutes + minutes)
        if (caught >= 0) r = r.copy(caught = caught)
        if (minutes > 0 || caught >= 0) r = r.copy(stamp = now)
        val to = when {
            hallOfFame && r.status != DONE && r.status != DROPPED -> DONE
            (r.status == NEW || r.status == UP_NEXT || r.status == ON_HOLD) && r.minutes >= AUTO_MINUTES &&
                (r.caught < 0 || r.caught >= AUTO_CAUGHT) -> PLAYING
            else -> -1
        }
        if (to >= 0) r = set(r, to, now, false).copy(caught = r.caught)
        return r to to
    }

    /** Real play's clock, from the presses alone: each press to the next counts, [IDLE_MS] at most. Times in ms. */
    class Clock {
        var lastInput = 0L; private set
        var ms = 0L; private set
        var started = false; private set
        @Synchronized fun input(now: Long) {
            end(now)
            lastInput = now
            started = true
        }
        /** The run's end (or a pause): the time since the last press, as above. */
        @Synchronized fun end(now: Long) {
            if (!started) return
            ms += (now - lastInput).coerceIn(0, IDLE_MS)
            lastInput = now
        }
        /** A pause: [end], then the clock waits for the next press (the pause itself never counts). */
        @Synchronized fun stop(now: Long) {
            end(now)
            started = false
        }
        /** Whole minutes out (the rest stays). */
        @Synchronized fun takeMinutes(): Int {
            val m = (ms / 60_000).toInt()
            ms -= m * 60_000L
            return m
        }
        @Synchronized fun reset() { lastInput = 0; ms = 0; started = false }
    }

    // ---------------------------------------------------------------- files

    /** The game's name in its folder's file (a fan game: its folder's name). */
    fun key(game: File): String = game.name

    fun folderFile(game: File): File? = game.absoluteFile.parentFile?.let { File(it, FILE) }

    fun dataFile(filesDir: File): File = File(filesDir, DATA)

    private fun readText(f: File): String? = runCatching { if (f.isFile && f.length() < (4 shl 20)) f.readText() else null }.getOrNull()

    private fun conflicts(file: File): List<File> =
        file.parentFile?.listFiles { f -> f.name.startsWith("ropeaway-status.sync-conflict-") && f.name.endsWith(".txt") }
            ?.sortedBy { it.name }?.take(8).orEmpty()

    private fun readFolder(file: File): Pair<MutableMap<String, Record>, List<File>> {
        val book = HashMap<String, Record>()
        parse(book, readText(file))
        val copies = conflicts(file)
        copies.forEach { parse(book, readText(it)) }
        return book to copies
    }

    private fun writeText(f: File, text: String): Boolean = runCatching {
        val tmp = File(f.path + ".tmp")
        tmp.writeText(text)
        tmp.renameTo(f) || (f.delete() && tmp.renameTo(f)) || run { tmp.delete(); false }
    }.getOrDefault(false)

    private fun pick(folder: Record?, data: Record?, game: File): Record {
        val r = if (folder != null && (data == null || folder.stamp >= data.stamp)) folder else data
        return (r ?: Record(key(game))).copy(game = key(game))
    }

    /** [game]'s record: its folder's file (and conflict copies) and the app's copy, the newest; NEW when none. */
    fun read(filesDir: File, game: File): Record {
        val folder = folderFile(game)?.let { readFolder(it).first[key(game)] }
        val data = HashMap<String, Record>().also { parse(it, readText(dataFile(filesDir))) }[game.absolutePath]
        return pick(folder, data, game)
    }

    /** [r] written to both; true when one of them took it. */
    fun write(filesDir: File, game: File, r: Record): Boolean {
        var any = false
        folderFile(game)?.let { file ->
            val (book, copies) = readFolder(file)
            merge(book, r.copy(game = key(game)))
            if (writeText(file, text(book))) {
                any = true
                copies.forEach { it.delete() }
            }
        }
        val data = dataFile(filesDir)
        val book = HashMap<String, Record>().also { parse(it, readText(data)) }
        merge(book, r.copy(game = game.absolutePath))
        if (writeText(data, text(book))) any = true
        return any
    }

    /** Many games at once (the game list): each folder's file read once. */
    class Cache(private val filesDir: File) {
        private val folders = HashMap<String, Map<String, Record>>()
        private val data by lazy { HashMap<String, Record>().also { parse(it, readText(dataFile(filesDir))) } }
        fun get(game: File): Record {
            val file = folderFile(game)
            val book = file?.let { folders.getOrPut(it.path) { readFolder(it).first } }
            return pick(book?.get(key(game)), data[game.absolutePath], game)
        }
    }
}

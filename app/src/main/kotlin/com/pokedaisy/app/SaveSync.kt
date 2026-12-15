package com.pokedaisy.app

import android.util.Log
import java.io.File
import java.security.MessageDigest
import java.text.SimpleDateFormat
import java.util.Calendar
import java.util.Date
import java.util.Locale

/**
 * SYNC FOLDER (Settings > FOLDERS, [Prefs.saveSyncDir]): a game's save kept in a folder another app syncs (Syncthing,
 * a cloud drive's folder), so two devices play the same save. The desktop does the same with the same files
 * (linux/save_sync.c): a save synced on one is offered on the other.
 *
 * When a game closes its save is copied there as `<game>.sav`, with `<game>.json` beside it (the save's SHA-1, when it
 * was last written, the device and the app's version); `<game>` is the ROM's file name without its extension. When a
 * game starts from the library and the folder's copy is different and newer, the player is asked: USE SYNCED SAVE
 * (the save here backed up first), KEEP THIS ONE, or LATER. Nothing is merged, nothing is written while the game runs,
 * and every save replaced is backed up first.
 *
 * Which side changed is told by the copy this device last synced (`<files>/save-sync/<game>.json`, its SHA-1): the
 * folder's copy is new to us when it differs from that one, the save here is new when it does. Both new is a CONFLICT,
 * which always asks and shows both times. Before a first sync on this device the times decide.
 */
object SaveSync {

    enum class State {
        /** The folder has no copy of this game's save: nothing to ask; the save goes there on close. */
        NO_COPY,
        /** The folder's copy is this save. */
        SAME,
        /** The save here changed since the last sync (or, before a first one, is newer): it goes on close. */
        MINE_NEWER,
        /** The folder's copy changed since the last sync (or is newer, or there's no save here): ask. */
        THEIRS_NEWER,
        /** Both changed since the last sync: ask, with both times. */
        CONFLICT,
        /** The folder's copy can't be read or doesn't match its note (still syncing?): left alone. */
        UNREADABLE,
        /** The sync folder can't be reached. */
        NO_FOLDER,
    }

    enum class Push {
        /** The save is in the folder now. */
        PUSHED,
        /** The folder already had it. */
        SAME,
        /** There's no save to send (none, empty, or a blank chip). */
        NONE,
        /** The folder has a copy this device hasn't seen (or can't read): left alone, the next start asks. */
        HELD,
        /** Couldn't write the folder's copy (or back the old one up): it's as it was. */
        FAILED,
    }

    /** Why USE SYNCED SAVE didn't replace the save (it's as it was). */
    enum class NotUsed {
        /** The folder's copy changed since the question, or can't be read now. */
        COPY_CHANGED,
        /** The save here changed since the question (another app wrote it). */
        SAVE_CHANGED,
        /** The save here couldn't be backed up. */
        NO_BACKUP,
        /** The synced copy couldn't be written over it. */
        WRITE_FAILED,
    }

    /** A synced copy's note (`<game>.json`), and the record of the last sync on this device. [time] in seconds. */
    data class Meta(val sha1: String, val time: Long = 0, val device: String = "", val app: String = "", val size: Long = 0)

    /** What a game's start found. */
    class Check(
        val state: State,
        /** A save is here (not empty, not a blank chip). */
        val local: Boolean = false,
        val localSha: String = "",
        /** When it was last written, seconds since 1970. */
        val localTime: Long = 0,
        /** The folder's note (SAME, MINE_NEWER, THEIRS_NEWER, CONFLICT). */
        val remote: Meta? = null,
        /** The SHA-1 this device last synced, "" none. */
        val last: String = "",
    ) {
        val asks get() = state == State.THEIRS_NEWER || state == State.CONFLICT
    }

    private val MAX_BYTES get() = GameSaves.MAX_BYTES.toLong()

    /** The decision alone: see [State]. [localSha] "" when there's no save here; [remote] null when the folder has no
     * copy; [remoteOk] its save reads and matches the note; [last] "" before a first sync. */
    fun decide(localSha: String, localTime: Long, remote: Meta?, remoteOk: Boolean, last: String): State {
        if (remote == null) return State.NO_COPY
        if (!remoteOk) return State.UNREADABLE
        if (localSha.isEmpty()) return State.THEIRS_NEWER   // nothing here to lose: still asked
        if (localSha == remote.sha1) return State.SAME
        if (last.isNotEmpty()) {
            val mine = localSha != last
            val theirs = remote.sha1 != last
            if (mine && theirs) return State.CONFLICT
            return if (theirs) State.THEIRS_NEWER else State.MINE_NEWER
        }
        // No sync on this device yet: the newer one wins the question, and the save here keeps a tie.
        return if (remote.time > localTime) State.THEIRS_NEWER else State.MINE_NEWER
    }

    private fun plain(s: String) = s.filter { it >= ' ' && it != '"' && it != '\\' }

    /** `<game>.json`'s text, as the desktop writes it. */
    fun format(m: Meta): String =
        "{\n  \"sha1\": \"${m.sha1}\",\n  \"time\": ${m.time},\n  \"device\": \"${plain(m.device)}\",\n" +
            "  \"app\": \"${plain(m.app)}\",\n  \"size\": ${m.size}\n}\n"

    private fun stringOf(text: String, key: String): String? =
        Regex("\"" + Regex.escape(key) + "\"\\s*:\\s*\"([^\"]*)\"").find(text)?.groupValues?.get(1)

    private fun numberOf(text: String, key: String): Long =
        Regex("\"" + Regex.escape(key) + "\"\\s*:\\s*(-?\\d+)").find(text)?.groupValues?.get(1)?.toLongOrNull() ?: 0L

    /** A note written by [format] (or the desktop, or any JSON object with those keys); null without a 40-digit sha1. */
    fun parse(text: String): Meta? {
        val sha = stringOf(text, "sha1")?.lowercase(Locale.US) ?: return null
        if (sha.length != 40 || sha.any { it !in '0'..'9' && it !in 'a'..'f' }) return null
        return Meta(sha, numberOf(text, "time"), stringOf(text, "device").orEmpty(), stringOf(text, "app").orEmpty(), numberOf(text, "size"))
    }

    /** The game's name in the folder: its ROM's file name without the extension. */
    fun gameName(rom: File): String = rom.nameWithoutExtension.ifEmpty { rom.name }

    fun savFile(folder: File, game: String) = File(folder, "$game.sav")
    fun jsonFile(folder: File, game: String) = File(folder, "$game.json")
    fun recordFile(records: File, game: String) = File(records, "$game.json")

    /** A save chip never written: every byte 0xFF (or 0x00) before mGBA's RTC footer. An emulator makes one when a
     * game starts with no save; it's no save to keep or send. */
    internal fun blank(b: ByteArray): Boolean {
        var n = b.size - b.size % 512
        if (n == 0) n = b.size
        if (n == 0) return true
        val first = b[0]
        for (i in 1 until n) if (b[i] != first) return false
        return first == 0xFF.toByte() || first == 0.toByte()
    }

    fun sha1(b: ByteArray): String =
        MessageDigest.getInstance("SHA-1").digest(b).joinToString("") { "%02x".format(it.toInt() and 0xFF) }

    private fun readAll(f: File): ByteArray? =
        runCatching { if (!f.isFile || f.length() > MAX_BYTES) null else f.readBytes() }.getOrNull()

    private fun readMeta(f: File): Meta? = runCatching { if (f.isFile) parse(f.readText()) else null }.getOrNull()

    /** [bytes] as [f]: a temporary file beside it, then a rename, then read back. */
    private fun writeFile(f: File, bytes: ByteArray): Boolean = runCatching {
        f.parentFile?.mkdirs()
        val tmp = File(f.parentFile, f.name + ".tmp")
        tmp.writeBytes(bytes)
        if (!tmp.renameTo(f)) {
            // Some file systems won't rename over a file: move the old one aside first, never delete it before.
            val aside = File(f.parentFile, f.name + ".old")
            aside.delete()
            if (!f.renameTo(aside) || !tmp.renameTo(f)) {
                if (!f.exists()) aside.renameTo(f)
                tmp.delete()
                return@runCatching false
            }
            aside.delete()
        }
        f.readBytes().contentEquals(bytes)
    }.onFailure { Log.w("pokedaisy", "sync folder: couldn't write ${f.name}: $it") }.getOrDefault(false)

    private fun writeRecord(records: File, game: String, sha: String) =
        writeFile(recordFile(records, game), format(Meta(sha)).toByteArray())

    /** The folder's copy: 0 none, 1 one that matches its note (its note and bytes), -1 one that doesn't (or can't be
     * read). */
    private fun folderCopy(folder: File, game: String): Triple<Int, Meta?, ByteArray?> {
        val sav = savFile(folder, game)
        val json = jsonFile(folder, game)
        if (!sav.exists() && !json.exists()) return Triple(0, null, null)
        val meta = readMeta(json) ?: return Triple(-1, null, null)
        val bytes = readAll(sav)?.takeIf { it.isNotEmpty() } ?: return Triple(-1, meta, null)
        if (sha1(bytes) != meta.sha1) return Triple(-1, meta, null)
        return Triple(1, meta, bytes)
    }

    /** A game's start: [save] against [folder]'s copy of [game]'s save. [records]: this device's records. */
    fun check(folder: File?, records: File, game: String, save: File): Check {
        if (folder == null || !folder.isDirectory) return Check(State.NO_FOLDER)
        val bytes = readAll(save)?.takeIf { it.isNotEmpty() && !blank(it) }
        val localSha = bytes?.let(::sha1).orEmpty()
        val localTime = if (bytes != null) save.lastModified() / 1000 else 0L
        var last = readMeta(recordFile(records, game))?.sha1.orEmpty()
        val (copy, remote, _) = folderCopy(folder, game)
        val state = decide(localSha, localTime, if (copy != 0) remote ?: Meta("") else null, copy > 0, last)
        // SAME: this save is the synced one. MINE NEWER: the folder's copy is behind it (seen, before a first sync), so
        // the close may put this one over it. Either way the record says the folder's copy was seen.
        if ((state == State.SAME || state == State.MINE_NEWER) && remote != null && last != remote.sha1 &&
            writeRecord(records, game, remote.sha1)
        ) last = remote.sha1
        return Check(state, bytes != null, localSha, localTime, remote.takeIf { copy > 0 }, last)
    }

    /** Has [save]'s backups got [bytes] now: a new copy, or the newest one already holds them. */
    private fun backedUp(save: File, bytes: ByteArray, now: Long): Boolean {
        if (SaveBackups.snapshotOf(save, bytes, now) != null) return true
        return SaveBackups.list(save).firstOrNull()?.let { runCatching { SaveBackups.sameSave(it.readBytes(), bytes) }.getOrDefault(false) } == true
    }

    /** USE SYNCED SAVE: the folder's copy (as [check] found it) becomes [save]. [save] is backed up first, must still be
     * what [check] read (else nothing is written: it changed underneath), and the copy must still match its note;
     * written through a temporary file and a rename, then read back. The record then says the copy was synced.
     * Null when done, else why (and [save] unchanged). [now] in milliseconds. */
    fun useSynced(check: Check, folder: File, records: File, game: String, save: File, now: Long = System.currentTimeMillis()): NotUsed? {
        val (copy, remote, bytes) = folderCopy(folder, game)
        if (copy <= 0 || remote == null || bytes == null || remote.sha1 != check.remote?.sha1)
            return NotUsed.COPY_CHANGED
        val here = if (save.exists()) readAll(save) ?: return NotUsed.SAVE_CHANGED else null
        val hereSha = here?.takeIf { it.isNotEmpty() && !blank(it) }?.let(::sha1).orEmpty()
        if (hereSha != check.localSha) return NotUsed.SAVE_CHANGED
        if (here != null && here.isNotEmpty() && !backedUp(save, here, now)) return NotUsed.NO_BACKUP
        if (!writeFile(save, bytes)) return NotUsed.WRITE_FAILED
        writeRecord(records, game, remote.sha1)
        return null
    }

    /** KEEP THIS ONE: the folder's copy (as [check] found it) is recorded as seen, so the save here goes there when the
     * game closes (the folder's copy backed up first). */
    fun keepMine(check: Check, records: File, game: String): Boolean =
        check.remote?.let { writeRecord(records, game, it.sha1) } == true

    /** A game's close: [save] goes to [folder] as [game]'s copy with its note, when the folder has no copy or has the
     * one this device last synced (or picked over with KEEP THIS ONE). The copy it replaces is put in [save]'s backups
     * first. Written through temporary files and renames, then read back; the record then says [save] was synced. */
    fun push(folder: File?, records: File, game: String, save: File, device: String, app: String, now: Long = System.currentTimeMillis()): Push {
        if (folder == null || !folder.isDirectory) return Push.FAILED
        val bytes = readAll(save)?.takeIf { it.isNotEmpty() && !blank(it) } ?: return Push.NONE
        val m = Meta(sha1(bytes), save.lastModified() / 1000, device, app, bytes.size.toLong())
        val last = readMeta(recordFile(records, game))?.sha1.orEmpty()
        val (copy, there, old) = folderCopy(folder, game)
        if (copy < 0 || (copy > 0 && there!!.sha1 != m.sha1 && there.sha1 != last)) return Push.HELD
        if (copy > 0 && there!!.sha1 == m.sha1) return if (writeRecord(records, game, m.sha1)) Push.SAME else Push.FAILED
        if (copy > 0 && old != null && !backedUp(save, old, now)) return Push.FAILED
        // The save, then its note: a device that reads between the two finds them apart and leaves them alone.
        if (!writeFile(savFile(folder, game), bytes) || !writeFile(jsonFile(folder, game), format(m).toByteArray()) ||
            !writeRecord(records, game, m.sha1)
        ) return Push.FAILED
        return Push.PUSHED
    }

    /** A time for the player, as "Dec 14, 9:41 PM" in the device's language (and the year when it isn't [now]'s);
     * seconds. */
    fun whenText(seconds: Long, now: Long = System.currentTimeMillis() / 1000): String {
        if (seconds <= 0) return "?"
        val at = Calendar.getInstance().apply { timeInMillis = seconds * 1000 }
        val today = Calendar.getInstance().apply { timeInMillis = now * 1000 }
        val pattern = if (at.get(Calendar.YEAR) == today.get(Calendar.YEAR)) "MMM d, h:mm a" else "MMM d yyyy, h:mm a"
        return SimpleDateFormat(pattern, Locale.getDefault()).format(Date(seconds * 1000))
    }
}

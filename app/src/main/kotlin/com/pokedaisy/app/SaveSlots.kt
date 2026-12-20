package com.pokedaisy.app

import java.io.File
import java.util.Properties

/**
 * SAVE SLOTS on Android, as the desktop host has them (linux/save_slots.c): up to three saves of one game, so a new
 * game never costs the old one. The save in play always stays where the game looks for it ([SavesLocation]); the
 * other slots wait in the app's own files, `save-slots/<rom key>/slotN/` (the save as `save`, the game's save states
 * under `states/`), with `slots.properties` saying which slot is in play.
 *
 * A switch happens only from the library (the game isn't running) and keeps every byte: the save in play is backed
 * up ([SaveBackups], forced), copied into its slot and read back, its states moved there too; then the picked slot's
 * save is copied into place and read back (an empty slot starts a new game: the save in play is moved away, already
 * kept in its slot), its states come back, and the game boots from the save next time ([SaveStates.freshBootFile]).
 * Any step that fails puts back what it moved and leaves the slot in play as it was.
 */
class SaveSlots(private val root: File, private val romKey: String) {
    private val dir = File(root, romKey)
    private val props = File(dir, "slots.properties")

    fun slotDir(n: Int): File = File(dir, "slot$n")
    fun savedFile(n: Int): File = File(slotDir(n), "save")
    private fun statesDir(n: Int): File = File(slotDir(n), "states")

    /** The slot in play (1 to [COUNT]); 1 until a switch. */
    val active: Int get() = load().getProperty("active")?.toIntOrNull()?.takeIf { it in 1..COUNT } ?: 1

    private fun load(): Properties = Properties().apply { runCatching { props.inputStream().use { load(it) } } }

    private fun setActive(n: Int) {
        dir.mkdirs()
        val p = load().apply { setProperty("active", n.toString()) }
        val tmp = File(dir, "slots.properties.tmp")
        tmp.outputStream().use { p.store(it, null) }
        if (!tmp.renameTo(props)) { props.delete(); check(tmp.renameTo(props)) { "can't write slots.properties" } }
    }

    /** What slot [n] holds: the live save for the slot in play, its kept copy for the others (null = empty). */
    fun saveOf(n: Int, live: File): File? =
        (if (n == active) live else savedFile(n)).takeIf { it.isFile && it.length() > 0 }

    sealed class Result {
        object Switched : Result()
        class Failed(val reason: String) : Result()
    }

    /**
     * Puts slot [to] in play for the save at [live] and the game's states in [states] (blocking file I/O, off the UI
     * thread, with the game not running). [backup] backs the live save up first (null = no file to back up).
     */
    fun switchTo(to: Int, live: File, states: File, freshBoot: File, backup: (File) -> Unit): Result {
        require(to in 1..COUNT)
        val from = active
        if (to == from) return Result.Switched
        dir.mkdirs()
        // 1. The save in play into its slot, checked byte for byte.
        val liveBytes = live.takeIf { it.isFile }?.readBytes()
        if (liveBytes != null) runCatching { backup(live) }
        val keep = savedFile(from)
        slotDir(from).mkdirs()
        if (liveBytes != null) {
            if (!writeChecked(keep, liveBytes)) return Result.Failed("Couldn't keep the save in play in slot $from")
        } else keep.delete()
        // 2. Its states go with it.
        if (!moveAll(states, statesDir(from))) {
            moveAll(statesDir(from), states)
            return Result.Failed("Couldn't move the save states into slot $from")
        }
        // 3. The picked slot's save into place (none: a new game).
        val next = savedFile(to).takeIf { it.isFile && it.length() > 0 }?.readBytes()
        val ok = if (next != null) {
            live.parentFile?.mkdirs()
            writeChecked(live, next)
        } else {
            // The save in play is safe in its slot (and backed up): out of the game's way.
            !live.exists() || live.delete()
        }
        if (!ok) {
            // Put the old save back exactly as it was.
            if (liveBytes != null) writeChecked(live, liveBytes)
            moveAll(statesDir(from), states)
            return Result.Failed("Couldn't put slot $to's save in place")
        }
        moveAll(statesDir(to), states)
        runCatching { setActive(to) }.onFailure {
            if (liveBytes != null) writeChecked(live, liveBytes) else live.delete()
            moveAll(states, statesDir(to))
            moveAll(statesDir(from), states)
            return Result.Failed("Couldn't record the switch")
        }
        // The slot's own save is in play now: its copy goes, so it's never mistaken for a newer one.
        savedFile(to).delete()
        runCatching { freshBoot.parentFile?.mkdirs(); freshBoot.createNewFile() }
        return Result.Switched
    }

    /**
     * MOVE TO ANOTHER SLOT: slots [a] and [b] trade places, kept saves, states and all; the save in play stays in play,
     * under the other number when it was one of them. Only folders are renamed; any failure puts them back.
     */
    fun swap(a: Int, b: Int): Boolean {
        require(a in 1..COUNT && b in 1..COUNT)
        if (a == b) return true
        val da = slotDir(a)
        val db = slotDir(b)
        val tmp = File(dir, "slot$a.swap")
        tmp.deleteRecursively()
        val hasA = da.exists()
        val hasB = db.exists()
        if (hasA && !da.renameTo(tmp)) return false
        if (hasB && !db.renameTo(da)) { if (hasA) tmp.renameTo(da); return false }
        if (hasA && !tmp.renameTo(db)) { if (hasB) da.renameTo(db); tmp.renameTo(da); return false }
        val was = active
        val now = if (was == a) b else if (was == b) a else was
        if (now != was) runCatching { setActive(now) }.onFailure {
            if (hasA) db.renameTo(tmp)
            if (hasB) da.renameTo(db)
            if (hasA) tmp.renameTo(da)
            return false
        }
        return true
    }

    /**
     * UPLOAD A SAVE FILE into a slot not in play: [bytes] (already the game's own save, [SaveImport]) become slot [n]'s
     * kept save, written and read back; its old one stays beside it as `save.before-upload`. The slot in play takes the
     * usual IMPORT path instead.
     */
    fun putKept(n: Int, bytes: ByteArray): Boolean {
        require(n in 1..COUNT && n != active)
        slotDir(n).mkdirs()
        val save = savedFile(n)
        if (save.isFile) {
            val old = File(slotDir(n), "save.before-upload")
            old.delete()
            if (!save.renameTo(old)) return false
        }
        return writeChecked(save, bytes)
    }

    /** [bytes] to [to] through a temporary file, then read back and compared. */
    private fun writeChecked(to: File, bytes: ByteArray): Boolean = runCatching {
        val tmp = File(to.parentFile, "${to.name}.slot-tmp")
        tmp.writeBytes(bytes)
        if (!tmp.readBytes().contentEquals(bytes)) { tmp.delete(); return false }
        if (!tmp.renameTo(to)) {
            if (to.exists() && !to.delete()) { tmp.delete(); return false }
            if (!tmp.renameTo(to)) { tmp.delete(); return false }
        }
        to.readBytes().contentEquals(bytes)
    }.getOrDefault(false)

    /** Every file of [from] into [to] (rename, else copy and check); true when [from] is left empty. */
    private fun moveAll(from: File, to: File): Boolean {
        val files = from.listFiles()?.filter { it.isFile } ?: return true
        if (files.isEmpty()) return true
        to.mkdirs()
        for (f in files) {
            val dest = File(to, f.name)
            if (f.renameTo(dest)) continue
            val bytes = runCatching { f.readBytes() }.getOrNull() ?: return false
            if (!writeChecked(dest, bytes) || !f.delete()) return false
        }
        return true
    }

    companion object {
        const val COUNT = 3
        const val DIR = "save-slots"
    }
}

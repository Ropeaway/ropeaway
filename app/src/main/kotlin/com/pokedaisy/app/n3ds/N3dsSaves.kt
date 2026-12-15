package com.pokedaisy.app.n3ds

import android.content.Context
import com.pokedaisy.app.SaveBackups
import java.io.File
import java.io.FileOutputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.security.MessageDigest
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * Where a 3DS game's save lives, and how it gets to Azahar and back.
 *
 * The save is a file beside the game, like every other game's ([com.pokedaisy.app.SavesLocation.saveFor]: `<game>.sav`
 * beside the cart unless SAVES GO or the game's SAVE FOLDER say otherwise). It holds the save archive's one file,
 * `main`: the same bytes a console's save manager or another emulator exports, so a save copied in from either plays.
 *
 * Azahar keeps a cart's save as the archive's files in its emulated SD card under [root]:
 * `sdmc/Nintendo 3DS/<id0>/<id1>/title/<high>/<low>/data/00000001/`, with the archive's format in `00000001.metadata`
 * beside the folder. **Without that file the game is told its save isn't formatted and formats it again at boot,
 * deleting it** (PokeDaisy's notes). So before a boot [handIn] backs up both sides, empties Azahar's folder, copies the
 * save beside the game in as `main` and writes the format (with no save beside the game, the folder and the format go
 * too, so the game formats a new one: Azahar says "not formatted" only when the folder is missing); after the game
 * (and when the app goes to the background) [takeBack] copies `main` back over the save beside the game, only when the game changed it and only while that save is
 * still the one handed in (else nothing is written over it, and the game's copy stays in [root]'s backups). A note of
 * what was handed in ([HandOff]) stays in [root] until the game is over, so a game the app was closed under is taken back
 * the next time any copy of it starts.
 *
 * The Mystery Dungeon games' save formats aren't known: their saves stay in [root] (backed up before each boot), as on
 * the desktop.
 */
object N3dsSaves {
    private const val ZEROS = "00000000000000000000000000000000"
    private const val KEEP_BACKUPS = 10

    /** Azahar's user folder: its SD card, NAND, config and shader caches, and the backups of its copy of each save. */
    fun root(context: Context): File = File(context.getExternalFilesDir(null) ?: context.filesDir, "n3ds")

    fun saveFolder(root: File, titleId: Long): File {
        val high = String.format(Locale.US, "%08x", (titleId ushr 32).toInt())
        val low = String.format(Locale.US, "%08x", titleId.toInt())
        return File(root, "sdmc/Nintendo 3DS/$ZEROS/$ZEROS/title/$high/$low/data/00000001")
    }

    fun metadata(root: File, titleId: Long): File = File(saveFolder(root, titleId).parentFile, "00000001.metadata")

    fun mainFile(root: File, titleId: Long): File = File(saveFolder(root, titleId), "main")

    /** Whether the game's save is handed over beside the game (its format is known), or stays in [root]. */
    fun handedOver(titleId: Long): Boolean = N3dsCart.mainSize(titleId) > 0

    /**
     * What was handed to Azahar: the save beside the game ([save]), the SHA-256 of what Azahar got (null: there was no
     * save, the game starts new) and the cart. Kept in `handoff/<title id>` under [root] while the game runs.
     */
    data class HandOff(val titleId: Long, val save: File, val handed: String?, val rom: String)

    private fun handOffFile(root: File, titleId: Long) = File(root, "handoff/" + java.lang.Long.toHexString(titleId))

    fun pending(root: File, titleId: Long): HandOff? = runCatching {
        val lines = handOffFile(root, titleId).readLines()
        HandOff(titleId, File(lines[0]), lines[1].takeIf { it.isNotEmpty() }, lines.getOrElse(2) { "" })
    }.getOrNull()

    private fun record(root: File, h: HandOff) {
        val f = handOffFile(root, h.titleId)
        f.parentFile?.mkdirs()
        val tmp = File(f.parentFile, f.name + ".tmp")
        tmp.writeText("${h.save.absolutePath}\n${h.handed.orEmpty()}\n${h.rom}\n")
        if (!tmp.renameTo(f)) { f.delete(); if (!tmp.renameTo(f)) error("can't write ${f.path}") }
    }

    private fun forget(root: File, titleId: Long) { handOffFile(root, titleId).delete() }

    /** What [handIn] found: the game may boot (with what was handed over, null when its save stays in [root]), or why
     * not. [earlier]: a game the app was closed under was taken back first, with this result. */
    sealed class In {
        data class Ready(val handOff: HandOff?, val earlier: Out? = null) : In()
        data class Refused(val reason: Reason) : In()
    }

    enum class Reason { NOT_THIS_GAME, NO_FORMAT, CANT_WRITE }

    /** [takeBack]'s result. */
    enum class Out {
        /** The game didn't change its save. */
        NONE,
        /** The game's save is beside the game now (the old one backed up). */
        COPIED,
        /** The save beside the game changed while the game ran (another app, a sync): it's kept, the game's copy is in
         * [root]'s backups. */
        BOTH_CHANGED,
        /** What the game left isn't a save of this game (the wrong size, or blank): kept in [root]'s backups only. */
        NOT_A_SAVE,
        FAILED,
    }

    /**
     * Before a boot of [titleId] with its save at [save] (beside the game). Any earlier game left un-taken-back is taken
     * back first; Azahar's copy is backed up into [root]'s backups and cleared; [save] is backed up
     * ([SaveBackups.snapshot]), checked to be this game's by its size and copied in as `main`, the format written.
     */
    fun handIn(root: File, titleId: Long, save: File, rom: File, stamp: String = stamp()): In {
        val earlier = pending(root, titleId)?.let { takeBack(root, it, final = true, stamp = stamp) }
        // The last game's save couldn't go back beside it: nothing is cleared before it has.
        if (earlier == Out.FAILED) return In.Refused(Reason.CANT_WRITE)
        val folder = saveFolder(root, titleId)
        if (!handedOver(titleId)) {
            // Its own save in Azahar's folder, as on the desktop: backed up, and refused without its format file.
            val files = filesIn(folder)
            if (files.isNotEmpty() && !metadata(root, titleId).isFile) return In.Refused(Reason.NO_FORMAT)
            if (files.isNotEmpty()) backup(root, titleId, files, stamp)
            return In.Ready(null, earlier)
        }
        val bytes = if (save.isFile) runCatching { save.readBytes() }.getOrNull() ?: return In.Refused(Reason.CANT_WRITE) else null
        if (bytes != null && bytes.size != N3dsCart.mainSize(titleId)) return In.Refused(Reason.NOT_THIS_GAME)
        return try {
            folder.mkdirs()
            filesIn(folder).takeIf { it.isNotEmpty() }?.let { files ->
                backup(root, titleId, files, stamp)
                files.forEach { if (!it.delete()) error("can't clear ${it.path}") }
            }
            if (bytes == null) {
                // No save yet: no archive at all, so Azahar answers "not formatted" and the game makes its own new save.
                // An empty folder (or a format file alone) reads as a formatted save with no `main`, which the game
                // calls corrupted.
                if (!folder.deleteRecursively() || folder.exists()) error("can't clear ${folder.path}")
                metadata(root, titleId).delete()
                if (metadata(root, titleId).exists()) error("can't clear the format file")
            } else {
                SaveBackups.snapshot(save)
                // Beside the archive's folder, never in it: every file in there is one of the save's.
                val tmp = File(folder.parentFile, "main.tmp")
                FileOutputStream(tmp).use { it.write(bytes); it.fd.sync() }
                if (!tmp.renameTo(File(folder, "main"))) { tmp.delete(); error("rename") }
                if (!mainFile(root, titleId).readBytes().contentEquals(bytes)) error("read-back")
            }
            if (bytes != null && !metadata(root, titleId).isFile) writeFormat(metadata(root, titleId))
            val h = HandOff(titleId, save.absoluteFile, bytes?.let(::sha256), rom.absolutePath)
            record(root, h)
            In.Ready(h, earlier)
        } catch (e: Exception) {
            runCatching { android.util.Log.w("pokedaisy/n3ds", "handing the save in failed", e) }
            In.Refused(Reason.CANT_WRITE)
        }
    }

    /**
     * After the game, or while it's paused: Azahar's `main` back over the save beside the game when the game changed it
     * and that save is still what was handed in ([HandOff.handed]). The save there is backed up first, the new one written
     * to a temporary file, read back and renamed over it. [final]: the game is over, the hand-off note goes.
     */
    fun takeBack(root: File, h: HandOff, final: Boolean, stamp: String = stamp()): Out {
        val main = mainFile(root, h.titleId)
        val out = run {
            val bytes = if (main.isFile) runCatching { main.readBytes() }.getOrNull() ?: return@run Out.FAILED else return@run Out.NONE
            val hash = sha256(bytes)
            if (hash == h.handed) return@run Out.NONE
            if (bytes.size != N3dsCart.mainSize(h.titleId) || bytes.all { it == 0.toByte() } || bytes.all { it == 0xFF.toByte() }) {
                backup(root, h.titleId, listOf(main), stamp)
                return@run Out.NOT_A_SAVE
            }
            val now = if (h.save.isFile) runCatching { sha256(h.save.readBytes()) }.getOrNull() ?: return@run Out.FAILED else null
            if (now != h.handed) {
                backup(root, h.titleId, listOf(main), stamp)
                return@run Out.BOTH_CHANGED
            }
            try {
                if (h.save.isFile) SaveBackups.snapshot(h.save, force = true)
                h.save.absoluteFile.parentFile?.mkdirs()
                val tmp = File(h.save.absoluteFile.parentFile, h.save.name + ".tmp")
                FileOutputStream(tmp).use { it.write(bytes); it.fd.sync() }
                if (!tmp.readBytes().contentEquals(bytes)) { tmp.delete(); error("read-back") }
                if (!tmp.renameTo(h.save)) {
                    // Some file systems (a FAT SD card) won't rename over a file.
                    if (!h.save.delete() || !tmp.renameTo(h.save)) { tmp.delete(); error("rename") }
                }
                record(root, h.copy(handed = hash))
                Out.COPIED
            } catch (e: Exception) {
                runCatching { android.util.Log.w("pokedaisy/n3ds", "taking the save back failed", e) }
                backup(root, h.titleId, listOf(main), stamp)
                Out.FAILED
            }
        }
        if (final && out != Out.FAILED) forget(root, h.titleId)
        return out
    }

    /** The hand-off as it stands now (after a [takeBack] that copied, its new hash). */
    fun current(root: File, titleId: Long): HandOff? = pending(root, titleId)

    private fun writeFormat(file: File) {
        // The save archive's format as the game makes it (FS:FormatSaveData, Azahar's ArchiveFormatInfo): every main
        // series game here makes the same one (0x40000 bytes, a directory, a file, duplicated data).
        val b = ByteBuffer.allocate(16).order(ByteOrder.LITTLE_ENDIAN)
        b.putInt(0x40000).putInt(1).putInt(1).put(1)
        file.parentFile?.mkdirs()
        file.writeBytes(b.array())
    }

    private fun filesIn(folder: File): List<File> = folder.listFiles()?.filter { it.isFile }?.sortedBy { it.name }.orEmpty()

    /** Azahar's copy of the save into `backups/<title id>/<time>/`, unless the newest backup holds the same; the newest
     * [KEEP_BACKUPS] are kept. */
    private fun backup(root: File, titleId: Long, files: List<File>, stamp: String) = runCatching {
        val dir = File(root, "backups/" + java.lang.Long.toHexString(titleId))
        val previous = dir.listFiles()?.filter { it.isDirectory }?.maxByOrNull { it.name }
        if (previous != null && files.all { f -> File(previous, f.name).let { it.isFile && it.readBytes().contentEquals(f.readBytes()) } }) return@runCatching
        var to = File(dir, stamp)
        var n = 1
        while (to.exists()) to = File(dir, "$stamp-${n++}")
        to.mkdirs()
        files.forEach { it.copyTo(File(to, it.name), overwrite = true) }
        dir.listFiles()?.filter { it.isDirectory }?.sortedByDescending { it.name }?.drop(KEEP_BACKUPS)?.forEach { it.deleteRecursively() }
    }

    /** Every kept backup of Azahar's copy of the game's save, newest first. */
    fun backups(root: File, titleId: Long): List<File> =
        File(root, "backups/" + java.lang.Long.toHexString(titleId)).listFiles()?.filter { it.isDirectory }
            ?.sortedByDescending { it.name }.orEmpty()

    private fun stamp(): String = SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date())

    internal fun sha256(bytes: ByteArray): String =
        MessageDigest.getInstance("SHA-256").digest(bytes).joinToString("") { "%02x".format(it) }
}

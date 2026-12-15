package com.pokedaisy.app

import java.io.File
import java.util.zip.CRC32

/**
 * Per-game savestate storage: `files/states/<rom-crc32>/ss<N>` + `ss<N>.png`
 * thumbnail, for slots [SLOT_MIN]..[SLOT_MAX]. A dedicated `resume` slot backs
 * suspend-on-background.
 *
 * The `.ss` blobs are mGBA's own extended (mpack) state format, so they also
 * load in desktop mGBA via "Load state from file".
 */
class SaveStates(filesDir: File, romCrc: String) {

    private val dir = File(File(filesDir, "states"), romCrc).apply { mkdirs() }

    fun stateFile(slot: Int): File = File(dir, "ss$slot")
    fun thumbFile(slot: Int): File = File(dir, "ss$slot.png")
    fun bakFile(slot: Int): File = File(dir, "ss$slot.bak")        // one-level undo of a save
    fun bakThumbFile(slot: Int): File = File(dir, "ss$slot.bak.png")
    val resumeFile: File get() = File(dir, "resume")
    val undoLoadFile: File get() = File(dir, "undo_load")          // pre-load snapshot
    /** Set when the library loads another save file into this game ([GameSaves.load]):
     * the next start boots from that save instead of resuming, since a resume (or
     * manual) state still holds the old save's progress and would write it back. */
    val freshBootFile: File get() = File(dir, "boot_fresh")

    fun exists(slot: Int): Boolean = stateFile(slot).let { it.isFile && it.length() > 0 }

    fun slotInfo(slot: Int): SlotInfo {
        val f = stateFile(slot)
        return SlotInfo(
            slot = slot,
            present = f.isFile && f.length() > 0,
            savedAt = if (f.isFile) f.lastModified() else 0L,
            thumb = thumbFile(slot).takeIf { it.isFile },
        )
    }

    fun allSlots(): List<SlotInfo> = (SLOT_MIN..SLOT_MAX).map { slotInfo(it) }

    /** SAFETY NET's states ([SafetyNet]): `safety<i>` beside the slots, its picture and its label (what it was kept
     * before). Never a slot, never a resume source. */
    fun safetyFile(i: Int): File = File(dir, SafetyNet.fileName(i))
    fun safetyThumbFile(i: Int): File = File(dir, SafetyNet.fileName(i) + ".png")
    fun safetyLabelFile(i: Int): File = File(dir, SafetyNet.fileName(i) + ".label")

    /** When each of the three was kept, 0 = none (a write that never finished, empty, is none). */
    private fun safetyTimes(): LongArray = LongArray(SafetyNet.STATES) { i ->
        safetyFile(i).let { if (it.isFile && it.length() > 0) it.lastModified().coerceAtLeast(1L) else 0L }
    }

    private fun safetyLabel(i: Int): SafetyNet.Kept =
        SafetyNet.parseLabel(runCatching { safetyLabelFile(i).takeIf { it.isFile }?.readLines()?.firstOrNull() }.getOrNull())

    /** STATES' SAFETY NET rows: the kept ones, newest first. */
    fun safetySlots(): List<SafetyInfo> {
        val times = safetyTimes()
        return SafetyNet.order(times).map { i ->
            SafetyInfo(file = i, kept = safetyLabel(i), savedAt = times[i], thumb = safetyThumbFile(i).takeIf { it.isFile })
        }
    }

    /** Which file a state kept for [kept] goes to: the same battle's own (a boss tried again), else the ring's next. */
    fun safetyNext(kept: SafetyNet.Kept): Int {
        val times = safetyTimes()
        val line = SafetyNet.labelLine(kept)
        val same = (0 until SafetyNet.STATES).firstOrNull { i ->
            times[i] != 0L && safetyLabel(i).let { it.kind != SafetyNet.Kind.NONE && SafetyNet.labelLine(it) == line }
        } ?: -1
        return SafetyNet.next(times, same)
    }

    /** AUTOSAVE's files ([Autosave]), beside the safety net's: its state, picture and summary, and the save's own
     * summary as the game last wrote it. Never a slot, never a resume source. */
    val autosaveFile: File get() = File(dir, "autosave")
    val autosaveThumbFile: File get() = File(dir, "autosave.png")
    val autosaveInfoFile: File get() = File(dir, "autosave.ini")
    val savedInfoFile: File get() = File(dir, "saved.ini")

    data class SafetyInfo(
        /** Its [safetyFile] number. */
        val file: Int,
        val kept: SafetyNet.Kept,
        val savedAt: Long,
        val thumb: File?,
    )

    /**
     * The file to auto-load on a fresh boot: whichever of [resumeFile] (written
     * on the last clean close/background) or a manual save slot was written
     * most recently. The auto-suspend snapshot is normally the newest by
     * definition (it captures the live game state, which already reflects any
     * manual saves made before closing) — this fallback only matters if the
     * last session ended without a clean close (crash, force-kill), leaving
     * [resumeFile] stale or missing while a manual slot is actually newer.
     * Returns null if there's nothing to resume from at all.
     */
    fun latestResumeSource(): File? {
        val resume = resumeFile.takeIf { it.isFile && it.length() > 0 }
        val newestSlot = (SLOT_MIN..SLOT_MAX)
            .map { stateFile(it) }
            .filter { it.isFile && it.length() > 0 }
            .maxByOrNull { it.lastModified() }
        return listOfNotNull(resume, newestSlot).maxByOrNull { it.lastModified() }
    }

    data class SlotInfo(
        val slot: Int,
        val present: Boolean,
        val savedAt: Long,
        val thumb: File?,
    )

    companion object {
        const val SLOT_MIN = 0
        const val SLOT_MAX = 9

        /** CRC32 of the ROM file (an archive's ROM, see [RomArchive]), as 8 lowercase hex digits. */
        fun crc32(rom: File): String {
            val crc = CRC32()
            RomArchive.open(rom).buffered(1 shl 16).use { s ->
                val buf = ByteArray(1 shl 16)
                while (true) {
                    val n = s.read(buf)
                    if (n < 0) break
                    crc.update(buf, 0, n)
                }
            }
            return "%08x".format(crc.value)
        }
    }
}

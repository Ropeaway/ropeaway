package com.pokedaisy.app.native3ds

import com.pokedaisy.app.FullDexPlayer
import java.io.File
import java.io.RandomAccessFile
import java.security.MessageDigest

/**
 * PLAYER: NATIVE 3DS on Android, as on the desktop (linux/native3ds.c): a 3DS game built once into native code by
 * 3dsrecomp (github.com/fearkov/3dsrecomp, MIT) and played on Zakuro's console (github.com/fearkov/zakuro, MIT) through
 * the bridge library (linux/native3ds/bridge, built for arm64 by the app's Gradle with `-Ppokedaisy.native3ds=true`).
 * X only for now, as the desktop's in-window player.
 *
 * The phone has no C compiler, so the game is built on a PC (the manual says how) and its library picked here; it's
 * kept in the app's own files. Everything in this file is plain files and bytes: [Native3dsActivity] plays.
 *
 * The save goes over and back exactly as on the desktop ([handIn], [handBack]): ours (the app's save of the game) is
 * backed up and copied over Zakuro's before the game starts, and Zakuro's comes back over ours (ours backed up) when it
 * changed, never when ours changed meanwhile too or Zakuro's is under 64 KiB or blank.
 */
object Native3ds {
    /** The 3DS games NATIVE 3DS plays inside the app: X (its title id). */
    const val TITLE_X = 0x0004000000055D00L
    private val TITLES = setOf(TITLE_X)

    /** What the bridge library is called in the APK's native libraries. */
    const val BRIDGE_FILE = "libropeaway_native3ds.so"

    /** A 3DS cart dump's title id (the NCSD header's media id), or null: not a .3ds / .cci, or not a cart dump. */
    fun titleId(rom: File): Long? {
        val ext = rom.extension.lowercase()
        if (ext != "3ds" && ext != "cci") return null
        return runCatching {
            RandomAccessFile(rom, "r").use { f ->
                if (f.length() < 0x200) return null
                val h = ByteArray(0x110)
                f.readFully(h)
                if (String(h, 0x100, 4, Charsets.ISO_8859_1) != "NCSD") return null
                var id = 0L
                for (i in 7 downTo 0) id = (id shl 8) or (h[0x108 + i].toLong() and 0xFF)
                id
            }
        }.getOrNull()
    }

    /** NATIVE 3DS plays [rom] inside the app. */
    fun plays(rom: File): Boolean = titleId(rom) in TITLES

    fun hex(id: Long): String = "%016X".format(id)

    /** The folders and files under [root] (the app's files): Zakuro's own data, the built games, the backups. */
    fun dataDir(root: File) = File(root, "native3ds/zakuro")
    fun libraryFile(root: File, id: Long) = File(root, "native3ds/recompiled/${hex(id)}.so")
    fun backupsDir(root: File) = File(root, "native3ds/backups")
    fun logFile(root: File) = File(root, "native3ds/zakuro.log")

    /** Where Zakuro keeps the game's save in [data] (its DATA/user/savedata/<title id>/main). */
    fun zakuroSave(data: File, id: Long) = File(data, "user/savedata/${hex(id)}/main")

    /** A built game a phone can load: a 64-bit little-endian ARM ELF shared library. What a PC builds for itself (a
     * .dll, or a Linux x86-64 .so) is turned away. */
    fun isBuiltGame(file: File): Boolean = runCatching {
        RandomAccessFile(file, "r").use { f ->
            if (f.length() < 64) return false
            val h = ByteArray(20)
            f.readFully(h)
            val elf = h[0] == 0x7F.toByte() && h[1] == 'E'.code.toByte() && h[2] == 'L'.code.toByte() && h[3] == 'F'.code.toByte()
            val type = (h[16].toInt() and 0xFF) or ((h[17].toInt() and 0xFF) shl 8)
            val machine = (h[18].toInt() and 0xFF) or ((h[19].toInt() and 0xFF) shl 8)
            elf && h[4] == 2.toByte() && h[5] == 1.toByte() && type == ET_DYN && machine == EM_AARCH64
        }
    }.getOrDefault(false)

    private const val ET_DYN = 3
    private const val EM_AARCH64 = 183

    // ---- the save's hand-over (linux/native3ds.c's native3ds_save_in / native3ds_save_out) ----

    /** One game's hand-over: [ours] the app's save, [theirs] Zakuro's, backups in [backups] named after [tag]. */
    class HandOff(val ours: File, val theirs: File, val backups: File, val tag: String) {
        internal var oursHad = false
        internal var theirsHad = false
        internal var oursHash: String? = null
        internal var theirsHash: String? = null
    }

    enum class In { NONE, COPIED, SAME, FAILED }
    enum class Out { NONE, COPIED, BOTH_CHANGED, TOO_SMALL, FAILED }

    /** A save under this is no 3DS save (X's is 0x65600 bytes): it isn't brought back. */
    const val MIN_SAVE = 0x10000L

    internal fun hash(f: File): String? = if (!f.isFile) null else runCatching {
        val d = MessageDigest.getInstance("SHA-1")
        f.inputStream().use { s ->
            val buf = ByteArray(65536)
            while (true) {
                val n = s.read(buf)
                if (n < 0) break
                d.update(buf, 0, n)
            }
        }
        d.digest().joinToString("") { "%02x".format(it) }
    }.getOrNull()

    /** Before the game starts: both backed up, ours copied over Zakuro's (the app's save is the one in play). With
     * nothing of ours yet Zakuro plays its own (a new game), taken back after. */
    fun handIn(h: HandOff): In {
        h.oursHash = hash(h.ours)
        h.oursHad = h.oursHash != null
        h.theirsHash = hash(h.theirs)
        h.theirsHad = h.theirsHash != null
        if (!h.oursHad) return In.NONE
        if (h.theirsHad && h.theirsHash == h.oursHash) return In.SAME
        if (!FullDexPlayer.backup(h.ours, h.backups, "${h.tag}-ropeaway")) return In.FAILED
        if (h.theirsHad && !FullDexPlayer.backup(h.theirs, h.backups, "${h.tag}-native")) return In.FAILED
        if (!FullDexPlayer.copy(h.ours, h.theirs)) return In.FAILED
        h.theirsHash = hash(h.theirs)
        h.theirsHad = h.theirsHash != null
        return In.COPIED
    }

    /** Every byte the same: a save nothing was written to. */
    private fun blank(f: File): Boolean = runCatching {
        f.inputStream().use { s ->
            val buf = ByteArray(4096)
            var first = -1
            while (true) {
                val n = s.read(buf)
                if (n < 0) break
                for (i in 0 until n) {
                    val b = buf[i].toInt() and 0xFF
                    if (first < 0) first = b
                    if (b != first) return false
                }
            }
            first >= 0
        }
    }.getOrDefault(false)

    /** After the game ends: Zakuro's save copied back over ours when it changed (ours backed up first). Nothing written
     * when ours changed meanwhile too, or Zakuro's is smaller than [MIN_SAVE] or blank (kept in the backups then). */
    fun handBack(h: HandOff): Out {
        val after = hash(h.theirs) ?: return Out.NONE
        if (h.theirsHad && after == h.theirsHash) return Out.NONE
        if (h.theirs.length() < MIN_SAVE || blank(h.theirs)) {
            FullDexPlayer.backup(h.theirs, h.backups, "${h.tag}-native")
            return Out.TOO_SMALL
        }
        val now = hash(h.ours)
        if ((now != null) != h.oursHad || (now != null && now != h.oursHash)) { // ours changed meanwhile: keep both
            FullDexPlayer.backup(h.theirs, h.backups, "${h.tag}-native")
            return Out.BOTH_CHANGED
        }
        if (now != null && now == after) return Out.NONE
        if (now != null && !FullDexPlayer.backup(h.ours, h.backups, "${h.tag}-ropeaway")) return Out.FAILED
        return if (FullDexPlayer.copy(h.theirs, h.ours)) Out.COPIED else Out.FAILED
    }
}

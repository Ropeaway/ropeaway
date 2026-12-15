package com.pokedaisy.app

import com.pokedaisy.app.companion.i18n.tr
import java.io.File

/**
 * IMPORT SAVES: saves other emulators made, brought into a game (the desktop's linux/save_import.c, the same rules).
 *
 * Another emulator's save is the same battery memory as ours in a different wrapper: RetroArch writes Game.srm (and,
 * with SaveRAM Compression on, packs it: [RzipSave]), DeSmuME and DraStic add a 122-byte footer to a .dsv, NO$GBA puts
 * a header (and maybe its own packing) in front, an Action Replay .duc has a 164-byte header, some keep a clock's bytes
 * after the save, and a few write a save shorter or longer than the chip. [convert] unwraps the bytes and gives them
 * the chip's size, so mGBA and melonDS read them as their own.
 *
 * [scan] finds such saves (RetroArch's, DraStic's, EmuDeck-style `saves` folders, and the ROM folders: Game.srm beside
 * Game.gba), and [nameScore] says which game a save file belongs to by its name.
 */
object SaveImport {

    enum class System { GBA, GB, NDS, NONE }

    fun systemOf(file: File): System = when (file.extension.lowercase()) {
        "gba", "agb" -> System.GBA
        "gb", "gbc", "sgb", "cgb" -> System.GB
        "nds", "dsi" -> System.NDS
        else -> System.NONE
    }

    private val SAVE_EXTENSIONS = setOf("sav", "srm", "dsv", "duc", "sa1", "fla", "eep", "sra")

    fun isSaveFile(name: String): Boolean {
        val dot = name.lastIndexOf('.')
        return dot > 0 && name.substring(dot + 1).lowercase() in SAVE_EXTENSIONS
    }

    sealed class Result {
        /** [fixed]: what was changed on the way, in words for the player (empty when the file was used as it is). */
        class Ok(val bytes: ByteArray, val fixed: List<String>) : Result()
        class Failed(val reason: String) : Result()
    }

    private val GBA_SIZES = listOf(512, 8192, 32768, 65536, 131072)
    private val GB_SIZES = listOf(512, 2048, 8192, 32768, 65536, 131072)
    private val NDS_SIZES = listOf(512, 8192, 65536, 131072, 262144, 524288, 1048576, 2097152, 4194304, 8388608, 16777216, 33554432)

    /** Biggest file [convert] takes (a DS cart's 32 MB save, with room for a wrapper). */
    const val MAX_BYTES = 40 * 1024 * 1024

    /**
     * The save a DS game's cart has (in melonDS) when its game code says it differs from what other emulators give it,
     * from the first 16 bytes of its file; 0 when nothing is known (the desktop's si_nds_cart_save_size). Boundless
     * Black 2 (IMWE, melonDS's ROM list: 1 MB of flash) keeps its own blocks in the second half, where Black 2 and so
     * other emulators have 512 KB.
     */
    fun ndsCartSaveSize(head: ByteArray): Int =
        if (head.size >= 16 && String(head, 12, 4, Charsets.ISO_8859_1) == "IMWE") 1048576 else 0

    fun ndsCartSaveSize(rom: File): Int = runCatching {
        rom.inputStream().use { input ->
            val head = ByteArray(16)
            var got = 0
            while (got < head.size) {
                val n = input.read(head, got, head.size - got)
                if (n < 0) break
                got += n
            }
            ndsCartSaveSize(head.copyOf(got))
        }
    }.getOrDefault(0)

    /**
     * [input] as [rom]'s save, [current] being the save it has now (which may not exist): a DS save is made the size of
     * the cart's ([ndsCartSaveSize], so Boundless Black 2's 512 KB save from another emulator is filled out to 1 MB) or
     * else of [current]. Only IMPORT SAVE's way in: a save the game already has is never resized.
     */
    fun convertFor(rom: File, input: ByteArray, current: File): Result {
        val sys = systemOf(rom)
        if (sys != System.NDS) return convert(sys, input)
        val cart = ndsCartSaveSize(rom)
        if (cart > 0) return convert(sys, input, cart, cart = true)
        val mine = if (current.isFile) current.length() else 0L
        return convert(sys, input, if (mine > 0) mine.toInt() else 0)
    }

    /**
     * [input], another emulator's save of a [system] game, as the game's own save. [want]: the size of the save the
     * game has now (0 when it has none), which a DS save must match; with [cart], the size the cart has instead.
     */
    fun convert(system: System, input: ByteArray, want: Int = 0, cart: Boolean = false): Result {
        val fixed = mutableListOf<String>()
        var p = input
        when (val r = RzipSave.decode(p)) {
            RzipSave.Result.NotRzip -> Unit
            is RzipSave.Result.Unpacked -> { p = r.bytes; fixed += tr("unpacked RetroArch's compressed save") }
            is RzipSave.Result.Unreadable -> return Result.Failed(RzipSave.unreadableMessage())
        }
        when (val r = nocash(p)) {
            null -> Unit
            NOCASH_BAD -> return Result.Failed(unreadable())
            else -> { p = r; fixed += tr("took off NO\$GBA's header") }
        }
        if (p.size > 0xA4 && p.copyOfRange(0, 16).contentEquals("ARDS000000000001".toByteArray())) {
            p = p.copyOfRange(0xA4, p.size)
            fixed += tr("took off the Action Replay header")
        }
        val cut = desmumeCut(p)
        if (cut != p.size) {
            p = p.copyOf(cut)
            fixed += tr("took off DeSmuME's footer")
        }
        if (p.isEmpty()) return Result.Failed(empty())
        if (p.size < 512) return Result.Failed(tr("This file is too small to be a save."))
        if (allSame(p, 0, p.size, 0xFF) || allSame(p, 0, p.size, 0)) return Result.Failed(empty())
        val sizes = when (system) { System.GB -> GB_SIZES; System.NDS -> NDS_SIZES; else -> GBA_SIZES }
        val n = p.size
        var target = sizes.firstOrNull { s ->
            n == s || (system != System.NDS && system != System.GB && n == s + 16) || (system == System.GB && (n == s + 44 || n == s + 48))
        } ?: 0
        var keep = n
        if (system == System.NDS && want > 0) { // melonDS takes only a save of the cart's own size
            val data = if (target > 0) target else n
            if (data > want) {
                if (!allSame(p, want, data, 0xFF) && !allSame(p, want, data, 0)) {
                    return Result.Failed(tr("This save is a different size from this game's own save, so it belongs to another game."))
                }
                fixed += tr("cut to your save's size (the rest was blank)")
            } else if (data < want) {
                fixed += if (cart) tr("filled out to {0}", sizeWords(want)) else tr("filled out to {0} like your save", sizeWords(want))
            }
            target = want
            keep = minOf(n, want)
        } else if (target == 0) {
            val largest = sizes.last()
            if (n > largest + 64) return Result.Failed(tr("This file is too big for this game's save."))
            val below = sizes.lastOrNull { it <= n } ?: 0
            if (below > 0 && n - below <= 64) { // a few bytes too many: something an emulator added after the save
                target = below
                keep = below
                fixed += tr("dropped extra bytes after the save")
            } else {
                target = sizes.firstOrNull { it >= n } ?: largest
                keep = minOf(n, target)
                fixed += tr("filled out to {0}", sizeWords(target))
            }
        }
        val out = ByteArray(maxOf(keep, target)) { 0xFF.toByte() } // a clock after the chip stays
        p.copyInto(out, 0, 0, keep)
        return Result.Ok(out, fixed)
    }

    private fun empty() = tr("This save is empty: the game was never saved in it.")
    private fun unreadable() = tr("This file couldn't be read as a save.")

    fun sizeWords(n: Int): String = when {
        n >= 1024 * 1024 && n % (1024 * 1024) == 0 -> "${n / (1024 * 1024)} MB"
        n >= 1024 -> "${n / 1024} KB"
        else -> "$n BYTES"
    }

    private fun allSame(b: ByteArray, from: Int, to: Int, v: Int): Boolean {
        for (i in from until to) if (b[i].toInt() and 0xFF != v) return false
        return true
    }

    private fun le32(b: ByteArray, at: Int): Long =
        (b[at].toLong() and 0xFF) or ((b[at + 1].toLong() and 0xFF) shl 8) or
            ((b[at + 2].toLong() and 0xFF) shl 16) or ((b[at + 3].toLong() and 0xFF) shl 24)

    private val NOCASH_BAD = ByteArray(0)
    private val NOCASH_ID = "NocashGbaBackupMediaSavDataFile".toByteArray()

    /** NO$GBA's .sav: "NocashGbaBackupMediaSavDataFile" 1Ah, "SRAM" at 40h, then the method at 44h: 0 = the size at 48h
     * and the bytes from 4Ch; 1 = its run-length packing (unpacked size at 4Ch, data from 50h), as DeSmuME reads them.
     * Null when it isn't one; [NOCASH_BAD] when it is but can't be read. */
    private fun nocash(b: ByteArray): ByteArray? {
        if (b.size < 0x50 || !b.copyOfRange(0, 31).contentEquals(NOCASH_ID) || b[31].toInt() != 0x1A) return null
        if (!b.copyOfRange(0x40, 0x44).contentEquals("SRAM".toByteArray())) return NOCASH_BAD
        when (le32(b, 0x44)) {
            0L -> {
                val size = le32(b, 0x48)
                if (size <= 0 || size > b.size - 0x4C) return NOCASH_BAD
                return b.copyOfRange(0x4C, 0x4C + size.toInt())
            }
            1L -> {
                val size = le32(b, 0x4C)
                if (size <= 0 || size > 16L * 1024 * 1024) return NOCASH_BAD
                val out = ByteArray(size.toInt())
                var s = 0x50
                var d = 0
                while (true) {
                    if (s >= b.size) return NOCASH_BAD
                    var cc = b[s].toInt() and 0xFF
                    if (cc == 0) break
                    when {
                        cc == 0x80 -> {
                            if (s + 4 > b.size) return NOCASH_BAD
                            val count = (b[s + 2].toInt() and 0xFF) or ((b[s + 3].toInt() and 0xFF) shl 8)
                            if (count > out.size - d) return NOCASH_BAD
                            out.fill(b[s + 1], d, d + count); d += count; s += 4
                        }
                        cc > 0x80 -> {
                            cc -= 0x80
                            if (s + 2 > b.size || cc > out.size - d) return NOCASH_BAD
                            out.fill(b[s + 1], d, d + cc); d += cc; s += 2
                        }
                        else -> {
                            if (s + 1 + cc > b.size || cc > out.size - d) return NOCASH_BAD
                            b.copyInto(out, d, s + 1, s + 1 + cc); d += cc; s += 1 + cc
                        }
                    }
                }
                return if (d == out.size) out else NOCASH_BAD
            }
            else -> return NOCASH_BAD
        }
    }

    private val DESMUME_SNIP = "|<--Snip above here to create a raw sav by excluding this DeSmuME savedata footer:".toByteArray()
    private val DESMUME_END = "|-DESMUME SAVE-|".toByteArray()

    /** How many bytes come before DeSmuME's (and DraStic's) footer; the whole size when there's none. */
    private fun desmumeCut(b: ByteArray): Int {
        val end = DESMUME_END.size
        val snip = DESMUME_SNIP.size
        if (b.size < end + snip || !b.copyOfRange(b.size - end, b.size).contentEquals(DESMUME_END)) return b.size
        for (back in end + snip..minOf(b.size, end + snip + 64)) {
            if (b.copyOfRange(b.size - back, b.size - back + snip).contentEquals(DESMUME_SNIP)) return b.size - back
        }
        return b.size
    }

    // --- names ---

    /** A file name as a matching key: no folder or extension, nothing in brackets, lower case letters and digits only,
     * "version" and version numbers ("v1.2") left out. "Pokemon - Emerald Version (USA, Europe).srm" and
     * "pokemon emerald.sav" both give "pokemonemerald". */
    fun nameKey(file: String): String {
        val name = file.substringAfterLast('/').substringAfterLast('\\')
        val stem = name.lastIndexOf('.').let { if (it > 0) name.substring(0, it) else name }
        val words = StringBuilder()
        var depth = 0
        for ((i, ch) in stem.withIndex()) {
            when {
                ch == '(' || ch == '[' || ch == '{' -> depth++
                ch == ')' || ch == ']' || ch == '}' -> if (depth > 0) depth--
                depth > 0 -> Unit
                ch == 'é' || ch == 'É' -> words.append('e')
                ch.isLetterOrDigit() && ch.code < 128 -> words.append(ch.lowercaseChar())
                ch == '.' && words.isNotEmpty() && words.last().isDigit() && i + 1 < stem.length && stem[i + 1].isDigit() -> words.append('.')
                words.isNotEmpty() && words.last() != ' ' -> words.append(' ')
            }
        }
        return words.split(' ').filter { w ->
            w.isNotEmpty() && w != "version" && !(w.length > 1 && w[0] == 'v' && w.drop(1).all { it.isDigit() || it == '.' } && w[1].isDigit())
        }.joinToString("") { it.replace(".", "") }
    }

    /** How well a save file's name says it's [rom]'s: 3 the same name (but the extension), 2 the same key, 0 not. */
    fun nameScore(save: String, rom: String): Int {
        val s = save.substringAfterLast('/').substringAfterLast('\\')
        val r = rom.substringAfterLast('/').substringAfterLast('\\')
        val sStem = s.substringBeforeLast('.')
        val rStem = r.substringBeforeLast('.')
        if (sStem.equals(rStem, ignoreCase = true) || sStem.equals(r, ignoreCase = true)) return 3
        val a = nameKey(s)
        return if (a.isNotEmpty() && a == nameKey(r)) 2 else 0
    }

    // --- finding ---

    /** A save found: [label] its source ("RETROARCH"); [nds] when the file says it's a DS game's. */
    class Found(val file: File, val label: String, val nds: Boolean) {
        val whenMs get() = file.lastModified()
    }

    private val SKIPPED = setOf(SaveBackups.DIR_NAME, "ropeaway-backups", "save-slots", "backups")

    /** Save files in [dir] and the folders in it, [depth] levels down. */
    fun scan(dir: File, label: String, depth: Int, out: MutableList<Found> = mutableListOf()): MutableList<Found> {
        val entries = runCatching { dir.listFiles() }.getOrNull() ?: return out
        for (f in entries.sortedBy { it.name }) {
            if (out.size >= 600) break
            if (f.isDirectory) {
                if (depth > 0 && f.name !in SKIPPED && !f.name.startsWith(".")) scan(f, label, depth - 1, out)
                continue
            }
            if (!isSaveFile(f.name) || ".backup-" in f.name || ".before-" in f.name) continue
            val size = f.length()
            if (size < 16 || size > MAX_BYTES) continue // a RetroArch-packed save can be a few hundred bytes
            val ext = f.extension.lowercase()
            out += Found(f, labelFor(f, label), ext == "dsv" || ext == "duc" || size > 131072 + 64)
        }
        return out
    }

    /** The source a file's own name or folder says, over [label]. */
    private fun labelFor(f: File, label: String): String {
        val path = f.absolutePath.lowercase()
        return when {
            f.extension.equals("dsv", true) -> if ("drastic" in path) "DRASTIC" else "DESMUME"
            f.extension.equals("duc", true) -> "ACTION REPLAY"
            "retroarch" in path || f.extension.equals("srm", true) -> "RETROARCH"
            "drastic" in path -> "DRASTIC"
            "melonds" in path -> "MELONDS"
            "mgba" in path -> "MGBA"
            "pizzaboy" in path -> "PIZZA BOY"
            "myboy" in path -> "MY BOY"
            else -> label
        }
    }

    /** A place other emulators keep saves in, looked in [depth] folders down. */
    class Place(val dir: File, val label: String, val depth: Int)

    /** Where other emulators keep saves on this device's [volumes], and the ROM folders and the `saves` folders beside
     * them (EmuDeck's Emulation/roms + Emulation/saves). Only folders that exist. */
    fun places(volumes: List<File>, romsFolders: List<File>): List<Place> {
        val list = mutableListOf<Place>()
        fun add(dir: File, label: String, depth: Int) {
            if (dir.isDirectory && list.none { it.dir.absolutePath == dir.absolutePath }) list += Place(dir, label, depth)
        }
        for (v in volumes) {
            add(File(v, "RetroArch/saves"), "RETROARCH", 2)
            add(File(v, "DraStic/backup"), "DRASTIC", 0)
            add(File(v, "Emulation/saves"), "EMUDECK", 3)
            add(File(v, "PizzaBoyGBA"), "PIZZA BOY", 2)
            add(File(v, "MyBoy"), "MY BOY", 2)
        }
        for (folder in romsFolders) {
            add(folder, "GAME FOLDER", 3)
            var up: File? = folder
            repeat(2) {
                up = up?.parentFile
                up?.let { add(File(it, "saves"), "SAVES FOLDER", 3) }
            }
        }
        return list
    }

    /** Every save found in [places] (a file found twice, once). */
    fun findAll(places: List<Place>): List<Found> {
        val out = mutableListOf<Found>()
        for (p in places) scan(p.dir, p.label, p.depth, out)
        return out.distinctBy { it.file.absolutePath }
    }

    /** The game of [games] that [found] belongs to (null: none): the best name, never a game whose own save it is
     * ([ownSave]). */
    fun match(found: Found, games: List<File>, ownSave: (File) -> File?): File? {
        var best: File? = null
        var bestScore = 0
        for (g in games) {
            val sys = systemOf(g)
            if (sys == System.NONE || (found.nds && sys != System.NDS)) continue
            val score = nameScore(found.file.name, g.name)
            if (score > bestScore && ownSave(g)?.absolutePath != found.file.absolutePath) {
                best = g
                bestScore = score
            }
        }
        return if (bestScore >= 2) best else null
    }

    /** How a found save compares with the game's own: NEW (it has none), NEWER, OLDER, SAME, BAD (can't be used). */
    enum class State { NEW, NEWER, OLDER, SAME, BAD }

    /** [found]'s save as [rom]'s and how it compares with [current] (the game's save, which may not exist). */
    class Judged(val found: Found, val rom: File, val state: State, val result: Result)

    fun judge(found: Found, rom: File, current: File): Judged {
        val bytes = runCatching { found.file.readBytes() }.getOrNull()
            ?: return Judged(found, rom, State.BAD, Result.Failed(unreadable()))
        val mine = if (current.isFile) current.length() else 0L
        val r = convertFor(rom, bytes, current)
        if (r !is Result.Ok) return Judged(found, rom, State.BAD, r)
        val state = when {
            mine <= 0 -> State.NEW
            runCatching { current.readBytes().contentEquals(r.bytes) }.getOrDefault(false) -> State.SAME
            found.whenMs > current.lastModified() + 2000 -> State.NEWER
            else -> State.OLDER
        }
        return Judged(found, rom, state, r)
    }

    /** A state's word on a row. */
    fun stateWord(s: State): String = when (s) {
        State.NEW -> tr("NEW")
        State.NEWER -> tr("NEWER")
        State.OLDER -> tr("OLDER")
        State.SAME -> tr("SAME")
        State.BAD -> tr("CAN'T USE")
    }
}

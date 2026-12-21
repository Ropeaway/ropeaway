package com.pokedaisy.app.companion.data

import java.io.File

/**
 * Bag icons for games whose cart has none. Ruby and Sapphire (and the hacks built on them, such as Light Platinum)
 * show no item pictures in their own bag, so there is nothing in the ROM to read. Every Gen 3 game numbers its
 * first 348 items the same way, so the icons come from a retail Emerald, FireRed or LeafGreen the player has
 * ([TABLES], by game code and revision, from their configs): composed once into [DIR] (`items/<id>.png`) under
 * [RomArt]'s folder, the path the bag already falls back to (GameArt). Nothing is bundled.
 */
object ItemIconArt {
    const val DIR = "items"

    /** Items 1 to 348 are the same in every Gen 3 game; later ids are FireRed's or Emerald's own. */
    const val SHARED_ITEMS = 348

    /** The retail ROMs whose `sItemIconTable` the configs know: game code + revision to its address. */
    val TABLES: Map<Pair<String, Int>, Long> = mapOf(
        ("BPEE" to 0) to NATIVE_EMERALD_RETAIL.itemIconTable,
        ("BPES" to 0) to NATIVE_EMERALD_ES.itemIconTable,
        ("BPED" to 0) to NATIVE_EMERALD_DE.itemIconTable,
        ("BPEF" to 0) to NATIVE_EMERALD_FR.itemIconTable,
        ("BPEI" to 0) to NATIVE_EMERALD_IT.itemIconTable,
        ("BPRE" to 0) to NATIVE_FIRERED_REV0.itemIconTable,
        ("BPRE" to 1) to NATIVE_FIRERED_REV1.itemIconTable,
        ("BPGE" to 0) to NATIVE_LEAFGREEN_REV0.itemIconTable,
        ("BPGE" to 1) to NATIVE_LEAFGREEN_REV1.itemIconTable,
    )

    /**
     * The retail carts' CRC32s (Emerald, FireRed 1.0 / 1.1, LeafGreen 1.0 / 1.1): the donors tried first, since a hack that
     * kept the header may have redrawn its icons (Aesthetic Red) or moved its table away (Gen 3 Evolved).
     */
    val RETAIL_CRCS: Set<Long> = setOf(0x1F1C08FBL, 0xDD88761CL, 0x84EE4776L, 0xD69C96CCL, 0xDAFFECECL)

    /** A retail cart's size: 16 MiB. Only files this big are checked against [RETAIL_CRCS]. */
    private const val RETAIL_SIZE = 16L shl 20

    /**
     * Games with no item icons of their own: Ruby and Sapphire, any language (their hacks keep the code), and a cart
     * whose table sits at its retail address with every item pointing at one picture ([blanked]: Crown).
     */
    fun needsBorrowed(gameCode: String?, rom: File? = null): Boolean =
        gameCode != null && (gameCode.startsWith("AXV") || gameCode.startsWith("AXP")) || (rom != null && blanked(rom))

    /** Whether [rom]'s icon table, at its header's retail address, gives every item the same picture (Crown's blank one). */
    fun blanked(rom: File): Boolean = runCatching {
        java.io.RandomAccessFile(rom, "r").use { f ->
            val head = ByteArray(0xC0).also { f.readFully(it) }
            val table = tableOf(head) ?: return false
            val at = table - 0x08000000L + 8
            if (at + 16 * 8 > f.length()) return false
            val b = ByteArray(16 * 8).also { f.seek(at); f.readFully(it) }
            if (!(1 until 16).all { i -> (0 until 8).all { k -> b[i * 8 + k] == b[k] } }) return false
            // ... and that picture is too small for an icon (Crown's LZ77 header says 32 bytes, not 3x3 tiles).
            val pic = Gfx.u32(b, 0)
            if (!Gfx.inRom(pic) || pic - 0x08000000L + 4 > f.length()) return true
            val lz = ByteArray(4).also { f.seek(pic - 0x08000000L); f.readFully(it) }
            lz[0].toInt() != 0x10 || ((lz[1].toInt() and 0xFF) or ((lz[2].toInt() and 0xFF) shl 8) or ((lz[3].toInt() and 0xFF) shl 16)) < 9 * 32
        }
    }.getOrDefault(false)

    /** Whether the icons are already on disk under [artDir]. */
    fun present(artDir: File): Boolean = File(artDir, "$DIR/4.png").isFile   // the Poke Ball

    /** The item icon table of [rom] (game code at 0xAC, revision at 0xBC), or null if it isn't a known retail one. */
    fun tableOf(rom: ByteArray): Long? {
        if (rom.size < 0xC0) return null
        val code = String(rom, 0xAC, 4, Charsets.US_ASCII)
        return TABLES[code to (rom[0xBC].toInt() and 0xFF)]
    }

    /**
     * Items 1..[SHARED_ITEMS]' icons in [rom] as 24x24 images, by path; empty if [rom] isn't one of [TABLES], or if any
     * of them doesn't decode: then this isn't the table it should be (a hack that kept the header), and none are taken.
     */
    fun compose(rom: ByteArray): Map<String, RomArt.Image> {
        val table = tableOf(rom) ?: return emptyMap()
        val out = HashMap<String, RomArt.Image>()
        for (id in 1..SHARED_ITEMS) out["$DIR/$id.png"] = decode(rom, table, id) ?: return emptyMap()
        return out
    }

    /** Writes the icons [rom] can give that [artDir] lacks; returns how many it wrote. */
    fun extractTo(rom: ByteArray, artDir: File): Int {
        var n = 0
        compose(rom).forEach { (path, image) ->
            val f = File(artDir, path)
            if (f.isFile) return@forEach
            f.parentFile?.mkdirs()
            val tmp = File(f.parentFile, f.name + ".tmp")
            tmp.writeBytes(image.png())
            tmp.renameTo(f)
            n++
        }
        return n
    }

    @Volatile private var borrowing = false

    /**
     * The order [borrow] tries [candidates] (files whose header [TABLES] knows) in: retail carts first (16 MiB, a CRC32
     * from [crc] in [RETAIL_CRCS]), then the other 16 MiB ones, then the rest. Most hacks keep a retail header, and one
     * listed first (Gen 3 Evolved) used to end the search with nothing.
     */
    fun donorOrder(candidates: List<File>, size: (File) -> Long, crc: (File) -> Long?): List<File> {
        val full = candidates.filter { size(it) == RETAIL_SIZE }
        val retail = full.filter { crc(it) in RETAIL_CRCS }
        return (retail + full + candidates).distinct()
    }

    /** Whether the ROM with this CRC32 (as hex, RomArt's key) is a retail cart whose icons may seed [DIR]. */
    fun isRetail(crcHex: String): Boolean = crcHex.toLongOrNull(16) in RETAIL_CRCS

    /**
     * For a game that [needsBorrowed]: unless the icons are already there, takes them from a ROM of [library] (listed on
     * the worker thread) that [TABLES] knows ([header] gives a file's game code and revision, or null to skip it; [open]
     * the file to read; [crc] its CRC32), tried in [donorOrder] until one gives every icon, in the background. [done]
     * runs after icons landed, so the bag loads them again.
     */
    fun borrow(
        artDir: File, library: () -> List<File>, header: (File) -> Pair<String, Int>?, open: (File) -> File?,
        crc: (File) -> Long?, done: () -> Unit,
    ) {
        if (present(artDir) || borrowing) return
        borrowing = true
        Thread({
            try {
                val candidates = library().filter { f -> header(f)?.let { it in TABLES } == true }
                var n = 0
                var donor: File? = null
                for (f in donorOrder(candidates, { it.length() }, crc)) {
                    val rom = open(f) ?: continue
                    n = extractTo(rom.readBytes(), artDir)
                    if (n > 0 || present(artDir)) { donor = f; break }
                }
                android.util.Log.i("pokedaisy", "ItemIconArt: $n item icons from ${donor?.name ?: "no Emerald / FireRed / LeafGreen of ${candidates.size} candidates"}")
                if (n > 0) done()
            } catch (t: Throwable) {
                android.util.Log.w("pokedaisy", "ItemIconArt: borrow failed", t)
            } finally {
                borrowing = false
            }
        }, "pokedaisy-item-icons").apply { isDaemon = true; start() }
    }

    /** `{LZ77 tiles, LZ77 palette}` at [table] + 8 * [id], 3x3 tiles of 4bpp; colour 0 clear. Null if anything is off. */
    internal fun decode(rom: ByteArray, table: Long, id: Int): RomArt.Image? = runCatching {
        val entry = (table - 0x08000000L + id * 8L).toInt()
        if (entry < 0 || entry + 8 > rom.size) return null
        val tiles = lz(rom, Gfx.u32(rom, entry)) ?: return null
        val pal = lz(rom, Gfx.u32(rom, entry + 4)) ?: return null
        if (tiles.size < 9 * 32 || pal.size < 32) return null
        val colours = IntArray(16) { i ->
            val c = (pal[i * 2].toInt() and 0xFF) or ((pal[i * 2 + 1].toInt() and 0xFF) shl 8)
            fun x(v: Int) = (v shl 3) or (v shr 2)
            (0xFF shl 24) or (x(c and 0x1F) shl 16) or (x(c shr 5 and 0x1F) shl 8) or x(c shr 10 and 0x1F)
        }
        val img = RomArt.Image(24, 24)
        for (t in 0 until 9) for (y in 0 until 8) for (x in 0 until 8) {
            val b = tiles[t * 32 + y * 4 + x / 2].toInt() and 0xFF
            val v = if (x and 1 == 1) b shr 4 else b and 0x0F
            if (v != 0) img.argb[((t / 3) * 8 + y) * 24 + (t % 3) * 8 + x] = colours[v]
        }
        img
    }.getOrNull()

    private fun lz(rom: ByteArray, ptr: Long): ByteArray? {
        if (!Gfx.inRom(ptr)) return null
        val at = (ptr - 0x08000000L).toInt()
        if (at + 4 > rom.size || rom[at].toInt() != 0x10) return null
        return Gfx.lz77(rom.copyOfRange(at, minOf(rom.size, at + 1024)))
    }
}

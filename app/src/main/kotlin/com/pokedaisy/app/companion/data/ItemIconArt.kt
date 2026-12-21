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

    /** Games with no item icons of their own: Ruby and Sapphire, any language (their hacks keep the code). */
    fun needsBorrowed(gameCode: String?): Boolean = gameCode != null && (gameCode.startsWith("AXV") || gameCode.startsWith("AXP"))

    /** Whether the icons are already on disk under [artDir]. */
    fun present(artDir: File): Boolean = File(artDir, "$DIR/4.png").isFile   // the Poke Ball

    /** The item icon table of [rom] (game code at 0xAC, revision at 0xBC), or null if it isn't a known retail one. */
    fun tableOf(rom: ByteArray): Long? {
        if (rom.size < 0x100) return null
        val code = String(rom, 0xAC, 4, Charsets.US_ASCII)
        return TABLES[code to (rom[0xBC].toInt() and 0xFF)]
    }

    /** Items 1..[SHARED_ITEMS]' icons in [rom] as 24x24 images, by path; empty if [rom] isn't one of [TABLES]. */
    fun compose(rom: ByteArray): Map<String, RomArt.Image> {
        val table = tableOf(rom) ?: return emptyMap()
        // Its first entry must decode, or this isn't the table it should be (a hack that kept the header).
        if (decode(rom, table, 1) == null) return emptyMap()
        return (1..SHARED_ITEMS).mapNotNull { id -> decode(rom, table, id)?.let { "$DIR/$id.png" to it } }.toMap()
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
     * For a game that [needsBorrowed]: unless the icons are already there, takes them from the first ROM of [library] (listed on the worker thread)
     * that [TABLES] knows ([header] gives a file's game code and revision, or null to skip it; [open] the file to read),
     * in the background. [done] runs after icons landed, so the bag loads them again.
     */
    fun borrow(
        artDir: File, library: () -> List<File>, header: (File) -> Pair<String, Int>?, open: (File) -> File?, done: () -> Unit,
    ) {
        if (present(artDir) || borrowing) return
        borrowing = true
        Thread({
            try {
                val donor = library().firstOrNull { f -> header(f)?.let { it in TABLES } == true }
                val rom = donor?.let(open)
                val n = rom?.let { extractTo(it.readBytes(), artDir) } ?: 0
                android.util.Log.i("pokedaisy", "ItemIconArt: $n item icons from ${donor?.name ?: "no Emerald / FireRed / LeafGreen in the library"}")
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

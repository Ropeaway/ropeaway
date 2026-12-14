package com.pokedaisy.app.companion.data

import java.io.ByteArrayOutputStream
import java.io.File

/**
 * A made-up DS cart for tests (no game's bytes): a header, an ARM9 and a file system (FNT / FAT) holding the files
 * given by path, laid out the way [NdsArt]'s file reader walks them. [narc] packs members into a NARC (BTAF / BTNF /
 * GMIF). Header fields a check pins (the ARM9 size, the name table's offset) can be set; the cart is padded to fit.
 */
class NdsTestCart(
    val code: String,
    val rev: Int = 0,
    val arm9: ByteArray = ByteArray(0x100),
    /** The header's ARM9 size field when it must differ from [arm9]'s length (a layout check). */
    val arm9SizeField: Int? = null,
    /** Where the name table goes (at least past the ARM9). */
    val fntOffset: Int? = null,
    val files: Map<String, ByteArray> = emptyMap(),
    /** ARM9 overlays by id (stored unpacked), their files after [files]' in the FAT. */
    val overlays: List<ByteArray> = emptyList(),
    /** Where the overlay table goes (32 bytes an entry; past the file system when null). */
    val overlayTableOffset: Int? = null,
    /** Each overlay's RAM address (the entry's +4). */
    val overlayRam: (Int) -> Int = { 0x02200000 },
    val header: (ByteArray) -> Unit = {},
) {
    fun bytes(): ByteArray {
        // The directory tree, root first, each directory's files then subdirectories in name order.
        class Dir(val name: String) { val dirs = sortedMapOf<String, Dir>(); val files = sortedMapOf<String, ByteArray>() }
        val root = Dir("")
        for ((path, data) in files) {
            val parts = path.trim('/').split('/')
            var d = root
            for (p in parts.dropLast(1)) d = d.dirs.getOrPut(p) { Dir(p) }
            d.files[parts.last()] = data
        }
        val dirs = ArrayList<Dir>()
        fun walk(d: Dir) { dirs += d; d.dirs.values.forEach(::walk) }
        walk(root)
        val fileOrder = ArrayList<ByteArray>()
        val firstFile = IntArray(dirs.size)
        for ((i, d) in dirs.withIndex()) { firstFile[i] = fileOrder.size; fileOrder += d.files.values }
        val firstOverlayFile = fileOrder.size
        fileOrder += overlays
        val subs = dirs.map { d ->
            val o = ByteArrayOutputStream()
            for (n in d.files.keys) { o.write(n.length); o.write(n.toByteArray(Charsets.US_ASCII)) }
            for ((n, sub) in d.dirs) {
                o.write(0x80 or n.length); o.write(n.toByteArray(Charsets.US_ASCII))
                val id = 0xF000 + dirs.indexOf(sub)
                o.write(id and 0xFF); o.write(id shr 8)
            }
            o.write(0)
            o.toByteArray()
        }
        val mainSize = dirs.size * 8
        val fnt = ByteArrayOutputStream()
        var subOff = mainSize
        for ((i, s) in subs.withIndex()) {
            fnt.write(le32(subOff)); fnt.write(le16(firstFile[i])); fnt.write(le16(if (i == 0) dirs.size else 0xF000))
            subOff += s.size
        }
        subs.forEach { fnt.write(it) }
        val fntBytes = fnt.toByteArray()

        val arm9Off = 0x4000
        val fntOff = fntOffset ?: align(arm9Off + arm9.size)
        require(fntOff >= arm9Off + arm9.size)
        val fatOff = align(fntOff + fntBytes.size)
        var dataOff = align(fatOff + fileOrder.size * 8)
        val fat = ByteArrayOutputStream()
        val starts = IntArray(fileOrder.size)
        for ((i, f) in fileOrder.withIndex()) {
            starts[i] = dataOff
            fat.write(le32(dataOff)); fat.write(le32(dataOff + f.size))
            dataOff = align(dataOff + f.size)
        }
        val ovtOff = overlayTableOffset ?: if (overlays.isEmpty()) 0 else dataOff.also { dataOff = align(dataOff + overlays.size * 32) }
        require(overlayTableOffset == null || overlayTableOffset >= dataOff) { "the overlay table would overlap the files" }
        val out = ByteArray(maxOf(dataOff, ovtOff + overlays.size * 32))
        code.toByteArray(Charsets.US_ASCII).copyInto(out, 0x0C)
        out[0x1E] = rev.toByte()
        le32(arm9Off).copyInto(out, 0x20)
        le32(0x02000000).copyInto(out, 0x28)
        le32(arm9SizeField ?: arm9.size).copyInto(out, 0x2C)
        le32(fntOff).copyInto(out, 0x40); le32(fntBytes.size).copyInto(out, 0x44)
        le32(fatOff).copyInto(out, 0x48); le32(fileOrder.size * 8).copyInto(out, 0x4C)
        arm9.copyInto(out, arm9Off)
        fntBytes.copyInto(out, fntOff)
        fat.toByteArray().copyInto(out, fatOff)
        for ((i, f) in fileOrder.withIndex()) f.copyInto(out, starts[i])
        if (overlays.isNotEmpty()) {
            le32(ovtOff).copyInto(out, 0x50); le32(overlays.size * 32).copyInto(out, 0x54)
            for (id in overlays.indices) {
                val e = ovtOff + id * 32
                le32(id).copyInto(out, e); le32(overlayRam(id)).copyInto(out, e + 4); le32(overlays[id].size).copyInto(out, e + 8)
                le32(firstOverlayFile + id).copyInto(out, e + 0x18)
            }
        }
        header(out)
        return out
    }

    fun write(dir: File, name: String = "cart.nds"): File = File(dir, name).apply { writeBytes(bytes()) }

    companion object {
        fun narc(members: List<ByteArray>): ByteArray {
            val btaf = ByteArrayOutputStream()
            var off = 0
            for (m in members) { btaf.write(le32(off)); btaf.write(le32(off + m.size)); off += m.size }
            val gmif = members.fold(ByteArray(0)) { a, m -> a + m }
            val btafSize = 12 + members.size * 8
            val o = ByteArrayOutputStream()
            o.write("NARC".toByteArray()); o.write(le16(0xFFFE)); o.write(le16(0x0100))
            o.write(le32(0x10 + btafSize + 16 + 8 + gmif.size)); o.write(le16(0x10)); o.write(le16(3))
            o.write("BTAF".toByteArray()); o.write(le32(btafSize)); o.write(le16(members.size)); o.write(le16(0)); o.write(btaf.toByteArray())
            o.write("BTNF".toByteArray()); o.write(le32(16)); o.write(le32(4)); o.write(le16(0)); o.write(le16(1))
            o.write("GMIF".toByteArray()); o.write(le32(8 + gmif.size)); o.write(gmif)
            return o.toByteArray()
        }

        fun le16(v: Int) = byteArrayOf(v.toByte(), (v shr 8).toByte())
        fun le32(v: Int) = byteArrayOf(v.toByte(), (v shr 8).toByte(), (v shr 16).toByte(), (v shr 24).toByte())
        private fun align(v: Int) = (v + 0x1FF) and 0x1FF.inv()
    }
}

package com.pokedaisy.app

/**
 * xdelta patches: VCDIFF (RFC 3284) as xdelta3 writes it, with its per-window Adler-32 checksum (VCD_ADLER32) and the
 * file names it keeps in the application header ([sourceName], [targetName]). It names no base ROM, so the player
 * picks one it [fits]; the checksums catch another version of the game. [stream] decodes a window at a time, reading
 * the base and writing the result as it goes, so a 256 MB DS game patches without holding both in memory. Sections
 * packed by xdelta3's secondary compressors, LZMA (its default) and DJW, are unpacked as each window is decoded
 * ([VcdiffUnpacker]); FGK and custom code tables are refused when the patch is read ([BpsPatch.Reason.COMPRESSED]).
 * The desktop's `linux/vcdiff.c` is the same decoder. Pure, no Android.
 */
class VcdiffPatch private constructor(
    private val bytes: ByteArray,
    private val firstWindow: Int,
    /** The file the patch was made from, and the one it makes (xdelta3's application header); "" when it has none. */
    val sourceName: String,
    val targetName: String,
    /** Every window's target, added up: the patched game's size. */
    val targetSize: Long,
    /** The furthest byte of the base any window reads: a shorter base can't be the one. */
    val sourceReach: Long,
    val windows: Int,
    /** Every window carries an Adler-32 of its result. */
    val checksums: Boolean,
    /** The secondary compressor that packs some sections: 0, [VcdiffUnpacker.DJW] or [VcdiffUnpacker.LZMA]. */
    val secondary: Int,
    /** What it unpacks in all, for each kind of section (data, instructions, addresses). */
    internal val unpacked: LongArray,
) : RomPatch {
    override val format get() = RomPatch.Format.XDELTA
    override val sourceSize: Long? get() = null
    override val sourceCrc: Long? get() = null
    override val targetCrc: Long? get() = null
    override val metadata get() = ""

    override fun resultSize(sourceLen: Long) = targetSize
    override fun fits(romSize: Long) = romSize > 0 && romSize >= sourceReach

    /** Where [stream] reads and writes. */
    interface Io {
        /** [len] bytes of the base from [at] into [buf]; false when they aren't there. */
        fun readSource(at: Long, buf: ByteArray, len: Int): Boolean
        /** [len] bytes of what has been written so far, from [at] (a VCD_TARGET window's segment). */
        fun readTarget(at: Long, buf: ByteArray, len: Int): Boolean
        fun write(buf: ByteArray, len: Int)
        /** After each window; false cancels ([BpsPatch.Reason.CANCELLED]). */
        fun progress(done: Long, total: Long): Boolean = true
    }

    /** Every window decoded into [io], its packed sections unpacked first. Throws [BpsPatch.Error]: CHECK_FAILED
     * (another version of the game, most likely), WRONG_SOURCE (the base is too short), CANCELLED, DAMAGED. */
    fun stream(io: Io) {
        var at = firstWindow
        var done = 0L
        var seg = ByteArray(0)
        var target = ByteArray(0)
        val unpackers = Array(3) { if (unpacked[it] > 0) VcdiffUnpacker(secondary, unpacked[it]) else null }
        val unpackedBufs = Array(3) { ByteArray(0) }
        while (at < bytes.size) {
            val w = readWindow(bytes, at, secondary)
            at = w.end
            // Packed sections unpacked, in order: an LZMA stream runs on from the window before.
            val sections = Array(3) { Cursor(bytes, w.start[it], w.start[it] + w.len[it]) }
            for (k in 0 until 3) {
                if (w.packed and (1 shl k) == 0) continue
                val (from, n) = unpackedSize(bytes, w, k)
                val u = unpackers[k] ?: throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                if (n > unpackedBufs[k].size) unpackedBufs[k] = ByteArray(n)
                u.unpack(bytes, from, w.start[k] + w.len[k], unpackedBufs[k], n)
                sections[k] = Cursor(unpackedBufs[k], 0, n)
            }
            if (w.segLen > seg.size) seg = ByteArray(w.segLen.toInt())
            if (w.targetLen > target.size) target = ByteArray(w.targetLen.toInt())
            if (w.indicator and VCD_SOURCE != 0 && !io.readSource(w.segPos, seg, w.segLen.toInt())) throw BpsPatch.Error(BpsPatch.Reason.WRONG_SOURCE)
            if (w.indicator and VCD_TARGET != 0 && !io.readTarget(w.segPos, seg, w.segLen.toInt())) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            runWindow(w, sections[DATA], sections[INST], sections[ADDR], seg, target)
            val len = w.targetLen.toInt()
            if (w.indicator and VCD_ADLER32 != 0 && adler32(target, len) != w.adler) throw BpsPatch.Error(BpsPatch.Reason.CHECK_FAILED)
            if (len > 0) io.write(target, len)
            done += len
            if (!io.progress(done, targetSize)) throw BpsPatch.Error(BpsPatch.Reason.CANCELLED)
        }
    }

    /** [source] patched in memory (small games and tests; [RomPatcher.apply] streams xdelta from the files). */
    override fun apply(source: ByteArray, onProgress: (Float) -> Unit): ByteArray {
        if (targetSize > BpsPatch.MAX_BYTES) throw BpsPatch.Error(BpsPatch.Reason.TOO_BIG)
        val out = ByteArray(targetSize.toInt())
        var written = 0
        stream(object : Io {
            override fun readSource(at: Long, buf: ByteArray, len: Int): Boolean {
                if (at < 0 || at + len > source.size) return false
                System.arraycopy(source, at.toInt(), buf, 0, len)
                return true
            }

            override fun readTarget(at: Long, buf: ByteArray, len: Int): Boolean {
                if (at < 0 || at + len > written) return false
                System.arraycopy(out, at.toInt(), buf, 0, len)
                return true
            }

            override fun write(buf: ByteArray, len: Int) {
                System.arraycopy(buf, 0, out, written, len)
                written += len
            }

            override fun progress(done: Long, total: Long): Boolean {
                onProgress(if (total > 0) done.toFloat() / total else 1f)
                return true
            }
        })
        return out
    }

    /** One window's header. [packed]: the sections a secondary compressor packed (bit 0 data, 1 instructions,
     * 2 addresses). [start] and [len]: each section as the patch has it (a packed one starts with its unpacked size). */
    private class Window(
        val indicator: Int, val packed: Int, val segLen: Long, val segPos: Long, val targetLen: Long, val adler: Long,
        val start: IntArray, val len: IntArray, val end: Int,
    )

    /** RFC 3284 section 5.3's address caches. */
    private class Cache {
        val near = LongArray(NEAR)
        val same = LongArray(SAME * 256)
        var next = 0
    }

    /** One window's instructions (its sections unpacked) run into [target], copying from [seg] (its source segment). */
    private fun runWindow(w: Window, data: Cursor, inst: Cursor, addr: Cursor, seg: ByteArray, target: ByteArray) {
        val c = Cache()
        val len = w.targetLen
        val segLen = w.segLen
        var t = 0L
        while (!inst.atEnd) {
            val code = inst.byte()
            for (h in 0..1) {
                val type = TYPE[h][code]
                if (type == NOOP) continue
                var size = SIZE[h][code].toLong()
                if (size == 0L) size = inst.int()
                if (size > len - t) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                val ti = t.toInt()
                val n = size.toInt()
                when (type) {
                    ADD -> data.copy(target, ti, n)
                    RUN -> target.fill(data.byte().toByte(), ti, ti + n)
                    else -> {
                        var from = readAddr(c, addr, segLen + t, MODE[h][code])
                        if (from >= segLen + t) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                        // Byte by byte: a copy from the result may overlap what it writes (a repeating run).
                        for (i in 0 until n) {
                            target[ti + i] = if (from < segLen) seg[from.toInt()] else target[(from - segLen).toInt()]
                            from++
                        }
                    }
                }
                t += size
            }
        }
        if (t != len) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
    }

    private fun readAddr(c: Cache, addr: Cursor, here: Long, mode: Int): Long {
        val a = when {
            mode == 0 -> addr.int()
            mode == 1 -> addr.int().let { if (it > here) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED) else here - it }
            mode < 2 + NEAR -> c.near[mode - 2] + addr.int()
            else -> c.same[(mode - 2 - NEAR) * 256 + addr.byte()]
        }
        c.near[c.next] = a
        c.next = (c.next + 1) % NEAR
        c.same[(a % (SAME * 256)).toInt()] = a
        return a
    }

    /** Reads within [start, end): anything past [end] is a damaged patch. */
    private class Cursor(val b: ByteArray, var at: Int, val end: Int) {
        val atEnd get() = at >= end
        fun byte(): Int {
            if (at >= end) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            return b[at++].toInt() and 0xFF
        }

        /** RFC 3284's integers: 7 bits a byte, most significant first, the top bit set on all but the last. */
        fun int(): Long {
            var x = 0L
            repeat(10) {
                val c = byte()
                if (x ushr 57 != 0L) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                x = (x shl 7) or (c and 0x7F).toLong()
                if (c and 0x80 == 0) return x
            }
            throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
        }

        fun copy(to: ByteArray, at: Int, n: Int) {
            if (n > end - this.at) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            System.arraycopy(b, this.at, to, at, n)
            this.at += n
        }
    }

    companion object {
        /** The most a patched game can be: a 4 Gbit DS cart, twice over. */
        const val MAX_TARGET = 1024L shl 20

        private const val VCD_DECOMPRESS = 1
        private const val VCD_CODETABLE = 2
        private const val VCD_APPHEADER = 4
        private const val VCD_SOURCE = 1
        private const val VCD_TARGET = 2
        private const val VCD_ADLER32 = 4
        private const val DATA = 0
        private const val INST = 1
        private const val ADDR = 2
        private const val NOOP = 0
        private const val ADD = 1
        private const val RUN = 2
        private const val COPY = 3
        private const val NEAR = 4
        private const val SAME = 3

        /** The default code table (RFC 3284 section 5.6): each code is one or two instructions (type, size, mode). */
        private val TYPE = Array(2) { IntArray(256) }
        private val SIZE = Array(2) { IntArray(256) }
        private val MODE = Array(2) { IntArray(256) }

        init {
            var i = 0
            fun code(t0: Int, s0: Int, m0: Int, t1: Int = NOOP, s1: Int = 0, m1: Int = 0) {
                TYPE[0][i] = t0; SIZE[0][i] = s0; MODE[0][i] = m0
                TYPE[1][i] = t1; SIZE[1][i] = s1; MODE[1][i] = m1
                i++
            }
            code(RUN, 0, 0)
            for (s in 0..17) code(ADD, s, 0)
            for (m in 0 until 9) {
                code(COPY, 0, m)
                for (s in 4..18) code(COPY, s, m)
            }
            for (m in 0 until 6) for (a in 1..4) for (s in 4..6) code(ADD, a, 0, COPY, s, m)
            for (m in 6 until 9) for (a in 1..4) code(ADD, a, 0, COPY, 4, m)
            for (m in 0 until 9) code(COPY, 4, m, ADD, 1, 0)
        }

        /** 0xD6 0xC3 0xC4 at the start. */
        fun looksLikeVcdiff(head: ByteArray): Boolean =
            head.size >= 4 && head[0] == 0xD6.toByte() && head[1] == 0xC3.toByte() && head[2] == 0xC4.toByte()

        fun adler32(data: ByteArray, len: Int): Long {
            var s1 = 1L
            var s2 = 0L
            var i = 0
            while (i < len) {
                val n = minOf(len - i, 5552)
                repeat(n) {
                    s1 += data[i++].toInt() and 0xFF
                    s2 += s1
                }
                s1 %= 65521
                s2 %= 65521
            }
            return (s2 shl 16) or s1
        }

        private fun readWindow(b: ByteArray, start: Int, secondary: Int): Window {
            val c = Cursor(b, start, b.size)
            val ind = c.byte()
            if (ind and (VCD_SOURCE or VCD_TARGET or VCD_ADLER32).inv() != 0 ||
                ind and (VCD_SOURCE or VCD_TARGET) == (VCD_SOURCE or VCD_TARGET)
            ) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            var segLen = 0L
            var segPos = 0L
            if (ind and (VCD_SOURCE or VCD_TARGET) != 0) {
                segLen = c.int()
                segPos = c.int()
                if (segLen > MAX_TARGET || segPos > MAX_TARGET) throw BpsPatch.Error(BpsPatch.Reason.TOO_BIG)
            }
            val deltaLen = c.int()
            if (deltaLen > b.size - c.at) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            val end = c.at + deltaLen.toInt()
            val d = Cursor(b, c.at, end)
            val targetLen = d.int()
            if (targetLen > MAX_TARGET) throw BpsPatch.Error(BpsPatch.Reason.TOO_BIG)
            val packed = d.byte() // the delta indicator
            if (packed and 7.inv() != 0 || (packed != 0 && secondary == 0)) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            val dataLen = d.int()
            val instLen = d.int()
            val addrLen = d.int()
            var adler = 0L
            if (ind and VCD_ADLER32 != 0) {
                repeat(4) { adler = (adler shl 8) or d.byte().toLong() }
            }
            val left = (end - d.at).toLong()
            if (dataLen > left || instLen > left - dataLen || addrLen != left - dataLen - instLen) {
                throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            }
            val data = d.at
            val inst = data + dataLen.toInt()
            val addr = inst + instLen.toInt()
            return Window(
                ind, packed, segLen, segPos, targetLen, adler, intArrayOf(data, inst, addr),
                intArrayOf(dataLen.toInt(), instLen.toInt(), addrLen.toInt()), end,
            )
        }

        /** A packed section's start after its unpacked size, and that size. In a sound patch each instruction makes
         * at least one byte and takes at most a code, a size and an address (10 bytes each at most), so no section
         * unpacks to more than 16 times its window. */
        private fun unpackedSize(b: ByteArray, w: Window, k: Int): Pair<Int, Int> {
            val c = Cursor(b, w.start[k], w.start[k] + w.len[k])
            val n = c.int()
            if (n == 0L || n > 16 * w.targetLen + 64 || n > MAX_TARGET) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            return Pair(c.at, n.toInt())
        }

        /** [bytes] read as a patch: the header and every window's lengths checked (a cut-off download fails here).
         * Throws [BpsPatch.Error]. */
        fun parse(bytes: ByteArray): VcdiffPatch {
            if (!looksLikeVcdiff(bytes)) throw BpsPatch.Error(BpsPatch.Reason.NOT_BPS)
            // 'S' is open-vcdiff's SDCH flavour, the same format here.
            if ((bytes[3].toInt() != 0 && bytes[3] != 'S'.code.toByte()) || bytes.size < 5) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            val hdr = bytes[4].toInt() and 0xFF
            if (hdr and (VCD_DECOMPRESS or VCD_CODETABLE or VCD_APPHEADER).inv() != 0) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            if (hdr and VCD_CODETABLE != 0) throw BpsPatch.Error(BpsPatch.Reason.COMPRESSED)
            var at = 5
            var secondary = 0
            if (hdr and VCD_DECOMPRESS != 0) {
                if (at >= bytes.size) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                secondary = bytes[at++].toInt() and 0xFF
                // FGK (16), or one xdelta3 doesn't have.
                if (secondary != VcdiffUnpacker.LZMA && secondary != VcdiffUnpacker.DJW) throw BpsPatch.Error(BpsPatch.Reason.COMPRESSED)
            }
            var sourceName = ""
            var targetName = ""
            if (hdr and VCD_APPHEADER != 0) {
                val c = Cursor(bytes, at, bytes.size)
                val len = c.int()
                if (len > bytes.size - c.at) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                // xdelta3's: "target/target compression/source/source compression".
                val fields = String(bytes, c.at, len.toInt(), Charsets.ISO_8859_1).split('/')
                fun clean(s: String) = s.filter { it >= ' ' }.take(127)
                targetName = clean(fields.getOrElse(0) { "" })
                sourceName = clean(fields.getOrElse(2) { "" })
                at = c.at + len.toInt()
            }
            val first = at
            var targetSize = 0L
            var reach = 0L
            var windows = 0
            var checksums = true
            val unpacked = LongArray(3)
            while (at < bytes.size) {
                val w = readWindow(bytes, at, secondary)
                at = w.end
                for (k in 0 until 3) {
                    if (w.packed and (1 shl k) != 0) unpacked[k] = unpacked[k] + unpackedSize(bytes, w, k).second.toLong()
                }
                if (w.indicator and VCD_SOURCE != 0) reach = maxOf(reach, w.segPos + w.segLen)
                // A segment of the result that isn't written yet.
                if (w.indicator and VCD_TARGET != 0 && w.segPos + w.segLen > targetSize) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                if (w.indicator and VCD_ADLER32 == 0) checksums = false
                targetSize += w.targetLen
                windows++
                if (targetSize > MAX_TARGET) throw BpsPatch.Error(BpsPatch.Reason.TOO_BIG)
            }
            if (windows == 0) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            return VcdiffPatch(bytes, first, sourceName, targetName, targetSize, reach, windows, checksums, secondary, unpacked)
        }
    }
}

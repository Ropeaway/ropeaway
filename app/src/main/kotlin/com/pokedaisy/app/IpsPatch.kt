package com.pokedaisy.app

/**
 * An IPS patch, what most older ROM hacks ship as: `PATCH`, then records (a 3 byte offset and a 2 byte size, then the
 * bytes; size 0 = a run: a 2 byte count and the one byte), then `EOF` and, optionally, a 3 byte size to cut the
 * result to. IPS32 is the same with `IPS32`, 4 byte offsets and `EEOF`. It names no base ROM: the player picks one
 * from the games it [fits]. The desktop's `linux/ips.c` reads it alike. Pure, no Android: [IpsPatchTest].
 */
class IpsPatch private constructor(
    private val bytes: ByteArray,
    private val ips32: Boolean,
    /** How many records. */
    val records: Int,
    /** The lowest offset a record writes at, and one past the highest byte one writes. */
    val lowest: Long,
    val end: Long,
    /** The size to cut the result to, or null. */
    val truncateTo: Long?,
) : RomPatch {
    override val format get() = if (ips32) RomPatch.Format.IPS32 else RomPatch.Format.IPS
    override val sourceSize: Long? get() = null
    override val sourceCrc: Long? get() = null
    override val targetCrc: Long? get() = null
    override val metadata get() = ""

    override fun resultSize(sourceLen: Long): Long = truncateTo ?: maxOf(sourceLen, end)

    /** The first record lands inside the ROM, and the patch grows it at most to twice its size rounded up to a power
     * of two (a 16 MB GBA game patched to 32 MB). */
    override fun fits(romSize: Long): Boolean {
        if (romSize <= 0 || lowest >= romSize) return false
        var pow = 1L
        while (pow < romSize) pow = pow shl 1
        val reach = maxOf(end, truncateTo ?: 0L)
        return reach <= pow * 2
    }

    override fun apply(source: ByteArray, onProgress: (Float) -> Unit): ByteArray {
        val grown = maxOf(source.size.toLong(), end)
        val size = resultSize(source.size.toLong())
        if (grown > BpsPatch.MAX_BYTES || size > BpsPatch.MAX_BYTES) throw BpsPatch.Error(BpsPatch.Reason.TOO_BIG)
        val out = source.copyOf(grown.toInt())
        walk(bytes, ips32) { off, data, at, len, run ->
            val o = off.toInt()
            if (run != null) out.fill(run, o, o + len) else System.arraycopy(data, at, out, o, len)
        }
        onProgress(1f)
        return if (size == grown) out else out.copyOf(size.toInt())
    }

    companion object {
        /** "PATCH" or "IPS32", the file's first five bytes. */
        fun looksLikeIps(head: ByteArray): Boolean {
            if (head.size < 5) return false
            val s = String(head, 0, 5, Charsets.ISO_8859_1)
            return s == "PATCH" || s == "IPS32"
        }

        /** [bytes] read as a patch: every record walked, so a cut-off download fails here, not halfway. */
        fun parse(bytes: ByteArray): IpsPatch {
            if (!looksLikeIps(bytes)) throw BpsPatch.Error(BpsPatch.Reason.NOT_BPS)
            val ips32 = bytes[0] == 'I'.code.toByte()
            var records = 0
            var lowest = 0L
            var end = 0L
            val cut = walk(bytes, ips32) { off, _, _, len, _ ->
                records++
                if (records == 1 || off < lowest) lowest = off
                if (off + len > end) end = off + len
            }
            if (records == 0) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            return IpsPatch(bytes, ips32, records, lowest, end, cut)
        }

        /** Each record to [each] (offset, the patch, where its bytes start, length, the run's byte or null); the cut
         * size after the end marker, or null. Throws DAMAGED when the patch is cut off or has no end marker. */
        private inline fun walk(
            b: ByteArray, ips32: Boolean, each: (Long, ByteArray, Int, Int, Byte?) -> Unit,
        ): Long? {
            val width = if (ips32) 4 else 3
            val marker = if (ips32) "EEOF" else "EOF"
            val n = b.size
            var at = 5
            while (true) {
                val ml = marker.length
                if (at + ml <= n && String(b, at, ml, Charsets.ISO_8859_1) == marker &&
                    (at + ml == n || at + ml + width == n)
                ) {
                    return if (at + ml == n) null else be(b, at + ml, width)
                }
                if (at + width + 2 > n) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                val off = be(b, at, width)
                var len = be(b, at + width, 2).toInt()
                at += width + 2
                if (len != 0) {
                    if (at + len > n) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                    each(off, b, at, len, null)
                    at += len
                } else {
                    if (at + 3 > n) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                    len = be(b, at, 2).toInt()
                    val v = b[at + 2]
                    at += 3
                    each(off, b, at, len, v)
                }
            }
        }

        private fun be(b: ByteArray, at: Int, n: Int): Long {
            var v = 0L
            for (i in 0 until n) v = (v shl 8) or (b[at + i].toLong() and 0xFF)
            return v
        }
    }
}

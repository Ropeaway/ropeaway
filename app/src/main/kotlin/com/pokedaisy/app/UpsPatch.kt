package com.pokedaisy.app

/**
 * A UPS patch: `UPS1`, the source and target sizes, then runs (a number of bytes to skip, then bytes XORed into the
 * source up to a 0), and last the source, target and patch CRC32s. Like BPS it names its base ROM by size and CRC32,
 * so [RomPatcher.findBase] finds it. The desktop's `linux/ups.c` reads it alike. Pure, no Android: [UpsPatchTest].
 */
class UpsPatch private constructor(
    private val bytes: ByteArray,
    override val sourceSize: Long,
    val targetSize: Long,
    private val runsStart: Int,
    override val sourceCrc: Long,
    override val targetCrc: Long,
) : RomPatch {
    override val format get() = RomPatch.Format.UPS
    override val metadata get() = ""
    override fun resultSize(sourceLen: Long) = targetSize
    override fun fits(romSize: Long) = romSize == sourceSize

    /** Checks [source] against the patch's size and CRC first, the result against the target's after. */
    override fun apply(source: ByteArray, onProgress: (Float) -> Unit): ByteArray {
        if (source.size.toLong() != sourceSize || BpsPatch.crc32(source, source.size) != sourceCrc) {
            throw BpsPatch.Error(BpsPatch.Reason.WRONG_SOURCE)
        }
        if (targetSize > BpsPatch.MAX_BYTES) throw BpsPatch.Error(BpsPatch.Reason.TOO_BIG)
        val t = source.copyOf(targetSize.toInt())
        val end = bytes.size - FOOTER
        var at = runsStart
        var pos = 0L
        while (at < end) {
            val (skip, next) = number(bytes, at, end)
            at = next
            pos += skip
            while (true) {
                if (at >= end) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                val x = bytes[at++].toInt() and 0xFF
                if (pos < t.size) {
                    val s = if (pos < source.size) source[pos.toInt()].toInt() and 0xFF else 0
                    t[pos.toInt()] = (s xor x).toByte()
                }
                pos++
                if (x == 0) break
            }
        }
        if (BpsPatch.crc32(t, t.size) != targetCrc) throw BpsPatch.Error(BpsPatch.Reason.BAD_RESULT)
        onProgress(1f)
        return t
    }

    companion object {
        private const val FOOTER = 12

        /** "UPS1", the file's first four bytes. */
        fun looksLikeUps(head: ByteArray): Boolean =
            head.size >= 4 && String(head, 0, 4, Charsets.ISO_8859_1) == "UPS1"

        /** [bytes] read as a patch, its own CRC checked. */
        fun parse(bytes: ByteArray): UpsPatch {
            if (!looksLikeUps(bytes)) throw BpsPatch.Error(BpsPatch.Reason.NOT_BPS)
            if (bytes.size < 4 + 2 + FOOTER) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            if (BpsPatch.crc32(bytes, bytes.size - 4) != u32(bytes, bytes.size - 4)) {
                throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            }
            val end = bytes.size - FOOTER
            val (source, a) = number(bytes, 4, end)
            val (target, b) = number(bytes, a, end)
            return UpsPatch(bytes, source, target, b, u32(bytes, end), u32(bytes, end + 4))
        }

        /** BPS's numbers: 7 bits a byte, the last one's top bit set, each byte past the first adding one more step. */
        private fun number(b: ByteArray, from: Int, end: Int): Pair<Long, Int> {
            var at = from
            var data = 0L
            var shift = 1L
            while (true) {
                if (at >= end) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
                val x = b[at++].toInt() and 0xFF
                data += (x and 0x7F) * shift
                if (x and 0x80 != 0) return data to at
                shift = shift shl 7
                data += shift
                if (shift > (1L shl 56)) throw BpsPatch.Error(BpsPatch.Reason.DAMAGED)
            }
        }

        private fun u32(b: ByteArray, i: Int): Long =
            (b[i].toLong() and 0xFF) or ((b[i + 1].toLong() and 0xFF) shl 8) or
                ((b[i + 2].toLong() and 0xFF) shl 16) or ((b[i + 3].toLong() and 0xFF) shl 24)
    }
}

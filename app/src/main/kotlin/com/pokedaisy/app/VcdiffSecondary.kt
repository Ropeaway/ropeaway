package com.pokedaisy.app

import org.tukaani.xz.LZMA2InputStream
import java.io.IOException
import java.io.InputStream
import java.util.zip.CRC32

/**
 * xdelta3's secondary compression, which packs a VCDIFF window's sections ([VcdiffPatch]): each packed section is its
 * unpacked size (an RFC 3284 integer) and then the packed bytes.
 * - LZMA (xdelta3 -S lzma, its default): one .xz stream for each kind of section (data, instructions, addresses),
 *   LZMA2 alone, flushed at the end of every section and never finished, so it runs on from window to window and a
 *   section can only be unpacked after the ones before it. The LZMA2 decoder is XZ for Java's.
 * - DJW (xdelta3 -S djw): its own multi-table Huffman code, each section on its own. The decoder follows xdelta3's
 *   xdelta3-djw.h by Joshua MacDonald (Apache License 2.0).
 * FGK, xdelta3's third, is refused when the patch is read. The desktop's `linux/vcdiff_secondary.c` is the same.
 *
 * One kind of section's decoder for the whole patch: [id] is xdelta3's ([DJW] or [LZMA]), [total] all it will unpack
 * (the most an LZMA dictionary needs).
 */
internal class VcdiffUnpacker(private val id: Int, private val total: Long) {
    private val input = SectionInput()
    private var lzma: LZMA2InputStream? = null

    /** [b] from [start] to [end] (a section after its size) unpacked into exactly [outLen] bytes of [out], using every
     * byte. Throws [BpsPatch.Error]: DAMAGED when it doesn't, COMPRESSED for an .xz stream with another filter than
     * LZMA2 (not one xdelta3 writes). */
    fun unpack(b: ByteArray, start: Int, end: Int, out: ByteArray, outLen: Int) {
        if (id == LZMA) unpackLzma(b, start, end, out, outLen) else unpackDjw(b, start, end, out, outLen)
    }

    // ---- LZMA: an .xz stream (the xz file format 1.0.4) holding one block of LZMA2. ----

    private fun unpackLzma(b: ByteArray, start: Int, end: Int, out: ByteArray, outLen: Int) {
        var at = start
        val dec = lzma ?: run {
            val (dataAt, dict) = xzStart(b, start, end)
            at = dataAt
            LZMA2InputStream(input, dict).also { lzma = it }
        }
        input.set(b, at, end)
        try {
            var done = 0
            while (done < outLen) {
                val n = dec.read(out, done, outLen - done)
                if (n <= 0) throw damaged()
                done += n
            }
        } catch (e: IOException) {
            throw damaged()
        } catch (e: IndexOutOfBoundsException) {
            throw damaged()
        }
        if (input.pos != end) throw damaged()
    }

    /** The stream header and the block header from [start]: where the LZMA2 data starts, and the dictionary size. */
    private fun xzStart(b: ByteArray, start: Int, end: Int): Pair<Int, Int> {
        val len = end - start
        // Stream header: the magic, two flag bytes (the check's type, never reached here: the block never ends), a CRC32.
        if (len < 13 || (0 until 6).any { b[start + it] != XZ_MAGIC[it] } || b[start + 6].toInt() != 0 ||
            (b[start + 7].toInt() and 0xFF) > 0x0F || crc(b, start + 6, 2) != le32(b, start + 8)
        ) throw damaged()
        val h = start + 12
        val hsize = b[h].toInt() and 0xFF
        val hlen = (hsize + 1) * 4
        // 0 would be the index: no block.
        if (hsize == 0 || hlen > end - h || crc(b, h, hlen - 4) != le32(b, h + hlen - 4)) throw damaged()
        val c = XzCursor(b, h + 2, h + hlen - 4)
        val flags = b[h + 1].toInt() and 0xFF
        if (flags and 0x3C != 0) throw damaged()
        if (flags and 3 != 0) throw BpsPatch.Error(BpsPatch.Reason.COMPRESSED) // more than one filter
        if (flags and 0x40 != 0) c.int()
        if (flags and 0x80 != 0) c.int()
        val id = c.int()
        val propLen = c.int()
        if (id != 0x21L || propLen != 1L) throw BpsPatch.Error(BpsPatch.Reason.COMPRESSED) // not LZMA2
        var prop = c.byte()
        if (prop > 40) throw damaged()
        while (c.at < c.end) if (c.byte() != 0) throw damaged()
        // The dictionary never needs more room than all the stream unpacks (xdelta3 -9 asks for 64 MB, three times over).
        var need = 0
        while (need < 40 && dictSize(need) < total) need++
        if (need < prop) prop = need
        val dict = if (prop == 40) Long.MAX_VALUE else dictSize(prop)
        return Pair(h + hlen, dict.coerceIn(4096L, (Int.MAX_VALUE and 15.inv()).toLong()).toInt())
    }

    /** xz's integers: 7 bits a byte, least significant first, the top bit set on all but the last. */
    private class XzCursor(val b: ByteArray, var at: Int, val end: Int) {
        fun byte(): Int {
            if (at >= end) throw damaged()
            return b[at++].toInt() and 0xFF
        }

        fun int(): Long {
            var x = 0L
            for (i in 0 until 9) {
                val c = byte()
                x = x or ((c and 0x7F).toLong() shl (7 * i))
                if (c and 0x80 == 0) {
                    if (i != 0 && c == 0) throw damaged() // no padding zero bytes
                    return x
                }
            }
            throw damaged()
        }
    }

    /** What the LZMA2 decoder reads: the current section, and nothing past it. */
    private class SectionInput : InputStream() {
        private var b = ByteArray(0)
        var pos = 0
        private var end = 0

        fun set(bytes: ByteArray, from: Int, to: Int) {
            b = bytes
            pos = from
            end = to
        }

        override fun read(): Int = if (pos < end) b[pos++].toInt() and 0xFF else -1

        override fun read(buf: ByteArray, off: Int, len: Int): Int {
            if (len == 0) return 0
            if (pos >= end) return -1
            val n = minOf(len, end - pos)
            System.arraycopy(b, pos, buf, off, n)
            pos += n
            return n
        }
    }

    // ---- DJW: Huffman codes over byte values, one table for each group of sectors, the code lengths themselves
    // move-to-front and run-length (1/2) coded. ----

    /** Bits, least significant first in each byte; a value's bits most significant first. */
    private class Bits(val b: ByteArray, var at: Int, val end: Int) {
        private var cur = 0
        private var mask = 0x100

        fun bit(): Int {
            if (mask == 0x100) {
                if (at >= end) throw damaged()
                cur = b[at++].toInt() and 0xFF
                mask = 1
            }
            val r = if (cur and mask != 0) 1 else 0
            mask = mask shl 1
            return r
        }

        fun bits(n: Int): Int {
            var x = 0
            repeat(n) { x = (x shl 1) or bit() }
            return x
        }
    }

    /** A canonical prefix code's decoder (zlib's inftrees, after Hirschberg and LeLewer), from [asize] code lengths in
     * [clen] at [off], none over [absMax]. */
    private class Huff(clen: IntArray, off: Int, asize: Int, absMax: Int) {
        private val inorder = IntArray(256) // the symbols, by code
        private val base = LongArray(DJW_TOTAL_CODES)
        private val limit = LongArray(DJW_TOTAL_CODES)
        private var min = absMax + 1
        private var max = 0
        private val count: Int

        init {
            val nr = IntArray(DJW_TOTAL_CODES)
            for (i in 0 until asize) nr[clen[off + i]]++
            count = asize - nr[0]
            if (count > 0) {
                min = 1
                while (nr[min] == 0) min++
                max = absMax
                while (nr[max] == 0) max--
                val next = LongArray(DJW_TOTAL_CODES)
                limit[min] = nr[min] - 1L
                for (i in min + 1..max) {
                    val last = (limit[i - 1] + 1) shl 1
                    next[i] = next[i - 1] + nr[i - 1]
                    limit[i] = last + nr[i] - 1
                    base[i] = last - next[i]
                }
                for (i in 0 until asize) {
                    val l = clen[off + i]
                    if (l != 0) inorder[(next[l]++).toInt()] = i
                }
            }
        }

        fun symbol(bits: Bits): Int {
            var code = 0L
            for (n in 1..max) {
                code = (code shl 1) or bits.bit().toLong()
                if (n >= min && code <= limit[n]) {
                    if (code < base[n] || code - base[n] >= count) throw damaged()
                    return inorder[(code - base[n]).toInt()]
                }
            }
            throw damaged()
        }
    }

    /** [elts] values through the move-to-front list [mtf], runs of its first as RUN_0 / RUN_1 digits. With [skip], a
     * value whose one [skip] before is 0 is 0 and takes no code (a later group's code lengths: the same symbols are
     * unused). */
    private fun decode12(bits: Bits, h: Huff, mtf: IntArray, elts: Int, skip: Int, values: IntArray) {
        var n = 0
        var rep = 0L
        var next = 0
        var s = 0
        while (n < elts) {
            if (skip != 0 && n >= skip && values[n - skip] == 0) {
                values[n++] = 0
            } else if (rep != 0L) {
                values[n++] = mtf[0]
                rep--
            } else if (next != 0) {
                val v = mtf[next]
                System.arraycopy(mtf, 0, mtf, 1, next)
                mtf[0] = v
                values[n++] = v
                next = 0
            } else {
                val sym = h.symbol(bits)
                if (sym <= RUN_1) {
                    rep = (sym + 1).toLong() shl s++
                    if (rep > elts - n) throw damaged()
                } else {
                    next = sym - 1
                    s = 0
                }
            }
        }
        if (rep != 0L) throw damaged()
    }

    private fun unpackDjw(b: ByteArray, start: Int, end: Int, out: ByteArray, outLen: Int) {
        if (outLen == 0) throw damaged()
        val bits = Bits(b, start, end)
        val groups = bits.bits(3) + 1
        val sectorSize = if (groups > 1) (bits.bits(5) + 1) * 5 else outLen
        val sectors = 1 + (outLen - 1) / sectorSize
        // The code lengths' own code: how many past the first 7, then 4 bits each.
        val count = bits.bits(4) + 7
        val clclen = IntArray(DJW_TOTAL_CODES)
        for (i in 0 until count) clclen[i] = bits.bits(4)
        val cl = Huff(clclen, 0, DJW_TOTAL_CODES, DJW_MAX_CLCLEN)
        // Each group's code lengths, in xdelta3's move-to-front order (the commonest lengths first).
        val clmtf = intArrayOf(0, 4, 5, 6, 7, 8, 9, 10, 3, 11, 2, 12, 13, 1, 14, 15, 16, 17, 18, 19, 20, 0)
        val clen = IntArray(256 * groups)
        decode12(bits, cl, clmtf, 256 * groups, 256, clen)
        val tables = Array(groups) { Huff(clen, 256 * it, 256, DJW_MAX_CODELEN) }
        // Which group codes each sector.
        val selected = IntArray(sectors)
        if (groups > 1) {
            val selclen = IntArray(groups + 1) { bits.bits(3) }
            val selmtf = IntArray(groups + 2) { if (it <= groups) it else 0 }
            decode12(bits, Huff(selclen, 0, groups + 1, DJW_MAX_GBCLEN), selmtf, sectors, 0, selected)
        }
        var o = 0
        for (c in 0 until sectors) {
            if (selected[c] >= groups) throw damaged()
            val h = tables[selected[c]]
            repeat(minOf(sectorSize, outLen - o)) { out[o++] = h.symbol(bits).toByte() }
        }
        if (bits.at != end) throw damaged() // every byte used, as xdelta3 checks
    }

    companion object {
        /** xdelta3's IDs (VCD_DJW_ID, VCD_LZMA_ID), the byte after the header's indicator. */
        const val DJW = 1
        const val LZMA = 2

        private const val DJW_MAX_CODELEN = 20
        private const val DJW_TOTAL_CODES = DJW_MAX_CODELEN + 2
        private const val DJW_MAX_CLCLEN = 15
        private const val DJW_MAX_GBCLEN = 7
        private const val RUN_1 = 1
        private val XZ_MAGIC = byteArrayOf(0xFD.toByte(), '7'.code.toByte(), 'z'.code.toByte(), 'X'.code.toByte(), 'Z'.code.toByte(), 0)

        private fun damaged() = BpsPatch.Error(BpsPatch.Reason.DAMAGED)

        /** LZMA2's dictionary size for a property byte below 40. */
        private fun dictSize(prop: Int) = (2L or (prop and 1).toLong()) shl (prop / 2 + 11)

        private fun le32(b: ByteArray, at: Int): Long =
            (0 until 4).fold(0L) { x, i -> x or ((b[at + i].toLong() and 0xFF) shl (8 * i)) }

        private fun crc(b: ByteArray, at: Int, len: Int) = CRC32().apply { update(b, at, len) }.value
    }
}

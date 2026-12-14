package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Test

/** Epsilon Emerald's packed bag on Android, read as the desktop reads it: 6-byte pockets, a bit per TM, and each
 * pocket keeping only its own items. */
class EpsilonPackedBagTest {
    private class Ram(private val base: Long, val bytes: ByteArray) : MemoryReader {
        override fun readCoreMemory(addr: Long, size: Int): ByteArray {
            val off = (addr - base).toInt()
            if (off < 0 || off + size > bytes.size) throw TelemetryDecodeException("out of range")
            return bytes.copyOfRange(off, off + size)
        }

        fun u16(addr: Long, v: Int) {
            val off = (addr - base).toInt()
            bytes[off] = (v and 0xFF).toByte()
            bytes[off + 1] = (v shr 8).toByte()
        }

        fun u32(addr: Long, v: Long) {
            u16(addr, (v and 0xFFFF).toInt())
            u16(addr + 2, (v shr 16).toInt())
        }
    }

    @Test
    fun `the packed bag reads each pocket's own items and the TM bits`() {
        val cfg = NATIVE_EPSILON_EMERALD_V1_0_6
        val ram = Ram(0x02000000L, ByteArray(0x40000))
        val items = 0x02030000L
        val balls = 0x02030100L
        val tms = 0x02030200L
        listOf(items to 72, balls to 16, tms to 118).forEachIndexed { p, (slots, capacity) ->
            ram.u32(cfg.bagPockets + p * 6L, slots)
            ram.u16(cfg.bagPockets + p * 6L + 4, capacity)
        }
        ram.u16(items, 13); ram.u16(items + 2, 5 xor 0x1234) // an Items-pocket item
        ram.u16(items + 4, 1); ram.u16(items + 6, 9 xor 0x1234) // a ball left in the shared slots: not this pocket's
        ram.u16(balls, 4); ram.u16(balls + 2, 3 xor 0x1234)
        ram.bytes[(tms - 0x02000000L).toInt()] = 0x05 // the first and third machines

        val bag = readPackedBag(ram, cfg, 0x1234)

        assertEquals(
            listOf(
                Item(13, 5, POCKET_ITEMS),
                Item(4, 3, POCKET_POKE_BALLS),
                Item(TM_ITEMS_EPSILON_EMERALD[0], 1, POCKET_TM_HM),
                Item(TM_ITEMS_EPSILON_EMERALD[2], 1, POCKET_TM_HM),
            ),
            bag,
        )
    }
}

package com.pokedaisy.app.companion.data

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** An expansion game's DEX has no entry tables: the check a desktop hack's or data pack's config goes through
 * (Poller's withCheckedTables) reads BULBASAUR's gSpeciesInfo record instead, so the tab isn't dropped. */
class ExpansionDexProbeTest {
    private class Rom(private val base: Long, private val bytes: ByteArray) : MemoryReader {
        override fun readCoreMemory(addr: Long, size: Int): ByteArray {
            val off = (addr - base).toInt()
            if (off < 0 || off + size > bytes.size) throw TelemetryDecodeException("out of range")
            return bytes.copyOfRange(off, off + size)
        }
    }

    private fun speciesInfo(nat: Int, height: Int, weight: Int): Rom {
        val x = POKEDEX_HNS_LEGENDS_M9_17F.expansion!!
        val b = ByteArray(x.stride * 2)
        val at = x.stride + x.natDexOff
        listOf(nat, height, weight).forEachIndexed { i, v ->
            b[at + 2 * i] = (v and 0xFF).toByte()
            b[at + 2 * i + 1] = (v shr 8).toByte()
        }
        return Rom(POKEDEX_HNS_LEGENDS_M9_17F.speciesInfo, b)
    }

    @Test
    fun `an expansion dex is checked by its gSpeciesInfo`() {
        assertTrue(pokedexMatchesRom(speciesInfo(1, 7, 69), POKEDEX_HNS_LEGENDS_M9_17F))
    }

    @Test
    fun `another ROM's gSpeciesInfo isn't taken`() {
        assertFalse(pokedexMatchesRom(speciesInfo(1, 7, 70), POKEDEX_HNS_LEGENDS_M9_17F))
        assertFalse(pokedexMatchesRom(speciesInfo(2, 7, 69), POKEDEX_HNS_LEGENDS_M9_17F))
    }
}

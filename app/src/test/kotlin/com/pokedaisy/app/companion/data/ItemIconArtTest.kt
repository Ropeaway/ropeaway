package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class ItemIconArtTest {
    /** BIOS LZ77 made of literals only. */
    private fun lz(data: ByteArray): ByteArray {
        val out = java.io.ByteArrayOutputStream()
        out.write(0x10); out.write(data.size and 0xFF); out.write(data.size shr 8 and 0xFF); out.write(data.size shr 16)
        data.toList().chunked(8).forEach { group -> out.write(0); group.forEach { out.write(it.toInt()) } }
        return out.toByteArray()
    }

    private fun put32(rom: ByteArray, at: Int, v: Long) { for (i in 0 until 4) rom[at + i] = (v shr (8 * i)).toByte() }

    /** A fake Emerald: its header, and every item pointing at one icon whose top-left pixel is colour 1 (pure red). */
    private fun emerald(code: String = "BPEE"): ByteArray {
        val table = NATIVE_EMERALD_RETAIL.itemIconTable
        val rom = ByteArray((table - 0x08000000L).toInt() + 400 * 8 + 0x1000)
        code.toByteArray().copyInto(rom, 0xAC)
        val tiles = ByteArray(9 * 32).also { it[0] = 0x01 }
        val pal = ByteArray(32).also { it[2] = 0x1F }   // colour 1 = BGR555 red
        val tilesAt = (table - 0x08000000L).toInt() + 400 * 8
        val tilesLz = lz(tiles)
        tilesLz.copyInto(rom, tilesAt)
        val palAt = tilesAt + tilesLz.size + 4
        lz(pal).copyInto(rom, palAt)
        for (id in 0..ItemIconArt.SHARED_ITEMS) {
            val e = (table - 0x08000000L).toInt() + id * 8
            put32(rom, e, 0x08000000L + tilesAt)
            put32(rom, e + 4, 0x08000000L + palAt)
        }
        return rom
    }

    @Test fun rubyAndSapphireBorrowIcons() {
        assertTrue(ItemIconArt.needsBorrowed("AXVE"))
        assertTrue(ItemIconArt.needsBorrowed("AXPD"))
        assertFalse(ItemIconArt.needsBorrowed("BPEE"))
        assertFalse(ItemIconArt.needsBorrowed(null))
    }

    @Test fun composesEverySharedItemFromAKnownRom() {
        val images = ItemIconArt.compose(emerald())
        assertEquals(ItemIconArt.SHARED_ITEMS, images.size)
        val ball = images.getValue("items/4.png")
        assertEquals(24, ball.width)
        assertEquals(0xFFFF0000.toInt(), ball.argb[0])
        assertEquals(0, ball.argb[1])   // colour 0 stays clear
    }

    @Test fun unknownRomGivesNothing() {
        assertTrue(ItemIconArt.compose(emerald(code = "AXVE")).isEmpty())
        assertTrue(ItemIconArt.compose(ByteArray(0x200)).isEmpty())
    }

    @Test fun writesFilesOnceIntoTheArtFolder() {
        val dir = java.nio.file.Files.createTempDirectory("item-icons").toFile()
        try {
            assertFalse(ItemIconArt.present(dir))
            assertEquals(ItemIconArt.SHARED_ITEMS, ItemIconArt.extractTo(emerald(), dir))
            assertTrue(ItemIconArt.present(dir))
            assertEquals(0, ItemIconArt.extractTo(emerald(), dir))
        } finally {
            dir.deleteRecursively()
        }
    }
}

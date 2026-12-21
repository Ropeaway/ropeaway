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

    @Test fun aTableWithAMissingIconGivesNothing() {
        val rom = emerald()
        put32(rom, (NATIVE_EMERALD_RETAIL.itemIconTable - 0x08000000L).toInt() + 200 * 8, 0L)   // item 200 points nowhere
        assertTrue(ItemIconArt.compose(rom).isEmpty())
    }

    @Test fun retailCartsAreTriedFirst() {
        val hack = java.io.File("Generation 3 Evolved.gba")   // listed first, 32 MiB, its table moved
        val redrawn = java.io.File("Aesthetic Red.gba")
        val ashGray = java.io.File("Ash Gray.gba")            // 16 MiB, not retail
        val emerald = java.io.File("Emerald.gba")
        val sizes = mapOf(hack to (32L shl 20), redrawn to (32L shl 20), ashGray to (16L shl 20), emerald to (16L shl 20))
        val crcs = mapOf(ashGray to 0x63478921L, emerald to 0x1F1C08FBL)
        assertEquals(listOf(emerald, ashGray, hack, redrawn),
            ItemIconArt.donorOrder(listOf(hack, redrawn, ashGray, emerald), { sizes.getValue(it) }, { crcs[it] }))
        assertTrue(ItemIconArt.isRetail("1f1c08fb"))
        assertFalse(ItemIconArt.isRetail("63478921"))
    }

    @Test fun aBlankedTableBorrowsToo() {
        val dir = java.nio.file.Files.createTempDirectory("item-icons").toFile()
        try {
            // Crown: FireRed's header, every item pointing at one 32-byte picture.
            val table = (NATIVE_FIRERED_REV0.itemIconTable - 0x08000000L).toInt()
            val rom = ByteArray(table + 400 * 8 + 0x100)
            "BPRE".toByteArray().copyInto(rom, 0xAC)
            val blankAt = table + 400 * 8
            lz(ByteArray(32)).copyInto(rom, blankAt)
            for (id in 0 until 400) { put32(rom, table + id * 8, 0x08000000L + blankAt); put32(rom, table + id * 8 + 4, 0x08000000L + blankAt) }
            val crown = java.io.File(dir, "crown.gba").also { it.writeBytes(rom) }
            assertTrue(ItemIconArt.blanked(crown))
            assertTrue(ItemIconArt.needsBorrowed("BPRE", crown))
            assertTrue(ItemIconArt.compose(rom).isEmpty())
            // The fake Emerald points every item at one whole icon: not blanked.
            val emerald = java.io.File(dir, "emerald.gba").also { it.writeBytes(emerald()) }
            assertFalse(ItemIconArt.blanked(emerald))
            assertFalse(ItemIconArt.needsBorrowed("BPEE", emerald))
        } finally {
            dir.deleteRecursively()
        }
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

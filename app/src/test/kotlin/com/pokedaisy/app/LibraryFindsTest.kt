package com.pokedaisy.app

import com.pokedaisy.app.n3ds.N3dsCart
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

/** The 3DS carts the library can't play are listed with why ([RomFolder.Skip]), and the scan cache checks the ones an
 * older version turned away again once. Header-only fakes: never a real cart. */
class LibraryFindsTest {
    @get:Rule val tmp = TemporaryFolder()

    /** A header-only 3DS cart: NCSD with [titleId], its first NCCH at 0x4000 with [product] as its product code. */
    private fun cart(name: String, titleId: Long, decrypted: Boolean = true, product: String = ""): File {
        val b = ByteArray(0x4200)
        "NCSD".toByteArray().copyInto(b, 0x100)
        for (i in 0 until 8) b[0x108 + i] = (titleId ushr (8 * i)).toByte()
        b[0x120] = 0x20
        "NCCH".toByteArray().copyInto(b, 0x4000 + 0x100)
        product.toByteArray().copyInto(b, 0x4000 + 0x150)
        if (decrypted) b[0x4000 + 0x18F] = 0x04
        return File(tmp.root, name).apply { writeBytes(b) }
    }

    private val OTHER_GAME = 0x0004000000030800L

    @Test fun theHeaderSaysTheRegionAndTheGame() {
        val h = N3dsCart.header(cart("eu.3ds", OTHER_GAME, product = "CTR-P-EKJP"))!!
        assertEquals("CTR-P-EKJP", h.productCode)
        assertEquals("EKJP", N3dsCart.gameCode(h.productCode))
        assertEquals("Europe", N3dsCart.regionName("EKJP"))
        assertEquals("Japan", N3dsCart.regionName("BNEJ"))
        assertEquals("US", N3dsCart.regionName("AXYE"))
        assertNull(N3dsCart.regionName("EKJA"))
        assertEquals("Pokémon X", N3dsCart.gameOf("EKJP"))
        assertNull(N3dsCart.gameOf("QQQE"))
        assertNull(N3dsCart.gameCode(""))
    }

    @Test fun aCartsOwnVerdictIsTheSameOnEveryDevice() {
        assertEquals("G", RomFolder.n3dsVerdict(cart("x.3ds", N3dsCart.POKEMON_X_USA)))
        assertEquals("E", RomFolder.n3dsVerdict(cart("enc.cci", N3dsCart.POKEMON_X_USA, decrypted = false)))
        assertEquals("XEKJP", RomFolder.n3dsVerdict(cart("eu.cci", OTHER_GAME, product = "CTR-P-EKJP")))
        assertEquals("X", RomFolder.n3dsVerdict(File(tmp.root, "junk.3ds").apply { writeBytes(ByteArray(0x400)) }))
    }

    @Test fun whyACartDoesntPlayHere() {
        // A cart it plays: on Android 10+ with the player in, nothing in the way.
        assertNull(RomFolder.skipOf("G", inApk = true, sdk = 34))
        assertEquals(RomFolder.Skip.NO_PLAYER, RomFolder.skipOf("G", inApk = false, sdk = 34)?.why)
        assertEquals(RomFolder.Skip.OLD_ANDROID, RomFolder.skipOf("G", inApk = true, sdk = 28)?.why)
        // NATIVE 3DS plays its carts without Azahar or Android 10.
        assertNull(RomFolder.skipOf("G", inApk = false, sdk = 28, nativePlays = true))
        // Encrypted: still listed and started, so the 3DS player can say why it stops.
        assertEquals(RomFolder.Skip.ENCRYPTED, RomFolder.skipOf("E", inApk = true, sdk = 34)?.why)
        // Not one of its games, wherever it runs: the region and the game when the header has them.
        val eu = RomFolder.skipOf("XEKJP", inApk = true, sdk = 34)!!
        assertEquals(RomFolder.Skip.NOT_PLAYED, eu.why)
        assertEquals("Europe", eu.region)
        assertEquals("Pokémon X", eu.game)
        val bare = RomFolder.skipOf("X", inApk = true, sdk = 34)!!
        assertEquals(RomFolder.Skip.NOT_PLAYED, bare.why)
        assertNull(bare.region)
        assertEquals(RomFolder.Skip.IN_ARCHIVE, RomFolder.skipOf("Z", inApk = true, sdk = 34)?.why)
    }

    @Test fun aZippedCartIsListedToSayUnzipIt() {
        val zip = File(tmp.root, "game.zip")
        ZipOutputStream(zip.outputStream()).use { z ->
            z.putNextEntry(ZipEntry("Game/game.cci")); z.write(ByteArray(0x400)); z.closeEntry()
        }
        assertTrue(RomArchive.hasN3dsCart(zip))
        val e = RomFolder.entryOf(zip.length(), zip.lastModified(), zip)
        assertEquals("Z", e.n3ds)
        assertTrue(e.listed)
        val other = File(tmp.root, "music.zip")
        ZipOutputStream(other.outputStream()).use { z -> z.putNextEntry(ZipEntry("song.ogg")); z.write(1); z.closeEntry() }
        assertFalse(RomFolder.entryOf(other.length(), other.lastModified(), other).listed)
    }

    @Test fun anOldCacheChecksItsCartsAndArchivesAgainOnce() {
        val f = File(tmp.root, "rom-folder-scan.tsv")
        // An older version's cache: no #n3ds line; a cart it didn't list, one it did, a zip and a GBA ROM it turned away.
        f.writeText(
            RomFolder.SUPPORTED + "\n" +
                "/roms/eu.cci\t100\t1\tN\n" +
                "/roms/x.3ds\t100\t1\tG\n" +
                "/roms/game.zip\t100\t1\tN\n" +
                "/roms/other.gba\t100\t1\tN\n",
        )
        val old = RomFolder.load(f)
        assertTrue(old.getValue("/roms/eu.cci").legacy)
        assertTrue(old.getValue("/roms/x.3ds").legacy)
        assertTrue(old.getValue("/roms/game.zip").legacy)
        assertFalse(old.getValue("/roms/other.gba").legacy)
        // Once written again (with the #n3ds line), its answers stand.
        RomFolder.save(
            f,
            mapOf(
                "/roms/eu.cci" to RomFolder.Entry(100, 1, false, n3ds = "XEKJP"),
                "/roms/game.zip" to RomFolder.Entry(100, 1, false, n3ds = "Z"),
                "/roms/Fan Game" to RomFolder.Entry(0, 1, false, fan = true),
            ),
        )
        assertTrue(f.readText().contains(RomFolder.N3DS_KNOWN))
        val now = RomFolder.load(f)
        assertFalse(now.getValue("/roms/eu.cci").legacy)
        assertEquals("XEKJP", now.getValue("/roms/eu.cci").n3ds)
        assertFalse(now.getValue("/roms/game.zip").legacy)
        assertTrue(now.getValue("/roms/Fan Game").fan)
        assertTrue(now.values.all { it.listed })
    }
}

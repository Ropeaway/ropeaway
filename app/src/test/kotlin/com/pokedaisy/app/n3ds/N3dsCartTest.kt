package com.pokedaisy.app.n3ds

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** A 3DS cart is known from its header alone (two 512-byte reads, never the gigabytes behind them). */
class N3dsCartTest {
    @get:Rule val tmp = TemporaryFolder()

    /** An NCSD header for [titleId] whose first partition (at 0x4000) is an NCCH, decrypted or not. */
    private fun cart(titleId: Long, decrypted: Boolean, name: String = "game.3ds"): File {
        val b = ByteArray(0x4200)
        "NCSD".toByteArray().copyInto(b, 0x100)
        for (i in 0 until 8) b[0x108 + i] = (titleId ushr (8 * i)).toByte()
        b[0x120] = 0x20 // partition 0 at 0x20 * 0x200 = 0x4000
        "NCCH".toByteArray().copyInto(b, 0x4000 + 0x100)
        if (decrypted) b[0x4000 + 0x18F] = 0x04
        return File(tmp.root, name).apply { writeBytes(b) }
    }

    @Test fun readsTheTitleAndWhetherItIsDecrypted() {
        val h = N3dsCart.header(cart(N3dsCart.POKEMON_X_USA, decrypted = true))!!
        assertEquals(N3dsCart.POKEMON_X_USA, h.titleId)
        assertTrue(h.decrypted)
        assertFalse(N3dsCart.header(cart(N3dsCart.POKEMON_X_USA, decrypted = false, name = "enc.3ds"))!!.decrypted)
    }

    @Test fun playsOnlyKnownDecryptedCarts() {
        assertTrue(N3dsCart.playable(cart(N3dsCart.POKEMON_X_USA, decrypted = true)))
        assertFalse(N3dsCart.playable(cart(N3dsCart.POKEMON_X_USA, decrypted = false, name = "enc.cci")))
        assertFalse(N3dsCart.playable(cart(0x0004000000012300L, decrypted = true, name = "other.3ds")))
        assertEquals("Pokémon X", N3dsCart.title(N3dsCart.POKEMON_X_USA))
    }

    @Test fun anythingElseIsNoCart() {
        val gba = File(tmp.root, "game.gba").apply { writeBytes(ByteArray(0x1000)) }
        assertNull(N3dsCart.header(gba))
        assertFalse(N3dsCart.isCartName(gba))
        val short = File(tmp.root, "short.3ds").apply { writeBytes(ByteArray(0x80)) }
        assertNull(N3dsCart.header(short))
        // A header whose partition points past the file's end.
        val cut = cart(N3dsCart.POKEMON_X_USA, decrypted = true, name = "cut.3ds").apply { writeBytes(readBytes().copyOf(0x300)) }
        assertNull(N3dsCart.header(cut))
    }

    @Test fun everyMainSeriesGameHandsItsSaveOver() {
        listOf(N3dsCart.POKEMON_X_USA, N3dsCart.POKEMON_Y_USA).forEach { assertEquals(0x65600, N3dsCart.mainSize(it)) }
        assertTrue(N3dsSaves.handedOver(N3dsCart.POKEMON_X_USA))
        assertFalse(N3dsSaves.handedOver(N3dsCart.PMD_GATES_USA))
    }
}

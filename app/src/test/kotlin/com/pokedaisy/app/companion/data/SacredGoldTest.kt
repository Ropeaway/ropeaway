package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/**
 * Sacred Gold / Storm Silver (SacredGold): told apart from retail HeartGold / SoulSilver by their cart's layout, and
 * their tables read from a made-up cart ([NdsTestCart]: no game's bytes) the way the real one keeps them.
 */
class SacredGoldTest {
    private val dir = kotlin.io.path.createTempDirectory("sacred-gold").toFile()

    @After
    fun reset() {
        sacredGold = false
        SacredGold.data = null
        activeGame = GameKind.FIRERED
        dir.deleteRecursively()
    }

    /** Drayano's header: the retail code, rev 0, the ARM9 packed to 0xBA148, the name table at 0xE6A00. */
    private fun layout(code: String, rev: Int = 0, arm9Size: Int = 0xBA148, fnt: Int = 0xE6A00) =
        NdsTestCart(code, rev, arm9SizeField = arm9Size, fntOffset = fnt).write(dir, "$code-$rev-$arm9Size-$fnt.nds")

    @Test
    fun `the check - Drayano's layout under either retail header, nothing else`() {
        assertTrue(SacredGold.matches(layout("IPKE")))
        assertTrue(SacredGold.matches(layout("IPGE")))
        assertFalse(SacredGold.matches(layout("IPKE", rev = 1)))
        assertFalse(SacredGold.matches(layout("CPUE")))
        assertFalse(SacredGold.matches(layout("IPKE", arm9Size = 0xBA314)))        // retail HeartGold's ARM9
        assertFalse(SacredGold.matches(layout("IPGE", arm9Size = 0xBA318)))        // retail SoulSilver's
        assertFalse(SacredGold.matches(layout("IPKE", fnt = 0x31EC00)))            // retail's name table
        assertFalse(SacredGold.matches(File(dir, "missing.nds")))
    }

    /** A cart with two species, a few moves, map 3's encounter bank 1 (walking 20, surfing 5) and map 7's bank 2. */
    private fun cart(code: String): File {
        val personal = List(4) { id -> ByteArray(44).also { if (id == 1) { it[6] = 12; it[7] = 3 }; if (id == 2) { it[6] = 10; it[7] = 10 } } }
        val moves = List(35) { id ->
            ByteArray(16).also {
                if (id == 33) { it[2] = 0; it[3] = 40; it[4] = 0 }                   // physical, 40, Normal
                if (id == 34) { it[2] = 1; it[3] = 85; it[4] = 13 }                  // special, 85, Electric
            }
        }
        val arm9 = ByteArray(SacredGold.MAP_HEADERS_ARM9 + SacredGold.MAP_HEADER_COUNT * 24)
        for (m in 0 until SacredGold.MAP_HEADER_COUNT) arm9[SacredGold.MAP_HEADERS_ARM9 + m * 24] = 0xFF.toByte()
        arm9[SacredGold.MAP_HEADERS_ARM9 + 3 * 24] = 1
        arm9[SacredGold.MAP_HEADERS_ARM9 + 7 * 24] = 2
        val sets = listOf(ByteArray(196), ByteArray(196).also { it[0] = 20; it[1] = 5 }, ByteArray(196).also { it[0] = 10 })
        val encounters = if (code == SacredGold.CODE_STORM_SILVER) SacredGold.ENCOUNTERS_SS else SacredGold.ENCOUNTERS_HG
        return NdsTestCart(code, arm9 = arm9, files = mapOf(
            "/a/0/0/2" to NdsTestCart.narc(personal),
            "/a/0/1/1" to NdsTestCart.narc(moves),
            encounters to NdsTestCart.narc(sets),
        )).write(dir, "$code.nds")
    }

    @Test
    fun `the tables - types, moves, categories and the maps' rates from the cart`() {
        for (code in listOf(SacredGold.CODE_SACRED_GOLD, SacredGold.CODE_STORM_SILVER)) {
            val data = NdsArt.readSacredGold(cart(code))!!
            assertEquals(code, SpeciesTypes(12, 3), data.speciesTypes[1])
            assertEquals(code, SpeciesTypes(10, 10), data.speciesTypes[2])
            // No names in this cart's text: retail's names, the cart's types and powers.
            assertEquals(code, MoveInfo(moveDataPlatinum.getValue(34).name, 13, 85), data.moveData[34])
            assertEquals(code, 40, data.moveData.getValue(33).power)
            assertEquals(code, 1, data.moveCategories[34])
            assertEquals(code, 0, data.moveCategories[33])
            assertArrayEquals(code, intArrayOf(3, 20, 5, 7, 10, 0), data.wildRates)
        }
    }

    @Test
    fun `while it runs - the companion takes its tables and hides retail's guide`() {
        val data = NdsArt.readSacredGold(cart(SacredGold.CODE_SACRED_GOLD))!!
        activeGame = GameKind.HEARTGOLD
        assertEquals(GuideId.HEARTGOLD, guideId(GameKind.HEARTGOLD, null))
        SacredGold.data = data
        sacredGold = true
        assertEquals(SpeciesTypes(12, 3), activeSpeciesTypeData[1])
        assertEquals(13, activeMoveData.getValue(34).type)
        assertEquals(MoveKind.SPECIAL, moveKind(MoveView("", "", 10, 85, id = 34)))
        assertNull(guideId(GameKind.HEARTGOLD, null))
        assertNull(guideId(GameKind.SOULSILVER, null))
        // Retail HeartGold keeps its own.
        sacredGold = false
        assertEquals(speciesTypesPlatinum[1], activeSpeciesTypeData[1])
        assertEquals(GuideId.SOULSILVER, guideId(GameKind.SOULSILVER, null))
    }
}

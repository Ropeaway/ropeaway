package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test
import java.io.File

/**
 * The Black / White hacks on the retail header ([Gen5Hack]): Redux, Moon Black 2 and Blaze Black / Volt White, told
 * apart by their carts and read from made-up ones ([NdsTestCart]: no game's bytes) laid out as theirs are.
 */
class Gen5HackTest {
    private val dir = kotlin.io.path.createTempDirectory("gen5-hack").toFile()

    @After
    fun reset() {
        gen5Hack = false
        Gen5Hack.data = null
        activeGame = GameKind.FIRERED
        dir.deleteRecursively()
    }

    private var n = 0
    private fun write(cart: NdsTestCart): File = cart.write(dir, "cart${n++}.nds")

    /** The Redux layout: 168 overlays, the table at 0x9EE00, overlay 167 at [ram]; its chart Fairy (17) on Dragon (15) 2x,
     * Dragon on Fairy 0x. */
    private fun redux(code: String, ram: Int, files: Map<String, ByteArray> = emptyMap()): File {
        val chart = ByteArray(18 * 18) { 4 }.also { it[17 * 18 + 15] = 8; it[15 * 18 + 17] = 0 }
        return write(NdsTestCart(code, files = files, overlays = List(168) { if (it == 167) chart else ByteArray(4) },
            overlayTableOffset = 0x9EE00, overlayRam = { if (it == 167) ram else 0x02200000 }))
    }

    @Test
    fun `the checks - each hack by its own cart, retail and other builds by none`() {
        assertEquals(Gen5Hack.Kind.REDUX, Gen5Hack.kindOf(redux("IREO", 0x02199740)))
        assertEquals(Gen5Hack.Kind.REDUX, Gen5Hack.kindOf(redux("IRDO", 0x02199780)))
        assertNull(Gen5Hack.kindOf(redux("IREO", 0x021998C0)))                     // retail Black 2's overlay 167
        assertNull(Gen5Hack.kindOf(redux("IRDO", 0x02199740)))                     // Black 2's under White 2's code
        assertEquals(Gen5Hack.Kind.MOON_BLACK2, Gen5Hack.kindOf(write(NdsTestCart("IREO", arm9SizeField = 0x73540,
            header = { NdsTestCart.le32(0x7A200).copyInto(it, 0x30) }))))
        assertNull(Gen5Hack.kindOf(write(NdsTestCart("IREO", arm9SizeField = 0x73540))))   // its ARM7 elsewhere
        assertNull(Gen5Hack.kindOf(write(NdsTestCart("IREO", rev = 1, arm9SizeField = 0x73540,
            header = { NdsTestCart.le32(0x7A200).copyInto(it, 0x30) }))))
        fun titled(code: String) = write(NdsTestCart(code, header = { it[0x09] = ' '.code.toByte(); it[0x0A] = ' '.code.toByte() }))
        assertEquals(Gen5Hack.Kind.UNOVA, Gen5Hack.kindOf(titled("IRBO")))
        assertEquals(Gen5Hack.Kind.UNOVA, Gen5Hack.kindOf(titled("IRAO")))
        assertNull(Gen5Hack.kindOf(titled("IPKE")))
        assertNull(Gen5Hack.kindOf(write(NdsTestCart("IRBO"))))                     // retail's zeros
        assertNull(Gen5Hack.kindOf(File(dir, "missing.nds")))
    }

    /** Species 35 Fairy (17) in the cart, move 10 a special Fairy move of 90, zone 1's wild set 2 (spring 10, winter 20). */
    private fun files(sequel: Boolean): Map<String, ByteArray> {
        val personal = List(650) { id -> ByteArray(44).also { if (id == 35) { it[6] = 17; it[7] = 17 }; if (id == 1) { it[6] = 11; it[7] = 3 } } }
        val moves = List(12) { id -> ByteArray(36).also { if (id == 10) { it[0] = 17; it[2] = 2; it[3] = 90 }; if (id == 11) { it[2] = 0 } } }
        val zones = ByteArray(3 * 48)
        for (z in 0 until 3) NdsTestCart.le16(if (sequel) 0x1FFF else 0xFFFF).copyInto(zones, z * 48 + 0x14)
        NdsTestCart.le16(if (sequel) 0xE002 else 2).copyInto(zones, 1 * 48 + 0x14)   // Black 2 keeps other bits above 12
        val seasons = ByteArray(0xE8 * 4).also { it[0] = 10; it[3 * 0xE8] = 20; it[3 * 0xE8 + 4] = 5 }
        return mapOf(
            "/a/0/1/6" to NdsTestCart.narc(personal),
            "/a/0/2/1" to NdsTestCart.narc(moves),
            "/a/0/1/2" to NdsTestCart.narc(listOf(zones)),
            (if (sequel) "/a/1/2/7" else "/a/1/2/6") to NdsTestCart.narc(listOf(ByteArray(0xE8), ByteArray(0xE8), seasons)),
        )
    }

    @Test
    fun `the Redux tables - Fairy from the cart, its chart, the seasons' rates`() {
        val data = NdsArt.readGen5Hack(redux("IREO", 0x02199740, files(sequel = true)))!!
        assertEquals(Gen5Hack.Kind.REDUX, data.kind)
        assertEquals(SpeciesTypes(9, 9), data.speciesTypes[35])                     // Fairy in "???"'s slot
        assertEquals(SpeciesTypes(12, 3), data.speciesTypes[1])                     // Gen 5's 11 (Grass) is the app's 12
        assertEquals(MoveInfo(moveDataBlack.getValue(10).name, 9, 90), data.moveData[10])
        assertEquals(1, data.moveCategories[10])                                    // Gen 5's special (2) is the app's 1
        assertEquals(2, data.moveCategories[11])                                    // status
        val chart = data.typeChart!!
        assertEquals(200, chart[9 * 100 + 16])                                      // Fairy on Dragon
        assertEquals(0, chart[16 * 100 + 9])                                        // Dragon on Fairy
        assertNull(chart[12 * 100 + 12])                                            // 1x pairs left out
        assertArrayEquals(intArrayOf(1, 10, 0), data.wildRates[0])                  // spring
        assertArrayEquals(intArrayOf(1, 20, 5), data.wildRates[3])                  // winter
    }

    @Test
    fun `Moon Black 2 and Blaze Black - their tables, Gen 5's chart`() {
        val moon = NdsArt.readGen5Hack(write(NdsTestCart("IREO", arm9SizeField = 0x73540, files = files(sequel = true),
            header = { NdsTestCart.le32(0x7A200).copyInto(it, 0x30) })))!!
        assertEquals(Gen5Hack.Kind.MOON_BLACK2, moon.kind)
        assertNull(moon.typeChart)
        assertEquals(SpeciesTypes(12, 3), moon.speciesTypes[1])
        assertArrayEquals(intArrayOf(1, 10, 0), moon.wildRates[0])
        val blaze = NdsArt.readGen5Hack(write(NdsTestCart("IRBO", files = files(sequel = false),
            header = { it[0x09] = ' '.code.toByte(); it[0x0A] = ' '.code.toByte() })))!!
        assertEquals(Gen5Hack.Kind.UNOVA, blaze.kind)
        assertNull(blaze.typeChart)
        assertEquals(90, blaze.moveData.getValue(10).power)
        assertArrayEquals(intArrayOf(1, 20, 5), blaze.wildRates[3])
        // Retail Black 2 isn't read at all.
        assertNull(NdsArt.readGen5Hack(write(NdsTestCart("IREO", files = files(sequel = true)))))
    }

    @Test
    fun `while one runs - the companion takes its tables, and swaps retail's guide for its cart's`() {
        val data = NdsArt.readGen5Hack(redux("IREO", 0x02199740, files(sequel = true)))!!
        activeGame = GameKind.BLACK2
        assertEquals(GuideId.BLACK2, guideId(GameKind.BLACK2, null))
        Gen5Hack.data = data
        gen5Hack = true
        assertEquals(SpeciesTypes(9, 9), activeSpeciesTypeData[35])
        assertEquals(9, activeMoveData.getValue(10).type)
        assertEquals(200, activeTypeEffectiveness[9 * 100 + 16])
        assertEquals("Fairy", activeTypeNames[9])
        assertEquals(MoveKind.SPECIAL, moveKind(MoveView("", "", 10, 90, id = 10)))
        assertEquals(GuideId.BLACK2_HACK, guideId(GameKind.BLACK2, null))        // its cart's (Gen5CartGuideTest)
        assertNull(guideId(GameKind.WHITE, null))
        Gen5Hack.data = Gen5Hack.Data(data.kind, data.speciesTypes, data.moveData, data.moveCategories, data.typeChart, data.wildRates)
        assertNull(guideId(GameKind.BLACK2, null))                                // none read: no guide, never retail's
        Gen5Hack.data = data
        gen5Hack = false
        assertEquals(speciesTypesBlack[35], activeSpeciesTypeData[35])
        assertEquals(GuideId.BLACK2, guideId(GameKind.BLACK2, null))
    }

    @Test
    fun `Gen 5's type 17 is the hacks' Fairy, the app's 9`() {
        assertEquals(9, gen5Type(17))
        assertEquals(10, gen5Type(9))                                               // Fire
        assertEquals(17, gen5Type(16))                                              // Dark
        assertEquals(8, gen5Type(8))                                                // Steel
    }
}

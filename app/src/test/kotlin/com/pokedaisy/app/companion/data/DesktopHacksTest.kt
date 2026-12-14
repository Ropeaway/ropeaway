package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * The desktop's GBA hacks the app takes by their hash ([DESKTOP_HACK_ROMS], made by scripts/gen_gamedata.py from
 * 3ds/core/pd_game.c's KNOWN_ROMS): every entry builds its config and names, runs as a kind the app reads, and never
 * stands in for a build the app already knows by a constant of its own.
 */
class DesktopHacksTest {
    @Test fun everyEntryBuilds() {
        assertTrue(DESKTOP_HACK_ROMS.size >= 54)
        for ((sha1, rom) in DESKTOP_HACK_ROMS) {
            assertEquals(40, sha1.length)
            assertTrue(sha1, sha1.all { it in '0'..'9' || it in 'a'..'f' })
            assertNotNull(PACK_CONFIGS[rom.key])
            rom.config()
            rom.text?.invoke()
            assertTrue(rom.title, rom.title.isNotBlank())
        }
    }

    @Test fun namesRideOnlyOnTheBaseGames() {
        for (rom in DESKTOP_HACK_ROMS.values) {
            if (rom.kind != GameKind.FIRERED && rom.kind != GameKind.EMERALD) assertNull(rom.key, rom.text)
        }
    }

    @Test fun knownBuilds() {
        // Saiph (FireRed): its own names, sections and gender ratios; GUIDE on.
        val saiph = desktopHackRom("4778d1ac3f3a95922b4e0b0645a2f4c8ad03a146")!!
        assertEquals(GameKind.FIRERED, saiph.kind)
        assertTrue(saiph.guide)
        val text = saiph.text!!()
        assertEquals(speciesNamesSaiph[1], text.speciesMerged[1])
        assertNotNull(text.sections)
        assertNotNull(text.genderRatios)
        // Emerald Wally Version: retail Emerald's RAM, no GUIDE (its trainers are its own).
        val wally = desktopHackRom("8e877dc2a47e8c3eea1b56fac3a8ca3dd05dde46")!!
        assertEquals(GameKind.EMERALD, wally.kind)
        assertFalse(wally.guide)
        // German Quetzal: a Quetzal build, read as Quetzal.
        assertEquals(GameKind.QUETZAL, desktopHackRom("64c03f28f3d00390435343c830f2af7a1a216425")!!.kind)
        // Unbound and the other builds the Poller knows itself aren't in the list.
        assertNull(desktopHackRom(TelemetrySampler.UNBOUND_V2_1_1_1_SHA1))
        assertNull(desktopHackRom(TelemetrySampler.GLAZED_V9_2_0_SHA1))
        assertNull(desktopHackRom(null))
    }

    @Test fun cartNameBuildsCarryWhereTheirNamesAre() {
        // Tourmaline, Crestfall...: no names of their own in the app, the cart's read at detect (RomText).
        val cartBuilds = DESKTOP_HACK_ROMS.values.filter { it.romText != null }
        assertEquals(11, cartBuilds.size)
        for (rom in cartBuilds) assertNull(rom.key, rom.text)
        val tourmaline = desktopHackRom("8879916a227b4ddc5bdc415ef3217cbf67d9e055")!!
        assertFalse(tourmaline.romText!!.expansion)
        assertEquals(0xD5, tourmaline.romText!!.sectionsCount)
        assertTrue(desktopHackRom("42ea70a45ab67dd4c4ed5629eff7f13404b7650d")!!.romText!!.expansion)
    }

    @Test fun decodesGen3Names() {
        // "Ab é" then the end; a control code with its argument is skipped; an unknown byte or no letter is no name.
        assertEquals("Ab é", RomText.decode(byteArrayOf(0xBB.toByte(), 0xD6.toByte(), 0x00, 0x1B, 0xFF.toByte()), 0, 5))
        assertEquals("A", RomText.decode(byteArrayOf(0xFC.toByte(), 0x01, 0x02, 0xBB.toByte(), 0xFF.toByte()), 0, 5))
        assertNull(RomText.decode(byteArrayOf(0xBB.toByte(), 0x80.toByte(), 0xFF.toByte()), 0, 3))
        assertNull(RomText.decode(byteArrayOf(0xA1.toByte(), 0xFF.toByte()), 0, 2))
        assertNull(RomText.decode(byteArrayOf(0xBB.toByte(), 0xBB.toByte()), 0, 2))
    }

    @Test fun readsAnExpansionCart() {
        // A tiny made-up cart: two species, one move, one item, one map section, laid out as expansion's tables.
        val rom = ByteArray(0x4000)
        fun put(off: Int, vararg b: Int) = b.forEachIndexed { i, v -> rom[off + i] = v.toByte() }
        fun ptr(off: Int, to: Int) = put(off, to and 0xFF, (to shr 8) and 0xFF, (to shr 16) and 0xFF, 0x08)
        val species = 0x100; val moves = 0x1000; val items = 0x1100; val sections = 0x1200; val strings = 0x2000
        // Species 1 at species + 0x108: types 10 / 12, gender 0x1F, name "Bc".
        put(species + 0x108 + 6, 10, 12)
        put(species + 0x108 + 0x12, 0x1F)
        put(species + 0x108 + 0x2C, 0xBC, 0xD7, 0xFF)
        // Move 1: its name's pointer, type 3 and power 40 packed at +0x0A.
        put(strings, 0xBD, 0xFF)
        ptr(moves + 0x40, strings)
        val bits = 3 or (40 shl 7)
        put(moves + 0x40 + 0x0A, bits and 0xFF, bits shr 8)
        // Item 1: its name's pointer at +0x14.
        put(strings + 0x10, 0xBE, 0xFF)
        ptr(items + 0x30 + 0x14, strings + 0x10)
        // Section 0: its name's pointer at +4.
        put(strings + 0x20, 0xBF, 0xFF)
        ptr(sections + 4, strings + 0x20)
        val d = RomTextDesc(true, 0x08000000L + species, 2, 0x08000000L + moves, 0x40, 2, 0x08000000L + items, 2,
            0x08000000L + sections, sectionsCount = 1)
        val read = { a: Long, n: Int -> rom.copyOfRange((a - 0x08000000L).toInt(), (a - 0x08000000L).toInt() + n) }
        val t = RomText.read(read, rom.size.toLong(), d, mapOf(0 to MapSecInfo("OLD", 0, 1, 1, 1, 1)))!!
        assertEquals("Bc", t.species[1])
        assertEquals(SpeciesTypes(10, 12), t.types[1])
        assertEquals(0x1F, t.genderRatios!![1])
        assertEquals(MoveInfo("C", 3, 40), t.moves[1])
        assertEquals("D", t.items[1])
        assertEquals(MapSecInfo("E", 0, 1, 1, 1, 1), t.sections!![0])
        assertTrue(t.ownCase)
    }

    @Test fun sectionTableRenamesAndAdds() {
        val base = mapOf(1 to MapSecInfo("A", 0, 1, 2, 3, 4))
        val t = sectionTable(base, mapOf(1 to "B", 9 to "C"))
        assertEquals(MapSecInfo("B", 0, 1, 2, 3, 4), t[1])
        assertEquals(-1, t[9]!!.region)
    }
}

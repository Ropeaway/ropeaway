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
        assertTrue(DESKTOP_HACK_ROMS.size >= 43)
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

    @Test fun sectionTableRenamesAndAdds() {
        val base = mapOf(1 to MapSecInfo("A", 0, 1, 2, 3, 4))
        val t = sectionTable(base, mapOf(1 to "B", 9 to "C"))
        assertEquals(MapSecInfo("B", 0, 1, 2, 3, 4), t[1])
        assertEquals(-1, t[9]!!.region)
    }
}

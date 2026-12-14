package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.nio.file.Files

/** [AutoCompanion]'s reading of pd_autoscan_format's text, and what the companion then reads. */
class AutoCompanionTest {
    private fun text(engine: Int = 1, party: String = "02024284", bag: String = "0203988C", main: String = "030030F0", version: Int = 2) =
        "version=$version\nengine=$engine\nparty=$party\npartyCount=02024029\nsaveBlock2=0300500C\nkeyOff=3872\n" +
            "bag=$bag\nspeciesNames=08245EE0\nspeciesCount=412\nmoveNames=0824762C\nmoveCount=355\nitems=083DB028\n" +
            "itemCount=375\nbaseStats=08254784\nbattleMoves=08250C04\nmain=$main\n"

    @Test fun readsAFireRedScan() {
        val s = AutoCompanion.parse(text())!!
        assertFalse(s.emerald)
        assertEquals(0x02024284L, s.playerParty)
        assertEquals(3872L, s.encryptionKeyOff)
        assertEquals(412, s.speciesCount)
        assertEquals(0x030030F0L, s.gMain)
        val c = s.config
        assertEquals(0x0203988CL, c.bagPockets)
        assertEquals(5, c.bagPocketCount)
        assertEquals(0x030030F0L, c.gMain)
        // Nothing the scan doesn't find is read.
        assertEquals(0L, c.saveBlock1Ptr)
        assertEquals(0L, c.battleMons)
        assertEquals(0L, c.mapHeader)
        assertEquals(0L, s.romText.sectionsBase)
        val rom = s.hackRom()
        assertTrue(rom.auto)
        assertFalse(rom.guide)
        assertEquals(GameKind.FIRERED, rom.kind)
    }

    @Test fun emeraldAndNoBag() {
        val s = AutoCompanion.parse(text(engine = 2, bag = "00000000", main = "00000000"))!!
        assertTrue(s.emerald)
        assertFalse(s.hasBag)
        assertEquals(0L, s.config.bagPockets)
        assertEquals(0, s.config.bagPocketCount)
        assertEquals(0L, s.config.saveBlock2Ptr)
        assertEquals(0L, s.config.gMain)
        assertEquals(GameKind.EMERALD, s.hackRom().kind)
    }

    @Test fun refusesWhatFoundNothing() {
        assertNull(AutoCompanion.parse(text(engine = 0)))
        assertNull(AutoCompanion.parse(text(version = 1)))
        assertNull(AutoCompanion.parse(text(party = "00000000")))
        assertNull(AutoCompanion.parse(text(party = "zz")))
        assertNull(AutoCompanion.parse(""))
    }

    @Test fun keepsScansBySha1() {
        val dir = Files.createTempDirectory("auto").toFile()
        val old = AutoCompanion.dir
        try {
            AutoCompanion.dir = dir
            dir.resolve("aa.txt").writeText(text())
            dir.resolve("bb.txt").writeText(text(engine = 0))
            assertEquals(0x02024284L, AutoCompanion.cached("AA")!!.playerParty)
            assertNull(AutoCompanion.cached("bb"))
            assertTrue(AutoCompanion.knownEmpty("bb"))
            assertFalse(AutoCompanion.knownEmpty("aa"))
            assertFalse(AutoCompanion.knownEmpty("cc"))
        } finally {
            AutoCompanion.dir = old
            dir.deleteRecursively()
        }
    }
}

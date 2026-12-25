package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class LibrarySystemsTest {
    @Test fun everythingShowsAtFirst() {
        val off = LibrarySystems.off(emptySet(), androidGames = true)
        assertTrue(off.isEmpty())
        assertNull(LibrarySystems.count(off))
        for (s in LibrarySystems.System.entries) assertTrue(LibrarySystems.shows(s.category, off))
    }

    @Test fun androidFollowsItsOwnSwitch() {
        assertEquals(setOf(RomCategory.ANDROID), LibrarySystems.off(emptySet(), androidGames = false))
        // A stray saved name can't turn it off behind the switch's back.
        assertTrue(LibrarySystems.off(setOf("ANDROID"), androidGames = true).isEmpty())
    }

    @Test fun offSystemsLeaveTheRest() {
        val off = LibrarySystems.off(setOf("NDS", "CLOUD", "BOGUS"), androidGames = false)
        assertFalse(LibrarySystems.shows(RomCategory.NDS, off))
        assertFalse(LibrarySystems.shows(RomCategory.CLOUD, off))
        assertFalse(LibrarySystems.shows(RomCategory.ANDROID, off))
        assertTrue(LibrarySystems.shows(RomCategory.GBA, off))
        assertTrue(LibrarySystems.shows(null, off))
        assertEquals("7 / 10", LibrarySystems.count(off))
    }
}

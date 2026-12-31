package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.ScreenRows.Kind
import com.pokedaisy.app.companion.ScreenRows.Row
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/** SCREEN rows per game type ([ScreenRows]): the table as the display audit has it, the library's kinds, and the ids
 * the desktop's table (3ds/core/pd_screen_rows.h) shares. */
class ScreenRowsTest {
    private fun rowsFor(kind: Kind) = Row.entries.filter { ScreenRows.shown(it, setOf(kind)) }.joinToString(" ") { it.id }

    @Test fun rowsPerGameType() {
        val gbGba = "auto_zoom look_around overlay smoothing wing_room"
        assertEquals(gbGba, rowsFor(Kind.GBA))
        assertEquals(gbGba, rowsFor(Kind.GB))
        assertEquals("ds_resolution ds_cpu_boost ds_layout touch_grows $gbGba", rowsFor(Kind.NDS))
        assertEquals("n3ds_layout n3ds_resolution n3ds_core touch_grows", rowsFor(Kind.N3DS))
        assertEquals("", rowsFor(Kind.NATIVE_3DS))
        assertEquals("", rowsFor(Kind.FAN))
    }

    @Test fun aLibraryWithManyKindsShowsEachOnesRows() {
        val kinds = setOf(Kind.GBA, Kind.N3DS)
        assertTrue(ScreenRows.shown(Row.N3DS_LAYOUT, kinds))
        assertTrue(ScreenRows.shown(Row.WING_ROOM, kinds))
        assertEquals(false, ScreenRows.shown(Row.DS_LAYOUT, kinds))
        // Nothing known: every row, as before.
        assertTrue(Row.entries.all { ScreenRows.shown(it, emptySet()) })
    }

    @Test fun libraryKindsComeFromTheFiles() {
        assertEquals(
            setOf(Kind.GBA, Kind.GB, Kind.NDS, Kind.N3DS, Kind.FAN),
            ScreenRows.libraryKinds(listOf("Emerald.gba" to false, "Crystal.GBC" to false, "Platinum.nds" to false,
                "X.3ds" to false, "Reborn" to true, "Red.gb" to false)),
        )
        // A zip can't be told from its name: every row.
        assertEquals(emptySet<Kind>(), ScreenRows.libraryKinds(listOf("Emerald.gba" to false, "Platinum.zip" to false)))
        assertEquals(emptySet<Kind>(), ScreenRows.libraryKinds(emptyList()))
    }

    @Test fun idsMatchTheDesktopsTable() {
        val header = listOf(File("../3ds/core/pd_screen_rows.h"), File("3ds/core/pd_screen_rows.h")).first { it.isFile }.readText()
        for (row in listOf(Row.DS_LAYOUT, Row.N3DS_LAYOUT, Row.TOUCH_GROWS, Row.WING_ROOM))
            assertTrue(row.id, "\"${row.id}\"" in header)
        for (kind in Kind.entries) assertTrue(kind.id, "\"${kind.id}\"" in header)
    }
}

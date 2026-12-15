package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertNull
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** The box art folder lookup ([CoverArtSync.folderBoxArt]) finds the pictures the desktop finds. */
class CoverArtFolderTest {
    @get:Rule val tmp = TemporaryFolder()

    private fun file(dir: File, name: String) = File(dir, name).apply { parentFile.mkdirs(); writeBytes(byteArrayOf(1, 2, 3)) }

    @Test fun matchesTheDesktopsKeys() {
        assertEquals(CoverArtSync.artKey("Pokemon - Elysium"), CoverArtSync.artKey("Pokémon Elysium"))
        assertEquals("emerald", CoverArtSync.artKey("Pokemon - Emerald"))
        assertNotEquals(CoverArtSync.artKey("Pokemon - Emerald"), CoverArtSync.artKey("Pokemon - Emerald 1"))
        assertEquals("pokemon", CoverArtSync.artKey("Pokemon"))
        assertEquals("r.o.w.e", CoverArtSync.artKey("Pokemon - R.O.W.E."))
    }

    @Test fun picksTheMainPictureBesideTheRom() {
        val gba = tmp.newFolder("roms", "gba")
        val rom = file(gba, "Pokemon - Aesthetic Red.gba")
        file(gba, "boxart/Pokemon - Aesthetic Red 1.png")
        file(gba, "boxart/Pokemon - Aesthetic Red 2.jpg")
        val main = file(gba, "boxart/Pokemon - Aesthetic Red.png")
        assertEquals(main, CoverArtSync.folderBoxArt(rom))
    }

    @Test fun onlyNumberedExtrasAreNotTheCover() {
        val gba = tmp.newFolder("roms", "gba")
        val rom = file(gba, "Pokemon - Crown.gba")
        file(gba, "boxart/Pokemon - Crown 1.jpg")
        assertNull(CoverArtSync.folderBoxArt(rom))
    }

    @Test fun findsAccentedAndLabelNamedArt() {
        val gba = tmp.newFolder("roms", "gba")
        val rom = file(gba, "Pokemon - Elysium.gba")
        val art = file(gba, "BoxArt/Pokémon Elysium.JPG")
        assertEquals(art, CoverArtSync.folderBoxArt(rom))
        val hack = file(gba, "Generation 3 Evolved (v1.1.3).gba")
        val byLabel = file(gba, "BoxArt/Pokémon Generation 3 Evolved.png")   // the same folder: two on a case-sensitive disk
        assertEquals(byLabel, CoverArtSync.folderBoxArt(hack, label = "Generation 3 Evolved"))
    }

    @Test fun anImportedCopyUsesTheLinkedFolders() {
        val roms = tmp.newFolder("roms")
        file(roms, "gba/Pokemon - Gaia.gba")
        val art = file(roms, "gba/boxart/Pokemon - Gaia.png")
        val imported = file(tmp.newFolder("app", "roms"), "Pokemon - Gaia.gba")
        assertEquals(art, CoverArtSync.folderBoxArt(imported, roots = listOf(roms.absolutePath)))
        assertNull(CoverArtSync.folderBoxArt(imported))
    }
}

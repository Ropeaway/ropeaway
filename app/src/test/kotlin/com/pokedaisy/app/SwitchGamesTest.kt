package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/** Switch games are known by their file names alone: the title id when the name has one, else the game's words, and
 * an update's or DLC's own file never becomes a game of its own. */
class SwitchGamesTest {
    private fun title(name: String) = SwitchGames.identify(name)?.title

    @Test fun byTitleId() {
        assertEquals("Pokémon Scarlet", title("Some Game [0100A3D008C5C000][v0].nsp"))
        assertEquals("Pokémon Legends: Z-A", title("0100f43008c44000.xci"))
    }

    @Test fun byName() {
        assertEquals("Pokémon Scarlet", title("Pokemon - Scarlet.nsp"))
        assertEquals("Pokémon Brilliant Diamond", title("Pokémon Brilliant Diamond.xci"))
        assertEquals("Pokémon: Let's Go, Pikachu!", title("Pokemon - Let's Go, Pikachu!.nsz"))
        assertEquals("Pokémon Legends: Z-A", title("Pokemon Legends Z-A.nup"))
        assertEquals("Pokémon Mystery Dungeon: Rescue Team DX", title("Pokemon Mystery Dungeon - Rescue Team DX.xcz"))
    }

    @Test fun updatesAndDlcAreNotGames() {
        assertNull(title("Pokemon Scarlet [0100A3D008C5C800][v262144].nsp"))
        assertNull(title("Pokemon - Scarlet (Update 4.0.0).nsp"))
        assertNull(title("Pokemon Scarlet DLC.nsp"))
        assertNull(title("Pokemon Scarlet [0100A3D008C5D001].nsp"))
    }

    @Test fun otherGamesAreNot() {
        assertNull(title("Sword of Mana.nsp"))
        assertNull(title("Pokken Tournament DX.nsp"))
        assertNull(SwitchGames.identify(File("Pokemon - Scarlet.gba")))
    }

    @Test fun playTimeCountsOnlyRealPlay() {
        assertEquals(0L, SwitchGames.playedSeconds(0, 30_000))
        assertEquals(600L, SwitchGames.playedSeconds(0, 600_000))
        assertEquals(0L, SwitchGames.playedSeconds(0, 25L * 3600 * 1000))
    }

    @Test fun ordinaryDumpsGoByTitleId() {
        val dump = "Pokemon Sword [0100ABF008968000][v0].nsp"
        assertEquals(false to "0100ABF008968000", SwitchGames.extras(false, dump))
        assertEquals(true to "0100ABF008968000", SwitchGames.extras(true, dump))
        assertEquals(true to null, SwitchGames.extras(false, "Pokemon Sword.nup"))
        assertEquals(true to null, SwitchGames.extras(false, "Another game.xci"))
    }

    @Test fun addOnReleaseOrTest() {
        assertTrue(SwitchGames.isAddOn(SwitchGames.ADD_ON) && SwitchGames.isAddOn(SwitchGames.ADD_ON_TEST))
        assertTrue(!SwitchGames.isAddOn(SwitchGames.PACKAGE) && !SwitchGames.isAddOn(null))
    }

    @Test fun certificateHex() {
        assertEquals(listOf<Byte>(0x51, -1, 0), SwitchGames.certBytes("51ff00").toList())
    }

    @Test fun everyIdIsABaseGame() {
        assertTrue(SwitchGames.KNOWN.all { it.titleId.length == 16 && it.titleId.endsWith("000") })
    }

    @Test fun theCardSpeaksOfTheSecondScreenOnlyOnTwoScreens() {
        val sword = SwitchGames.identify("Pokemon Sword.nsp"); val scarlet = SwitchGames.identify("Pokemon Scarlet.nsp")
        assertNull(SwitchGames.companionLine(sword, twoScreens = false))
        assertNull(SwitchGames.companionLine(null, twoScreens = true))
        assertTrue(SwitchGames.companionLine(sword, twoScreens = true)!!.startsWith("Its companion"))
        assertTrue(SwitchGames.companionLine(scarlet, twoScreens = true)!!.startsWith("It has no companion"))
    }
}

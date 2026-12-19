package com.pokedaisy.app

import com.hatkid.mkxpz.launcher.GameLibrary
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** FAN GAMES' list follows its folders between two scans (a game deleted or copied in while the app runs), and a game
 * whose folder is gone is caught before the player starts (fangame module's GameLibrary, the library's FanGames). */
class FanGameListTest {
    @get:Rule val tmp = TemporaryFolder()

    private fun game(parent: File, name: String, title: String = name): File = File(parent, name).apply {
        mkdirs()
        File(this, "Game.ini").writeText("[Game]\r\nScripts=Data\\Scripts.rxdata\r\nTitle=$title\r\n")
        File(this, "Data").mkdirs()
        File(this, "Data/Scripts.rxdata").writeBytes(byteArrayOf(4, 8, '['.code.toByte(), 0))
    }

    private fun titles(games: File, trad: File?, folders: List<String> = emptyList()) =
        GameLibrary.scan(games, trad, folders).map { it.title }

    @Test fun aGameRemovedFromTheMkxpzFolderLeavesTheNextScan() {
        val internal = tmp.newFolder("internal")
        val trad = tmp.newFolder("mkxp-z")
        game(trad, "Alpha")
        val beta = game(trad, "Beta")
        assertEquals(listOf("Alpha", "Beta"), titles(internal, trad))
        beta.deleteRecursively()
        assertEquals(listOf("Alpha"), titles(internal, trad))
    }

    @Test fun aGameCopiedInShowsInTheNextScan() {
        val internal = tmp.newFolder("internal")
        val trad = tmp.newFolder("mkxp-z")
        val own = tmp.newFolder("own")
        game(trad, "Alpha")
        assertEquals(listOf("Alpha"), titles(internal, trad, listOf(own.path)))
        game(trad, "Gamma")
        game(File(own, "series"), "Delta") // two folders down in a folder of the player's own
        assertEquals(listOf("Alpha", "Delta", "Gamma"), titles(internal, trad, listOf(own.path)))
    }

    @Test fun aGameStillBeingCopiedShowsOnceItsFilesAreThere() {
        val internal = tmp.newFolder("internal")
        val trad = tmp.newFolder("mkxp-z")
        File(trad, "Half").mkdirs() // the folder arrives before its files
        assertEquals(emptyList<String>(), titles(internal, trad))
        game(trad, "Half")
        assertEquals(listOf("Half"), titles(internal, trad))
    }

    @Test fun withoutAllFilesAccessOnlyTheAppsOwnCopiesAreScanned() {
        val internal = tmp.newFolder("internal")
        val trad = tmp.newFolder("mkxp-z")
        game(internal, "Copied")
        game(trad, "Shared")
        assertEquals(listOf("Copied"), titles(internal, null))
    }

    @Test fun theSignatureChangesOnlyWhenTheGamesDo() {
        val internal = tmp.newFolder("internal")
        val trad = tmp.newFolder("mkxp-z")
        game(trad, "Alpha")
        val first = GameLibrary.signature(GameLibrary.scan(internal, trad, emptyList()))
        assertEquals(first, GameLibrary.signature(GameLibrary.scan(internal, trad, emptyList())))
        game(trad, "Beta")
        assertNotEquals(first, GameLibrary.signature(GameLibrary.scan(internal, trad, emptyList())))
    }

    @Test fun aListedGameWhoseFolderWasDeletedIsGone() {
        val trad = tmp.newFolder("mkxp-z")
        val dir = game(trad, "Alpha")
        val listed = GameLibrary.scan(tmp.newFolder("internal"), trad, emptyList()).single()
        assertFalse(GameLibrary.gone(listed))
        assertFalse(FanGames.gone(dir))
        dir.deleteRecursively()
        assertTrue(GameLibrary.gone(listed))
        assertTrue(FanGames.gone(dir))
    }

    @Test fun aFolderThatNoLongerHoldsAGameIsGone() {
        val trad = tmp.newFolder("mkxp-z")
        val dir = game(trad, "Alpha")
        val listed = GameLibrary.scan(tmp.newFolder("internal"), trad, emptyList()).single()
        File(dir, "Game.ini").delete()
        File(dir, "Data").deleteRecursively()
        assertTrue(dir.isDirectory)
        assertTrue(GameLibrary.gone(listed))
        assertTrue(FanGames.gone(dir))
    }
}

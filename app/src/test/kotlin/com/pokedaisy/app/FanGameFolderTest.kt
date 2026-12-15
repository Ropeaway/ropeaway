package com.pokedaisy.app

import com.hatkid.mkxpz.launcher.GameInfo
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** The library finds fan games in its linked folders with the test FAN GAMES' Play from a folder uses. */
class FanGameFolderTest {
    @get:Rule val tmp = TemporaryFolder()

    private fun dir(path: String) = File(tmp.root, path).apply { mkdirs() }
    private fun file(path: String, text: String = "x") = File(tmp.root, path).apply { parentFile.mkdirs(); writeText(text) }

    @Test fun aGameIsWhatFanGamesCallsOne() {
        file("ini/Game.ini", "[Game]\nTitle=Ini\n")
        file("json/mkxp.json", "{}")
        file("xp/Game.rgssad")
        file("vx/Game.rgss2a")
        file("ace/Game.rgss3a")
        file("scripts/Data/Scripts.rxdata")
        file("scriptsvx/Data/Scripts.rvdata2")
        file("oneshot/Data/xScripts.rxdata")
        file("exeonly/Game.exe")
        file("audio/Audio/BGM/song.ogg")
        dir("empty")
        for (name in listOf("ini", "json", "xp", "vx", "ace", "scripts", "scriptsvx", "oneshot", "exeonly", "audio", "empty", "missing")) {
            val d = File(tmp.root, name)
            // The fan-game player's own test (GameInfo.looksLikeGame) answers the same for every folder.
            assertEquals(name, GameInfo.looksLikeGame(d), FanGameFolder.looksLikeGame(d))
        }
        assertTrue(FanGameFolder.looksLikeGame(File(tmp.root, "ini")))
        assertFalse(FanGameFolder.looksLikeGame(File(tmp.root, "exeonly")))
        assertFalse(FanGameFolder.looksLikeGame(File(tmp.root, "missing")))
    }

    @Test fun findsGamesTwoFoldersDownAndNotDeeper() {
        file("roms/gba/game.gba")
        file("roms/Top/Game.ini", "[Game]\nTitle=Top\n")
        file("roms/pc/Second/Game.rgssad")
        file("roms/pc/rpg/Third/Game.ini", "[Game]\n")
        file("roms/.hidden/Game.ini", "[Game]\n")
        // A game's own folders aren't looked through (a bundled tool or a second copy inside it).
        file("roms/Top/Tools/Inner/Game.ini", "[Game]\n")
        val found = FanGameFolder.find(File(tmp.root, "roms")).map { it.relativeTo(tmp.root).invariantSeparatorsPath }
        // Folders in name order, case ignored.
        assertEquals(listOf("roms/pc/Second", "roms/Top"), found)
        // The linked folder may be a game itself.
        assertEquals(listOf(File(tmp.root, "roms/Top")), FanGameFolder.find(File(tmp.root, "roms/Top")))
    }

    @Test fun theNameComesFromGameIni() {
        val bom = byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte())
        File(dir("utf8"), "Game.ini").writeBytes(bom + "[Game]\r\nLibrary=RGSS104E.dll\r\nTitle=Quest of Daisy\r\n".toByteArray())
        assertEquals("Quest of Daisy", FanGameFolder.title(File(tmp.root, "utf8")))
        File(dir("sjis"), "Game.ini").writeBytes("[Game]\nTitle=ぼうけん\n".toByteArray(charset("Shift_JIS")))
        assertEquals("ぼうけん", FanGameFolder.title(File(tmp.root, "sjis")))
        // Another section's Title doesn't count; no title at all is the folder's name.
        file("other/Game.ini", "[Setup]\nTitle=Wrong\n[Game]\nScripts=Data\\Scripts.rxdata\n")
        assertEquals("other", FanGameFolder.title(File(tmp.root, "other")))
        file("os/Data/xScripts.rxdata"); file("os/oneshot.exe")
        assertEquals("OneShot", FanGameFolder.title(File(tmp.root, "os")))
    }

    @Test fun aNewTitleIsReadAgain() {
        val ini = file("g/Game.ini", "[Game]\nTitle=One\n")
        assertEquals("One", FanGameFolder.title(File(tmp.root, "g")))
        ini.writeText("[Game]\nTitle=Two\n")
        ini.setLastModified(ini.lastModified() + 5000)
        assertEquals("Two", FanGameFolder.title(File(tmp.root, "g")))
    }

    @Test fun theCoverIsTheGamesOwnPictureNeverACopy() {
        val files = dir("files")
        val game = dir("My Game!")
        assertNull(FanGameFolder.cover(files, game))
        // FAN GAMES' icon from the .exe, kept by its id.
        val exeIcon = File(files, "icons/My_Game_.png").apply { parentFile.mkdirs(); writeBytes(byteArrayOf(1)) }
        assertEquals(exeIcon, FanGameFolder.cover(files, game))
        val icon = file("My Game!/icon.png")
        assertEquals(icon, FanGameFolder.cover(files, game))
        val title = file("My Game!/Graphics/Titles/Title.png")
        assertEquals(title, FanGameFolder.cover(files, game))
        assertEquals("My_Game_", FanGameFolder.id(game))
    }

    @Test
    fun shownTitles() {
        assertEquals("Pokémon Rejuvenation", FanGameFolder.shownTitle("Pokemon Rejuvenation 14.0"))
        assertEquals("Pokémon Giovanni Origins", FanGameFolder.shownTitle("Pokemon Giovanni Origins v2"))
        assertEquals("Pokémon Desolation", FanGameFolder.shownTitle("POKEMON DESOLATION"))
        assertEquals("Fire Ash", FanGameFolder.shownTitle("Fire Ash"))
        assertEquals("Quest of Daisy", FanGameFolder.shownTitle("Quest of Daisy"))
    }
}

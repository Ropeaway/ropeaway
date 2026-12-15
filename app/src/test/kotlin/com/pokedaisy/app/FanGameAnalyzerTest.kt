package com.pokedaisy.app

import com.hatkid.mkxpz.analyzer.GameAnalyzer
import org.json.JSONObject
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.ByteArrayOutputStream
import java.io.File
import java.util.zip.Deflater

/** The FAN GAMES launcher's checks of a game folder (fangame module, GameAnalyzer). */
class FanGameAnalyzerTest {
    @get:Rule val tmp = TemporaryFolder()

    /** A Scripts.rxdata of one script, [name] with [code], in Ruby's Marshal format as RPG Maker writes it. */
    private fun rxdata(name: String, code: String): ByteArray {
        val zipped = Deflater().run {
            setInput(code.toByteArray())
            finish()
            val buf = ByteArray(65536)
            ByteArray(deflate(buf)) { buf[it] }
        }
        val out = ByteArrayOutputStream()
        fun str(b: ByteArray) {
            out.write('"'.code)
            out.write(b.size + 5) // Marshal's short length: n + 5 for n < 123
            out.write(b)
        }
        out.write(byteArrayOf(4, 8, '['.code.toByte(), 6, '['.code.toByte(), 8, 'i'.code.toByte(), 0))
        str(name.toByteArray())
        str(zipped)
        return out.toByteArray()
    }

    private fun game(): File = tmp.newFolder("game").apply {
        File(this, "Game.ini").writeText("[Game]\r\nLibrary=RGSS104E.dll\r\nScripts=Data\\Scripts.rxdata\r\nTitle=Mini\r\n")
        File(this, "Data").mkdirs()
        File(this, "Data/Scripts.rxdata").writeBytes(rxdata("Main", "load_scripts_from_folder('Data/export')\n"))
    }

    @Test
    fun `win32api found in loose script files under Data`() {
        val dir = game()
        File(dir, "Data/export/0000 Settings").mkdirs()
        File(dir, "Data/export/0030 Win32API.rb")
            .writeText("class Win32API\n  @@T = Win32API.new('kernel32', 'GetCurrentThreadId', '', 'l')\nend\n")
        File(dir, "Data/export/0000 Settings/0001 Keys.rb").writeText("GetAsyncKeyState\n")
        val a = GameAnalyzer.analyze(dir)
        assertEquals(1, a.getInt("scriptCount"))
        assertEquals(2, a.getInt("looseScripts"))
        assertTrue(a.getJSONObject("features").has("win32api"))
        assertTrue(a.getJSONObject("features").has("key_state"))
        assertEquals("win32api", a.getJSONArray("patches").getString(0))
    }

    @Test
    fun `a game with no loose scripts gets no patch from them`() {
        val a = GameAnalyzer.analyze(game())
        assertFalse(a.has("looseScripts"))
        assertEquals(0, a.getJSONArray("patches").length())
    }

    @Test
    fun `asciiJson escapes letters outside ASCII and means the same`() {
        val json = "﻿{\"windowTitle\": \"Pokémon Reminiscencia\", // café\n \"x\": \"日本\"}"
        val ascii = GameAnalyzer.asciiJson(json)
        assertTrue(ascii.all { it.code < 0x80 })
        assertEquals("{\"windowTitle\": \"Pok\\u00e9mon Reminiscencia\", // caf\\u00e9\n \"x\": \"\\u65e5\\u672c\"}", ascii)
        val plain = "{\"windowTitle\": \"Pokémon\", \"x\": \"日本\"}"
        assertEquals(JSONObject(plain).toString(), JSONObject(GameAnalyzer.asciiJson(plain)).toString())
    }

    @Test
    fun `asciiTitle drops accents`() {
        assertEquals("Pokemon Reminiscencia", GameAnalyzer.asciiTitle("Pokémon Reminiscencia"))
        assertEquals("Pokemon Africanvs", GameAnalyzer.asciiTitle("Pokémon Africanvs"))
        assertEquals("Game", GameAnalyzer.asciiTitle("日本"))
        assertEquals("Game", GameAnalyzer.asciiTitle(null))
    }

    @Test
    fun `asciiConfCopy writes an ASCII copy and leaves the game's file alone`() {
        val dir = tmp.newFolder("game")
        val out = File(tmp.root, "conf_game")
        val orig = "{\r\n    // comment\r\n    \"windowTitle\": \"Pokémon Reminiscencia\"\r\n}\r\n".toByteArray()
        File(dir, "mkxp.json").writeBytes(orig)
        assertEquals("copied", GameAnalyzer.asciiConfCopy(dir, out))
        assertArrayEquals(orig, File(dir, "mkxp.json").readBytes())
        assertEquals(listOf("mkxp.json"), dir.list()!!.toList())
        assertEquals("{\r\n    // comment\r\n    \"windowTitle\": \"Pok\\u00e9mon Reminiscencia\"\r\n}\r\n",
            File(out, "mkxp.json").readText())
        assertEquals(dir.absolutePath, GameAnalyzer.playerGameFolder(dir, out))
        // A later change to the game's file is copied again.
        File(dir, "mkxp.json").writeText("{\"windowTitle\": \"Café\"}")
        assertEquals("copied", GameAnalyzer.asciiConfCopy(dir, out))
        assertEquals("{\"windowTitle\": \"Caf\\u00e9\"}", File(out, "mkxp.json").readText())
    }

    @Test
    fun `asciiConfCopy leaves ASCII files and missing ones alone`() {
        val dir = tmp.newFolder("ascii")
        val out = File(tmp.root, "conf_ascii")
        assertEquals("none", GameAnalyzer.asciiConfCopy(dir, out))
        File(dir, "mkxp.json").writeBytes(byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte()) + "{\"vsync\": true}".toByteArray())
        assertEquals("ok", GameAnalyzer.asciiConfCopy(dir, out))
        assertFalse(out.exists())
    }

    @Test
    fun `asciiConfCopy reads a Windows-encoded file as Windows does`() {
        val dir = tmp.newFolder("cp1252")
        val out = File(tmp.root, "conf_cp1252")
        File(dir, "mkxp.json").writeBytes("{\"windowTitle\": \"Pok".toByteArray() + 0xE9.toByte() + "mon\"}".toByteArray())
        assertEquals("copied", GameAnalyzer.asciiConfCopy(dir, out))
        assertEquals("{\"windowTitle\": \"Pok\\u00e9mon\"}", File(out, "mkxp.json").readText())
    }

    @Test
    fun `playerGameFolder follows the game's own gameFolder from its folder`() {
        val dir = tmp.newFolder("outer")
        val out = File(tmp.root, "conf_outer")
        File(dir, "mkxp.json").writeText("{\"gameFolder\": \"Juego\", \"windowTitle\": \"Pokémon\"}")
        assertEquals("copied", GameAnalyzer.asciiConfCopy(dir, out))
        assertEquals(File(dir, "Juego").absolutePath, GameAnalyzer.playerGameFolder(dir, out))
    }
}

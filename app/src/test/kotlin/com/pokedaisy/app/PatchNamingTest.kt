package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.nio.file.Files

/** The desktop's linux/test_patch_naming.c cases: NAME, versions, patched.ini and NEW VERSION. */
class PatchNamingTest {
    /** GAME INFO stand-in: plain names -> titles, as RopeGameInfo.find matches them. */
    private val known = mapOf("radicalred" to "Radical Red", "ashgray" to "Ash Gray", "unbound" to "Unbound", "gaia" to "Gaia")
    private val titleOf: (String) -> String? = { name ->
        val p = name.lowercase().replace("é", "e").filter { it in 'a'..'z' || it in '0'..'9' }.removePrefix("pokemon")
        known[p]
    }

    private fun suggest(patch: String?, meta: String? = null, makes: String? = null) = PatchNaming.suggest(patch, meta, makes, titleOf)

    @Test fun nameFromGameInfo() {
        assertEquals("Pokemon - Radical Red", suggest("/x/Pokemon Radical Red v4.1.bps"))
        assertEquals("Pokemon - Ash Gray", suggest("ash_gray_4.5.3.ips"))
    }

    @Test fun nameFromMetadataAndTarget() {
        assertEquals("Pokemon - Unbound", suggest("patch.bps", "<?xml version=\"1.0\"?><patch><title>Pokemon Unbound</title></patch>"))
        assertEquals("Pokemon - Gaia", suggest("patch.bps", "Gaia"))
        assertEquals("Pokemon - Gaia", suggest("delta.xdelta", null, "Pokemon Gaia v3.2.gba"))
    }

    @Test fun nameFromAMessyFileName() {
        assertEquals("Pokemon - Daisy Quest", suggest("1234 - pokémon_daisy:quest (v1.0) [beta].bps"))
        assertEquals("Pokemon - Patched", suggest(""))
        assertEquals("Pokemon - A B", PatchNaming.clean("  Pokémon - A:B?  "))
        assertNull(PatchNaming.clean(" :?* "))
    }

    private fun text(s: String) = PatchNaming.findVersion(s)?.text

    @Test fun versionsFound() {
        assertEquals("v3.2", text("Pokemon Gaia v3.2.bps"))
        assertEquals("2.1.1.1", text("Unbound 2.1.1.1.ups"))
        assertEquals("Beta 3", text("Daisy Quest Beta 3.ips"))
        assertEquals("v2.0 Beta", text("Daisy Quest v2.0 Beta 1.bps"))
        assertEquals("Version 2", text("Daisy Version 2.bps"))
        assertNull(text("Pokemon Ruby 2.bps"))
        assertNull(text("Daisy Quest.bps"))
    }

    private fun cmp(a: String, b: String) = PatchNaming.compare(PatchNaming.findVersion(a)!!, PatchNaming.findVersion(b)!!)

    @Test fun versionsCompared() {
        assertEquals(1, cmp("1.10", "v1.2"))
        assertEquals(-1, cmp("v1.2", "1.10"))
        assertEquals(0, cmp("1.2", "1.2.0"))
        assertEquals(1, cmp("1.0", "Beta 3"))
        assertEquals(-1, cmp("Beta 3", "1.0"))
        assertEquals(1, cmp("Beta 4", "Beta 3"))
        assertEquals(1, cmp("v2.0 Beta 1", "1.5"))
        assertEquals(1, cmp("v2.0", "v2.0 Beta 1"))
        assertEquals(-2, cmp("Beta", "1.0"))
    }

    @Test fun recordsRoundTrip() {
        val dir = Files.createTempDirectory("patched").toFile()
        val ini = File(dir, "patched.ini")
        val gaia = PatchNaming.Record("Pokemon - Gaia.gba", "Pokemon Gaia v3.1.bps", "1".padStart(40, '0'), "v3.1", "2".padStart(40, '0'), "2026-12-14")
        assertTrue(PatchNaming.put(ini, gaia))
        assertTrue(PatchNaming.put(ini, gaia.copy(file = "Pokemon - Daisy Quest.nds", version = "")))
        assertTrue(PatchNaming.put(ini, gaia.copy(version = "v3.0")))
        val l = PatchNaming.load(ini)
        assertEquals(2, l.size)
        val g = l.first { it.file == "Pokemon - Gaia.gba" }
        assertEquals("v3.0", g.version)
        assertEquals("Pokemon Gaia v3.1.bps", g.patch)
        assertEquals("2026-12-14", g.date)
        assertFalse(PatchNaming.put(ini, gaia.copy(file = "a]\n[b")))
        assertFalse(File(dir, "patched.ini.tmp").exists())
        dir.deleteRecursively()
    }

    @Test fun newVersion() {
        assertEquals("3.2", PatchNaming.newerVersion("v3.0", "3.2"))
        assertNull(PatchNaming.newerVersion("v3.2", "3.2"))
        assertNull(PatchNaming.newerVersion("v4.0", "3.2"))
        assertNull(PatchNaming.newerVersion("", "3.2"))
        assertNull(PatchNaming.newerVersion("v1.0", ""))
        assertNotNull(PatchNaming.newerVersion("Beta 3", "1.0"))
    }
}

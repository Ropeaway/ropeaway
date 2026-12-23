package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

class EsDeExportTest {
    @get:Rule val tmp = TemporaryFolder()

    private fun esde(romDir: File): File {
        val root = tmp.newFolder("ES-DE")
        File(root, "settings").mkdirs()
        File(root, "settings/es_settings.xml").writeText(
            "<?xml version=\"1.0\"?>\n<string name=\"ROMDirectory\" value=\"${romDir.path}\" />\n",
        )
        return root
    }

    private fun rom(dir: File, rel: String) = File(dir, rel).apply { parentFile.mkdirs(); writeBytes(ByteArray(0x400)) }

    @Test fun namesAGameAndKeepsTheRest() {
        val roms = tmp.newFolder("ROMs")
        val root = esde(roms)
        val hack = rom(roms, "gba/Radical.gba")
        val kept = rom(roms, "gba/Other.gba")
        File(root, "gamelists/gba").mkdirs()
        File(root, "gamelists/gba/gamelist.xml").writeText(
            """<?xml version="1.0"?>
<alternativeEmulator>
	<label>Ropeaway (Standalone)</label>
</alternativeEmulator>
<gameList>
	<game>
		<path>./Other.gba</path>
		<name>My own name</name>
		<playcount>4</playcount>
	</game>
</gameList>
""",
        )
        val record = HashMap<String, String>()
        val r = EsDeExport.export(root, listOf(
            EsDeExport.Game(hack, "Radical Hack", desc = "A hard hack.", developer = "Someone", released = "2021"),
            EsDeExport.Game(kept, "Not mine"),
        ), record)
        assertEquals(1, r.named)
        assertEquals(1, r.described)
        assertEquals(listOf("gba"), r.systems)
        val out = File(root, "gamelists/gba/gamelist.xml").readText()
        assertTrue(out, out.contains("<label>Ropeaway (Standalone)</label>"))
        assertTrue(out.contains("<name>My own name</name>"))
        assertTrue(out.contains("<playcount>4</playcount>"))
        assertTrue(out.contains("<path>./Radical.gba</path>"))
        assertTrue(out.contains("<name>Radical Hack</name>"))
        assertTrue(out.contains("<releasedate>20210101T000000</releasedate>"))
        assertFalse(out.contains("Not mine"))
        assertEquals(1, File(root, "gamelists/gba").listFiles { f -> f.name.contains("ropeaway-backup") }!!.size)
    }

    @Test fun updatesWhatItWroteButNotWhatThePlayerChanged() {
        val roms = tmp.newFolder("ROMs")
        val root = esde(roms)
        val hack = rom(roms, "nds/Sub/Hack.nds")
        val record = HashMap<String, String>()
        EsDeExport.export(root, listOf(EsDeExport.Game(hack, "Old name")), record)
        var r = EsDeExport.export(root, listOf(EsDeExport.Game(hack, "New name")), record)
        assertEquals(1, r.named)
        val list = File(root, "gamelists/nds/gamelist.xml")
        assertTrue(list.readText().contains("<path>./Sub/Hack.nds</path>"))
        list.writeText(list.readText().replace("New name", "Player's name"))
        r = EsDeExport.export(root, listOf(EsDeExport.Game(hack, "Newer name")), record)
        assertEquals(0, r.named)
        assertTrue(list.readText().contains("Player's name"))
    }

    @Test fun coversOnlyWhereNoneAndNothingOutsideTheRomsFolder() {
        val roms = tmp.newFolder("ROMs")
        val root = esde(roms)
        val a = rom(roms, "gb/A.gb")
        val b = rom(roms, "gb/B.gb")
        val away = rom(tmp.newFolder("elsewhere"), "C.gb")
        val png = tmp.newFile("cover.png").apply { writeBytes(byteArrayOf(0x89.toByte(), 'P'.code.toByte(), 1, 2)) }
        val jpg = tmp.newFile("cover2.png").apply { writeBytes(byteArrayOf(0xFF.toByte(), 0xD8.toByte(), 1, 2)) }
        File(root, "downloaded_media/gb/covers").mkdirs()
        File(root, "downloaded_media/gb/covers/B.png").writeText("theirs")
        val r = EsDeExport.export(root, listOf(
            EsDeExport.Game(a, "A", cover = jpg), EsDeExport.Game(b, "B", cover = png), EsDeExport.Game(away, "C", cover = png),
        ), HashMap())
        assertEquals(1, r.covers)
        assertEquals(1, r.outside)
        assertTrue(File(root, "downloaded_media/gb/covers/A.jpg").isFile)
        assertEquals("theirs", File(root, "downloaded_media/gb/covers/B.png").readText())
    }

    @Test fun setupFilesOnlyWhereThereAreNone() {
        val roms = tmp.newFolder("ROMs")
        val root = esde(roms)
        val files = mapOf("es_find_rules.xml" to "<ruleList>com.ropeaway.app</ruleList>", "es_systems.xml" to "<systemList/>")
        assertTrue(EsDeExport.export(root, emptyList(), HashMap(), files).setupAdded)
        File(root, "custom_systems/es_find_rules.xml").writeText("<ruleList>mine</ruleList>")
        File(root, "custom_systems/es_systems.xml").writeText("<systemList>mine</systemList>")
        val r = EsDeExport.export(root, emptyList(), HashMap(), files)
        assertFalse(r.setupAdded)
        assertTrue(r.setupLeft)
        assertEquals("<ruleList>mine</ruleList>", File(root, "custom_systems/es_find_rules.xml").readText())
    }

    @Test fun findsTheFolderAndReadsDates() {
        val roms = tmp.newFolder("ROMs")
        val root = esde(roms)
        assertEquals(root, EsDeExport.findRoot(listOf(File(tmp.root, "nothing"), root)))
        assertEquals(roms, EsDeExport.folders(root).first)
        assertEquals("20040907T000000", EsDeExport.releaseDate("2004-09-07"))
        assertNull(EsDeExport.releaseDate("soon"))
        assertNull(EsDeExport.placeOf(roms, File(roms, "loose.gba")))
        assertEquals("gba" to "x/y.gba", EsDeExport.placeOf(roms, File(roms, "gba/x/y.gba")))
    }
}

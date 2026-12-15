package com.pokedaisy.app

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.ByteArrayOutputStream
import java.io.File
import kotlin.random.Random

/** IMPORT SAVES' converter, names and finder ([SaveImport]): the same cases as the desktop's linux/test_save_import.c. */
class SaveImportTest {
    @get:Rule
    val tmp = TemporaryFolder()

    private fun save(n: Int, seed: Int = 1): ByteArray = ByteArray(n) { 0xFF.toByte() }.also { b ->
        val r = Random(seed)
        for (i in 0 until minOf(n, 4096)) b[i] = r.nextInt(256).toByte()
    }

    private fun ok(r: SaveImport.Result): SaveImport.Result.Ok {
        assertTrue("expected Ok, got ${(r as? SaveImport.Result.Failed)?.reason}", r is SaveImport.Result.Ok)
        return r as SaveImport.Result.Ok
    }

    private fun le(v: Long, n: Int) = ByteArray(n) { ((v ushr (8 * it)) and 0xFF).toByte() }

    @Test fun plainSizesPassAsTheyAre() {
        for (n in listOf(512, 8192, 32768, 65536, 131072)) {
            val s = save(n)
            val r = ok(SaveImport.convert(SaveImport.System.GBA, s))
            assertArrayEquals(s, r.bytes)
            assertTrue(r.fixed.isEmpty())
        }
    }

    @Test fun clockAfterTheSaveIsKept() {
        val s = save(131072 + 16)
        assertArrayEquals(s, ok(SaveImport.convert(SaveImport.System.GBA, s)).bytes)
        val gb = save(32768 + 48)
        assertArrayEquals(gb, ok(SaveImport.convert(SaveImport.System.GB, gb)).bytes)
    }

    @Test fun oddSizesAreEvenedOut() {
        val long = save(65536 + 20)
        val r = ok(SaveImport.convert(SaveImport.System.GBA, long))
        assertEquals(65536, r.bytes.size)
        assertEquals(1, r.fixed.size)
        val short = save(30000)
        val p = ok(SaveImport.convert(SaveImport.System.GBA, short))
        assertEquals(32768, p.bytes.size)
        assertEquals(0xFF.toByte(), p.bytes[32767])
    }

    @Test fun emptyTinyAndHugeAreRefused() {
        assertTrue(SaveImport.convert(SaveImport.System.GBA, ByteArray(131072) { 0xFF.toByte() }) is SaveImport.Result.Failed)
        assertTrue(SaveImport.convert(SaveImport.System.GBA, ByteArray(100) { 1 }) is SaveImport.Result.Failed)
        assertTrue(SaveImport.convert(SaveImport.System.GBA, save(300000)) is SaveImport.Result.Failed)
    }

    @Test fun dsSaveTakesTheGamesSize() {
        val s = save(262144)
        assertEquals(524288, ok(SaveImport.convert(SaveImport.System.NDS, s, 524288)).bytes.size)
        val blankTail = save(1048576)
        assertEquals(524288, ok(SaveImport.convert(SaveImport.System.NDS, blankTail, 524288)).bytes.size)
        val full = ByteArray(1048576) { 7 }
        assertTrue(SaveImport.convert(SaveImport.System.NDS, full, 524288) is SaveImport.Result.Failed)
    }

    /** Boundless Black 2 (IMWE): melonDS gives its cart 1 MB, so another emulator's 512 KB save is filled out with
     * erased flash on the way in, even over a 512 KB save the game has; Black 2 itself keeps its save's size. */
    @Test fun boundlessSaveIsFilledOutToItsCart() {
        fun rom(code: String) = tmp.newFile("$code.nds").apply {
            writeBytes("POKEMON B2\u0000\u0000$code".toByteArray(Charsets.ISO_8859_1) + ByteArray(0x200 - 16))
        }
        val boundless = rom("IMWE")
        val black2 = rom("IREO")
        assertEquals(1048576, SaveImport.ndsCartSaveSize(boundless))
        assertEquals(0, SaveImport.ndsCartSaveSize(black2))
        assertEquals(0, SaveImport.ndsCartSaveSize(File(tmp.root, "missing.nds")))
        val half = save(524288).also { it[524287] = 0x5A }
        val none = File(tmp.root, "IMWE.sav")
        val r = ok(SaveImport.convertFor(boundless, half, none))
        assertEquals(1048576, r.bytes.size)
        assertArrayEquals(half, r.bytes.copyOf(524288))
        assertTrue((524288 until 1048576).all { r.bytes[it] == 0xFF.toByte() })
        assertTrue(r.fixed.single().contains("1 MB") && !r.fixed.single().contains("like your save"))
        // Over a 512 KB save the game has (one another emulator cut): still 1 MB.
        val cut = tmp.newFile("cut.sav").apply { writeBytes(save(524288, seed = 2)) }
        assertEquals(1048576, ok(SaveImport.convertFor(boundless, half, cut)).bytes.size)
        // A 1 MB one stays as it is; Black 2 keeps the size its save has.
        val whole = r.bytes.copyOf()
        val same = ok(SaveImport.convertFor(boundless, whole, none))
        assertArrayEquals(whole, same.bytes)
        assertTrue(same.fixed.isEmpty())
        assertEquals(524288, ok(SaveImport.convertFor(black2, half, cut)).bytes.size)
        assertEquals(524288, ok(SaveImport.convertFor(black2, half, none)).bytes.size)
    }

    @Test fun desmumeFooterComesOff() {
        val s = save(524288)
        val out = ByteArrayOutputStream()
        out.write(s)
        out.write("|<--Snip above here to create a raw sav by excluding this DeSmuME savedata footer:".toByteArray())
        repeat(6) { out.write(le(it.toLong(), 4)) }
        out.write("|-DESMUME SAVE-|".toByteArray())
        val r = ok(SaveImport.convert(SaveImport.System.NDS, out.toByteArray()))
        assertArrayEquals(s, r.bytes)
        assertEquals(1, r.fixed.size)
    }

    @Test fun actionReplayHeaderComesOff() {
        val s = save(524288)
        val head = ByteArray(0xA4).also { "ARDS000000000001".toByteArray().copyInto(it) }
        assertArrayEquals(s, ok(SaveImport.convert(SaveImport.System.NDS, head + s)).bytes)
    }

    private fun nocashHead(method: Int): ByteArray = ByteArray(0x48).also {
        "NocashGbaBackupMediaSavDataFile".toByteArray().copyInto(it)
        it[31] = 0x1A
        "SRAM".toByteArray().copyInto(it, 0x40)
        le(method.toLong(), 4).copyInto(it, 0x44)
    }

    @Test fun nocashPlainAndPacked() {
        val s = save(8192)
        val plain = nocashHead(0) + le(8192, 4) + s
        assertArrayEquals(s, ok(SaveImport.convert(SaveImport.System.GBA, plain)).bytes)
        // Packed: 4096 literal bytes in runs of 127, then 4096 x FF as one 80h run.
        val packed = ByteArrayOutputStream()
        packed.write(nocashHead(1)); packed.write(le(0, 4)); packed.write(le(8192, 4))
        var p = 0
        while (p < 4096) {
            val n = minOf(127, 4096 - p)
            packed.write(n); packed.write(s, p, n); p += n
        }
        packed.write(0x80); packed.write(0xFF); packed.write(le(4096, 2)); packed.write(0)
        assertArrayEquals(s, ok(SaveImport.convert(SaveImport.System.GBA, packed.toByteArray())).bytes)
    }

    @Test fun namesMatch() {
        assertEquals(3, SaveImport.nameScore("Pokemon Emerald.srm", "Pokemon Emerald.gba"))
        assertEquals(3, SaveImport.nameScore("Pokemon Emerald.gba.sav", "Pokemon Emerald.gba"))
        assertEquals(2, SaveImport.nameScore("pokemon emerald.sav", "Pokemon - Emerald Version (USA, Europe).gba"))
        assertEquals(0, SaveImport.nameScore("Pokemon Ruby.sav", "Pokemon Emerald.gba"))
        assertEquals(SaveImport.System.NDS, SaveImport.systemOf(File("a.nds")))
        assertTrue(SaveImport.isSaveFile("a.DSV"))
        assertTrue(!SaveImport.isSaveFile("a.ss1"))
    }

    @Test fun findsAndMatchesInFolders() {
        val root = tmp.newFolder()
        val ra = File(root, "RetroArch/saves/mGBA").apply { mkdirs() }
        File(ra, "Emerald.srm").writeBytes(save(131072))
        File(ra, "Emerald.ss1").writeBytes(save(1000))
        val backups = File(ra, SaveBackups.DIR_NAME).apply { mkdirs() }
        File(backups, "Emerald.srm").writeBytes(save(131072))
        val games = File(root, "roms").apply { mkdirs() }
        val emerald = File(games, "Emerald.gba").apply { writeBytes(ByteArray(16)) }
        val found = SaveImport.findAll(SaveImport.places(listOf(root), listOf(games)))
        assertEquals(1, found.size)
        assertEquals("RETROARCH", found[0].label)
        val game = SaveImport.match(found[0], listOf(emerald)) { File(games, "Emerald.sav") }
        assertNotNull(game)
        val judged = SaveImport.judge(found[0], game!!, File(games, "Emerald.sav"))
        assertEquals(SaveImport.State.NEW, judged.state)
        // Never matched to the game whose own save it is.
        assertNull(SaveImport.match(found[0], listOf(emerald)) { found[0].file })
    }
}

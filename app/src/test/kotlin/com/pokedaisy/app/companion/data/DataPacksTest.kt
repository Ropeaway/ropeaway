package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/**
 * DATA PACKS ([DataPacks], [Ed25519]): the format read line by line (as the desktop's 3ds/core/pd_pack.c reads it),
 * entries this app can't read left out whole, Ed25519 against RFC 8032's vectors and the desktop test's fixtures, a pack
 * kept only when signed and newer, an entry's config with its `set`s, and the repository's own datapacks/pack.txt.
 */
class DataPacksTest {
    @get:Rule val tmp = TemporaryFolder()

    private fun hex(s: String) = ByteArray(s.length / 2) { s.substring(2 * it, 2 * it + 2).toInt(16).toByte() }

    // A key for tests only (Ed25519 from the seed 32 x 0x42), as linux/test_datapack.c's: the same fixtures.
    private val testKey = "2152f8d19b791d24453242e15f2eab6cb7cffa7b6a5ed30097960e069881db12"
    private val packA = "ropeaway-datapack 1\nserial 100\nrom 0123456789abcdef0123456789abcdef01234567\n" +
        "title Test Hack 1.0\nengine emerald\nconfig emerald_retail\n"
    private val sigA = "6a1e306d22f9942af84e8ac5494323ada8c2983813b489e756b05b8904f2dc43ac2288559001f19e72979b99" +
        "5051745cb0e32dc55eadc49d8cc05bb1396ae70d"
    private val packB = "ropeaway-datapack 1\nserial 200\n"
    private val sigB = "80cdb509e2b3210464978eb7f57275b46b69718bc6e369295d0070a159139c8da36d04fffb9aa963fed9411d" +
        "14558cb691cd5cde04a46747306c7cbb8c6a470a"
    private val packC = "ropeaway-datapack 1\nserial 50\n"
    private val sigC = "06f96c04f1fb271e9d76893b25b2dcf643fb92d915b1e2a8cc21d387ffe5443225193e6db6f295d9b27148" +
        "130eb7fd2ba269c13e1746eeae7971c54d15180508"

    @Test
    fun rfc8032() {
        val pk1 = hex("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a")
        val sig1 = hex("e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bb" +
            "e24655141438e7a100b")
        assertTrue(Ed25519.verify(sig1, ByteArray(0), pk1))
        sig1[10] = (sig1[10].toInt() xor 1).toByte()
        assertFalse(Ed25519.verify(sig1, ByteArray(0), pk1))
        val pk2 = hex("3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c")
        val sig2 = hex("92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da085ac1e43e15996e458f3613d0f11d8c387b2eaeb43" +
            "02aeeb00d291612bb0c00")
        assertTrue(Ed25519.verify(sig2, byteArrayOf(0x72), pk2))
        assertFalse(Ed25519.verify(sig2, byteArrayOf(0x73), pk2))
    }

    @Test
    fun infoEntries() {
        val text = "ropeaway-datapack 1\nserial 5\n" +
            "info brand_new\ntitle Brand New\nnames brandnew bn\nregion Somewhere\nauthor Someone\n" +
            "tags New region, QoL\nsynopsis A game the app has no entry for yet.\n" +
            "info broken\ntitle Broken\nnames Not-Plain\nregion X\nsynopsis Y\n" +
            "rom b1d5feccdf9f1b2b025c5ff6062ce97134b1d0e7\ntitle T\nengine emerald\nconfig emerald_retail\n"
        val p = DataPacks.parse(text)!!
        assertEquals(1, p.infos.size)
        assertEquals(1, p.roms.size)
        assertEquals(1, p.skipped)
        val g = com.pokedaisy.app.companion.ui.look.RopeGameInfo.fromPack(p.infos[0])
        assertEquals("Someone", g.author)
        assertEquals(listOf("New region", "QoL"), g.tags)
        assertEquals(listOf("brandnew", "bn"), g.names)
    }

    @Test
    fun signatures() {
        assertTrue(DataPacks.signed(packA.toByteArray(), sigA, testKey))
        assertTrue(DataPacks.signed(packA.toByteArray(), "$sigA\n", testKey))
        assertFalse(DataPacks.signed(packA.dropLast(1).toByteArray(), sigA, testKey))
        assertFalse(DataPacks.signed(packB.toByteArray(), sigA, testKey))
        assertFalse(DataPacks.signed(packA.toByteArray(), "00", testKey))
        // A build without a key (all zeros) takes nothing.
        assertFalse(DataPacks.signed(packA.toByteArray(), sigA, "0".repeat(64)))
    }

    @Test
    fun versions() {
        assertTrue(DataPacks.versionCmp("0.4.8", "0.4.9") < 0)
        assertTrue(DataPacks.versionCmp("0.10.0", "0.9.9") > 0)
        assertEquals(0, DataPacks.versionCmp("1.0", "1.0.0"))
        assertTrue(DataPacks.versionCmp("dev", "9.9.9") > 0)
        assertTrue(DataPacks.versionCmp("0.5.0", "dev") < 0)
    }

    @Test
    fun parse() {
        val text = "# a comment\n" +
            "ropeaway-datapack 1\r\n" +
            "serial 1765650000\n" +
            "later-key whatever\n\n" +
            "rom 1111111111111111111111111111111111111111\n" +
            "  title Good Hack 2.0\n  engine firered\n  config firered_rev0\n" +
            "  set playerParty 0x02024284\n  set battlersCount -1\n  verified yes\n  android-kind GLAZED\n" +
            "rom 2222222222222222222222222222222222222222\n  title Odd\n  engine crystal\n  config gb_crystal\n" +
            "rom 3333333333333333333333333333333333333333\n  title No config\n  engine emerald\n" +
            "rom 4444444444444444444444444444444444444444\n  title Later\n  engine emerald\n  config emerald_retail\n  needs 9.0.0\n" +
            "rom 1111111111111111111111111111111111111111\n  title Twice\n  engine emerald\n  config emerald_retail\n" +
            "rom NOTAHASH\n  title Bad\n  engine emerald\n  config emerald_retail\n"
        val p = DataPacks.parse(text)!!
        assertEquals(1765650000L, p.serial)
        assertEquals(2, p.roms.size)
        assertEquals(4, p.skipped)
        val r = DataPacks.find(p, "1111111111111111111111111111111111111111", "0.4.9")!!
        assertEquals("Good Hack 2.0", r.title)
        assertEquals(GameKind.FIRERED, r.engine)
        assertTrue(r.verified)
        assertEquals(listOf("playerParty" to 0x02024284L, "battlersCount" to -1L), r.sets)
        assertEquals("GLAZED", r.androidKind)
        assertNull(DataPacks.find(p, "4444444444444444444444444444444444444444", "0.4.9"))
        assertNotNull(DataPacks.find(p, "4444444444444444444444444444444444444444", "9.0.0"))
        assertNotNull(DataPacks.find(p, "4444444444444444444444444444444444444444", "dev"))

        assertNull(DataPacks.parse("v1\nweek 2026-11-30\n"))
        assertNull(DataPacks.parse("ropeaway-datapack 2\nserial 5\n"))
        assertNull(DataPacks.parse("ropeaway-datapack 1\n"))
        val later = DataPacks.parse("ropeaway-datapack 1\nserial 9\nneeds 99.0\nrom 1111111111111111111111111111111111111111\n" +
            "title X\nengine emerald\nconfig emerald_retail\n")!!
        assertNull(DataPacks.find(later, "1111111111111111111111111111111111111111", "0.4.9"))
    }

    @Test
    fun configs() {
        val p = DataPacks.parse("ropeaway-datapack 1\nserial 7\nrom 1111111111111111111111111111111111111111\n" +
            "title T\nengine emerald\nconfig emerald_retail\nset playerParty 0x02024300\nset moveMask 0xFFFF\n" +
            "rom 2222222222222222222222222222222222222222\ntitle U\nengine emerald\nconfig emerald_retail\nset noSuchField 1\n" +
            "rom 3333333333333333333333333333333333333333\ntitle V\nengine emerald\nconfig no_such_config\n")!!
        val cfg = DataPacks.configFor(p.roms[0])!!
        assertEquals(0x02024300L, cfg.playerParty)
        assertEquals(0xFFFF, cfg.moveMask)
        assertEquals(NATIVE_EMERALD_RETAIL.copy(playerParty = 0x02024300L), cfg)
        assertNull(DataPacks.configFor(p.roms[1])) // a field this app lacks: the entry is left out whole
        assertNull(DataPacks.configFor(p.roms[2])) // a config it lacks: the same
    }

    @Test
    fun keep() {
        val files = tmp.newFolder()
        assertEquals(DataPacks.Kept.KEPT, DataPacks.keep(files, packA.toByteArray(), sigA, testKey))
        assertEquals(DataPacks.Kept.SAME, DataPacks.keep(files, packA.toByteArray(), sigA, testKey))
        assertEquals(DataPacks.Kept.SAME, DataPacks.keep(files, packC.toByteArray(), sigC, testKey)) // older: refused
        assertEquals(DataPacks.Kept.UNSIGNED, DataPacks.keep(files, packB.toByteArray(), sigA, testKey))
        DataPacks.load(files, true, "0.4.9", testKey)
        assertEquals(100L, DataPacks.active?.serial)
        assertNotNull(DataPacks.match("0123456789abcdef0123456789abcdef01234567"))
        DataPacks.load(files, false, "0.4.9", testKey) // DATA PACKS OFF
        assertNull(DataPacks.active)
        assertNull(DataPacks.match("0123456789abcdef0123456789abcdef01234567"))
        assertEquals(DataPacks.Kept.KEPT, DataPacks.keep(files, packB.toByteArray(), sigB, testKey))
        DataPacks.load(files, true, "0.4.9", testKey)
        assertEquals(200L, DataPacks.active?.serial)
        // A pack edited on disk afterwards no longer reads.
        File(files, "datapacks/pack.txt").appendText("rom 1234\n")
        DataPacks.load(files, true, "0.4.9", testKey)
        assertNull(DataPacks.active)
        DataPacks.load(files, false, "", testKey)
    }

    /** The repository's pack source reads here, every entry with a config this app has (the signer adds the serial). */
    @Test
    fun repositoryPack() {
        val src = File("../datapacks/pack.txt").readText()
        val withSerial = src.replaceFirst("\n", "\nserial 1\n")
        val p = DataPacks.parse(withSerial)!!
        assertEquals(0, p.skipped)
        p.roms.forEach { assertNotNull(it.title, DataPacks.configFor(it)) }
    }
}

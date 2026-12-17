package com.pokedaisy.app.n3ds

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** The 3DS wings' reader (N3dsGen6): its party cipher, the cart's text, GARC and LZ11 files, and a whole sample, on
 * bytes built here the way the games lay them out. */
class N3dsGen6Test {

    private val orders = arrayOf(
        "ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC", "BCAD", "BCDA", "BDAC", "BDCA",
        "CABD", "CADB", "CBAD", "CBDA", "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA",
    )

    private fun put16(b: ByteArray, o: Int, v: Int) { b[o] = v.toByte(); b[o + 1] = (v shr 8).toByte() }
    private fun put32(b: ByteArray, o: Int, v: Int) { put16(b, o, v); put16(b, o + 2, v ushr 16) }
    private fun le16(b: ByteArray, o: Int) = (b[o].toInt() and 0xFF) or ((b[o + 1].toInt() and 0xFF) shl 8)
    private fun putText(b: ByteArray, o: Int, s: String) { s.forEachIndexed { i, c -> put16(b, o + 2 * i, c.code) } }

    /** A party mon as the game keeps it: checksummed, its blocks shuffled, then enciphered. */
    private fun plain(ec: Int, species: Int, nickname: String, level: Int, hp: Int, maxHp: Int, egg: Boolean = false, gender: Int = 0): ByteArray {
        val p = ByteArray(N3dsGen6.PK6_PARTY)
        put32(p, 0, ec)
        put16(p, 0x08, species)
        put16(p, 0x0A, 0)
        put16(p, 0x0C, 12345)
        put16(p, 0x0E, 54321)
        put32(p, 0x18, 0x1234_5678)
        p[0x1D] = gender.toByte()
        putText(p, 0x40, nickname)
        put32(p, 0x74, if (egg) 1 shl 30 else 0)
        p[0xEC] = level.toByte()
        put16(p, 0xF0, hp)
        put16(p, 0xF2, maxHp)
        var sum = 0
        var j = 8
        while (j < N3dsGen6.PK6_STORED) { sum = (sum + le16(p, j)) and 0xFFFF; j += 2 }
        put16(p, 6, sum)
        return p
    }

    private fun encrypt(plain: ByteArray): ByteArray {
        val ec = (plain[0].toInt() and 0xFF) or ((plain[1].toInt() and 0xFF) shl 8) or
            ((plain[2].toInt() and 0xFF) shl 16) or ((plain[3].toInt() and 0xFF) shl 24)
        val shuffled = plain.copyOf()
        val order = orders[((ec ushr 13) and 31) % 24]
        for (k in 0 until 4) plain.copyInto(shuffled, 8 + 56 * k, 8 + 56 * (order[k] - 'A'), 8 + 56 * (order[k] - 'A' + 1))
        val raw = shuffled.copyOf()
        var seed = ec
        var i = 8
        while (i < N3dsGen6.PK6_PARTY) {
            if (i == N3dsGen6.PK6_STORED) seed = ec
            seed = seed * 0x41C64E6D + 0x6073
            put16(raw, i, le16(shuffled, i) xor (seed ushr 16))
            i += 2
        }
        return raw
    }

    @Test fun aPartyMonRoundTrips() {
        val p = plain(0x2B3C_4D5E, species = 25, nickname = "SPARKY", level = 37, hp = 80, maxHp = 95, gender = 2 or (3 shl 3))
        val out = N3dsGen6.decrypt(encrypt(p))!!
        assertArrayEquals(p, out)
        val m = N3dsGen6.decode(out)!!
        assertEquals(25, m.species)
        assertEquals("SPARKY", m.nickname)
        assertEquals(37, m.level)
        assertEquals(80, m.hp)
        assertEquals(95, m.maxHp)
        assertTrue(m.female)
        assertFalse(m.genderless)
        assertEquals(3, m.form)
        assertFalse(m.egg)
    }

    @Test fun everyShuffleOrderRoundTrips() {
        for (o in 0 until 32) {
            val p = plain(o shl 13 or 0x11, species = 100 + o, nickname = "M$o", level = 5, hp = 20, maxHp = 20)
            assertArrayEquals("order $o", p, N3dsGen6.decrypt(encrypt(p)))
        }
    }

    @Test fun aBadChecksumIsNoMon() {
        val raw = encrypt(plain(0x0BAD_F00D, species = 1, nickname = "X", level = 2, hp = 3, maxHp = 3))
        raw[0x30] = (raw[0x30] + 1).toByte()
        assertNull(N3dsGen6.decrypt(raw))
    }

    @Test fun anEmptySlotIsNoMon() {
        assertNull(N3dsGen6.decode(N3dsGen6.decrypt(encrypt(ByteArray(N3dsGen6.PK6_PARTY)))!!))
    }

    @Test fun anEggSaysSo() {
        assertTrue(N3dsGen6.decode(N3dsGen6.decrypt(encrypt(plain(77, 4, "EGG", 1, 1, 1, egg = true)))!!)!!.egg)
    }

    /** A Gen 6 text file: each line's characters enciphered by a key that turns 3 bits a character and grows a line. */
    private fun textFile(lines: List<IntArray>): ByteArray {
        val base = 0x10
        val table = 4 + lines.size * 8
        val size = base + table + lines.sumOf { it.size * 2 }
        val f = ByteArray(size)
        put16(f, 2, lines.size)
        put32(f, 0x0C, base)
        var key = 0x7C89
        var at = table
        lines.forEachIndexed { i, chars ->
            put32(f, base + 4 + i * 8, at)
            put16(f, base + 4 + i * 8 + 4, chars.size)
            var k = key
            chars.forEachIndexed { j, c ->
                put16(f, base + at + 2 * j, c xor k)
                k = ((k shl 3) or (k ushr 13)) and 0xFFFF
            }
            key = (key + 0x2983) and 0xFFFF
            at += chars.size * 2
        }
        return f
    }

    private fun chars(s: String) = (s.map { it.code } + 0).toIntArray()

    @Test fun textLinesAreReadInOrder() {
        val f = textFile(listOf(chars("NONE"), chars("BULBA"), chars("Abé")))
        assertEquals(listOf("NONE", "BULBA", "Abé"), N3dsGen6.textLines(f))
    }

    @Test fun textLinesLeaveVariablesAndPrivateSymbolsOut() {
        // "A", a variable (0x10, 2 words), "B", a private-use symbol, "C".
        val f = textFile(listOf(intArrayOf('A'.code, 0x10, 2, 0xBEEF, 0xCAFE, 'B'.code, 0xE07F, 'C'.code, 0)))
        assertEquals(listOf("ABC"), N3dsGen6.textLines(f))
    }

    @Test fun shortTextIsNoLines() {
        assertEquals(emptyList<String>(), N3dsGen6.textLines(ByteArray(4)))
    }

    /** A GARC holding [files], one sub-file each but the one at [twoAt], which has two (only its first is read). */
    private fun garc(files: List<ByteArray>, twoAt: Int = -1): ByteArray {
        val header = 0x1C
        val fato = 12
        val entries = files.indices.sumOf { 4 + 12 * (if (it == twoAt) 2 else 1) }
        val fatb = 12 + entries
        val data = header + fato + fatb
        val extra = if (twoAt >= 0) 3 else 0
        val b = ByteArray(data + files.sumOf { it.size } + extra)
        "CRAG".forEachIndexed { i, c -> b[i] = c.code.toByte() }
        put32(b, 4, header)
        put32(b, 0x10, data)
        "OTAF".forEachIndexed { i, c -> b[header + i] = c.code.toByte() }
        put32(b, header + 4, fato)
        val o = header + fato
        "BTAF".forEachIndexed { i, c -> b[o + i] = c.code.toByte() }
        put32(b, o + 8, files.size)
        var p = o + 12
        var at = 0
        files.forEachIndexed { i, f ->
            val two = i == twoAt
            put32(b, p, if (two) 0b101 else 1); p += 4
            put32(b, p, at); put32(b, p + 4, at + f.size); put32(b, p + 8, f.size); p += 12
            f.copyInto(b, data + at)
            at += f.size
            if (two) { put32(b, p, at); put32(b, p + 4, at + extra); put32(b, p + 8, extra); p += 12; at += extra }
        }
        return b
    }

    @Test fun garcFilesAreEachFilesFirstPart() {
        val a = byteArrayOf(1, 2, 3)
        val bb = byteArrayOf(4, 5)
        val c = byteArrayOf(6)
        val files = N3dsGen6.garcFiles(garc(listOf(a, bb, c), twoAt = 1))
        assertEquals(3, files.size)
        assertArrayEquals(a, files[0])
        assertArrayEquals(bb, files[1])
        assertArrayEquals(c, files[2])
    }

    @Test fun notAGarcIsNoFiles() {
        assertEquals(0, N3dsGen6.garcFiles(ByteArray(64)).size)
    }

    @Test fun lz11Unpacks() {
        // "ABC" as literals, then 6 bytes back 3 (a short copy), then a literal "!".
        val packed = byteArrayOf(0x11, 10, 0, 0, 0x10, 'A'.code.toByte(), 'B'.code.toByte(), 'C'.code.toByte(), 0x50, 0x02, '!'.code.toByte())
        assertArrayEquals("ABCABCABC!".toByteArray(), N3dsGen6.lz11(packed))
    }

    @Test fun lz11LongCopy() {
        // "Z", then 0x11 + 3 bytes back 1 (the middle-length copy): 21 Zs.
        val packed = byteArrayOf(0x11, 21, 0, 0, 0x40, 'Z'.code.toByte(), 0x00, 0x30, 0x00)
        assertArrayEquals(ByteArray(21) { 'Z'.code.toByte() }, N3dsGen6.lz11(packed))
    }

    @Test fun lz11RefusesBadStreams() {
        assertNull(N3dsGen6.lz11(byteArrayOf(0x10, 1, 0, 0, 0, 1)))
        // A copy from before the start.
        assertNull(N3dsGen6.lz11(byteArrayOf(0x11, 4, 0, 0, 0x80.toByte(), 0x30, 0x05)))
    }

    @Test fun aSampleIsThePartyTrainerBagAndZone() {
        val c = N3dsGen6.CONFIG_X
        val r = N3dsGen6.ranges(c)
        val lengths = r.filterIndexed { i, _ -> i % 2 == 1 }
        val b = ByteArray(lengths.sum())
        val empty = encrypt(ByteArray(N3dsGen6.PK6_PARTY))
        for (slot in 0 until 6) {
            val raw = when (slot) {
                0 -> encrypt(plain(0x0102_0304, 150, "", 70, 200, 210))
                1 -> encrypt(plain(0x7766_5544, 7, "SHELL", 12, 0, 33))
                else -> empty
            }
            val base = slot * c.partyStride
            raw.copyInto(b, base, 0, N3dsGen6.PK6_STORED)
            raw.copyInto(b, base + c.partyStatsAt, N3dsGen6.PK6_STORED, N3dsGen6.PK6_PARTY)
        }
        val status = lengths[0]
        b[status + c.languageAt] = 5
        putText(b, status + c.nameAt, "SERENA")
        val bag = status + lengths[1]
        // Three items in the first pocket, one in the second.
        for (i in 0 until 3) put32(b, bag + i * 4, ((i + 1) shl 16) or (10 + i))
        put32(b, bag + lengths[2], 0x0001_0000 or 400)
        val zone = b.size - 2
        put16(b, zone, 42)

        val s = N3dsGen6.read(c, b)
        assertTrue(s.valid)
        assertEquals(listOf(150, 7), s.party.map { it.species })
        assertEquals("SHELL", s.party[1].nickname)
        assertEquals(0, s.party[1].hp)
        assertEquals("SERENA", s.trainer)
        assertEquals(5, s.language)
        assertEquals(4, s.bagItems)
        // The companion panel's BAG: each entry's id, count and pocket (the first pocket items, the second key items).
        assertEquals(
            listOf(N3dsGen6.Item(10, 1, 0), N3dsGen6.Item(11, 2, 0), N3dsGen6.Item(12, 3, 0), N3dsGen6.Item(400, 1, 1)),
            s.bag,
        )
        assertEquals(42, s.zone)
    }

    @Test fun tablesNameItemsAndLeaveUnknownOnesOut() {
        val t = N3dsGen6.Tables(listOf("", "ONE"), emptyList(), IntArray(0), items = listOf("", "BALL", ""))
        assertEquals("BALL", t.item(1))
        assertNull(t.item(0))
        assertNull(t.item(2))
        assertNull(t.item(99))
        assertNull(N3dsGen6.Tables(emptyList(), emptyList(), IntArray(0)).item(1))
    }

    @Test fun everyGameKnowsItsItemNames() {
        for (l in listOf(N3dsGen6.XY, N3dsGen6.ORAS, N3dsGen6.SM, N3dsGen6.USUM)) assertTrue(l.itemsFile >= 0)
    }

    @Test fun shortBytesAreNoSample() {
        assertFalse(N3dsGen6.read(N3dsGen6.CONFIG_ORAS, ByteArray(16)).valid)
        assertFalse(N3dsGen6.read(N3dsGen6.CONFIG_ORAS, null).valid)
    }

    @Test fun rangesCoverPartyStatusPocketsAndZone() {
        val c = N3dsGen6.CONFIG_SM
        val r = N3dsGen6.ranges(c)
        assertEquals(2 * (3 + c.pockets.size), r.size)
        assertEquals(c.party, r[0])
        assertEquals(c.partyStride * 6, r[1])
        assertEquals(c.myStatus, r[2])
        assertEquals(c.bag + c.pockets[1].offset, r[6])
        assertEquals(c.zone, r[r.size - 2])
        assertEquals(2, r[r.size - 1])
    }

    @Test fun gameLayoutsKnowTheirTitles() {
        assertEquals(N3dsGen6.CONFIG_ORAS, N3dsGen6.configFor(N3dsCart.POKEMON_OR_USA))
        assertEquals(N3dsGen6.ORAS, N3dsGen6.layoutFor(N3dsCart.POKEMON_OR_USA))
        assertEquals(N3dsGen6.USUM, N3dsGen6.layoutFor(N3dsCart.POKEMON_PRISMATIC_MOON))
        assertEquals(N3dsGen6.XY, N3dsGen6.layoutFor(N3dsCart.POKEMON_Y_LEGACY))
        assertNull(N3dsGen6.configFor(0L))
        assertNull(N3dsGen6.layoutFor(0L))
    }
}

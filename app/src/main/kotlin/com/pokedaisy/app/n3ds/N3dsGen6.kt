package com.pokedaisy.app.n3ds

import java.io.File
import java.io.RandomAccessFile

/**
 * What the 3DS games' wing panels show (WINGS, TOUCH IN WING): the party, the trainer, the place and the bag, read from
 * the running game's memory ([N3dsNative.readMemory]), and the names and party icons read from the player's own cart
 * (its RomFS, GARC archives and text files), never bundled. The desktop's linux/n3ds/gen6.cpp in Kotlin (which ported
 * upstream PokeDaisy's Gen6Reader.kt and Gen6Text.kt to C++, then mapped X / Y Legacy, Rising Ruby / Sinking Sapphire,
 * Ultra Sun / Ultra Moon and Prismatic Moon): the same addresses, records and archive paths. Pure but for the cart's
 * file, so N3dsGen6Test checks it on made-up records.
 */
object N3dsGen6 {
    // ---- where a cart keeps what's read from it ----

    enum class Family { XY, ORAS, SM }

    class Layout(
        val family: Family,
        /** By the save's language (MyStatus' byte: 1 Japanese, 2 English, 3 French, 4 Italian, 5 German, 7 Spanish,
         * 8 Korean): its text archive's number; -1 none (English's then). */
        private val textArchives: IntArray,
        val speciesFile: Int,
        val placesFile: Int,
        /** The zones' records ([zoneRecordsFile] of it, negative from the end; LZ11-packed in Gen 7); null: no PLACE. */
        val zonesPath: String?,
        val zoneRecordsFile: Int,
        val maxSpecies: Int,
        /** The party icons' archive (X / ORAS: CLIM; Gen 7: a BFLIM stored turned). */
        val iconPath: String,
        val textPrefix: String,
        val zoneRecord: Int,
        val zonePlaceMask: Int,
        /** The icon table by species (0 the egg's); null: no icons yet. */
        val icons: IntArray?,
        /** The item names' text file (the companion's BAG; the desktop's itemsFile); -1 none. */
        val itemsFile: Int = -1,
    ) {
        val gen7 get() = family == Family.SM

        /** The egg's slot in [loadIcons]' list (after the last species). */
        val eggIcon get() = maxSpecies + 1

        fun textArchive(language: Int): String {
            val n = textArchives.getOrNull(language)?.takeIf { it >= 0 } ?: textArchives[2]
            return textPrefix + n
        }
    }

    val XY = Layout(Family.XY, intArrayOf(-1, 3, 4, 5, 6, 7, -1, 8, 9), 80, 72, "a/0/1/2", -1, 721, "a/0/9/3", "a/0/7/", 0x38, 0x1FF, N3dsIconTables.XY, itemsFile = 96)
    val ORAS = Layout(Family.ORAS, intArrayOf(-1, 2, 3, 4, 5, 6, -1, 7, 8), 98, 90, "a/0/1/3", -2, 721, "a/0/9/1", "a/0/7/", 0x38, 0x1FF, N3dsIconTables.ORAS, itemsFile = 114)
    /** Sun / Moon: text a/0/3/<n> (Chinese has no archive here, English stands in), 0x54-byte zone records, BFLIM icons. */
    val SM = Layout(Family.SM, intArrayOf(-1, 1, 2, 3, 4, 5, -1, 6, 7), 55, 67, "a/0/7/7", 0, 807, "a/0/6/2", "a/0/3/", 0x54, 0xFFFF, N3dsIconTables.SM, itemsFile = 36)
    /** Ultra Sun / Ultra Moon: Sun / Moon's paths with their own text files; zones and icons not mapped yet. */
    val USUM = Layout(Family.SM, intArrayOf(-1, 1, 2, 3, 4, 5, -1, 6, 7), 60, 72, null, 0, 807, "a/0/6/2", "a/0/3/", 0x54, 0xFFFF, null, itemsFile = 40)

    // ---- where the running game keeps the party, the trainer, the bag and the zone ----

    /** A bag pocket in memory; [pocket] the companion's (0 items, 1 key items, 2 TMs / HMs, 3 medicine, 4 berries: the
     * desktop's Gen6Pocket ids). */
    class Pocket(val offset: Int, val capacity: Int, val pocket: Int = 0)

    class Config(
        val party: Int, val partyStride: Int, val partyStatsAt: Int, val myStatus: Int, val bag: Int, val zone: Int,
        val pockets: List<Pocket>,
        val languageAt: Int = 0x2D, val nameAt: Int = 0x48,
        /** u32 entries: the item the low 10 bits, the count the next 10 (Gen 6: u16 item, u16 count). */
        val bagGen7: Boolean = false,
    )

    private val POCKETS_XY = listOf(Pocket(0x400, 400, 0), Pocket(0xA40, 96, 1), Pocket(0xBC0, 106, 2), Pocket(0xD68, 64, 3), Pocket(0xE68, 64, 4))
    val CONFIG_X = Config(0x08CE1CE8, 0x1E4, 0x158, 0x08C79C2C, 0x08C67154, 0x08C6709E, POCKETS_XY)
    /** X / Y Legacy 1.0: X's update 1.5 code, the save's blocks 0x10 later. */
    val CONFIG_X_LEGACY = Config(0x08CE1CF8, 0x1E4, 0x158, 0x08C79C3C, 0x08C67164, 0x08C670AE, POCKETS_XY)
    val CONFIG_ORAS = Config(0x08CF727C, 0x1E4, 0x158, 0x08C7D350, 0x08C6A880, 0x08C6A7B2, POCKETS_XY)
    val CONFIG_SM = Config(
        0x34195E10, 0x1E4, 0x158, 0x330D67D0, 0x330D5934, 0x300019AC,
        listOf(Pocket(0x000, 430, 0), Pocket(0x6B8, 184, 1), Pocket(0x998, 108, 2), Pocket(0xB48, 64, 3), Pocket(0xC48, 72, 4), Pocket(0xD68, 30, 1)),
        languageAt = 0x35, nameAt = 0x38, bagGen7 = true,
    )
    val CONFIG_USUM = Config(
        0x33F7FA44, 0x1E4, 0x158, 0x33012818, 0x33011934, 0x300019CC,
        listOf(Pocket(0x000, 427, 0), Pocket(0x6AC, 198, 1), Pocket(0x9C4, 108, 2), Pocket(0xB74, 60, 3), Pocket(0xC64, 67, 4), Pocket(0xD70, 35, 1)),
        languageAt = 0x35, nameAt = 0x38, bagGen7 = true,
    )

    /** The game's config for a title id; null for a game the panels can't read yet. */
    fun configFor(titleId: Long): Config? = when (titleId) {
        N3dsCart.POKEMON_X_USA, N3dsCart.POKEMON_Y_USA -> CONFIG_X
        N3dsCart.POKEMON_X_LEGACY, N3dsCart.POKEMON_Y_LEGACY -> CONFIG_X_LEGACY
        N3dsCart.POKEMON_OR_USA, N3dsCart.POKEMON_AS_USA, N3dsCart.POKEMON_RISING_RUBY, N3dsCart.POKEMON_SINKING_SAPPHIRE -> CONFIG_ORAS
        N3dsCart.POKEMON_SUN_USA, N3dsCart.POKEMON_MOON_USA -> CONFIG_SM
        N3dsCart.POKEMON_US_USA, N3dsCart.POKEMON_UM_USA, N3dsCart.POKEMON_PRISMATIC_MOON -> CONFIG_USUM
        else -> null
    }

    fun layoutFor(titleId: Long): Layout? = when (configFor(titleId)) {
        null -> null
        CONFIG_ORAS -> ORAS
        CONFIG_SM -> SM
        CONFIG_USUM -> USUM
        else -> XY
    }

    // ---- the running game ----

    const val PK6_STORED = 0xE8
    const val PK6_PARTY = 0x104
    private const val STATUS_BYTES = 0x170

    data class Mon(
        val species: Int, val nickname: String, val level: Int, val hp: Int, val maxHp: Int, val status: Int,
        val egg: Boolean, val female: Boolean, val genderless: Boolean, val shiny: Boolean, val heldItem: Int, val form: Int,
    )

    /** A bag entry: the item's id, how many, and its pocket ([Pocket.pocket]). */
    data class Item(val id: Int, val count: Int, val pocket: Int)

    data class Sample(
        val party: List<Mon> = emptyList(), val bagItems: Int = 0, val trainer: String = "", val language: Int = 2,
        val zone: Int = -1, val valid: Boolean = false,
        /** Every bag entry, pocket by pocket ([bagItems] of them). */
        val bag: List<Item> = emptyList(),
    )

    /** The memory [read] takes, as [N3dsNative.readMemory]'s (address, length) pairs: the party, MyStatus, each pocket
     * and the zone. */
    fun ranges(c: Config): IntArray {
        val r = ArrayList<Int>()
        r += c.party; r += c.partyStride * 6
        r += c.myStatus; r += STATUS_BYTES
        for (p in c.pockets) { r += c.bag + p.offset; r += p.capacity * 4 }
        r += c.zone; r += 2
        return r.toIntArray()
    }

    /** [ranges]' bytes, one after another, as the party, trainer, bag and zone; not [Sample.valid] when they're short. */
    fun read(c: Config, bytes: ByteArray?): Sample {
        val need = ranges(c).filterIndexed { i, _ -> i % 2 == 1 }.sum()
        if (bytes == null || bytes.size < need) return Sample()
        var at = 0
        val party = ArrayList<Mon>()
        for (slot in 0 until 6) {
            val base = at + slot * c.partyStride
            val raw = ByteArray(PK6_PARTY)
            bytes.copyInto(raw, 0, base, base + PK6_STORED)
            bytes.copyInto(raw, PK6_STORED, base + c.partyStatsAt, base + c.partyStatsAt + PK6_PARTY - PK6_STORED)
            val plain = decrypt(raw) ?: continue
            val m = decode(plain) ?: continue
            if (m.level in 1..100) party += m
        }
        at += c.partyStride * 6
        val language = bytes[at + c.languageAt].toInt() and 0xFF
        val trainer = utf16(bytes, at + c.nameAt, 13)
        at += STATUS_BYTES
        val bag = ArrayList<Item>()
        for (p in c.pockets) {
            for (i in 0 until p.capacity) {
                val v = le32(bytes, at + i * 4)
                val id = if (c.bagGen7) v and 0x3FF else v and 0xFFFF
                if (id == 0) break
                bag += Item(id, if (c.bagGen7) (v ushr 10) and 0x3FF else v ushr 16, p.pocket)
            }
            at += p.capacity * 4
        }
        var zone = le16(bytes, at)
        if (c.bagGen7 && zone == 0) zone = -1   // Gen 7's live zone reads 0 in cutscenes
        return Sample(party, bag.size, trainer, language, zone, valid = true, bag = bag)
    }

    private val ORDERS = arrayOf(
        "ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC", "BCAD", "BCDA", "BDAC", "BDCA",
        "CABD", "CADB", "CBAD", "CBDA", "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA",
    )

    /** A PK6 / PK7 (party stats included) decrypted and unshuffled; null when its checksum is off. */
    fun decrypt(raw: ByteArray): ByteArray? {
        if (raw.size < PK6_PARTY) return null
        val ec = le32(raw, 0)
        val dec = raw.copyOf(PK6_PARTY)
        var seed = ec
        var i = 8
        while (i < PK6_PARTY) {
            if (i == PK6_STORED) seed = ec   // the party stats: the cipher started again
            seed = seed * 0x41C64E6D + 0x6073
            val v = le16(raw, i) xor (seed ushr 16)
            dec[i] = v.toByte()
            dec[i + 1] = (v shr 8).toByte()
            i += 2
        }
        val out = dec.copyOf()
        val order = ORDERS[((ec ushr 13) and 31) % 24]
        for (k in 0 until 4) dec.copyInto(out, 8 + 56 * (order[k] - 'A'), 8 + 56 * k, 8 + 56 * (k + 1))
        var sum = 0
        var j = 8
        while (j < PK6_STORED) { sum = (sum + le16(out, j)) and 0xFFFF; j += 2 }
        return if (sum == le16(out, 6)) out else null
    }

    /** A decrypted PK6 as a [Mon]; null for an empty slot. */
    fun decode(p: ByteArray): Mon? {
        val species = le16(p, 0x08)
        if (species == 0) return null
        val pid = le32(p, 0x18)
        val tid = le16(p, 0x0C)
        val sid = le16(p, 0x0E)
        val iv = le32(p, 0x74)
        val gender = p[0x1D].toInt() and 0xFF
        return Mon(
            species = species,
            nickname = utf16(p, 0x40, 12),
            level = p[0xEC].toInt() and 0xFF,
            hp = le16(p, 0xF0),
            maxHp = le16(p, 0xF2),
            status = le32(p, 0xE8),
            egg = (iv ushr 30) and 1 != 0,
            female = gender and 2 != 0,
            genderless = gender and 4 != 0,
            shiny = ((tid xor sid xor (pid ushr 16) xor (pid and 0xFFFF)) and 0xFFFF) < 16,
            heldItem = le16(p, 0x0A),
            form = gender shr 3,
        )
    }

    // ---- the cart ----

    /** The names the panels use, from the cart in the save's language: species and places, and each zone's place. */
    class Tables(val species: List<String>, val places: List<String>, val zonePlaces: IntArray, val items: List<String> = emptyList()) {
        fun species(id: Int): String? = species.getOrNull(id)?.takeIf { it.isNotEmpty() }
        fun item(id: Int): String? = items.getOrNull(id)?.takeIf { it.isNotEmpty() }
        fun place(zone: Int): String? = zonePlaces.getOrNull(zone)?.let { places.getOrNull(it) }?.takeIf { it.isNotEmpty() }
    }

    /** [cart]'s tables in [language]; null when the cart can't be read that far. */
    fun loadTables(cart: File, layout: Layout, language: Int): Tables? = runCatching {
        RomFs.open(cart)?.use { fs ->
            val text = fs.read(layout.textArchive(language))?.let(::garcFiles) ?: return@use null
            fun lines(file: Int) = text.getOrNull(file)?.let(::textLines).orEmpty()
            val species = lines(layout.speciesFile)
            if (species.isEmpty()) return@use null
            var zones = IntArray(0)
            layout.zonesPath?.let(fs::read)?.let(::garcFiles)?.let { files ->
                val at = if (layout.zoneRecordsFile < 0) files.size + layout.zoneRecordsFile else layout.zoneRecordsFile
                val f = files.getOrNull(at)
                if (f != null) {
                    val all = if (f.isNotEmpty() && f[0].toInt() == 0x11) lz11(f) else f
                    if (all != null && all.isNotEmpty() && all.size % layout.zoneRecord == 0)
                        zones = IntArray(all.size / layout.zoneRecord) { z -> le16(all, z * layout.zoneRecord + 0x1C) and layout.zonePlaceMask }
                }
            }
            Tables(species, lines(layout.placesFile), zones, if (layout.itemsFile >= 0) lines(layout.itemsFile) else emptyList())
        }
    }.getOrNull()

    /** The party icons by species (1..[Layout.maxSpecies], [Layout.eggIcon] the egg's), each 32 x 32 ARGB (the icon's
     * middle 32 columns, its 30 rows 2 down, as the desktop's DS companion draws them); null where there's none. Null
     * when the cart's archive can't be read. */
    fun loadIcons(cart: File, layout: Layout): Array<IntArray?>? = runCatching {
        val table = layout.icons ?: return@runCatching null
        val files = RomFs.open(cart)?.use { it.read(layout.iconPath) }?.let(::garcFiles)?.takeIf { it.isNotEmpty() } ?: return@runCatching null
        val egg = layout.eggIcon
        Array(egg + 1) { species ->
            if (species == 0) return@Array null
            val at = if (species == egg) 0 else species
            val index = table.getOrNull(at) ?: return@Array null
            val file = files.getOrNull(index) ?: return@Array null
            val icon = (if (layout.gen7) gen7Icon(file) else gen6Icon(file)) ?: return@Array null
            IntArray(32 * 32).also { sq -> for (y in 0 until 30) for (x in 0 until 32) sq[(y + 2) * 32 + x] = icon[y * 40 + x + 4] }
        }
    }.getOrNull()

    /** A decrypted cart image's RomFS (NCSD, the first NCCH partition, IVFC level 3): files by path ("a/0/7/4"). */
    class RomFs private constructor(private val f: RandomAccessFile, private val dirs: ByteArray, private val files: ByteArray, private val data: Long) : AutoCloseable {
        override fun close() = f.close()

        /** The file at [path], whole; null when there's none. */
        fun read(path: String): ByteArray? {
            val (at, size) = find(path) ?: return null
            if (size > 256L shl 20) return null
            return readAt(f, at, size.toInt())
        }

        private fun nameIs(meta: ByteArray, o: Int, lenOff: Int, want: String): Boolean {
            if (o + lenOff + 4 > meta.size) return false
            val len = le32(meta, o + lenOff)
            if (len != want.length * 2 || o + lenOff + 4 + len > meta.size) return false
            for (i in want.indices) if (le16(meta, o + lenOff + 4 + 2 * i) != want[i].code) return false
            return true
        }

        private fun find(path: String): Pair<Long, Long>? {
            val parts = path.split('/').filter { it.isNotEmpty() }
            var dir = 0
            for ((i, part) in parts.withIndex()) {
                if (dir < 0 || dir + 0x18 > dirs.size) return null
                if (i == parts.size - 1) {
                    var file = le32(dirs, dir + 0x0C)
                    var guard = 0
                    while (file != NONE && guard++ < 100_000) {
                        if (file < 0 || file + 0x20 > files.size) return null
                        if (nameIs(files, file, 0x1C, part)) return (data + le64(files, file + 0x08)) to le64(files, file + 0x10)
                        file = le32(files, file + 0x04)
                    }
                    return null
                }
                var child = le32(dirs, dir + 0x08)
                var guard = 0
                while (child != NONE && guard++ < 100_000 && !nameIs(dirs, child, 0x14, part)) {
                    if (child < 0 || child + 0x18 > dirs.size) return null
                    child = le32(dirs, child + 0x04)
                }
                if (child == NONE) return null
                dir = child
            }
            return null
        }

        companion object {
            private const val NONE = -1

            /** Null when [cart] isn't a decrypted cart with a RomFS. */
            fun open(cart: File): RomFs? {
                val f = runCatching { RandomAccessFile(cart, "r") }.getOrNull() ?: return null
                val fs = runCatching { openOn(f) }.getOrNull()
                if (fs == null) f.close()
                return fs
            }

            private fun openOn(f: RandomAccessFile): RomFs? {
                val h = readAt(f, 0, 0x200) ?: return null
                if (!tag(h, 0x100, "NCSD")) return null
                val part0 = (le32(h, 0x120).toLong() and 0xFFFFFFFFL) * 0x200
                val n = readAt(f, part0, 0x200) ?: return null
                if (!tag(n, 0x100, "NCCH") || n[0x18F].toInt() and 0x04 == 0) return null
                val romfsUnits = le32(n, 0x1B0).toLong() and 0xFFFFFFFFL
                if (romfsUnits == 0L) return null
                val romfs = part0 + romfsUnits * 0x200
                val iv = readAt(f, romfs, 0x60) ?: return null
                if (!tag(iv, 0, "IVFC")) return null
                val master = le32(iv, 8).toLong() and 0xFFFFFFFFL
                val shift = le32(iv, 0x4C)
                if (shift !in 0..24) return null
                val block = 1L shl shift
                val level3 = romfs + (0x60 + master + block - 1) / block * block
                val l3 = readAt(f, level3, 0x28) ?: return null
                val dirSize = le32(l3, 0x10)
                val fileSize = le32(l3, 0x20)
                if (dirSize !in 0..(16 shl 20) || fileSize !in 0..(16 shl 20)) return null
                val dirs = readAt(f, level3 + le32(l3, 0x0C), dirSize) ?: return null
                val files = readAt(f, level3 + le32(l3, 0x1C), fileSize) ?: return null
                return RomFs(f, dirs, files, level3 + le32(l3, 0x24))
            }

            private fun tag(b: ByteArray, o: Int, s: String) = s.indices.all { b[o + it].toInt() == s[it].code }

            private fun readAt(f: RandomAccessFile, at: Long, n: Int): ByteArray? {
                if (at < 0 || n < 0 || at + n > f.length()) return null
                val b = ByteArray(n)
                f.seek(at)
                f.readFully(b)
                return b
            }
        }
    }

    /** A GARC's files (each one's first sub-file), in order; empty when it isn't one. */
    fun garcFiles(b: ByteArray): List<ByteArray> {
        if (b.size < 0x1C || !(b[0].toInt() == 'C'.code && b[1].toInt() == 'R'.code && b[2].toInt() == 'A'.code && b[3].toInt() == 'G'.code)) return emptyList()
        val headerSize = le32(b, 4)
        val dataOff = le32(b, 0x10).toLong() and 0xFFFFFFFFL
        var o = headerSize
        if (o < 0 || o + 8 > b.size || String(b, o, 4, Charsets.ISO_8859_1) != "OTAF") return emptyList()
        o += le32(b, o + 4)
        if (o < 0 || o + 12 > b.size || String(b, o, 4, Charsets.ISO_8859_1) != "BTAF") return emptyList()
        val count = le32(b, o + 8)
        var p = o + 12
        val out = ArrayList<ByteArray>()
        var i = 0
        while (i < count && p + 4 <= b.size) {
            val bits = le32(b, p)
            p += 4
            var first = ByteArray(0)
            var got = false
            for (bit in 0 until 32) if ((bits ushr bit) and 1 != 0) {
                if (p + 12 > b.size) return emptyList()
                val start = dataOff + (le32(b, p).toLong() and 0xFFFFFFFFL)
                val end = dataOff + (le32(b, p + 4).toLong() and 0xFFFFFFFFL)
                p += 12
                if (!got && end >= start && end <= b.size) first = b.copyOfRange(start.toInt(), end.toInt())
                got = true
            }
            out += first
            i++
        }
        return out
    }

    /** A Gen 6 text file's lines, the game's variables (0x10, a count, its words) and private symbols left out. */
    fun textLines(f: ByteArray): List<String> {
        if (f.size < 0x10) return emptyList()
        val lines = le16(f, 2)
        val base = le32(f, 0x0C)
        var key = 0x7C89
        val out = ArrayList<String>(lines)
        for (i in 0 until lines) {
            val entry = base + 4 + i * 8
            if (entry < 0 || entry + 6 > f.size) break
            val off = base + le32(f, entry)
            val len = le16(f, entry + 4)
            val chars = IntArray(len)
            var k = key
            for (j in 0 until len) {
                if (off + 2 * j + 2 > f.size) break
                chars[j] = le16(f, off + 2 * j) xor k
                k = ((k shl 3) or (k ushr 13)) and 0xFFFF
            }
            key = (key + 0x2983) and 0xFFFF
            val s = StringBuilder()
            var j = 0
            while (j < len) {
                val c = chars[j]
                if (c == 0) break
                if (c == 0x10) { j += 2 + (if (j + 1 < len) chars[j + 1] else 0); continue }
                if (c < 0xE000 || c >= 0xF900) s.append(c.toChar())
                j++
            }
            out += s.toString()
        }
        return out
    }

    /** An LZ11 stream (0x11, its size, then flagged blocks) unpacked; null when it isn't one. */
    fun lz11(input: ByteArray): ByteArray? {
        fun u(i: Int) = input[i].toInt() and 0xFF
        if (input.size < 4 || u(0) != 0x11) return null
        var size = u(1) or (u(2) shl 8) or (u(3) shl 16)
        var at = 4
        if (size == 0) {
            if (input.size < 8) return null
            size = le32(input, 4)
            at = 8
        }
        if (size !in 0..(16 shl 20)) return null
        val out = ByteArray(size)
        var n = 0
        while (n < size && at < input.size) {
            val flags = u(at++)
            for (bit in 7 downTo 0) {
                if (n >= size) break
                if ((flags shr bit) and 1 == 0) {
                    if (at >= input.size) return null
                    out[n++] = input[at++]
                    continue
                }
                if (at + 1 >= input.size) return null
                val b0 = u(at)
                val len: Int
                val disp: Int
                when (b0 shr 4) {
                    0 -> {
                        if (at + 2 >= input.size) return null
                        len = (((b0 and 0xF) shl 4) or (u(at + 1) shr 4)) + 0x11
                        disp = (((u(at + 1) and 0xF) shl 8) or u(at + 2)) + 1
                        at += 3
                    }
                    1 -> {
                        if (at + 3 >= input.size) return null
                        len = (((b0 and 0xF) shl 12) or (u(at + 1) shl 4) or (u(at + 2) shr 4)) + 0x111
                        disp = (((u(at + 2) and 0xF) shl 8) or u(at + 3)) + 1
                        at += 4
                    }
                    else -> {
                        len = (b0 shr 4) + 1
                        disp = (((b0 and 0xF) shl 8) or u(at + 1)) + 1
                        at += 2
                    }
                }
                if (disp > n) return null
                for (c in 0 until len) { if (n >= size) break; out[n] = out[n - disp]; n++ }
            }
        }
        return if (n == size) out else null
    }

    private fun c5(v: Int) = (v and 31) * 255 / 31
    private fun rgba5551(v: Int) = if (v and 1 != 0) (0xFF shl 24) or (c5(v shr 11) shl 16) or (c5(v shr 6) shl 8) or c5(v shr 1) else 0

    /** One X / ORAS party icon (compressed or not: u16, u16 colour count, RGBA5551 colours, then 4- or 8-bit pixels in
     * Morton tiles over 64 x 32) as 40 x 30 ARGB; null when it isn't one. */
    fun gen6Icon(file: ByteArray): IntArray? {
        val d = if (file.isNotEmpty() && file[0].toInt() == 0x11) lz11(file) ?: return null else file
        if (d.size < 4) return null
        val n = le16(d, 2)
        if (n == 0 || n > 256 || d.size < 4 + 2 * n) return null
        val wide = n > 16
        val pal = IntArray(n) { rgba5551(le16(d, 4 + 2 * it)) }
        val base = 4 + 2 * n
        val img = IntArray(40 * 30)
        for (t in 0 until 32) {
            val tx = t % 8 * 8
            val ty = t / 8 * 8
            for (i in 0 until 64) {
                val k = if (wide) base + t * 64 + i else base + t * 32 + i / 2
                val byte = if (k < d.size) d[k].toInt() and 0xFF else 0
                val idx = if (wide) byte else if (i and 1 != 0) byte and 0xF else byte shr 4
                val x = tx + ((i and 1) or ((i shr 1) and 2) or ((i shr 2) and 4))
                val y = ty + (((i shr 1) and 1) or ((i shr 2) and 2) or ((i shr 3) and 4))
                if (x < 40 && y < 30 && idx < n) img[y * 40 + x] = pal[idx]
            }
        }
        return img
    }

    /** One Gen 7 party icon (a BFLIM, 64 x 32 RGBA5551 stored turned, then a "FLIM" footer) as 40 x 30 ARGB. */
    fun gen7Icon(file: ByteArray): IntArray? {
        val d = if (file.isNotEmpty() && file[0].toInt() == 0x11) lz11(file) ?: return null else file
        if (d.size < 0x1028 || String(d, d.size - 0x28, 4, Charsets.ISO_8859_1) != "FLIM") return null
        fun stored(y: Int, x: Int): Int {
            val t = y / 8 * 4 + x / 8
            val ix = x % 8
            val iy = y % 8
            var i = 0
            for (bit in 0 until 3) i = i or (((ix shr bit) and 1) shl (2 * bit)) or (((iy shr bit) and 1) shl (2 * bit + 1))
            return rgba5551(le16(d, (t * 64 + i) * 2))
        }
        return IntArray(40 * 30) { stored(it % 40 + 12, 30 - it / 40) }
    }

    // ---- bytes ----

    private fun le16(b: ByteArray, o: Int) = (b[o].toInt() and 0xFF) or ((b[o + 1].toInt() and 0xFF) shl 8)
    private fun le32(b: ByteArray, o: Int) = le16(b, o) or (le16(b, o + 2) shl 16)
    private fun le64(b: ByteArray, o: Int) = (le32(b, o).toLong() and 0xFFFFFFFFL) or (le32(b, o + 4).toLong() shl 32)

    /** A UTF-16 name (up to [n] characters, ended by 0); the games' private symbols (U+E000..) left out. */
    private fun utf16(b: ByteArray, o: Int, n: Int): String {
        val s = StringBuilder()
        for (i in 0 until n) {
            val c = le16(b, o + 2 * i)
            if (c == 0) break
            if (c in 0xE000 until 0xF900) continue
            s.append(c.toChar())
        }
        return s.toString()
    }
}

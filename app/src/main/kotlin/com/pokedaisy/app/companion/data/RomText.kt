package com.pokedaisy.app.companion.data

/**
 * Names read from the player's own cart, for the hacks whose tables the desktop reads live instead of shipping them
 * (3ds/core/pd_rom_text.c, itself from PokeDaisy 1.7.0's MappedExpansionText.kt and MercuryRomText.kt): species,
 * types, gender ratios, moves, items and map sections, built once per ROM into a [HackText].
 *
 * The fields are pd_rom_text.h's struct pd_rom_text_desc, 0 meaning its default as there; DesktopHacksGen.kt writes
 * one per desc in pd_rom_text.c.
 */
class RomTextDesc(
    /** pokeemerald-expansion's gSpeciesInfo / gMovesInfo / gItemsInfo / gRegionMapEntries; else Mercury's CFRU kind
     * (fixed-width names, retail-style base stats). */
    val expansion: Boolean,
    val speciesBase: Long,
    val speciesCount: Int,
    val movesBase: Long,
    val moveStride: Int,
    val moveCount: Int,
    val itemsBase: Long,
    val itemCount: Int,
    val sectionsBase: Long,
    val speciesStride: Int = 0,
    val speciesNameOffset: Int = 0,
    val itemStride: Int = 0,
    val statsBase: Long = 0,
    val statsStride: Int = 0,
    val battleBase: Long = 0,
    val battleStride: Int = 0,
    val battlePowerOff: Int = 0,
    val battleTypeOff: Int = 0,
    val sectionsCount: Int = 0,
    val typeNamesBase: Long = 0,
    val typeNamesCount: Int = 0,
    val itemNameInline: Boolean = false,
)

internal object RomText {
    private const val ROM = 0x08000000L

    // The Gen 3 charset (pret's charmap.txt), the European letters included; null = a byte a name doesn't hold.
    private val CHARS: Map<Int, String> = buildMap {
        for (c in 0xBB..0xD4) put(c, ('A' + (c - 0xBB)).toString())
        for (c in 0xD5..0xEE) put(c, ('a' + (c - 0xD5)).toString())
        for (c in 0xA1..0xAA) put(c, ('0' + (c - 0xA1)).toString())
        val more = mapOf(
            0x00 to " ", 0x01 to "À", 0x02 to "Á", 0x03 to "Â", 0x04 to "Ç", 0x05 to "È", 0x06 to "É", 0x07 to "Ê",
            0x08 to "Ë", 0x09 to "Ì", 0x0B to "Î", 0x0C to "Ï", 0x0D to "Ò", 0x0E to "Ó", 0x0F to "Ô", 0x10 to "Œ",
            0x11 to "Ù", 0x12 to "Ú", 0x13 to "Û", 0x14 to "Ñ", 0x15 to "ß", 0x16 to "à", 0x17 to "á", 0x19 to "ç",
            0x1A to "è", 0x1B to "é", 0x1C to "ê", 0x1D to "ë", 0x1E to "ì", 0x20 to "î", 0x21 to "ï", 0x22 to "ò",
            0x23 to "ó", 0x24 to "ô", 0x25 to "œ", 0x26 to "ù", 0x27 to "ú", 0x28 to "û", 0x29 to "ñ", 0x2A to "º",
            0x2B to "ª", 0x2D to "&", 0x2E to "+", 0x35 to "=", 0x36 to ";", 0x51 to "¿", 0x52 to "¡", 0x5A to "Í",
            0x5B to "%", 0x5C to "(", 0x5D to ")", 0x68 to "â", 0x6F to "í", 0x85 to "<", 0x86 to ">", 0xAB to "!",
            0xAC to "?", 0xAD to ".", 0xAE to "-", 0xB0 to "...", 0xB1 to "\"", 0xB2 to "\"", 0xB3 to "'", 0xB4 to "'",
            0xB5 to "♂", 0xB6 to "♀", 0xB7 to "$", 0xB8 to ",", 0xB9 to "×", 0xBA to "/", 0xF0 to ":", 0xF1 to "Ä",
            0xF2 to "Ö", 0xF3 to "Ü", 0xF4 to "ä", 0xF5 to "ö", 0xF6 to "ü", 0xFE to " ", 0xFA to " ", 0xFB to " ",
        )
        putAll(more)
    }
    private val FC_ARGS = intArrayOf(0, 1, 1, 1, 3, 1, 1, 0, 1, 0, 0, 2, 1, 1, 1, 0, 2, 1, 1, 1, 1, 0, 0, 0, 0)

    private fun isLetter(c: Int) = c in 0xBB..0xEE || c in 0x01..0x29 || c in 0xF1..0xF6

    /** pd_rom_text_decode: a Gen 3 string; null when it has no 0xFF end within [max] bytes, holds a byte this doesn't
     * know, or has no letter. */
    fun decode(b: ByteArray, off: Int, max: Int): String? {
        val limit = minOf(b.size, off + max)
        var end = off
        while (end < limit && b[end] != 0xFF.toByte()) end++
        if (end == limit) return null
        val out = StringBuilder()
        var letter = false
        var i = off
        while (i < end) {
            val c = b[i].toInt() and 0xFF
            if (c == 0xFC) {
                val code = if (i + 1 < end) b[i + 1].toInt() and 0xFF else 0
                i += 2 + (if (code < FC_ARGS.size) FC_ARGS[code] else 0)
                continue
            }
            val s = CHARS[c] ?: return null
            if (isLetter(c)) letter = true
            if (!(s == " " && (out.isEmpty() || out.last() == ' '))) out.append(s)
            i++
        }
        val name = out.toString().trimEnd(' ')
        return name.takeIf { letter && it.isNotEmpty() }
    }

    /**
     * The names [d] places in the ROM, read through [read] (a ROM address and length; null when it can't be read) of a
     * ROM [romSize] bytes long, over [baseSections] (the base game's map sections: Emerald's or FireRed's). Null when
     * the species table can't be read, as the desktop then keeps the config's own names.
     */
    fun read(read: (Long, Int) -> ByteArray?, romSize: Long, d: RomTextDesc, baseSections: Map<Int, MapSecInfo>): HackText? {
        val romEnd = ROM + romSize
        fun nameAt(ptr: Long): String? {
            if (ptr < ROM || ptr >= romEnd) return null
            val bytes = read(ptr, minOf(40L, romEnd - ptr).toInt()) ?: return null
            return decode(bytes, 0, bytes.size)
        }
        val sc = d.speciesCount
        val mc = d.moveCount
        val ic = d.itemCount
        val species = HashMap<Int, String>()
        val types = HashMap<Int, SpeciesTypes>()
        val gender = IntArray(sc) { 255 }
        val moves = HashMap<Int, MoveInfo>()
        val items = HashMap<Int, String>()
        val sectionNames = HashMap<Int, String>()
        val regionMap = d.expansion || d.sectionsCount != 0
        val secFirst = if (regionMap) 0 else 0x58
        val secCount = if (d.sectionsCount != 0) d.sectionsCount else if (regionMap) 0xD1 else 0xDD + 1
        val itemStride = if (d.itemStride != 0) d.itemStride else 0x30

        fun regionEntries() {
            val raw = read(d.sectionsBase, secCount * 8) ?: return
            for (id in 0 until secCount) nameAt(u32le(raw, id * 8 + 4))?.let { sectionNames[id] = it }
        }

        if (d.expansion) {
            // gSpeciesInfo: types at +6 / +7, gender ratio +0x12, the name at speciesNameOffset (13 characters).
            val stride = if (d.speciesStride != 0) d.speciesStride else 0x108
            val nameOff = if (d.speciesNameOffset != 0) d.speciesNameOffset else 0x2C
            val raw = read(d.speciesBase, sc * stride) ?: return null
            for (id in 1 until sc) {
                val e = id * stride
                val name = decode(raw, e + nameOff, 13) ?: continue
                species[id] = name
                types[id] = SpeciesTypes(raw[e + 6].toInt() and 0xFF, raw[e + 7].toInt() and 0xFF)
                gender[id] = raw[e + 0x12].toInt() and 0xFF
            }
            // gMovesInfo: a pointer to its name first; type (5 bits) and power (above bit 7) in the u16 at +0x0A.
            read(d.movesBase, mc * d.moveStride)?.let { m ->
                for (id in 1 until mc) {
                    val e = id * d.moveStride
                    val name = nameAt(u32le(m, e)) ?: continue
                    val bits = u16le(m, e + 0x0A)
                    moves[id] = MoveInfo(name, bits and 0x1F, bits ushr 7)
                }
            }
            // gItemsInfo: the name's pointer at +0x14 (expansion 1.9: the name itself there, 20 bytes at most).
            read(d.itemsBase, ic * itemStride)?.let { r ->
                for (id in 1 until ic) {
                    val e = id * itemStride + 0x14
                    (if (d.itemNameInline) decode(r, e, 20) else nameAt(u32le(r, e)))?.let { items[id] = it }
                }
            }
            regionEntries()
        } else {
            // Mercury: 11-byte species names, 28-byte base stats (types +6 / +7, gender +0x10), 13-byte move names with
            // 12-byte battle moves (power +1, type +2), 44-byte items (the name first, its id at +0x0E). Tourmaline:
            // the same names, its own strides.
            val statsStride = if (d.statsStride != 0) d.statsStride else 28
            val names = read(d.speciesBase, sc * 11) ?: return null
            val stats = read(if (d.statsBase != 0L) d.statsBase else 0x0976DFBCL, sc * statsStride) ?: return null
            for (id in 1 until sc) {
                val name = decode(names, id * 11, 11) ?: continue
                species[id] = name
                val s = id * statsStride
                if (stats[s] == 0.toByte()) continue
                types[id] = SpeciesTypes(stats[s + 6].toInt() and 0xFF, stats[s + 7].toInt() and 0xFF)
                gender[id] = stats[s + 0x10].toInt() and 0xFF
            }
            val battleStride = if (d.battleStride != 0) d.battleStride else 12
            val powerOff = if (d.battlePowerOff != 0) d.battlePowerOff else 1
            val typeOff = if (d.battleTypeOff != 0) d.battleTypeOff else 2
            val moveNames = read(d.movesBase, mc * 13)
            val battle = read(if (d.battleBase != 0L) d.battleBase else 0x09E0326FL, mc * battleStride)
            if (moveNames != null && battle != null) for (id in 1 until mc) {
                val name = decode(moveNames, id * 13, 13) ?: continue
                val b = id * battleStride
                moves[id] = MoveInfo(name, battle[b + typeOff].toInt() and 0xFF, battle[b + powerOff].toInt() and 0xFF)
            }
            read(d.itemsBase, ic * itemStride)?.let { r ->
                for (id in 1 until ic) {
                    val e = id * itemStride
                    if (u16le(r, e + 0x0E) == id) decode(r, e, 14)?.let { items[id] = it }
                }
            }
            // (No sections at all for AUTO's scan, AutoCompanion.kt: the base game's stand.)
            if (d.sectionsBase == 0L) Unit
            else if (regionMap) regionEntries()
            else read(d.sectionsBase, (secCount - secFirst) * 4)?.let { r ->
                for (i in 0 until secCount - secFirst) nameAt(u32le(r, i * 4))?.let { sectionNames[secFirst + i] = it }
            }
        }

        // Type names: expansion's numbering and chart (Heart and Soul Legends', the same engine's); else the cart's own
        // (Tourmaline: retail's numbering, FAIRY at 18); else CFRU's, retail's with FAIRY at 23.
        var typeNamesOwn: Map<Int, String> = mapOf(23 to "FAIRY")
        var chart: Map<Int, Int>? = null
        if (d.expansion) {
            typeNamesOwn = typeNamesHnsLegends
            chart = typeEffectivenessHnsLegends
        } else if (d.typeNamesBase != 0L) {
            typeNamesOwn = buildMap {
                for (i in 0 until d.typeNamesCount) read(d.typeNamesBase + i * 7L, 7)?.let { b -> decode(b, 0, 7)?.let { put(i, it) } }
            }
        }
        return HackText(
            species = species,
            types = types,
            moves = moves,
            items = items,
            mapSecs = emptyMap(),
            typeNames = typeNamesOwn,
            typeChart = chart,
            genderRatios = gender,
            ownCase = true,
            sections = sectionTable(baseSections, sectionNames),
        )
    }
}

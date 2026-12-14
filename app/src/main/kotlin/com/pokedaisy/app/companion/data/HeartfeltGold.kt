package com.pokedaisy.app.companion.data

import java.io.File
import java.io.RandomAccessFile

/**
 * Pokémon HeartFelt Gold: an hg-engine build over the US HeartGold, its header the retail cart's (IPKE rev 0). It keeps
 * the US cart's RAM pointers and HeartGold's field code, so it runs as [GameKind.HEARTGOLD]; what differs is its data and
 * its save ([GEN4_HEARTFELT_GOLD]): hg-engine's bag (Items 245, Key Items 92) moved everything after it 0x1F0 bytes.
 *
 * - species to [LAST_SPECIES] in HeartGold's archives grown (`/a/0/0/2`, the 44-byte personal records: Fairy is type 9;
 *   the names from HeartGold's text banks, which kept their numbers), its moves (`/a/0/1/1`, 16 bytes: category 2, power
 *   3, type 4), its type chart as HeartGold's { attacker, defender, x10 } triples with Fairy's rows, in overlay 130;
 * - party icons in `/a/0/2/0` (7 + species) in the palette a byte per species of `/a/0/2/8` member 9 gives.
 *
 * It's told apart by its header's ARM9 size ([matches]): an hg-engine ARM9 is stored unpacked and grown (0x111EF8; retail's
 * 0xBA314 packed), the desktop's check (`companion.cpp`'s ds_heartfelt_cart). Its Pokédex grew too (a bit per species id,
 * seen at +0x400): the DEX lists the National Dex's [LAST_NATIONAL] by their species ids ([speciesOf]), its pages and
 * fronts from the cart ([NdsArt.HEARTFELT_DEX], [GEN4_DEX_HEARTFELT]) as the desktop's ds_dex_art reads them. From
 * PokeDaisy 1.7.1's HeartfeltGold.kt (GPL-3.0, docs/CREDITS.md) and the desktop's ds_read_heartfelt.
 */
object HeartfeltGold {
    const val CODE = "IPKE"
    const val REV = 0
    const val V1_0_15_SHA1 = "b2b27aeb2cfbadaaf577083344492cdf2b63ea71"
    const val V1_0_15_ZOOMED_IN_SHA1 = "2eaf49cc09ce2f0be221271830507c493ed9d69c"
    val SHA1S = listOf(V1_0_15_SHA1, V1_0_15_ZOOMED_IN_SHA1)

    /** The header's ARM9 size (0x2C): retail's 0xBA314 packed, hg-engine's 0x111EF8. */
    const val SIG_OFFSET = 0x2C
    const val SIG = 0x111EF8L

    /** Its map headers (retail's gMapHeaders at 0x020F6BE0, 540 of 24 bytes, the ARM9 unpacked on the cart at 0x4000): the
     * first byte each map's encounter set in `/a/0/3/7` (its own sets: their first two bytes the walking and surfing rates). */
    const val MAP_HEADERS_OFFSET = 0x4000L + 0xF6BE0
    const val MAP_HEADER_COUNT = 540

    /** Its type chart sits in overlay 130; found by its first triples (Normal on Rock, Normal on Steel: 1/2). */
    const val CHART_OVERLAY = 130
    val CHART_START = byteArrayOf(0, 5, 5, 0, 8, 5)

    const val ICON_PALETTE_FILE = "/a/0/2/8"
    const val ICON_PALETTE_MEMBER = 9
    /** The last personal record (1535 of them: the National Dex's species, its forms after). */
    const val LAST_SPECIES = 1534
    /** Its DEX lists the National Dex to here ([speciesOf]). */
    const val LAST_NATIONAL = 1025

    /** National [national]'s species id: 1..493 as they are, Gen 5 on at national + 50 (494..543 are the egg and blanks,
     * past 1075 the forms), as the desktop's ds_dex_art lists them; 0 for no such number. */
    fun speciesOf(national: Int): Int = when (national) {
        in 1..493 -> national
        in 494..LAST_NATIONAL -> national + 50
        else -> 0
    }

    /** [speciesOf] the other way: a species id's national number, 0 for the egg, the blanks and the forms. */
    fun nationalOf(species: Int): Int = when (species) {
        in 1..493 -> species
        in 544..LAST_NATIONAL + 50 -> species - 50
        else -> 0
    }

    /** hg-engine's machines (`/a/0/2/8` member 20): TM01..TM92, HM01..HM08, HM07's Dive, TM00, TM93..TM100, then newer
     * ones. [DEX_MACHINES] of its indices put in the DEX's order: TM01..TM100, then HM01..HM08 (the desktop's
     * ds_dex_page lists the same). */
    val DEX_MACHINES = IntArray(108) { i -> if (i < 92) i else if (i < 100) i + 10 else i - 8 }

    /** The cart's machine moves (member 20, u16 each) in [DEX_MACHINES]' order; empty when it's too short. */
    fun dexMachines(raw: IntArray): IntArray = if (raw.size < 110) IntArray(0) else IntArray(DEX_MACHINES.size) { raw[DEX_MACHINES[it]] }

    /** Whether [read] (cart offset, length) is this build's cart. */
    fun matches(read: (Long, Int) -> ByteArray?): Boolean {
        val h = read(0, 0x40)?.takeIf { it.size == 0x40 } ?: return false
        if (String(h, 0x0C, 4, Charsets.US_ASCII) != CODE || (h[0x1E].toInt() and 0xFF) != REV) return false
        return u32le(h, SIG_OFFSET) == SIG
    }

    /** [matches] on a plain ROM file. */
    fun matches(rom: File): Boolean = runCatching {
        RandomAccessFile(rom, "r").use { f ->
            matches { off, len -> if (off + len > f.length()) null else ByteArray(len).also { f.seek(off); f.readFully(it) } }
        }
    }.getOrDefault(false)

    /** Its tables from the player's cart ([NdsArt.readHeartfelt]); null until read, or for another game. */
    class Data(
        /** By species id (its personal records: Fairy is 9). */
        val speciesTypes: Map<Int, SpeciesTypes>,
        /** By move id: the cart's names, types and powers. */
        val moveData: Map<Int, MoveInfo>,
        /** By move id: 0 physical, 1 special, 2 status. */
        val moveCategories: Map<Int, Int>,
        /** atkType * 100 + defType -> percent, pairs at 100 left out. */
        val typeChart: Map<Int, Int>,
        /** (map header, walking rate, surfing rate) triples ([MAP_HEADERS_OFFSET]): WILD ENCOUNTERS puts these back. */
        val wildRates: IntArray = IntArray(0),
        /** Its GUIDE from the cart ([GuideId.HEARTFELT_GOLD]): HERE's wild Pokémon, NEXT BOSS and EVOLUTIONS, as the
         *  desktop reads them (no items: the desktop reads none for it); null = not read. */
        val guide: CartGuide? = null,
        /** The machines' moves in the DEX's order ([dexMachines]): TM01..TM100, then HM01..HM08; empty = not read. */
        val machines: IntArray = IntArray(0),
    )

    @Volatile var data: Data? = null

    /** English type names by its ids: Gen 4's, Fairy in "???"'s place. */
    val typeNames: Map<Int, String> = typeNamesGlazed
}

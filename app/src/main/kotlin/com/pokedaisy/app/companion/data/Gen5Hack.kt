package com.pokedaisy.app.companion.data

import java.io.File
import java.io.RandomAccessFile

/**
 * The Black / White and Black 2 / White 2 hacks that keep the retail cart's header, RAM, save and code, and change only
 * what's in its files: they run on the retail game's reader ([GEN5_BLACK] .. [GEN5_WHITE2]) with, while [gen5Hack], their
 * own tables read from the player's cart by [NdsArt.readGen5Hack] ([data]): each species' types, each move's type, power
 * and category, the zones' wild encounter rates by season, and the Redux builds' type chart. Each is told apart by its
 * cart ([kindOf]); another build reads as the retail game.
 *
 * - [Kind.REDUX]: Blaze Black 2 / Volt White 2 Redux 1.4.1 (and their Classic / EVless patches), Drayano and AphexCubed's.
 *   Battle overlay 167 is loaded 0x180 lower to hold an 18 x 18 type chart (Fairy added, Gen 5's id 17, the app's 9):
 *   the overlay table's entry for it (the table moved to cart 0x9EE00) holds [REDUX_SIG_BLACK2] / [REDUX_SIG_WHITE2].
 *   From PokeDaisy 1.7.1's Black2Redux.kt (GPL-3.0, docs/CREDITS.md).
 * - [Kind.MOON_BLACK2]: Moon Black 2, Black 2's header (IREO rev 0) on a repacked file system: a 0x73540-byte ARM9, the
 *   ARM7 at 0x7A200 (retail's at 0x33A400). It swaps 41 species, a few moves and items for its own and keeps Gen 5's
 *   17 types and chart. The desktop's check (`companion.cpp`'s ds_moon_black2_cart).
 * - [Kind.UNOVA]: Drayano's Blaze Black / Volt White, retail Black / White (IRBO / IRAO rev 0) rebuilt on retail's file
 *   system, their header's game title padded with spaces where the retail carts have zeros (0x09, 0x0A). Gen 5's 17
 *   types and chart. The desktop's check (`companion.cpp`'s ds_unova_hack_cart).
 * - [Kind.BOUNDLESS]: Boundless Black 2 v1.0 and v1.0.8, Black 2 edited in place under a game code of its own (IMWE
 *   rev 0, the title still `POKEMON B2`), its ARM9 stored again at [BOUNDLESS_ARM9_OFFSET] with code added past its end.
 *   Retail Black 2's RAM and save layout ([GEN5_BLACK2_BOUNDLESS]) with species to [BOUNDLESS_LAST_SPECIES], 919 moves,
 *   Fairy, and Gen 6's chart, which its added code keeps in the unpacked ARM9 ([BoundlessBuild.chart]). Each build is
 *   told apart by its ARM9's CRC32, so a build whose code moved is never read with another's offsets. Its own code
 *   runs past retail's, so nothing in the field is read or written there: PARTY and BAG only. From PokeDaisy 1.7.1's
 *   BoundlessBlack2.kt (GPL-3.0, docs/CREDITS.md) and the desktop's ds_boundless_build / ds_read_boundless.
 */
object Gen5Hack {
    enum class Kind(val title: String?) { REDUX(null), MOON_BLACK2("Pokémon Moon Black 2"), UNOVA(null), BOUNDLESS("Pokémon Boundless Black 2") }

    /** One Boundless build: its ARM9's CRC32 and where its added code keeps the 18 x 18 chart (4 = 1x) once unpacked. */
    class BoundlessBuild(val version: String, val arm9Crc: Long, val chart: Int)

    const val BOUNDLESS_CODE = "IMWE"
    const val BOUNDLESS_ARM9_OFFSET = 0x1D0DA000L
    const val BOUNDLESS_ARM9_SIZE = 0x900A4L
    const val BOUNDLESS_LAST_SPECIES = 1085
    const val BOUNDLESS_V1_0_SHA1 = "1db491164c7d9475bfd19dfcf328a710489a1981"
    const val BOUNDLESS_V1_0_8_SHA1 = "381dba947f2f8b9429ac31a816cd5e72313e2550"
    val BOUNDLESS_SHA1S = listOf(BOUNDLESS_V1_0_SHA1, BOUNDLESS_V1_0_8_SHA1)
    val BOUNDLESS_V1_0 = BoundlessBuild("v1.0", 0xA36811EFL, 0xADCB2)
    val BOUNDLESS_V1_0_8 = BoundlessBuild("v1.0.8", 0x5790C029L, 0xADD26)
    private val BOUNDLESS_BUILDS = listOf(BOUNDLESS_V1_0, BOUNDLESS_V1_0_8)

    const val REDUX_SIG_OFFSET = 0x9EE00L + 167 * 32 + 4
    const val REDUX_SIG_BLACK2 = 0x02199740L
    const val REDUX_SIG_WHITE2 = 0x02199780L
    /** Overlay 167 starts with the Redux chart: 18 x 18 bytes by Gen 5's type ids (Fairy 17), 4 = 1x (0, 2, 4, 8). */
    const val CHART_TYPES = 18

    const val MOON_ARM9_SIZE = 0x73540L
    const val MOON_ARM7_OFFSET = 0x7A200L

    const val BLAZE_BLACK2_V1_4_1_SHA1 = "3a51c56e46280edc9bac1c30d0d1ab899b760076"
    const val BLAZE_BLACK2_V1_4_1_CLASSIC_SHA1 = "44ad04c37b38ab7c4867b5e5c448ba898b8c36be"
    const val BLAZE_BLACK2_V1_4_1_EVLESS_SHA1 = "4e7401bc9cc5564f7d7d3d9e6da184b54601fc6d"
    const val BLAZE_BLACK2_V1_4_1_CLASSIC_EVLESS_SHA1 = "74b2d4bda1820a7b6ee69bf8397b4eae93e5c07e"
    const val VOLT_WHITE2_V1_4_1_SHA1 = "5019476ed4241cfaa66306424a9ba5fd5bd1b053"
    const val VOLT_WHITE2_V1_4_1_CLASSIC_SHA1 = "7e00ac0c387f1db1af8c32ce6a130171457ccb76"
    const val VOLT_WHITE2_V1_4_1_EVLESS_SHA1 = "9cb100024fc19c0e932eac4a4b67b7beccdabb46"
    const val VOLT_WHITE2_V1_4_1_CLASSIC_EVLESS_SHA1 = "a11a10002df36ac48de98887c8f53490ef47c4ca"
    val BLAZE_BLACK2_SHA1S = listOf(BLAZE_BLACK2_V1_4_1_SHA1, BLAZE_BLACK2_V1_4_1_CLASSIC_SHA1,
        BLAZE_BLACK2_V1_4_1_EVLESS_SHA1, BLAZE_BLACK2_V1_4_1_CLASSIC_EVLESS_SHA1)
    val VOLT_WHITE2_SHA1S = listOf(VOLT_WHITE2_V1_4_1_SHA1, VOLT_WHITE2_V1_4_1_CLASSIC_SHA1,
        VOLT_WHITE2_V1_4_1_EVLESS_SHA1, VOLT_WHITE2_V1_4_1_CLASSIC_EVLESS_SHA1)

    /** Which hack [read] (cart offset, length) is, or null (retail, another build, another game). */
    fun kindOf(read: (Long, Int) -> ByteArray?): Kind? {
        val h = read(0, 0x40)?.takeIf { it.size == 0x40 } ?: return null
        if (h[0x1E].toInt() != 0) return null
        return when (String(h, 0x0C, 4, Charsets.US_ASCII)) {
            "IREO" -> when {
                u32le(h, 0x2C) == MOON_ARM9_SIZE && u32le(h, 0x30) == MOON_ARM7_OFFSET -> Kind.MOON_BLACK2
                reduxSig(read) == REDUX_SIG_BLACK2 -> Kind.REDUX
                else -> null
            }
            "IRDO" -> if (reduxSig(read) == REDUX_SIG_WHITE2) Kind.REDUX else null
            "IRBO", "IRAO" -> if (h[0x09] == ' '.code.toByte() && h[0x0A] == ' '.code.toByte()) Kind.UNOVA else null
            BOUNDLESS_CODE -> if (boundlessBuild(read) != null) Kind.BOUNDLESS else null
            else -> null
        }
    }

    /** Boundless Black 2's build: its header (`POKEMON B2`, IMWE rev 0, the ARM9's place and size) and that ARM9's
     * CRC32; null for anything else, another build included. */
    fun boundlessBuild(read: (Long, Int) -> ByteArray?): BoundlessBuild? {
        val h = read(0, 0x40)?.takeIf { it.size == 0x40 } ?: return null
        if (String(h, 0, 10, Charsets.US_ASCII) != "POKEMON B2" || String(h, 0x0C, 4, Charsets.US_ASCII) != BOUNDLESS_CODE ||
            h[0x1E].toInt() != 0 || u32le(h, 0x20) != BOUNDLESS_ARM9_OFFSET || u32le(h, 0x2C) != BOUNDLESS_ARM9_SIZE) return null
        val arm9 = read(BOUNDLESS_ARM9_OFFSET, BOUNDLESS_ARM9_SIZE.toInt())?.takeIf { it.size.toLong() == BOUNDLESS_ARM9_SIZE } ?: return null
        val crc = java.util.zip.CRC32().apply { update(arm9) }.value
        return BOUNDLESS_BUILDS.firstOrNull { it.arm9Crc == crc }
    }

    private fun reduxSig(read: (Long, Int) -> ByteArray?): Long? =
        read(REDUX_SIG_OFFSET, 4)?.takeIf { it.size == 4 }?.let { u32le(it, 0) }

    /** [kindOf] on a plain ROM file. */
    fun kindOf(rom: File): Kind? = runCatching {
        RandomAccessFile(rom, "r").use { f ->
            kindOf { off, len -> if (off + len > f.length()) null else ByteArray(len).also { f.seek(off); f.readFully(it) } }
        }
    }.getOrNull()

    /** Their tables from the player's cart ([NdsArt.readGen5Hack]); null until read, or for another game. */
    class Data(
        val kind: Kind,
        /** By species id, the app's type ids (Fairy is 9). */
        val speciesTypes: Map<Int, SpeciesTypes>,
        /** By move id: the cart's names, types (the app's ids) and powers. */
        val moveData: Map<Int, MoveInfo>,
        /** By move id: 0 physical, 1 special, 2 status (the app's order). */
        val moveCategories: Map<Int, Int>,
        /** atkType * 100 + defType -> percent (the app's ids), pairs at 100 left out; null: Gen 5's own. */
        val typeChart: Map<Int, Int>?,
        /** WILD ENCOUNTERS' cart rates by season (0 spring .. 3 winter): zone, rates 0-3, rates 4-6, ... as
         * [GuideGen5.wildRateWords]. */
        val wildRates: List<IntArray>,
        /** Boundless Black 2: each zone's place-name line, from its cart (`/a/0/1/2` member 0, +0x1A); empty elsewhere. */
        val zonePlaces: Map<Int, Int> = emptyMap(),
        /** The Redux builds' and Moon Black 2's GUIDE from the cart ([GuideId.BLACK2_HACK]), Blaze Black's
         *  ([GuideId.BLACK_HACK]); null = not read, or another hack (Volt White's isn't read). */
        val guide: CartGuide? = null,
    ) {
        /** The rates for the device's season, as the retail game's world gives its own. */
        fun wildRateWords(): IntArray = wildRates.getOrNull((java.time.LocalDate.now().monthValue - 1) % 4) ?: IntArray(0)
    }

    @Volatile var data: Data? = null

    /** English type names by the app's ids for the Redux builds: Gen 3's, Fairy in "???"'s place. */
    val reduxTypeNames: Map<Int, String> = typeNamesGlazed
}

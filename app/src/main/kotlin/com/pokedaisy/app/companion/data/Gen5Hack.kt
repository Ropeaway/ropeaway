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
 * - [Kind.BOUNDLESS]: Boundless Black 2, Black 2 edited in place under a game code of its own (IMWE rev 0, the title
 *   still `POKEMON B2`), its ARM9 stored again past retail's end with code added ([BOUNDLESS_BUILDS]: 1.0 to 1.1.0 and
 *   the Definitive and Overworld Encounters editions, each told apart by its ARM9's place, size and CRC32, so a build
 *   whose code moved is never read with another's offsets). Retail Black 2's RAM and save layout with species ids to
 *   [BOUNDLESS_LAST_SPECIES] (retail's 1..649, the egg 650, retail's forms to 709, then [BOUNDLESS_FIRST_NEW] on for
 *   the species it added, in no Pokédex order), 919 moves, Fairy, and Gen 6's chart, which its added code keeps in the
 *   unpacked ARM9 ([BoundlessBuild.chart]) beside each added species' National Dex number ([BoundlessBuild.newSpecies]).
 *   Its DEX lists the National Dex's [BOUNDLESS_LAST_NATIONAL] ([boundlessSpeciesOf]): retail's species seen and caught
 *   from the save, the added ones from a block of its own in RAM ([GEN5_BLACK2_BOUNDLESS]'s extra dex); its MAP is its
 *   own Town Map, one picture 512 wide ([BOUNDLESS_TOWN_MAP_WIDTH]); its GUIDE is read from the cart as the Redux
 *   builds' is. Its own code runs past retail's, so nothing in the field is read or written there. Only 1.1.0 has been
 *   checked on a cart here; the other builds' offsets are PokeDaisy's, not checked. From PokeDaisy 1.7.1's
 *   BoundlessBlack2.kt (GPL-3.0, docs/CREDITS.md) and the desktop's ds_boundless_builds / ds_read_boundless.
 */
object Gen5Hack {
    enum class Kind(val title: String?) { REDUX(null), MOON_BLACK2("Pokémon Moon Black 2"), UNOVA(null), BOUNDLESS("Pokémon Boundless Black 2") }

    /**
     * One Boundless build (PokeDaisy 1.7.1's BoundlessBlack2.Build): the header's ARM9 offset and size, the CRC32 of those
     * bytes from [crcFrom] on (the Definitive Edition over 1.0.9 is told apart by its packed part only), where its added
     * code keeps the 18 x 18 chart (4 = 1x), the added species' National Dex words and the list of added items with no
     * icon of their own ([itemIconGaps], [itemIconGapCount] of them) in the unpacked ARM9, and how far its code's buffers
     * (the dex block, the flag banks) sit past 1.0's ([ramShift]). [checked]: read on a cart here; the rest are
     * PokeDaisy's offsets.
     */
    class BoundlessBuild(
        val version: String, val arm9Offset: Long, val arm9Size: Long, val arm9Crc: Long, val crcFrom: Int,
        val chart: Int, val newSpecies: Int, val itemIconGaps: Int, val itemIconGapCount: Int, val ramShift: Long,
        val checked: Boolean = false,
    ) {
        /** "B2DEXEXT" as the game loaded its block: [dexData] - 0x100 (another copy 0x80 before the bits is only written
         * by its save code, so it's missing until the player saves in a session). */
        val dexHeader: Long get() = 0x02208804L + ramShift
        /** Nine bit sets of [BOUNDLESS_DEX_SET_BYTES] (caught, the four seen, the four shown), bit n species id n. */
        val dexData: Long get() = 0x02208904L + ramShift
        /** Its flags past the save's 3,064, a bit each, static buffers of its added code: 0x3000 .. 0x33FF and 0x3400 ..
         * 0x3FFF (Johto's arrival flags from 15801: FLY to New Bark Town sets 15803). */
        val flagBanks: List<Gen5FlagBank> get() = listOf(
            Gen5FlagBank(0x3000, 0x33FF, 0x0220B680L + ramShift), Gen5FlagBank(0x3400, 0x3FFF, 0x0220B3E8L + ramShift),
        )
    }

    const val BOUNDLESS_CODE = "IMWE"
    /** Where 1.0 to 1.0.10 store their ARM9 (1.1.0 moved it to 0x1D176000) and 1.0 / 1.0.8's size. */
    const val BOUNDLESS_ARM9_OFFSET = 0x1D0DA000L
    const val BOUNDLESS_ARM9_SIZE = 0x900A4L
    const val BOUNDLESS_LAST_SPECIES = 1085
    const val BOUNDLESS_FIRST_NEW = 710
    const val BOUNDLESS_LAST_NATIONAL = 1025
    /** The last retail item id and the last of its own: an added item's icon follows retail's in `/a/0/2/5` from member
     * [BOUNDLESS_NEW_ITEM_ICONS] ([boundlessItemIcon]). */
    const val BOUNDLESS_LAST_RETAIL_ITEM = 638
    const val BOUNDLESS_LAST_ITEM = 1178
    const val BOUNDLESS_NEW_ITEM_ICONS = 0x401
    /** Its own Pokédex block's bit sets ([BoundlessBuild.dexData]). */
    const val BOUNDLESS_DEX_SET_BYTES = 0x9A
    const val BOUNDLESS_V1_0_SHA1 = "1db491164c7d9475bfd19dfcf328a710489a1981"
    const val BOUNDLESS_V1_0_8_SHA1 = "381dba947f2f8b9429ac31a816cd5e72313e2550"
    const val BOUNDLESS_V1_0_9_SHA1 = "991eeed0106c972e325f1da3c90b2760769712ff"
    const val BOUNDLESS_V1_0_10_SHA1 = "816de7f31deb7a487a78c0584fdab5cf836a00af"
    const val BOUNDLESS_V1_1_0_SHA1 = "fff7875fb2667eff08e0d88c2129860684fea761"
    /** The Definitive Edition over 1.0.9 (two patched carts, one ARM9), the Overworld Encounters add-on and the
     * Definitive Edition over 1.1.0, as PokeDaisy lists them. */
    val BOUNDLESS_EDITION_SHA1S = listOf(
        "ce5afaf57b246da29e7279cde92ec11bd1e94017", "986b5dc338a483ee19a4d2d3a91eeb82bd1c9c10",
        "bae2a16b27cb1c2ca1451403aed379163ecb6e35", "17716e48bd094a1ca926afa00059e5a9844efc93",
    )
    val BOUNDLESS_SHA1S = listOf(BOUNDLESS_V1_0_SHA1, BOUNDLESS_V1_0_8_SHA1, BOUNDLESS_V1_0_9_SHA1, BOUNDLESS_V1_0_10_SHA1,
        BOUNDLESS_V1_1_0_SHA1) + BOUNDLESS_EDITION_SHA1S
    val BOUNDLESS_V1_0 = BoundlessBuild("1.0", BOUNDLESS_ARM9_OFFSET, BOUNDLESS_ARM9_SIZE, 0xA36811EFL, 0,
        chart = 0xADCB2, newSpecies = 0xA3DD2, itemIconGaps = 0xB074A, itemIconGapCount = 288, ramShift = 0)
    val BOUNDLESS_V1_0_8 = BoundlessBuild("1.0.8", BOUNDLESS_ARM9_OFFSET, BOUNDLESS_ARM9_SIZE, 0x5790C029L, 0,
        chart = 0xADD26, newSpecies = 0xA3E46, itemIconGaps = 0xB07C4, itemIconGapCount = 287, ramShift = 0x74)
    val BOUNDLESS_DEFINITIVE_V1_0_9 = BoundlessBuild("Definitive Edition 1.0.9", BOUNDLESS_ARM9_OFFSET, 0x93D90L, 0x4D66F901L,
        0x4000, chart = 0xADD26, newSpecies = 0xA3E46, itemIconGaps = 0xB07C4, itemIconGapCount = 287, ramShift = 0x74)
    val BOUNDLESS_OVERWORLD_V1_0_9 = BoundlessBuild("Overworld Encounters 1.0.9", BOUNDLESS_ARM9_OFFSET, 0x91564L, 0x15CCAF85L,
        0, chart = 0xADD26, newSpecies = 0xA3E46, itemIconGaps = 0xB07C4, itemIconGapCount = 287, ramShift = 0x74)
    val BOUNDLESS_V1_0_9 = BoundlessBuild("1.0.9", BOUNDLESS_ARM9_OFFSET, 0x902A4L, 0xE9603220L, 0,
        chart = 0xADD26, newSpecies = 0xA3E46, itemIconGaps = 0xB07C4, itemIconGapCount = 287, ramShift = 0x74)
    val BOUNDLESS_V1_0_10 = BoundlessBuild("1.0.10", BOUNDLESS_ARM9_OFFSET, 0x910A4L, 0x11BBA091L, 0,
        chart = 0xAE396, newSpecies = 0xA3ED2, itemIconGaps = 0xB0E34, itemIconGapCount = 287, ramShift = 0x620)
    val BOUNDLESS_V1_1_0 = BoundlessBuild("1.1.0", 0x1D176000L, 0x920A4L, 0x33D61749L, 0,
        chart = 0xAEAAA, newSpecies = 0xA4462, itemIconGaps = 0xB19AC, itemIconGapCount = 211, ramShift = 0xD34, checked = true)
    val BOUNDLESS_DEFINITIVE_V1_1_0 = BoundlessBuild("Definitive Edition 1.1.0", 0x1D176000L, 0x96790L, 0x7685FF09L, 0,
        chart = 0xAEAAA, newSpecies = 0xA4462, itemIconGaps = 0xB19AC, itemIconGapCount = 211, ramShift = 0xD34)
    val BOUNDLESS_BUILDS = listOf(BOUNDLESS_V1_0, BOUNDLESS_V1_0_8, BOUNDLESS_DEFINITIVE_V1_0_9, BOUNDLESS_OVERWORLD_V1_0_9,
        BOUNDLESS_V1_0_9, BOUNDLESS_V1_0_10, BOUNDLESS_V1_1_0, BOUNDLESS_DEFINITIVE_V1_1_0)

    /** Its DEX pages and fronts past retail's ([BOUNDLESS_FIRST_NEW] on), each in species id order: categories (a/0/0/2
     * bank 464) from line 650, descriptions (bank 442) from line 733, fronts (a/0/0/4, 20 members a species, the palette
     * at +18) from member 15065. */
    fun boundlessCategoryLine(species: Int): Int = if (species >= BOUNDLESS_FIRST_NEW) 650 + species - BOUNDLESS_FIRST_NEW else species
    fun boundlessDescriptionLine(species: Int): Int = if (species >= BOUNDLESS_FIRST_NEW) 733 + species - BOUNDLESS_FIRST_NEW else species
    fun boundlessFrontMember(species: Int): Int =
        if (species >= BOUNDLESS_FIRST_NEW) 15065 + (species - BOUNDLESS_FIRST_NEW) * 20 else species * 20
    /** A species' party icon in `/a/0/0/7` (member 8 + 2 x this): the added ones' 41 on (the game's own rule). */
    fun boundlessIconNumber(species: Int): Int = if (species >= BOUNDLESS_FIRST_NEW) species + 41 else species

    /**
     * An item's icon in `/a/0/2/5` as graphics shl 16 or palette, by the game's own rule ([gaps]: the build's added items
     * with no icon of their own, [BoundlessBuild.itemIconGaps]): items 534 and 535 take the first two added pairs, an item
     * past retail's last the next ones in id order with the gaps skipped. Null for a retail item (Black 2's table) or a gap.
     */
    fun boundlessItemIcon(item: Int, gaps: IntArray): Int? {
        val index = when {
            item == 534 -> 0
            item == 535 -> 1
            item !in BOUNDLESS_LAST_RETAIL_ITEM + 1..BOUNDLESS_LAST_ITEM || item in gaps -> return null
            else -> item - BOUNDLESS_LAST_RETAIL_ITEM + 1 - gaps.count { it < item }
        }
        return ((BOUNDLESS_NEW_ITEM_ICONS + index * 2) shl 16) or (BOUNDLESS_NEW_ITEM_ICONS + 1 + index * 2)
    }

    /**
     * Its Town Map ([NdsArt]'s townMapWide): `/a/0/8/4` member 23 a 256-colour palette then 512 x 256 pixels a byte each
     * (the top 168 rows the map), member 24 the routes and places on it (64 x 21 screen entries from its first byte) over
     * member 22's 8bpp tiles in member 21's palettes; Black 2's sprites. Its places are `/a/0/8/5` member 1.
     */
    const val BOUNDLESS_TOWN_MAP_PICTURE = 23
    const val BOUNDLESS_TOWN_MAP_SCREEN = 24
    const val BOUNDLESS_TOWN_MAP_TILES = 22
    const val BOUNDLESS_TOWN_MAP_PALETTE = 21
    const val BOUNDLESS_TOWN_MAP_PLACES = 1
    const val BOUNDLESS_TOWN_MAP_WIDTH = 512

    /** The flags its Town Map marks places by, in [places]' order, once each: a town's, Victory Road's or Unity Tower's
     * arrival flag (kinds 0, 3, 5), what shows a kind 4 place (below 0xF000: a story flag; the game's own checks from
     * 0xF000 aren't read). [Telemetry.townsVisited]'s bit n is the n-th (PokeDaisy's markFlags). */
    fun boundlessMarkFlags(places: List<Gen5TownMapPlace>): List<Int> = places.mapNotNull { p ->
        when {
            p.kind == 4 -> p.shownBy.takeIf { it in 0 until 0xF000 }
            p.flag >= 0 && p.kind in intArrayOf(0, 3, 5) -> p.flag
            else -> null
        }
    }.distinct()

    /** A National Dex number's species id: retail's own to 649, the added ones' from the cart's table ([Data.national]);
     * 0 for none (or before the cart is read). */
    fun boundlessSpeciesOf(national: Int): Int = when (national) {
        in 1..649 -> national
        in 650..BOUNDLESS_LAST_NATIONAL -> data?.speciesByNational?.get(national) ?: 0
        else -> 0
    }

    /** A species id's National Dex number, a form's its species'; 0 for the egg and an id nothing has. */
    fun boundlessNationalOf(species: Int): Int = when {
        boundlessIsForm(species) -> data?.formById?.get(species)?.let { boundlessNationalOf(it.species) } ?: 0
        species in 1..649 -> species
        species in BOUNDLESS_FIRST_NEW..BOUNDLESS_LAST_SPECIES -> data?.national?.get(species) ?: 0
        else -> 0
    }

    /**
     * A Boundless species' form (its regional ones, Rotom's, Deoxys's ...) with a personal record of its own, by Gen 5's
     * rule: record (the species' +0x1C) + form - 1, the form number the top five bits of the Pokémon's own byte (block B
     * +0x18). [id], that record's number (retail's 651 .. 709, the added ones 1222 .. 1546), is the app's species id for it:
     * no species has those, so its types, moves and pictures are read as any species'. [icon] its party icon as
     * [boundlessIconNumber] counts, in palette [palette]; [front] the first member of its front pictures. From PokeDaisy
     * 1.7.2's BoundlessBlack2.kt, as the desktop's boundless_forms.
     */
    class Form(val id: Int, val species: Int, val form: Int, val icon: Int, val palette: Int, val front: Int)

    /** The added forms' pictures: [BOUNDLESS_FORM_ROWS] rows of 14 bytes in the added code (species, form, front member in
     * `/a/0/0/4`, icon member in `/a/0/0/7`, the icon's palette, two more), [BOUNDLESS_FORMS_BEFORE] bytes before
     * [BoundlessBuild.newSpecies]. */
    const val BOUNDLESS_FORM_ROWS = 307
    const val BOUNDLESS_FORMS_BEFORE = 0x148A
    const val BOUNDLESS_FIRST_NEW_FORM = 1222
    const val BOUNDLESS_LAST_FORM = 1546

    /** Whether [id] is one a form can have ([Form.id]). */
    fun boundlessIsForm(id: Int): Boolean = id in 651 until BOUNDLESS_FIRST_NEW || id in BOUNDLESS_FIRST_NEW_FORM..BOUNDLESS_LAST_FORM

    /** The table's icon member, palette and front member by species shl 8 or form. Empty where the table isn't as expected
     * (its forms then show as their species, never with another's picture). */
    fun boundlessFormPictures(arm9: ByteArray, build: BoundlessBuild): Map<Int, IntArray> {
        val at = build.newSpecies - BOUNDLESS_FORMS_BEFORE
        if (at < 0 || at + BOUNDLESS_FORM_ROWS * 14 > arm9.size) return emptyMap()
        fun w(o: Int) = (arm9[o].toInt() and 0xFF) or ((arm9[o + 1].toInt() and 0xFF) shl 8)
        val out = HashMap<Int, IntArray>()
        for (i in 0 until BOUNDLESS_FORM_ROWS) {
            val o = at + i * 14
            if (w(o + 4) != 22585 + i * 20 || w(o + 6) != 2262 + i * 2 || w(o + 8) > 2) return emptyMap()
            out[(w(o) shl 8) or w(o + 2)] = intArrayOf(w(o + 6), w(o + 8), w(o + 4))
        }
        return out
    }

    /** [species]' form [form] as the app's species id ([Form.id]); [species] itself for its first form, one with no record of
     * its own (Unown's letters) or before the cart is read. */
    fun boundlessFormSpecies(species: Int, form: Int): Int = data?.formSpecies(species, form) ?: species

    /** A form id's species; any other id itself. */
    fun boundlessBaseSpecies(id: Int): Int = data?.formById?.get(id)?.species ?: id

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

    /** Boundless Black 2's build: its header (`POKEMON B2`, IMWE rev 0) and the ARM9 it points at, by its place, size and
     * CRC32 ([BOUNDLESS_BUILDS]); null for anything else, another build included. */
    fun boundlessBuild(read: (Long, Int) -> ByteArray?): BoundlessBuild? {
        val h = read(0, 0x40)?.takeIf { it.size == 0x40 } ?: return null
        if (String(h, 0, 10, Charsets.US_ASCII) != "POKEMON B2" || String(h, 0x0C, 4, Charsets.US_ASCII) != BOUNDLESS_CODE ||
            h[0x1E].toInt() != 0) return null
        val offset = u32le(h, 0x20)
        val size = u32le(h, 0x2C)
        val sized = BOUNDLESS_BUILDS.filter { it.arm9Offset == offset && it.arm9Size == size }.ifEmpty { return null }
        val arm9 = read(offset, size.toInt())?.takeIf { it.size.toLong() == size } ?: return null
        return sized.firstOrNull { b ->
            b.crcFrom < arm9.size && java.util.zip.CRC32().apply { update(arm9, b.crcFrom, arm9.size - b.crcFrom) }.value == b.arm9Crc
        }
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
        /** The Redux builds', Moon Black 2's and Boundless Black 2's GUIDE from the cart ([GuideId.BLACK2_HACK]), Blaze
         *  Black's ([GuideId.BLACK_HACK]); null = not read, or another hack (Volt White's isn't read). */
        val guide: CartGuide? = null,
        /** Boundless Black 2's build ([boundlessBuild]); null for another hack. */
        val build: BoundlessBuild? = null,
        /** Boundless Black 2: each added species' National Dex number, by species id ([BOUNDLESS_FIRST_NEW] on). */
        val national: Map<Int, Int> = emptyMap(),
        /** Boundless Black 2: the machines' moves from its ARM9, in [tmMovesBlack]'s order (TM01..TM95, HM01..HM06); empty =
         *  not found. */
        val machines: IntArray = IntArray(0),
        /** Boundless Black 2's Town Map places (`/a/0/8/5` member 1) and each zone's place among them (-1 none). */
        val townMapPlaces: List<Gen5TownMapPlace> = emptyList(),
        val townMapZones: IntArray = IntArray(0),
        /** Boundless Black 2's species' forms with a record of their own ([Form]). */
        val forms: List<Form> = emptyList(),
    ) {
        val formById: Map<Int, Form> by lazy { forms.associateBy { it.id } }
        private val formIds by lazy { forms.associate { ((it.species shl 8) or it.form) to it.id } }
        fun formSpecies(species: Int, form: Int): Int = if (form == 0) species else formIds[(species shl 8) or form] ?: species

        /** The rates for the device's season, as the retail game's world gives its own. */
        fun wildRateWords(): IntArray = wildRates.getOrNull((java.time.LocalDate.now().monthValue - 1) % 4) ?: IntArray(0)

        /** [national] the other way: the species id of each added National Dex number (650 .. 1025). */
        val speciesByNational: Map<Int, Int> by lazy { national.entries.associate { (species, n) -> n to species } }
    }

    @Volatile var data: Data? = null

    /** The running cart's Boundless build (the Poller sets it when it finds the game, before [data] is read); null
     * before, or for another game. */
    @Volatile var running: BoundlessBuild? = null

    /** English type names by the app's ids for the Redux builds: Gen 3's, Fairy in "???"'s place. */
    val reduxTypeNames: Map<Int, String> = typeNamesGlazed
}

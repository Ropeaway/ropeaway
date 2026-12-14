package com.pokedaisy.app.companion.data

import android.graphics.Bitmap
import android.graphics.BitmapFactory
import java.io.File

/**
 * A DS game's POKéDEX (Platinum, HeartGold / SoulSilver): its pages and front pictures, which [NdsArt] takes from the
 * player's own cart into rom-art once ([NdsArt.PLATINUM_DEX], [NdsArt.HEARTGOLD_DEX] ...); the seen / caught flags from
 * the save ([readGen4PokedexState]). Species ids are National Dex numbers (1-493).
 */
class Gen4DexTables(
    /** The pages' file and the pictures' folder under rom-art. */
    val pages: String,
    val fronts: String,
    /** Each machine's move: TM01..TM92, then HM01..HM08 (the games' HM05 differ); Black's TM01..TM95, HM01..HM06. */
    val tmMoves: IntArray,
    /** How many of [tmMoves] are TMs (the rest HMs). */
    val tmCount: Int = 92,
    /** The last National Dex number (an evolution past it is dropped). */
    val lastSpecies: Int = 493,
    /** Gen 5's evolution methods ([Gen4Dex.parse]). */
    val gen5: Boolean = false,
    /** Origin HeartGold's: HeartGold's methods, hg-engine's from 27 ([Gen4Dex.originEvoReqs]). */
    val origin: Boolean = false,
    /** The machines' moves read from the cart when they aren't fixed ([OriginHeartGold]); null = [tmMoves]. */
    val machineMoves: (() -> IntArray)? = null,
    /** National number -> the cart's species id, where its pages and fronts are by species ids that aren't the National
     * Dex's ([HeartfeltGold.speciesOf]); null = the same numbers. */
    val speciesOf: ((Int) -> Int)? = null,
    /** [speciesOf] the other way (0 = not in the National Dex). */
    val nationalOf: ((Int) -> Int)? = null,
    /** Boundless Black 2's: Gen 5's evolution methods, its own from 32 ([Gen4Dex.boundlessEvoReqs]). */
    val boundless: Boolean = false,
) {
    val moves: IntArray get() = machineMoves?.invoke() ?: tmMoves
}

val GEN4_DEX_PLATINUM = Gen4DexTables(NdsArt.PLATINUM_DEX, NdsArt.PLATINUM_FRONT, tmMovesPlatinum)
val GEN4_DEX_HEARTGOLD = Gen4DexTables(NdsArt.HEARTGOLD_DEX, NdsArt.HEARTGOLD_FRONT, tmMovesHeartGold)

/** Platinum's dex: Sinnoh's 210 (their order from the cart, [Gen4Dex.regionalOrder]) and the National Dex's 493, in
 * feet and pounds as the US game prints its pages. */
val POKEDEX_PLATINUM = PokedexTables(
    entries = 0, frontPics = 0, palettes = 0, speciesInfo = 0, speciesToNational = 0, abilityNames = 0, footprints = 0,
    speciesCount = 494, nationalCount = 493, regionalCount = 210, regionName = "SINNOH",
    gen4 = GEN4_DEX_PLATINUM, categorySuffix = "Pokémon",
)

/** Diamond / Pearl's dex: Sinnoh's 151 (their order from the cart's pokezukan) and the National Dex's 493, its pages
 * and pictures from their own cart ([NdsArt.DIAMOND_DEX]); Platinum's TMs and HMs, which they share. */
val GEN4_DEX_DIAMOND = Gen4DexTables(NdsArt.DIAMOND_DEX, NdsArt.DIAMOND_FRONT, tmMovesPlatinum)

val POKEDEX_DIAMOND = POKEDEX_PLATINUM.copy(regionalCount = 151, gen4 = GEN4_DEX_DIAMOND)

/** Renegade Platinum's dex ([RenegadePlatinum]): Platinum's, its pages and pictures from its own cart, its machines too
 * (five TMs teach other moves). */
val GEN4_DEX_RENEGADE = Gen4DexTables(
    NdsArt.RENEGADE_DEX, NdsArt.RENEGADE_FRONT, IntArray(0),
    machineMoves = { RenegadePlatinum.data?.machines ?: IntArray(0) },
)

val POKEDEX_RENEGADE = POKEDEX_PLATINUM.copy(gen4 = GEN4_DEX_RENEGADE)

/** HeartGold / SoulSilver's dex: Johto's 256 (their order from the cart, [Gen4Dex.regionalOrder]) and the National Dex's
 * 493, in feet and pounds as the US games print their pages. */
val POKEDEX_HEARTGOLD = PokedexTables(
    entries = 0, frontPics = 0, palettes = 0, speciesInfo = 0, speciesToNational = 0, abilityNames = 0, footprints = 0,
    speciesCount = 494, nationalCount = 493, regionalCount = 256, regionName = "JOHTO",
    gen4 = GEN4_DEX_HEARTGOLD, categorySuffix = "Pokémon",
)

/** Origin HeartGold's dex ([OriginHeartGold]): one list, the National Dex's 1025 in its order, from its cart; its 130 TMs
 * and 8 HMs, also from its cart. */
val GEN4_DEX_ORIGIN = Gen4DexTables(
    NdsArt.ORIGIN_DEX, NdsArt.ORIGIN_FRONT, IntArray(0), tmCount = 130, lastSpecies = OriginHeartGold.LAST_NATIONAL, origin = true,
    machineMoves = { OriginHeartGold.data?.machines?.let(OriginHeartGold::dexMachines) ?: IntArray(0) },
)

val POKEDEX_ORIGIN = POKEDEX_HEARTGOLD.copy(
    speciesCount = OriginHeartGold.LAST_NATIONAL + 1, nationalCount = OriginHeartGold.LAST_NATIONAL,
    regionalCount = OriginHeartGold.LAST_NATIONAL, regionName = null, gen4 = GEN4_DEX_ORIGIN,
)

/** HeartFelt Gold's dex ([HeartfeltGold]): its pages and fronts by its species ids to [HeartfeltGold.LAST_SPECIES], listed
 * as the National Dex's 1025 ([HeartfeltGold.speciesOf]); TM01..TM100 then HM01..HM08, their moves from its cart. Its
 * evolution methods are read as retail's, as the desktop's DEX reads them (past 26 hg-engine's own: a special condition). */
val GEN4_DEX_HEARTFELT = Gen4DexTables(
    NdsArt.HEARTFELT_DEX, NdsArt.HEARTFELT_FRONT, IntArray(0), tmCount = 100, lastSpecies = HeartfeltGold.LAST_SPECIES,
    machineMoves = { HeartfeltGold.data?.machines ?: IntArray(0) },
    speciesOf = HeartfeltGold::speciesOf, nationalOf = HeartfeltGold::nationalOf,
)

/** One list, the National Dex's, as Origin HeartGold's ([POKEDEX_ORIGIN]); its species ids run to 1534. */
val POKEDEX_HEARTFELT = POKEDEX_HEARTGOLD.copy(
    speciesCount = HeartfeltGold.LAST_SPECIES + 1, nationalCount = HeartfeltGold.LAST_NATIONAL,
    regionalCount = HeartfeltGold.LAST_NATIONAL, regionName = null, gen4 = GEN4_DEX_HEARTFELT,
)

/** A dex read from the cart (a Game Boy's bytes, a DS game's files), not a GBA ROM's tables. */
val PokedexTables.cartDex: Boolean get() = gameBoy || gen4 != null

object Gen4Dex {
    /** One cart's pages and the rest of each species' row, as NdsArt wrote them. */
    internal class Pages(
        val entries: Map<Int, DexEntry>,
        /** National numbers in the regional Dex's order (Sinnoh's, Johto's). */
        val regional: IntArray,
        val evolutions: Map<Int, List<EvoLink>>,
        val levelUp: Map<Int, List<LevelMove>>,
        /** TM01 .. TM92 then HM01 .. HM08 a bit each, low bit first. */
        val machines: Map<Int, ByteArray>,
    )

    @Volatile private var pagesFor: Pair<String, Long>? = null
    @Volatile private var pages: Pages? = null

    /** No.[national]'s page, or null before the cart's pages are in. */
    fun entry(t: Gen4DexTables, national: Int): DexEntry? = load(t)?.entries?.get(t.speciesOf?.invoke(national) ?: national)

    /** The regional Dex's order (national numbers), once loaded; [regionalOrder] loads it. */
    fun cachedRegionalOrder(t: Gen4DexTables): IntArray? = pages?.takeIf { pagesFor?.first == pathOf(t) }?.regional

    fun regionalOrder(t: Gen4DexTables): IntArray? = load(t)?.regional?.takeIf { it.isNotEmpty() }

    fun evolutions(t: Gen4DexTables): Map<Int, List<EvoLink>>? = load(t)?.evolutions?.takeIf { it.isNotEmpty() }

    fun levelUp(t: Gen4DexTables, species: Int): List<LevelMove>? = load(t)?.levelUp?.get(species)

    /** [species]' TMs and HMs ("TM06", the move), from the cart's bits and the bag's machine list. */
    fun machines(t: Gen4DexTables, species: Int): List<TeachMove>? {
        val bits = load(t)?.machines?.get(species) ?: return null
        val moves = t.moves
        return moves.indices.filter { i -> i / 8 < bits.size && (bits[i / 8].toInt() shr (i % 8)) and 1 != 0 }.map { i ->
            TeachMove(if (i < t.tmCount) "TM%02d".format(i + 1) else "HM%02d".format(i - t.tmCount + 1), moves[i])
        }
    }

    private fun pathOf(t: Gen4DexTables): String? = NdsArt.dir?.let { File(it, t.pages).path }

    private fun load(t: Gen4DexTables): Pages? {
        val dir = NdsArt.dir ?: return null
        val f = File(dir, t.pages)
        if (!f.isFile) return null
        val key = f.path to f.lastModified()
        if (pagesFor != key) synchronized(this) {
            if (pagesFor != key) {
                pages = runCatching { parse(f.readLines(), t.lastSpecies, t.gen5, t.origin, t.nationalOf != null, t.boundless) }.getOrNull()
                pagesFor = key
            }
        }
        return pages
    }

    /** The front picture (80 x 80, the dex page shows it whole). */
    fun front(t: Gen4DexTables, species: Int): Bitmap? {
        val dir = NdsArt.dir ?: return null
        val f = File(dir, "${t.fronts}/$species.png")
        return if (f.isFile) runCatching { BitmapFactory.decodeFile(f.path) }.getOrNull() else null
    }

    /** NdsArt's lines: species, category, description, height dm, weight hg, the six stats (the page's order), type 1 / 2,
     * catch rate, gender ratio, egg groups 1 / 2, abilities 1 / 2; then (a cart read since v8) the regional number, the
     * evolutions, the level-up moves and the TM / HM bits; Black's a hidden ability last. Evolutions to past
     * [lastSpecies] are dropped; [gen5]: their methods are Gen 5's ([gen5EvoReqs]). [bySpecies]: the rows are by species id,
     * the regional number the National Dex's (HeartFelt Gold's): each entry's number, and the order is the national one. */
    internal fun parse(
        lines: List<String>, lastSpecies: Int = 493, gen5: Boolean = false, origin: Boolean = false, bySpecies: Boolean = false,
        boundless: Boolean = false,
    ): Pages {
        val entries = HashMap<Int, DexEntry>()
        val regional = HashMap<Int, Int>()
        val evolutions = HashMap<Int, List<EvoLink>>()
        val levelUp = HashMap<Int, List<LevelMove>>()
        val machines = HashMap<Int, ByteArray>()
        for (line in lines) {
            val c = line.split('\t')
            if (c.size < 19) continue
            val n = c[0].toIntOrNull() ?: continue
            fun i(k: Int) = c.getOrNull(k)?.toIntOrNull() ?: 0
            entries[n] = DexEntry(
                national = if (bySpecies) i(19) else n,
                species = n,
                category = c[1].removeSuffix(" Pokémon").removeSuffix(" POKéMON"),
                heightDm = i(3),
                weightHg = i(4),
                description = c[2].replace("\\n", " "),
                // the cart's type ids: Gen 5's skip ??? (FIRE 9), the app keeps Gen 3's
                type1 = if (gen5) gen5Type(i(11)) else i(11),
                type2 = if (gen5) gen5Type(i(12)) else i(12),
                baseStats = (5..10).map(::i),
                abilities = listOf(c[17], c[18]).filter { it.isNotBlank() }.distinct(),
                hiddenAbility = c.getOrNull(23)?.takeIf { it.isNotBlank() && it != c[17] && it != c[18] },
                catchRate = i(13),
                genderRatio = i(14),
                eggGroups = listOf(i(15), i(16)).distinct().mapNotNull { eggGroupName(it) },
            )
            if (i(19) > 0) regional[i(19)] = n
            c.getOrNull(20)?.takeIf { it.isNotEmpty() }?.split(';')?.mapNotNull { e ->
                val (m, p, to) = e.split(',').map { it.toIntOrNull() ?: return@mapNotNull null }.takeIf { it.size == 3 } ?: return@mapNotNull null
                if (to !in 1..lastSpecies || to == n) null
                else EvoLink(n, to, when {
                    gen5 && boundless -> boundlessEvoReqs(m, p)
                    gen5 -> gen5EvoReqs(m, p)
                    origin -> originEvoReqs(m, p)
                    else -> evoReqs(m, p)
                })
            }?.distinct()?.takeIf { it.isNotEmpty() }?.let { evolutions[n] = it }
            c.getOrNull(21)?.takeIf { it.isNotEmpty() }?.split(',')?.mapNotNull { e ->
                val (lv, mv) = e.split(':').map { it.toIntOrNull() ?: return@mapNotNull null }.takeIf { it.size == 2 } ?: return@mapNotNull null
                if (mv == 0 || lv > 100) null else LevelMove(lv, mv)
            }?.let { levelUp[n] = it }
            c.getOrNull(22)?.takeIf { it.length >= 2 && it.length % 2 == 0 }?.let { hex ->
                runCatching { ByteArray(hex.length / 2) { hex.substring(it * 2, it * 2 + 2).toInt(16).toByte() } }.getOrNull()
            }?.let { machines[n] = it }
        }
        val order = regional.keys.sorted().let { nums -> IntArray(nums.size) { if (bySpecies) nums[it] else regional.getValue(nums[it]) } }
        return Pages(entries, order, evolutions, levelUp, machines)
    }

    /** Origin HeartGold's methods (hg-engine's, read off its evolution data: the species and the items they take): HeartGold's
     * 1 - 26 as they are (its trade evolutions are 18 / 6 now: a held item), then 27 a move of type [p], 28 / 29 a level by
     * day / night, 30 a level in the rain, 31 a level with a Dark Pokémon along, 33 [p] critical hits in a battle, 34 999 of
     * item [p] in the bag (GIMMIGHOUL), 37 a level-up holding [p], 38 [p] HP lost to recoil, 40 [p] steps, 41 a level (its
     * Union Circle check left out); 35 / 36 (KUBFU's scrolls, YAMASK's damage) and the rest a special condition. */
    internal fun originEvoReqs(m: Int, p: Int): List<EvoReq> {
        val level = if (p in 1..100) EvoReq.Level(p) else EvoReq.LevelUp
        return when (m) {
            in 1..26 -> evoReqs(m, p)
            27 -> listOf(EvoReq.LevelUp, EvoReq.KnowsMoveType(p))
            28 -> listOf(level, EvoReq.Time(EvoTime.DAY))
            29 -> listOf(level, EvoReq.Time(EvoTime.NIGHT))
            30 -> listOf(level, EvoReq.Weather(EvoReq.WEATHER_RAIN))
            31 -> listOf(level, EvoReq.DarkInParty)
            33 -> listOf(EvoReq.Crits(p))
            34 -> listOf(EvoReq.LevelUp, EvoReq.BagCount(p, 999))
            37 -> listOf(EvoReq.LevelUp, EvoReq.Hold(p))
            38 -> listOf(EvoReq.Recoil(p))
            40 -> listOf(EvoReq.LevelUp, EvoReq.Steps(p))
            41 -> listOf(level)
            else -> listOf(EvoReq.Special)
        }
    }

    /** Boundless Black 2's methods (read off its evolution data: the species and what they take): Gen 5's to 27, then 32 /
     * 33 a level by day / night, 34 a level ([p]'s low byte) with a Dark Pokémon along, 35 a level in the rain, 36 / 37
     * friendship by day / night, 38 [p] steps, 39 friendship, 41 and 44 an item used, 42 friendship and a move of type
     * [p]'s low byte (Gen 5's ids: Fairy 17); 45 and the rest a special condition. PokeDaisy 1.7.1's, as the desktop's
     * ds_boundless_evo. */
    internal fun boundlessEvoReqs(m: Int, p: Int): List<EvoReq> {
        val level = if (p in 1..100) EvoReq.Level(p) else EvoReq.LevelUp
        val lowLevel = (p and 0xFF).let { if (it in 1..100) EvoReq.Level(it) else EvoReq.LevelUp }
        return when (m) {
            in 1..27 -> gen5EvoReqs(m, p)
            32 -> listOf(level, EvoReq.Time(EvoTime.DAY))
            33 -> listOf(level, EvoReq.Time(EvoTime.NIGHT))
            34 -> listOf(lowLevel, EvoReq.DarkInParty)
            35 -> listOf(level, EvoReq.Weather(EvoReq.WEATHER_RAIN))
            36 -> listOf(EvoReq.LevelUp, EvoReq.Friendship, EvoReq.Time(EvoTime.DAY))
            37 -> listOf(EvoReq.LevelUp, EvoReq.Friendship, EvoReq.Time(EvoTime.NIGHT))
            38 -> listOf(EvoReq.LevelUp, EvoReq.Steps(p))
            39 -> listOf(EvoReq.LevelUp, EvoReq.Friendship)
            41, 44 -> listOf(EvoReq.UseItem(p))
            42 -> listOf(EvoReq.LevelUp, EvoReq.Friendship, EvoReq.KnowsMoveType(gen5Type(p and 0xFF)))
            45 -> listOf(lowLevel, EvoReq.Special)
            else -> listOf(EvoReq.Special)
        }
    }

    /** Gen 5's methods (Black / White): Gen 4's with 7 a trade with another Pokémon ([p] the other one's species, as
     * NdsArt writes it) put in, every later one a number up (8 an item used, ..., 27 the ice rock). */
    internal fun gen5EvoReqs(m: Int, p: Int): List<EvoReq> = when {
        m == 7 -> if (p > 0) listOf(EvoReq.Trade, EvoReq.TradeFor(p)) else listOf(EvoReq.Trade)
        m > 7 -> evoReqs(m - 1, p)
        else -> evoReqs(m, p)
    }

    /** pokeheartgold's EVO_* (include/constants/pokemon.h; pokeplatinum's generated/evolution_methods.txt: the same): Gen 3's 1-15, then 16 / 17 a stone on a male / female, 18 /
     * 19 holding an item by day / night, 20 knowing a move, 21 another Pokémon in the party, 22 / 23 a level as a male /
     * female, 24-26 levelling up at a place (Sinnoh's magnetic field, moss rock, ice rock). */
    internal fun evoReqs(m: Int, p: Int): List<EvoReq> {
        val level = if (p in 1..100) EvoReq.Level(p) else EvoReq.LevelUp
        return when (m) {
            1 -> listOf(EvoReq.LevelUp, EvoReq.Friendship)
            2 -> listOf(EvoReq.LevelUp, EvoReq.Friendship, EvoReq.Time(EvoTime.DAY))
            3 -> listOf(EvoReq.LevelUp, EvoReq.Friendship, EvoReq.Time(EvoTime.NIGHT))
            4, 13 -> listOf(level)
            5 -> listOf(EvoReq.Trade)
            6 -> listOf(EvoReq.Trade, EvoReq.Hold(p))
            7 -> listOf(EvoReq.UseItem(p))
            8 -> listOf(level, EvoReq.Stats(1))
            9 -> listOf(level, EvoReq.Stats(0))
            10 -> listOf(level, EvoReq.Stats(-1))
            11, 12 -> listOf(level, EvoReq.Random)
            14 -> listOf(level, EvoReq.SpareSlot)
            15 -> listOf(EvoReq.LevelUp, EvoReq.Beauty(p))
            16 -> listOf(EvoReq.UseItem(p), EvoReq.Gender(female = false))
            17 -> listOf(EvoReq.UseItem(p), EvoReq.Gender(female = true))
            18 -> listOf(EvoReq.LevelUp, EvoReq.Hold(p), EvoReq.Time(EvoTime.DAY))
            19 -> listOf(EvoReq.LevelUp, EvoReq.Hold(p), EvoReq.Time(EvoTime.NIGHT))
            20 -> listOf(EvoReq.LevelUp, EvoReq.KnowsMove(p))
            21 -> listOf(EvoReq.LevelUp, EvoReq.SpeciesInParty(p))
            22 -> listOf(level, EvoReq.Gender(female = false))
            23 -> listOf(level, EvoReq.Gender(female = true))
            24, 25, 26 -> listOf(EvoReq.LevelUp, EvoReq.SomePlace)
            else -> listOf(EvoReq.Special)
        }
    }
}

/**
 * The save's Pokédex ([Gen4Config.pokedexOff] into the SaveData's body: magic 0xBEEFCAFE, caught then seen - a bit per
 * species, No.1 first - and the National Dex's byte at [Gen4Config.nationalDexOff]): null before the save is loaded. The
 * bits are by species id: a dex whose ids aren't national numbers ([Gen4DexTables.speciesOf]) has each number's own.
 */
fun readGen4PokedexState(r: MemoryReader, cfg: Gen4Config, body: Long): PokedexState? {
    val off = cfg.pokedexOff ?: return null
    val tables = cfg.pokedexTables ?: return null
    val flagBytes = cfg.dexFlagBytes
    val size = 4 + 4 * flagBytes + 0x50
    val d = r.readCoreMemory(body + off, maxOf(size, 0x340))
    if (d.size < maxOf(size, 0x340)) return null
    val magic = (d[0].toLong() and 0xFF) or ((d[1].toLong() and 0xFF) shl 8) or ((d[2].toLong() and 0xFF) shl 16) or ((d[3].toLong() and 0xFF) shl 24)
    if (magic != 0xBEEFCAFEL) return null
    val id = tables.gen4?.speciesOf
    fun bit(base: Int, n: Int): Boolean {
        val s = id?.invoke(n) ?: n
        return s in 1..flagBytes * 8 && (d[base + (s - 1) / 8].toInt() shr ((s - 1) % 8)) and 1 != 0
    }
    val seen = (1..tables.nationalCount).filter { bit(4 + flagBytes, it) }.toSet()
    val caught = (1..tables.nationalCount).filter { bit(4, it) && it in seen }.toSet()
    return PokedexState(tables, seen, caught, national = d[cfg.nationalDexOff].toInt() != 0)
}

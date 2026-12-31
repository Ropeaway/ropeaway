package com.pokedaisy.app.companion.data

/**
 * The GUIDE tab's content: a few short pages per game (how the game works,
 * where the useful things are, what to do when stuck) plus pages built live
 * from the ROM and the save (HERE, NEXT BOSS, EVOLUTIONS). Every entry is
 * spoiler-safe until tapped - its [GuideEntry.title] is always shown, the
 * [GuideEntry.hint] after one tap and the [GuideEntry.answer] after another
 * (or straight away when there's no hint).
 *
 * Hand-written content is in our own words, from each game's own data (for
 * FireRed / Emerald, the decomp's map scripts), never copied from community
 * docs. It's AI-assisted, so the tab says so before it's first read
 * ([GameGuide.verified] false adds that it hasn't been checked in-game).
 */
data class GuideEntry(
    val title: String,
    val answer: String,
    val hint: String? = null,
    /** How to tell the player already has this (WHERE IS); null = nothing to have. */
    val have: Have? = null,
    /** Short text right of the title, always shown (levels / odds on HERE). */
    val detail: String? = null,
    /** Species whose icon leads the row; 0 = none. */
    val icon: Int = 0,
    /** Resolved [have] (pages built from the save set it directly). */
    val owned: Boolean = false,
    /** HERE's wild rows: the species WILD PIN can pin from it ([WildPin]); 0 = no PIN. */
    val pinSpecies: Int = 0,
    /** [pinSpecies]'s encounter method (its slot array). */
    val pinMethod: WildPin.Method? = null,
    /** Area names (as the game's map shows them) this is about - HERE lists it there under TO DO. */
    val areas: List<String> = emptyList(),
    /** Whether it holds on a randomized game ([gameRandomized]). */
    val randomized: Randomized = Randomized.ANY,
    /** [detail] in LEVEL CAP's orange (TEAM CHECK's NO ANSWER). */
    val warn: Boolean = false,
) {
    /** Taps until the answer shows: one straight to it, two via the hint; 0 = nothing hidden. */
    val steps: Int get() = when {
        answer.isEmpty() -> 0
        hint == null -> 1
        else -> 2
    }
}

/** Whether a hand-written entry or section holds on a randomized game ([gameRandomized], [RandomizedRetail]). */
enum class Randomized {
    /** Either way: the story, key items, HMs. */
    ANY,
    /** Only unrandomized: it names a Pokémon or an item a randomizer moves (a gift, a legendary, an item ball). */
    HIDE,
    /** Only randomized: about the randomized game itself. */
    ONLY,
}

/** [note]: a line under the heading (a boss's ace level vs. yours). */
data class GuideSection(
    val heading: String,
    val entries: List<GuideEntry>,
    val note: String? = null,
    val randomized: Randomized = Randomized.ANY,
    /** A tag after the heading (NewFeatures' NEW while the section is new). */
    val badge: String? = null,
)

data class GuidePage(val title: String, val sections: List<GuideSection>) {
    val size: Int get() = sections.sumOf { it.entries.size }
}

/** [g]'s pages as they read on a game that is ([randomized]) or isn't randomized: what doesn't hold there left out. */
private fun shownPages(g: GameGuide, randomized: Boolean): List<GuidePage> {
    fun shows(r: Randomized) = r == Randomized.ANY || (r == Randomized.ONLY) == randomized
    return g.pages.map { p ->
        p.copy(sections = p.sections.filter { shows(it.randomized) }.map { s -> s.copy(entries = s.entries.filter { shows(it.randomized) }) }
            .filter { it.entries.isNotEmpty() })
    }.filter { it.sections.isNotEmpty() }
}

data class GameGuide(
    val pages: List<GuidePage>,
    val verified: Boolean = true,
    /** The boss order NEXT BOSS walks through; empty = no such page. */
    val bosses: List<Boss> = emptyList(),
    /** [bosses] in the order for the map group the player is on (Quetzal: its three regions are
     * separate campaigns, the one you're in first); null = [bosses]. */
    val bossesFor: ((mapGroup: Int) -> List<Boss>)? = null,
    /** HERE's wild Pokémon and NEXT BOSS's teams from tables of the game's own instead of the GBA ROM tables
     * [GuideTables] reads (a Game Boy game); null = those. */
    val world: GuideWorld? = null,
    /** A DS hack's evolutions read from its cart ([CartGuide]): its EVOLUTIONS page; null = the ROM's table, if any. */
    val evolutions: List<EvoLink>? = null,
) {
    /** These pages as an unrandomized ([plain]) and a randomized ([randomizedView]) game reads them ([Randomized]); this
     * guide itself where it has no lines of either kind (most games). */
    val plain: GameGuide by lazy { if (marked) copy(pages = shownPages(this, randomized = false)) else this }
    val randomizedView: GameGuide by lazy { if (marked) copy(pages = shownPages(this, randomized = true)) else this }
    private val marked: Boolean
        get() = pages.any { p -> p.sections.any { s -> s.randomized != Randomized.ANY || s.entries.any { it.randomized != Randomized.ANY } } }
}

/**
 * A game whose wild Pokémon and boss teams the guide has as data of its own (Polished Crystal's, generated from its
 * release ROMs): what the save would meet, from its [SaveProgress] (the time of day, the badges held).
 */
interface GuideWorld {
    /** Map [group].[num]'s wild Pokémon now (empty lists when it has none). */
    fun encounters(group: Int, num: Int, progress: SaveProgress?): MapEncounters
    /** Trainer [trainer]'s team, as [Boss.trainer] names it. */
    fun party(trainer: Int, progress: SaveProgress?): List<TrainerMon>
    /** The time of day HERE's lists are for (an English word: MORNING, DAY, EVENING, NIGHT); null = no clock. */
    fun clockNote(progress: SaveProgress?): String? = null
}

/** Something the save can show the player already has. */
sealed interface Have {
    /** An event flag the game sets when it's handed over (key items that aren't bag items, like the RUNNING SHOES). */
    data class Flag(val flag: Int) : Have
    /** Every one of these event flags set (each spot an item lies in picked up). */
    data class Flags(val flags: List<Int>) : Have
    /** An item in the bag (HMs and key items can't be tossed). */
    data class Item(val item: Int) : Have
    /** Any of these national dex numbers caught. */
    data class Caught(val national: List<Int>) : Have {
        constructor(vararg n: Int) : this(n.toList())
    }
}

/** What the save says the player has, for [Have] checks; any part may be missing (null = unknown). */
class GuideContext(val progress: SaveProgress?, val bag: Set<Int>?, val caught: Set<Int>?) {
    fun has(h: Have?): Boolean = when (h) {
        null -> false
        is Have.Flag -> progress?.flag(h.flag) == true
        is Have.Flags -> progress != null && h.flags.isNotEmpty() && h.flags.all { progress.flag(it) }
        is Have.Item -> bag?.contains(h.item) == true
        is Have.Caught -> caught != null && h.national.any { it in caught }
    }
}

/**
 * A boss fight NEXT BOSS can point at. [done] = the flag set once it's won
 * (a badge, or an Elite Four room's own flag); [trainer] picks the trainer
 * id from the save (the champion depends on the starter, the Elite Four on
 * whether rematches are on).
 */
data class Boss(
    val title: String,
    val where: String,
    val done: Int,
    /** Teams the game picks between at run time that the save can't settle
     * (Unbound's difficulty): each shown under its label. Empty = [trainer]. */
    val variants: List<Pair<String, Int>> = emptyList(),
    /** [variants] that follow the save (Amethyst's RAINE brings a team for
     * the badges you hold, in each difficulty); null = [variants]. */
    val variantsFor: ((SaveProgress) -> List<Pair<String, Int>>)? = null,
    /** When beating it isn't a single flag (Heart and Soul's Elite Four count
     * up a var during a League run); null = [done]. */
    val doneIf: ((SaveProgress) -> Boolean)? = null,
    val trainer: (SaveProgress) -> Int,
) {
    fun isDone(p: SaveProgress): Boolean = doneIf?.invoke(p) ?: p.flag(done)

    /** The teams to show: (label or null, trainer id). */
    fun teams(p: SaveProgress): List<Pair<String?, Int>> =
        (variantsFor?.invoke(p) ?: variants).ifEmpty { null }?.map { it.first to it.second } ?: listOf(null to trainer(p))

    /** Every trainer id this boss may be, for loading their teams. */
    fun trainers(p: SaveProgress): List<Int> = teams(p).map { it.second }
}

/**
 * Which guide (hand-written text and HERE's area data) a game gets. LeafGreen
 * runs as FireRed and Ruby / Sapphire as Emerald - same species, items and
 * map sections - but their guides differ, so each game's [GuideTables] names
 * its own.
 */
enum class GuideId {
    FIRERED, LEAFGREEN, EMERALD, RUBY, SAPPHIRE, HEART_AND_SOUL, UNBOUND, RADICAL_RED, ODYSSEY, GAIA, AMETHYST, AMETHYST_V141, CELIA, GLAZED,
    IMPERIUM, QUETZAL, LAZARUS, SEAGLASS, TMT2, SOULGOLD, ORANGE_ISLANDS,
    // Recharged Yellow v1.9.7, and its earlier releases with their own area data (same guide text).
    RECHARGED_YELLOW, RECHARGED_YELLOW_V180, RECHARGED_YELLOW_V190, RECHARGED_YELLOW_V194,
    MARIOMON,
    ULTRA_VIOLET, SWORD_SHIELD, ROCKET_EDITION, ASH_GRAY, GHOST_GREY, ELITE_REDUX, TEAM_ROCKET, WISHES, DREAMSTONE, MONOMYTH,
    PETALBURG, PETALBURG_V1_14_2, WISHES_V1_3_2,
    ROWE,
    // Monomyth v1.1 and v1.2: v1.0's guide, each its own area data.
    MONOMYTH_V1_2,
    MONOMYTH_V1_1,
    // Aesthetic Red: FireRed's League, its own gyms' teams and maps.
    AESTHETIC_RED,
    SUPER_EMERALD,
    TOURMALINE,
    MU_MAGMA,
    GEN3_EVOLVED_V1_1_3,
    GEN3_EVOLVED_V1_1_7,
    CERULEUM_ALT,
    INVESTIGATIONS,
    LIGHT_PLATINUM,
    RUBY_DESTINY,
    CRESTFALL_V2_1_0,
    HNS_LEGENDS_M9_17F,
    EMERALD_EXTENDED_CUT,
    RIVERTEAL,
    CRYSTAL_ADVANCE_REDUX_6_12_26,
    CROWN,
    ADVENTURE_RED,
    TEAM_ROCKET_JJ,
    SORS,
    SAIPH_2,
    SAIPH,
    DREAMS,
    RHYTHM_V1_7_0,
    SPIRITS_OF_THE_STORM,
    EPSILON_EMERALD,
    LIQUID_CRYSTAL,
    ELYSIUM,
    CLOVER,
    // Team Rocket Dragonsden 1.5 (the 2026 rebuild keeps TEAM_ROCKET: HERE only).
    TEAM_ROCKET_V1_5,
    // Modern Emerald: Emerald's bosses, its own maps.
    MODERN_EMERALD,
    // Let's Go Pikachu and Eevee share their text and maps, not their wild Pokémon.
    LETS_GO,
    // Quetzal Alpha 0.8.4: Hoenn alone (Alpha 9 added Johto and Kanto).
    QUETZAL_V084,
    GS_CHRONICLES,
    RECHARGED_EMERALD,
    EMERALD_LEGACY,
    POLISHED_CRYSTAL,
    // The DS games: HeartGold and SoulSilver share their text, not their wild Pokémon.
    PLATINUM, HEARTGOLD, SOULSILVER, DIAMOND, PEARL,
    // Origin HeartGold, its guide read from the player's cart (CartGuide).
    ORIGIN_HEARTGOLD,
    // The Game Boy games: Yellow (all five languages), Red, Blue, retail Crystal, and the Legacy hacks.
    YELLOW, RED, BLUE, CRYSTAL, YELLOW_LEGACY, CRYSTAL_LEGACY, GOLD, SILVER,
    // Gen 5 (Gen5World, from the cart).
    BLACK, WHITE, BLACK2, WHITE2,
    // DS hacks whose guide is read from the player's cart (CartGuide): Sacred Gold and Storm Silver; the Black 2 /
    // White 2 hacks that have one read (Blaze Black 2 / Volt White 2 Redux, Moon Black 2); Blaze Black.
    SACRED_GOLD, BLACK2_HACK, HEARTFELT_GOLD, RENEGADE_PLATINUM, BLACK_HACK,
}

/** Gold or Silver's USA / Europe cart: the builds GuideGoldSilverGen.kt was checked against (not the German ones). */
private val gen2GoldSilverEnglish get() = activeGen2 === GEN2_GOLD || activeGen2 === GEN2_SILVER

/** [live]'s guide; else by [game] (a config whose tables didn't check out has no live tables). None for a hack the
 * desktop shows no GUIDE for ([guideOff]). */
fun guideId(game: GameKind?, live: GuideTables?): GuideId? = if (guideOff) null else live?.guide ?: when (game) {
    GameKind.FIRERED -> GuideId.FIRERED
    GameKind.EMERALD -> GuideId.EMERALD
    // A Game Boy game: no GBA tables; its guide carries its own (GameGuide.world).
    GameKind.POLISHED_CRYSTAL -> GuideId.POLISHED_CRYSTAL
    GameKind.YELLOW -> GuideId.YELLOW
    GameKind.RED -> GuideId.RED
    GameKind.BLUE -> GuideId.BLUE
    GameKind.CRYSTAL -> GuideId.CRYSTAL
    GameKind.YELLOW_LEGACY -> GuideId.YELLOW_LEGACY
    GameKind.CRYSTAL_LEGACY -> GuideId.CRYSTAL_LEGACY
    // Gold and Silver (USA / Europe): Crystal's engine over their own tables. The German carts keep no guide.
    GameKind.GOLD -> GuideId.GOLD.takeIf { gen2GoldSilverEnglish }
    GameKind.SILVER -> GuideId.SILVER.takeIf { gen2GoldSilverEnglish }
    // A DS game: its guide carries its own tables too (Gen4World).
    // Renegade Platinum runs as PLATINUM, but its wild Pokémon and trainers are its own: read from the cart once NdsArt
    // has (none before). Diamond / Pearl run as PLATINUM too, in a world of their own: theirs (GuideDiamond.kt).
    GameKind.PLATINUM -> when {
        renegadePlatinum -> GuideId.RENEGADE_PLATINUM.takeIf { RenegadePlatinum.data?.guide != null }
        diamondPearl -> if (romGameCode == "APAE") GuideId.PEARL else GuideId.DIAMOND
        else -> GuideId.PLATINUM
    }
    // Origin HeartGold runs as HEARTGOLD, but its world isn't HeartGold's (its own wild Pokémon, trainers, story): no guide.
    // Sacred Gold / Storm Silver: Drayano's wild Pokémon and trainers, read from the cart once NdsArt has (none before).
    GameKind.HEARTGOLD -> when {
        sacredGold -> GuideId.SACRED_GOLD.takeIf { SacredGold.data?.guide != null }
        // HeartFelt Gold: its own wild Pokémon and trainers too, read from the cart once NdsArt has.
        heartfeltGold -> GuideId.HEARTFELT_GOLD.takeIf { HeartfeltGold.data?.guide != null }
        // Origin HeartGold: never HeartGold's guide, but its own read from the cart once NdsArt has (none before).
        originHeartGold -> GuideId.ORIGIN_HEARTGOLD.takeIf { OriginHeartGold.data?.guide != null }
        else -> GuideId.HEARTGOLD
    }
    GameKind.SOULSILVER -> if (sacredGold) GuideId.SACRED_GOLD.takeIf { SacredGold.data?.guide != null } else GuideId.SOULSILVER
    // The Black / White hacks (Gen5Hack) run as the retail game, but their wild Pokémon and trainers are their own: no
    // guide, unless their cart's has been read (the Redux builds, Moon Black 2, Blaze Black).
    GameKind.BLACK -> if (gen5Hack) GuideId.BLACK_HACK.takeIf { Gen5Hack.data?.guide != null } else GuideId.BLACK
    GameKind.WHITE -> if (gen5Hack) null else GuideId.WHITE
    GameKind.BLACK2 -> if (gen5Hack) GuideId.BLACK2_HACK.takeIf { Gen5Hack.data?.guide != null } else GuideId.BLACK2
    GameKind.WHITE2 -> if (gen5Hack) GuideId.BLACK2_HACK.takeIf { Gen5Hack.data?.guide != null } else GuideId.WHITE2
    else -> null
}

/** The hand-written guide [id] has, if one has been written, as it reads on a game that is ([randomized]: the running
 * one by default, [gameRandomized]) or isn't randomized; null = every line, whichever ([Randomized]). */
fun gameGuide(id: GuideId?, randomized: Boolean? = gameRandomized): GameGuide? = wholeGuide(id)?.let {
    when (randomized) {
        null -> it
        true -> it.randomizedView
        false -> it.plain
    }
}

private fun wholeGuide(id: GuideId?): GameGuide? = when (id) {
    GuideId.FIRERED -> GUIDE_FIRERED
    GuideId.LEAFGREEN -> GUIDE_LEAFGREEN
    GuideId.EMERALD -> GUIDE_EMERALD
    GuideId.RUBY -> GUIDE_RUBY
    GuideId.SAPPHIRE -> GUIDE_SAPPHIRE
    GuideId.HEART_AND_SOUL -> GUIDE_HEART_AND_SOUL
    GuideId.UNBOUND -> GUIDE_UNBOUND
    GuideId.RADICAL_RED -> GUIDE_RADICAL_RED
    GuideId.ODYSSEY -> GUIDE_ODYSSEY
    GuideId.GAIA -> GUIDE_GAIA
    GuideId.AMETHYST, GuideId.AMETHYST_V141 -> GUIDE_AMETHYST
    GuideId.CELIA -> GUIDE_CELIA
    GuideId.GLAZED -> GUIDE_GLAZED
    GuideId.IMPERIUM -> GUIDE_IMPERIUM
    GuideId.QUETZAL -> GUIDE_QUETZAL
    GuideId.QUETZAL_V084 -> GUIDE_QUETZAL_V084
    GuideId.LAZARUS -> GUIDE_LAZARUS
    GuideId.SEAGLASS -> GUIDE_SEAGLASS
    GuideId.TMT2 -> GUIDE_TMT2
    GuideId.SOULGOLD -> GUIDE_SOULGOLD
    GuideId.ORANGE_ISLANDS -> GUIDE_ORANGE_ISLANDS
    GuideId.ULTRA_VIOLET -> GUIDE_ULTRA_VIOLET
    GuideId.AESTHETIC_RED -> GUIDE_AESTHETIC_RED
    GuideId.SUPER_EMERALD -> GUIDE_SUPER_EMERALD
    GuideId.TOURMALINE -> GUIDE_TOURMALINE
    GuideId.MU_MAGMA -> GUIDE_MU_MAGMA
    GuideId.GEN3_EVOLVED_V1_1_3 -> GUIDE_GEN3_EVOLVED_V1_1_3
    GuideId.GEN3_EVOLVED_V1_1_7 -> GUIDE_GEN3_EVOLVED_V1_1_7
    GuideId.CERULEUM_ALT -> GUIDE_CERULEUM_ALT
    GuideId.INVESTIGATIONS -> GUIDE_INVESTIGATIONS
    GuideId.LIGHT_PLATINUM -> GUIDE_LIGHT_PLATINUM
    GuideId.RUBY_DESTINY -> GUIDE_RUBY_DESTINY
    GuideId.CRESTFALL_V2_1_0 -> GUIDE_CRESTFALL_V2_1_0
    GuideId.HNS_LEGENDS_M9_17F -> GUIDE_HNS_LEGENDS_M9_17F
    GuideId.EMERALD_EXTENDED_CUT -> GUIDE_EMERALD_EXTENDED_CUT
    GuideId.RIVERTEAL -> GUIDE_RIVERTEAL
    GuideId.CRYSTAL_ADVANCE_REDUX_6_12_26 -> GUIDE_CRYSTAL_ADVANCE_REDUX_6_12_26
    GuideId.CROWN -> GUIDE_CROWN
    GuideId.ADVENTURE_RED -> GUIDE_ADVENTURE_RED
    GuideId.TEAM_ROCKET_JJ -> GUIDE_TEAM_ROCKET_JJ
    GuideId.SORS -> GUIDE_SORS
    GuideId.SAIPH_2 -> GUIDE_SAIPH_2
    GuideId.SAIPH -> GUIDE_SAIPH
    GuideId.DREAMS -> GUIDE_DREAMS
    GuideId.RHYTHM_V1_7_0 -> GUIDE_RHYTHM_V1_7_0
    GuideId.SPIRITS_OF_THE_STORM -> GUIDE_SPIRITS_OF_THE_STORM
    GuideId.EPSILON_EMERALD -> GUIDE_EPSILON_EMERALD
    GuideId.LIQUID_CRYSTAL -> GUIDE_LIQUID_CRYSTAL
    GuideId.ELYSIUM -> GUIDE_ELYSIUM
    GuideId.CLOVER -> GUIDE_CLOVER
    GuideId.TEAM_ROCKET_V1_5 -> GUIDE_TEAM_ROCKET_V1_5
    GuideId.MODERN_EMERALD -> GUIDE_MODERN_EMERALD
    GuideId.ROCKET_EDITION -> GUIDE_ROCKET_EDITION
    GuideId.ASH_GRAY -> GUIDE_ASH_GRAY
    GuideId.GHOST_GREY -> GUIDE_GHOST_GREY
    GuideId.LETS_GO -> GUIDE_LETS_GO
    GuideId.ELITE_REDUX -> GUIDE_ELITE_REDUX
    GuideId.TEAM_ROCKET -> GUIDE_TEAM_ROCKET
    GuideId.WISHES -> GUIDE_WISHES
    GuideId.WISHES_V1_3_2 -> GUIDE_WISHES_V1_3_2
    GuideId.PETALBURG -> GUIDE_PETALBURG
    GuideId.PETALBURG_V1_14_2 -> GUIDE_PETALBURG_V1_14_2
    GuideId.ROWE -> GUIDE_ROWE
    GuideId.DREAMSTONE -> GUIDE_DREAMSTONE
    GuideId.MONOMYTH, GuideId.MONOMYTH_V1_1, GuideId.MONOMYTH_V1_2 -> GUIDE_MONOMYTH
    GuideId.SWORD_SHIELD -> GUIDE_SWORD_SHIELD
    GuideId.GS_CHRONICLES -> GUIDE_GS_CHRONICLES
    GuideId.RECHARGED_YELLOW, GuideId.RECHARGED_YELLOW_V180, GuideId.RECHARGED_YELLOW_V190,
    GuideId.RECHARGED_YELLOW_V194 -> GUIDE_RECHARGED_YELLOW
    GuideId.MARIOMON -> GUIDE_MARIOMON
    GuideId.RECHARGED_EMERALD -> GUIDE_RECHARGED_EMERALD
    GuideId.EMERALD_LEGACY -> GUIDE_EMERALD_LEGACY
    GuideId.POLISHED_CRYSTAL -> GUIDE_POLISHED_CRYSTAL
    GuideId.PLATINUM -> GUIDE_PLATINUM
    GuideId.DIAMOND -> GUIDE_DIAMOND
    GuideId.PEARL -> GUIDE_PEARL
    GuideId.HEARTGOLD -> GUIDE_HEARTGOLD
    GuideId.SOULSILVER -> GUIDE_SOULSILVER
    GuideId.BLACK -> GUIDE_BLACK
    GuideId.WHITE -> GUIDE_WHITE
    GuideId.BLACK2 -> GUIDE_BLACK2
    GuideId.WHITE2 -> GUIDE_WHITE2
    GuideId.ORIGIN_HEARTGOLD -> OriginHeartGold.data?.guide?.let { cartGameGuide(it) { c -> originGuide(c) } }
    GuideId.SACRED_GOLD -> SacredGold.data?.guide?.let { cartGameGuide(it) { c -> sacredGoldGuide(c) } }
    GuideId.BLACK2_HACK -> Gen5Hack.data?.guide?.let { cartGameGuide(it) { c -> black2HackGuide(c) } }
    GuideId.BLACK_HACK -> Gen5Hack.data?.guide?.let { cartGameGuide(it) { c -> blackHackGuide(c) } }
    GuideId.HEARTFELT_GOLD -> HeartfeltGold.data?.guide?.let { cartGameGuide(it) { c -> sacredGoldGuide(c) } }
    GuideId.RENEGADE_PLATINUM -> RenegadePlatinum.data?.guide?.let { cartGameGuide(it) { c -> renegadeGuide(c) } }
    GuideId.YELLOW -> GUIDE_YELLOW
    GuideId.RED -> GUIDE_RED
    GuideId.BLUE -> GUIDE_BLUE
    GuideId.CRYSTAL -> GUIDE_CRYSTAL
    GuideId.YELLOW_LEGACY -> GUIDE_YELLOW_LEGACY
    GuideId.CRYSTAL_LEGACY -> GUIDE_CRYSTAL_LEGACY
    GuideId.GOLD -> GUIDE_GOLD
    GuideId.SILVER -> GUIDE_SILVER
    null -> null
}

// Small builders so the per-game files read like the content they hold.
internal fun page(title: String, vararg sections: GuideSection) = GuidePage(title, sections.toList())
internal fun section(heading: String, vararg entries: GuideEntry) = GuideSection(heading, entries.toList())
/** A section that holds only on an unrandomized game, or only on a randomized one ([Randomized]). */
internal fun section(heading: String, randomized: Randomized, vararg entries: GuideEntry) =
    GuideSection(heading, entries.toList(), randomized = randomized)
internal fun entry(
    title: String, answer: String, hint: String? = null, have: Have? = null, areas: List<String> = emptyList(),
    randomized: Randomized = Randomized.ANY,
) = GuideEntry(title, answer, hint, have, areas = areas, randomized = randomized)

package com.pokedaisy.app.companion.data

/**
 * Pokémon Diamond and Pearl's guide (USA rev 5). HERE, HERE's items and NEXT BOSS come from [DIAMOND_WORLD] /
 * [PEARL_WORLD] (generated from pret/pokediamond: their own encounter files, item balls and trainers); the hand-written
 * pages are Platinum's, checked against pokediamond where the two games differ:
 * - who gives each HM and key item: the scr_seq file that sets VAR 0x8004 to it, and the map header running that file
 *   (HM04 at the top of the LOST TOWER, HM05 in the GREAT MARSH; Platinum moved both), the item balls' (HM02, HM08,
 *   the STORAGE KEY, which here lies in VEILSTONE CITY, and the GALACTIC KEY) from the visible-item scripts and the
 *   zone events running them;
 * - each field move's badge: field_move.c's FieldMove_Check* (SURF wants the RELIC BADGE and DEFOG the FEN BADGE, the
 *   other way round from Platinum);
 * - the gyms' order: ROARK, GARDENIA, MAYLENE, CRASHER WAKE, FANTINA, BYRON, CANDICE, VOLKNER.
 * The champion: the save's TrainerInfo gameCleared bit ([GEN4_GAME_CLEARED_FLAG]). Item ids are pokediamond's
 * (include/constants/items.h), Platinum's for every item here.
 */
private const val DP_HM01 = 420
private const val DP_BICYCLE = 450
private const val DP_OLD_ROD = 445
private const val DP_GOOD_ROD = 446
private const val DP_SUPER_ROD = 447
private const val DP_VS_SEEKER = 443
private const val DP_EXPLORER_KIT = 428
private const val DP_POKE_RADAR = 431
private const val DP_SECRETPOTION = 464
private const val DP_WORKS_KEY = 438
private const val DP_STORAGE_KEY = 463
private const val DP_GALACTIC_KEY = 440

/** TRAINER_DEFEATED flags start at 0x550, as in Platinum (TrainerFieldSystem_FlagCheck). */
private const val DP_TRAINER_FLAGS = 1360

private fun dpBosses(world: Gen4World): List<Boss> {
    fun gym(title: String, where: String, key: String, badge: Int) = gen4Boss(world, title, where, key, GEN4_BADGE_FLAG + badge)
    // The League: each room's trainer flag, or the game cleared (a new run through the League clears the rooms').
    fun league(title: String, key: String): Boss {
        val flag = DP_TRAINER_FLAGS + world.trainer(key)
        return gen4Boss(world, title, "POKéMON LEAGUE", key, flag, doneIf = { p -> p.flag(GEN4_GAME_CLEARED_FLAG) || p.flag(flag) })
    }
    return listOf(
        gym("LEADER ROARK", "OREBURGH CITY GYM", "ROARK", 0),
        gym("LEADER GARDENIA", "ETERNA CITY GYM", "GARDENIA", 1),
        gym("LEADER MAYLENE", "VEILSTONE CITY GYM", "MAYLENE", 2),
        gym("LEADER CRASHER WAKE", "PASTORIA CITY GYM", "WAKE", 3),
        gym("LEADER FANTINA", "HEARTHOME CITY GYM", "FANTINA", 4),
        gym("LEADER BYRON", "CANALAVE CITY GYM", "BYRON", 5),
        gym("LEADER CANDICE", "SNOWPOINT CITY GYM", "CANDICE", 6),
        gym("LEADER VOLKNER", "SUNYSHORE CITY GYM", "VOLKNER", 7),
        league("ELITE FOUR AARON", "AARON"),
        league("ELITE FOUR BERTHA", "BERTHA"),
        league("ELITE FOUR FLINT", "FLINT"),
        league("ELITE FOUR LUCIAN", "LUCIAN"),
        gen4Boss(world, "CHAMPION CYNTHIA", "POKéMON LEAGUE", "CYNTHIA", GEN4_GAME_CLEARED_FLAG),
    )
}

private fun hm(n: Int, move: String, answer: String, hint: String, areas: List<String>) =
    entry("HM%02d %s".format(n, move), answer, hint, Have.Item(DP_HM01 + n - 1), areas)

private val DP_PAGES = listOf(
    page(
        "TIPS",
        section(
            "WILD POKéMON",
            entry(
                "Why did the POKéMON in this grass change?",
                "Two of the grass's slots follow the clock: one pair of POKéMON in the morning (4 AM to 10 AM), " +
                    "another by day (until 8 PM) and another at night. HERE shows the list for the time on your " +
                    "DS clock, which is your device's.",
                hint = "Look at the clock.",
            ),
        ),
        section(
            "FIELD MOVES",
            entry(
                "Which badge lets me use each HM outside battle?",
                "ROCK SMASH needs the COAL BADGE (ROARK), CUT the FOREST BADGE (GARDENIA), FLY the COBBLE BADGE " +
                    "(MAYLENE), DEFOG the FEN BADGE (CRASHER WAKE), SURF the RELIC BADGE (FANTINA), STRENGTH the " +
                    "MINE BADGE (BYRON), ROCK CLIMB the ICICLE BADGE (CANDICE) and WATERFALL the BEACON BADGE (VOLKNER).",
                hint = "Each one has its own badge.",
            ),
        ),
    ),
    page(
        "WHERE IS",
        section(
            "HMs",
            hm(1, "CUT", "CYNTHIA hands it to you in ETERNA CITY.", "ETERNA CITY.", listOf("ETERNA CITY")),
            hm(2, "FLY", "It's an item ball inside the GALACTIC WAREHOUSE in VEILSTONE CITY.", "VEILSTONE CITY.", listOf("VEILSTONE CITY")),
            hm(3, "SURF", "The elder gives it to you at the ruins in CELESTIC TOWN.", "CELESTIC TOWN.", listOf("CELESTIC TOWN")),
            hm(4, "STRENGTH", "It's given to you at the top of the LOST TOWER on ROUTE 209.", "The LOST TOWER.", listOf("ROUTE 209")),
            hm(5, "DEFOG", "Someone gives it to you deep in the GREAT MARSH, in PASTORIA CITY.", "The GREAT MARSH.", listOf("GREAT MARSH", "PASTORIA CITY")),
            hm(6, "ROCK SMASH", "A hiker gives it to you in OREBURGH GATE.", "OREBURGH GATE.", listOf("OREBURGH GATE")),
            hm(7, "WATERFALL", "Someone gives it to you in SUNYSHORE CITY.", "SUNYSHORE CITY.", listOf("SUNYSHORE CITY")),
            hm(8, "ROCK CLIMB", "It's an item ball on ROUTE 217, in the snow.", "ROUTE 217.", listOf("ROUTE 217")),
        ),
        section(
            "KEY ITEMS",
            entry("BICYCLE", "The cycle shop's owner in ETERNA CITY gives it to you once you've freed him from the top floor of TEAM GALACTIC's building there.",
                "ETERNA CITY.", Have.Item(DP_BICYCLE), listOf("ETERNA CITY")),
            entry("OLD ROD", "A fisherman in the gate between ROUTE 218 and JUBILIFE CITY.", "Near JUBILIFE CITY.",
                Have.Item(DP_OLD_ROD), listOf("ROUTE 218", "JUBILIFE CITY")),
            entry("GOOD ROD", "A fisherman on ROUTE 209.", "ROUTE 209.", Have.Item(DP_GOOD_ROD), listOf("ROUTE 209")),
            entry("SUPER ROD", "A fisherman in the FIGHT AREA, after the LEAGUE.", "The FIGHT AREA.", Have.Item(DP_SUPER_ROD), listOf("FIGHT AREA")),
            entry("VS SEEKER", "PROF. ROWAN's assistant gives it to you on ROUTE 207.", "ROUTE 207.",
                Have.Item(DP_VS_SEEKER), listOf("ROUTE 207")),
            entry("EXPLORER KIT", "The UNDERGROUND MAN gives it to you in his house in ETERNA CITY.", "ETERNA CITY.",
                Have.Item(DP_EXPLORER_KIT), listOf("ETERNA CITY")),
            entry("POKé RADAR", "PROF. ROWAN gives it to you in SANDGEM TOWN once you've seen every POKéMON in the SINNOH DEX.",
                "SANDGEM TOWN.", Have.Item(DP_POKE_RADAR), listOf("SANDGEM TOWN")),
        ),
    ),
    page(
        "STUCK?",
        section(
            "BLOCKED PATHS",
            entry("PSYDUCK block ROUTE 210", "They need the SECRETPOTION, which CYNTHIA gives you at VALOR LAKEFRONT. Talk to them with it in your bag.",
                "A medicine.", Have.Item(DP_SECRETPOTION), listOf("ROUTE 210")),
            entry("Thick fog on ROUTE 210", "Use DEFOG (HM05, from the GREAT MARSH; it needs the FEN BADGE).", "A field move clears it.",
                Have.Item(DP_HM01 + 4), listOf("ROUTE 210")),
            entry("The VALLEY WINDWORKS is locked", "Beat the grunts in FLOAROMA MEADOW: one of them drops the WORKS KEY there.",
                "Somebody has the key.", Have.Item(DP_WORKS_KEY), listOf("VALLEY WINDWORKS", "FLOAROMA MEADOW")),
            entry("Can't get into the GALACTIC WAREHOUSE", "It opens with the STORAGE KEY, an item ball in VEILSTONE CITY that turns up " +
                "later in the story.", "A key in VEILSTONE CITY.", Have.Item(DP_STORAGE_KEY), listOf("VEILSTONE CITY")),
            entry("Locked doors in the GALACTIC HQ", "The GALACTIC KEY is an item ball on the HQ's B2F.", "Look downstairs.",
                Have.Item(DP_GALACTIC_KEY), listOf("VEILSTONE CITY")),
            entry("Rocks in the way", "Small cracked rocks break with ROCK SMASH, big round ones move with STRENGTH, rocky walls are climbed " +
                "with ROCK CLIMB. WHERE IS has each HM.", "A field move."),
        ),
    ),
)

internal val GUIDE_DIAMOND = GameGuide(verified = false, bosses = dpBosses(DIAMOND_WORLD), world = DIAMOND_WORLD, pages = DP_PAGES)
internal val GUIDE_PEARL = GameGuide(verified = false, bosses = dpBosses(PEARL_WORLD), world = PEARL_WORLD, pages = DP_PAGES)

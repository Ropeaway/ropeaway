package com.pokedaisy.app.companion.data

// FireRed's badge, League and starter numbers (include/constants/flags.h, vars.h): Dreams keeps FireRed's scripts.
private const val FLAG_BADGE01_GET = 0x820
private const val FLAG_DEFEATED_LORELEI = 0x4B8 // .. _CHAMP 0x4BC
private const val FLAG_SYS_CAN_LINK_WITH_RS = 0x844 // the League's rematch teams
private const val VAR_STARTER_MON = 0x4031 // the rival's team answers the starter

/** The first League team, or the rematch one. */
private fun league(first: Int, rematch: Int): (SaveProgress) -> Int = { if (it.flag(FLAG_SYS_CAN_LINK_WITH_RS)) rematch else first }

/**
 * Pokémon Dreams's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM (GUIDE_TABLES_DREAMS),
 * its items, gifts and WHERE IS from its maps' scripts (GuideAreasDreamsGen.kt, gen_guide_areas_rom.py). NEXT BOSS
 * from its gym and League scripts (gen_guide_bosses_fr_rom.py: the trainer each badge's script battles, its name and
 * gym town from the ROM).
 * Its seven leaders keep FireRed's trainer ids; the sixth badge is its Luna Boss's (Rob, FireRed's
 * Giovanni slot). FireRed's old gym scripts it left behind (Saffron's, Cinnabar's) are passed over.
 */
internal val BOSSES_DREAMS = listOf(
    Boss("LEADER BEAT", "THICKET TOWN GYM", FLAG_BADGE01_GET + 0) { 414 },
    Boss("LEADER CRYSTAL", "VERDEDGE CITY GYM", FLAG_BADGE01_GET + 1) { 415 },
    Boss("LEADER OREN", "MONTANORE TOWN GYM", FLAG_BADGE01_GET + 2) { 416 },
    Boss("LEADER HERBERT", "ECCOH CITY GYM", FLAG_BADGE01_GET + 3) { 417 },
    Boss("LEADER HAILY&ASHLY", "ICETEAM TOWN GYM", FLAG_BADGE01_GET + 4) { 418 },
    Boss("LUNA BOSS ROB", "ECLIPSE CITY GYM", FLAG_BADGE01_GET + 5) { 350 },
    Boss("LEADER LORSON", "S.S. LIBRA GYM", FLAG_BADGE01_GET + 6) { 419 },
    Boss("LEADER JIM", "FINAGARA CITY GYM", FLAG_BADGE01_GET + 7) { 420 },
    Boss("ELITE FOUR WILLIS", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 0, trainer = league(410, 735)),
    Boss("ELITE FOUR ELLIE", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 1, trainer = league(411, 736)),
    Boss("ELITE FOUR MIRA", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 2, trainer = league(412, 737)),
    Boss("ELITE FOUR HANS", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 3, trainer = league(413, 738)),
    Boss("CHAMPION (YOUR RIVAL)", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 4) { p ->
        val rivalOffset = when (p.variable(VAR_STARTER_MON)) { 2 -> 0; 1 -> 1; else -> 2 }
        league(438, 739)(p) + rivalOffset
    },
)

internal val GUIDE_DREAMS = GameGuide(
    verified = false,
    bosses = BOSSES_DREAMS,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the gym leaders' " +
                        "teams and the League's, all read from the game itself.",
                ),
            ),
        ),
    ),
)

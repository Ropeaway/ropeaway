package com.pokedaisy.app.companion.data

// FireRed's badge, League and starter numbers (include/constants/flags.h, vars.h): Rhythm keeps FireRed's scripts.
private const val FLAG_BADGE01_GET = 0x820
private const val FLAG_DEFEATED_LORELEI = 0x4B8 // .. _CHAMP 0x4BC
private const val FLAG_SYS_CAN_LINK_WITH_RS = 0x844 // the League's rematch teams

/** The first League team, or the rematch one. */
private fun league(first: Int, rematch: Int): (SaveProgress) -> Int = { if (it.flag(FLAG_SYS_CAN_LINK_WITH_RS)) rematch else first }

/**
 * Pokémon Rhythm 1.7.0's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_RHYTHM_V1_7_0), its items, gifts and WHERE IS from its maps' scripts (GuideAreasRhythmV170Gen.kt,
 * gen_guide_areas_rom.py). NEXT BOSS from its gym and League scripts (gen_guide_bosses_fr_rom.py: the trainer each
 * badge's script battles, its name and gym town from the ROM); its gyms run FireRed's badge flags in its own order.
 * Its champion isn't FireRed's rival (the rival's teams it left behind are below its League's), so NEXT BOSS ends
 * with the Elite Four.
 */
internal val BOSSES_RHYTHM_V1_7_0 = listOf(
    Boss("LEADER KIANA", "SERENADE CITY GYM", FLAG_BADGE01_GET + 0) { 417 },
    Boss("LEADER MARINA", "LEGATONIA CITY GYM", FLAG_BADGE01_GET + 1) { 415 },
    Boss("LEADER GRANT", "RIFFROCK ISLAND GYM", FLAG_BADGE01_GET + 2) { 416 },
    Boss("LEADER SYLENS", "SILENTARIA CITY GYM", FLAG_BADGE01_GET + 3) { 414 },
    Boss("LEADER CADEN", "HEATBEAT CITY GYM", FLAG_BADGE01_GET + 4) { 418 },
    Boss("LEADER DORIAN", "NOCTARIA CITY GYM", FLAG_BADGE01_GET + 5) { 420 },
    Boss("LEADER YUNA", "LUNARIA CITY GYM", FLAG_BADGE01_GET + 6) { 350 },
    Boss("LEADER ORION", "DRAGONSONG CITY GYM", FLAG_BADGE01_GET + 7) { 419 },
    Boss("ELITE FOUR SIENNA", "VEDEO LEAGUE", FLAG_DEFEATED_LORELEI + 0, trainer = league(410, 735)),
    Boss("ELITE FOUR ZANE", "VEDEO LEAGUE", FLAG_DEFEATED_LORELEI + 1, trainer = league(411, 736)),
    Boss("ELITE FOUR FERRIS", "VEDEO LEAGUE", FLAG_DEFEATED_LORELEI + 2, trainer = league(412, 737)),
    Boss("ELITE FOUR CRYSTAL", "VEDEO LEAGUE", FLAG_DEFEATED_LORELEI + 3, trainer = league(413, 738)),
)

internal val GUIDE_RHYTHM_V1_7_0 = GameGuide(
    verified = false,
    bosses = BOSSES_RHYTHM_V1_7_0,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the gym leaders' and " +
                        "the League's teams, all read from the game itself.",
                ),
            ),
        ),
    ),
)

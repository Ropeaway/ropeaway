package com.pokedaisy.app.companion.data

// Its flag ids, from its own scripts: each gym leader's defeat script sets a badge flag 0xCD6 + n; the Elite Four's
// rooms set 0x4FF, 0x4BA, 0x264 and 0x265 after their battles; the game-clear flag is its GF ROM header's 0xCD3.
private const val FLAG_BADGE01_GET = 0xCD6
private const val FLAG_SYS_GAME_CLEAR = 0xCD3

/**
 * Pokémon Crestfall v2.1.0's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_CRESTFALL_V2_1_0), its items, gifts and WHERE IS from its maps' scripts (GuideAreasCrestfallV210Gen.kt,
 * gen_guide_areas_emerald_rom.py crestfall_v2_1_0). NEXT BOSS from its own scripts: each badge flag is set right
 * after the battle with its leader (expansion's trainerbattle, the trainer id at +3: ROBIN 866 .. ROSS 1089, its own
 * ids past Emerald's, whose leaders it keeps unused), the gym's town from the map its warps lead to (MERYL's town is
 * Miraveil, as its people say). The Elite Four 1103 .. 1106 and the champion BRUTUS 1107 from its League's rooms.
 */
internal val BOSSES_CRESTFALL_V2_1_0 = listOf(
    Boss("LEADER ROBIN", "KINNERET TOWN GYM", FLAG_BADGE01_GET) { 866 },
    Boss("LEADER OMAR", "COPPERGATE CITY GYM", FLAG_BADGE01_GET + 1) { 900 },
    Boss("LEADER INGRID", "LENOX TOWN GYM", FLAG_BADGE01_GET + 2) { 925 },
    Boss("LEADER FRIEDE", "ROSEBANK TOWN GYM", FLAG_BADGE01_GET + 3) { 954 },
    Boss("LEADER RANDALL", "VALERYTOWN GYM", FLAG_BADGE01_GET + 4) { 981 },
    Boss("LEADER SILVIO", "DELMARK CITY GYM", FLAG_BADGE01_GET + 5) { 1009 },
    Boss("LEADER MERYL", "MIRAVEIL ISLAND GYM", FLAG_BADGE01_GET + 6) { 1062 },
    Boss("LEADER ROSS", "MINSI CITY GYM", FLAG_BADGE01_GET + 7) { 1089 },
    Boss("ELITE FOUR REDDING", "POKéMON LEAGUE", 0x4FF) { 1103 },
    Boss("ELITE FOUR BLUTO", "POKéMON LEAGUE", 0x4BA) { 1104 },
    Boss("ELITE FOUR GRETLE", "POKéMON LEAGUE", 0x264) { 1105 },
    Boss("ELITE FOUR RICK", "POKéMON LEAGUE", 0x265) { 1106 },
    Boss("CHAMPION BRUTUS", "POKéMON LEAGUE", FLAG_SYS_GAME_CLEAR) { 1107 },
)

internal val GUIDE_CRESTFALL_V2_1_0 = GameGuide(
    verified = false,
    bosses = BOSSES_CRESTFALL_V2_1_0,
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

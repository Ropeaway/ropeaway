package com.pokedaisy.app.companion.data

// Its SYSTEM_FLAGS start at 0xB20, 0x2C0 past Emerald's (the GF ROM header's game-clear flag 0xB24 and ribbon flag
// 0xB5B; its gym scripts set 0xB27 ..). The Elite Four's flags are Emerald's.
private const val FLAG_BADGE01_GET = 0xB27
private const val FLAG_SYS_GAME_CLEAR = 0xB24
private const val FLAG_DEFEATED_ELITE_4_SIDNEY = 0x4FB

/**
 * Pokémon Tourmaline's guide (the desktop host reads this ROM; the app doesn't detect it yet): HERE's wild Pokémon from
 * its ROM (GUIDE_TABLES_TOURMALINE), its items, gifts and WHERE IS from its maps' scripts (GuideAreasTourmalineGen.kt,
 * gen_guide_areas_emerald_rom.py tourmaline). NEXT BOSS battles Emerald's trainer ids (its gTrainers names them:
 * ROXANNE 265 .. JUAN 272, SIDNEY 261 .. DRAKE 264, WALLACE 335) with its own teams.
 */
internal val BOSSES_TOURMALINE = listOf(
    Boss("LEADER ROXANNE", "RUSTBORO CITY GYM", FLAG_BADGE01_GET) { 265 },
    Boss("LEADER BRAWLY", "DEWFORD TOWN GYM", FLAG_BADGE01_GET + 1) { 266 },
    Boss("LEADER WATTSON", "MAUVILLE CITY GYM", FLAG_BADGE01_GET + 2) { 267 },
    Boss("LEADER FLANNERY", "LAVARIDGE TOWN GYM", FLAG_BADGE01_GET + 3) { 268 },
    Boss("LEADER NORMAN", "PETALBURG CITY GYM", FLAG_BADGE01_GET + 4) { 269 },
    Boss("LEADER WINONA", "FORTREE CITY GYM", FLAG_BADGE01_GET + 5) { 270 },
    Boss("LEADERS TATE AND LIZA", "MOSSDEEP CITY GYM", FLAG_BADGE01_GET + 6) { 271 },
    Boss("LEADER JUAN", "SOOTOPOLIS CITY GYM", FLAG_BADGE01_GET + 7) { 272 },
    Boss("ELITE FOUR SIDNEY", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY) { 261 },
    Boss("ELITE FOUR PHOEBE", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 1) { 262 },
    Boss("ELITE FOUR GLACIA", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 2) { 263 },
    Boss("ELITE FOUR DRAKE", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 3) { 264 },
    Boss("CHAMPION WALLACE", "POKéMON LEAGUE", FLAG_SYS_GAME_CLEAR) { 335 },
)

internal val GUIDE_TOURMALINE = GameGuide(
    verified = false,
    bosses = BOSSES_TOURMALINE,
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
                entry(
                    "Which wild POKéMON does HERE show?",
                    "This game keeps more than one table for most places. HERE shows the first one, so what you meet can " +
                        "differ with the time of day.",
                ),
            ),
        ),
    ),
)

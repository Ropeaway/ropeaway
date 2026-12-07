package com.pokedaisy.app.companion.data

private const val FLAG_BADGE01_GET = 0x86D // its SYSTEM_FLAGS sit 6 past Emerald's (the gym scripts set 0x86D .. 0x874)
private const val FLAG_SYS_GAME_CLEAR = 0x86A // GameClear's FlagGet / FlagSet literal
private const val FLAG_DEFEATED_ELITE_4_SIDNEY = 0x4FB // .. _DRAKE 0x4FE, as Emerald's (the League rooms' setflags)

/**
 * Pokémon Investigations: Turnabout at Sea's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_INVESTIGATIONS), its items, gifts and WHERE IS from its maps' scripts (GuideAreasInvestigationsGen.kt,
 * gen_guide_areas_emerald_rom.py investigations). NEXT BOSS battles Emerald's trainer ids (its gTrainers names them:
 * ROXANNE 265 .. JUAN 272, SIDNEY 261 .. DRAKE 264, WALLACE 335) with its own teams; its badge and game clear flags sit 6
 * past Emerald's.
 */
internal val BOSSES_INVESTIGATIONS = listOf(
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

internal val GUIDE_INVESTIGATIONS = GameGuide(
    verified = false,
    bosses = BOSSES_INVESTIGATIONS,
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

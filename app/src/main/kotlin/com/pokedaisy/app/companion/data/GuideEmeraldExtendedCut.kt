package com.pokedaisy.app.companion.data

// Its own flag ids, from the gyms' and the League's scripts: each gym's defeat script sets a badge flag 0xA17 + n (retail's
// 0x867 + n, its system flags moved up), the Elite Four's rooms Emerald's FLAG_DEFEATED_ELITE_4_SIDNEY 0x4FB on.
private const val FLAG_BADGE01_GET = 0xA17
private const val FLAG_DEFEATED_ELITE_4_SIDNEY = 0x4FB

/**
 * Pokémon Emerald Extended Cut's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_EMERALD_EXTENDED_CUT), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasEmeraldExtendedCutGen.kt, gen_guide_areas_emerald_rom.py emerald_extended_cut). NEXT BOSS on its gyms and
 * Elite Four: its gTrainers name Emerald's trainers at Emerald's ids (ROXANNE 265 .., SIDNEY 261 .. DRAKE 264) with
 * its own teams, and each badge flag is set by the script that battles that leader (0x0821AE24 Roxanne ..). Its eighth
 * badge is WALLACE's (335, a LEADER here: the Sootopolis gym script at 0x0822D290 battles him and sets 0xA1E; its JUAN
 * battle, 272, sets no badge). The champion is left out: no champion-room battle of it is proven.
 */
internal val BOSSES_EMERALD_EXTENDED_CUT = listOf(
    Boss("LEADER ROXANNE", "RUSTBORO CITY GYM", FLAG_BADGE01_GET) { 265 },
    Boss("LEADER BRAWLY", "DEWFORD TOWN GYM", FLAG_BADGE01_GET + 1) { 266 },
    Boss("LEADER WATTSON", "MAUVILLE CITY GYM", FLAG_BADGE01_GET + 2) { 267 },
    Boss("LEADER FLANNERY", "LAVARIDGE TOWN GYM", FLAG_BADGE01_GET + 3) { 268 },
    Boss("LEADER NORMAN", "PETALBURG CITY GYM", FLAG_BADGE01_GET + 4) { 269 },
    Boss("LEADER WINONA", "FORTREE CITY GYM", FLAG_BADGE01_GET + 5) { 270 },
    Boss("LEADERS TATE AND LIZA", "MOSSDEEP CITY GYM", FLAG_BADGE01_GET + 6) { 271 },
    Boss("LEADER WALLACE", "SOOTOPOLIS CITY GYM", FLAG_BADGE01_GET + 7) { 335 },
    Boss("ELITE FOUR SIDNEY", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY) { 261 },
    Boss("ELITE FOUR PHOEBE", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 1) { 262 },
    Boss("ELITE FOUR GLACIA", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 2) { 263 },
    Boss("ELITE FOUR DRAKE", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 3) { 264 },
)

internal val GUIDE_EMERALD_EXTENDED_CUT = GameGuide(
    verified = false,
    bosses = BOSSES_EMERALD_EXTENDED_CUT,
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

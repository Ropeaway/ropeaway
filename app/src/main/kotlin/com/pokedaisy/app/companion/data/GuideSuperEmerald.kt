package com.pokedaisy.app.companion.data

private const val FLAG_BADGE01_GET = 0x867 // SYSTEM_FLAGS 0x860 as Emerald's (its save sets 0x86F, VISITED_LITTLEROOT_TOWN)
private const val FLAG_SYS_GAME_CLEAR = 0x864
private const val FLAG_DEFEATED_ELITE_4_SIDNEY = 0x4FB

/**
 * Pokémon Super Emerald's guide (the desktop host reads this ROM; the app doesn't detect it yet): HERE's wild Pokémon
 * from its ROM (GUIDE_TABLES_SUPER_EMERALD), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasSuperEmeraldGen.kt). NEXT BOSS battles Emerald's trainer ids (its gTrainers names them: ROXANNE 265 ..
 * 272, SIDNEY 261 .. DRAKE 264, 335), but 272 is WALLACE and 335 is STEVEN, as in Ruby and Sapphire. Its teams' size is
 * the top 3 bits of the record's 0x1E byte (GuideTables.trainerSizeShift).
 */
internal val BOSSES_SUPER_EMERALD = listOf(
    Boss("LEADER ROXANNE", "RUSTBORO CITY GYM", FLAG_BADGE01_GET) { 265 },
    Boss("LEADER BRAWLY", "DEWFORD TOWN GYM", FLAG_BADGE01_GET + 1) { 266 },
    Boss("LEADER WATTSON", "MAUVILLE CITY GYM", FLAG_BADGE01_GET + 2) { 267 },
    Boss("LEADER FLANNERY", "LAVARIDGE TOWN GYM", FLAG_BADGE01_GET + 3) { 268 },
    Boss("LEADER NORMAN", "PETALBURG CITY GYM", FLAG_BADGE01_GET + 4) { 269 },
    Boss("LEADER WINONA", "FORTREE CITY GYM", FLAG_BADGE01_GET + 5) { 270 },
    Boss("LEADERS TATE AND LIZA", "MOSSDEEP CITY GYM", FLAG_BADGE01_GET + 6) { 271 },
    Boss("LEADER WALLACE", "SOOTOPOLIS CITY GYM", FLAG_BADGE01_GET + 7) { 272 },
    Boss("ELITE FOUR SIDNEY", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY) { 261 },
    Boss("ELITE FOUR PHOEBE", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 1) { 262 },
    Boss("ELITE FOUR GLACIA", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 2) { 263 },
    Boss("ELITE FOUR DRAKE", "POKéMON LEAGUE", FLAG_DEFEATED_ELITE_4_SIDNEY + 3) { 264 },
    Boss("CHAMPION STEVEN", "POKéMON LEAGUE", FLAG_SYS_GAME_CLEAR) { 335 },
)

internal val GUIDE_SUPER_EMERALD = GameGuide(
    verified = false,
    bosses = BOSSES_SUPER_EMERALD,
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

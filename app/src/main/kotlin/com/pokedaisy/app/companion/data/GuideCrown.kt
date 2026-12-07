package com.pokedaisy.app.companion.data

// FireRed's badge, League and starter numbers (include/constants/flags.h, vars.h): Crown keeps FireRed's scripts.
private const val FLAG_BADGE01_GET = 0x820

/**
 * Pokémon Crown's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM (GUIDE_TABLES_CROWN),
 * its items, gifts and WHERE IS from its maps' scripts (GuideAreasCrownGen.kt, gen_guide_areas_rom.py). NEXT BOSS
 * from its gym and League scripts (gen_guide_bosses_fr_rom.py: the trainer each badge's script battles, its name and
 * gym town from the ROM).
 * This beta reaches its own first two towns; the gyms its scripts keep past them (and FireRed's League) are
 * FireRed's, in towns it hasn't renamed yet, so NEXT BOSS lists only the first two (gen_guide_bosses_fr_rom.py's first two
 * lines).
 */
internal val BOSSES_CROWN = listOf(
    Boss("LEADER BROCK", "VILLAMTON HAMLET GYM", FLAG_BADGE01_GET + 0) { 414 },
    Boss("LEADER MISTY", "LOCKHOLME GYM", FLAG_BADGE01_GET + 1) { 415 },
)

internal val GUIDE_CROWN = GameGuide(
    verified = false,
    bosses = BOSSES_CROWN,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the gym leaders' " +
                        "teams, all read from the game itself.",
                ),
            ),
        ),
    ),
)

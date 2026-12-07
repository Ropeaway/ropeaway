package com.pokedaisy.app.companion.data

/**
 * Pokémon Ceruleum's guide (v1.1.1, the 1e27af00 build; the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_CERULEUM_ALT), its items, gifts and WHERE IS from its maps' scripts (GuideAreasCeruleumAltGen.kt,
 * gen_guide_areas_emerald_rom.py ceruleum_alt). NEXT BOSS is Emerald's: its gTrainers name the same trainers at the same ids
 * (ROXANNE 265 .. JUAN 272, SIDNEY 261 .. DRAKE 264, WALLACE 335) and its scripts set Emerald's badge flags (0x867 ..),
 * with its own teams.
 */
internal val GUIDE_CERULEUM_ALT = GameGuide(
    verified = false,
    bosses = BOSSES_EMERALD,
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

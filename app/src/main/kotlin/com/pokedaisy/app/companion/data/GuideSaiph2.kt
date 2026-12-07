package com.pokedaisy.app.companion.data

/**
 * Pokémon Saiph 2's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM (GUIDE_TABLES_SAIPH_2),
 * its items, gifts and WHERE IS from its maps' scripts (GuideAreasSaiph2Gen.kt, gen_guide_areas_rom.py). No NEXT BOSS:
 * its gyms set FireRed's badge flags, but none of those scripts runs a trainer battle the guide can read (its leaders'
 * battles start some other way), so which trainer leads each gym isn't known.
 */
internal val GUIDE_SAIPH_2 = GameGuide(
    verified = false,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, read from the game itself.",
                ),
                entry(
                    "Why is there no NEXT BOSS page?",
                    "This game starts its gym battles in its own way, so the guide can't tell which trainer leads each gym.",
                ),
            ),
        ),
    ),
)

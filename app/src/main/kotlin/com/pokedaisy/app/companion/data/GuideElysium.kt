package com.pokedaisy.app.companion.data

/**
 * Pokémon Elysium's guide (Part A; the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_ELYSIUM), its items, gifts and WHERE IS from its maps' scripts (GuideAreasElysiumGen.kt,
 * gen_guide_areas_rom.py). No NEXT BOSS: its leaders sit at trainer ids of its own, not FireRed's.
 */
internal val GUIDE_ELYSIUM = GameGuide(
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
                    "This game's leaders aren't mapped yet, so there's no boss to show next.",
                ),
            ),
        ),
    ),
)

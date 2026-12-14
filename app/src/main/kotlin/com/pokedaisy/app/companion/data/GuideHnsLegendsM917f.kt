package com.pokedaisy.app.companion.data

/**
 * Pokémon Heart and Soul Legends M9.17f's guide: HERE's wild Pokémon from its ROM (GUIDE_TABLES_HNS_LEGENDS_M9_17F,
 * the day set of each place's four), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasHnsLegendsM917fGen.kt, gen_guide_areas_emerald_rom.py hns_legends_m9_17f). No NEXT BOSS: its gym
 * leaders sit in three trainer tables at different ids, and which one a battle uses isn't certain yet.
 */
internal val GUIDE_HNS_LEGENDS_M9_17F = GameGuide(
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
            ),
        ),
    ),
)

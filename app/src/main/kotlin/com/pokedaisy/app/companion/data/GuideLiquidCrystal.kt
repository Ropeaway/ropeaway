package com.pokedaisy.app.companion.data

/**
 * Pokémon Liquid Crystal's guide (the desktop host reads this ROM; the app doesn't detect it yet): HERE's wild Pokémon
 * from its ROM (GUIDE_TABLES_LIQUID_CRYSTAL), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasLiquidCrystalGen.kt, gen_guide_areas_rom.py). No NEXT BOSS yet: each leader has two records (the first
 * battle and a rematch) and its Kanto badges use flags of its own, so the order isn't proven.
 */
internal val GUIDE_LIQUID_CRYSTAL = GameGuide(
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
                    "This game's leaders and their rematches aren't told apart yet, so there's no boss to show next.",
                ),
            ),
        ),
    ),
)

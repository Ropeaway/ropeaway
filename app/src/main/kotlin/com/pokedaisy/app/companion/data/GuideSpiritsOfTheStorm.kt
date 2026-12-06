package com.pokedaisy.app.companion.data

/**
 * Pokémon Spirits of the Storm's guide (the desktop host reads this ROM; the app doesn't detect it yet): HERE's wild Pokémon
 * from its ROM (GUIDE_TABLES_SPIRITS_OF_THE_STORM), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasSpiritsOfTheStormGen.kt). No NEXT BOSS yet: its trainer list is reordered (ids don't follow the badge order)
 * with long runs of empty records, so the bosses' ids still have to be mapped by hand.
 */
internal val GUIDE_SPIRITS_OF_THE_STORM = GameGuide(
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
                    "This game's trainer teams aren't read yet, so there's no boss to show next.",
                ),
            ),
        ),
    ),
)

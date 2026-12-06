package com.pokedaisy.app.companion.data

/**
 * Pokémon Super Emerald's guide (the desktop host reads this ROM; the app doesn't detect it yet): HERE's wild Pokémon
 * from its ROM (GUIDE_TABLES_SUPER_EMERALD), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasSuperEmeraldGen.kt). No NEXT BOSS: its trainers' party size is a 3-bit field GuideTables can't read, as in
 * Petalburg Dynasty.
 */
internal val GUIDE_SUPER_EMERALD = GameGuide(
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

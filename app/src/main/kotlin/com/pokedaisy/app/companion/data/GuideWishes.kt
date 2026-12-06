package com.pokedaisy.app.companion.data

/**
 * Pokémon Wishes of Tomorrow's guide: HERE's wild Pokémon, read from its ROM (GUIDE_TABLES_WISHES) and swapped like the
 * game swaps them when the save plays with its randomizer ([WishesRandomizer]); its items, gifts and WHERE IS from its
 * maps' scripts (GuideAreasWishesGen.kt). No NEXT BOSS: of its eight badge flags (0x887..0x88E) only four are ever set by
 * a script its maps reach (0x889 in POMPEII, 0x88A, 0x88B by VESPER in DISTORTION WORLD, 0x88C at the BATTLE FRONTIER),
 * the rest by none, so the flags spell out no order of bosses.
 */
internal val GUIDE_WISHES = GameGuide(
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
                    "What if I play with the randomizer on?",
                    "HERE shows the POKéMON your save really meets: the game swaps them the same way every time for one " +
                        "save, so the guide can follow it.",
                ),
                entry(
                    "Why is there no NEXT BOSS page?",
                    "This game's story takes you around its own region in its own order, so there's no one boss to show " +
                        "next yet.",
                ),
            ),
        ),
    ),
)

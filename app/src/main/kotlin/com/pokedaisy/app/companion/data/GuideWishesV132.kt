package com.pokedaisy.app.companion.data

/**
 * Pokémon Wishes of Tomorrow v1.3.2's guide, v1.2.6's (GuideWishes.kt) read from this build: HERE's wild Pokémon from its
 * ROM (GUIDE_TABLES_WISHES_V1_3_2), swapped when the save plays with its randomizer, and its items, gifts and WHERE IS from
 * its maps' scripts (GuideAreasWishesV132Gen.kt, gen_guide_areas_emerald_rom.py wishes_v1_3_2). No NEXT BOSS, as there.
 */
internal val GUIDE_WISHES_V1_3_2 = GameGuide(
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

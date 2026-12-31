package com.pokedaisy.app.companion.data

/**
 * Pokémon Petalburg Dynasty v1.14.2's guide, v1.12.2's (GuidePetalburg.kt) read from this build: HERE's wild Pokémon from its
 * ROM (GUIDE_TABLES_PETALBURG_V1_14_2), its items, gifts and WHERE IS from its maps' scripts (GuideAreasPetalburgV1142Gen.kt,
 * gen_guide_areas_emerald_rom.py petalburg_v1_14_2). No NEXT BOSS, for the same reason.
 */
internal val GUIDE_PETALBURG_V1_14_2 = GameGuide(
    verified = false,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and WHERE IS where to get the HMs, key items and gift POKéMON, all read from the game itself.",
                ),
                entry(
                    "Why is there no NEXT BOSS page?",
                    "You run PETALBURG's gym, and the other leaders don't hand out badges in an order, so there's no one boss to show next.",
                ),
            ),
        ),
    ),
)

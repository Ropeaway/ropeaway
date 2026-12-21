package com.pokedaisy.app.companion.data

/**
 * Generation 3 Evolved v1.1.7's guide, v1.1.3's (GuideGen3EvolvedV113.kt) read from this build: HERE's wild Pokémon from
 * its ROM (GUIDE_TABLES_GEN3_EVOLVED_V1_1_7, the first of each place's four time-of-day sets), its items, gifts and WHERE IS
 * from its maps' scripts (GuideAreasGen3EvolvedV117Gen.kt, gen_guide_areas_emerald_rom.py gen3_evolved_v1_1_7). No NEXT
 * BOSS, for the same reason: its trainers' teams keep no levels in the ROM.
 */
internal val GUIDE_GEN3_EVOLVED_V1_1_7 = GameGuide(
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
                    "This game sets its trainers' levels as you play, so their teams can't be shown ahead of time.",
                ),
            ),
        ),
    ),
)

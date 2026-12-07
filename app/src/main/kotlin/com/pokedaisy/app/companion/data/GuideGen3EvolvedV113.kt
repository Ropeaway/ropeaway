package com.pokedaisy.app.companion.data

/**
 * Generation 3 Evolved v1.1.3's guide (the desktop host reads this build; the app doesn't detect it yet): HERE's wild
 * Pokémon from its ROM (GUIDE_TABLES_GEN3_EVOLVED_V1_1_3, the first of each place's four time-of-day sets), its items,
 * gifts and WHERE IS from its maps' scripts (GuideAreasGen3EvolvedV113Gen.kt, gen_guide_areas_emerald_rom.py
 * gen3_evolved_v1_1_3). No NEXT BOSS: its trainers' teams keep no levels in the ROM (every one reads 0), so a boss's
 * team can't be shown as you'll meet it.
 */
internal val GUIDE_GEN3_EVOLVED_V1_1_3 = GameGuide(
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

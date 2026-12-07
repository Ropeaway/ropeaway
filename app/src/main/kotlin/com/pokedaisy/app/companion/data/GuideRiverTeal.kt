package com.pokedaisy.app.companion.data

/**
 * Pokémon RiverTeal's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_RIVERTEAL), its items, gifts and WHERE IS from its maps' scripts (GuideAreasRiverTealGen.kt,
 * gen_guide_areas_emerald_rom.py riverteal). No NEXT BOSS: its badges aren't won in battle, its gym scripts give each
 * one for a number of creatures caught (VAR 0x8009 compared with 10, 50, 70, .. before Emerald's badge flags are set).
 */
internal val GUIDE_RIVERTEAL = GameGuide(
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
                    "This game hands out its badges for the POKéMON you've caught, not for battles, so there's no boss to show.",
                ),
            ),
        ),
    ),
)

package com.pokedaisy.app.companion.data

/**
 * Pokémon Epsilon Emerald v1.0.6's guide: HERE's wild Pokémon from its ROM (GUIDE_TABLES_EPSILON_EMERALD_V1_0_6), its
 * items, gifts and WHERE IS from its maps' scripts (GuideAreasEpsilonEmeraldGen.kt, scripts/gen_guide_areas_emerald_rom.py
 * on the v1.0.6 ROM). No NEXT BOSS yet: its trainers keep Emerald's ids (265 is Roxanne), but their parties are a packed
 * format of its own that nothing here decodes. Its "has the TM" checks (flags 0x5000 + the item, which its
 * GetFlagPointer doesn't keep) never show as done.
 */
internal val GUIDE_EPSILON_EMERALD = GameGuide(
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

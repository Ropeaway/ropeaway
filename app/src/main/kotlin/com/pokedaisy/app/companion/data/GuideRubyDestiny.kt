package com.pokedaisy.app.companion.data

/**
 * Pokémon Ruby Destiny's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_RUBY_DESTINY), its items, gifts and WHERE IS from its maps' scripts (GuideAreasRubyDestinyGen.kt,
 * gen_guide_areas_emerald_rom.py ruby_destiny). No NEXT BOSS: its badge scripts are Ruby's (only three still sit on its
 * maps) and the trainer records at Ruby's ids hold its own data, not the teams it battles.
 */
internal val GUIDE_RUBY_DESTINY = GameGuide(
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
                    "This game's gym leaders aren't mapped yet, so there's no boss to show next.",
                ),
            ),
        ),
    ),
)

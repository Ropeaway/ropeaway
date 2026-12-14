package com.pokedaisy.app.companion.data

/**
 * Pokémon Ruby Destiny's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_RUBY_DESTINY), its items, gifts and WHERE IS from its maps' scripts (GuideAreasRubyDestinyGen.kt,
 * gen_guide_areas_emerald_rom.py ruby_destiny). No NEXT BOSS: its badge scripts are Ruby's (only three still sit on its
 * maps) and the trainer records at Ruby's ids hold its own data, not the teams it battles. Checked on the ROM: the badge
 * setflags left on its maps are 0x807 (after trainer 265 on map 5.9), 0x80B (269, map 3.0) and 0x80D (271, map 8.6);
 * the leader, Elite Four and champion records (261 to 272, 335) carry a second name over their items and AI fields,
 * and their party pointers sit 8 bytes off the 16-byte party records. The game's own CreateNPCTrainerParty
 * (0x0800F8E8, which reads gTrainers 0x081F0514 directly) run on those ids builds teams with level 0 and level 98
 * members and moves no gym leader would carry, or never returns, so no team could be shown that the game fields.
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
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and WHERE IS where to get the HMs, key items and gift POKéMON, all read from the game itself.",
                ),
                entry(
                    "Why is there no NEXT BOSS page?",
                    "This game battles its gym leaders its own way and their teams can't be read from it, so there's no boss to show next.",
                ),
            ),
        ),
    ),
)

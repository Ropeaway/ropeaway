package com.pokedaisy.app.companion.data

/**
 * Pokémon Sors's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM (GUIDE_TABLES_SORS),
 * its items, gifts and WHERE IS from its maps' scripts (GuideAreasSorsGen.kt, gen_guide_areas_rom.py). No NEXT BOSS:
 * the only badge script its maps run with a trainer battle is FireRed's own Pewter gym, left behind; its own gyms start
 * their battles some other way, so which trainer leads each gym isn't known.
 */
internal val GUIDE_SORS = GameGuide(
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
                    "This game starts its gym battles in its own way, so the guide can't tell which trainer leads each gym.",
                ),
            ),
        ),
    ),
)

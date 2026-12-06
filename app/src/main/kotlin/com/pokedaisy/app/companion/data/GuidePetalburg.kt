package com.pokedaisy.app.companion.data

/**
 * Pokémon Petalburg Dynasty's guide: HERE's wild Pokémon from its ROM (GUIDE_TABLES_PETALBURG), its items, gifts and
 * WHERE IS from its maps' scripts (GuideAreasPetalburgGen.kt). No NEXT BOSS: you play PETALBURG's own Gym Leader, and no
 * script that runs a trainer battle sets a badge flag (only ARCHIE's and the Route 111 winstrate family's set any system
 * flag), so there's no badge order to follow; its trainers' party size is also a 3-bit field GuideTables can't read.
 */
internal val GUIDE_PETALBURG = GameGuide(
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
                    "This game tells its own story in its own order, so there's no one boss to show next yet.",
                ),
            ),
        ),
    ),
)

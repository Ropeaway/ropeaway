package com.pokedaisy.app.companion.data

/**
 * Pokémon R.O.W.E.'s guide: HERE's wild Pokémon from its ROM (GUIDE_TABLES_ROWE), its items, gifts and WHERE IS from its
 * maps' scripts (GuideAreasRoweGen.kt; a ball's item is the one its 0xE9 command names, before the item randomizer).
 * No NEXT BOSS: the gyms set badge flags 0xCD7..0xCDE (RUSTBORO, DEWFORD, MAUVILLE, LAVARIDGE, PETALBURG, FORTREE,
 * MOSSDEEP, SOOTOPOLIS), but each leader battles one of five records (ROXANNE 265 or 770..773) picked as you go, each
 * with up to four party pointers in a TrainerMon layout the public RoweSource doesn't match, and levels scale with your
 * badges: no team could be shown that the game is sure to field.
 */
internal val GUIDE_ROWE = GameGuide(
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
                    "Why are the levels so low?",
                    "HERE shows the levels the game's tables hold. The game raises wild levels as you earn badges.",
                ),
                entry(
                    "Why is there no NEXT BOSS page?",
                    "You can take the gyms in any order, so there's no one boss to show next.",
                ),
            ),
        ),
    ),
)

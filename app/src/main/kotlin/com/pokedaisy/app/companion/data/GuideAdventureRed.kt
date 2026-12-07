package com.pokedaisy.app.companion.data

// FireRed's badge, League and starter numbers (include/constants/flags.h, vars.h): Adventure Red Chapter keeps
// FireRed's scripts.
private const val FLAG_BADGE01_GET = 0x820

/**
 * Pokémon Adventure Red Chapter's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_ADVENTURE_RED), its items, gifts and WHERE IS from its maps' scripts (GuideAreasAdventureRedGen.kt,
 * gen_guide_areas_rom.py). NEXT BOSS from its gym and League scripts (gen_guide_bosses_fr_rom.py: the trainer each
 * badge's script battles, its name and gym town from the ROM).
 * It follows its story's first chapter: five badges, two of them won from TEAM ROCKET's own LT. SURGE and KOGA in
 * SILPH CO., as its scripts give them; no League yet.
 */
internal val BOSSES_ADVENTURE_RED = listOf(
    Boss("LEADER BROCK", "PEWTER CITY GYM", FLAG_BADGE01_GET + 0) { 10 },
    Boss("LEADER MISTY", "CERULEAN CITY GYM", FLAG_BADGE01_GET + 1) { 29 },
    Boss("TEAM ROCKET LT. SURGE", "SILPH CO.", FLAG_BADGE01_GET + 2) { 121 },
    Boss("LEADER ERIKA", "CELADON CITY GYM", FLAG_BADGE01_GET + 3) { 82 },
    Boss("TEAM ROCKET KOGA", "SILPH CO.", FLAG_BADGE01_GET + 4) { 133 },
)

internal val GUIDE_ADVENTURE_RED = GameGuide(
    verified = false,
    bosses = BOSSES_ADVENTURE_RED,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the gym leaders' " +
                        "teams, all read from the game itself.",
                ),
            ),
        ),
    ),
)

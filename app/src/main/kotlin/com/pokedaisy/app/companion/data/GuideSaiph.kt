package com.pokedaisy.app.companion.data

// FireRed's badge, League and starter numbers (include/constants/flags.h, vars.h): Saiph keeps FireRed's scripts.
private const val FLAG_BADGE01_GET = 0x820

/**
 * Pokémon Saiph's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM (GUIDE_TABLES_SAIPH),
 * its items, gifts and WHERE IS from its maps' scripts (GuideAreasSaiphGen.kt, gen_guide_areas_rom.py). NEXT BOSS
 * from its gym and League scripts (gen_guide_bosses_fr_rom.py: the trainer each badge's script battles, its name and
 * gym town from the ROM).
 * Its League rooms set no flags NEXT BOSS can follow, so it ends with the eighth gym.
 */
internal val BOSSES_SAIPH = listOf(
    Boss("GYM LEADER CHERRY", "CHARGY CITY GYM", FLAG_BADGE01_GET + 0) { 414 },
    Boss("GYM LEADER HARRY", "PSILIC CITY GYM", FLAG_BADGE01_GET + 1) { 415 },
    Boss("GYM LEADER KASAI", "AHI TOWN GYM", FLAG_BADGE01_GET + 2) { 416 },
    Boss("GYM LEADER CHANTAE", "SPIRTUA CITY GYM", FLAG_BADGE01_GET + 3) { 417 },
    Boss("GYM LEADER NARMORY", "GROVER CITY GYM", FLAG_BADGE01_GET + 4) { 418 },
    Boss("GYM LEADER AMATIAS", "ONEPY CITY GYM", FLAG_BADGE01_GET + 5) { 420 },
    Boss("GYM LEADER YAMI", "FREIV CITY GYM", FLAG_BADGE01_GET + 6) { 419 },
    Boss("GYM LEADER HYUK", "SHORAY CITY GYM", FLAG_BADGE01_GET + 7) { 350 },
)

internal val GUIDE_SAIPH = GameGuide(
    verified = false,
    bosses = BOSSES_SAIPH,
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

package com.pokedaisy.app.companion.data

private const val FLAG_SYS_GAME_CLEAR = 0x804 // Ruby's (include/constants/flags.h)
private const val FLAG_BADGE01_GET = 0x807

/**
 * Pokémon Light Platinum's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_LIGHT_PLATINUM), its items, gifts and WHERE IS from its maps' scripts (GuideAreasLightPlatinumGen.kt,
 * gen_guide_areas_emerald_rom.py light_platinum). NEXT BOSS: the trainer each badge's script battles (Ruby's badge
 * flags, 0x807 on: 25, 84, 101, 187, 186, 221, 279, 341, their places from the maps the scripts sit on), then the
 * champion (335 in the League's own scripts). Its Elite Four set flags of its own (0x300C ..), so they're left out.
 */
internal val BOSSES_LIGHT_PLATINUM = listOf(
    Boss("LEADER JESSICA", "INHORE CITY GYM", FLAG_BADGE01_GET) { 25 },
    Boss("LEADER ESMERALDA", "ESMERALD CITY GYM", FLAG_BADGE01_GET + 1) { 84 },
    Boss("LEADER LUCAS", "YELLOW TOWN GYM", FLAG_BADGE01_GET + 2) { 101 },
    Boss("LEADER THOMAS", "DARDUSK CITY GYM", FLAG_BADGE01_GET + 3) { 187 },
    Boss("LEADER ATLAS", "GROMENT CITY GYM", FLAG_BADGE01_GET + 4) { 186 },
    Boss("LEADER RAYNER", "SERENITY CITY GYM", FLAG_BADGE01_GET + 5) { 221 },
    Boss("LEADER SOPHIA", "SNOWCE CITY GYM", FLAG_BADGE01_GET + 6) { 279 },
    Boss("LEADER WESLEY", "DRAKEBREATH CITY GYM", FLAG_BADGE01_GET + 7) { 341 },
    Boss("CHAMPION KAORI", "ZHERY LEAGUE", FLAG_SYS_GAME_CLEAR) { 335 },
)

internal val GUIDE_LIGHT_PLATINUM = GameGuide(
    verified = false,
    bosses = BOSSES_LIGHT_PLATINUM,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the gym leaders' and " +
                        "the champion's teams, all read from the game itself.",
                ),
            ),
        ),
    ),
)

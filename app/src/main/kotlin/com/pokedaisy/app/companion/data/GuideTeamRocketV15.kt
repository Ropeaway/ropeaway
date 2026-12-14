package com.pokedaisy.app.companion.data

/**
 * Pokémon Team Rocket Edition: Dragonsden Version 1.5's guide: HERE's wild Pokémon from its ROM (GUIDE_TABLES_TEAM_ROCKET),
 * its items, gifts and WHERE IS from its maps' scripts (GuideAreasTeamRocketV15Gen.kt, gen_guide_areas_emerald_rom.py
 * team_rocket_v1_5), and NEXT BOSS from the trainerbattle scripts that set a flag of their own once you win, read from
 * the ROM (each trainer's name and team from gTrainers 0x0857F588, its place from the map's section):
 * - Kanto's eight badges keep Emerald's flags 0x867..0x86E: BROCK 415 (PEWTER), MISTY 416, LT.SURGE 417, ERIKA 418,
 *   KOGA 419, SABRINA 421 (0x86C), BLAINE 420 (0x86D), and ARCHER 740 in VIRIDIAN CITY for the eighth.
 * - The POKéMON LEAGUE's coord script battles RED 741, then LANCE 742, then sets 0x856.
 * - Johto's leaders each set a flag of the game's own: FALKNER 74 0x881 (VIOLET), KURT 75 0x882 (AZALEA), VALERIA 81
 *   0x883 (ROUTE 53), JADEN 78 then ZEUS 84 0x884 (TIN TOWER), CHUCK 77 0x885 (CIANWOOD), CROM 80 0x886 (OLIVINE),
 *   PRYCE 79 0x887 (MAHOGANY), DRAGON.M 76 0x897 (DRAGONS DEN).
 * Its story isn't a badge run, so the list goes by the teams' levels, the order the game's own difficulty points at:
 * Kanto's gyms (Lv45..55, rising badge by badge), the League (Lv64..70), then Johto (Lv79..98). Left out: OAK 50 in
 * the POKéMON MANSION (it sets only 0x87F, a flag many scripts share) and the Hoenn trainers past Lv100.
 */
internal val BOSSES_TEAM_ROCKET_V1_5 = listOf(
    Boss("LEADER BROCK", "PEWTER CITY GYM", 0x867) { 415 },
    Boss("LEADER MISTY", "CERULEAN CITY GYM", 0x868) { 416 },
    Boss("LEADER LT.SURGE", "VERMILION CITY GYM", 0x869) { 417 },
    Boss("LEADER ERIKA", "CELADON CITY GYM", 0x86A) { 418 },
    Boss("LEADER KOGA", "FUCHSIA CITY GYM", 0x86B) { 419 },
    Boss("LEADER SABRINA", "SAFFRON CITY GYM", 0x86C) { 421 },
    Boss("LEADER BLAINE", "CINNABAR ISLAND GYM", 0x86D) { 420 },
    Boss("ARCHER", "VIRIDIAN CITY", 0x86E) { 740 },
    Boss("RED", "POKéMON LEAGUE", 0x856) { 741 },
    Boss("LANCE", "POKéMON LEAGUE", 0x856) { 742 },
    Boss("FALKNER", "VIOLET CITY", 0x881) { 74 },
    Boss("KURT", "AZALEA TOWN", 0x882) { 75 },
    Boss("VALERIA", "ROUTE 53", 0x883) { 81 },
    Boss("CROM", "OLIVINE CITY", 0x886) { 80 },
    Boss("CHUCK", "CIANWOOD CITY", 0x885) { 77 },
    Boss("JADEN", "TIN TOWER", 0x884) { 78 },
    Boss("ZEUS", "TIN TOWER", 0x884) { 84 },
    Boss("PRYCE", "MAHOGANY TOWN", 0x887) { 79 },
    Boss("DRAGON.M", "DRAGONS DEN", 0x897) { 76 },
)

internal val GUIDE_TEAM_ROCKET_V1_5 = GameGuide(
    verified = false,
    bosses = BOSSES_TEAM_ROCKET_V1_5,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, WHERE IS where to get the " +
                        "key items and gift POKéMON, and NEXT BOSS the next big battle's team, all read from the game itself.",
                ),
                entry(
                    "In what order does NEXT BOSS go?",
                    "This game's story isn't a badge run, so NEXT BOSS goes by how strong each team is: Kanto's gyms " +
                        "first, then the POKéMON LEAGUE, then Johto's leaders. Beat one out of order and it's skipped.",
                ),
            ),
        ),
    ),
)

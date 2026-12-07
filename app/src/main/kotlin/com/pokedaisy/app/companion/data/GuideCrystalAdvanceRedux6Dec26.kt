package com.pokedaisy.app.companion.data

// FireRed's badge, League and starter numbers (include/constants/flags.h, vars.h): Crystal Advance Redux (6-12-26
// build) keeps FireRed's scripts.
private const val FLAG_BADGE01_GET = 0x820

/**
 * Pokémon Crystal Advance Redux (6-12-26 build)'s guide (the desktop host reads this ROM): HERE's wild Pokémon from
 * its ROM (GUIDE_TABLES_CRYSTAL_ADVANCE_REDUX_6_12_26), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasCrystalAdvanceRedux6Dec26Gen.kt, gen_guide_areas_rom.py). NEXT BOSS from its gym and League scripts
 * (gen_guide_bosses_fr_rom.py: the trainer each badge's script battles, its name and gym town from the ROM).
 * Johto's seven gyms that this build reaches (no eighth badge's battle and no League yet). Each leader has a first team
 * and a rematch record: the lower one is the first.
 */
internal val BOSSES_CRYSTAL_ADVANCE_REDUX_6_12_26 = listOf(
    Boss("LEADER FALKNER", "VIOLET CITY GYM", FLAG_BADGE01_GET + 0) { 21 },
    Boss("LEADER BUGSY", "AZALEA TOWN GYM", FLAG_BADGE01_GET + 1) { 509 },
    Boss("LEADER WHITNEY", "GOLDENROD CITY GYM", FLAG_BADGE01_GET + 2) { 103 },
    Boss("LEADER MORTY", "ECRUTEAK CITY GYM", FLAG_BADGE01_GET + 3) { 172 },
    Boss("LEADER CHUCK", "CIANWOOD CITY GYM", FLAG_BADGE01_GET + 4) { 365 },
    Boss("LEADER JASMINE", "OLIVINE CITY GYM", FLAG_BADGE01_GET + 5) { 186 },
    Boss("LEADER PRYCE", "MAHOGANY TOWN GYM", FLAG_BADGE01_GET + 6) { 332 },
)

internal val GUIDE_CRYSTAL_ADVANCE_REDUX_6_12_26 = GameGuide(
    verified = false,
    bosses = BOSSES_CRYSTAL_ADVANCE_REDUX_6_12_26,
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

package com.pokedaisy.app.companion.data

// FireRed's badge and League numbers (include/constants/flags.h): Liquid Crystal keeps FireRed's gym badge flags for
// Johto and FireRed's League scripts, in place.
private const val FLAG_BADGE01_GET = 0x820
private const val FLAG_DEFEATED_LORELEI = 0x4B8 // .. _CHAMP 0x4BC

/**
 * Pokémon Liquid Crystal's guide (the desktop host reads this ROM; the app doesn't detect it yet): HERE's wild Pokémon
 * from its ROM (GUIDE_TABLES_LIQUID_CRYSTAL), its items, gifts and WHERE IS from its maps' scripts
 * (GuideAreasLiquidCrystalGen.kt, gen_guide_areas_rom.py). NEXT BOSS on Johto's gyms and the League, first teams only:
 * each leader has a first record and a rematch one, and gen_guide_bosses_fr_rom.py takes the lower-level record of the
 * pair each badge's script battles (Falkner 21 over 470, ..). The eighth badge comes after the Dragon's Den, so its
 * script battles no one: Clair's gym battle is 382 (trainerbattle at 0x08874A47, the lower of 382 / 432). The League is
 * FireRed's four rooms in place (0x08162653 ..): their first teams 410 .. 413 (its rematch ids swap rooms two and
 * three, so they're left out). The champion is left out too: FireRed's champion room picks 438, 439 or 440 by the
 * starter, and only 440 is Lance here. Its Kanto badges use flags of its own and aren't listed.
 */
internal val BOSSES_LIQUID_CRYSTAL = listOf(
    Boss("LEADER FALKNER", "VIOLET CITY GYM", FLAG_BADGE01_GET + 0) { 21 },
    Boss("LEADER BUGSY", "AZALEA TOWN GYM", FLAG_BADGE01_GET + 1) { 509 },
    Boss("LEADER WHITNEY", "GOLDENROD CITY GYM", FLAG_BADGE01_GET + 2) { 103 },
    Boss("LEADER MORTY", "ECRUTEAK CITY GYM", FLAG_BADGE01_GET + 3) { 172 },
    Boss("LEADER CHUCK", "CIANWOOD CITY GYM", FLAG_BADGE01_GET + 4) { 365 },
    Boss("LEADER JASMINE", "OLIVINE CITY GYM", FLAG_BADGE01_GET + 5) { 186 },
    Boss("LEADER PRYCE", "MAHOGANY TOWN GYM", FLAG_BADGE01_GET + 6) { 332 },
    Boss("LEADER CLAIR", "BLACKTHORN CITY GYM", FLAG_BADGE01_GET + 7) { 382 },
    Boss("ELITE FOUR WILL", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 0) { 410 },
    Boss("ELITE FOUR BRUNO", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 1) { 411 },
    Boss("ELITE FOUR KOGA", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 2) { 412 },
    Boss("ELITE FOUR KAREN", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 3) { 413 },
)

internal val GUIDE_LIQUID_CRYSTAL = GameGuide(
    verified = false,
    bosses = BOSSES_LIQUID_CRYSTAL,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the gym leaders' " +
                        "teams and the League's, all read from the game itself.",
                ),
            ),
        ),
    ),
)

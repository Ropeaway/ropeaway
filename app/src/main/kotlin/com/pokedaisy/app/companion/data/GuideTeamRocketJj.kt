package com.pokedaisy.app.companion.data

// FireRed's badge, League and starter numbers (include/constants/flags.h, vars.h): Team Rocket: Jessie & James keeps
// FireRed's scripts.
private const val FLAG_BADGE01_GET = 0x820
private const val FLAG_DEFEATED_LORELEI = 0x4B8 // .. _CHAMP 0x4BC

/**
 * Pokémon Team Rocket: Jessie & James's guide (the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_TEAM_ROCKET_JJ), its items, gifts and WHERE IS from its maps' scripts (GuideAreasTeamRocketJjGen.kt,
 * gen_guide_areas_rom.py). NEXT BOSS from its gym and League scripts (gen_guide_bosses_fr_rom.py: the trainer each
 * badge's script battles, its name and gym town from the ROM).
 * You play the villains, so its leaders and League are a late, strong rematch (levels near 60 to 72), each
 * at its own trainer id; its League has one team each and no SAFFRON badge (no script sets it). Its last battle isn't
 * FireRed's rival's, so NEXT BOSS ends with the Elite Four.
 */
internal val BOSSES_TEAM_ROCKET_JJ = listOf(
    Boss("LEADER BROCK", "PEWTER CITY GYM", FLAG_BADGE01_GET + 0) { 545 },
    Boss("LEADER MISTY", "CERULEAN CITY GYM", FLAG_BADGE01_GET + 1) { 400 },
    Boss("LEADER LT. SURGE", "VERMILION CITY GYM", FLAG_BADGE01_GET + 2) { 416 },
    Boss("LEADER ERIKA", "CELADON CITY GYM", FLAG_BADGE01_GET + 3) { 417 },
    Boss("LEADER KOGA", "FUCHSIA CITY GYM", FLAG_BADGE01_GET + 4) { 418 },
    Boss("LEADER BLAINE", "CINNABAR VOLCANO GYM", FLAG_BADGE01_GET + 6) { 419 },
    Boss("LEADER GARY", "VIRIDIAN CITY GYM", FLAG_BADGE01_GET + 7) { 350 },
    Boss("ELITE FOUR LORELEI", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 0) { 735 },
    Boss("ELITE FOUR BRUNO", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 1) { 736 },
    Boss("ELITE FOUR AGATHA", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 2) { 737 },
    Boss("ELITE FOUR LANCE", "POKéMON LEAGUE", FLAG_DEFEATED_LORELEI + 3) { 413 },
)

internal val GUIDE_TEAM_ROCKET_JJ = GameGuide(
    verified = false,
    bosses = BOSSES_TEAM_ROCKET_JJ,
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

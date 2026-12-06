package com.pokedaisy.app.companion.data

/**
 * Pokémon Aesthetic Red's guide (CFRU on FireRed rev 0, GUIDE_TABLES_AESTHETIC_RED): NEXT BOSS from its gym scripts,
 * WHERE IS and HERE from its own maps (gen_guide_areas_rom.py; its gItems moved to 0x093C0000).
 *
 * Each gym script sets FireRed's badge flag (0x820 + n) after battling one of eight teams in a row of gTrainers, picked
 * by var 0x40FF: 0 battles the first, 1..6 that many past it, 7 and up the last. The rows start at BROCK 1, MISTY 10,
 * LT. SURGE 19, ERIKA 28, KOGA 37, SABRINA 46, BLAINE 55 and GIOVANNI 73 (mixed-case names in its gTrainers). The
 * League's scripts are FireRed's (410..413 and the rival 438..440, rematch teams 735..741), so its bosses are too.
 * FireRed's hand-written pages aren't used: their battle tips are Gen 3's, and this game battles by Gen 8's rules.
 */
private const val FLAG_BADGE01_GET = 0x820
private const val VAR_LEADER_TEAM = 0x40FF

private fun gym(title: String, where: String, n: Int, first: Int) =
    Boss(title, where, FLAG_BADGE01_GET + n) { p -> first + p.variable(VAR_LEADER_TEAM).coerceIn(0, 7) }

private val BOSSES_AESTHETIC_RED = listOf(
    gym("LEADER BROCK", "PEWTER CITY GYM", 0, 1),
    gym("LEADER MISTY", "CERULEAN CITY GYM", 1, 10),
    gym("LEADER LT. SURGE", "VERMILION CITY GYM", 2, 19),
    gym("LEADER ERIKA", "CELADON CITY GYM", 3, 28),
    gym("LEADER KOGA", "FUCHSIA CITY GYM", 4, 37),
    gym("LEADER SABRINA", "SAFFRON CITY GYM", 5, 46),
    gym("LEADER BLAINE", "CINNABAR ISLAND GYM", 6, 55),
    gym("LEADER GIOVANNI", "VIRIDIAN CITY GYM", 7, 73),
) + BOSSES_FIRERED.drop(8) // FireRed's League

internal val GUIDE_AESTHETIC_RED = GameGuide(
    verified = false,
    bosses = BOSSES_AESTHETIC_RED,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "NEXT BOSS follows the game's own gym scripts: each leader has eight teams and the game picks one as " +
                        "you play, so NEXT BOSS shows the one your save will meet. The League is FireRed's. WHERE IS and " +
                        "HERE are read from the game's own maps.",
                ),
                entry(
                    "Do FireRed's battle tips hold here?",
                    "Not all of them: this game battles by newer rules, so a move is physical or special by the move, " +
                        "not by its type.",
                ),
            ),
        ),
    ),
)

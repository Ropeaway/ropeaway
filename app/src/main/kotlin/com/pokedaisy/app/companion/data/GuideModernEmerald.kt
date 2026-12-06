package com.pokedaisy.app.companion.data

/**
 * Pokémon Modern Emerald v3.6's guide (resetes12/pokeemerald, tag Release3.6; GUIDE_TABLES_MODERN_EMERALD): Emerald's
 * NEXT BOSS, since its gym scripts battle the same trainers (ROXANNE_1 265 .. JUAN_1 272, then SIDNEY 261 .. DRAKE 264
 * and WALLACE 335 in EVER GRANDE CITY) and set the same flags (MAX_TRAINERS_COUNT is still 864, so FLAG_BADGE01_GET is
 * 0x867, FLAG_DEFEATED_ELITE_4_SIDNEY 0x4FB and FLAG_SYS_GAME_CLEAR 0x864). Its League's second teams (SIDNEY_2_SINGLE
 * and the rest) come after the HALL OF FAME, where NEXT BOSS is done. WHERE IS and HERE from its own source
 * (GuideAreasModernEmeraldGen.kt, gen_guide_areas.py emerald on the tag).
 *
 * Emerald's hand-written pages aren't used: they're checked against vanilla's scripts, and this game changes things they
 * tell (HM moves can be forgotten and work from the bag, its own items and options), so a page of its own says what holds.
 */
internal val GUIDE_MODERN_EMERALD = GameGuide(
    verified = false,
    bosses = BOSSES_EMERALD,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "NEXT BOSS follows the game's own gyms and League, which battle the same trainers as Emerald's. WHERE IS " +
                        "and HERE are read from the game's own maps.",
                ),
                entry(
                    "Why do the levels differ from my game's?",
                    "NEXT BOSS shows each team as the game stores it. EASY mode lowers the levels when you battle, and HARD " +
                        "mode changes some aces' abilities or items.",
                ),
                entry(
                    "Which wild POKéMON does HERE show?",
                    "The original encounters. With the modern encounters option on, the game uses its own day and night " +
                        "tables instead.",
                ),
            ),
        ),
    ),
)

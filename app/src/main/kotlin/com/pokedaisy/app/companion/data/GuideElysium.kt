package com.pokedaisy.app.companion.data

/**
 * Pokémon Elysium's guide (Part A; the desktop host reads this ROM): HERE's wild Pokémon from its ROM
 * (GUIDE_TABLES_ELYSIUM), its items, gifts and WHERE IS from its maps' scripts (GuideAreasElysiumGen.kt,
 * gen_guide_areas_rom.py), and NEXT BOSS from the trainerbattle scripts that set its badge flags
 * (gen_guide_areas_rom.py --bosses). Its badges are FireRed's flags in reverse (the first gym sets 0x827), and the
 * sixth (0x822) comes from the admin Khar's battle in the desert; the list runs in play order by level. Its League
 * rooms keep FireRed's flags but aren't reached in Part A, so they're left out.
 */
private const val FLAG_BADGE01_GET = 0x820

internal val BOSSES_ELYSIUM = listOf(
    Boss("LEADER RAMA", "CRYSTA ISLAND", FLAG_BADGE01_GET + 7) { 419 },
    Boss("LEADER GREGOR", "BLUEBELL CITY", FLAG_BADGE01_GET + 6) { 13 },
    Boss("LEADER LESLIE", "BRYONY TOWN", FLAG_BADGE01_GET + 5) { 52 },
    Boss("LEADER ELLARIA", "ASTRANTIA CITY", FLAG_BADGE01_GET + 4) { 72 },
    Boss("ADMIN KHAR", "AKRA DESERT", FLAG_BADGE01_GET + 2) { 274 },
    Boss("LEADER ARYA", "KARYAP MONASTERY", FLAG_BADGE01_GET + 3) { 376 },
    Boss("LEADER WOLFGUR", "CHIONA TOWN", FLAG_BADGE01_GET + 1) { 392 },
    Boss("LEADER JANE", "AZUREA CITY", FLAG_BADGE01_GET + 0) { 459 },
)

internal val GUIDE_ELYSIUM = GameGuide(
    verified = false,
    bosses = BOSSES_ELYSIUM,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the teams of " +
                        "the battles that give badges, all read from the game itself.",
                ),
            ),
        ),
    ),
)

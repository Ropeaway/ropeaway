package com.pokedaisy.app.companion.data

// FireRed's badge flags (include/constants/flags.h): Clover keeps FireRed's, one per gym in play order.
private const val FLAG_BADGE01_GET = 0x820

/**
 * Pokémon Clover's guide (FireRed rev 0 edited in place): HERE's wild Pokémon from its ROM (GUIDE_TABLES_CLOVER), its
 * items, gifts and WHERE IS from its maps' scripts (GuideAreasCloverGen.kt, gen_guide_areas_rom.py), and NEXT BOSS
 * from the trainerbattle scripts that set its badge flags (gen_guide_bosses_fr_rom.py: each gym's leader, its name
 * and town from the ROM; the first gym battles one leader twice, the first team is the lower one). Its League rooms
 * set none of FireRed's League flags, so they're left out. Every leader's team has its own moves, so the guide reads
 * no learnsets (Clover's are 3-byte {level, move} runs ending at 0xFE, a shape the guide doesn't read).
 */
internal val BOSSES_CLOVER = listOf(
    Boss("LEADER BROCK", "GADECH CITY GYM", FLAG_BADGE01_GET + 0) { 11 },
    Boss("LEADER TUMBLRITA", "ACTUVIT CITY GYM", FLAG_BADGE01_GET + 1) { 32 },
    Boss("LEADER GUY", "TRIPORT CITY GYM", FLAG_BADGE01_GET + 2) { 63 },
    Boss("LEADER SNOOP", "ANIMANGO CITY GYM", FLAG_BADGE01_GET + 3) { 141 },
    Boss("LEADER FREDDIE", "BEEHIVE CITY GYM", FLAG_BADGE01_GET + 4) { 180 },
    Boss("LEADER KANYE", "ESFORES CITY GYM", FLAG_BADGE01_GET + 5) { 243 },
    Boss("LEADER POLK", "OUTCAST ISLAND GYM", FLAG_BADGE01_GET + 6) { 268 },
    Boss("LEADER DARUDE", "VITLYA CITY GYM", FLAG_BADGE01_GET + 7) { 325 },
)

internal val GUIDE_CLOVER = GameGuide(
    verified = false,
    bosses = BOSSES_CLOVER,
    pages = listOf(
        page(
            "TIPS",
            section(
                "THIS GUIDE",
                entry(
                    "Where does this guide come from?",
                    "HERE lists the wild POKéMON, items and gifts of the place you're in, and NEXT BOSS the gym " +
                        "leaders' teams, all read from the game itself.",
                ),
            ),
        ),
    ),
)

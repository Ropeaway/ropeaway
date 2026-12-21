package com.pokedaisy.app.companion.ui

/**
 * Why a setting shows N/A in this game: the line under it, as PLAYER LOOK and FOLLOWER already say what they need.
 * English, translated where it's drawn. The desktop draws the same words in capitals (3ds/core/pd_ui_settings.c's
 * WHY_*): keep the two in step.
 */
object NaReasons {
    const val DAY_NIGHT = "This game has its own day and night"
    const val WILD = "This game's wild switch isn't found"
    const val FIELD = "Your steps aren't read in this game"
    const val TEXT = "Its text code isn't found in the ROM"
    const val SKIP_ANIMS = "Only FireRed, LeafGreen, Emerald, Ruby and Sapphire"
    const val TMS = "Its TM code isn't found in the ROM"
    const val TRADE_EVOS = "Only FireRed, LeafGreen and Emerald"
    const val QUICK_HATCH = "Only Emerald"
    const val LEVEL_UP_ALL = "Only Monomyth"
    const val WILD_PIN = "This game's wild tables aren't read"
    const val SHINY = "Not checked in this game yet"
    const val NUZLOCKE = "Only GBA games the companion reads"
    const val LEVEL_CAP = "This game's boss list isn't known"
    const val SAFETY_NET = "Only games the companion reads"
    const val AUTOSAVE = "Only GBA games the companion reads"
    const val SCENE = "This scene isn't read in this game"
    const val TAB = "This game's companion doesn't have it"
}

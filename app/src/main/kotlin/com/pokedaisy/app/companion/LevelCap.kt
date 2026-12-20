package com.pokedaisy.app.companion

import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf

/**
 * LEVEL CAP (SETTINGS > GAMEPLAY, off at first), as the desktop host has it: for runs with a level rule. The cap is the
 * top level on the next boss's team the save hasn't beaten (GUIDE > NEXT BOSS's first team); NEXT BOSS names it and
 * a party slot whose level is past it shows that level in orange. It only marks: nothing in the game changes. Games
 * without a NEXT BOSS page have no cap. [cap] is kept up to date by [com.pokedaisy.app.companion.ui.LevelCapWatch].
 */
object LevelCap {
    /** Orange, the desktop's over-the-cap colour, and its shadow. */
    const val ORANGE = 0xFFF08830L
    const val ORANGE_SHADOW = 0xFF905018L

    private val onState = mutableStateOf(false)
    private val capState = mutableIntStateOf(0)
    private val bossState = mutableStateOf("")
    private var saveOn: (Boolean) -> Unit = {}

    val on: Boolean get() = onState.value

    /** The level a Pokémon may reach, or 0: off, no NEXT BOSS, or every boss beaten. */
    val cap: Int get() = if (onState.value) capState.intValue else 0

    fun load(on: Boolean, save: (Boolean) -> Unit) {
        onState.value = on
        saveOn = save
    }

    fun setOn(on: Boolean) {
        onState.value = on
        saveOn(on)
    }

    /** The next boss's top level whether LEVEL CAP is on or not (the NUZLOCKE tab shows it), or 0. */
    val next: Int get() = capState.intValue

    /** The next boss's name, while [next] isn't 0. */
    val nextBoss: String get() = bossState.value

    fun setCap(level: Int, boss: String = "") {
        if (capState.intValue != level) capState.intValue = level
        if (bossState.value != boss) bossState.value = boss
    }

    /** Whether a Pokémon at [level] (not an Egg) is past [cap]. */
    fun over(level: Int, egg: Boolean = false): Boolean = !egg && cap in 1 until level
}

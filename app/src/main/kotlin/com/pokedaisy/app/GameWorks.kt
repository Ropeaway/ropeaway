package com.pokedaisy.app

import com.pokedaisy.app.companion.data.InstantText
import com.pokedaisy.app.companion.data.ReusableTms
import java.io.File

/**
 * WORKS in a game's INFO: the game features that work in it, read from the ROM the way the game finds them when it
 * starts (EXPAND's and the field read's tables, the text and TM code, its own day and night). The companion's tabs
 * are SECOND SCREEN's row; this is the rest. The desktop's game card shows the same list (linux/game_works.c): keep
 * the two in step.
 */
object GameWorks {
    const val EXPAND = "EXPAND"
    const val AUTO_RUN = "AUTO-RUN"
    const val INSTANT_TEXT = "INSTANT TEXT"
    const val REUSABLE_TMS = "REUSABLE TMS"
    const val DAY_NIGHT = "DAY AND NIGHT"

    /** Games with a day and night of their own ([com.pokedaisy.app.companion.data.DayNight.OWN_DAY_NIGHT]), by title. */
    private val OWN_DAY_NIGHT = listOf("Unbound", "Heart and Soul", "Heart & Soul", "Elite Redux")
    /** GBA games whose own TMs never run out ([ReusableTms.BUILT_IN]), by title. */
    private val OWN_REUSABLE_TMS = listOf("Radical Red", "Unbound", "SoulGold")

    /** The names, in the desktop's order, for [rom] whose CRC32 is [crc] (hex) and whose game is [title]. Blocking. */
    fun of(rom: File, crc: String, title: String?): List<String> {
        val gba = isGba(rom)
        val tables = runCatching { WideScreen.tablesCrc(rom, crc) }.getOrDefault(crc)
        val t = title.orEmpty()
        fun named(list: List<String>) = list.any { t.contains(it, ignoreCase = true) }
        return buildList {
            if (WideScreen.gameFor(tables) != WideScreen.OFF) add(EXPAND)
            if (gba && WideScreen.fieldGameFor(tables) != WideScreen.OFF) add(AUTO_RUN)
            if (gba && InstantText.find(rom) != null) add(INSTANT_TEXT)
            if (gba && (named(OWN_REUSABLE_TMS) || ReusableTms.find(rom).isNotEmpty())) add(REUSABLE_TMS)
            if (gba && !named(OWN_DAY_NIGHT)) add(DAY_NIGHT)
        }
    }

    /** A GBA cart: its header's fixed byte at 0xB2. */
    private fun isGba(rom: File): Boolean = runCatching {
        java.io.RandomAccessFile(rom, "r").use { f ->
            f.length() >= 0xC0 && run { f.seek(0xB2); f.read() == 0x96 }
        }
    }.getOrDefault(false)
}

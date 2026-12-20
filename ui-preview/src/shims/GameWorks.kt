package com.pokedaisy.app

import java.io.File

/** The real one reads the ROM through WideScreen (native tables); the preview shows none. */
object GameWorks {
    const val EXPAND = "EXPAND"
    const val AUTO_RUN = "AUTO-RUN"
    const val INSTANT_TEXT = "INSTANT TEXT"
    const val REUSABLE_TMS = "REUSABLE TMS"
    const val DAY_NIGHT = "DAY AND NIGHT"
    fun of(rom: File, crc: String, title: String?): List<String> = emptyList()
}

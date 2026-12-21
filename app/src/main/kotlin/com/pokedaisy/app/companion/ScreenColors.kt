package com.pokedaisy.app.companion

/** SHADERS > COLORS ([com.pokedaisy.app.Prefs.screenColors]), as on the desktop (linux/shader.cpp): ORIGINAL, HANDHELD
 * (the GBA's own LCD; what GBA COLORS ON was), OLED, BACKLIT, VBA. Drawn by [com.pokedaisy.app.ScreenShaders.colorsShader]. */
object ScreenColors {
    const val ORIGINAL = 0
    const val HANDHELD = 1
    const val OLED = 2
    const val BACKLIT = 3
    const val VBA = 4
    val NAMES = listOf("ORIGINAL", "HANDHELD", "OLED", "BACKLIT", "VBA")

    fun name(colors: Int): String = NAMES.getOrElse(colors) { NAMES[0] }
    fun next(colors: Int): Int = (colors + 1) % NAMES.size
}

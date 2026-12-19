package com.pokedaisy.app

/** Stand-in for TOOLS > FAN GAMES (app/.../FanGames.kt), which starts the fan-game player's own screens. */
object FanGames {
    fun open(activity: Any) {}
    /** The player is "in" the preview: fan games found in a linked folder show as they would on a device. */
    fun available(activity: Any) = true
    fun play(activity: Any, dir: java.io.File) {}
    fun gone(dir: java.io.File) = !FanGameFolder.looksLikeGame(dir)
}

package com.pokedaisy.app

import android.app.Activity
import android.content.Intent
import android.widget.Toast
import com.pokedaisy.app.companion.i18n.tr
import java.io.File

/**
 * The library's TOOLS > FAN GAMES: RPG Maker fan games on the fan-game player (the fangame module, mkxp-z). Its own
 * library starts by name, so nothing here needs the module's classes. A build made without the player's libraries
 * (fangame/player.properties has no url) says so instead. ui-preview has a stand-in (shims/FanGames.kt).
 */
object FanGames {
    private const val LIBRARY = "com.hatkid.mkxpz.launcher.LauncherActivity"

    /** The player's libraries are in this install (SDL loads libmkxp-z.so by its path). */
    fun available(activity: Activity) = File(activity.applicationInfo.nativeLibraryDir, "libmkxp-z.so").isFile

    fun open(activity: Activity) {
        if (!available(activity)) {
            Toast.makeText(activity, tr("This build has no fan-game player yet"), Toast.LENGTH_LONG).show()
            return
        }
        activity.startActivity(Intent().setClassName(activity, LIBRARY))
    }

    /** The fan game in [dir] is no longer there to play: its folder was deleted or moved after the library listed it,
     * or no longer holds a game (as the launcher's own GameLibrary.gone checks before it starts the player). */
    fun gone(dir: File) = !FanGameFolder.looksLikeGame(dir)

    /** What FAN GAMES' library is told to play at once (its LauncherActivity.EXTRA_PLAY). */
    private const val EXTRA_PLAY = "ropeaway.fangame.play"

    /** The fan game in [dir] (found in the library's linked folders, [FanGameFolder]) on its player, where it is, as Play
     * from a folder does: FAN GAMES' library starts it with the player picked for it, then closes. */
    fun play(activity: Activity, dir: File) {
        if (!available(activity)) {
            Toast.makeText(activity, tr("This build has no fan-game player yet"), Toast.LENGTH_LONG).show()
            return
        }
        activity.startActivity(Intent().setClassName(activity, LIBRARY).putExtra(EXTRA_PLAY, dir.absolutePath))
    }
}

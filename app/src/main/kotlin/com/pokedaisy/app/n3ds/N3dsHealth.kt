package com.pokedaisy.app.n3ds

import java.io.File

/**
 * Whether the 3DS player (libpk_n3ds, Azahar) can start on this device, so a player whose library won't load, whose
 * Azahar won't set up, or whose process dies while a game boots sees it on the 3DS card instead of the same crash on every
 * PLAY. Nothing else in the app touches the library, so the GBA, DS and companion parts never know.
 *
 * One small file ([FILE] under the app's own files): `<version code>\t<state>`. [starting] writes STARTING before the
 * library loads and the game boots; [started] (the game's first frame) or [clear] (it stopped for a reason of the game's,
 * not the player's) removes it; [failed] records why it didn't start. A STARTING left behind means the process died on
 * the way. Each app version starts clean: an update may have fixed it.
 */
object N3dsHealth {
    const val FILE = "n3ds-health"

    enum class Problem {
        /** libpk_n3ds didn't load (System.loadLibrary threw). */
        LOAD,
        /** Azahar's set-up refused (N3dsNative.init). */
        INIT,
        /** The app closed while the 3DS player was starting (a crash in native code). */
        CRASH,
    }

    private const val STARTING = "STARTING"

    private fun file(dir: File) = File(dir, FILE)

    /** The player is about to load and boot: left behind, this marks a crash. */
    fun starting(dir: File, version: Long) = write(dir, version, STARTING)

    /** A game's first frame showed: the player works here. */
    fun started(dir: File) = clear(dir)

    fun failed(dir: File, version: Long, problem: Problem) = write(dir, version, problem.name)

    fun clear(dir: File) {
        runCatching { file(dir).delete() }
    }

    /** Why the player didn't start last time in this [version], or null when it did (or hasn't been tried). */
    fun problem(dir: File, version: Long): Problem? {
        val text = runCatching { file(dir).takeIf { it.isFile }?.readText() }.getOrNull() ?: return null
        val parts = text.trim().split('\t')
        if (parts.size != 2 || parts[0].toLongOrNull() != version) return null
        if (parts[1] == STARTING) return Problem.CRASH
        return Problem.values().firstOrNull { it.name == parts[1] }
    }

    private fun write(dir: File, version: Long, state: String) {
        runCatching {
            dir.mkdirs()
            file(dir).writeText("$version\t$state")
        }
    }
}

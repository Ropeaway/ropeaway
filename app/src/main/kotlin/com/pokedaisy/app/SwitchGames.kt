package com.pokedaisy.app

import android.content.Intent
import android.content.pm.PackageManager
import java.io.File

/**
 * Switch games, played in the player's own Peanuts Native app (github.com/igawa6/peanuts-native, GPL-3.0-or-later,
 * `dev.nxnative.android.peanuts`), which turns the player's own dump into a game that runs natively on the phone.
 * Nothing of Peanuts Native is bundled, and Ropeaway never reads keys, firmware or the game's contents: a Switch game is
 * known by the title id in its file name, or else by its name.
 *
 * Peanuts Native takes a game from another launcher (its FRONTENDS.md): the extra `game` with the file's path, sent to
 * its exported `.Launch` alias. A game it has built starts at once and, when it stops, Peanuts Native moves itself
 * behind the launcher, so the library comes back. A game it hasn't built yet (or one that needs its keys, firmware or
 * an update) opens on its own Home, where the player builds it once.
 */
object SwitchGames {
    const val PACKAGE = "dev.nxnative.android.peanuts"
    const val LAUNCH = "$PACKAGE.Launch"
    const val RELEASES = "https://github.com/igawa6/peanuts-native/releases/latest"

    /** The file kinds a Switch dump comes in, and Peanuts Native's own `.nup`. */
    val EXTENSIONS = setOf("nsp", "xci", "nsz", "xcz", "nup")

    /** The biggest game file listed (Scarlet and Violet are about 7 GB with their update). */
    const val MAX_BYTES = 64L shl 30

    /** A game Peanuts Native plays: its title id, the library's name, the update its build needs and whether a
     * second-screen companion exists for it (the Eden Duo companions' catalog). */
    class Known(val titleId: String, val title: String, val update: String, val companion: Boolean, internal val words: List<String>)

    /** The Pokémon games on Peanuts Native 0.2.2.1's list (its README's Supported games). */
    val KNOWN: List<Known> = listOf(
        Known("0100000011D90000", "Pokémon Brilliant Diamond", "1.3.0", true, listOf("brilliantdiamond")),
        Known("010018E011D92000", "Pokémon Shining Pearl", "1.3.0", true, listOf("shiningpearl")),
        Known("01001F5010DFA000", "Pokémon Legends: Arceus", "1.1.1", true, listOf("legendsarceus")),
        Known("0100F43008C44000", "Pokémon Legends: Z-A", "2.0.2", true, listOf("legendsza")),
        Known("01003D200BAA2000", "Pokémon Mystery Dungeon: Rescue Team DX", "1.0.0", true, listOf("rescueteamdx", "mysterydungeonrescue")),
        Known("0100ABF008968000", "Pokémon Sword", "1.3.2", true, listOf("sword")),
        Known("01008DB008C2C000", "Pokémon Shield", "1.3.2", true, listOf("shield")),
        Known("0100A3D008C5C000", "Pokémon Scarlet", "4.0.0", false, listOf("scarlet")),
        Known("01008F6008C5E000", "Pokémon Violet", "4.0.0", false, listOf("violet")),
        Known("010003F003A34000", "Pokémon: Let's Go, Pikachu!", "1.0.2", false, listOf("letsgopikachu")),
        Known("0100187003A36000", "Pokémon: Let's Go, Eevee!", "1.0.2", false, listOf("letsgoeevee")),
        Known("0100F4300BF2C000", "New Pokémon Snap", "base", false, listOf("pokemonsnap")),
    )

    private val BY_ID = KNOWN.associateBy { it.titleId }
    private val TITLE_ID = Regex("(?i)(?<![0-9a-f])(01[0-9a-f]{14})(?![0-9a-f])")
    /** Words that mark an update's or a DLC's own file: Peanuts Native finds those beside the game itself. */
    private val ADD_ON = Regex("(?i)(\\bupdate\\b|\\bupd\\b|\\bdlc\\b|\\[v[1-9][0-9]{4,}\\])")

    fun isSwitchName(f: File): Boolean = f.extension.lowercase() in EXTENSIONS

    /** The name's letters and digits only, lower case, accents dropped ("Pokémon - Let's Go, Pikachu!" ->
     * "pokemonletsgopikachu"). */
    internal fun squash(name: String): String =
        java.text.Normalizer.normalize(name, java.text.Normalizer.Form.NFD).replace(Regex("\\p{M}"), "").lowercase()
            .filter { it in 'a'..'z' || it in '0'..'9' }

    /** The game [name] (a file name) is, by the title id in it or else by its words; null for an update's or DLC's file,
     * or a game not on the list. */
    fun identify(name: String): Known? {
        val stem = name.substringBeforeLast('.')
        TITLE_ID.findAll(stem).map { it.groupValues[1].uppercase() }.forEach { id ->
            BY_ID[id]?.let { return it }
            // An update (base + 0x800) or a DLC (its own ids) of a listed game: not a game of its own.
            if (BY_ID.containsKey(id.dropLast(3) + "000") || id.takeLast(3) != "000") return null
        }
        if (ADD_ON.containsMatchIn(stem)) return null
        val s = squash(stem)
        if ("pokemon" !in s && "pokmon" !in s) return null
        return KNOWN.firstOrNull { k -> k.words.any { it in s } }
    }

    fun identify(f: File): Known? = if (isSwitchName(f)) identify(f.name) else null

    /** Peanuts Native is on this device (the activity's [PackageManager]: needs its package in the manifest's queries). */
    fun installed(pm: PackageManager): Boolean = runCatching { pm.getPackageInfo(PACKAGE, 0) }.isSuccess

    /** Peanuts Native's launcher entry with [game]'s path: it starts a built game at once, else opens it on its Home. */
    fun intent(game: File): Intent = Intent().setClassName(PACKAGE, LAUNCH)
        .putExtra("game", game.absolutePath)
        .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)

    /** Play time counted for a hand-off: from the start until the library is back, when that's a minute or more and
     * under a day (a phone left asleep doesn't count). */
    fun playedSeconds(startedMs: Long, backMs: Long): Long {
        val s = (backMs - startedMs) / 1000
        return if (s in 60 until 24 * 3600) s else 0
    }
}

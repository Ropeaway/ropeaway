package com.pokedaisy.app.companion.ui.look

/** One game's GAME INFO (gamedata/info/games.toml, the same entries the desktop's linux/game_info.c reads). */
data class RopeGameInfo(
    val id: String,
    val title: String,
    val kind: String,
    val system: String,
    val base: String,
    val region: String,
    val author: String,
    val version: String,
    val status: String,
    val difficulty: String,
    val creatures: String,
    val starters: String,
    /** How well each app supports it: "Full", "Partly", "Beta", "Play only", "Untested" or "No" ("" from a data pack). */
    val windows: String = "",
    val android: String = "",
    val synopsis: String,
    val checked: String,
    /** Originals only: the year it first came out ("2004") and its generation ("3"; "" a spin-off). */
    val released: String = "",
    val gen: String = "",
    val names: List<String>,
    val tags: List<String>,
) {
    companion object {
        /** A name as the entries list it: lower case letters and digits only, é as e, a leading "pokemon" dropped;
         * anything in brackets (a version, a region tag) goes first, as a ROM's display name often carries one. */
        fun plain(name: String): String {
            // A build's version at the end ("Rhythm 1.7.0") isn't part of the name either.
            val bare = name.replace(Regex("""\([^)]*\)|\[[^\]]*\]"""), " ").trim().replace(Regex("""\s+[vV]?\d+(\.\d+)+[a-z]?$"""), "")
            val sb = StringBuilder()
            for (ch in bare) {
                when (ch) {
                    in 'a'..'z', in '0'..'9' -> sb.append(ch)
                    in 'A'..'Z' -> sb.append(ch.lowercaseChar())
                    'é', 'É' -> sb.append('e')
                }
            }
            val s = sb.toString()
            return if (s.startsWith("pokemon") && s.length > 7) s.substring(7) else s
        }

        /** [level] ([windows] / [android]) as Home's card says it, the desktop's game_info_support_text. */
        fun supportText(level: String): String = when (level) {
            "Full" -> "Full companion"
            "Partly" -> "Partial companion"
            "Beta" -> "Beta"
            "Play only" -> "Play only"
            "Untested" -> "Plays, untested"
            "No" -> "Not playable in Ropeaway"
            else -> ""
        }

        /** The entry for a game shown as [name], or null. */
        fun find(name: String): RopeGameInfo? {
            val p = plain(name)
            if (p.isEmpty()) return null
            // A DATA PACK's entry first: a newer write-up, or a game the built-in list doesn't have yet.
            com.pokedaisy.app.companion.data.DataPacks.findInfo(p)?.let { return fromPack(it) }
            return GAME_INFO.firstOrNull { p in it.names }
        }

        internal fun fromPack(i: com.pokedaisy.app.companion.data.DataPacks.Info): RopeGameInfo {
            fun f(k: String) = i.fields[k].orEmpty()
            return RopeGameInfo(
                id = i.id, title = f("title"), kind = f("kind"), system = f("system"), base = f("base"),
                region = f("region"), author = f("author"), version = f("version"), status = f("status"),
                difficulty = f("difficulty"), creatures = f("creatures"), starters = f("starters"),
                synopsis = f("synopsis"), checked = "", names = i.names, tags = i.tags,
            )
        }
    }
}

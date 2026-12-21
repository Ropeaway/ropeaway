package com.pokedaisy.app.companion.data

/**
 * Which real creature a party Pokémon is, for art kept by National Dex number ([MonArt]: the FOLLOWER and PLAYER LOOK's
 * Pokémon). The game's own species-to-dex table isn't enough: Light Platinum, Glazed, Amethyst, Too Many Types 2 and
 * Emerald Seaglass number their dex their own way (Light Platinum's POOCHYENA is its No. 188, the real dex's
 * Skiploom), and Ceruleum, Odyssey, Let's Go and Elysium filled retail slots with other creatures but kept retail's
 * numbers. So the table's number is checked against the creature's name in the game: the name wins, a form of the
 * table's creature ("UNOWN B", "TAUROS-X", "BUTTERFR&") keeps the number, and an English game's creature that isn't in
 * the real dex (a Fakemon, a later generation) gets none, so nothing is drawn rather than the wrong one. A game whose
 * names don't read as English (another language, all Fakemon) keeps its table's number.
 */
object FollowerSpecies {
    /** The real dex's English names (Pokémon Black's, 1..649), keyed by [key]; the first number wins. */
    private val byKey: Map<String, Int> by lazy {
        HashMap<String, Int>().also { m -> speciesNamesBlack.toSortedMap().forEach { (n, s) -> m.putIfAbsent(key(s), n) } }
    }

    /** At least this many of a game's names are real English names when its names read as English (about 380 in an
     * English Gen 3 game; a French or German cart shares far fewer). */
    private const val ENGLISH_AT_LEAST = 150

    /** [name] compared loosely: capitals, letters and digits only, ♀ / ♂ as F / M ("NIDORAN-F" is "Nidoran♀"). */
    fun key(name: String): String = buildString {
        for (c in name.uppercase()) when {
            c == '♀' -> append('F')
            c == '♂' -> append('M')
            c in 'A'..'Z' || c in '0'..'9' -> append(c)
        }
    }

    /** Whether a game's species names (all of them) read as English. */
    fun english(names: Collection<String>): Boolean {
        val known = HashSet<String>()
        for (n in names) key(n).takeIf { it in byKey }?.let(known::add)
        return known.size >= ENGLISH_AT_LEAST
    }

    /**
     * The real National Dex number of a species the game names [name] and its table numbers [tableNational] (0: none),
     * or null. [english]: [english] of the game's names.
     */
    fun national(tableNational: Int, name: String?, english: Boolean): Int? {
        val k = name?.let(::key).orEmpty()
        if (k.isEmpty() || !english) return tableNational.takeIf { it > 0 }
        byKey[k]?.let { return it }
        // A form of the table's creature, or its name cut short: one name starts or ends with the other.
        val own = speciesNamesBlack[tableNational]?.let(::key) ?: return null
        val (long, short) = if (k.length >= own.length) k to own else own to k
        return tableNational.takeIf {
            short.length >= 4 && long.length - short.length <= 4 && (long.startsWith(short) || long.endsWith(short))
        }
    }

    /**
     * Who walks behind the player: [party]'s lead (the first, as its real dex number and level; eggs left out) when [hasSprite],
     * else, with [highest] (IF NO SPRITE's HIGHEST LEVEL), the highest-level one that has a sprite (the first of a tie),
     * else nobody.
     */
    fun pick(party: List<Pair<Int?, Int>>, highest: Boolean, hasSprite: (Int) -> Boolean): Int? {
        party.firstOrNull()?.first?.takeIf(hasSprite)?.let { return it }
        if (!highest) return null
        return party.filter { (n, _) -> n != null && hasSprite(n) }.maxByOrNull { it.second }?.first
    }
}

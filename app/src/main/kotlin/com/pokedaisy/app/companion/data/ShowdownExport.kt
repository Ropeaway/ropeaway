package com.pokedaisy.app.companion.data

/**
 * COPY AS SHOWDOWN: a Pokémon as Showdown writes a set (the team builder's import / export text), for PARTY's summary
 * (COPY AS SHOWDOWN and COPY TEAM). The desktop's 3ds/core/pd_showdown.c, rule for rule, so both apps copy the same text
 * for the same Pokémon (ShowdownExportTest holds linux/test_showdown.c's cases).
 *
 * What a set says, in Showdown's order:
 *   Nickname (Species) @ Item      the nickname only when it isn't the species' name; @ Item only when one is held
 *   Ability: X                     only when the game lets it be worked out
 *   Level: N                       left out at 100, as Showdown does
 *   Shiny: Yes
 *   EVs: 252 Atk / 4 SpD / ...     only when the stats are read, and only the ones that aren't 0
 *   Adamant Nature                 Gen 3 and later
 *   IVs: 0 Atk / ...               only when the stats are read, and only the ones that aren't 31
 *   - Move                         one a move; Hidden Power with its [Type] where it is known
 * Names are the game's own (a hack's new moves as the hack names them), each word capitalised.
 */
data class ShowdownSet(
    /** The game's name for it. */
    val species: String,
    /** Null or "" = none. */
    val nickname: String? = null,
    /** Null = none held, or not known. */
    val item: String? = null,
    /** Null = not known. */
    val ability: String? = null,
    val level: Int,
    val shiny: Boolean = false,
    /** HP, Attack, Defense, Speed, Sp. Atk, Sp. Def ([MonStats]' order); null = not read (left out, never as zeros). */
    val evs: List<Int>? = null,
    val ivs: List<Int>? = null,
    /** Null = the game has none. */
    val nature: String? = null,
    /** Hidden Power's type; null = not known (then "- Hidden Power" alone). */
    val hiddenPower: String? = null,
    /** Null or "" = an empty slot. */
    val moves: List<String?> = emptyList(),
)

/**
 * What a game's party read can say ([ShowdownExport.mon]): [gbGen] 1 or 2 for a Game Boy game (0 = the GBA's),
 * [polished] for Polished Crystal (its DVs don't make it shiny), and [personalityNature]: with no stats read, the nature
 * is the personality's (Gen 3) because nothing else can change it (no Mints, no Monomyth key).
 */
data class ShowdownGame(val gbGen: Int = 0, val polished: Boolean = false, val personalityNature: Boolean = false)

object ShowdownExport {
    private val STAT = listOf("HP", "Atk", "Def", "Spe", "SpA", "SpD")

    /** Showdown writes Speed last. */
    private val ORDER = listOf(STAT_HP, STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPEED)

    /** The natures as Showdown names them, Hardy .. Quirky. */
    private val NATURES = listOf(
        "HARDY", "LONELY", "BRAVE", "ADAMANT", "NAUGHTY", "BOLD", "DOCILE", "RELAXED", "IMPISH", "LAX",
        "TIMID", "HASTY", "SERIOUS", "JOLLY", "NAIVE", "MODEST", "MILD", "QUIET", "BASHFUL", "RASH",
        "CALM", "GENTLE", "SASSY", "CAREFUL", "QUIRKY",
    )

    /** Hidden Power's 16 types, Fighting .. Dark, as Showdown names them. */
    private val HIDDEN_POWER_TYPES = listOf(
        "FIGHTING", "FLYING", "POISON", "GROUND", "ROCK", "BUG", "GHOST", "STEEL",
        "FIRE", "WATER", "GRASS", "ELECTRIC", "PSYCHIC", "ICE", "DRAGON", "DARK",
    )

    /** [s] with each word's first letter capitalised and the rest small ("SOLAR BEAM" -> "Solar Beam"). Only A-Z / a-z
     * change, as the desktop's does: a game's own letters (é) stay as they are. */
    fun title(s: String?): String {
        if (s == null) return ""
        val out = StringBuilder(s.length)
        var start = true
        for (c in s) {
            out.append(
                when {
                    start && c in 'a'..'z' -> c - 32
                    !start && c in 'A'..'Z' -> c + 32
                    else -> c
                },
            )
            start = c == ' ' || c == '-' || c == '.' || c == '('
        }
        return out.toString()
    }

    /** [s] as Showdown text. */
    fun write(s: ShowdownSet): String = buildString {
        val species = title(s.species)
        val nick = s.nickname
        if (!nick.isNullOrEmpty() && !title(nick).equals(species, ignoreCase = true)) append(nick).append(" (").append(species).append(')')
        else append(species)
        if (!s.item.isNullOrEmpty()) append(" @ ").append(title(s.item))
        append('\n')
        if (!s.ability.isNullOrEmpty()) append("Ability: ").append(title(s.ability)).append('\n')
        if (s.level != 100) append("Level: ").append(s.level).append('\n')
        if (s.shiny) append("Shiny: Yes\n")
        statLine("EVs: ", s.evs) { it != 0 }
        if (!s.nature.isNullOrEmpty()) append(title(s.nature)).append(" Nature\n")
        statLine("IVs: ", s.ivs) { it != 31 }
        for (mv in s.moves) {
            if (mv.isNullOrEmpty()) continue
            append("- ").append(title(mv))
            if (mv.equals("HIDDEN POWER", ignoreCase = true) && !s.hiddenPower.isNullOrEmpty()) append(" [").append(title(s.hiddenPower)).append(']')
            append('\n')
        }
    }

    private inline fun StringBuilder.statLine(head: String, values: List<Int>?, shown: (Int) -> Boolean) {
        if (values == null) return
        var any = false
        for (j in ORDER) {
            val v = values.getOrNull(j) ?: continue
            if (!shown(v)) continue
            append(if (any) " / " else head).append(v).append(' ').append(STAT[j])
            any = true
        }
        if (any) append('\n')
    }

    /**
     * The ability a set can name for a species whose abilities are [a1], [a2] (its second, "" or null = none) and
     * [hidden] ("" or null = none): the only one it can have, else the one [abilityNum] (0 or 1, -1 = not read) picks
     * while no hidden ability could be it. Null = it can't be worked out.
     */
    fun abilityOf(a1: String?, a2: String?, hidden: String?, abilityNum: Int): String? {
        val two = !a2.isNullOrEmpty()
        val third = !hidden.isNullOrEmpty()
        if (a1.isNullOrEmpty()) return null
        if (!two && !third) return a1 // its only one
        if (third || abilityNum < 0) return null
        return if (abilityNum != 0) a2 else a1
    }

    /** The nature [nature] ([MonStats.nature]: 0..24, Monomyth's own from [MONOMYTH_NATURE_BASE]); null = none. */
    fun natureName(nature: Int): String? = when {
        nature in NATURES.indices -> NATURES[nature]
        nature >= MONOMYTH_NATURE_BASE && nature < MONOMYTH_NATURE_BASE + 250 -> natureNamesMonomyth.getOrNull(nature - MONOMYTH_NATURE_BASE)
        else -> null
    }

    /** Hidden Power's type from Gen 3's IVs (HP .. Sp. Def, the game's order): the IVs' low bits. */
    private fun gen3HiddenPower(ivs: List<Int>): String? {
        if (ivs.size < 6) return null
        val bits = ivs.withIndex().sumOf { (i, iv) -> (iv and 1) shl i }
        return HIDDEN_POWER_TYPES[bits * 15 / 63]
    }

    /** Gen 2's shiny rule on the DVs (Gold / Silver / Crystal): Defense, Speed and Special 10, Attack 2, 3, 6, 7, 10, 11, 14 or 15. */
    private fun gen2Shiny(dvs: Int): Boolean {
        val atk = dvs shr 12 and 15
        return dvs shr 8 and 15 == 10 && dvs shr 4 and 15 == 10 && dvs and 15 == 10 && atk and 2 != 0
    }

    /**
     * [m] (a party Pokémon as the summary has it: [MonView.name] the game's name for its species, its moves' names) as a
     * set: [item] names a held item (null = unknown), [abilities] gives a species' first, second and hidden ability (null
     * = not read). Null for an Egg or an empty slot.
     */
    fun set(
        m: MonView, game: ShowdownGame, item: (Int) -> String? = { null }, abilities: (Int) -> List<String?>? = { null },
    ): ShowdownSet? {
        if (m.isEgg || m.species <= 0) return null
        val gen = game.gbGen
        val st = m.stats
        val dvs = m.gbDvs.takeIf { gen == 2 && it >= 0 }
        // Abilities: the species' from the ROM's own table (GBA games), the slot where the read has it.
        val ability = if (gen == 0) abilities(m.species)?.let { a -> abilityOf(a.getOrNull(0), a.getOrNull(1), a.getOrNull(2), m.abilityNum) } else null
        // Nature: read, else the personality's (Gen 3), unless the game can change it another way (Monomyth's key, a Mint).
        // A personality of 0 is the read's "not known".
        val nature = when {
            st != null -> natureName(st.nature)
            gen == 0 && game.personalityNature && m.personality != 0L -> natureName((m.personality % 25).toInt())
            else -> null
        }
        return ShowdownSet(
            species = m.name,
            nickname = m.nickname,
            item = if (gen != 1 && m.heldItemId > 0) item(m.heldItemId)?.takeIf { it.isNotEmpty() } else null,
            ability = ability,
            level = m.level,
            shiny = m.shiny || (dvs != null && !game.polished && gen2Shiny(dvs)),
            // IVs and EVs: a GBA game's only (a Game Boy game's DVs and stat experience aren't Showdown's).
            evs = if (gen == 0) st?.evs else null,
            ivs = if (gen == 0) st?.ivs else null,
            nature = nature,
            hiddenPower = when {
                gen == 0 && st != null -> gen3HiddenPower(st.ivs)
                dvs != null && !game.polished -> HIDDEN_POWER_TYPES[(dvs shr 12 and 3) * 4 + (dvs shr 8 and 3)]
                else -> null
            },
            moves = m.moves.map { it.name },
        )
    }

    /** One Pokémon as Showdown text: "" for an Egg or an empty slot ([set]). */
    fun mon(
        m: MonView, game: ShowdownGame, item: (Int) -> String? = { null }, abilities: (Int) -> List<String?>? = { null },
    ): String = set(m, game, item, abilities)?.let(::write).orEmpty()

    /** The party's sets (Eggs left out), a blank line between two. "" when none is left. */
    fun team(
        party: List<MonView>, game: ShowdownGame, item: (Int) -> String? = { null }, abilities: (Int) -> List<String?>? = { null },
    ): String = party.take(PARTY_SIZE).map { mon(it, game, item, abilities) }.filter { it.isNotEmpty() }.joinToString("\n")
}

package com.pokedaisy.app.companion.data

/**
 * UNCAUGHT ALERT: a line on the game screen when a wild Pokémon the Pokédex hasn't caught shows up. Once a battle, at
 * its first menu (or a few samples in, where the menu isn't read), never in a trainer's battle; both foes of a double
 * battle. It reads the companion's samples only: the game isn't touched or stopped. The desktop's pd_uncaught.c, rule
 * for rule. The idea is PokeDaisy's (docs/CREDITS.md); this code is the project's own.
 */
data class UncaughtFoe(val dex: Int, val caught: Boolean, val name: String)

/** A sample cut down to what the alert reads. [caughtKnown]: the Pokédex's caught flags were read. */
data class UncaughtSample(
    val inBattle: Boolean,
    val trainer: Boolean?,
    val menuUp: Boolean,
    val caughtKnown: Boolean,
    val foes: List<UncaughtFoe>,
) {
    companion object {
        fun of(s: SnapshotView): UncaughtSample {
            val dex = s.pokedex
            // A foe the game's tables can't name, or at no real level, is a battle read wrong: no foe (as NUZLOCKE's).
            val foes = if (!s.inBattle) emptyList() else s.battleOpponent.take(2)
                .filter { it.species != 0 && it.level in 1..100 && activeSpeciesNames[it.species] != null }
                .map { m ->
                    val n = dex?.let { PokedexSource.nationalOf(it.tables, m.species) }?.takeIf { it > 0 } ?: m.species
                    UncaughtFoe(n, dex != null && n in dex.caught, m.name)
                }
            return UncaughtSample(
                inBattle = s.inBattle,
                trainer = s.isTrainerBattle,
                menuUp = s.battleInputState == BATTLE_INPUT_ACTION_SELECT || s.battleInputState == BATTLE_INPUT_MOVE_SELECT ||
                    s.battleInputState == BATTLE_INPUT_BAG_OPEN || s.battleInputState == BATTLE_INPUT_PARTY_OPEN,
                caughtKnown = dex != null,
                foes = foes,
            )
        }
    }
}

/** One game's battle latch: [feed] each sample; a foe's names come back once a battle when they aren't caught. */
class UncaughtAlert {
    private var judged = false
    private var battleSamples = 0

    fun reset() {
        judged = false
        battleSamples = 0
    }

    /** The names to say ("You haven't caught X yet"), or null. */
    fun feed(s: UncaughtSample): List<String>? {
        if (!s.inBattle) {
            reset()
            return null
        }
        battleSamples++
        if (judged) return null
        // A battle opens with the last one's foe still in memory: wait for its menu, or a few samples where none is read.
        if (!s.menuUp && battleSamples <= FOE_SAMPLES) return null
        if (s.foes.isEmpty() || s.trainer == null) return null // not read yet: the next sample may have it
        judged = true
        if (s.trainer || !s.caughtKnown) return null
        // Two of one kind are named once.
        return s.foes.filter { !it.caught }.distinctBy { it.dex }.map { it.name }.takeIf { it.isNotEmpty() }
    }

    companion object {
        const val FOE_SAMPLES = 4
        const val NOTICE_MILLIS = 5000L
    }
}

/** How many of the kinds met wild on this map are caught: (caught, kinds), each species once whichever way it's met. */
fun wildCaughtTally(caught: List<Pair<Int, Boolean>>): Pair<Int, Int> {
    val kinds = caught.distinctBy { it.first }
    return kinds.count { it.second } to kinds.size
}

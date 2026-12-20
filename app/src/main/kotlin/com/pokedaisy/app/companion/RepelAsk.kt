package com.pokedaisy.app.companion

/**
 * REPEL STEPS' question: when the HUD's count runs out and the bag holds another, "Use another?" over the game once the
 * game's own "wore off" message has closed. The same kind as the one that ran out when the bag has it, else the weakest
 * one held. The desktop's linux/repel_ask.h is the same rules. The idea comes from FullDex (docs/CREDITS.md).
 */
class RepelAsk {
    /** The steps last seen, and the most seen while this one worked (says which kind it was). */
    private var last = 0
    private var most = 0
    private var since = 0L

    /** The item to offer (0: nothing waiting). */
    var item = 0
        private set

    /** The card is up. */
    var asking = false
        private set

    /** Every read of the [steps] (0: none working) and how many of each of [kinds] ({item, steps}, weakest first) are
     * [held], at [now] ms: notes a run-out with one to offer. */
    fun watch(kinds: List<Pair<Int, Int>>, steps: Int, held: List<Int>, now: Long) {
        if (steps > 0) {
            most = maxOf(most, steps)
            item = 0 // one works again (used from the bag or the QUICK MENU): nothing to ask
            asking = false
        } else if (last > 0) {
            item = pick(kinds, held, kindFor(kinds, most))
            since = now
            most = 0
        }
        if (item != 0 && !asking && now - since > WAIT_MS) item = 0
        if (asking && item != 0 && kinds.indices.none { kinds[it].first == item && held.getOrElse(it) { 0 } > 0 }) {
            item = 0 // the bag ran dry under the card
            asking = false
        }
        last = steps
    }

    /** Puts the card up when one waits and the field is free ([calm]: no menu, battle, message or companion). */
    fun open(calm: Boolean): Boolean {
        if (item != 0 && !asking && calm) asking = true
        return asking
    }

    /** The answer ([use]: USE ONE): the item to use, or 0. Either way the card goes and isn't asked again for this one. */
    fun answer(use: Boolean): Int {
        val it = if (use) item else 0
        item = 0
        asking = false
        return it
    }

    fun reset() {
        last = 0; most = 0; item = 0; asking = false
    }

    companion object {
        /** A question not yet asked this long after it ran out is dropped. */
        const val WAIT_MS = 30_000L

        /** The kind whose steps are the smallest covering [most], -1 for none. */
        fun kindFor(kinds: List<Pair<Int, Int>>, most: Int): Int =
            if (most <= 0) -1 else kinds.indexOfFirst { it.second >= most }.takeIf { it >= 0 } ?: kinds.lastIndex

        /** The item to offer after kind [ranOut]: that kind if held, else the weakest held, 0 none. */
        fun pick(kinds: List<Pair<Int, Int>>, held: List<Int>, ranOut: Int): Int =
            if (ranOut >= 0 && held.getOrElse(ranOut) { 0 } > 0) kinds[ranOut].first
            else kinds.indices.firstOrNull { held.getOrElse(it) { 0 } > 0 }?.let { kinds[it].first } ?: 0
    }
}

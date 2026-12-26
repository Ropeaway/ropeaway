package com.pokedaisy.app.companion

import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import com.pokedaisy.app.Prefs
import com.pokedaisy.app.companion.data.MonView
import com.pokedaisy.app.companion.data.PokedexSource
import com.pokedaisy.app.companion.data.PokedexState
import com.pokedaisy.app.companion.data.SnapshotView

/**
 * SPOILERS (SETTINGS > GAMEPLAY, per ROM): playing without spoilers. On HIDE, the DEX and the GUIDE keep to what the
 * game has shown the player so far, and the rest is "-----" / "???" until tapped open (SHOW IT).
 *
 * What counts as seen: the save's Pokédex seen marks, the species the companion itself has read in that ROM (party,
 * boxes, every battle's foes: the games whose Pokédex isn't read), and what the player tapped open ([reveal]). Prefs keeps
 * the choice, the reveals and that list per ROM CRC32. Off (SHOW, the default) nothing is hidden.
 *
 * From PokeDaisy 1.7.0's Spoilers.kt (Lidor Itzhari), without its first-start question: the desktop's version
 * (3ds/core/pd_spoilers.h) asks nothing either.
 */
object Spoilers {
    const val SHOW = 0
    const val HIDE = 1

    private val choiceState = mutableIntStateOf(SHOW)
    private val shownState = mutableStateOf<Set<String>>(emptySet())
    private val seenState = mutableStateOf<Set<Int>>(emptySet())
    private var prefs: Prefs? = null
    private var romKey: String? = null
    private val lock = Any()

    /** HIDE is on for the running game. */
    val hiding: Boolean get() = choiceState.intValue == HIDE

    /** A game starts ([romKey] its CRC32 key): its choice, reveals and seen list. */
    fun start(prefs: Prefs, romKey: String) = synchronized(lock) {
        this.prefs = prefs
        this.romKey = romKey
        choiceState.intValue = if (prefs.spoilersFor(romKey) == HIDE) HIDE else SHOW
        shownState.value = prefs.spoilerShownFor(romKey).lines().filter { it.isNotBlank() }.toSet()
        seenState.value = prefs.spoilerSeenFor(romKey).split(',').mapNotNull { it.trim().toIntOrNull() }.toSet()
    }

    /** Previews and tests: [choice] with nothing stored; [seen] species already read. */
    fun preview(choice: Int, seen: Set<Int> = emptySet(), shown: Set<String> = emptySet()) = synchronized(lock) {
        prefs = null
        romKey = null
        choiceState.intValue = choice
        seenState.value = seen
        shownState.value = shown
    }

    /** SETTINGS > SPOILERS: [hide] true = HIDE, for this game. */
    fun set(hide: Boolean) = synchronized(lock) {
        val v = if (hide) HIDE else SHOW
        choiceState.intValue = v
        romKey?.let { prefs?.setSpoilersFor(it, v) }
    }

    /** Whether the player tapped [key] open (see [monKey]). */
    fun shown(key: String): Boolean = key in shownState.value

    /** [key] tapped open: it stays shown in this game. */
    fun reveal(key: String) = synchronized(lock) {
        if (key in shownState.value) return@synchronized
        shownState.value = shownState.value + key
        romKey?.let { k -> prefs?.setSpoilerShownFor(k, shownState.value.joinToString("\n")) }
    }

    fun monKey(species: Int) = "mon:$species"

    /**
     * Whether [species] (the game's id) counts as seen. Not hiding: the Pokédex's seen mark, everything where there's no
     * Pokédex (the screens' old rule). Hiding: the mark, or the companion read it, or the player tapped it open.
     */
    fun seen(species: Int, dex: PokedexState?): Boolean {
        val n = dex?.let { PokedexSource.nationalOf(it.tables, species) } ?: 0
        return seenNational(n, species, dex)
    }

    /** [seen] for a Pokédex number [n] (0 = not in it) the caller already has, with the species it stands for. */
    fun seenNational(n: Int, species: Int, dex: PokedexState?): Boolean {
        val inDex = dex != null && n > 0 && n in dex.seen
        if (!hiding) return dex == null || inDex
        if (species <= 0) return inDex
        return inDex || species in seenState.value || shown(monKey(species))
    }

    /** Each sample: the species the companion read go on this game's seen list. Emu thread. */
    fun onSample(snapshot: SnapshotView) {
        if (snapshot.game == null || snapshot.unsupported) return
        val read = buildSet {
            // (A form is its species read too.)
            fun add(m: MonView?) {
                if (m != null && !m.isEgg && m.species > 0) { add(m.species); add(com.pokedaisy.app.companion.data.baseSpeciesOf(m.species)) }
            }
            snapshot.party.forEach(::add)
            snapshot.battleOpponent.forEach(::add)
            snapshot.battlePlayer.forEach(::add)
            snapshot.pcBoxes?.boxes?.forEach { b -> b.mons.forEach(::add) }
        }
        synchronized(lock) {
            if (seenState.value.containsAll(read)) return
            seenState.value = seenState.value + read
            romKey?.let { k -> prefs?.setSpoilerSeenFor(k, seenState.value.sorted().joinToString(",")) }
        }
    }
}

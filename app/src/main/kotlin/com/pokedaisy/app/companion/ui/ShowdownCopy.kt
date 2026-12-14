package com.pokedaisy.app.companion.ui

import com.pokedaisy.app.companion.data.GameKind
import com.pokedaisy.app.companion.data.MonView
import com.pokedaisy.app.companion.data.PokedexSource
import com.pokedaisy.app.companion.data.PokedexTables
import com.pokedaisy.app.companion.data.ShowdownExport
import com.pokedaisy.app.companion.data.ShowdownGame
import com.pokedaisy.app.companion.data.activeGame
import com.pokedaisy.app.companion.data.activeItemNames
import com.pokedaisy.app.companion.data.activeNativeConfig
import com.pokedaisy.app.companion.data.isDsGame
import com.pokedaisy.app.companion.data.isGen1
import com.pokedaisy.app.companion.data.isGen2
import com.pokedaisy.app.companion.data.isPmd

/**
 * PARTY's COPY AS SHOWDOWN and COPY TEAM ([MonDetailScreen]): [ShowdownExport] with the running game's rules ([game]) and
 * names, a GBA game's abilities read from its ROM's own table ([dex]). Reading the ROM, so called off the main thread.
 */
class ShowdownCopy(private val game: ShowdownGame, private val dex: PokedexTables?) {
    private fun item(id: Int): String? = activeItemNames[id]

    private fun abilities(species: Int): List<String?>? {
        val t = dex ?: return null
        val national = PokedexSource.nationalOf(t, species).takeIf { it > 0 } ?: return null
        val e = PokedexSource.entry(t, national) ?: return null
        return listOf(e.abilities.getOrNull(0), e.abilities.getOrNull(1), e.hiddenAbility)
    }

    /** [m] as a Showdown set; "" for an Egg. */
    fun mon(m: MonView): String = ShowdownExport.mon(m, game, ::item, ::abilities)

    /** The whole [party], Eggs left out; "" when none is left. */
    fun team(party: List<MonView>): String = ShowdownExport.team(party, game, ::item, ::abilities)

    companion object {
        /**
         * The running game's, or null where PARTY's summary has no COPY AS SHOWDOWN: a DS game (its PARTY isn't the
         * desktop's yet) and Mystery Dungeon (no party). [dex]: the game's Pokédex tables (a GBA game's abilities).
         */
        fun forActiveGame(dex: PokedexTables?): ShowdownCopy? {
            val g = activeGame
            if (g.isDsGame || g.isPmd) return null
            val gb = when {
                g.isGen1 -> 1
                g.isGen2 -> 2
                else -> 0
            }
            // No stats read: the personality's nature only where nothing else can change it (no Mints, no Monomyth key).
            val layout = activeNativeConfig?.partyMonLayout
            val fixedNature = gb == 0 && layout != null && !layout.monomythKey && !layout.natureModifier
            return ShowdownCopy(ShowdownGame(gb, polished = g == GameKind.POLISHED_CRYSTAL, personalityNature = fixedNature), dex.takeIf { gb == 0 })
        }
    }
}

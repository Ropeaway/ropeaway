package com.pokedaisy.app.companion.data

import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

/**
 * COPY AS SHOWDOWN (ShowdownExport.kt) gives the desktop's text: [CASES] is linux/test_showdown.c's table, each row a
 * Pokémon as the party read gives it and the text the desktop writes for it. Names come from the app's own tables
 * (retail Emerald's, Crystal's, Yellow's) through [partyMonView], as on PARTY.
 */
class ShowdownExportTest {
    private enum class Game { GBA, HACK, NOSTATS, GEN1, GEN2 }

    private class Case(
        val what: String, val game: Game, val species: Int, val level: Int, val nickname: String,
        /** 0 = none, or not read (the party read can't tell them apart: both leave the item out). */
        val heldItem: Int, val shiny: Boolean, val egg: Boolean,
        /** IVs, EVs and the nature read (for Gen 1 / 2: the DVs). */
        val stats: Boolean, val ivs: List<Int>, val evs: List<Int>, val nature: Int, val personality: Long,
        val moves: List<Int>, val want: String,
    )

    // Emerald's ids: 149 DRAGONITE, 130 GYARADOS, 25 PIKACHU, 6 CHARIZARD; items 200 LEFTOVERS, 186 CHOICE BAND; moves
    // 349 DRAGON DANCE, 89 EARTHQUAKE, 237 HIDDEN POWER, 126 FIRE BLAST, 57 SURF, 85 THUNDERBOLT, 53 FLAMETHROWER.
    // Crystal's item 146 is LEFTOVERS. HACK: Emerald with its move 2 renamed STARFALL KICK by the hack. NOSTATS: Emerald
    // read by a layout that has no stats and no Mints (a Mint changes the nature the personality gives).
    private val zero = List(6) { 0 }
    private val perfect = List(6) { 31 }
    private val CASES = listOf(
        Case("Gen 3, everything known", Game.GBA, 149, 55, "DRAGONITE", 200, false, false, true,
            listOf(31, 30, 31, 31, 31, 31), listOf(4, 252, 0, 252, 0, 0), 3, 0, listOf(349, 89, 237, 126),
            "Dragonite @ Leftovers\nLevel: 55\nEVs: 4 HP / 252 Atk / 252 Spe\nAdamant Nature\nIVs: 30 Atk\n" +
                "- Dragon Dance\n- Earthquake\n- Hidden Power [Dragon]\n- Fire Blast\n"),
        Case("Gen 3, stats not read: no EVs or IVs, the nature from the personality", Game.NOSTATS, 130, 40, "GYARADOS", 0, false, false,
            false, zero, zero, 0, 15, listOf(57, 237, 0, 0),
            "Gyarados\nLevel: 40\nModest Nature\n- Surf\n- Hidden Power\n"),
        Case("Gen 3, held item not read", Game.GBA, 25, 20, "PIKACHU", 0, false, false, true,
            perfect, zero, 13, 0, listOf(85, 0, 0, 0),
            "Pikachu\nLevel: 20\nJolly Nature\n- Thunderbolt\n"),
        Case("Gen 3, nicknamed", Game.GBA, 25, 20, "SPARKY", 0, false, false, true,
            perfect, zero, 13, 0, listOf(85, 0, 0, 0),
            "SPARKY (Pikachu)\nLevel: 20\nJolly Nature\n- Thunderbolt\n"),
        Case("Gen 3, shiny at level 100", Game.GBA, 6, 100, "CHARIZARD", 186, true, false, true,
            perfect, listOf(0, 252, 0, 252, 4, 0), 13, 0, listOf(53, 0, 0, 0),
            "Charizard @ Choice Band\nShiny: Yes\nEVs: 252 Atk / 4 SpA / 252 Spe\nJolly Nature\n- Flamethrower\n"),
        Case("an Egg: nothing", Game.GBA, SPECIES_EGG_VANILLA, 5, "EGG", 0, false, true, false, zero, zero, 0, 0, listOf(33, 0, 0, 0), ""),
        Case("a hack's own move name", Game.HACK, 25, 20, "PIKACHU", 0, false, false, true,
            perfect, zero, 13, 0, listOf(2, 0, 0, 0),
            "Pikachu\nLevel: 20\nJolly Nature\n- Starfall Kick\n"),
        Case("Gen 1: no item, ability, nature, shiny, EVs or IVs", Game.GEN1, 25, 30, "PIKACHU", 0, false, false, true,
            listOf(10, 12, 9, 15, 11, 11), zero, 0, 0, listOf(85, 0, 0, 0),
            "Pikachu\nLevel: 30\n- Thunderbolt\n"),
        Case("Gen 2: item, shiny by the DVs, Hidden Power's type; no nature, EVs or IVs", Game.GEN2, 6, 50, "CHARIZARD", 146, false,
            false, true, listOf(0, 10, 10, 10, 10, 10), zero, 0, 0, listOf(53, 237, 0, 0),
            "Charizard @ Leftovers\nLevel: 50\nShiny: Yes\n- Flamethrower\n- Hidden Power [Grass]\n"),
    )

    private val retail = ShowdownGame()

    private fun rules(g: Game) = when (g) {
        Game.NOSTATS -> ShowdownGame(personalityNature = true)
        Game.GEN1 -> ShowdownGame(gbGen = 1)
        Game.GEN2 -> ShowdownGame(gbGen = 2)
        else -> retail
    }

    private fun item(id: Int): String? = activeItemNames[id]

    /** The Pokémon as the party read gives it (NativeReader / Gen1Reader / Gen2Reader), then as PARTY shows it. */
    private fun view(k: Case): MonView {
        activeGame = when (k.game) {
            Game.GEN1 -> GameKind.YELLOW
            Game.GEN2 -> GameKind.CRYSTAL
            else -> GameKind.EMERALD
        }
        val gb = k.game == Game.GEN1 || k.game == Game.GEN2
        val dvs = k.ivs.let { (it[1] shl 12) or (it[2] shl 8) or (it[3] shl 4) or it[4] }
        val mon = Mon(
            species = k.species, level = k.level, hp = 50, maxHp = 50, status = 0, moves = k.moves.toIntArray(), pp = IntArray(4),
            personality = k.personality, isEgg = k.egg, heldItem = k.heldItem, nickname = k.nickname, shiny = k.shiny,
            stats = if (k.stats && !gb) MonStats(k.ivs, k.evs, k.nature, zero) else null,
            gbDvs = if (k.stats && k.game == Game.GEN2) dvs else -1,
        )
        val v = partyMonView(mon)
        return if (k.game == Game.HACK) v.copy(moves = listOf(MoveView("STARFALL KICK", "NORMAL", 0, 85, id = 2))) else v
    }

    @After
    fun reset() {
        activeGame = GameKind.FIRERED
    }

    @Test
    fun `every case gives the desktop's text`() {
        for (k in CASES) assertEquals(k.what, k.want, ShowdownExport.mon(view(k), rules(k.game), ::item))
        // Stats not read where a Mint may have changed the nature (retail's layout reads it with them): no nature line.
        assertEquals("Gyarados\nLevel: 40\n- Surf\n- Hidden Power\n", ShowdownExport.mon(view(CASES[1]), retail, ::item))
    }

    @Test
    fun `the team leaves Eggs out, a blank line between sets`() {
        val party = listOf(view(CASES[0]), view(CASES[5]), view(CASES[2]))
        assertEquals(CASES[0].want + "\n" + CASES[2].want, ShowdownExport.team(party, retail, ::item))
        // Only an Egg: nothing.
        assertEquals("", ShowdownExport.team(listOf(view(CASES[5])), retail, ::item))
    }

    @Test
    fun `an ability only when the game settles it`() {
        // Its only ability; a second one the read slot picks; a hidden one (or no slot read) can't be told.
        assertEquals("INNER FOCUS", ShowdownExport.abilityOf("INNER FOCUS", "", "", -1))
        assertEquals("INNER FOCUS", ShowdownExport.abilityOf("INNER FOCUS", null, null, 1))
        assertEquals("TANGLED FEET", ShowdownExport.abilityOf("KEEN EYE", "TANGLED FEET", "", 1))
        assertEquals("KEEN EYE", ShowdownExport.abilityOf("KEEN EYE", "TANGLED FEET", "", 0))
        assertNull(ShowdownExport.abilityOf("KEEN EYE", "TANGLED FEET", "", -1))
        assertNull(ShowdownExport.abilityOf("KEEN EYE", "TANGLED FEET", "BIG PECKS", 0))
        assertNull(ShowdownExport.abilityOf("KEEN EYE", "", "BIG PECKS", 0))
        assertNull(ShowdownExport.abilityOf("", "", "", 0))
        val s = ShowdownSet(species = "PIDGEY", level = 5, ability = "KEEN EYE", moves = listOf("TACKLE"))
        assertEquals("Pidgey\nAbility: Keen Eye\nLevel: 5\n- Tackle\n", ShowdownExport.write(s))
        // From the party: the species' table and the slot the read has.
        val abilities = { _: Int -> listOf<String?>("STATIC", "LIGHTNING ROD", null) }
        val pika = view(CASES[2])
        assertEquals("Pikachu\nAbility: Lightning Rod\nLevel: 20\nJolly Nature\n- Thunderbolt\n",
            ShowdownExport.mon(pika.copy(abilityNum = 1), retail, ::item, abilities))
        assertEquals(CASES[2].want, ShowdownExport.mon(pika, retail, ::item, abilities))
    }

    @Test
    fun `words are capitalised as the desktop does`() {
        assertEquals("Solar Beam", ShowdownExport.title("SOLAR BEAM"))
        assertEquals("Mr. Mime", ShowdownExport.title("MR. MIME"))
        assertEquals("Ho-Oh", ShowdownExport.title("HO-OH"))
        assertEquals("Poké Ball", ShowdownExport.title("POKé BALL"))
    }
}

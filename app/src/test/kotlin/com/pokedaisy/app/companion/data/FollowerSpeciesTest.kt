package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** The FOLLOWER's creature by name, not by a hack's own dex numbers (FollowerSpecies). */
class FollowerSpeciesTest {
    /** An English game's names: the real dex's 386, as most Gen 3 games have them. */
    private val englishNames = (1..386).map { speciesNamesBlack.getValue(it).uppercase() }

    @Test fun readsEnglishOrNot() {
        assertTrue(FollowerSpecies.english(englishNames))
        // A French cart shares only a few names (Pikachu, Mewtwo...): its table is trusted.
        assertFalse(FollowerSpecies.english(listOf("Bulbizarre", "Herbizarre", "Florizarre", "Pikachu", "Mewtwo")))
    }

    @Test fun lightPlatinumsOwnNumbers() {
        // Light Platinum's POOCHYENA is its No. 188 (Skiploom in the real dex): the name wins.
        assertEquals(261, FollowerSpecies.national(188, "Poochyena", true))
        // Its Turtwig is past the first 386 (no art), its own No. 277 is Swellow: the number is still the real one.
        assertEquals(387, FollowerSpecies.national(277, "Turtwig", true))
    }

    @Test fun keepsFormsAndShortNames() {
        assertEquals(29, FollowerSpecies.national(29, "NIDORAN-F", true))
        assertEquals(32, FollowerSpecies.national(32, "NIDORAN♂", true))
        assertEquals(201, FollowerSpecies.national(201, "UNOWN B", true))
        assertEquals(128, FollowerSpecies.national(128, "Tauros-X", true))
        assertEquals(12, FollowerSpecies.national(12, "Butterfr&", true))
        assertEquals(83, FollowerSpecies.national(83, "FARFETCH'D", true))
    }

    @Test fun nothingForCreaturesNotInTheDex() {
        // Let's Go's Sprigatito sits in Hoppip's slot with Hoppip's number: no follower rather than a Hoppip.
        assertNull(FollowerSpecies.national(187, "Sprigatito", true))
        assertNull(FollowerSpecies.national(0, "Glitchy", true))
    }

    @Test fun otherLanguagesKeepTheTable() {
        assertEquals(1, FollowerSpecies.national(1, "Bulbizarre", false))
        assertNull(FollowerSpecies.national(0, "Bulbizarre", false))
    }

    @Test fun leadOrHighestWithASprite() {
        val kept = setOf(261, 16, 4)
        // The lead has a sprite: it walks.
        assertEquals(261, FollowerSpecies.pick(listOf(261 to 5, 4 to 30), true) { it in kept })
        // The lead has none (null: past the first 386): the highest level with one, the first of a tie.
        assertEquals(4, FollowerSpecies.pick(listOf(null to 50, 16 to 12, 4 to 30, 999 to 80), true) { it in kept })
        assertEquals(16, FollowerSpecies.pick(listOf(null to 50, 16 to 30, 4 to 30), true) { it in kept })
        // IF NO SPRITE: NONE.
        assertNull(FollowerSpecies.pick(listOf(null to 50, 16 to 12), false) { it in kept })
        assertNull(FollowerSpecies.pick(emptyList(), true) { it in kept })
    }
}

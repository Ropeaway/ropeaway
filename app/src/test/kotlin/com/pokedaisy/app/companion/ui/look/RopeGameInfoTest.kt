package com.pokedaisy.app.companion.ui.look

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class RopeGameInfoTest {
    @Test
    fun plainDropsPokemonBracketsAndAccents() {
        assertEquals("unbound", RopeGameInfo.plain("Pokemon Unbound (v2.1.1.1)"))
        assertEquals("emeraldversion", RopeGameInfo.plain("Pokémon - Emerald Version (USA, Europe)"))
        assertEquals("radicalred", RopeGameInfo.plain("Radical Red"))
    }

    @Test
    fun findsByDisplayName() {
        assertEquals("unbound", RopeGameInfo.find("Pokemon Unbound (v2.1.1.1)")?.id)
        assertEquals("emerald", RopeGameInfo.find("Pokemon - Emerald Version (USA, Europe)")?.id)
        assertEquals("firered", RopeGameInfo.find("LeafGreen")?.id)
        assertNull(RopeGameInfo.find("Some Game Nobody Wrote Up"))
        assertNull(RopeGameInfo.find(""))
    }
}

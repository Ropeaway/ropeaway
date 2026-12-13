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
        assertEquals("generation_3_evolved", RopeGameInfo.find("Generation 3 Evolved (v1.1.3)")?.id)
        assertEquals("floral_tempus", RopeGameInfo.find("Pokémon Floral Tempus")?.id)
        assertEquals("pokken", RopeGameInfo.find("Pokkén Tournament DX [0100B3F000BE2000][v0]")?.id)
        assertNull(RopeGameInfo.find("Some Game Nobody Wrote Up"))
        assertNull(RopeGameInfo.find(""))
    }
}

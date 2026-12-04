package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Test

/** Gaia's own moves, which read "Move#N" in battle past FireRed's 354 (MoveDataGaia.kt, gen_cfru_tables.py's gaia entry). */
class GaiaMovesTest {
    @Test fun `Gaia names its moves past FireRed's`() {
        activeGame = GameKind.GAIA
        assertEquals("Roost", lookupMove(355).name)
        assertEquals("Icicle Crash", lookupMove(510).name)
        assertEquals("Pound", lookupMove(1).name)
    }
}

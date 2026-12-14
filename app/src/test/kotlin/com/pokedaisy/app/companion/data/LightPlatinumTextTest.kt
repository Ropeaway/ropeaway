package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * Light Platinum's own move tables (gen_emerald_inplace_tables.py light_platinum): 511 moves, so a level-up list, the
 * battle panel and the party summary name the ones past Ruby's 354, and the older ones carry its powers, not Ruby's.
 */
class LightPlatinumTextTest {
    @Test
    fun `its moves past Ruby's are named`() {
        val moves = hackTextLightPlatinum.moves
        assertEquals(511, moves.keys.max())
        assertEquals(MoveInfo("Roost", 2, 0), moves[355])
        assertEquals(MoveInfo("Seed Bomb", 12, 80), moves[382])
        assertEquals(MoveInfo("Leaf Storm", 12, 140), moves[415])
        assertEquals(MoveInfo("Psystruction", 14, 185), moves[511])
    }

    @Test
    fun `its older moves keep its own powers`() {
        val moves = hackTextLightPlatinum.moves
        assertEquals(MoveInfo("Tackle", 0, 50), moves[33])
        assertEquals(MoveInfo("Lava Surf", 10, 95), moves[148])
    }
}

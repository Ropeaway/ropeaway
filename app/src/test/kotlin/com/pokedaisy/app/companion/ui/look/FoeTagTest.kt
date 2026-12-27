package com.pokedaisy.app.companion.ui.look

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** The foe's tag in BATTLE BOXES goes with the foe's own box when it faints (the desktop's test_battle_box). */
class FoeTagTest {
    private fun foe(hp: Int, maxHp: Int, kinds: List<String> = listOf("Electric"), hint: String = "") =
        BattleCardInfo("Voltmouse", 12, hp, maxHp, kinds, hint, emptyList())

    @Test fun aFoeStillUpHasItsTag() {
        assertTrue(foeTagShown(foe(1, 31)))
        assertTrue(foeTagShown(foe(9, 31, emptyList(), "Catch: Good chance")))
    }

    @Test fun aFaintedFoeHasNone() = assertFalse(foeTagShown(foe(0, 31)))

    @Test fun hpNotReadYetKeepsIt() = assertTrue(foeTagShown(foe(0, 0)))

    @Test fun nothingToSayNoTag() = assertFalse(foeTagShown(foe(9, 31, emptyList())))
}

package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** SINGLE SCREEN's rule (Screens.forGame), which the GBA / DS player, LINK PLAY, the 3DS player and SETTINGS share. */
class ScreensSingleScreenTest {

    @Test fun aSecondScreenIsUsedWithSingleScreenOff() {
        assertEquals("bottom", Screens.unlessSingle("bottom", singleScreen = false))
    }

    @Test fun singleScreenKeepsTheGameToThisOne() {
        // On a Thor or a Retroid Pocket Duo with SINGLE SCREEN on: no second screen for the game, so a 3DS game makes
        // no presentation and lays both its screens out on this one by 3DS LAYOUT.
        assertNull(Screens.unlessSingle("bottom", singleScreen = true))
    }

    @Test fun noSecondScreenIsNoneEitherWay() {
        assertNull(Screens.unlessSingle<String>(null, singleScreen = false))
        assertNull(Screens.unlessSingle<String>(null, singleScreen = true))
    }

    /** SETTINGS shows 3DS LAYOUT (and DS LAYOUT) exactly when the game won't have a second screen. */
    @Test fun settingsRowsFollowTheSameRule() {
        for (has in listOf(false, true)) for (single in listOf(false, true)) {
            val game = Screens.unlessSingle("bottom".takeIf { has }, single) != null
            assertEquals("has=$has single=$single", game, Screens.usesSecond(has, single))
        }
        assertTrue(Screens.usesSecond(hasSecond = true, singleScreen = false))
        assertFalse(Screens.usesSecond(hasSecond = true, singleScreen = true))
        assertFalse(Screens.usesSecond(hasSecond = false, singleScreen = false))
    }
}

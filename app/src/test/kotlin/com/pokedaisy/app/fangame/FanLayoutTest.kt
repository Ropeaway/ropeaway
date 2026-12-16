package com.pokedaisy.app.fangame

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

/** FAN GAMES' views on Android: where the player's picture goes and when the wings show (FanLayout.kt). */
class FanLayoutTest {
    @get:Rule val tmp = TemporaryFolder()

    @Test fun aPhoneHeldSidewaysGetsTheGameAsTallAsTheScreen() {
        val p = FanLayout.wings(2400, 1080)
        assertEquals(FanRect(480, 0, 1440, 1080), p.game)
        assertEquals(480, p.wing)
        assertTrue(p.wings)
    }

    @Test fun aTabletGetsTheDesktopsBalancedSize() {
        // As tall as the screen would leave 160 pixel wings, under a fifth of 1200: 2.75x, as the desktop's AUTO.
        val p = FanLayout.wings(1920, 1200)
        assertEquals(FanRect(256, 72, 1408, 1056), p.game)
        assertEquals(256, p.wing)
    }

    @Test fun a1080pScreenKeepsTheFullHeight() {
        val p = FanLayout.wings(1920, 1080)
        assertEquals(FanRect(240, 0, 1440, 1080), p.game)
        assertEquals(240, p.wing)
    }

    @Test fun theGamesOwnSizeSetsTheShape() {
        // A 640 x 480 game has the same shape as 512 x 384; a wide one leaves narrower wings.
        assertEquals(FanLayout.wings(2400, 1080).game, FanLayout.wings(2400, 1080, 640, 480).game)
        val wide = FanLayout.wings(2400, 1080, 640, 360)
        assertEquals(1080, wide.game.h)
        assertEquals(1920, wide.game.w)
        assertEquals(240, wide.wing)
    }

    @Test fun aScreenHeldUprightHasNoRoomForWings() {
        val p = FanLayout.wings(1080, 2400)
        assertFalse(p.wings)
        assertEquals(FanRect(0, 0, 1080, 2400), p.game)
    }

    @Test fun noSizeYetIsNoRoom() {
        assertFalse(FanLayout.wings(0, 0).wings)
        assertEquals(FanRect(0, 0, 0, 0), FanLayout.wings(-5, 0).game)
        // A game that says 0 x 0 is taken as 512 x 384.
        assertEquals(FanLayout.wings(2400, 1080).game, FanLayout.wings(2400, 1080, 0, 0).game)
    }

    @Test fun eachViewPlacesTheGame() {
        val full = FanRect(0, 0, 2400, 1080)
        val between = FanLayout.wings(2400, 1080)
        assertEquals(between, FanLayout.place(FanView.WINGS, 2400, 1080, onMap = true))
        assertEquals(between, FanLayout.place(FanView.WINGS, 2400, 1080, onMap = false))
        // FULL SCREEN: the whole screen on the map, the wings back in a battle.
        assertEquals(FanPlace(full, 0), FanLayout.place(FanView.FULL_SCREEN, 2400, 1080, onMap = true))
        assertEquals(between, FanLayout.place(FanView.FULL_SCREEN, 2400, 1080, onMap = false))
        // PANEL ONLY: the whole screen always.
        assertEquals(FanPlace(full, 0), FanLayout.place(FanView.PANEL, 2400, 1080, onMap = false))
    }

    @Test fun theMapIsShownOffABattleOnTheMapScene() {
        assertTrue(FanLayout.mapShown(battle = false, scene = "Scene_Map", wideShown = false))
        assertTrue(FanLayout.mapShown(battle = false, scene = "", wideShown = false))
        assertFalse(FanLayout.mapShown(battle = false, scene = "Scene_Intro", wideShown = false))
        assertFalse(FanLayout.mapShown(battle = true, scene = "Scene_Map", wideShown = true))
        // WIDE VIEW's own word wins off a battle.
        assertTrue(FanLayout.mapShown(battle = false, scene = "Scene_Intro", wideShown = true))
    }

    @Test fun theHotkeyStepsThroughTheViews() {
        assertEquals(FanView.WINGS, FanView.DEFAULT)
        assertEquals(FanView.FULL_SCREEN, FanView.WINGS.next())
        assertEquals(FanView.PANEL, FanView.FULL_SCREEN.next())
        assertEquals(FanView.WINGS, FanView.PANEL.next())
    }

    @Test fun theViewIsKeptInAFile() {
        val dir = tmp.newFolder()
        assertEquals(FanView.WINGS, FanLayout.load(dir))
        FanLayout.save(dir, FanView.PANEL)
        assertEquals(FanView.PANEL, FanLayout.load(dir))
        FanLayout.save(dir, FanView.FULL_SCREEN)
        assertEquals(FanView.FULL_SCREEN, FanLayout.load(dir))
        assertEquals(FanView.WINGS, FanView.of("something else"))
        assertEquals(FanView.FULL_SCREEN, FanView.of(" full\n"))
    }
}

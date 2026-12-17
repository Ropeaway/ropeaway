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
        assertEquals(null, FanLayout.loadPick(dir)) // AUTO
        FanLayout.savePick(dir, FanView.PANEL)
        assertEquals(FanView.PANEL, FanLayout.loadPick(dir))
        FanLayout.savePick(dir, FanView.FULL_SCREEN)
        assertEquals(FanView.FULL_SCREEN, FanLayout.loadPick(dir))
        FanLayout.savePick(dir, null) // FOLLOW AUTO AGAIN
        assertEquals(null, FanLayout.loadPick(dir))
        assertEquals(FanView.WINGS, FanView.of("something else"))
        assertEquals(FanView.FULL_SCREEN, FanView.of(" full\n"))
    }

    @Test fun thePictureTopIsTheLetterboxAboveIt() {
        // Wings on a wide screen: the picture fills the area's height, so the button is over it.
        assertEquals(0, FanLayout.pictureTop(FanRect(480, 0, 1440, 1080)))
        // Full screen, upright: a 4:3 picture 1080 wide in 1080 x 2400 is 810 high, centred, 795 px of room above it.
        assertEquals(795, FanLayout.pictureTop(FanRect(0, 0, 1080, 2400)))
        // Wider than 4:3: full height, no room above.
        assertEquals(0, FanLayout.pictureTop(FanRect(0, 0, 2400, 1080)))
        // The area's own offset counts, and the game's own size (640 x 480 is 4:3 too).
        assertEquals(72, FanLayout.pictureTop(FanRect(256, 72, 1408, 1056), 640, 480))
        // A 16:9 game in a 4:3 area: letterboxed by width.
        assertEquals(135, FanLayout.pictureTop(FanRect(0, 0, 1440, 1080), 640, 360))
        // Nothing to place yet: the area's own top.
        assertEquals(5, FanLayout.pictureTop(FanRect(0, 5, 0, 0)))
    }

    /** COMPANION OPENS AS' side panel: the game alone in what the panel leaves, on the other side, no wings. */
    @Test fun besideASidePanel() {
        val pw = com.pokedaisy.app.companion.CompanionViewLayout.panelWidth(1920, 1200) // 46% of 1920: 883
        assertEquals(883, pw)
        assertEquals(FanPlace(FanRect(0, 0, 1037, 1200), 0), FanLayout.beside(1920, 1200, pw, left = false))
        assertEquals(FanPlace(FanRect(883, 0, 1037, 1200), 0), FanLayout.beside(1920, 1200, pw, left = true))
        assertEquals(FanPlace(FanRect(0, 0, 0, 1080), 0), FanLayout.beside(500, 1080, 900, left = false))
        // OVERLAY's window: 4:3 at 84% of the height, capped at 90% of the width.
        assertEquals(1344 to 1008, MkxpCompanion.windowSize(1920, 1200))
        assertEquals(1208 to 906, MkxpCompanion.windowSize(1920, 1080))
    }

    /** AUTO: the view picked by hand wins; following AUTO, the AUTO layout's (by the screen) shows. */
    @Test fun aViewThatFollowsAutoShowsAutosPick() {
        assertEquals(FanView.FULL_SCREEN, FanLayout.inUse(null, com.pokedaisy.app.companion.AutoFanView.FULL_SCREEN))
        assertEquals(FanView.WINGS, FanLayout.inUse(null, com.pokedaisy.app.companion.AutoFanView.WINGS))
        assertEquals(FanView.PANEL, FanLayout.inUse(FanView.PANEL, com.pokedaisy.app.companion.AutoFanView.FULL_SCREEN))
        assertEquals(FanView.WINGS, FanLayout.inUse(null, null))
    }

    /** The one-time move: the view saved before AUTO in the old file moves over once, its WINGS (the old default)
     * following AUTO, any other staying a pick; the new file is then what counts. */
    @Test fun theOldViewMovesOverOnce() {
        val wings = tmp.newFolder()
        java.io.File(wings, FanLayout.OLD_FILE).writeText("wings")
        assertEquals(null, FanLayout.loadPick(wings))
        assertEquals("auto", java.io.File(wings, FanLayout.FILE).readText())
        val full = tmp.newFolder()
        java.io.File(full, FanLayout.OLD_FILE).writeText("full")
        assertEquals(FanView.FULL_SCREEN, FanLayout.loadPick(full))
        java.io.File(full, FanLayout.OLD_FILE).writeText("panel") // the old file is read only once
        assertEquals(FanView.FULL_SCREEN, FanLayout.loadPick(full))
        // A hand-picked WINGS saved after the move stays a pick.
        FanLayout.savePick(wings, FanView.WINGS)
        assertEquals(FanView.WINGS, FanLayout.loadPick(wings))
        assertEquals(null, FanLayout.moved(null))
        assertEquals("panel", FanLayout.moved("panel"))
    }
}

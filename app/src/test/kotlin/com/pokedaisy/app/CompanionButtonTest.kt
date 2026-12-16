package com.pokedaisy.app

import android.view.KeyEvent
import com.pokedaisy.app.GbaControls.Reach
import com.pokedaisy.app.companion.ui.ControllerHints
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

/** The companion from a controller alone: X (GAME BUTTONS' TO COMPANION) and L3 (HOTKEYS' COMPANION) open it out of the
 *  box, on one screen as on two, and its hint row names what each button does there. */
class CompanionButtonTest {

    @get:Rule
    val tmp = TemporaryFolder()

    @Test fun xIsToCompanionInAGbaGameOnlyByDefault() {
        val dir = tmp.newFolder()
        val gba = GbaInput().apply { setControls(GbaControls.load(dir)); ds = false }
        assertTrue(gba.isCompanion(KeyEvent.KEYCODE_BUTTON_X))
        // A DS game's X is its own menu button.
        val ds = GbaInput().apply { setControls(GbaControls.load(dir)); ds = true }
        assertFalse(ds.isCompanion(KeyEvent.KEYCODE_BUTTON_X))
    }

    @Test fun l3IsTheCompanionHotkeyByDefault() {
        val hotkeys = Hotkeys.load(tmp.newFolder())
        assertEquals("BUTTON_THUMBL", hotkeys.rawBindings[Hotkeys.Action.COMPANION]?.firstOrNull())
    }

    @Test fun xGoesToTheOtherScreenWhenThereIsOne() {
        assertEquals(Reach.OTHER_SCREEN, GbaControls.reach(fieldFree = true, otherScreen = true, window = true))
        assertEquals(Reach.OTHER_SCREEN, GbaControls.reach(fieldFree = true, otherScreen = true, window = false))
    }

    @Test fun xOpensTheWindowOnOneScreen() {
        assertEquals(Reach.WINDOW, GbaControls.reach(fieldFree = true, otherScreen = false, window = true))
    }

    @Test fun xStaysTheGamesOffTheFieldOrWithTheSidePanel() {
        // A text box, a menu or a battle: X is START 2 there.
        assertEquals(Reach.NONE, GbaControls.reach(fieldFree = false, otherScreen = true, window = true))
        assertEquals(Reach.NONE, GbaControls.reach(fieldFree = false, otherScreen = false, window = true))
        // COMPANION VIEW > SIDE PANEL takes no buttons (or the window is up already).
        assertEquals(Reach.NONE, GbaControls.reach(fieldFree = true, otherScreen = false, window = false))
    }

    @Test fun theHintRowNamesEachButton() {
        val window = ControllerHints.parts(window = true)
        assertEquals(listOf("L R", "D-PAD", "A", "B", "X"), window.map { it.first })
        assertEquals(listOf("TABS", "MOVE", "PICK", "BACK", "CLOSE"), window.map { it.second })
        // On the other screen X hands the buttons back to the game.
        assertEquals("X" to "GAME", ControllerHints.parts(window = false).last())
    }
}

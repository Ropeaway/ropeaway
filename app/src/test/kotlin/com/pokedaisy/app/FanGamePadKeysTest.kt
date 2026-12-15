package com.pokedaisy.app

import android.view.KeyEvent
import com.hatkid.mkxpz.gamepad.PadKeys
import org.junit.Assert.assertEquals
import org.junit.Test

/** A controller in a fan game on mkxp-z: its buttons, hat and stick become the keys the player knows. */
class FanGamePadKeysTest {
    private val log = mutableListOf<String>()
    private val pad = PadKeys(object : PadKeys.Sink {
        override fun down(key: Int) { log += "+$key" }
        override fun up(key: Int) { log += "-$key" }
    })

    @Test
    fun buttonsPressTheDesktopsKeys() {
        // As linux/pc_game.c's pc_pad_mkxpz: A Enter, B Esc, X Shift, Y A, L Q, R W, R3 D, START Esc, SELECT S.
        assertEquals(KeyEvent.KEYCODE_ENTER, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_A))
        assertEquals(KeyEvent.KEYCODE_ESCAPE, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_B))
        assertEquals(KeyEvent.KEYCODE_SHIFT_LEFT, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_X))
        assertEquals(KeyEvent.KEYCODE_A, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_Y))
        assertEquals(KeyEvent.KEYCODE_Q, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_L1))
        assertEquals(KeyEvent.KEYCODE_W, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_R1))
        assertEquals(KeyEvent.KEYCODE_D, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_THUMBR))
        assertEquals(KeyEvent.KEYCODE_ESCAPE, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_START))
        assertEquals(KeyEvent.KEYCODE_S, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_SELECT))
        // Buttons no game uses press nothing; D-pad keys and anything else stay themselves.
        assertEquals(0, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_L2))
        assertEquals(0, PadKeys.keyFor(KeyEvent.KEYCODE_BUTTON_MODE))
        assertEquals(KeyEvent.KEYCODE_DPAD_UP, PadKeys.keyFor(KeyEvent.KEYCODE_DPAD_UP))
        assertEquals(KeyEvent.KEYCODE_SPACE, PadKeys.keyFor(KeyEvent.KEYCODE_SPACE))
    }

    @Test
    fun aPressGoesDownOnceAndUpOnce() {
        pad.button(1, KeyEvent.KEYCODE_BUTTON_A, true, 0)
        pad.button(1, KeyEvent.KEYCODE_BUTTON_A, true, 1) // held: Android repeats it
        pad.button(1, KeyEvent.KEYCODE_BUTTON_A, false, 0)
        assertEquals(listOf("+${KeyEvent.KEYCODE_ENTER}", "-${KeyEvent.KEYCODE_ENTER}"), log)
    }

    @Test
    fun twoButtonsOnOneKeyHoldItUntilBothLetGo() {
        pad.button(1, KeyEvent.KEYCODE_BUTTON_B, true, 0)
        pad.button(1, KeyEvent.KEYCODE_BUTTON_START, true, 0)
        pad.button(1, KeyEvent.KEYCODE_BUTTON_B, false, 0)
        assertEquals(listOf("+${KeyEvent.KEYCODE_ESCAPE}"), log)
        pad.button(1, KeyEvent.KEYCODE_BUTTON_START, false, 0)
        assertEquals(listOf("+${KeyEvent.KEYCODE_ESCAPE}", "-${KeyEvent.KEYCODE_ESCAPE}"), log)
    }

    @Test
    fun theHatIsTheArrows() {
        pad.motion(3, 0f, -1f, 0f, 0f) // up
        pad.motion(3, 1f, -1f, 0f, 0f) // up and right
        pad.motion(3, 0f, 0f, 0f, 0f) // back to the middle
        assertEquals(
            listOf(
                "+${KeyEvent.KEYCODE_DPAD_UP}", "+${KeyEvent.KEYCODE_DPAD_RIGHT}",
                "-${KeyEvent.KEYCODE_DPAD_RIGHT}", "-${KeyEvent.KEYCODE_DPAD_UP}",
            ).sorted(),
            log.sorted(),
        )
        assertEquals("+${KeyEvent.KEYCODE_DPAD_UP}", log.first())
    }

    @Test
    fun theStickHoldsOneDirectionWithSomeSlack() {
        pad.motion(3, 0f, 0f, 0.3f, 0f) // not far enough
        assertEquals(emptyList<String>(), log)
        pad.motion(3, 0f, 0f, 0.7f, 0.2f) // right
        pad.motion(3, 0f, 0f, 0.4f, 0f) // still right: it lets go under 0.35
        pad.motion(3, 0f, 0f, 0.1f, 0.8f) // down instead
        pad.motion(3, 0f, 0f, 0f, 0f)
        assertEquals(
            listOf(
                "+${KeyEvent.KEYCODE_DPAD_RIGHT}",
                "-${KeyEvent.KEYCODE_DPAD_RIGHT}", "+${KeyEvent.KEYCODE_DPAD_DOWN}",
                "-${KeyEvent.KEYCODE_DPAD_DOWN}",
            ),
            log,
        )
    }

    @Test
    fun theDpadKeyAndTheHatShareAnArrow() {
        pad.button(2, KeyEvent.KEYCODE_DPAD_LEFT, true, 0)
        pad.motion(2, -1f, 0f, 0f, 0f)
        pad.button(2, KeyEvent.KEYCODE_DPAD_LEFT, false, 0)
        assertEquals(listOf("+${KeyEvent.KEYCODE_DPAD_LEFT}"), log)
        pad.releaseAll()
        assertEquals(listOf("+${KeyEvent.KEYCODE_DPAD_LEFT}", "-${KeyEvent.KEYCODE_DPAD_LEFT}"), log)
    }
}

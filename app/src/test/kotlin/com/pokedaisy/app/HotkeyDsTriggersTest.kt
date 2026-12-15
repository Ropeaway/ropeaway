package com.pokedaisy.app

import android.view.KeyEvent
import com.pokedaisy.app.Hotkeys.Action
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

/** L2: TOUCH SCREEN in a DS game on one screen, ZOOM TOGGLE everywhere else; R2 FF TOGGLE in every game. */
class HotkeyDsTriggersTest {

    @get:Rule
    val tmp = TemporaryFolder()

    private val l2 = KeyEvent.KEYCODE_BUTTON_L2
    private val r2 = KeyEvent.KEYCODE_BUTTON_R2

    private val hotkeys by lazy { Hotkeys.load(tmp.newFolder()) }

    private fun press(code: Int) = hotkeys.onKey(code, true)
    private fun release(code: Int) = hotkeys.onKey(code, false)

    @After fun reset() { Hotkeys.dsActive = { false } }

    @Test
    fun outsideADsGameTheTriggersZoomAndFastForward() {
        assertEquals(listOf(Hotkeys.Event(Action.ZOOM_TOGGLE, true)), press(l2))
        release(l2)
        assertEquals(listOf(Hotkeys.Event(Action.FF_TOGGLE, true)), press(r2))
    }

    @Test
    fun inADsGameL2OpensTheTouchScreen() {
        Hotkeys.dsActive = { true }
        assertEquals(listOf(Hotkeys.Event(Action.TOUCH_SCREEN, true)), press(l2))
        release(l2)
        assertEquals(listOf(Hotkeys.Event(Action.FF_TOGGLE, true)), press(r2))
    }

    @Test
    fun aLayoutWithNoFloatingScreenLeavesL2ToZoom() {
        Hotkeys.dsActive = { it == Action.DS_LAYOUT }
        assertEquals(listOf(Hotkeys.Event(Action.ZOOM_TOGGLE, true)), press(l2))
    }

    @Test
    fun anFfHoldLetGoAfterTheScreenChangedStillEnds() {
        val dir = tmp.newFolder()
        Hotkeys.setBindingNamed(dir, Action.FF_HOLD, listOf("BUTTON_R2"), takeFrom = listOf(Action.FF_TOGGLE))
        Hotkeys.setBindingNamed(dir, Action.DS_LAYOUT, listOf("BUTTON_R2"))
        val h = Hotkeys.load(dir)
        assertEquals(listOf(Hotkeys.Event(Action.FF_HOLD, true)), h.onKey(r2, true))
        Hotkeys.dsActive = { true }
        assertTrue(Hotkeys.Event(Action.FF_HOLD, false) in h.onKey(r2, false))
    }

    @Test
    fun theyShareL2WithoutAClash() {
        val raw = hotkeys.rawBindings
        assertTrue(Hotkeys.clashes(raw, Action.TOUCH_SCREEN, listOf("BUTTON_L2")).isEmpty())
        assertEquals(listOf(Action.FF_TOGGLE), Hotkeys.clashes(raw, Action.SAVE_STATE, listOf("BUTTON_R2")))
    }
}

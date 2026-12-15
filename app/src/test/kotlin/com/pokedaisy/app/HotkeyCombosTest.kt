package com.pokedaisy.app

import android.view.KeyEvent
import com.pokedaisy.app.Hotkeys.Action
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

/** HOTKEYS as the desktop has them: SELECT + a button for FF FASTER / SLOWER and the zooms, R3 alone waiting for its
 *  let-go beside SELECT + R3, ADD ONE MORE keeping up to three, and the looks' groups and names. */
class HotkeyCombosTest {

    @get:Rule
    val tmp = TemporaryFolder()

    private val select = KeyEvent.KEYCODE_BUTTON_SELECT
    private val r3 = KeyEvent.KEYCODE_BUTTON_THUMBR
    private val right = KeyEvent.KEYCODE_DPAD_RIGHT

    private fun press(h: Hotkeys, vararg codes: Int): List<Action> {
        val out = ArrayList<Action>()
        for (c in codes) out += h.onKey(c, true).filter { it.pressed }.map { it.action }
        for (c in codes.reversed()) out += h.onKey(c, false).filter { it.pressed }.map { it.action }
        return out
    }

    @Test fun selectCombosFireTheirJobs() {
        val h = Hotkeys.load(tmp.newFolder())
        assertEquals(listOf(Action.FF_FASTER), press(h, select, right))
        assertEquals(listOf(Action.FF_FASTER), press(h, KeyEvent.KEYCODE_PAGE_UP))
        assertEquals(listOf(Action.ZOOM_IN), press(h, KeyEvent.KEYCODE_PERIOD))
    }

    @Test fun r3AloneWaitsForItsLetGoBesideSelectPlusR3() {
        val dir = tmp.newFolder()
        Hotkeys.setBindingNamed(dir, Action.ZOOM, listOf("BUTTON_THUMBR"), takeFrom = listOf(Action.DISPLAY_LAYOUT)) // the player's own: R3 is DISPLAY LAYOUT's by default
        val h = Hotkeys.load(dir)
        assertEquals(emptyList<Hotkeys.Event>(), h.onKey(r3, true))
        assertTrue(h.consumes(r3))
        assertEquals(listOf(Hotkeys.Event(Action.ZOOM, true), Hotkeys.Event(Action.ZOOM, false)), h.onKey(r3, false))
        // SELECT + R3: ZOOM TOGGLE only, never ZOOM too.
        assertEquals(listOf(Action.ZOOM_TOGGLE), press(h, select, r3))
    }

    /** QUICK MENU > OPEN's HOLD: its key, also in a combo, goes off as it's pressed and lets go with the key, so the
     *  menu shows while it's held; the combo still goes off alone. */
    @Test fun aHeldHotkeyInACombo_goesOffOnThePress() {
        val dir = tmp.newFolder()
        Hotkeys.setBindingNamed(dir, Action.QUICK_MENU, listOf("BUTTON_THUMBR"), takeFrom = listOf(Action.DISPLAY_LAYOUT)) // R3 is in SELECT + R3 too
        val h = Hotkeys.load(dir)
        assertEquals(emptyList<Hotkeys.Event>(), h.onKey(r3, true))
        assertEquals(listOf(Hotkeys.Event(Action.QUICK_MENU, true), Hotkeys.Event(Action.QUICK_MENU, false)), h.onKey(r3, false))
        h.holds = { it == Action.QUICK_MENU }
        assertEquals(listOf(Hotkeys.Event(Action.QUICK_MENU, true)), h.onKey(r3, true))
        assertTrue(h.consumes(r3))
        assertEquals(listOf(Hotkeys.Event(Action.QUICK_MENU, false)), h.onKey(r3, false))
        assertEquals(listOf(Action.ZOOM_TOGGLE), press(h, select, r3))
    }

    @Test fun addOneMoreKeepsUpToThree() {
        val dir = tmp.newFolder()
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("M"))
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("BUTTON_SELECT", "BUTTON_Y"), append = true)
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("F9"), append = true)
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("F10"), append = true)
        assertEquals(listOf("F10", "F9", "BUTTON_SELECT+BUTTON_Y"), Hotkeys.load(dir).rawBindings[Action.MUTE])
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("M"))
        assertEquals(listOf("M"), Hotkeys.load(dir).rawBindings[Action.MUTE])
    }

    @Test fun theOldR3ZoomMovesToTheSharedDefaults() {
        val dir = tmp.newFolder()
        java.io.File(dir, "hotkeys.properties").writeText("zoom=BUTTON_THUMBR, C\nff_toggle=BUTTON_A\n")
        val raw = Hotkeys.load(dir).rawBindings
        assertEquals(listOf("C"), raw[Action.ZOOM])
        assertEquals(listOf("BUTTON_R2", "BUTTON_A"), raw[Action.FF_TOGGLE]) // the player's own binding stays, after R2
        assertEquals(listOf("SPACE"), raw[Action.FF_HOLD])
        assertEquals(emptyList<String>(), raw[Action.QUICK_MENU])
    }

    /** The defaults of 2026-12-15, once over a file from before them: L3, R3, L2, R2 and SELECT + the D-pad move to
     *  their new jobs whatever had them; other bindings stay; a pick made afterwards is kept. */
    @Test fun anOlderFileTakesTodaysStickAndTriggerDefaultsOnce() {
        val dir = tmp.newFolder()
        java.io.File(dir, "hotkeys.properties").writeText(
            "quick_menu=BUTTON_THUMBL\nspeed_cycle=BUTTON_L2, EQUALS\nff_hold=BUTTON_R2, SPACE\nds_layout=BUTTON_R2\n" +
                "save_state=BUTTON_SELECT+DPAD_UP, F1\nzoom_toggle=BUTTON_SELECT+BUTTON_THUMBR\nmute=BUTTON_Y\n",
        )
        val raw = Hotkeys.load(dir).rawBindings
        assertEquals(listOf("BUTTON_THUMBL"), raw[Action.COMPANION])
        assertEquals(listOf("BUTTON_THUMBR"), raw[Action.DISPLAY_LAYOUT])
        assertEquals(listOf("BUTTON_L2", "BUTTON_SELECT+BUTTON_THUMBR"), raw[Action.ZOOM_TOGGLE])
        assertEquals(listOf("BUTTON_R2", "TAB"), raw[Action.FF_TOGGLE])
        assertEquals(listOf("BUTTON_SELECT+DPAD_UP", "PERIOD"), raw[Action.ZOOM_IN])
        assertEquals(emptyList<String>(), raw[Action.QUICK_MENU])
        assertEquals(listOf("EQUALS"), raw[Action.SPEED_CYCLE])
        assertEquals(listOf("SPACE"), raw[Action.FF_HOLD])
        assertEquals(emptyList<String>(), raw[Action.DS_LAYOUT])
        assertEquals(listOf("F1"), raw[Action.SAVE_STATE])
        assertEquals(listOf("BUTTON_Y"), raw[Action.MUTE])
        // Moved once: the player's L3 back on the QUICK MENU stays there.
        Hotkeys.setBindingNamed(dir, Action.QUICK_MENU, listOf("BUTTON_THUMBL"), takeFrom = listOf(Action.COMPANION))
        val again = Hotkeys.load(dir).rawBindings
        assertEquals(listOf("BUTTON_THUMBL"), again[Action.QUICK_MENU])
        assertEquals(emptyList<String>(), again[Action.COMPANION])
    }

    @Test fun aColumnIsSetAndClearedOnItsOwn() {
        val dir = tmp.newFolder()
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("BUTTON_SELECT", "BUTTON_Y"))
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("M"), replaceKind = true)
        assertEquals(listOf("M", "BUTTON_SELECT+BUTTON_Y"), Hotkeys.load(dir).rawBindings[Action.MUTE])
        // A new key replaces the keyboard's column only.
        Hotkeys.setBindingNamed(dir, Action.MUTE, listOf("F9"), replaceKind = true)
        assertEquals(listOf("F9", "BUTTON_SELECT+BUTTON_Y"), Hotkeys.load(dir).rawBindings[Action.MUTE])
        Hotkeys.clearKind(dir, Action.MUTE, pad = true)
        assertEquals(listOf("F9"), Hotkeys.load(dir).rawBindings[Action.MUTE])
        assertTrue(Hotkeys.isPadChord("BUTTON_SELECT+DPAD_RIGHT"))
        assertTrue(!Hotkeys.isPadChord("PAGE_UP"))
    }

    @Test fun everyJobIsInOneGroup() {
        val grouped = Hotkeys.GROUPS.flatMap { it.second }
        assertEquals(Action.entries.toSet(), grouped.toSet())
        assertEquals(grouped.size, grouped.toSet().size)
    }

    @Test fun chordsReadAsTheDesktopWritesThem() {
        assertEquals("Select + Right", Hotkeys.prettyChord("BUTTON_SELECT+DPAD_RIGHT"))
        assertEquals("Select + R", Hotkeys.prettyChord("BUTTON_SELECT+BUTTON_R1"))
        assertEquals("Page Up", Hotkeys.prettyChord("PAGE_UP"))
        assertEquals("R3", Hotkeys.prettyChord("BUTTON_THUMBR"))
        assertEquals("F1", Hotkeys.prettyChord("F1"))
    }
}

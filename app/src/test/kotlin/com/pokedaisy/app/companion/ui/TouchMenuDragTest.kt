package com.pokedaisy.app.companion.ui

import com.pokedaisy.app.companion.TouchButton
import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * QUICK MENU > OPEN's HOLD on touch: the finger that pressed the touch controls' QUICK MENU button keeps it held wherever it
 * slides (its place reported for the menu to aim with), and lets go of it only when it lifts.
 */
class TouchMenuDragTest {
    private val menu = 1 shl TouchButton.QUICK_MENU.ordinal

    private class Seen {
        val actions = mutableListOf<Pair<TouchButton, Boolean>>()
        val drags = mutableListOf<Pair<Float, Float>>()
    }

    private fun tracker(seen: Seen) = TouchPressTracker(TouchPressed()).apply {
        input = TouchInput(onAction = { b, down -> seen.actions += b to down }, onMenuDrag = { x, y -> seen.drags += x to y })
    }

    private fun fingers(held: Int, vararg f: Triple<Int, Float, Float>, menuFinger: Int = -1) = TouchHits(
        held, 0, 0L, IntArray(f.size) { f[it].first }, FloatArray(f.size) { f[it].second }, FloatArray(f.size) { f[it].third }, menuFinger,
    )

    @Test fun theFingerOnQuickMenu_staysHeldWhileItSlides_letsGoAsItLifts() {
        val seen = Seen()
        val t = tracker(seen)
        t.update(TouchPressTracker.SOURCE_DRAWN, fingers(menu, Triple(7, 900f, 500f), menuFinger = 0))
        assertEquals(listOf(TouchButton.QUICK_MENU to true), seen.actions)
        // Off the button: still held, its place reported.
        t.update(TouchPressTracker.SOURCE_DRAWN, fingers(0, Triple(7, 600f, 300f)))
        t.update(TouchPressTracker.SOURCE_DRAWN, fingers(0, Triple(7, 400f, 200f)))
        assertEquals(listOf(TouchButton.QUICK_MENU to true), seen.actions)
        assertEquals(listOf(600f to 300f, 400f to 200f), seen.drags)
        // Another finger comes and goes on the D-pad: nothing changes for the menu.
        t.update(TouchPressTracker.SOURCE_DRAWN, fingers(0, Triple(7, 410f, 200f), Triple(8, 50f, 500f)))
        t.update(TouchPressTracker.SOURCE_DRAWN, fingers(0, Triple(7, 420f, 200f)))
        assertEquals(listOf(TouchButton.QUICK_MENU to true), seen.actions)
        // Lifted: let go.
        t.update(TouchPressTracker.SOURCE_DRAWN, TouchHits.NONE)
        assertEquals(listOf(TouchButton.QUICK_MENU to true, TouchButton.QUICK_MENU to false), seen.actions)
    }

    @Test fun anotherSourcesFingers_dontLetGoOfIt() {
        val seen = Seen()
        val t = tracker(seen)
        t.update(TouchPressTracker.SOURCE_WINDOWS, fingers(menu, Triple(1003, 900f, 500f), menuFinger = 0))
        t.update(TouchPressTracker.SOURCE_DRAWN, fingers(0, Triple(3, 100f, 100f)))
        t.update(TouchPressTracker.SOURCE_DRAWN, TouchHits.NONE)
        assertEquals(listOf(TouchButton.QUICK_MENU to true), seen.actions)
        t.update(TouchPressTracker.SOURCE_WINDOWS, TouchHits.NONE)
        assertEquals(listOf(TouchButton.QUICK_MENU to true, TouchButton.QUICK_MENU to false), seen.actions)
    }

    @Test fun withoutPointerIds_asBefore() {
        val seen = Seen()
        val t = tracker(seen)
        t.update(TouchPressTracker.SOURCE_DRAWN, TouchHits(menu, 0, 0L))
        t.update(TouchPressTracker.SOURCE_DRAWN, TouchHits(0, 0, 0L))
        assertEquals(listOf(TouchButton.QUICK_MENU to true, TouchButton.QUICK_MENU to false), seen.actions)
    }
}

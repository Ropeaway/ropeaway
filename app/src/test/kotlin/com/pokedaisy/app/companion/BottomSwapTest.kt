package com.pokedaisy.app.companion

import com.pokedaisy.app.MgbaCore.FIELD_BATTLE
import com.pokedaisy.app.MgbaCore.FIELD_DARK_TOP
import com.pokedaisy.app.MgbaCore.FIELD_KNOWN
import com.pokedaisy.app.MgbaCore.FIELD_SCREEN
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** The bottom screen's swap ([BottomSwap]) and a DS game's need of its touch screen ([DsTouchNeed]). */
class BottomSwapTest {
    @Test fun itSwapsByItself() {
        val s = BottomSwap(auto = true, kept = false)
        assertFalse("the touch screen until the scene is known", s.companion)
        s.want(false); assertTrue(s.companion); assertTrue(s.atRest)
        s.want(true); assertFalse(s.companion)
        s.want(false); assertTrue(s.companion)
    }

    @Test fun aFlipInABattleEndsWithIt() {
        val s = BottomSwap(auto = true, kept = false)
        s.want(true)
        assertFalse(s.show(true)); assertTrue(s.companion); assertFalse(s.atRest)
        s.want(false); assertTrue(s.companion)
        s.want(true); assertFalse("the next battle starts on its touch screen", s.companion)
    }

    @Test fun aFlipOnTheFieldStays() {
        val s = BottomSwap(auto = true, kept = false)
        s.want(false)
        s.show(false); assertFalse(s.companion)
        s.want(true); s.want(false); assertFalse(s.companion)
    }

    @Test fun byHandTheGameHasNoSay() {
        val s = BottomSwap(auto = false, kept = false)
        s.want(false); assertFalse(s.companion)
        assertTrue("kept", s.show(true)); s.want(true); assertTrue(s.companion); assertTrue(s.kept)
        assertFalse("no change", s.show(true))
    }

    @Test fun aGameItCantReadKeepsThePick() {
        val s = BottomSwap(auto = true, kept = true)
        s.want(null); assertTrue(s.companion)
        assertTrue(s.show(false)); assertFalse(s.companion)
    }

    private val field = FIELD_KNOWN or FIELD_SCREEN
    private fun DsTouchNeed.feed(bits: Int, frames: Int): Boolean? { var r: Boolean? = null; repeat(frames) { r = feed(bits) }; return r }

    @Test fun aDoorDoesntSwap() {
        val n = DsTouchNeed()
        assertEquals(false, n.feed(field, 30))
        assertEquals("the field away for a door", false, n.feed(FIELD_KNOWN, 60))
        assertEquals(false, n.feed(FIELD_KNOWN or FIELD_DARK_TOP, 200))
        assertEquals(false, n.feed(field, 1))
        assertEquals("a screen of its own", true, n.feed(FIELD_KNOWN, 90))
    }

    @Test fun aBattleSwapsAtOnceAndComesBackAfterAMoment() {
        val n = DsTouchNeed()
        n.feed(field, 30)
        assertEquals(true, n.feed(field or FIELD_BATTLE, 2))
        assertEquals(true, n.feed(field, 29))
        assertEquals(false, n.feed(field, 1))
        assertNull("no field table", n.feed(0, 1))
    }
}

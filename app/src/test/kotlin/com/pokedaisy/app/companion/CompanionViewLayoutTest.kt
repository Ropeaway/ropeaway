package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * COMPANION VIEW's layouts on the handhelds' screens, the desktop's linux/test_view_layout.c check for check (its
 * battle cards' places and first window size are the desktop's own, not here).
 */
class CompanionViewLayoutTest {

    private fun gba(w: Int, h: Int) = ViewState(w, h, 240, 160)

    private fun inside(r: ViewRect, w: Int, h: Int) = r.x >= 0 && r.y >= 0 && r.x + r.w <= w && r.y + r.h <= h

    private fun centred(r: ViewRect, w: Int, h: Int): Boolean {
        val dx = r.x * 2 + r.w - w
        val dy = r.y * 2 + r.h - h
        return dx in -1..1 && dy in -1..1
    }

    /** BATTLE WINGS: the scale, centring, the 12% wings and the strips only where the rows are worth it. */
    private fun battleWings(w: Int, h: Int, scale: Int, strips: Boolean) {
        var s = gba(w, h).copy(battle = true)
        var l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
        val at = "${w}x$h"
        assertEquals(at, scale, l.scale)
        assertTrue(at, l.game.w == 240 * scale && l.game.h == 160 * scale)
        assertTrue(at, centred(l.game, w, h))
        assertTrue(at, l.left.w * 100 >= w * CompanionViewLayout.WING_MIN_PERCENT && l.right.w * 100 >= w * CompanionViewLayout.WING_MIN_PERCENT)
        assertTrue(at, l.left.x == 0 && l.left.x + l.left.w == l.game.x && l.right.x == l.game.x + l.game.w)
        assertTrue(at, l.right.x + l.right.w == w && l.left.h == h && l.right.h == h)
        assertEquals(at, strips, l.top.h > 0)
        assertEquals(at, strips, l.bottom.h > 0)
        if (strips) assertTrue(at, l.top.y + l.top.h == l.game.y && l.bottom.y == l.game.y + l.game.h && l.bottom.y + l.bottom.h == h)
        assertTrue(at, !l.expand && !l.dim && l.companion.w == 0)
        // One scale up wouldn't leave the wings their share.
        assertTrue(at, 240 * (scale + 1) > w - 2 * ((w * CompanionViewLayout.WING_MIN_PERCENT + 99) / 100) || 160 * (scale + 1) > h)
        // Walking, the same view gives the game the whole screen.
        s = s.copy(battle = false)
        l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
        assertTrue(at, l.expand && l.hud && l.left.w == 0 && l.right.w == 0 && centred(l.game, w, h))
        assertEquals(at, CompanionViewLayout.fitScale(w, h, 240, 160), l.scale)
    }

    private fun everyView(w: Int, h: Int) {
        for (v in CompanionView.entries) for (bits in 0 until 8) {
            val s = gba(w, h).copy(companionOpen = bits and 1 != 0, battle = bits and 2 != 0, panelLocked = bits and 4 != 0)
            val l = CompanionViewLayout.layout(v, s)
            val at = "$v ${w}x$h bits=$bits"
            assertTrue(at, l.scale >= 1 && l.game.w == 240 * l.scale && l.game.h == 160 * l.scale)
            assertTrue(at, inside(l.game, w, h) && inside(l.left, w, h) && inside(l.right, w, h))
            assertTrue(at, inside(l.top, w, h) && inside(l.bottom, w, h) && inside(l.companion, w, h))
            val lockedPanel = v == CompanionView.SIDE_PANEL && s.panelLocked
            if (lockedPanel) {
                assertTrue(at, l.game.x + l.game.w <= w / 2 && centred(l.game, w / 2, h))
                assertTrue(at, l.companion.x == w / 2 && l.companion.w == w - w / 2 && !l.expand)
            } else {
                assertTrue(at, centred(l.game, w, h))
            }
            // A companion opened over the game: a window over the dim, a sheet, a panel or the wings around it.
            if (s.companionOpen && !lockedPanel) assertTrue(at, l.companion.w > 0 || (v == CompanionView.STEP_BACK && l.left.w > 0))
            if (!s.companionOpen && !lockedPanel) assertTrue(at, l.companion.w == 0 && !l.dim)
            // Panels never cover the game.
            assertTrue(at, l.left.w == 0 || l.left.x + l.left.w <= l.game.x)
            assertTrue(at, l.right.w == 0 || l.right.x >= l.game.x + l.game.w)
            // The open companion always has somewhere to go.
            if (s.companionOpen) assertFalse(at, l.companionPlace.empty)
        }
    }

    private fun windowAndDrawer(w: Int, h: Int) {
        val s = gba(w, h).copy(companionOpen = true)
        var l = CompanionViewLayout.layout(CompanionView.WINDOW, s)
        assertTrue(l.dim && centred(l.companion, w, h) && l.companion.w * 3 == l.companion.h * 4)
        assertTrue(l.companion.w * 100 <= w * 90 && l.companion.h * 100 <= h * 84 + 100)
        l = CompanionViewLayout.layout(CompanionView.GLASS_DRAWER, s)
        assertTrue(l.companionGlass && l.companion.w == w && l.companion.y + l.companion.h == h)
        assertEquals(h * CompanionViewLayout.DRAWER_PERCENT / 100, l.companion.h)
        l = CompanionViewLayout.layout(CompanionView.STEP_BACK, s)
        assertTrue(l.scale == CompanionViewLayout.fitScale(w, h, 240, 160) - 2 && l.left.w > 0 && l.right.w > 0 && !l.expand)
        assertEquals(l.right, l.companionPlace)
    }

    @Test
    fun `full screen keeps the game still and puts the cards away`() {
        val sizes = listOf(1920 to 1080, 1280 to 720, 1920 to 1200, 1280 to 800, 2560 to 1600)
        val frames = listOf(240 to 160, 160 to 144)
        for ((w, h) in sizes) for ((fw, fh) in frames) {
            var s = ViewState(w, h, fw, fh)
            val walk = CompanionViewLayout.layout(CompanionView.FULL_SCREEN, s)
            s = s.copy(battle = true)
            var fight = CompanionViewLayout.layout(CompanionView.FULL_SCREEN, s)
            assertTrue(!walk.cards && fight.cards)
            assertEquals(walk.game, fight.game)
            assertFalse(fight.hasWings)
            fight = CompanionViewLayout.layout(CompanionView.FULL_SCREEN, s.copy(cardsHidden = true))
            assertFalse(fight.cards)
            fight = CompanionViewLayout.layout(CompanionView.FULL_SCREEN, s.copy(companionOpen = true))
            assertTrue(!fight.cards && fight.companion.w > 0 && fight.dim)
        }
    }

    @Test
    fun `wing room and stretch`() {
        // BALANCED keeps GBA 6x with 240 px wings on 1080p and 1200p, WINGS FIRST gives the wings 320+.
        for ((w, h, scale) in listOf(Triple(1920, 1080, 6), Triple(1920, 1200, 6), Triple(2560, 1600, 8))) {
            var s = gba(w, h).copy(battle = true, wingRoom = WingRoom.BALANCED)
            var l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
            assertTrue(l.scale == scale && l.left.w >= w / 8 && l.right.w >= w / 8)
            s = s.copy(wingRoom = WingRoom.WINGS_FIRST)
            l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
            assertTrue(l.left.w * 6 >= w && l.right.w * 6 >= w && l.scale < scale)
            // STRETCH: never more than STRETCH_PERCENT past the game's shape, and inside the room.
            s = s.copy(stretch = true)
            l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
            assertTrue(l.game.w * 100 <= 240 * l.scale * (100 + CompanionViewLayout.STRETCH_PERCENT))
            assertTrue(l.game.h * 100 <= 160 * l.scale * (100 + CompanionViewLayout.STRETCH_PERCENT))
            assertTrue(l.game.h <= h && centred(l.game, w, h))
        }
        // AUTO: WINGS FIRST only when the game still fills 80% of the height.
        assertEquals(WingRoom.BALANCED, CompanionViewLayout.wingRoomPick(WingRoom.AUTO, 1920, 1080, 240, 160)) // 5x: 74%
        assertEquals(WingRoom.WINGS_FIRST, CompanionViewLayout.wingRoomPick(WingRoom.AUTO, 1920, 1080, 160, 144)) // 7x: 93%
        assertEquals(WingRoom.GAME_FIRST, CompanionViewLayout.wingRoomPick(WingRoom.GAME_FIRST, 1920, 1080, 160, 144))
        assertEquals(WingRoom.AUTO, WingRoom.of(9))
    }

    @Test
    fun `battle wings on the handhelds`() {
        battleWings(1920, 1080, 6, true) // ROG Ally, RP6: 1440x960, 60 rows over and under
        battleWings(1280, 720, 4, false) // 960x640, 40 rows: too little for a bar
        battleWings(1920, 1200, 6, true) // 120 rows each side
        battleWings(2560, 1600, 8, true) // 1920x1280
        battleWings(1280, 800, 4, true) // 960x640
        battleWings(2560, 1440, 8, true) // 1440p: 1920x1280, 80 rows each side
        battleWings(3840, 2160, 12, true) // 4K: 2880x1920
    }

    @Test
    fun `every view on six screens`() {
        for ((w, h) in listOf(1920 to 1080, 1920 to 1200, 2560 to 1600, 1280 to 800, 2560 to 1440, 3840 to 2160)) {
            everyView(w, h)
            windowAndDrawer(w, h)
        }
    }

    @Test
    fun animation() {
        val a = ViewRect(0, 0, 1920, 1080)
        val b = ViewRect(240, 60, 1440, 960)
        var r = CompanionViewLayout.lerp(a, b, 0)
        assertTrue(r.x == a.x && r.w == a.w)
        assertEquals(b, CompanionViewLayout.lerp(a, b, 1000))
        r = CompanionViewLayout.lerp(a, b, 500)
        assertEquals((a.w + b.w) / 2, r.w)
        // Eased: a quarter of the time is less than a quarter of the way.
        r = CompanionViewLayout.lerp(a, b, 250)
        assertTrue(r.x - a.x < (b.x - a.x) / 4)
        // A panel appearing grows from its own middle.
        val panel = ViewRect(0, 0, 240, 1080)
        r = CompanionViewLayout.lerp(ViewRect.NONE, panel, 0)
        assertTrue(r.w == 0 && r.x == 120)
        r = CompanionViewLayout.lerp(ViewRect.NONE, panel, 1000)
        assertTrue(r.w == 240 && r.x == 0)
        assertEquals(400, CompanionViewLayout.ANIMATION_MS)
    }

    @Test
    fun scales() {
        assertEquals(1, CompanionViewLayout.fitScale(10, 10, 240, 160))
        assertEquals(13, CompanionViewLayout.fitScale(3840, 2160, 240, 160))
        assertEquals(15, CompanionViewLayout.fitScale(3840, 2160, 160, 144))
    }

    @Test
    fun `ids stay the desktop's, the old switches move over`() {
        assertEquals(listOf(0, 1, 2, 3, 4, 5, 6), CompanionView.entries.map { it.id })
        assertEquals(CompanionView.WINDOW, CompanionView.fromLegacy(window = true, fullScreen = false))
        assertEquals(CompanionView.SIDE_PANEL, CompanionView.fromLegacy(window = false, fullScreen = false))
        assertEquals(CompanionView.FULL_SCREEN, CompanionView.fromLegacy(window = true, fullScreen = true))
        assertEquals(CompanionView.WINDOW, CompanionView.of(42))
        // The hotkey walks every view and comes back round.
        var v = CompanionView.BATTLE_WINGS
        val seen = mutableSetOf<CompanionView>()
        repeat(CompanionView.entries.size) { seen += v; v = v.next() }
        assertEquals(CompanionView.entries.toSet(), seen)
        assertEquals(CompanionView.BATTLE_WINGS, v)
    }

    /** The FIELD HUD never shows with wings up (WINGS showed the party twice: in its wing and over the game). */
    @Test fun noHudWithTheWingsUp() {
        for ((w, h) in listOf(1920 to 1080, 1280 to 720, 2400 to 1080)) for (v in CompanionView.entries) for (bits in 0 until 4) {
            val s = gba(w, h).copy(companionOpen = bits and 1 != 0, battle = bits and 2 != 0)
            val l = CompanionViewLayout.layout(v, s)
            // What CompanionWings keeps: only a layout with wings (null leaves the game, and the HUD, alone).
            val kept = l.takeIf { it.hasWings }
            val at = "$v ${w}x$h bits=$bits"
            if (kept != null) assertFalse(at, CompanionViewLayout.hudAllowed(kept))
            else assertTrue(at, CompanionViewLayout.hudAllowed(kept))
        }
        val s = gba(1920, 1080)
        assertFalse(CompanionViewLayout.hudAllowed(CompanionViewLayout.layout(CompanionView.WINGS, s)))
        assertFalse(CompanionViewLayout.hudAllowed(CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s.copy(battle = true))))
        assertFalse(CompanionViewLayout.hudAllowed(CompanionViewLayout.layout(CompanionView.STEP_BACK, s.copy(companionOpen = true))))
        assertTrue(CompanionViewLayout.hudAllowed(CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)))
        assertTrue(CompanionViewLayout.hudAllowed(CompanionViewLayout.layout(CompanionView.STEP_BACK, s)))
        assertTrue(CompanionViewLayout.hudAllowed(null))
    }

    /** BATTLE WINGS on 16:10 tablets held sideways (with and without the system bars), every WING ROOM, STRETCH or not:
     * walking, the game alone; in a battle, wings of at least 12% each side of a smaller, still whole-number game. */
    @Test
    fun `battle wings on sixteen by ten tablets`() {
        for ((w, h) in listOf(1920 to 1200, 2560 to 1600, 2560 to 1504, 2944 to 1840, 3040 to 1904, 3000 to 1876)) {
            for (room in WingRoom.entries) for (stretch in listOf(false, true)) {
                val at = "${w}x$h $room stretch=$stretch"
                val s = gba(w, h).copy(wingRoom = room, stretch = stretch)
                val walking = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
                assertFalse(at, walking.hasWings)
                assertTrue(at, walking.hud)
                val l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s.copy(battle = true))
                assertTrue(at, l.hasWings)
                assertFalse(at, l.hud)
                assertTrue(at, l.left.w * 100 >= w * CompanionViewLayout.WING_MIN_PERCENT && l.right.w * 100 >= w * CompanionViewLayout.WING_MIN_PERCENT)
                assertTrue(at, l.left.h == h && l.right.h == h && inside(l.left, w, h) && inside(l.right, w, h) && inside(l.game, w, h))
                assertTrue(at, l.scale >= 1 && l.scale < walking.scale)
                if (!stretch) assertTrue(at, l.game.w == 240 * l.scale && l.game.h == 160 * l.scale && centred(l.game, w, h))
                // The same wings as WINGS has all the time.
                assertEquals(at, CompanionViewLayout.layout(CompanionView.WINGS, s.copy(battle = true)), l)
                // A battle's wings ease in from the game alone, and back.
                assertEquals(at, walking to l, CompanionViewLayout.easeBetween(walking, l))
                assertEquals(at, l to walking, CompanionViewLayout.easeBetween(l, walking))
            }
        }
    }

    @Test
    fun `nothing to ease without wings or with them off`() {
        val s = gba(2560, 1600)
        val walking = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
        val battle = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s.copy(battle = true))
        assertEquals(null, CompanionViewLayout.easeBetween(walking, walking))
        assertEquals(null, CompanionViewLayout.easeBetween(battle, battle))
        assertEquals(null, CompanionViewLayout.easeBetween(walking, CompanionViewLayout.layout(CompanionView.WINDOW, s)))
        assertEquals(null, CompanionViewLayout.easeBetween(null, battle))
        assertEquals(null, CompanionViewLayout.easeBetween(battle, null))
    }
}
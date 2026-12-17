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

    /** Every view with every COMPANION OPENS AS, open or not, in a battle or not, locked or not, GLASS or not. */
    private fun everyView(w: Int, h: Int) {
        for (v in CompanionView.entries) for (o in OpensAs.entries) for (bits in 0 until 16) {
            val s = gba(w, h).copy(
                opensAs = o, companionOpen = bits and 1 != 0, battle = bits and 2 != 0, panelLocked = bits and 4 != 0,
                panelGlass = bits and 8 != 0,
            )
            val l = CompanionViewLayout.layout(v, s)
            val at = "$v $o ${w}x$h bits=$bits"
            assertTrue(at, l.scale >= 1 && l.game.w == 240 * l.scale && l.game.h == 160 * l.scale)
            assertTrue(at, inside(l.game, w, h) && inside(l.left, w, h) && inside(l.right, w, h))
            assertTrue(at, inside(l.top, w, h) && inside(l.bottom, w, h) && inside(l.companion, w, h))
            val shown = s.companionOpen || (o.side && s.panelLocked)
            assertEquals(at, o == OpensAs.SECOND_SCREEN, l.companionSecond)
            when {
                !shown -> assertTrue(at, l.companion.w == 0 && !l.dim)
                o.side -> {
                    val pw = CompanionViewLayout.panelWidth(w, h)
                    assertTrue(at, l.companion.w == pw && l.companion.h == h && l.companionSlides && !l.dim)
                    assertEquals(at, if (o == OpensAs.SIDE_LEFT) 0 else w - pw, l.companion.x)
                    assertEquals(at, if (o == OpensAs.SIDE_LEFT) ViewFrom.LEFT else ViewFrom.RIGHT, l.companionFrom)
                    assertEquals(at, s.panelGlass, l.companionGlass)
                    if (!s.panelGlass) {
                        // Nothing covers the game: it sits in what the panel leaves, centred there, at the biggest whole size.
                        if (o == OpensAs.SIDE_RIGHT) assertTrue(at, l.game.right <= l.companion.x && centred(l.game, w - pw, h))
                        else assertTrue(at, l.game.x >= pw && centred(l.game.copy(x = l.game.x - pw), w - pw, h))
                        assertTrue(at, l.scale == CompanionViewLayout.fitScale(w - pw, h, 240, 160) && !l.hasWings && !l.cards)
                    }
                }
                o == OpensAs.OVERLAY -> assertTrue(at, l.dim && centred(l.companion, w, h) && l.companion.w * 3 == l.companion.h * 4 && !l.cards)
                o == OpensAs.FULL_SCREEN -> assertTrue(at, l.companion == ViewRect(0, 0, w, h) && !l.cards)
                // SECOND SCREEN: the game stays as it was, not dimmed.
                else -> assertTrue(at, l.companion.w == 0 && !l.dim && !l.cards)
            }
            if (!(shown && o.side && !s.panelGlass)) assertTrue(at, centred(l.game, w, h))
            // Panels never cover the game.
            assertTrue(at, l.left.w == 0 || l.left.x + l.left.w <= l.game.x)
            assertTrue(at, l.right.w == 0 || l.right.x >= l.game.x + l.game.w)
        }
    }

    /** COMPANION OPENS AS per screen: the side panel's share and the game's scale beside it, GBA and Game Boy; the
     * window; the moved-away views laid out as GAME ONLY. */
    private fun opensAs(w: Int, h: Int, panelPercent: Int, gbaScale: Int, gbScale: Int) {
        val at = "${w}x$h"
        val s = gba(w, h).copy(companionOpen = true, opensAs = OpensAs.SIDE_RIGHT)
        var l = CompanionViewLayout.layout(CompanionView.WINDOW, s)
        assertEquals(at, w * panelPercent / 100, CompanionViewLayout.panelWidth(w, h))
        assertEquals(at, gbaScale, l.scale)
        l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s.copy(frameW = 160, frameH = 144))
        assertTrue(at, l.scale == gbScale && l.game.right <= l.companion.x)
        l = CompanionViewLayout.layout(CompanionView.WINDOW, s.copy(opensAs = OpensAs.OVERLAY))
        assertTrue(at, l.companion.w * 100 <= w * 90 && l.companion.h * 100 <= h * 84 + 100)
        val plain = CompanionViewLayout.layout(CompanionView.WINDOW, s)
        for (v in listOf(CompanionView.SIDE_PANEL, CompanionView.GLASS_DRAWER, CompanionView.STEP_BACK)) {
            assertEquals("$at $v", plain, CompanionViewLayout.layout(v, s))
            assertEquals("$at $v closed", CompanionViewLayout.layout(CompanionView.WINDOW, gba(w, h)), CompanionViewLayout.layout(v, gba(w, h)))
        }
    }

    /** Held upright the companion sits under the game, whatever COMPANION OPENS AS says (but SECOND SCREEN). */
    private fun upright(w: Int, h: Int, scale: Int) {
        for (o in OpensAs.entries) {
            val at = "$o ${w}x$h"
            val s = gba(w, h).copy(opensAs = o, companionOpen = true)
            var l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)
            if (o == OpensAs.SECOND_SCREEN) {
                assertTrue(at, l.companionSecond && l.companion.w == 0)
                continue
            }
            assertTrue(at, l.scale == scale && l.game.y == 0 && centred(l.game.copy(y = 0, h = h), w, h))
            assertEquals(at, ViewRect(0, l.game.h, w, h - l.game.h), l.companion)
            assertTrue(at, l.companionFrom == ViewFrom.BOTTOM && !l.dim)
            l = CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s.copy(companionOpen = false))
            assertTrue(at, l.companion.w == 0 && !l.hasWings)
        }
    }

    @Test
    fun `companion opens as on each screen`() {
        // 16:9 and wider keep 42%, narrower screens 46%; the game at the largest whole size beside the panel.
        opensAs(1920, 1080, 42, 4, 6) // 16:9
        opensAs(1920, 1200, 46, 4, 6) // 16:10
        opensAs(2400, 1080, 42, 5, 7) // a phone held sideways
        opensAs(2560, 1600, 46, 5, 8) // a tablet
        opensAs(1280, 800, 46, 2, 4) // the Deck
        upright(1080, 2400, 4)
        upright(1600, 2560, 6)
    }

    @Test
    fun `the old views move to companion opens as once`() {
        assertEquals(OpensAs.Moved(CompanionView.WINDOW, OpensAs.OVERLAY, false), OpensAs.move(CompanionView.WINDOW))
        assertEquals(OpensAs.Moved(CompanionView.WINDOW, OpensAs.SIDE_RIGHT, false), OpensAs.move(CompanionView.SIDE_PANEL))
        assertEquals(OpensAs.Moved(CompanionView.WINDOW, OpensAs.SIDE_RIGHT, false), OpensAs.move(CompanionView.STEP_BACK))
        assertEquals(OpensAs.Moved(CompanionView.WINDOW, OpensAs.SIDE_RIGHT, true), OpensAs.move(CompanionView.GLASS_DRAWER))
        for (v in listOf(CompanionView.BATTLE_WINGS, CompanionView.WINGS, CompanionView.FULL_SCREEN)) {
            assertEquals(OpensAs.Moved(v, null, false), OpensAs.move(v))
        }
        // The AUTO layout's ids are these; UNDER THE GAME (upright) is a side panel sideways.
        for (a in AutoOpensAs.entries) assertEquals(a.toString(), if (a == AutoOpensAs.UNDER_GAME) OpensAs.SIDE_RIGHT else OpensAs.of(a.id), OpensAs.fromAuto(a))
        assertEquals(listOf(0, 1, 2, 3, 4), OpensAs.entries.map { it.id })
        assertEquals(OpensAs.entries.map { it.label }, AutoOpensAs.entries.take(5).map { it.word })
        assertEquals(null, OpensAs.of(OpensAs.AUTO))
    }

    @Test
    fun `the words match the desktop's`() {
        val dir = listOf(java.io.File("../3ds/core"), java.io.File("3ds/core")).first { it.isDirectory }
        val c = java.io.File(dir, "pd_ui_settings.c").readText()
        assertTrue(c.contains(OpensAs.entries.joinToString(", ") { "\"${it.label}\"" }))
        assertTrue(c.contains("\"${CompanionView.WINDOW.label}\""))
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
            fight = CompanionViewLayout.layout(CompanionView.FULL_SCREEN, s.copy(companionOpen = true, opensAs = OpensAs.SIDE_RIGHT))
            assertTrue(!fight.cards && fight.companion.w > 0 && !fight.dim)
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
    fun `every view on seven screens`() {
        for ((w, h) in listOf(1920 to 1080, 1920 to 1200, 2400 to 1080, 2560 to 1600, 1280 to 800, 2560 to 1440, 3840 to 2160)) {
            everyView(w, h)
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
        // The hotkey walks the listed views (the desktop's pd_views_listed) and comes back round.
        assertEquals(listOf(CompanionView.BATTLE_WINGS, CompanionView.WINDOW, CompanionView.WINGS, CompanionView.FULL_SCREEN), CompanionView.LISTED)
        var v = CompanionView.BATTLE_WINGS
        val seen = mutableSetOf<CompanionView>()
        repeat(CompanionView.LISTED.size) { seen += v; v = v.next() }
        assertEquals(CompanionView.LISTED.toSet(), seen)
        assertEquals(CompanionView.BATTLE_WINGS, v)
        // A moved-away view steps to GAME ONLY.
        assertEquals(CompanionView.WINDOW, CompanionView.GLASS_DRAWER.next())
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
        assertTrue(CompanionViewLayout.hudAllowed(CompanionViewLayout.layout(CompanionView.BATTLE_WINGS, s)))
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

    /** OVERWORLD off a battle (the desktop's overworld() check): WINGS beside the game at a whole size, DETAILS the game
     * with the HUD, GAME ONLY with nothing; a battle keeps COMPANION VIEW's; held upright WINGS shows as DETAILS. */
    @Test
    fun `overworld decides off a battle`() {
        for ((w, h) in listOf(1920 to 1080, 1920 to 1200, 1280 to 800)) {
            val at = "${w}x$h"
            val s = gba(w, h)
            val wings = CompanionViewLayout.layout(CompanionView.SIDE_PANEL, s.copy(overworld = Overworld.WINGS))
            assertTrue(at, wings.hasWings)
            assertFalse(at, wings.hud)
            assertTrue(at, wings.game.w == 240 * wings.scale && wings.game.h == 160 * wings.scale && centred(wings.game, w, h))
            assertTrue(at, inside(wings.left, w, h) && inside(wings.right, w, h))
            assertEquals(at, CompanionViewLayout.layout(CompanionView.WINGS, s), wings)
            val details = CompanionViewLayout.layout(CompanionView.WINGS, s.copy(overworld = Overworld.DETAILS))
            assertFalse(at, details.hasWings)
            assertTrue(at, details.hud)
            val alone = CompanionViewLayout.layout(CompanionView.WINGS, s.copy(overworld = Overworld.GAME_ONLY))
            assertFalse(at, alone.hasWings)
            assertFalse(at, alone.hud)
            // A battle: COMPANION VIEW's look (SIDE PANEL: the game alone).
            val battle = CompanionViewLayout.layout(CompanionView.SIDE_PANEL, s.copy(overworld = Overworld.WINGS, battle = true))
            assertFalse(at, battle.hasWings)
            assertEquals(at, CompanionViewLayout.layout(CompanionView.SIDE_PANEL, s.copy(battle = true)), battle)
            // Held upright: no wings, the details over the game.
            val upright = CompanionViewLayout.layout(CompanionView.SIDE_PANEL, ViewState(h, w, 240, 160, overworld = Overworld.WINGS))
            assertFalse(at, upright.hasWings)
            assertTrue(at, upright.hud)
        }
    }
}

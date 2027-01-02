package com.pokedaisy.app.companion.ui

import androidx.compose.ui.geometry.Rect
import com.pokedaisy.app.companion.QuickAction
import com.pokedaisy.app.companion.quickShownFrom
import com.pokedaisy.app.companion.quickStored
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.atan2
import kotlin.math.cos
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToLong
import kotlin.math.sin

/**
 * The QUICK MENU's button, as the desktop's (linux/test_quick_menu.c): PRESS opens it for the D-pad + A and letting go
 * runs nothing; HOLD (QUICK MENU > OPEN) runs the aimed tile as it's let go, closes on a centred release and stays up on
 * a list. The left stick's angle to a tile on the RING for 4, 8 and 12 tiles, the same tile as the desktop's, and its
 * dead zone. Which actions show at first.
 */
class QuickMenuStateTest {
    private fun menu(ran: MutableList<QuickAction>) = QuickMenuState().apply {
        items = listOf(QuickAction.PC, QuickAction.BIKE, QuickAction.ROD)
        onRun = { ran += it }
    }

    @Test fun holdMoveRelease_runsNothing() {
        val ran = mutableListOf<QuickAction>()
        val m = menu(ran)
        m.trigger(true)
        m.key(MenuKey.RIGHT)
        m.trigger(false)
        assertEquals(emptyList<QuickAction>(), ran)
        assertTrue(m.open)
    }

    @Test fun tap_staysOpen_thenA() {
        val ran = mutableListOf<QuickAction>()
        val m = menu(ran)
        m.trigger(true)
        m.trigger(false)
        assertTrue(m.open)
        assertEquals(emptyList<QuickAction>(), ran)
        m.key(MenuKey.LEFT)
        m.key(MenuKey.A)
        assertEquals(listOf(QuickAction.ROD), ran)
        assertFalse(m.open)
    }

    @Test fun buttonAgainOrB_closes() {
        val m = menu(mutableListOf())
        m.trigger(true); m.trigger(false)
        m.trigger(true)
        assertFalse(m.open)
        m.trigger(false)
        m.trigger(true); m.trigger(false)
        m.key(MenuKey.B)
        assertFalse(m.open)
    }

    @Test fun dimmedTile_staysOpen() {
        val ran = mutableListOf<QuickAction>()
        val m = menu(ran)
        m.blocked = { if (it == QuickAction.PC) "Not during a battle" else null }
        m.trigger(true); m.trigger(false)
        m.key(MenuKey.A)
        assertTrue(m.open)
        assertEquals(emptyList<QuickAction>(), ran)
    }

    @Test fun ring_stickPointsAtATile_thenA() {
        val ran = mutableListOf<QuickAction>()
        val m = menu(ran)
        m.ring = true
        m.trigger(true)
        // Three tiles: PC at the top, BIKE lower right, ROD lower left.
        m.aim(-0.8f, 0.6f)
        assertEquals(2, m.index)
        m.trigger(false)
        assertEquals(emptyList<QuickAction>(), ran)
        m.key(MenuKey.A)
        assertEquals(listOf(QuickAction.ROD), ran)
    }

    @Test fun repel_oneKindUsedAtOnce_severalAsked() {
        val used = mutableListOf<Int>()
        val m = QuickMenuState().apply {
            items = listOf(QuickAction.REPEL)
            onRepel = { used += it }
        }
        m.repelKinds = listOf(84)
        m.trigger(true); m.trigger(false)
        m.key(MenuKey.A)
        assertEquals(listOf(84), used)
        assertFalse(m.open)
        m.repelKinds = listOf(86, 83, 84)
        m.trigger(true); m.trigger(false)
        m.key(MenuKey.A)
        assertTrue(m.open)
        assertEquals(listOf(86, 83, 84), m.repels)
        m.key(MenuKey.DOWN)
        m.key(MenuKey.A)
        assertEquals(listOf(84, 83), used)
        assertFalse(m.open)
    }

    // --- HOLD (QUICK MENU > OPEN), the desktop test's test_hold ---------------------------------------------------------

    private val four = listOf(QuickAction.PC, QuickAction.SAVE_STATE, QuickAction.FF, QuickAction.REWIND)

    private fun wheel(ran: MutableList<QuickAction>, hold: Boolean = true) = QuickMenuState().apply {
        items = four
        ring = true
        this.hold = hold
        onRun = { ran += it }
    }

    @Test fun hold_letGoWithoutAiming_closes() {
        val ran = mutableListOf<QuickAction>()
        val m = wheel(ran)
        m.trigger(true)
        assertTrue(m.open && m.held)
        m.trigger(false)
        assertFalse(m.open)
        assertEquals(emptyList<QuickAction>(), ran)
    }

    @Test fun hold_aimRightAndLetGo_runsIt() {
        val ran = mutableListOf<QuickAction>()
        var ticks = 0
        val m = wheel(ran).apply { onAimMove = { ticks++ } }
        m.trigger(true)
        assertTrue(m.aim(0.9f, 0f))
        assertEquals(1, m.index)
        assertTrue(m.aimed)
        m.aim(0.95f, 0.05f) // still that way: no change, no tick
        assertEquals(1, ticks)
        m.trigger(false)
        assertEquals(listOf(QuickAction.SAVE_STATE), ran)
        assertFalse(m.open)
    }

    @Test fun hold_stickBackInTheMiddle_closesWithNothingRun() {
        val ran = mutableListOf<QuickAction>()
        val m = wheel(ran)
        m.trigger(true)
        m.aim(0f, 0.9f)
        assertEquals(2, m.index)
        assertTrue(m.aimed)
        m.aim(0.1f, 0.1f)
        assertFalse(m.aimed)
        assertEquals(2, m.index)
        m.trigger(false)
        assertFalse(m.open)
        assertEquals(emptyList<QuickAction>(), ran)
    }

    @Test fun hold_dpadStepsAndAims_notWhileTheStickIsOut() {
        val ran = mutableListOf<QuickAction>()
        val m = wheel(ran)
        m.trigger(true)
        m.key(MenuKey.RIGHT)
        assertEquals(1, m.index)
        assertTrue(m.aimed)
        m.aim(-0.9f, 0f)
        assertEquals(3, m.index)
        m.key(MenuKey.LEFT) // the stick has it
        assertEquals(3, m.index)
        m.aim(0f, 0f)
        m.key(MenuKey.UP)
        assertEquals(2, m.index)
        assertTrue(m.aimed)
        m.trigger(false)
        assertEquals(listOf(QuickAction.FF), ran)
        assertFalse(m.open)
    }

    @Test fun hold_aListTileStaysUp_theButtonAgainCloses() {
        val used = mutableListOf<Int>()
        val m = QuickMenuState().apply {
            items = listOf(QuickAction.REPEL, QuickAction.PC, QuickAction.FF, QuickAction.WILD)
            ring = true
            hold = true
            repelKinds = listOf(86, 83)
            onRepel = { used += it }
        }
        m.trigger(true)
        m.aim(0f, -0.9f)
        assertEquals(0, m.index)
        m.trigger(false)
        assertTrue(m.open)
        assertEquals(listOf(86, 83), m.repels)
        m.trigger(false) // a stray release: nothing
        assertTrue(m.open)
        assertFalse(m.aim(0.9f, 0f)) // the list has the stick, not the ring
        assertEquals(0, m.index)
        m.trigger(true)
        assertFalse(m.open)
        assertEquals(emptyList<Int>(), used)
    }

    @Test fun hold_fly_staysOpenForItsList() {
        val ran = mutableListOf<QuickAction>()
        val m = QuickMenuState().apply {
            items = listOf(QuickAction.FLY, QuickAction.PC)
            ring = true
            hold = true
            onRun = { ran += it }
        }
        m.trigger(true)
        m.aim(0f, -1f)
        m.trigger(false)
        assertEquals(listOf(QuickAction.FLY), ran)
        assertTrue(m.open) // FLY's places come next (the activity's answer)
    }

    @Test fun hold_letGoOnADimmedTile_closesSayingWhy() {
        val ran = mutableListOf<QuickAction>()
        val why = mutableListOf<String>()
        val m = wheel(ran).apply {
            blocked = { if (it == QuickAction.REWIND) "REWIND is off" else null }
            onRefused = { why += it }
        }
        m.trigger(true)
        m.aim(-1f, 0f)
        assertEquals(3, m.index)
        m.trigger(false)
        assertFalse(m.open)
        assertEquals(emptyList<QuickAction>(), ran)
        assertEquals(listOf("REWIND is off"), why)
    }

    @Test fun hold_openedAnotherWay_letGoDoesNothing() {
        val m = wheel(mutableListOf(), hold = false)
        m.trigger(true) // PRESS opened it (a tip's TRY IT calls it the same way)
        m.hold = true
        m.trigger(false)
        assertTrue(m.open)
    }

    @Test fun press_letGoDoesNothing_theNextPressCloses() {
        val ran = mutableListOf<QuickAction>()
        val m = wheel(ran, hold = false)
        m.trigger(true)
        assertTrue(m.open && !m.held)
        m.aim(0.9f, 0f)
        m.trigger(false)
        assertTrue(m.open)
        assertEquals(1, m.index)
        m.trigger(true)
        assertFalse(m.open)
        assertEquals(emptyList<QuickAction>(), ran)
    }

    @Test fun grid_theStickDoesntAim() {
        val m = wheel(mutableListOf()).apply { ring = false }
        m.trigger(true)
        assertFalse(m.aim(0.9f, 0.9f))
        assertEquals(0, m.index)
        m.key(MenuKey.RIGHT)
        assertEquals(1, m.index)
    }

    /** HOLD on touch: the finger held on the QUICK MENU button slides onto a tile and lifts there. */
    @Test fun hold_touch_slideOntoATileAndLift() {
        val ran = mutableListOf<QuickAction>()
        val m = wheel(ran)
        fun boxes() {
            m.tileBounds[0] = Rect(100f, 0f, 200f, 80f)
            m.tileBounds[1] = Rect(220f, 100f, 320f, 180f)
            m.tileBounds[2] = Rect(100f, 200f, 200f, 280f)
            m.tileBounds[3] = Rect(-20f, 100f, 80f, 180f)
        }
        m.trigger(true)
        boxes()
        // Where it was pressed (the button, off the tiles): nothing aimed, so lifting there closes it.
        assertFalse(m.touchAt(400f, 400f))
        assertFalse(m.aimed)
        assertTrue(m.touchAt(250f, 150f))
        assertEquals(1, m.index)
        assertTrue(m.aimed)
        m.trigger(false)
        assertEquals(listOf(QuickAction.SAVE_STATE), ran)
        // Onto a tile and off it again: nothing runs.
        m.trigger(true)
        boxes()
        m.touchAt(150f, 240f)
        assertEquals(2, m.index)
        m.touchAt(150f, 140f) // the middle
        assertFalse(m.aimed)
        m.trigger(false)
        assertFalse(m.open)
        assertEquals(listOf(QuickAction.SAVE_STATE), ran)
    }

    // --- The ring's angle to a tile (ringAim, the desktop's quick_aim) ---------------------------------------------------

    /** The stick pushed [r] of the way out at [turn] (0..1 from straight up, clockwise). */
    private fun aimAt(turns: FloatArray, turn: Double, r: Float = 0.9f) =
        ringAim(turns, (r * sin(2 * PI * turn)).toFloat(), (-r * cos(2 * PI * turn)).toFloat())

    /** The app's ring of [n] tiles of [w] x [h] px, [gap] apart, on a screen of [limW] x [limH] px: each tile's turn. */
    private fun appTurns(n: Int, w: Float, h: Float, gap: Float, limW: Float, limH: Float) = ringPlaces(n, w, h, gap, limW, limH).turns

    /** The rings looked at: a phone sideways and upright and a 1920x1200 tablet (tiles of a 3x density). */
    private val screens = listOf(
        floatArrayOf(2200f, 1000f), // phone sideways (the HUD's view, 96%)
        floatArrayOf(1000f, 2200f), // upright
        floatArrayOf(1843f, 1152f), // 1920x1200 tablet
    )

    @Test fun ringAim_pointingAtATilesTurnPicksIt() {
        for (s in screens) for (n in listOf(4, 8, 12)) {
            val turns = appTurns(n, 130f, 120f, 30f, s[0], s[1])
            for (i in 0 until n) {
                assertEquals("${s.toList()} $n tiles: tile $i at its even turn", i, aimAt(turns, i / n.toDouble()))
                // Where the ring really put it, and a third of the way to each neighbour.
                val next = (turns[(i + 1) % n] - turns[i]).let { if (it < 0) it + 1 else it }
                val prev = (turns[i] - turns[(i + n - 1) % n]).let { if (it < 0) it + 1 else it }
                assertEquals(i, aimAt(turns, turns[i].toDouble(), 0.8f))
                assertEquals(i, aimAt(turns, turns[i] + next / 3.0, 1f))
                assertEquals(i, aimAt(turns, turns[i] - prev / 3.0 + 1, 1f))
            }
        }
    }

    @Test fun ringAim_fourWaysAndTheDiagonals() {
        val four = appTurns(4, 130f, 120f, 30f, 2200f, 1000f)
        assertEquals(0, ringAim(four, 0f, -1f))
        assertEquals(1, ringAim(four, 1f, 0f))
        assertEquals(2, ringAim(four, 0f, 1f))
        assertEquals(3, ringAim(four, -1f, 0f))
        val eight = appTurns(8, 130f, 120f, 30f, 2200f, 1000f)
        assertEquals(1, ringAim(eight, 0.7f, -0.7f))
        assertEquals(3, ringAim(eight, 0.7f, 0.7f))
        assertEquals(5, ringAim(eight, -0.7f, 0.7f))
        assertEquals(7, ringAim(eight, -0.7f, -0.7f))
    }

    @Test fun ringAim_deadZoneIsHalfTheThrow() {
        val turns = appTurns(4, 130f, 120f, 30f, 2200f, 1000f)
        assertEquals(-1, ringAim(turns, 0f, 0f))
        assertEquals(-1, ringAim(turns, 0.3f, 0.3f)) // 0.42 out
        assertEquals(-1, ringAim(turns, 0f, 0.49f))
        assertEquals(2, ringAim(turns, 0f, 0.51f))
        assertTrue(ringAim(turns, -0.36f, -0.36f) in setOf(0, 3)) // 0.51 out
        assertEquals(-1, ringAim(FloatArray(0), 1f, 0f)) // no tiles
    }

    /** On the desktop's own ring, the app's maths gives quick_aim's answer (ported below) at every angle and throw. */
    @Test fun ringAim_isTheDesktopsQuickAim() {
        for ((w, h) in DESKTOP) for (n in 1..17) {
            val turns = desktopTurns(n, w, h)
            // Off the exact half-way angles, where a tie falls to rounding.
            for (k in 0 until 124) for (r in listOf(0.3f, 0.49f, 0.51f, 0.8f, 1f)) {
                val deg = k * 2.9 + 0.37
                val x = (r * sin(deg * PI / 180)).toFloat()
                val y = (-r * cos(deg * PI / 180)).toFloat()
                assertEquals("$w x $h, $n tiles, $deg degrees, $r out", desktopAim(n, x, y, w, h), ringAim(turns, x, y))
            }
        }
    }

    /**
     * The same stick picks the same tile as on the desktop: its ring (linux/quick_menu.c's ring_place, ported below) on
     * its canvases and the app's on a phone and a tablet: four and eight tiles anywhere in the middle half of their share,
     * twelve at their even turn (an oval spreads twelve by room, up to 0.43 of a share off it on the desktop, by its
     * canvas, so near the edges the canvas decides, on either).
     */
    @Test fun ringAim_sameTileAsTheDesktop() {
        for (n in listOf(4, 8, 12)) {
            val rings = DESKTOP.map { (w, h) -> desktopTurns(n, w, h) } + screens.map { appTurns(n, 130f, 120f, 30f, it[0], it[1]) }
            for (i in 0 until n) for (part in if (n < 12) listOf(-0.25, 0.0, 0.25) else listOf(0.0)) {
                val turn = (i + part) / n + 1
                val picks = rings.map { aimAt(it, turn % 1.0) }
                assertEquals("$n tiles, tile $i ${part}: $picks", List(rings.size) { i }, picks)
            }
        }
    }

    /** Every action on, a phone upright: the ring is as wide as the screen and taller, its tiles apart and on it. */
    @Test fun ring_everyTileUpright_staysOnTheScreen() {
        val n = QuickAction.entries.size
        val p = ringPlaces(n, 130f, 120f, 30f, 1000f, 2200f)
        for (i in 0 until n) {
            assertTrue("tile $i across", abs(p.x[i]) + 65f <= 501f)
            assertTrue("tile $i down", abs(p.y[i]) + 60f <= 1101f)
            val j = (i + 1) % n
            assertTrue("tiles $i and $j apart", max(abs(p.x[j] - p.x[i]) - 130f, abs(p.y[j] - p.y[i]) - 120f) >= 29f)
        }
        // Sideways it stays a wide oval, as before.
        val wide = ringPlaces(n, 130f, 120f, 30f, 2200f, 1000f)
        assertTrue(wide.rx > wide.ry)
    }

    // --- What shows at first (the desktop's PD_QUICK_HIDDEN_DEFAULT) -----------------------------------------------------

    @Test fun defaults_theNewOnesStartOffButRewind() {
        val shown = quickShownFrom(null, null)
        assertEquals(QuickAction.DEFAULTS, shown)
        for (a in QuickAction.entries) {
            val on = a !in setOf(QuickAction.SLOW, QuickAction.SCREENSHOT, QuickAction.PARTY, QuickAction.BAG, QuickAction.MAP, QuickAction.GUIDE)
            assertEquals(a.name, on, a in shown)
        }
        // A player who switched PC off before these came keeps it off, and the new ones still start off.
        val old = quickShownFrom("PC", null)
        assertFalse(QuickAction.PC in old)
        assertTrue(QuickAction.REWIND in old)
        assertFalse(QuickAction.SLOW in old)
        // Kept and read back.
        val picked = QuickAction.DEFAULTS - QuickAction.FLY + QuickAction.GUIDE + QuickAction.SLOW
        val (hidden, on) = quickStored(picked)
        assertEquals(picked, quickShownFrom(hidden, on))
        assertEquals(emptySet<QuickAction>(), quickStored(emptySet()).let { quickShownFrom(it.first, it.second) })
    }

    @Test fun order_asTheDesktopsRing() {
        // PD_QUICK_ORDER (the desktop's), with the app's own FLASH and ROD where they were.
        assertEquals(
            listOf("PC", "HEAL", "FLY", "FLASH", "REPEL", "BIKE", "ROD", "WILD", "SAVE_STATE", "LOAD_STATE", "REWIND", "FF", "SLOW",
                "MUTE", "SCREENSHOT", "COMPANION", "PARTY", "BAG", "MAP", "GUIDE"),
            QuickAction.entries.map { it.name },
        )
    }

    private companion object {
        /** The desktop test's canvases. */
        val DESKTOP = listOf(512 to 384, 300 to 300, 426 to 240)

        fun turnOf(x: Double, y: Double): Double = (atan2(x, -y) / (2 * PI)).let { if (it < 0) it + 1 else it }

        /** linux/quick_menu.c's quick_aim, as it is. */
        fun desktopAim(n: Int, x: Float, y: Float, w: Int, h: Int): Int {
            if (n <= 0 || x * x + y * y < 0.5f * 0.5f) return -1
            val want = turnOf(x.toDouble(), y.toDouble())
            var best = 2.0
            var pick = 0
            val places = desktopPlaces(n, w, h)
            for (i in 0 until n) {
                val (tx, ty) = places[i]
                var apart = abs(turnOf(tx + TILE_W / 2.0 - w / 2.0, ty + TILE_H / 2.0 - h / 2.0) - want)
                if (apart > 0.5) apart = 1 - apart
                if (apart < best) { best = apart; pick = i }
            }
            return pick
        }

        // linux/quick_menu.c's ring: tiles of TILE_W x TILE_H round an ellipse, equal angles, or spread by room when
        // neighbours would overlap, the ellipse opened out until they don't.
        const val TILE_W = 74
        const val TILE_H = 42
        const val RING_GAP = 4

        fun angles(n: Int, rx: Double, ry: Double, spread: Boolean): DoubleArray {
            if (!spread) return DoubleArray(n) { -PI / 2 + 2 * PI * it / n }
            val steps = 720
            val along = DoubleArray(steps + 1)
            for (j in 0 until steps) {
                val a = -PI / 2 + 2 * PI * j / steps
                val b = -PI / 2 + 2 * PI * (j + 1) / steps
                along[j + 1] = along[j] + max(abs(rx * (cos(b) - cos(a))) / (TILE_W + RING_GAP), abs(ry * (sin(b) - sin(a))) / (TILE_H + RING_GAP))
            }
            var j = 0
            return DoubleArray(n) { k ->
                val want = along[steps] * k / n
                while (j < steps - 1 && along[j + 1] < want) j++
                val part = if (along[j + 1] > along[j]) (want - along[j]) / (along[j + 1] - along[j]) else 0.0
                -PI / 2 + 2 * PI * (j + part) / steps
            }
        }

        fun clear(n: Int, rx: Double, ry: Double, turn: DoubleArray): Boolean = (0 until n).all { i ->
            val a = turn[i]
            val b = turn[(i + 1) % n]
            abs(rx * (cos(b) - cos(a))) >= TILE_W + RING_GAP || abs(ry * (sin(b) - sin(a))) >= TILE_H + RING_GAP
        }

        /** Each tile's turn from the top as the desktop places it on a [w] x [h] canvas (quick_aim's view of it). */
        fun desktopTurns(n: Int, w: Int, h: Int): FloatArray = desktopPlaces(n, w, h).map { (x, y) ->
            turnOf(x + TILE_W / 2.0 - w / 2.0, y + TILE_H / 2.0 - h / 2.0).toFloat()
        }.toFloatArray()

        /** Each tile's top left corner as ring_place puts it. */
        fun desktopPlaces(n: Int, w: Int, h: Int): List<Pair<Long, Long>> {
            val rxMax = (w - TILE_W) / 2.0 - 4
            val ryMax = (h - TILE_H) / 2.0 - 4
            var ry = min(ryMax, 90.0)
            var rx = min(rxMax, ry * 1.6)
            var turn = angles(n, rx, ry, false)
            if (n > 1 && !clear(n, rx, ry, turn)) {
                turn = angles(n, rx, ry, true)
                while (!clear(n, rx, ry, turn) && (ry < ryMax || rx < rxMax)) {
                    ry = min(ryMax, ry + 2)
                    rx = min(rxMax, max(rx, ry * 1.6))
                    if (ry >= ryMax) rx = min(rxMax, rx + 3)
                    turn = angles(n, rx, ry, true)
                }
            }
            return List(n) { i ->
                ((w / 2.0 + rx * cos(turn[i])).roundToLong() - TILE_W / 2) to ((h / 2.0 + ry * sin(turn[i])).roundToLong() - TILE_H / 2)
            }
        }
    }
}

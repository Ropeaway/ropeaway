package com.pokedaisy.app.n3ds

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import kotlin.math.abs

/** BATTLE BUTTON LOOK ([N3dsUsumLook]): the three looks' buttons where the desktop puts them (numbers printed by
 * test_usum_look.cpp at a 1600 x 960 top screen), their presses, and a move's name lifted from a drawn touch screen. */
class N3dsUsumLookTest {
    private val top = N3dsBox(160, 120, 1600, 960)

    private fun scene(name: String) = N3dsUsum.Scene(name.contains("Sun")).apply {
        when {
            name.startsWith("commands (second") -> { state = N3dsUsum.State.CMD; back = true; info.fill(true) }
            name.startsWith("commands") -> {
                state = N3dsUsum.State.CMD; bag = true; run = true; ball = true; weather = true; info[1] = true; info[2] = true
            }
            name == "Z-move" -> { state = N3dsUsum.State.ZMOVE; bars.fill(true); gold[1] = true; sel = 1 }
            name == "targets" -> state = N3dsUsum.State.TARGETS
            name == "yes / no" -> state = N3dsUsum.State.YESNO
            else -> {
                state = N3dsUsum.State.MOVES; bars.fill(true); sel = 1; big = name == "moves + Z-Power"
                if (name == "two moves") { bars[2] = false; bars[3] = false }
            }
        }
    }

    /** Each scene and look, then each button's x, y, w, h: the drawn ones first. */
    private val desktop = """
        commands, GAME ART: 1357.20,620.29,177.51,119.88 1357.20,751.70,182.12,193.65 1550.85,632.97,179.82,299.69 1371.03,956.87,345.80,99.13 1234.56,967.48,113.42,88.52 1472.01,547.90,143.85,60.86 1133.30,984.18,78.20,71.82 1133.30,893.21,78.20,71.82
        commands, REDRAWN: 1266.00,760.00,210.00,132.00 1240.00,910.00,210.00,132.00 1496.00,760.00,236.00,180.00 1470.00,958.00,262.00,84.00 1125.80,971.60,90.20,70.40 1427.20,681.20,124.80,52.80 1026.10,974.50,73.50,67.50 1026.10,871.00,73.50,67.50
        commands, LOW ROW: 912.00,956.00,220.00,86.00 1148.00,956.00,234.00,86.00 1398.00,956.00,160.00,86.00 1574.00,956.00,164.00,86.00 799.80,971.60,90.20,70.40 1262.20,879.20,124.80,52.80 700.10,974.50,73.50,67.50 700.10,871.00,73.50,67.50
        commands (Sun / Moon), GAME ART: 1357.20,554.59,182.12,184.43 1357.20,750.54,182.12,182.12 1550.85,551.13,179.82,384.99 1359.51,947.65,368.85,108.35 1223.03,967.48,113.42,88.52 1472.01,478.74,143.85,60.86 1121.77,984.18,78.20,71.82 1121.77,893.21,78.20,71.82
        commands (Sun / Moon), REDRAWN: 1266.00,760.00,210.00,132.00 1240.00,910.00,210.00,132.00 1496.00,760.00,236.00,180.00 1470.00,958.00,262.00,84.00 1125.80,971.60,90.20,70.40 1427.20,681.20,124.80,52.80 1026.10,974.50,73.50,67.50 1026.10,871.00,73.50,67.50
        commands (Sun / Moon), LOW ROW: 912.00,956.00,220.00,86.00 1148.00,956.00,234.00,86.00 1398.00,956.00,160.00,86.00 1574.00,956.00,164.00,86.00 799.80,971.60,90.20,70.40 1262.20,879.20,124.80,52.80 700.10,974.50,73.50,67.50 700.10,871.00,73.50,67.50
        commands (second turn), GAME ART: 1283.79,734.14,215.46,191.52 1515.21,734.14,215.46,191.52 1443.49,953.66,127.48,102.34 1173.66,984.18,78.20,71.82 1173.66,905.98,78.20,71.82 1173.66,815.00,78.20,71.82 1173.66,736.80,78.20,71.82
        commands (second turn), REDRAWN: 1266.00,808.00,210.00,132.00 1496.00,760.00,236.00,180.00 1470.00,958.00,262.00,84.00 1142.50,974.50,73.50,67.50 1142.50,885.00,73.50,67.50 1142.50,781.50,73.50,67.50 1142.50,692.00,73.50,67.50
        commands (second turn), LOW ROW: 912.00,956.00,220.00,86.00 1148.00,956.00,234.00,86.00 1574.00,956.00,164.00,86.00 816.50,974.50,73.50,67.50 816.50,885.00,73.50,67.50 816.50,781.50,73.50,67.50 816.50,692.00,73.50,67.50
        moves, GAME ART: 1349.87,527.98,390.13,119.70 1349.87,663.20,390.13,119.70 1349.87,798.42,390.13,119.70 1349.87,933.63,390.13,119.70 1225.10,970.25,103.48,83.08
        moves, REDRAWN: 1192.00,640.00,540.00,90.00 1192.00,746.00,540.00,90.00 1192.00,852.00,540.00,90.00 1192.00,958.00,540.00,90.00 1090.00,972.00,76.00,76.00
        moves, LOW ROW: 860.00,850.00,430.00,84.00 1306.00,850.00,430.00,84.00 860.00,952.00,430.00,84.00 1306.00,952.00,430.00,84.00 770.00,964.00,72.00,72.00
        moves + Z-Power, GAME ART: 1349.87,527.98,390.13,119.70 1349.87,663.20,390.13,119.70 1349.87,798.42,390.13,119.70 1349.87,933.63,390.13,119.70 1137.07,755.41,191.52,297.92 1012.30,970.25,103.48,83.08
        moves + Z-Power, REDRAWN: 1192.00,640.00,540.00,90.00 1192.00,746.00,540.00,90.00 1192.00,852.00,540.00,90.00 1192.00,958.00,540.00,90.00 1036.00,701.00,76.00,76.00 1010.50,797.00,157.50,245.00
        moves + Z-Power, LOW ROW: 860.00,850.00,430.00,84.00 1306.00,850.00,430.00,84.00 860.00,952.00,430.00,84.00 1306.00,952.00,430.00,84.00 770.00,964.00,72.00,72.00 755.28,798.88,90.72,141.12
        two moves, GAME ART: 1349.87,798.42,390.13,119.70 1349.87,933.63,390.13,119.70 1225.10,970.25,103.48,83.08
        two moves, REDRAWN: 1192.00,852.00,540.00,90.00 1192.00,958.00,540.00,90.00 1090.00,972.00,76.00,76.00
        two moves, LOW ROW: 860.00,952.00,430.00,84.00 1306.00,952.00,430.00,84.00 770.00,964.00,72.00,72.00
        Z-move, GAME ART: 1349.87,527.98,390.13,119.70 1148.15,665.42,591.85,117.48 1349.87,798.42,390.13,119.70 1349.87,933.63,390.13,119.70 1023.39,970.25,103.48,83.08
        Z-move, REDRAWN: 1349.87,527.98,390.13,119.70 1148.15,665.42,591.85,117.48 1349.87,798.42,390.13,119.70 1349.87,933.63,390.13,119.70 1023.39,970.25,103.48,83.08
        Z-move, LOW ROW: 1349.87,527.98,390.13,119.70 1148.15,665.42,591.85,117.48 1349.87,798.42,390.13,119.70 1349.87,933.63,390.13,119.70 1023.39,970.25,103.48,83.08
        targets, GAME ART: 1161.61,760.92,276.99,140.45 1456.34,760.92,276.99,140.45 1161.61,915.55,276.99,140.45 1456.34,915.55,276.99,140.45 1033.30,972.92,103.48,83.08
        targets, REDRAWN: 1161.61,760.92,276.99,140.45 1456.34,760.92,276.99,140.45 1161.61,915.55,276.99,140.45 1456.34,915.55,276.99,140.45 1033.30,972.92,103.48,83.08
        targets, LOW ROW: 1161.61,760.92,276.99,140.45 1456.34,760.92,276.99,140.45 1161.61,915.55,276.99,140.45 1456.34,915.55,276.99,140.45 1033.30,972.92,103.48,83.08
        yes / no, GAME ART: 1209.31,837.47,521.36,53.20 1202.21,768.31,528.45,54.97
        yes / no, REDRAWN: 1209.31,837.47,521.36,53.20 1202.21,768.31,528.45,54.97
        yes / no, LOW ROW: 1209.31,837.47,521.36,53.20 1202.21,768.31,528.45,54.97
    """.trimIndent()

    @Test fun sameAsDesktop() {
        var n = 0
        for (line in desktop.lines()) {
            val (head, nums) = line.split(": ")
            val name = head.substringBeforeLast(", ")
            val look = N3dsButtonLook.entries.first { it.label == head.substringAfterLast(", ") }
            val l = N3dsUsumLook.place(scene(name), top, look)
            val got = l.plates.map { floatArrayOf(it.x, it.y, it.w, it.h) } + l.art.map { floatArrayOf(it.x, it.y, it.w, it.h) }
            val want = nums.split(" ").map { b -> b.split(",").map { it.toFloat() } }
            assertEquals(head, want.size, got.size)
            for (i in want.indices) for (j in 0 until 4) assertTrue("$head $i.$j: ${want[i][j]} vs ${got[i][j]}", abs(want[i][j] - got[i][j]) < 0.03f)
            for (p in l.plates) {
                val t = N3dsUsumLook.tap(l, (p.x + p.w / 2).toInt(), (p.y + p.h / 2).toInt())
                assertNotNull(t)
                assertEquals(p.tx, t!!.x); assertEquals(p.ty, t.y); assertEquals(p.opensTouch, t.opensTouch)
            }
            assertNull(N3dsUsumLook.tap(l, top.x + 2, top.y + 2))
            val d = N3dsUsumLook.draw(l, List(4) { N3dsUsumLook.BarColors() }, BooleanArray(4) { true })
            assertEquals(4 * l.plates.count { it.kind == N3dsUsumLook.PlateKind.MOVE }, d.lifts.size)
            assertEquals(l.art.size, d.over.size)
            for ((i, s) in d.under.withIndex()) { assertTrue(s.clip < i); assertTrue(s.loops.all { it.size >= 4 && it.size % 2 == 0 }) }
            n++
        }
        assertEquals(27, n)
    }

    @Test fun setting() {
        assertEquals(N3dsButtonLook.REDRAWN, N3dsButtonLook.of(null))
        assertEquals(N3dsButtonLook.REDRAWN, N3dsButtonLook.of("gone"))
        assertEquals(N3dsButtonLook.ROW, N3dsButtonLook.of("ROW"))
        assertEquals(N3dsButtonLook.ART, N3dsButtonLook.ROW.next())
    }

    /** White strokes on a dark bar, without the "i" beside them; the effect in the tab's own colour (test_usum_look.cpp). */
    @Test fun lifts() {
        val px = IntArray(320 * 240) { 0x304050 }
        fun rect(x0: Int, y0: Int, x1: Int, y1: Int, c: Int) { for (y in y0 until y1) for (x in x0 until x1) px[y * 320 + x] = c }
        val f = N3dsUsum.Frame(px, 320, 240)
        val s = N3dsUsum.Scene().apply { state = N3dsUsum.State.MOVES; bars[0] = true }
        rect(145, 22, 164, 43, 0xFFFFFF)
        assertFalse(N3dsUsumLook.readable(f, s) || N3dsUsumLook.hasEffect(f, 0))
        for (i in 0 until 6) rect(170 + 9 * i, 32, 172 + 9 * i, 44, 0xFFFFFF)
        rect(262, 67, 266, 73, 0xFFE040)
        assertTrue(N3dsUsumLook.readable(f, s) && N3dsUsumLook.hasEffect(f, 0))
        val name = N3dsUsumLook.liftArt(f, N3dsUsumLook.Lift(N3dsUsumLook.LiftKind.NAME, 0, 164f, 29f, 136f, 20f, 0f, 0f, 0f, 0f), 680, 100)
        assertEquals(-1, name[45 * 680 + (171 - 164) * 5])
        assertEquals(0, name[45 * 680 + (175 - 164) * 5 + 2])
        val e = N3dsUsumLook.liftArt(f, N3dsUsumLook.Lift(N3dsUsumLook.LiftKind.EFFECT, 0, 242f, 64f, 77f, 12f, 0f, 0f, 0f, 0f), 385, 60)[30 * 385 + (264 - 242) * 5]
        assertTrue(e ushr 24 == 255 && e and 255 < 90 && (e shr 16 and 255) == 255)
        // Drawn again when a move's text changes, not when the arena behind it does.
        val was = N3dsUsumLook.key(f, s, top, N3dsButtonLook.REDRAWN)
        rect(20, 100, 40, 120, 0xFF0000)
        assertEquals(was, N3dsUsumLook.key(f, s, top, N3dsButtonLook.REDRAWN))
        rect(230, 34, 232, 44, 0xFFFFFF)
        assertTrue(was != N3dsUsumLook.key(f, s, top, N3dsButtonLook.REDRAWN))
    }

    /** Sun and Moon's names: dark letters on a light bar, lifted white, the plate darkened behind them. */
    @Test fun darkLetters() {
        val px = IntArray(320 * 240) { 0x203040 }
        fun rect(x0: Int, y0: Int, x1: Int, y1: Int, c: Int) { for (y in y0 until y1) for (x in x0 until x1) px[y * 320 + x] = c }
        val f = N3dsUsum.Frame(px, 320, 240)
        val s = N3dsUsum.Scene(true).apply { state = N3dsUsum.State.MOVES; bars[0] = true }
        val kind = N3dsUsumLook.LiftKind.NAME
        rect(160, 27, 320, 50, 0xC8C8C8)
        assertFalse(N3dsUsumLook.polarity(f, kind, 0).dark || N3dsUsumLook.readable(f, s))  // a blank light bar is no name
        for (i in 0 until 6) rect(170 + 9 * i, 32, 172 + 9 * i, 44, 0x202020)
        assertTrue(N3dsUsumLook.polarity(f, kind, 0).dark && N3dsUsumLook.readable(f, s))
        val name = N3dsUsumLook.liftArt(f, N3dsUsumLook.Lift(kind, 0, 164f, 29f, 136f, 20f, 0f, 0f, 0f, 0f), 680, 100)
        assertEquals(-1, name[45 * 680 + (171 - 164) * 5])
        assertEquals(0, name[45 * 680 + (175 - 164) * 5 + 2])
        assertEquals(0xFF646464.toInt(), N3dsUsumLook.barColors(f, 0).top)
        // its PP: white digits with a black edge on the bar's darker foot, still light letters
        rect(160, 50, 320, 66, 0x505050)
        for (i in 0 until 5) { rect(214 + 10 * i, 53, 220 + 10 * i, 63, 0); rect(215 + 10 * i, 54, 219 + 10 * i, 62, 0xFFFFFF) }
        assertFalse(N3dsUsumLook.polarity(f, N3dsUsumLook.LiftKind.PP, 0).dark)
    }

    /** The commands sliding in: drawn only once their parts have held still, the cursor moving at once. */
    @Test fun settles() {
        fun cmd(full: Boolean, cursor: Int = 0) = N3dsUsum.Scene().apply { state = N3dsUsum.State.CMD; bag = full; ball = full; run = full; sel = cursor }
        val moves = N3dsUsum.Scene().apply { state = N3dsUsum.State.MOVES }
        val st = N3dsUsumLook.Settle()
        assertEquals(N3dsUsum.State.MOVES, st.feed(moves, 0).state)
        assertFalse(st.feed(cmd(false), 80).battle)
        assertFalse(st.feed(cmd(false), 160).battle)
        assertFalse(st.feed(cmd(true), 240).battle)
        assertTrue(st.feed(cmd(true), 320).bag)
        assertEquals(2, st.feed(cmd(true, 2), 400).sel)
        val held = st.feed(cmd(false), 480)  // the last settled commands, until a change holds
        assertTrue(held.bag && held.sel == 2)
        assertFalse(st.feed(cmd(false), 480 + N3dsUsumLook.Settle.BARE).bag)
    }
}

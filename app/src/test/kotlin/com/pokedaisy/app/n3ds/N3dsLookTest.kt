package com.pokedaisy.app.n3ds

import com.pokedaisy.app.companion.GridStrength
import com.pokedaisy.app.companion.ScreenFilter
import com.pokedaisy.app.companion.Smoothing
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** SHADERS and the status bar on a 3DS game: the patterns laid over its screens, SMOOTHING as Azahar's texture filter,
 * and where they sit. */
class N3dsLookTest {
    @Test fun smoothingIsAzaharsTextureFilter() {
        // Settings::TextureFilter: NoFilter 0, ScaleForce 3, xBRZ 4, MMPX 5.
        assertEquals(0, N3dsLook.textureFilterFor(Smoothing.OFF))
        assertEquals(4, N3dsLook.textureFilterFor(Smoothing.XBRZ))
        assertEquals(5, N3dsLook.textureFilterFor(Smoothing.XBR))
        assertEquals(3, N3dsLook.textureFilterFor(Smoothing.SCALEFX))
    }

    @Test fun noneDrawsNothing() {
        for (g in GridStrength.entries) assertTrue(N3dsLook.patternFor(ScreenFilter.NONE, g).none)
        for (f in ScreenFilter.entries.filter { it != ScreenFilter.NONE }) assertFalse(f.name, N3dsLook.patternFor(f, GridStrength.MEDIUM).none)
    }

    @Test fun gridGrowsWithStrength() {
        for (f in listOf(ScreenFilter.LCD, ScreenFilter.LCD_PAPER)) {
            val a = GridStrength.entries.map { N3dsLook.patternFor(f, it).gridAlpha }
            assertTrue(f.name, a[0] < a[1] && a[1] < a[2])
        }
        // The line filters have no grid, at any strength.
        for (f in listOf(ScreenFilter.SCANLINES, ScreenFilter.CRT)) for (g in GridStrength.entries) {
            assertEquals(0f, N3dsLook.patternFor(f, g).gridAlpha)
            assertTrue(N3dsLook.patternFor(f, g).scanAlpha > 0f)
        }
        assertTrue(N3dsLook.patternFor(ScreenFilter.CRT, GridStrength.SOFT).mask > 0f)
        assertTrue(N3dsLook.patternFor(ScreenFilter.LCD_PAPER, GridStrength.SOFT).tint != 0)
    }

    @Test fun fitCentresThePicture() {
        // A 16:9 box: the top screen's 5:3 is as tall as it, centred across.
        assertEquals(N3dsBox(60, 0, 1800, 1080), N3dsLook.fit(N3dsBox(0, 0, 1920, 1080), 400, 240))
        // An upright box: as wide as it, centred down.
        assertEquals(N3dsBox(0, 696, 1080, 648), N3dsLook.fit(N3dsBox(0, 0, 1080, 2040), 400, 240))
        // Already the screen's shape: the box itself.
        assertEquals(N3dsBox(10, 20, 640, 480), N3dsLook.fit(N3dsBox(10, 20, 640, 480), 320, 240))
        assertEquals(N3dsBox.NONE, N3dsLook.fit(N3dsBox.NONE, 400, 240))
    }

    @Test fun edgesSpreadEvenly() {
        assertArrayEquals(intArrayOf(0, 4, 8, 12), N3dsLook.edges(0, 12, 3))
        // 4.5 screen pixels to a 3DS pixel: 4 and 5 by turns, ending at the far edge.
        val e = N3dsLook.edges(100, 1800, 400)
        assertEquals(401, e.size)
        assertEquals(100, e.first())
        assertEquals(1900, e.last())
        for (i in 1 until e.size) assertTrue(e[i] - e[i - 1] in 4..5)
    }

    @Test fun linesAreWholePixels() {
        // LCD's fifth of a pixel at 2.66x and 4.5x: one screen pixel, never the half-pixel that greyed two.
        assertEquals(1, N3dsLook.lineWidth(2.66f, 0.2f))
        assertEquals(1, N3dsLook.lineWidth(4.5f, 0.2f))
        // SCANLINES' half row at 4.5x: two pixels; at 9x, five (rounded) but never the whole row.
        assertEquals(2, N3dsLook.lineWidth(4.5f, 0.5f))
        assertEquals(5, N3dsLook.lineWidth(9f, 0.5f))
        assertEquals(1, N3dsLook.lineWidth(1f, 0.5f))
        assertEquals(2, N3dsLook.lineWidth(3f, 0.9f))
    }

    @Test fun statusBarAboveTheScreenWhenThereIsRoom() {
        assertEquals(40, N3dsLook.statusBarY(100, 60))
        assertEquals(0, N3dsLook.statusBarY(60, 60))
        // No room: over the screen's top edge.
        assertEquals(30, N3dsLook.statusBarY(30, 60))
    }
}

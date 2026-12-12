package com.pokedaisy.app.companion.ui.theme

import androidx.compose.ui.graphics.Color
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.time.LocalDate

/** THEME: only Ropeaway's three looks, the season windows (kept for Ropeaway's own holiday themes), and the tint. */
class ThemesTest {
    private fun d(s: String) = LocalDate.parse(s)
    private fun seasonal(season: Season) = ThemeSpec(90 + season.ordinal, season.name, season = season)

    @Test fun onlyRopeawaysLooks() {
        assertEquals(listOf(30, 31, 32), APP_THEMES.map { it.id })
        assertEquals(DEFAULT_THEME_ID, APP_THEMES.first().id)
        assertTrue(SEASONAL_THEMES.isEmpty() && APP_THEMES.all { it.season == null })
        // Every day offers the same three, and no popup announces anything.
        assertEquals(APP_THEMES, availableThemes(d("2026-10-31")))
        assertEquals(APP_THEMES, availableThemes(d("2027-06-15")))
        assertNull(seasonalThemeToAnnounce(d("2026-12-03"), emptySet(), DEFAULT_THEME_ID))
        // An old id (PokéDaisy's 8, a colour theme's 20, a holiday one's 45; Prefs already reads them as the default).
        for (old in listOf(3, 8, 20, 45)) assertEquals(DEFAULT_THEME_ID, themeToWear(old, DEFAULT_THEME_ID, d("2026-11-10")).id)
        assertEquals(32, themeToWear(32, DEFAULT_THEME_ID, d("2026-11-10")).id)
    }

    @Test fun easter() {
        assertEquals(d("2024-03-31"), Season.easter(2024))
        assertEquals(d("2025-04-20"), Season.easter(2025))
        assertEquals(d("2026-04-05"), Season.easter(2026))
        assertEquals(d("2027-03-28"), Season.easter(2027))
    }

    @Test fun windows() {
        val halloween = seasonal(Season.HALLOWEEN)
        assertTrue(halloween.windowOn(d("2026-11-01")) != null)
        assertNull(halloween.windowOn(d("2026-11-04")))
        assertNull(halloween.windowOn(d("2026-10-16")))
        assertTrue(seasonal(Season.CHRISTMAS).windowOn(d("2026-12-03")) != null)
        // New Year crosses the year: Dec 28 to Jan 4, keyed by its first day.
        val newYear = seasonal(Season.NEW_YEAR)
        assertEquals(d("2026-12-28"), newYear.windowOn(d("2027-01-03"))!!.start)
        assertEquals(d("2026-12-28"), newYear.windowOn(d("2026-12-30"))!!.start)
        // Lunar New Year 2027 (Feb 6): a week before through the Lantern Festival; Valentine's inside it.
        val lunar = seasonal(Season.LUNAR_NEW_YEAR)
        assertEquals(d("2027-01-30")..d("2027-02-21"), lunar.windowOn(d("2027-02-10")))
        assertTrue(seasonal(Season.VALENTINES).windowOn(d("2027-02-14")) != null)
        assertTrue(seasonal(Season.ST_PATRICKS).windowOn(d("2027-03-17")) != null)
        assertTrue(seasonal(Season.EASTER).windowOn(d("2027-03-25")) != null)
        // Past the tables: no window.
        assertNull(lunar.windowOn(d("2040-02-12")))
    }

    @Test fun tintKeepsLightnessAndRealColours() {
        val green = Color(0xFF209C08)
        assertEquals(green, green.themed(345f, 0.5f))
        val grey = Color(0xFFE0DFDF).themed(345f, 0.5f)
        assertNotEquals(Color(0xFFE0DFDF), grey)
        assertTrue(grey.red > grey.green && grey.red > grey.blue - 0.01f)
        // White stays almost white, black almost black.
        val white = Color.White.themed(200f, 0.6f)
        assertTrue(white.red > 0.93f && white.green > 0.93f && white.blue > 0.93f)
        val ink = Color(0xFF101010).themed(200f, 0.6f)
        assertTrue(ink.red < 0.12f && ink.green < 0.12f && ink.blue < 0.12f)
        assertFalse(Color.Transparent.themed(200f, 0.6f).alpha > 0f)
    }
}

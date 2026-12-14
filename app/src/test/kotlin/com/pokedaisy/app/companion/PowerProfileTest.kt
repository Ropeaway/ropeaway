package com.pokedaisy.app.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * POWER PROFILES on Android ([PowerProfiles]), with the desktop's cases (linux/test_power_profile.c): AUTO's pick for
 * every mix of signals, the profiles held by hand, each profile's defaults and what they hold back, the toast when AUTO
 * switches, EDIT PROFILES' steps and words, and the stored values both ways. Android's own: FF SPEED as a multiple
 * (0 = MAX) and SMOOTHING under SIMPLE shaders.
 */
class PowerProfileTest {
    private fun signals(docked: Boolean, battery: Boolean) = PowerSignals(docked = docked, onBattery = battery)

    @Test fun `auto picks docked over battery over plugged`() {
        for (docked in listOf(false, true)) for (battery in listOf(false, true)) {
            val want = if (docked) PowerProfile.DOCKED else if (battery) PowerProfile.BATTERY else PowerProfile.PLUGGED
            assertEquals(want, PowerProfiles.pick(PowerSetting.AUTO, signals(docked, battery)))
        }
        // A stored value off the end is AUTO.
        assertEquals(PowerSetting.AUTO, PowerSetting.of(-1))
        assertEquals(PowerSetting.AUTO, PowerSetting.of(4))
        assertEquals(PowerProfile.BATTERY, PowerProfiles.pick(PowerSetting.of(9), signals(false, true)))
        assertEquals(PowerProfile.DOCKED, PowerProfiles.pick(PowerSetting.of(9), signals(true, true)))
    }

    @Test fun `a profile held by hand holds whatever the signals say`() {
        for (docked in listOf(false, true)) for (battery in listOf(false, true)) {
            val s = signals(docked, battery)
            assertEquals(PowerProfile.PLUGGED, PowerProfiles.pick(PowerSetting.PLUGGED, s))
            assertEquals(PowerProfile.BATTERY, PowerProfiles.pick(PowerSetting.BATTERY, s))
            assertEquals(PowerProfile.DOCKED, PowerProfiles.pick(PowerSetting.DOCKED, s))
        }
    }

    @Test fun `the setting's ids are the desktop's`() {
        // settings.ini powerprofile=N and Prefs' power_profile alike: AUTO 0, PLUGGED 1, BATTERY 2, DOCKED 3.
        assertEquals(listOf(0, 1, 2, 3), PowerSetting.entries.map { it.id })
        PowerSetting.entries.forEach { assertEquals(it, PowerSetting.of(it.id)) }
    }

    @Test fun `defaults and what they hold back`() {
        // PLUGGED: nothing held back.
        val p = PowerProfiles.defaults(PowerProfile.PLUGGED)
        assertEquals(PowerValues(0, 0, simpleShaders = false, halfRedraw = false), p)
        assertEquals(10, PowerProfiles.ffFrames(p, 10))
        assertEquals(0, PowerProfiles.ffPercent(p, 0))
        assertEquals(1000, PowerProfiles.ffPercent(p, 1000))
        assertEquals(0f, PowerProfiles.ffSpeed(p, 0f))
        assertEquals(8f, PowerProfiles.ffSpeed(p, 8f))
        assertEquals(8, PowerProfiles.dsResolution(p, 8))
        assertEquals(Smoothing.XBRZ, PowerProfiles.smoothing(p, Smoothing.XBRZ))
        assertEquals(1, PowerProfiles.sampleSlowdown(p))

        // BATTERY: fast forward at most 3x (MAX too), smoothing off, half the redraws, DS resolution at most 2x.
        val b = PowerProfiles.defaults(PowerProfile.BATTERY)
        assertEquals(PowerValues(300, 2, simpleShaders = true, halfRedraw = true), b)
        assertEquals(3, PowerProfiles.ffFrames(b, 10))
        assertEquals(3, PowerProfiles.ffFrames(b, 3))
        assertEquals(2, PowerProfiles.ffFrames(b, 2))
        assertEquals(1, PowerProfiles.ffFrames(b, 1))
        assertEquals(300, PowerProfiles.ffPercent(b, 0))
        assertEquals(300, PowerProfiles.ffPercent(b, 1000))
        assertEquals(200, PowerProfiles.ffPercent(b, 200))
        assertEquals(150, PowerProfiles.ffPercent(b, 150))
        assertEquals(3f, PowerProfiles.ffSpeed(b, 0f))
        assertEquals(3f, PowerProfiles.ffSpeed(b, 8f))
        assertEquals(2f, PowerProfiles.ffSpeed(b, 2f))
        assertEquals(1.5f, PowerProfiles.ffSpeed(b, 1.5f))
        assertEquals(3f, PowerProfiles.ffSpeed(b, 3f))
        assertEquals(2, PowerProfiles.dsResolution(b, 8))
        assertEquals(2, PowerProfiles.dsResolution(b, 2))
        assertEquals(1, PowerProfiles.dsResolution(b, 1))
        Smoothing.entries.forEach { assertEquals(Smoothing.OFF, PowerProfiles.smoothing(b, it)) }
        assertEquals(2, PowerProfiles.sampleSlowdown(b))

        // DOCKED: full looks, fast forward at most 4x.
        val d = PowerProfiles.defaults(PowerProfile.DOCKED)
        assertEquals(PowerValues(400, 0, simpleShaders = false, halfRedraw = false), d)
        assertEquals(4, PowerProfiles.ffFrames(d, 10))
        assertEquals(400, PowerProfiles.ffPercent(d, 0))
        assertEquals(300, PowerProfiles.ffPercent(d, 300))
        assertEquals(4f, PowerProfiles.ffSpeed(d, 0f))
        assertEquals(3f, PowerProfiles.ffSpeed(d, 3f))
        assertEquals(8, PowerProfiles.dsResolution(d, 8))
        assertEquals(Smoothing.SCALEFX, PowerProfiles.smoothing(d, Smoothing.SCALEFX))
    }

    @Test fun `the toast names AUTO's switches only`() {
        val w = PowerWatch()
        // The first look says nothing; the same profile again says nothing.
        assertNull(w.step(PowerSetting.AUTO, PowerProfile.PLUGGED))
        assertNull(w.step(PowerSetting.AUTO, PowerProfile.PLUGGED))
        // Unplugging, docking, plugging in: each named.
        assertEquals("POWER: ON BATTERY", w.step(PowerSetting.AUTO, PowerProfile.BATTERY))
        assertEquals("POWER: DOCKED", w.step(PowerSetting.AUTO, PowerProfile.DOCKED))
        assertEquals("POWER: PLUGGED IN", w.step(PowerSetting.AUTO, PowerProfile.PLUGGED))
        // A profile picked by hand is no switch of AUTO's.
        assertNull(w.step(PowerSetting.BATTERY, PowerProfile.BATTERY))
        assertNull(w.step(PowerSetting.BATTERY, PowerProfile.BATTERY))
        // Back to AUTO on the mains: AUTO moved from BATTERY to PLUGGED.
        assertEquals("POWER: PLUGGED IN", w.step(PowerSetting.AUTO, PowerProfile.PLUGGED))
    }

    @Test fun `words and steps`() {
        assertEquals("AUTO, ON BATTERY", PowerProfiles.settingLabel(PowerSetting.AUTO, PowerProfile.BATTERY))
        assertEquals("AUTO, PLUGGED IN", PowerProfiles.settingLabel(PowerSetting.AUTO, PowerProfile.PLUGGED))
        assertEquals("AUTO, DOCKED", PowerProfiles.settingLabel(PowerSetting.AUTO, PowerProfile.DOCKED))
        assertEquals("PLUGGED", PowerProfiles.settingLabel(PowerSetting.PLUGGED, PowerProfile.BATTERY))
        assertEquals("BATTERY", PowerProfiles.settingLabel(PowerSetting.BATTERY, PowerProfile.PLUGGED))
        assertEquals("DOCKED", PowerProfiles.settingLabel(PowerSetting.DOCKED, PowerProfile.PLUGGED))
        assertEquals("DS RESOLUTION LIMIT", PowerField.DS_LIMIT.label)
        assertEquals(listOf("FF LIMIT", "DS RESOLUTION LIMIT", "SHADERS", "REDRAW"), PowerField.entries.map { it.label })
        assertEquals(listOf("PLUGGED", "BATTERY", "DOCKED"), PowerProfile.entries.map { it.label })
        assertEquals(listOf("AUTO", "PLUGGED", "BATTERY", "DOCKED"), PowerSetting.entries.map { it.label })

        // EDIT PROFILES' rows step round their choices, with their words.
        var v = PowerValues()
        for (want in listOf("NO LIMIT", "2x", "3x", "4x", "6x", "NO LIMIT")) {
            assertEquals(want, PowerProfiles.valueLabel(v, PowerField.FF_LIMIT))
            v = PowerProfiles.step(v, PowerField.FF_LIMIT)
        }
        for (want in listOf("NO LIMIT", "ORIGINAL", "2x", "4x", "NO LIMIT")) {
            assertEquals(want, PowerProfiles.valueLabel(v, PowerField.DS_LIMIT))
            v = PowerProfiles.step(v, PowerField.DS_LIMIT)
        }
        assertEquals("FULL", PowerProfiles.valueLabel(v, PowerField.SHADERS))
        v = PowerProfiles.step(v, PowerField.SHADERS)
        assertEquals("SIMPLE", PowerProfiles.valueLabel(v, PowerField.SHADERS))
        assertTrue(v.simpleShaders)
        assertEquals("FULL", PowerProfiles.valueLabel(v, PowerField.REDRAW))
        v = PowerProfiles.step(v, PowerField.REDRAW)
        assertEquals("HALF", PowerProfiles.valueLabel(v, PowerField.REDRAW))
        assertTrue(v.halfRedraw)
        // A value off the list steps to the first.
        assertEquals(0, PowerProfiles.step(PowerValues(ffLimit = 250), PowerField.FF_LIMIT).ffLimit)
        // DS RESOLUTION LIMIT's ORIGINAL holds the 3D at 1x.
        assertEquals(1, PowerProfiles.dsResolution(v.copy(dsLimit = 1), 4))
    }

    @Test fun `the values round trip as the desktop writes them`() {
        val all = mapOf(
            PowerProfile.PLUGGED to PowerValues(600, 4, simpleShaders = true, halfRedraw = false),
            PowerProfile.BATTERY to PowerValues(200, 1, simpleShaders = false, halfRedraw = true),
            PowerProfile.DOCKED to PowerValues(0, 0, simpleShaders = true, halfRedraw = true),
        )
        for ((p, v) in all) assertEquals(v, PowerProfiles.decode(PowerProfiles.encode(v), p))
        assertEquals("300,2,1,1", PowerProfiles.encode(PowerProfiles.defaults(PowerProfile.BATTERY)))
        // Nothing stored: the defaults.
        PowerProfile.entries.forEach { assertEquals(PowerProfiles.defaults(it), PowerProfiles.decode(null, it)) }
        // A value off the lists keeps that one's default; a short or unreadable line keeps them all.
        val b = PowerProfiles.decode("500,3,1,0", PowerProfile.BATTERY)
        assertEquals(300, b.ffLimit)
        assertEquals(2, b.dsLimit)
        assertTrue(b.simpleShaders)
        assertFalse(b.halfRedraw)
        assertEquals(PowerProfiles.defaults(PowerProfile.DOCKED), PowerProfiles.decode("300", PowerProfile.DOCKED))
        assertEquals(PowerProfiles.defaults(PowerProfile.DOCKED), PowerProfiles.decode("a,b,c,d", PowerProfile.DOCKED))
        assertEquals(PowerValues(200, 2, simpleShaders = true, halfRedraw = true), PowerProfiles.decode("200,2,1,1", PowerProfile.PLUGGED))
        assertEquals(PowerProfiles.defaults(PowerProfile.PLUGGED).copy(simpleShaders = false), PowerProfiles.decode("0,0,7,0", PowerProfile.PLUGGED))
    }

    @Test fun `the leaf shows while BATTERY is in use`() {
        val was = PowerNow.setting to PowerNow.signals
        try {
            PowerNow.setting = PowerSetting.AUTO
            PowerNow.signals = signals(docked = false, battery = false)
            assertFalse(PowerNow.leaf)
            PowerNow.signals = signals(docked = false, battery = true)
            assertTrue(PowerNow.leaf)
            // Docked on battery: DOCKED wins, no leaf.
            PowerNow.signals = signals(docked = true, battery = true)
            assertFalse(PowerNow.leaf)
            PowerNow.setting = PowerSetting.BATTERY
            assertTrue(PowerNow.leaf)
        } finally {
            PowerNow.setting = was.first
            PowerNow.signals = was.second
        }
    }
}

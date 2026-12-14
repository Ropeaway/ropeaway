package com.pokedaisy.app.companion

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import com.pokedaisy.app.companion.i18n.tk

/*
 * POWER PROFILES (SETTINGS > APP > POWER PROFILE and EDIT PROFILES), the desktop's (linux/power_profile.c and
 * 3ds/core/pd_settings.c) on Android: three sets of savings, PLUGGED, BATTERY and DOCKED, each with its own fast
 * forward cap, DS resolution cap, shaders and redraw rate. AUTO picks one by itself: DOCKED on a TV (a display plugged
 * in or cast to, com.pokedaisy.app.PowerWatcher), else BATTERY while the device runs on its battery (or Android's
 * battery saver is on), else PLUGGED; the other choices hold one profile. Pure here, apart from [PowerNow]'s state:
 * the pick, the toast when AUTO switches, each value applied and the settings' words (PowerProfileTest).
 */

/** POWER PROFILE's choices; [id] is what Prefs keeps (the desktop's powerprofile=N, append only). [detail] is the
 * pick-list's line under each. */
enum class PowerSetting(val id: Int, val label: String, val detail: String) {
    AUTO(0, tk("AUTO"), tk("DOCKED ON A TV, BATTERY WHEN UNPLUGGED")),
    PLUGGED(1, tk("PLUGGED"), tk("FULL SPEED AND LOOKS, ALWAYS")),
    BATTERY(2, tk("BATTERY"), tk("LASTS LONGER, ALWAYS")),
    DOCKED(3, tk("DOCKED"), tk("THE TV'S PROFILE, ALWAYS"));

    companion object {
        /** A value off the list is AUTO. */
        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: AUTO
    }
}

/** A profile: [label] its name, [autoLabel] POWER PROFILE's value when AUTO picked it, [toast] AUTO's switch to it;
 * [key] names its Prefs entry. */
enum class PowerProfile(val label: String, val autoLabel: String, val toast: String, val key: String) {
    PLUGGED(tk("PLUGGED"), tk("AUTO, PLUGGED IN"), tk("POWER: PLUGGED IN"), "plugged"),
    BATTERY(tk("BATTERY"), tk("AUTO, ON BATTERY"), tk("POWER: ON BATTERY"), "battery"),
    DOCKED(tk("DOCKED"), tk("AUTO, DOCKED"), tk("POWER: DOCKED"), "docked"),
}

/** A profile's values (EDIT PROFILES). */
data class PowerValues(
    /** FF LIMIT: fast forward at most this fast, in percent (one of [PowerProfiles.FF_LIMITS]), 0 = NO LIMIT. */
    val ffLimit: Int = 0,
    /** DS RESOLUTION LIMIT: a DS game's 3D at most this many times the DS's pixels ([PowerProfiles.DS_LIMITS]), 0 = NO LIMIT. */
    val dsLimit: Int = 0,
    /** SHADERS: SIMPLE draws SMOOTHING (xBRZ, xBR, ScaleFX) as OFF; false = FULL. */
    val simpleShaders: Boolean = false,
    /** REDRAW: HALF has the companion read the game (and so redraw) half as often; false = FULL. */
    val halfRedraw: Boolean = false,
)

/** EDIT PROFILES' rows, in order, with their labels. */
enum class PowerField(val label: String) {
    FF_LIMIT(tk("FF LIMIT")), DS_LIMIT(tk("DS RESOLUTION LIMIT")), SHADERS(tk("SHADERS")), REDRAW(tk("REDRAW")),
}

/** What AUTO looks at: [docked] a TV is connected; [onBattery] the device runs on its battery, or Android's battery
 * saver is on. */
data class PowerSignals(val docked: Boolean = false, val onBattery: Boolean = false)

object PowerProfiles {
    /** FF LIMIT's choices, in percent: NO LIMIT, 2x, 3x, 4x, 6x. */
    val FF_LIMITS = listOf(0, 200, 300, 400, 600)
    /** DS RESOLUTION LIMIT's choices: NO LIMIT, ORIGINAL, 2x, 4x. */
    val DS_LIMITS = listOf(0, 1, 2, 4)

    /** A profile's values out of the box: PLUGGED holds nothing back; BATTERY fast forward at most 3x, DS 3D at most
     * 2x, SIMPLE shaders, HALF redraws; DOCKED fast forward at most 4x. */
    fun defaults(profile: PowerProfile): PowerValues = when (profile) {
        PowerProfile.PLUGGED -> PowerValues()
        PowerProfile.BATTERY -> PowerValues(ffLimit = 300, dsLimit = 2, simpleShaders = true, halfRedraw = true)
        PowerProfile.DOCKED -> PowerValues(ffLimit = 400) // the TV keeps its full looks
    }

    /** The profile in use for [setting]. AUTO: a TV wins (a device on a dock runs off the mains or its battery alike),
     * then the battery. */
    fun pick(setting: PowerSetting, s: PowerSignals): PowerProfile = when (setting) {
        PowerSetting.PLUGGED -> PowerProfile.PLUGGED
        PowerSetting.BATTERY -> PowerProfile.BATTERY
        PowerSetting.DOCKED -> PowerProfile.DOCKED
        PowerSetting.AUTO -> if (s.docked) PowerProfile.DOCKED else if (s.onBattery) PowerProfile.BATTERY else PowerProfile.PLUGGED
    }

    /** POWER PROFILE's value: AUTO with what it picked ("AUTO, ON BATTERY"), else the profile held. */
    fun settingLabel(setting: PowerSetting, active: PowerProfile): String = when (setting) {
        PowerSetting.AUTO -> active.autoLabel
        PowerSetting.PLUGGED -> PowerProfile.PLUGGED.label
        PowerSetting.BATTERY -> PowerProfile.BATTERY.label
        PowerSetting.DOCKED -> PowerProfile.DOCKED.label
    }

    /** A row's value: "NO LIMIT", "3x", "ORIGINAL", "FULL", "SIMPLE", "HALF". */
    fun valueLabel(v: PowerValues, field: PowerField): String = when (field) {
        PowerField.FF_LIMIT, PowerField.DS_LIMIT -> {
            val x = if (field == PowerField.FF_LIMIT) v.ffLimit / 100 else v.dsLimit
            when {
                x == 0 -> tk("NO LIMIT")
                field == PowerField.DS_LIMIT && x == 1 -> tk("ORIGINAL")
                else -> "${x}x"
            }
        }
        PowerField.SHADERS -> if (v.simpleShaders) tk("SIMPLE") else tk("FULL")
        PowerField.REDRAW -> if (v.halfRedraw) tk("HALF") else tk("FULL")
    }

    private fun nextOf(list: List<Int>, v: Int): Int = list.indexOf(v).let { if (it < 0) list[0] else list[(it + 1) % list.size] }

    /** A row's next choice, round again. */
    fun step(v: PowerValues, field: PowerField): PowerValues = when (field) {
        PowerField.FF_LIMIT -> v.copy(ffLimit = nextOf(FF_LIMITS, v.ffLimit))
        PowerField.DS_LIMIT -> v.copy(dsLimit = nextOf(DS_LIMITS, v.dsLimit))
        PowerField.SHADERS -> v.copy(simpleShaders = !v.simpleShaders)
        PowerField.REDRAW -> v.copy(halfRedraw = !v.halfRedraw)
    }

    /** Fast forward's frames this refresh, at most FF LIMIT's (0 = NO LIMIT). */
    fun ffFrames(v: PowerValues, frames: Int): Int {
        val most = v.ffLimit / 100
        return if (most > 0 && frames > most) most else frames
    }

    /** FF SPEED in percent (0 = MAX) under FF LIMIT: MAX becomes the limit, a faster speed the limit. */
    fun ffPercent(v: PowerValues, ffSpeed: Int): Int = when {
        v.ffLimit <= 0 -> ffSpeed
        ffSpeed <= 0 || ffSpeed > v.ffLimit -> v.ffLimit
        else -> ffSpeed
    }

    /** The app's FF SPEED ([com.pokedaisy.app.Prefs.ffMaxSpeed], a multiple, 0 = MAX) under FF LIMIT. */
    fun ffSpeed(v: PowerValues, ffMaxSpeed: Float): Float = when {
        v.ffLimit <= 0 -> ffMaxSpeed
        ffMaxSpeed <= 0f || ffMaxSpeed * 100f > v.ffLimit -> v.ffLimit / 100f
        else -> ffMaxSpeed
    }

    /** DS RESOLUTION's scale (1 ORIGINAL .. 8) under DS RESOLUTION LIMIT. */
    fun dsResolution(v: PowerValues, asked: Int): Int = if (v.dsLimit > 0 && asked > v.dsLimit) v.dsLimit else asked

    /** SMOOTHING as drawn: SIMPLE shaders draw none (the desktop's SIMPLE draws xBRZ and PRESET as SHARP). The
     * FILTER (LCD, CRT, scanlines) and GBA COLORS stay: one light pass. */
    fun smoothing(v: PowerValues, smoothing: Smoothing): Smoothing = if (v.simpleShaders) Smoothing.OFF else smoothing

    /** How many times further apart the companion's readings of the game come under REDRAW (HALF: twice). */
    fun sampleSlowdown(v: PowerValues): Int = if (v.halfRedraw) 2 else 1

    /** A profile's values as Prefs keeps them: FF LIMIT, DS RESOLUTION LIMIT, SHADERS (1 SIMPLE), REDRAW (1 HALF),
     * the desktop's settings.ini line ("300,2,1,1"). */
    fun encode(v: PowerValues): String = "${v.ffLimit},${v.dsLimit},${if (v.simpleShaders) 1 else 0},${if (v.halfRedraw) 1 else 0}"

    /** [text] read back for [profile]: a value off the lists keeps its default, a short or unreadable line keeps them all. */
    fun decode(text: String?, profile: PowerProfile): PowerValues {
        val d = defaults(profile)
        val f = text?.split(',')?.map { it.trim().toIntOrNull() ?: return d } ?: return d
        if (f.size != 4) return d
        return PowerValues(
            ffLimit = f[0].takeIf { it in FF_LIMITS } ?: d.ffLimit,
            dsLimit = f[1].takeIf { it in DS_LIMITS } ?: d.dsLimit,
            simpleShaders = when (f[2]) { 0 -> false; 1 -> true; else -> d.simpleShaders },
            halfRedraw = when (f[3]) { 0 -> false; 1 -> true; else -> d.halfRedraw },
        )
    }
}

/** AUTO's switches, for the toast: the profile seen last (null at first). */
class PowerWatch {
    private var last: PowerProfile? = null

    /** The toast's words when AUTO moved from one profile to another ("POWER: ON BATTERY"), else null (the first
     * look, a profile held by hand, no change). */
    fun step(setting: PowerSetting, profile: PowerProfile): String? {
        val was = last
        last = profile
        if (was == null || was == profile || setting != PowerSetting.AUTO) return null
        return profile.toast
    }
}

/**
 * The power profile now, for every screen: the player's [setting] and the device's [signals] (com.pokedaisy.app.
 * PowerWatcher feeds them from Android's broadcasts and display listener). Compose state, so POWER PROFILE's row, the
 * leaf by the battery and the game (PokeDaisyActivity) follow a change at once. Before the first reading (and in
 * previews) nothing is docked or on battery: PLUGGED.
 */
object PowerNow {
    var setting by mutableStateOf(PowerSetting.AUTO)
    var signals by mutableStateOf(PowerSignals())

    /** The profile in use. */
    val active: PowerProfile get() = PowerProfiles.pick(setting, signals)

    /** The leaf beside the battery: BATTERY is in use. */
    val leaf: Boolean get() = active == PowerProfile.BATTERY
}

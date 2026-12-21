package com.pokedaisy.app

import android.content.Context
import android.os.Build
import android.os.VibrationEffect
import android.os.Vibrator
import android.view.InputDevice

/**
 * SETTINGS > CONTROLS > RUMBLE (off at first, the desktop's): every controller with a motor buzzes as a battle starts,
 * and harder for a shiny foe. A handheld's own controls (AYN, Retroid...) list no motor of their own: there the
 * device's motor stands in, as long as no other controller took the buzz.
 */
object Rumble {
    /** One buzz of [ms] at [strength] (1..255), on every controller that has a motor. */
    fun buzz(context: Context, strength: Int, ms: Long) {
        var any = false
        var builtIn = false
        for (id in InputDevice.getDeviceIds()) {
            val d = InputDevice.getDevice(id) ?: continue
            if (!Controllers.isGamepad(d)) continue
            if (Build.VERSION.SDK_INT >= 29 && !d.isExternal) builtIn = true
            for (v in motors(d)) if (v.hasVibrator()) {
                any = true
                shake(v, strength, ms)
            }
        }
        if (!any && builtIn) context.getSystemService(Vibrator::class.java)?.takeIf { it.hasVibrator() }?.let { shake(it, strength, ms) }
    }

    private fun motors(d: InputDevice): List<Vibrator> = runCatching {
        if (Build.VERSION.SDK_INT >= 31) d.vibratorManager.let { m -> m.vibratorIds.map { m.getVibrator(it) } }
        else listOf(@Suppress("DEPRECATION") d.vibrator)
    }.getOrDefault(emptyList())

    private fun shake(v: Vibrator, strength: Int, ms: Long) {
        val amp = if (v.hasAmplitudeControl()) strength.coerceIn(1, 255) else VibrationEffect.DEFAULT_AMPLITUDE
        runCatching { v.vibrate(VibrationEffect.createOneShot(ms, amp)) }
    }

    /** The light buzz as a battle starts (and when RUMBLE is turned on, so you know it works). */
    fun battle(context: Context) = buzz(context, 90, 180)

    /** The long, hard one for a shiny foe. */
    fun shiny(context: Context) = buzz(context, 255, 700)

    /** What the last snapshots said, so each buzz comes once: a battle's start, and its first shiny foe. */
    class Watch {
        private var was = false
        private var shinySeen = false

        /** [inBattle] now and whether a foe ([foeShiny]) is shiny: which buzz to give, if any (0 none, 1 battle, 2 shiny). */
        fun next(inBattle: Boolean, foeShiny: Boolean): Int {
            var out = 0
            if (inBattle && !was) out = 1
            if (!inBattle) shinySeen = false
            else if (!shinySeen && foeShiny) { shinySeen = true; out = 2 }
            was = inBattle
            return out
        }

        fun reset() { was = false; shinySeen = false }
    }
}

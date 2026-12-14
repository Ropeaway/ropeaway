package com.pokedaisy.app

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.hardware.display.DisplayManager
import android.os.BatteryManager
import android.os.Handler
import android.os.Looper
import android.os.PowerManager
import android.view.Display
import com.pokedaisy.app.companion.PowerNow
import com.pokedaisy.app.companion.PowerSignals

/**
 * POWER PROFILE's AUTO on Android ([com.pokedaisy.app.companion.PowerProfiles]): what it looks at, fed to [PowerNow]
 * as it changes, for the whole process (started once, PokeDaisyApp). Nothing is polled: the sticky
 * ACTION_BATTERY_CHANGED broadcast says whether the device is plugged in (its current reading at once, then every
 * change), ACTION_POWER_SAVE_MODE_CHANGED when Android's battery saver turns on or off (on counts as on battery), and
 * DisplayManager's listener when a TV is connected or goes (DOCKED).
 */
object PowerWatcher {
    private var started = false
    /** The last battery reading: plugged in (or no battery at all, a TV box). */
    private var plugged = true

    fun start(context: Context) {
        if (started) return
        started = true
        val app = context.applicationContext
        val power = app.getSystemService(PowerManager::class.java)
        val displays = app.getSystemService(DisplayManager::class.java)
        fun update() {
            PowerNow.signals = PowerSignals(
                docked = displays?.let(::tvConnected) == true,
                onBattery = !plugged || power?.isPowerSaveMode == true,
            )
        }
        val receiver = object : BroadcastReceiver() {
            override fun onReceive(c: Context, intent: Intent) {
                if (intent.action == Intent.ACTION_BATTERY_CHANGED) plugged = pluggedIn(intent)
                update()
            }
        }
        val filter = IntentFilter(Intent.ACTION_BATTERY_CHANGED).apply { addAction(PowerManager.ACTION_POWER_SAVE_MODE_CHANGED) }
        // Sticky: the battery's current reading comes back at once.
        runCatching { app.registerReceiver(receiver, filter) }.getOrNull()?.let { plugged = pluggedIn(it) }
        displays?.registerDisplayListener(object : DisplayManager.DisplayListener {
            override fun onDisplayAdded(displayId: Int) = update()
            override fun onDisplayRemoved(displayId: Int) = update()
            override fun onDisplayChanged(displayId: Int) = update()
        }, Handler(Looper.getMainLooper()))
        update()
    }

    /** Plugged in to anything (mains, USB, a dock, wireless), or no battery to run on. */
    private fun pluggedIn(intent: Intent): Boolean {
        if (!intent.getBooleanExtra(BatteryManager.EXTRA_PRESENT, true)) return true
        if (intent.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0) return true
        val status = intent.getIntExtra(BatteryManager.EXTRA_STATUS, -1)
        return status == BatteryManager.BATTERY_STATUS_CHARGING
    }

    /**
     * A TV or monitor is connected: a display plugged in (HDMI, USB-C: Display.TYPE_EXTERNAL) or a Wi-Fi display
     * (TYPE_WIFI), or a cast's virtual display that shows content of its own (FLAG_PRESENTATION, as Screens.second
     * looks for). Never a built-in second screen (the Thor's is TYPE_INTERNAL) nor a screen recording's virtual display.
     */
    private fun tvConnected(displays: DisplayManager): Boolean = displays.displays.any { d ->
        d.displayId != Display.DEFAULT_DISPLAY && d.isValid && when (typeOf(d)) {
            2, 3 -> true
            5 -> (d.flags and Display.FLAG_PRESENTATION) != 0 && (d.flags and Display.FLAG_PRIVATE) == 0
            else -> false
        }
    }

    /** Display.getType() (hidden, as Screens reads it), or null where it can't be read. */
    private val displayType = runCatching { Display::class.java.getMethod("getType") }.getOrNull()
    private fun typeOf(display: Display): Int? = runCatching { displayType?.invoke(display) as? Int }.getOrNull()
}

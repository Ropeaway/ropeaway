package android.os

/** PowerWatcher's battery reading (the ACTION_BATTERY_CHANGED extras). A desktop has none to read. */
object BatteryManager {
    const val EXTRA_PRESENT = "present"
    const val EXTRA_PLUGGED = "plugged"
    const val EXTRA_STATUS = "status"
    const val BATTERY_STATUS_CHARGING = 2
}

/** Android's battery saver: never on here. */
class PowerManager {
    val isPowerSaveMode: Boolean get() = false

    companion object {
        const val ACTION_POWER_SAVE_MODE_CHANGED = "android.os.action.POWER_SAVE_MODE_CHANGED"
    }
}

class Looper private constructor() {
    companion object {
        private val main = Looper()
        fun getMainLooper(): Looper = main
    }
}

class Handler(val looper: Looper) {
    /** On the desktop the UI thread is Swing's. */
    fun post(r: Runnable): Boolean { javax.swing.SwingUtilities.invokeLater(r); return true }
}

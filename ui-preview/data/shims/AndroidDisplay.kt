package android.hardware.display

import android.os.Handler
import android.view.Display

/** PowerWatcher's TV check: only the built-in screen here, and it never changes. */
class DisplayManager {
    val displays: Array<Display> = arrayOf(Display())

    fun registerDisplayListener(listener: DisplayListener, handler: Handler?) {}

    interface DisplayListener {
        fun onDisplayAdded(displayId: Int)
        fun onDisplayRemoved(displayId: Int)
        fun onDisplayChanged(displayId: Int)
    }
}

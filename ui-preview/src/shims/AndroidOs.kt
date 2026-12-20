package android.os

open class Bundle

/** The app's clock for debounces (the triggers' view step): the JVM's own in the preview. */
object SystemClock {
    fun uptimeMillis(): Long = System.nanoTime() / 1_000_000
}

object Environment {
    fun isExternalStorageManager() = true
    fun getExternalStorageDirectory() = java.io.File("/sdcard")
}

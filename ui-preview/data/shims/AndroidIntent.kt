package android.content

import android.net.Uri

/** In the data module so its sources (PowerWatcher) see it too; the root module's shims use it as before. */
open class Intent() {
    constructor(ctx: Context, cls: Class<*>) : this()
    constructor(action: String, uri: Uri? = null) : this() {
        this.action = action
        this.data = uri
    }
    constructor(o: Intent) : this() {
        action = o.action
        data = o.data
    }
    fun setClass(ctx: Context, cls: Class<*>) = this
    fun setClassName(pkg: String, cls: String) = this
    fun setFlags(f: Int) = this
    fun addFlags(f: Int) = this
    fun setPackage(p: String?) = this
    fun setDataAndType(u: android.net.Uri, type: String) = apply { data = u }

    var action: String? = null
    var data: Uri? = null
    private val extras = HashMap<String, String>()
    fun putExtra(k: String, v: String) = apply { extras[k] = v }
    fun putExtra(k: String, v: Boolean) = apply { extras[k] = v.toString() }
    fun getStringExtra(k: String): String? = extras[k]
    fun setType(t: String) = this
    fun getBooleanExtra(k: String, default: Boolean): Boolean = extras[k]?.toBoolean() ?: default
    fun getIntExtra(k: String, default: Int): Int = extras[k]?.toIntOrNull() ?: default

    companion object {
        const val ACTION_VIEW = "android.intent.action.VIEW"
        const val ACTION_BATTERY_CHANGED = "android.intent.action.BATTERY_CHANGED"
        const val ACTION_SEND = "android.intent.action.SEND"
        const val EXTRA_TEXT = "android.intent.extra.TEXT"
        fun createChooser(i: Intent, title: CharSequence?) = i
        const val FLAG_GRANT_READ_URI_PERMISSION = 1
        const val FLAG_GRANT_WRITE_URI_PERMISSION = 2
        const val FLAG_ACTIVITY_NEW_TASK = 0x10000000
    }
}

/** PowerWatcher's battery and battery saver broadcasts: a desktop sends none. */
abstract class BroadcastReceiver {
    abstract fun onReceive(context: Context, intent: Intent)
}

class IntentFilter(action: String) {
    val actions = mutableListOf(action)
    fun addAction(action: String) { actions += action }
}

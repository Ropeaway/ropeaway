package android.content

import android.net.Uri

class ClipData {
    class Item { fun coerceToText(c: Context): CharSequence = "" }
    val itemCount: Int get() = 0
    fun getItemAt(i: Int): Item = Item()
    companion object { fun newPlainText(l: String, t: String) = ClipData() }
}

class ClipboardManager { val primaryClip: ClipData? get() = null; fun setPrimaryClip(c: ClipData) {} }

class ContentResolver {
    fun openInputStream(u: Uri): java.io.InputStream? = null
    fun openOutputStream(u: Uri): java.io.OutputStream? = null
    fun query(u: Uri, a: Array<String>?, b: String?, c: Array<String>?, d: String?): android.database.Cursor? = null
    fun takePersistableUriPermission(u: Uri, f: Int) {}
}

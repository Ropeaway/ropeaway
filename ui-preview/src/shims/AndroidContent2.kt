package android.content

import android.net.Uri

class ClipData { companion object { fun newPlainText(l: String, t: String) = ClipData() } }

class ClipboardManager { fun setPrimaryClip(c: ClipData) {} }

class ContentResolver {
    fun openInputStream(u: Uri): java.io.InputStream? = null
    fun query(u: Uri, a: Array<String>?, b: String?, c: Array<String>?, d: String?): android.database.Cursor? = null
    fun takePersistableUriPermission(u: Uri, f: Int) {}
}

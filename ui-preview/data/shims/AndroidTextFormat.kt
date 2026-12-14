package android.text.format

/** android.text.format.DateFormat's skeleton lookup, enough for the previews: the JVM's short pattern for the locale. */
object DateFormat {
    @JvmStatic
    fun getBestDateTimePattern(locale: java.util.Locale, skeleton: String): String =
        if (skeleton.contains('y')) "M/d/yy, h:mm a" else "MMM d, h:mm a"
}

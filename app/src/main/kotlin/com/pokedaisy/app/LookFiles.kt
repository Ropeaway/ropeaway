package com.pokedaisy.app

import android.content.Context
import android.graphics.BitmapFactory
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import com.pokedaisy.app.companion.ui.look.LookPictures
import java.io.File

/**
 * MY LOOK's picture files ([LookPictures]): `files/look/app-background.png` and `companion-background.png`. A picture is
 * checked as the desktop checks it (16 to 8192 pixels a side, up to 40 MB) and read at no more than [MAX_SIDE] a side.
 */
object LookFiles {
    const val MAX_BYTES = 40L * 1024 * 1024
    private const val MIN_SIDE = 16
    private const val MAX_PICTURE_SIDE = 8192
    /** Read down to this, so a big photo doesn't hold the memory a phone's screen has no use for. */
    private const val MAX_SIDE = 2560

    fun dir(context: Context) = File(context.filesDir, "look")

    /** Hooks [LookPictures] up: its decoder and its first read. */
    fun install() {
        LookPictures.decode = ::decode
        LookPictures.loader = { context -> load(context) }
    }

    fun load(context: Context) {
        val d = dir(context)
        LookPictures.app = File(d, LookPictures.APP_FILE).takeIf { it.isFile }?.let(::decode)
        LookPictures.companion = File(d, LookPictures.COMPANION_FILE).takeIf { it.isFile }?.let(::decode)
        LookPictures.appShown = runCatching { Prefs(context).lookAppBackground }.getOrDefault(true)
        LookPictures.companionMode = runCatching { Prefs(context).lookCompanionBackground }.getOrDefault(0)
    }

    fun decode(f: File): ImageBitmap? = runCatching {
        if (f.length() > MAX_BYTES) return null
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(f.path, bounds)
        val w = bounds.outWidth; val h = bounds.outHeight
        if (w < MIN_SIDE || h < MIN_SIDE || w > MAX_PICTURE_SIDE || h > MAX_PICTURE_SIDE) return null
        var sample = 1
        while (maxOf(w, h) / sample > MAX_SIDE) sample *= 2
        BitmapFactory.decodeFile(f.path, BitmapFactory.Options().apply { inSampleSize = sample })?.asImageBitmap()
    }.getOrNull()
}

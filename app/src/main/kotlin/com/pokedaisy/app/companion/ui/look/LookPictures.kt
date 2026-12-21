package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.background
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale

/**
 * MY LOOK's pictures, as on the desktop (linux/my_look.c): APP BACKGROUND behind Home, its menus and SETTINGS, and
 * COMPANION BACKGROUND behind the companion's tabs in a game (or SAME AS APP, the app's picture there too). Each is kept
 * in `files/look` ([APP_FILE], [COMPANION_FILE]) and drawn to fill its place, cut from the middle, a little darker in
 * DARK MODE so the windows over it stay easy to read. The app reads the files ([loader]); this holds them as state so a
 * change shows at once.
 */
object LookPictures {
    const val APP_FILE = "app-background.png"
    const val COMPANION_FILE = "companion-background.png"

    /** COMPANION BACKGROUND's choices, as the desktop's. */
    const val COMPANION_DEFAULT = 0
    const val COMPANION_PICTURE = 1
    const val COMPANION_SAME_AS_APP = 2

    var app by mutableStateOf<ImageBitmap?>(null)
    /** APP BACKGROUND: PICTURE (true) or DEFAULT (false, the picture kept for later). */
    var appShown by mutableStateOf(true)
    /** The picture behind Home and SETTINGS now, or null for the look's own. */
    val appPicture: ImageBitmap? get() = app?.takeIf { appShown }
    var companion by mutableStateOf<ImageBitmap?>(null)
    var companionMode by mutableStateOf(COMPANION_DEFAULT)

    /** A picture file as a bitmap, or null when it isn't one the app takes (the app sets it: BitmapFactory, its checks). */
    var decode: ((java.io.File) -> ImageBitmap?)? = null

    /** Reads the pictures and the setting (the app sets it; previews have none). */
    var loader: ((android.content.Context) -> Unit)? = null
    private var loaded = false

    fun ensureLoaded(context: android.content.Context) {
        if (loaded) return
        loaded = true
        loader?.invoke(context)
    }

    /** The picture behind the companion now, or null for the game's own backdrop. */
    val companionPicture: ImageBitmap?
        get() = when (companionMode) {
            COMPANION_PICTURE -> companion
            COMPANION_SAME_AS_APP -> appPicture
            else -> null
        }
}

/** [picture] filling its place, cut from the middle; darker in DARK MODE. */
@Composable
fun LookPicture(picture: ImageBitmap, modifier: Modifier = Modifier.fillMaxSize()) {
    Box(modifier) {
        Image(picture, contentDescription = null, modifier = Modifier.fillMaxSize(), contentScale = ContentScale.Crop)
        if (com.pokedaisy.app.companion.ui.theme.DarkMode.on) Box(Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f)))
    }
}

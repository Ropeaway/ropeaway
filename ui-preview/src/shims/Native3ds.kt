package com.pokedaisy.app.native3ds

/** Stand-in for PLAYER: NATIVE 3DS's native side (app/.../native3ds/Native3dsBridge.kt, JNI over the bridge): a desktop
 * render has no bridge, so no 3DS cart joins the library. */
object Native3dsBridge {
    fun available(context: android.content.Context): Boolean = false
}

/** Stand-in for PLAYER: NATIVE 3DS's game screen (JNI, a game thread, AudioTrack), which the Library only starts. */
class Native3dsActivity : androidx.activity.ComponentActivity() {
    companion object {
        const val EXTRA_ROM = "native3ds_rom"
        const val EXTRA_SAVE = "native3ds_save"
    }
}

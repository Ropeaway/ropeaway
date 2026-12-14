package com.pokedaisy.app.native3ds

import android.content.Context
import java.io.File

/**
 * PLAYER: NATIVE 3DS's native side (pk_native3ds_jni.c): the bridge library (Zakuro's console, built for arm64 with
 * `-Ppokedaisy.native3ds=true`) loaded from the APK's native libraries, and its calls. One thread makes them all
 * ([Native3dsActivity]'s game thread), a frame at a time. Without the bridge in the APK [available] is false and the
 * app has no NATIVE 3DS.
 */
object Native3dsBridge {
    /** The API the bridge must speak (native3ds_bridge.h's NATIVE3DS_BRIDGE_API). */
    const val API = 1

    /** rw_n3ds_create's flags: the 3D on the GPU through Vulkan (software where it can't). */
    const val GPU = 1

    /** rw_n3ds_frame's answers. */
    const val FRAME = 0
    const val QUIT = 1
    const val FAULT = 2
    const val BROKEN = 3

    private val jni: Boolean by lazy { runCatching { System.loadLibrary("pk_native3ds") }.isSuccess }

    /** The bridge in this APK, or null (a build without NATIVE 3DS). */
    fun file(context: Context): File? =
        File(context.applicationInfo.nativeLibraryDir, Native3ds.BRIDGE_FILE).takeIf { it.isFile }

    /** This APK carries NATIVE 3DS. */
    fun available(context: Context): Boolean = file(context) != null

    /** Loads the bridge once: null when it's in, else why not. */
    fun load(context: Context): String? {
        val f = file(context) ?: return "This build of the app has no NATIVE 3DS"
        if (!jni) return "pk_native3ds didn't load"
        return runCatching { nLoad(f.absolutePath) }.getOrElse { it.toString() }
    }

    external fun nLoad(path: String): String?
    external fun nApi(): Int
    external fun nAudioRate(): Double
    external fun nCreate(rom: String, library: String, data: String, log: String, cache: String, flags: Int, scale: Int): Long
    external fun nCreateError(): String
    external fun nDestroy(h: Long)
    external fun nFrame(h: Long): Int
    external fun nScreen(h: Long, which: Int, out: IntArray?): Int
    external fun nInput(h: Long, buttons: Int, circleX: Float, circleY: Float, touching: Boolean, touchX: Int, touchY: Int)
    external fun nAudio(h: Long, out: ShortArray, frames: Int): Int
    external fun nFlush(h: Long): Boolean
    external fun nError(h: Long): String
    external fun nGpu(h: Long): Boolean
}

package com.pokedaisy.app.n3ds

import android.util.Log
import android.view.Surface
import com.pokedaisy.app.FeatureFlags
import com.pokedaisy.app.companion.N3dsCore

/**
 * The 3DS core (Azahar) through libpk_n3ds.so (n3ds/src/main/cpp/pk_n3ds_jni.cpp), which the n3ds module builds into
 * the APK when the build has `-Ppokedaisy.n3ds=true` ([FeatureFlags.n3ds]), or the second core, Azahar RF, through
 * libpk_n3ds_rf.so (the n3dsrf module: the same front end against the fork; 3DS CORE, [N3dsCore]). Every use checks
 * [available] first. From PokeDaisy 1.7 (docs/CREDITS.md), without its downloaded library packs: here the libraries are
 * in the APK or not at all.
 *
 * Both libraries can be loaded in one process, each with its own Azahar, but only one runs a game at a time. Neither
 * exports its JNI functions by name: [use] binds this object's natives to a core's library (its bindAzahar /
 * bindAzaharRf registers them), and the session calls it on its game thread once the game before has shut down.
 */
object N3dsNative {
    private val loaded = mutableSetOf<N3dsCore>()
    private val failed = mutableSetOf<N3dsCore>()

    /** The core this object's natives go to now; null before the first [available]. */
    @Volatile var bound: N3dsCore? = null
        private set

    /** A Snapdragon, so an Adreno GPU: the only GPU Azahar RF is made for. */
    fun adrenoGpu(): Boolean {
        val soc = if (android.os.Build.VERSION.SDK_INT >= 31) android.os.Build.SOC_MANUFACTURER else ""
        return soc.equals("QTI", ignoreCase = true) || soc.equals("Qualcomm", ignoreCase = true) ||
            android.os.Build.HARDWARE.equals("qcom", ignoreCase = true)
    }

    /** Whether [core]'s library is in this build and loaded (loaded once, on the first ask). The first one loaded is bound
     * at once (no game can be running yet), so no call here ever meets natives nobody registered. */
    @Synchronized fun available(core: N3dsCore): Boolean = load(core) && (bound != null || use(core))

    private fun load(core: N3dsCore): Boolean {
        if (core in loaded) return true
        if (core in failed || !(if (core == N3dsCore.AZAHAR_RF) FeatureFlags.n3dsRf() else FeatureFlags.n3ds())) return false
        val ok = runCatching { System.loadLibrary(if (core == N3dsCore.AZAHAR_RF) "pk_n3ds_rf" else "pk_n3ds") }
            .onFailure { Log.w("pokedaisy/n3ds", "${core.label} didn't load", it) }.isSuccess
        (if (ok) loaded else failed) += core
        return ok
    }

    /** Binds the natives to [core]'s library, loading it first; false when it can't. Only with no game running. */
    @Synchronized fun use(core: N3dsCore): Boolean {
        if (bound == core) return true
        if (!load(core)) return false
        val ok = runCatching { if (core == N3dsCore.AZAHAR_RF) bindAzaharRf() else bindAzahar() }
            .onFailure { Log.w("pokedaisy/n3ds", "${core.label} didn't bind", it) }.getOrDefault(false)
        if (ok) bound = core
        return ok
    }

    @JvmStatic private external fun bindAzahar(): Boolean
    @JvmStatic private external fun bindAzaharRf(): Boolean

    /** [run]'s answer when the GPU driver lost the device mid-game (VK_ERROR_DEVICE_LOST): the game ended, the app still
     * running. */
    const val STATUS_DEVICE_LOST = 100

    /** [N3dsSession]'s own end status (never Azahar's): the player itself didn't set up on this device ([N3dsHealth]). */
    const val STATUS_PLAYER_FAILED = 101

    /** Azahar's Loader::ResultStatus for an encrypted cart. */
    const val STATUS_ENCRYPTED = 8

    /** The 3DS buttons' bits for [setButtons] (Azahar's Settings::NativeButton). */
    object Button {
        const val A = 1 shl 0
        const val B = 1 shl 1
        const val X = 1 shl 2
        const val Y = 1 shl 3
        const val UP = 1 shl 4
        const val DOWN = 1 shl 5
        const val LEFT = 1 shl 6
        const val RIGHT = 1 shl 7
        const val L = 1 shl 8
        const val R = 1 shl 9
        const val START = 1 shl 10
        const val SELECT = 1 shl 11
        const val ZL = 1 shl 14
        const val ZR = 1 shl 15
        const val HOME = 1 shl 16
    }

    /** [touch]'s actions. */
    const val TOUCH_DOWN = 0
    const val TOUCH_MOVE = 1
    const val TOUCH_UP = 2

    /** Azahar's Settings::LayoutOption for both screens on one surface: the top screen over the touch screen, the top
     * screen large with the touch screen small beside it, or the two side by side. */
    const val LAYOUT_STACKED = 0
    const val LAYOUT_LARGE_SMALL = 2
    const val LAYOUT_SIDE_BY_SIDE = 3

    /** Once per process, before anything else: Azahar's user folder ([N3dsSaves.root]). */
    fun init(userDir: String): Boolean {
        N3dsAndroidUtils.root = userDir
        return init(userDir, N3dsAndroidUtils::class.java)
    }

    @JvmStatic private external fun init(userDir: String, utils: Class<*>): Boolean
    /** The cart at [path] read without booting it: "status, program id, title" between tabs. */
    @JvmStatic external fun probe(path: String): String?
    /** The main (0) or second (1) surface; null when it goes away. Two at boot = top screen + touch screen apart. */
    @JvmStatic external fun setSurface(which: Int, surface: Surface?)
    /** Boots the cart and runs it on the calling thread until [stop]; Azahar's Core::System::ResultStatus (0 = stopped).
     * [oneSurfaceLayout]: Azahar's Settings::LayoutOption for both screens on the main surface, used when there's no
     * second surface. [useSecond]: the session booted with its own second surface. */
    @JvmStatic external fun run(path: String, oneSurfaceLayout: Int, useSecond: Boolean): Int
    @JvmStatic external fun stop()
    @JvmStatic external fun setPaused(paused: Boolean)
    @JvmStatic external fun setButtons(bits: Int)
    /** The circle pad, -1..1, up positive. */
    @JvmStatic external fun setStick(x: Float, y: Float)
    /** A touch on surface [which] at its pixels; [action] [TOUCH_DOWN] / [TOUCH_MOVE] / [TOUCH_UP]. */
    @JvmStatic external fun touch(which: Int, x: Int, y: Int, action: Int)
    /** Blocking until the game thread has taken / loaded it. */
    @JvmStatic external fun saveState(path: String): Boolean
    @JvmStatic external fun loadState(path: String): Boolean
    /** The 3D picture at [factor] x the 3DS's own resolution (0 = the window's size); from the next boot. */
    @JvmStatic external fun setResolution(factor: Int)
    /** SHADERS > SMOOTHING: Azahar's texture filter ([N3dsLook.textureFilterFor]); at once, on the next frame. */
    @JvmStatic external fun setTextureFilter(filter: Int)
    /** The game's memory: [ranges] as (address, length) pairs, copied one after another between two frames; null without
     * a game. Blocks for up to a frame: never on the UI thread. */
    @JvmStatic external fun readMemory(ranges: IntArray): ByteArray?
    /** [data] into the game's memory at [address] between two frames. */
    @JvmStatic external fun writeMemory(address: Int, data: ByteArray): Boolean
    /** The names of the code modules loaded after the static module at [staticModule], one a line; null without a game.
     * Blocks for up to a frame: never on the UI thread. */
    @JvmStatic external fun modules(staticModule: Int): String?
    /** Percent of real time; 0 = flat out. */
    @JvmStatic external fun setSpeed(percent: Int)
    /** Azahar's own volume slider in thousandths ([n3dsVolume]), 0 while muted. */
    @JvmStatic external fun setVolume(thousandths: Int)
    /** Cheats that are on, each one's code lines joined by newlines (Azahar's own engine reads them); empty = none. */
    @JvmStatic external fun setCheats(codes: Array<String>)
    /** The top screen widened to the main surface's shape while it shows it alone, and the 3D's zoom (1 = the game's
     * own). Off unless asked for. */
    @JvmStatic external fun setWide(expand: Boolean, zoom: Float)
    /** How much wider than 5:3 the top screen is shown now (1 = not widened). */
    @JvmStatic external fun wideFactor(): Float
    /** Whether the next boot swaps in the game's texture pack. */
    @JvmStatic external fun setCustomTextures(on: Boolean)
    /** Frames shown so far on the main surface. */
    @JvmStatic external fun frames(): Long
    @JvmStatic external fun gameFps(): Double
    /** The top screen ([bottom] false) or the touch screen of the next frame at [w] x [h] (ARGB, top row first); null
     * without a running game, while paused, while another is pending or when no frame came within a second. Blocks:
     * never on the UI thread. */
    @JvmStatic external fun screenshot(w: Int, h: Int, bottom: Boolean): IntArray?
}

/**
 * What [N3dsNative.setVolume] takes for the amplitude [gain] (GameVolume's, already an audio taper): Azahar cubes its
 * slider (DspInterface::OutputCallback), so it gets the cube root. Sent as it was, a GAME VOLUME of 45 played at 0.8%.
 */
internal fun n3dsVolume(gain: Float): Int = Math.round(Math.cbrt(gain.coerceIn(0f, 1f).toDouble()) * 1000).toInt()

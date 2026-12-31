package com.pokedaisy.app

import android.content.Context
import java.io.File

/**
 * Features merged but not shown to players yet. Each is off unless one of these turns it on:
 *
 * - **the build**: `./gradlew assembleDebug -Ppokedaisy.screenScraper=true`, or `pokedaisy.screenScraper=true` in the
 *   untracked local.properties (app/build.gradle.kts writes it into [BuildConfig]);
 * - **a marker file on the device**, for an APK already installed (any build, no reinstall):
 *   `adb shell mkdir -p /sdcard/Android/data/com.ropeaway.app/files/features` then
 *   `adb shell touch /sdcard/Android/data/com.ropeaway.app/files/features/screenscraper`; delete the file to turn it off.
 *   Read each time a screen asks, so it takes effect on the next library menu.
 */
object FeatureFlags {
    /**
     * ScreenScraper: game media for the library and the launcher, Settings > ScreenScraper, setup's GAME MEDIA step and
     * the update's "set it up?" popup. Off until the app has its own developer login (every call needs one); marker
     * `screenscraper`. Read into [ScreenScraperClient.enabled] when the process and the library start.
     */
    fun screenScraper(context: Context): Boolean = BuildConfig.FEATURE_SCREENSCRAPER || marker(context, "screenscraper")

    /** CO-OP: the link to a paired partner, its Settings group and invite links. Off until it ships; marker `coop`. */
    fun coop(context: Context): Boolean = BuildConfig.FEATURE_COOP || marker(context, "coop")

    /**
     * 3DS games on Azahar (the n3ds module, [com.pokedaisy.app.n3ds.N3dsNative]): only in a build with `-Ppokedaisy.n3ds=true`
     * (the release build has it; the module is many minutes of native build, so everyday builds leave it out), and only
     * on Android 10+, which Azahar needs. No marker: the library has to be in the APK.
     */
    fun n3ds(): Boolean = n3dsInApk() && android.os.Build.VERSION.SDK_INT >= 29

    /** The 3DS player is in this APK, whatever this device's Android (the library says which of the two a cart lacks). */
    fun n3dsInApk(): Boolean = BuildConfig.FEATURE_N3DS

    /** The second 3DS core, Azahar RF (the n3dsrf module), is in this APK. Offered on an Adreno GPU only
     * ([com.pokedaisy.app.companion.N3dsCore.rfRuns]). */
    fun n3dsRf(): Boolean = n3ds() && BuildConfig.FEATURE_N3DS_RF

    private fun marker(context: Context, name: String): Boolean =
        runCatching { File(File(context.getExternalFilesDir(null) ?: context.filesDir, "features"), name).isFile }.getOrDefault(false)
}

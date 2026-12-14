package com.pokedaisy.app

import android.app.ActivityManager
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.hardware.display.DisplayManager
import android.os.Build
import android.os.Environment
import android.os.StatFs
import android.view.InputDevice
import java.io.File

/**
 * SETUP DOCTOR's facts as this device has them ([SetupDoctor.Facts]): blocking (lists folders, may hash the games it
 * lists), so never on the UI thread. ui-preview has a stand-in (shims/SetupDoctorFacts.kt).
 */
object SetupDoctorFacts {
    private val GBA = setOf("gba")
    private val GB = setOf("gb", "gbc")
    private val DS = setOf("nds")

    /** [sha]: also the SHA-1s of the games with no companion (COPY REPORT). */
    fun gather(context: Context, prefs: Prefs, sha: Boolean, updateAvailable: String?, checkingUpdates: Boolean): SetupDoctor.Facts {
        val home = Environment.getExternalStorageDirectory()?.path
        val folders = prefs.romsFolders.map { path ->
            val f = File(path)
            SetupDoctor.Folder(SetupDoctor.tilde(path, home), f.exists(), f.listFiles() != null)
        }
        val roms = runCatching { RomFolder.libraryRoms(context, prefs) }.getOrDefault(emptyList())
        val unsupported = runCatching { RomFolder.unsupported(context) }.getOrDefault(emptySet())
        val partial = runCatching { RomFolder.partial(context) }.getOrDefault(emptySet())
        fun ext(f: File) = f.name.substringAfterLast('.', "").lowercase()
        val playOnly = roms.filter { it.absolutePath in unsupported }.map { rom ->
            SetupDoctor.Game(
                rom.name, SetupDoctor.tilde(rom.parent.orEmpty(), home),
                // Never a 3DS cart's: gigabytes to read.
                if (sha && !com.pokedaisy.app.n3ds.N3dsCart.isCartName(rom)) runCatching { RomIdentity.sha1(rom) }.getOrNull().orEmpty() else "",
            )
        }
        val covers = File(context.getExternalFilesDir(null) ?: context.filesDir, "covers")
        val withoutCover = roms.count { !File(covers, "${it.name}.png").isFile }
        // SAVES GO beside the game: each game folder must take a file (an SD card's folder may not); else the saves folder.
        val beside = prefs.savesBesideGame
        val saves = if (beside) prefs.romsFolders.map(::File).filter { it.isDirectory }.firstOrNull { !writable(it, make = false) }
            else runCatching { SavesLocation.dir(context, prefs) }.getOrNull()
        val savesWritable = if (beside) saves == null else saves?.let { writable(it) } ?: false
        val free = runCatching {
            val s = StatFs((context.getExternalFilesDir(null) ?: context.filesDir).path)
            s.availableBytes / (1024L * 1024L)
        }.getOrDefault(-1L)
        val pads = InputDevice.getDeviceIds().toList().mapNotNull { InputDevice.getDevice(it) }
            .filter(Controllers::isGamepad).map { it.name }.distinct()
        val gl = (context.getSystemService(Context.ACTIVITY_SERVICE) as ActivityManager).deviceConfigurationInfo.glEsVersion
        val screens = runCatching {
            (context.getSystemService(Context.DISPLAY_SERVICE) as DisplayManager).displays.size
        }.getOrDefault(1)
        return SetupDoctor.Facts(
            folders = folders,
            allFilesAccess = StorageAccess.hasAllFilesAccess(context),
            games = roms.size,
            gba = roms.count { ext(it) in GBA }, gb = roms.count { ext(it) in GB }, ds = roms.count { ext(it) in DS },
            fullySupported = roms.count { it.absolutePath !in unsupported && it.absolutePath !in partial },
            partly = roms.count { it.absolutePath in partial },
            playOnly = playOnly,
            withoutCover = withoutCover,
            coverKeySaved = prefs.steamGridDbApiKey != null || prefs.raWebApiKey != null,
            savesFolder = saves?.path?.let { SetupDoctor.tilde(it, home) }.orEmpty(),
            savesWritable = savesWritable,
            savesCustom = !beside,
            freeMb = free,
            controllers = pads,
            glEs = "OpenGL ES $gl",
            gles3 = GlCaps.gles3(context), gles32 = GlCaps.gles32(context),
            screens = screens,
            fanGamesBuiltIn = File(context.applicationInfo.nativeLibraryDir, "libmkxp-z.so").isFile,
            version = BuildConfig.VERSION_NAME,
            android = "Android ${Build.VERSION.RELEASE} (${Build.MANUFACTURER} ${Build.MODEL})",
            updateAvailable = updateAvailable, checkingUpdates = checkingUpdates,
            raSignedIn = prefs.raUsername != null,
        )
    }

    /** A folder a file can be made in (made and deleted again to know). */
    private fun writable(dir: File, make: Boolean = true): Boolean = runCatching {
        if (make) dir.mkdirs()
        val probe = File(dir, ".ropeaway-doctor-${android.os.Process.myPid()}.tmp")
        probe.writeText("ok")
        probe.delete()
        true
    }.getOrDefault(false)

    /** COPY REPORT: false when the clipboard wouldn't take it. */
    fun copy(context: Context, text: String): Boolean = runCatching {
        (context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager)
            .setPrimaryClip(ClipData.newPlainText("Ropeaway setup report", text))
        true
    }.getOrDefault(false)
}

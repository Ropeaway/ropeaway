package com.pokedaisy.app

import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.pm.ApplicationInfo
import android.content.pm.LauncherApps
import android.content.pm.PackageManager
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.Shader
import android.graphics.drawable.Drawable
import com.pokedaisy.app.LinkedGames.App
import com.pokedaisy.app.LinkedGames.Kind
import com.pokedaisy.app.LinkedGames.Link
import com.pokedaisy.app.LinkedGames.dir
import com.pokedaisy.app.LinkedGames.fileName
import com.pokedaisy.app.LinkedGames.files
import com.pokedaisy.app.LinkedGames.plan
import com.pokedaisy.app.LinkedGames.read
import com.pokedaisy.app.LinkedGames.write
import java.io.File

/** ANDROID GAMES: the device's installed games as [LinkedGames] links, their covers, and opening one. */
object AndroidGames {
    /** An installed app Android marks as a game (its category, or the older game flag). */
    fun isGame(info: ApplicationInfo): Boolean =
        info.category == ApplicationInfo.CATEGORY_GAME || @Suppress("DEPRECATION") (info.flags and ApplicationInfo.FLAG_IS_GAME) != 0

    /** The launchable apps Android marks as games (the manifest's <queries> lets this see launcher apps). */
    fun installedGames(pm: PackageManager): List<App> {
        val main = Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER)
        @Suppress("DEPRECATION")
        val found = runCatching { pm.queryIntentActivities(main, 0) }.getOrDefault(emptyList())
        return found.mapNotNull { r ->
            val a = r.activityInfo ?: return@mapNotNull null
            val info = a.applicationInfo ?: return@mapNotNull null
            if (!isGame(info)) return@mapNotNull null
            App(a.packageName, a.name, r.loadLabel(pm).toString().ifBlank { a.packageName })
        }
    }

    /**
     * ANDROID GAMES: one link (and a cover) for each installed game not linked yet, and the links of games since
     * uninstalled taken away. A link the player made themselves is never removed. True when anything changed.
     */
    fun syncAndroid(context: Context, coverFor: (File) -> File): Boolean {
        val pm = context.packageManager
        val dir = dir(context.filesDir)
        val have = files(context.filesDir).mapNotNull { f -> read(f)?.takeIf { it.kind == Kind.ANDROID && it.auto }?.let { f.name to it.pkg } }.toMap()
        val (add, remove) = plan(installedGames(pm), have, context.packageName)
        for (app in add) {
            val link = Link(Kind.ANDROID, app.title, linkedMapOf("package" to app.pkg, "activity" to app.activity), auto = true)
            val f = write(dir, fileName(Kind.ANDROID, app.pkg), link) ?: continue
            val cover = coverFor(f)
            if (!cover.isFile) runCatching { appIcon(pm, app.pkg)?.let { saveCover(it, cover) } }
        }
        for (name in remove) File(dir, name).delete()
        return add.isNotEmpty() || remove.isNotEmpty()
    }

    /** Removes every link [syncAndroid] made (ANDROID GAMES turned off). */
    fun clearAndroid(filesDir: File): Boolean {
        var any = false
        for (f in files(filesDir)) if (read(f)?.let { it.kind == Kind.ANDROID && it.auto } == true) any = f.delete() || any
        return any
    }

    private fun appIcon(pm: PackageManager, pkg: String): Drawable? = runCatching {
        pm.getApplicationBanner(pkg) ?: pm.getApplicationIcon(pkg)
    }.getOrNull()

    /** Cover size: the 2:3 tile Home draws, once, so scrolling never scales a large picture. */
    private const val COVER_W = 300
    private const val COVER_H = 450

    /** [icon] on a tall card in its own colours (a soft gradient of its average colour), saved as a PNG. */
    internal fun saveCover(icon: Drawable, out: File) {
        val bmp = Bitmap.createBitmap(COVER_W, COVER_H, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(bmp)
        val small = Bitmap.createBitmap(8, 8, Bitmap.Config.ARGB_8888)
        icon.setBounds(0, 0, 8, 8); icon.draw(Canvas(small))
        val tone = average(small)
        val hsv = FloatArray(3).also { Color.colorToHSV(tone, it) }
        val dark = Color.HSVToColor(floatArrayOf(hsv[0], hsv[1].coerceIn(0.25f, 0.7f), 0.28f))
        val light = Color.HSVToColor(floatArrayOf(hsv[0], hsv[1].coerceIn(0.25f, 0.7f), 0.62f))
        canvas.drawRect(0f, 0f, COVER_W.toFloat(), COVER_H.toFloat(), Paint().apply {
            shader = LinearGradient(0f, 0f, 0f, COVER_H.toFloat(), light, dark, Shader.TileMode.CLAMP)
        })
        val side = (COVER_W * 0.7f).toInt()
        val left = (COVER_W - side) / 2
        val top = (COVER_H - side) / 2
        icon.setBounds(left, top, left + side, top + side)
        icon.draw(canvas)
        out.parentFile?.mkdirs()
        val tmp = File(out.parentFile, "${out.name}.tmp")
        tmp.outputStream().use { bmp.compress(Bitmap.CompressFormat.PNG, 100, it) }
        if (!tmp.renameTo(out)) tmp.delete()
    }

    private fun average(b: Bitmap): Int {
        var r = 0L; var g = 0L; var bl = 0L; var n = 0L
        for (y in 0 until b.height) for (x in 0 until b.width) {
            val p = b.getPixel(x, y)
            if (Color.alpha(p) < 128) continue
            r += Color.red(p); g += Color.green(p); bl += Color.blue(p); n++
        }
        return if (n == 0L) Color.rgb(60, 70, 90) else Color.rgb((r / n).toInt(), (g / n).toInt(), (bl / n).toInt())
    }

    // ---- HOME SCREEN MODE ------------------------------------------------------------------------------------------

    /** The parts that make Ropeaway a home screen app: off (disabled) until the player turns HOME SCREEN MODE on, so
     * Android never offers Ropeaway as a home screen by itself. */
    private val HOME_PARTS = listOf("com.pokedaisy.app.HomeScreenActivity", "com.pokedaisy.app.PinShortcutActivity")

    fun homeModeOn(context: Context): Boolean = runCatching {
        context.packageManager.getComponentEnabledSetting(ComponentName(context.packageName, HOME_PARTS[0])) ==
            PackageManager.COMPONENT_ENABLED_STATE_ENABLED
    }.getOrDefault(false)

    fun setHomeMode(context: Context, on: Boolean) {
        val state = if (on) PackageManager.COMPONENT_ENABLED_STATE_ENABLED else PackageManager.COMPONENT_ENABLED_STATE_DEFAULT
        for (part in HOME_PARTS) runCatching {
            context.packageManager.setComponentEnabledSetting(ComponentName(context.packageName, part), state, PackageManager.DONT_KILL_APP)
        }
    }

    /** Ropeaway is the home screen Android uses now (the player picked it in Android's Default apps). */
    fun isDefaultHome(context: Context): Boolean = runCatching {
        val home = Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME)
        @Suppress("DEPRECATION")
        context.packageManager.resolveActivity(home, PackageManager.MATCH_DEFAULT_ONLY)?.activityInfo?.packageName == context.packageName
    }.getOrDefault(false)

    /** Android's own settings (ALL APPS' first row). */
    fun androidSettings(): Intent = Intent(android.provider.Settings.ACTION_SETTINGS).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)

    /** Android's page for picking the home screen app. */
    fun homeSettings(): Intent = Intent(android.provider.Settings.ACTION_HOME_SETTINGS).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)

    /** A shortcut another app asks to pin (Android hands it only to the home screen app): accepted, kept as a link with
     * its icon as the cover. Returns the link's file, null when it isn't a shortcut or couldn't be kept. */
    fun acceptPin(context: Context, intent: Intent, coverFor: (File) -> File): File? {
        val apps = context.getSystemService(LauncherApps::class.java) ?: return null
        val request = runCatching { apps.getPinItemRequest(intent) }.getOrNull() ?: return null
        if (request.requestType != LauncherApps.PinItemRequest.REQUEST_TYPE_SHORTCUT || !request.isValid) return null
        val info = request.shortcutInfo ?: return null
        val title = (info.longLabel ?: info.shortLabel)?.toString()?.trim().orEmpty().ifEmpty { info.id }
        val hint = info.activity?.className.orEmpty()
        val category = LinkedGames.shortcutCategory(info.`package`, hint)
        val link = Link(Kind.SHORTCUT, title, linkedMapOf("package" to info.`package`, "shortcut" to info.id, "category" to category.name))
        val f = write(dir(context.filesDir), fileName(Kind.SHORTCUT, "${info.`package`}-${info.id}"), link) ?: return null
        if (!runCatching { request.accept() }.getOrDefault(false)) { f.delete(); return null }
        runCatching {
            apps.getShortcutIconDrawable(info, context.resources.displayMetrics.densityDpi)?.let { saveCover(it, coverFor(f)) }
        }
        return f
    }

    /** Opens a pinned shortcut's game. False when Ropeaway isn't the home screen now (Android lets only that app open
     * them) or the shortcut is gone. */
    fun startShortcut(context: Context, link: Link): Boolean {
        val apps = context.getSystemService(LauncherApps::class.java) ?: return false
        if (!runCatching { apps.hasShortcutHostPermission() }.getOrDefault(false)) return false
        return runCatching { apps.startShortcut(link.pkg, link.shortcutId, null, null, android.os.Process.myUserHandle()); true }.getOrDefault(false)
    }

    /** ALL APPS: every app with a launcher icon, by name (this one left out). */
    fun launchableApps(context: Context): List<App> {
        val pm = context.packageManager
        val main = Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER)
        @Suppress("DEPRECATION")
        val found = runCatching { pm.queryIntentActivities(main, 0) }.getOrDefault(emptyList())
        return found.mapNotNull { r ->
            val a = r.activityInfo ?: return@mapNotNull null
            if (a.packageName == context.packageName) return@mapNotNull null
            App(a.packageName, a.name, r.loadLabel(pm).toString().ifBlank { a.packageName })
        }.distinctBy { it.pkg to it.activity }.sortedBy { it.title.lowercase() }
    }

    fun openApp(context: Context, app: App): Boolean = runCatching {
        context.startActivity(Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER)
            .setComponent(ComponentName(app.pkg, app.activity))
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED))
        true
    }.getOrDefault(false)

    /** Artemis's packages (ClassicOldSong/moonlight-android: release, root build, debug build). */
    val ARTEMIS = listOf("com.limelight.noir", "com.limelight.root.noir", "com.limelight.noirdebug")
    const val ARTEMIS_RELEASES = "https://github.com/ClassicOldSong/moonlight-android/releases/latest"

    /** The Artemis installed here, null when none (the manifest's <queries> lists its packages). */
    fun artemis(pm: PackageManager): String? = ARTEMIS.firstOrNull { p -> runCatching { pm.getPackageInfo(p, 0) }.isSuccess }

    /** What opens [link]: an Android game's own launcher activity, in its own task; a PC game, Artemis's shortcut
     * screen with the PC's and the game's names (it finds both in its own lists, wakes the PC and starts the game).
     * Null when it can't be opened here. */
    fun intent(pm: PackageManager, link: Link): Intent? = when (link.kind) {
        Kind.SHORTCUT -> null
        Kind.PC -> artemis(pm)?.let { pkg ->
            Intent().setClassName(pkg, "com.limelight.ShortcutTrampoline")
                .putExtra("Name", link.host).putExtra("AppName", link.app.ifEmpty { link.title })
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
        Kind.ANDROID -> {
            val explicit = link.activity.takeIf { it.isNotEmpty() }?.let {
                Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER).setComponent(ComponentName(link.pkg, it))
            }
            val resolved = explicit?.takeIf { i -> runCatching { pm.resolveActivity(i, 0) }.getOrNull() != null }
                ?: pm.getLaunchIntentForPackage(link.pkg)
            resolved?.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED)
        }
    }
}

package com.pokedaisy.app

import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import java.io.File

/** Shim: the desktop render has no installed apps; shots write their own links. */
object AndroidGames {
    fun syncAndroid(context: Context, coverFor: (File) -> File): Boolean = false
    fun clearAndroid(filesDir: File): Boolean = false
    const val ARTEMIS_RELEASES = "https://github.com/ClassicOldSong/moonlight-android/releases/latest"
    fun artemis(pm: PackageManager): String? = null
    fun intent(pm: PackageManager, link: LinkedGames.Link): Intent? = null
    /** Shots set these: HOME SCREEN MODE's switch, and ALL APPS' list. */
    var homeMode = false
    var apps: List<LinkedGames.App> = emptyList()
    fun homeModeOn(context: Context): Boolean = homeMode
    fun setHomeMode(context: Context, on: Boolean) { homeMode = on }
    fun isDefaultHome(context: Context): Boolean = homeMode
    fun homeSettings(): Intent = Intent()
    fun androidSettings(): Intent = Intent()
    fun startShortcut(context: Context, link: LinkedGames.Link): Boolean = false
    fun launchableApps(context: Context): List<LinkedGames.App> = apps
    fun openApp(context: Context, app: LinkedGames.App): Boolean = false
}

/** Shim: Home as the home screen is Home itself in a render. */
class HomeScreenActivity : LibraryActivity()

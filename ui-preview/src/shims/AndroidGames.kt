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
}

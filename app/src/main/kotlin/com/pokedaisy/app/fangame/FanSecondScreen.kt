package com.pokedaisy.app.fangame

import android.app.Activity
import android.app.Application
import android.content.Context
import android.hardware.display.DisplayManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.View
import com.pokedaisy.app.DualScreenPresentation
import com.pokedaisy.app.Prefs
import com.pokedaisy.app.Screens

/**
 * A fan game's companion on the device's second screen (the AYN Thor's, the Retroid Pocket Duo's), for both players
 * ([MkxpCompanion], [SusanooActivity]). It follows [Screens.forGame], as every other game does, so SINGLE SCREEN keeps
 * it to one; it's there only while [activity] shows (HOME gives the second screen back), and it follows a screen plugged
 * in or taken away. Made in the activity's onCreate; [release] in its onDestroy.
 *
 * [content] builds what the second screen shows; [onChange] says when it comes and goes, on the UI thread.
 */
class FanSecondScreen(
    private val activity: Activity,
    private val prefs: Prefs,
    private val content: (Context) -> View,
    private val onChange: (Boolean) -> Unit,
) {
    private val displays = activity.getSystemService(DisplayManager::class.java)
    private var presentation: DualScreenPresentation? = null
    private var shown = false

    private val lifecycle = object : Application.ActivityLifecycleCallbacks {
        override fun onActivityStarted(a: Activity) { if (a === activity) { shown = true; sync() } }
        override fun onActivityStopped(a: Activity) { if (a === activity) { shown = false; sync() } }
        override fun onActivityCreated(a: Activity, b: Bundle?) = Unit
        override fun onActivityResumed(a: Activity) = Unit
        override fun onActivityPaused(a: Activity) = Unit
        override fun onActivitySaveInstanceState(a: Activity, b: Bundle) = Unit
        override fun onActivityDestroyed(a: Activity) = Unit
    }

    private val screens = object : DisplayManager.DisplayListener {
        override fun onDisplayAdded(id: Int) = sync()
        override fun onDisplayRemoved(id: Int) = sync()
        override fun onDisplayChanged(id: Int) = Unit
    }

    init {
        activity.application.registerActivityLifecycleCallbacks(lifecycle)
        displays?.registerDisplayListener(screens, Handler(Looper.getMainLooper()))
    }

    private fun sync() {
        // Never the screen the game itself is on.
        val want = if (shown && !activity.isFinishing) {
            Screens.forGame(activity, prefs)?.takeIf { it.displayId != Screens.displayOf(activity) }
        } else null
        val now = presentation?.takeIf { it.isShowing }?.display
        if (want?.displayId == now?.displayId && (now != null || presentation == null)) return
        presentation?.dismiss()
        presentation = want?.let { display ->
            DualScreenPresentation(activity, display, content).takeIf { p -> runCatching { p.show() }.isSuccess }
        }
        onChange(presentation != null)
    }

    fun release() {
        activity.application.unregisterActivityLifecycleCallbacks(lifecycle)
        displays?.unregisterDisplayListener(screens)
        presentation?.dismiss()
        presentation = null
    }
}

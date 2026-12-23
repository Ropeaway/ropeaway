package com.pokedaisy.app

import android.content.Intent
import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.OnBackPressedCallback
import com.pokedaisy.app.companion.i18n.tr

/**
 * HOME SCREEN MODE: Home as Android's home screen. It lives in its own task, so a game started from it goes to the
 * app's usual task, and pressing Android's home button comes back here while the game waits in Recents. BACK on Home
 * with nothing open stays here (a home screen has nothing behind it). Off until the player turns the mode on
 * ([AndroidGames.setHomeMode]).
 */
class HomeScreenActivity : LibraryActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        // First in, so last asked: Home's own BACK handlers (a window, search, a view) come before it.
        onBackPressedDispatcher.addCallback(object : OnBackPressedCallback(true) { override fun handleOnBackPressed() {} })
        super.onCreate(savedInstanceState)
    }
}

/**
 * A shortcut another app asks to pin (a GeForce NOW game from a shortcut maker, a PC game from Artemis, any app's):
 * Android sends it here only while Ropeaway is the home screen. It becomes a Home tile at once, and this closes.
 */
class PinShortcutActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val covers = java.io.File(getExternalFilesDir(null), "covers").apply { mkdirs() }
        val f = AndroidGames.acceptPin(this, intent) { java.io.File(covers, "${it.name}.png") }
        Toast.makeText(this, if (f != null) tr("Added to Home") else tr("This shortcut couldn't be added"), Toast.LENGTH_SHORT).show()
        if (f != null) runCatching {
            startActivity(Intent(this, HomeScreenActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_SINGLE_TOP))
        }
        finish()
    }
}

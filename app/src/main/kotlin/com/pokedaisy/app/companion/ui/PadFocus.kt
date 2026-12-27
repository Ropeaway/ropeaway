package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.onFocusChanged

/**
 * The D-pad in a top-screen activity made of [OptionRows] pages and [OptionOverlay] pop-ups (SAVE EDITOR): [Host] wraps
 * its content, and the activity asks [take] before a D-pad press goes on to Compose. A pop-up takes the focus as it
 * opens and gives it back to the row that opened it ([OverlayStack]); a page starts on its first row ([FocusStarts]).
 */
class PadFocus {
    private val overlays = OverlayStack()
    private val starts = FocusStarts()
    private var hasFocus = false
    /** The last press asked for the focus: if it still isn't there, the next one goes to Compose rather than ask again. */
    private var asked = false

    /**
     * A D-pad press: true = taken, to put the focus where it starts. That's when nothing has it (a page just opened, or
     * the last press was a touch), or when it's still on the page behind an open pop-up.
     */
    fun take(): Boolean {
        val popup = overlays.entries.lastOrNull()
        val lost = if (popup != null) !popup.focused else !hasFocus
        asked = lost && !asked && starts.focusNewest()
        return asked
    }

    @Composable
    fun Host(content: @Composable () -> Unit) {
        CompositionLocalProvider(LocalOverlayStack provides overlays, LocalFocusStarts provides starts) {
            Box(Modifier.fillMaxSize().onFocusChanged { hasFocus = it.hasFocus }) { content() }
        }
    }
}

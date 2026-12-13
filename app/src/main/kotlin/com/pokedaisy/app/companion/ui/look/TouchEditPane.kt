package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

/**
 * EDIT LAYOUT's bar in a look ([com.pokedaisy.app.companion.ui.TouchLayoutEditor]): one card with the title and
 * Done, the Snap / Hidden / Reset buttons, then the picked control's size and Hide (or how to edit). The controls
 * themselves are dragged on the game behind it.
 */
@Composable
fun LookTouchEditBar(
    look: RopeLook,
    dark: Boolean,
    portrait: Boolean,
    snap: Boolean,
    hiddenCount: Int,
    /** The picked control's name and size in percent, or null when none is picked. */
    picked: Pair<String, Int>?,
    onDone: () -> Unit,
    onSnap: () -> Unit,
    onHidden: () -> Unit,
    onReset: () -> Unit,
    onSmaller: () -> Unit,
    onBigger: () -> Unit,
    onHide: () -> Unit,
) {
    BoxWithConstraints {
        // Small type: the bar sits over the game and must leave the controls room.
        val t = rememberLookTheme(look, dark, 520.dp, 340.dp)
        LookCard(t, Modifier.widthIn(max = 560.dp).fillMaxWidth(), fill = t.c.panel ?: t.c.card) {
            Column(Modifier.padding(t.em * 0.8f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    LookText(
                        t, sentenceCase(if (portrait) tr("EDIT LAYOUT: UPRIGHT") else tr("EDIT LAYOUT: SIDEWAYS")),
                        1.0f, Modifier.weight(1f), bold = true,
                    )
                    LookButton(t, sentenceCase(tk("DONE")), primary = true, onClick = onDone)
                }
                Spacer(Modifier.height(t.em * 0.5f))
                Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.5f)) {
                    LookButton(t, sentenceCase(if (snap) tk("SNAP ON") else tk("SNAP OFF")), primary = false, onClick = onSnap)
                    if (hiddenCount > 0) LookButton(t, sentenceCase(tr("HIDDEN ({0})", hiddenCount)), primary = false, onClick = onHidden)
                    LookButton(t, sentenceCase(tk("RESET")), primary = false, onClick = onReset)
                }
                Spacer(Modifier.height(t.em * 0.5f))
                if (picked != null) {
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(t.em * 0.5f)) {
                        LookText(t, sentenceCase(tr(picked.first)), 0.9f, Modifier.weight(1f), bold = true)
                        LookButton(t, "-", primary = false, onClick = onSmaller)
                        LookText(t, "${picked.second}%", 0.9f, Modifier.width(t.em * 3f))
                        LookButton(t, "+", primary = false, onClick = onBigger)
                        LookButton(t, sentenceCase(tk("HIDE")), primary = false, onClick = onHide)
                    }
                } else {
                    LookText(t, tr("Drag to move. Tap to resize or hide."), 0.85f, color = t.c.muted)
                }
            }
        }
    }
}

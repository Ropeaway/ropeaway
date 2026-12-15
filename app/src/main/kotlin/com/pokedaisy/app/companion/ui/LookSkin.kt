package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import com.pokedaisy.app.companion.ui.look.LookTheme
import com.pokedaisy.app.companion.ui.look.sentenceCase

/*
 * The pixel OPTION windows dressed in a Ropeaway look. Where a screen provides [look.LocalPopupLook] (HOME and SETTINGS
 * in a look), [OptionOverlay] draws the look's card over a dimmed page and provides [LocalLookSkin]; inside it the
 * window's parts ([OptionTitleWindow], [OptionListWindow], [GbaText], [OptionButton], [OptionLine], [OptionTextField],
 * [OptionBadge], [SyncProgressBar]) draw the look's words, rows, buttons and boxes instead of the pixel ones. So every
 * window built from them (GAME INFO, PATCH A ROM, the update offer, WHAT'S NEW, the first-run questions...) wears the
 * look with no window of its own rewritten, and the companion (no look provided) keeps its pixel windows.
 */

/** The look a pop-up's parts draw in, with where its D-pad starts; null = the pixel windows. */
class LookSkin(val t: LookTheme) {
    private var first: FocusRequester? = null
    private var preferred: FocusRequester? = null

    /** A control as it composes: the first one, or the current choice ([current]), takes the focus when it opens. */
    fun register(r: FocusRequester, current: Boolean) {
        if (first == null) first = r
        if (current && preferred == null) preferred = r
    }

    fun start() {
        runCatching { (preferred ?: first)?.requestFocus() }
    }
}

val LocalLookSkin = staticCompositionLocalOf<LookSkin?> { null }

/** [c] (one of the pixel windows' text colours) as the look's: red values in the accent, greys muted, the rest ink. */
internal fun skinColor(t: LookTheme, c: Color): Color = when (c) {
    OptionColors.value, OptionColors.newBadge -> t.c.accent
    OptionColors.muted -> t.c.muted
    OptionColors.badgeText -> t.c.onAccent
    else -> t.c.ink
}

/** A pixel text's size in the look: the smaller text (subtitles, values) smaller. */
@Composable
internal fun skinSize(m: GbaTextMetrics): Float {
    val main = rememberGbaTextMetrics()
    return if (m.lineHeight < main.lineHeight * 0.9f) 0.8f else 0.95f
}

@Composable
internal fun SkinText(skin: LookSkin, text: String, color: Color, m: GbaTextMetrics, modifier: Modifier, maxLines: Int, bold: Boolean = false) {
    val t = skin.t
    val fg = skinColor(t, color)
    androidx.compose.foundation.text.BasicText(
        text = skinCase(text),
        modifier = modifier,
        style = TextStyle(
            color = fg, fontFamily = t.font,
            fontWeight = if (bold || fg == t.c.accent) FontWeight.SemiBold else FontWeight.Normal,
            fontSize = skinSp(t, skinSize(m) * t.c.look.fontScale), lineHeight = skinSp(t, skinSize(m) * 1.35f),
        ),
        maxLines = maxLines, overflow = TextOverflow.Ellipsis,
    )
}

/** The pixel windows' CAPITALS in sentence case, leaving sizes, versions and short codes ("32 MB", "BPS") as they are. */
internal fun skinCase(s: String): String =
    if (s.any { it.isDigit() } || s.split(' ').none { w -> w.count { it.isLetter() } >= 4 }) s else sentenceCase(s)

@Composable
internal fun skinSp(t: LookTheme, em: Float) = with(androidx.compose.ui.platform.LocalDensity.current) { (t.em * em).toSp() }

@Composable
internal fun SkinButton(skin: LookSkin, label: String, primary: Boolean, enabled: Boolean, current: Boolean, modifier: Modifier, onClick: () -> Unit) {
    val self = remember { FocusRequester() }
    if (enabled) skin.register(self, current)
    com.pokedaisy.app.companion.ui.look.LookUi.Button(
        skin.t, sentenceCase(label), primary,
        modifier.width(androidx.compose.foundation.layout.IntrinsicSize.Max).focusRequester(self).alpha(if (enabled) 1f else 0.5f), fill = true,
        onClick = { if (enabled) onClick() },
    )
}

@Composable
internal fun SkinBadge(skin: LookSkin, text: String, modifier: Modifier) {
    val t = skin.t
    Box(modifier.clip(RoundedCornerShape(t.em * 0.6f)).background(t.c.accent).padding(horizontal = t.em * 0.45f, vertical = t.em * 0.05f)) {
        com.pokedaisy.app.companion.ui.look.LookUi.Text(t, sentenceCase(text), 0.65f, color = t.c.onAccent, bold = true)
    }
}

@Composable
internal fun SkinBar(skin: LookSkin, progress: Float) {
    val t = skin.t
    val shape = RoundedCornerShape(t.em * 0.4f)
    Box(Modifier.fillMaxWidth().height(t.em * 0.7f).clip(shape).background(t.c.pageLow).border(maxOf(1f, t.em.value * t.c.edgeW).dp(), t.c.edge, shape)) {
        Box(Modifier.fillMaxWidth(progress.coerceIn(0f, 1f)).height(t.em * 0.7f).background(t.c.accent))
    }
}

private fun Float.dp() = androidx.compose.ui.unit.Dp(this)

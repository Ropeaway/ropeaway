package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.input.VisualTransformation
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.unit.dp

/**
 * GET STARTED in one of Ropeaway's looks, as the desktop draws it (linux/settings_view.c's one-pane page): the bar,
 * the step's title, a line saying which step it is and what it's for, then the step in a card that hugs its rows.
 * Touch needs a way on without a controller, so BACK and NEXT sit at the foot where the desktop prints "A Choose ·
 * B Back".
 */
@Composable
fun LookSetupFrame(
    look: RopeLook,
    dark: Boolean,
    logo: ImageBitmap?,
    title: String,
    hint: String,
    back: String?,
    next: String,
    nextPrimary: Boolean,
    enabled: Boolean,
    onBack: () -> Unit,
    onNext: () -> Unit,
    content: @Composable ColumnScope.(LookTheme) -> Unit,
) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val screenW = maxWidth
        val t = when {
            phone -> rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM)
            maxHeight > maxWidth -> rememberLookTheme(look, dark, maxWidth * UPRIGHT_EM, maxWidth * UPRIGHT_EM)
            else -> rememberLookTheme(look, dark, maxWidth, maxHeight)
        }
        val c = t.c
        Box(Modifier.fillMaxSize().background(Brush.verticalGradient(listOf(c.page, c.pageLow)))) {
            Column(Modifier.fillMaxSize()) {
                Row(
                    Modifier.fillMaxWidth().height(t.em * 2.7f).background(c.bar).padding(horizontal = t.em * 1.2f),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    logo?.let {
                        Image(it, null, Modifier.size(t.em * 1.9f), alpha = if (c.dimArt) 0.82f else 1f)
                        Spacer(Modifier.width(t.em * 0.45f))
                    }
                    LookText(t, "Ropeaway", 1.2f, color = c.onBar, bold = true)
                }
                if (c.barEdge) Box(Modifier.fillMaxWidth().height(maxOf(1f, t.em.value * c.edgeW).dp).background(c.edge))
                val body: @Composable () -> Unit = {
                    Column(Modifier.fillMaxSize().padding(horizontal = t.em * 1.2f)) {
                        Spacer(Modifier.height(t.em * 0.9f))
                        val ink = pageInk(c)
                        LookText(t, sentenceCase(title), 1.55f, color = ink, bold = true)
                        Spacer(Modifier.height(t.em * 0.4f))
                        LookText(t, hint, 0.95f, color = ink, maxLines = if (phone) 6 else 3)
                        Spacer(Modifier.height(t.em * 0.8f))
                        Box(Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.TopCenter) {
                            val wide = !phone && screenW > t.em * 48f
                            LookCard(
                                t, (if (wide) Modifier.widthIn(max = t.em * 46f).fillMaxWidth() else Modifier.fillMaxWidth())
                                    .padding(bottom = t.em * 0.3f),
                                fill = c.panel ?: c.card, shadow = c.panel == null,
                            ) {
                                Column(Modifier.verticalScroll(rememberScrollState()).padding(t.em * 0.7f)) { content(t) }
                            }
                        }
                        Row(
                            Modifier.fillMaxWidth().padding(vertical = t.em * 0.5f),
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            if (back != null) LookButton(t, back, primary = false) { if (enabled) onBack() }
                            Spacer(Modifier.weight(1f))
                            LookButton(t, next, primary = nextPrimary) { if (enabled) onNext() }
                        }
                    }
                }
                if (c.panel != null) { // HANDHELD: the shell round an LCD panel
                    LookCard(t, Modifier.fillMaxSize().padding(t.em * 0.6f), fill = c.panel, radius = t.em * 0.4f, shadow = false) { body() }
                } else body()
            }
        }
    }
}

/** A paragraph inside a setup card: wrapped, muted for the asides. */
@Composable
internal fun LookPara(t: LookTheme, text: String, muted: Boolean = false) {
    LookText(
        t, text, 0.85f, Modifier.padding(start = t.em * 0.8f, end = t.em * 0.8f, bottom = t.em * 0.5f),
        color = t.c.ink, alpha = if (muted) 0.65f else 1f, maxLines = Int.MAX_VALUE,
    )
}

/** A small heading inside a setup card (a group of buttons, the games found). */
@Composable
internal fun LookSubhead(t: LookTheme, text: String) {
    LookText(
        t, sentenceCase(text), 0.8f, Modifier.padding(start = t.em * 0.8f, top = t.em * 0.7f, bottom = t.em * 0.2f),
        bold = true, alpha = 0.67f,
    )
}

/** A one-line text box in the look (a key pasted in). */
@Composable
internal fun LookField(t: LookTheme, value: String, onChange: (String) -> Unit, placeholder: String, modifier: Modifier = Modifier, password: Boolean = false) {
    val c = t.c
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else t.em)
    Box(
        modifier.height(t.em * 1.9f).background(c.page.copy(alpha = 0.12f), shape)
            .border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape).padding(horizontal = t.em * 0.9f),
        contentAlignment = Alignment.CenterStart,
    ) {
        if (value.isEmpty()) LookText(t, placeholder, 0.85f, alpha = 0.5f)
        BasicTextField(
            value, onChange, singleLine = true,
            textStyle = TextStyle(color = c.ink, fontFamily = t.font, fontSize = with(LocalDensity.current) { (t.em * 0.85f * c.look.fontScale).toSp() }),
            cursorBrush = SolidColor(c.accent),
            visualTransformation = if (password) PasswordVisualTransformation() else VisualTransformation.None,
            modifier = Modifier.fillMaxWidth(),
        )
    }
}

/** A rope meter: how far a scan or a cover fetch has got. */
@Composable
internal fun LookProgress(t: LookTheme, fraction: Float) {
    val c = t.c
    val h = t.em * 0.55f
    val shape = RoundedCornerShape(h / 2)
    Box(
        Modifier.padding(horizontal = t.em * 0.8f, vertical = t.em * 0.3f).fillMaxWidth().height(h)
            .background(c.ink.copy(alpha = 0.15f), shape),
    ) {
        Box(Modifier.fillMaxWidth(fraction.coerceIn(0f, 1f)).height(h).background(c.accent, shape))
    }
}

private fun luma(c: androidx.compose.ui.graphics.Color) = 0.299f * c.red + 0.587f * c.green + 0.114f * c.blue

/** Text straight on the page (a title, the step line): the ink, or the card's colour on a dark page with dark ink. */
internal fun pageInk(c: LookColors): androidx.compose.ui.graphics.Color {
    val on = c.panel ?: c.page
    return if (luma(on) < 0.4f && luma(c.ink) < 0.4f) c.card else c.ink
}

package com.pokedaisy.app.companion.ui.look

import android.content.Context
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.setValue
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Shape
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp

/**
 * Ropeaway's three looks (the redesign, the same as the desktop's linux/ui_kit.c): STICKER (sage ground, cream cards,
 * thick ink outlines, hard shadows, Fredoka), HANDHELD (a purple shell round LCD green panels, Pixelify Sans) and
 * NIGHT TRAIL (a dim warm near-black for a dark room, Outfit). Text is sentence case in the look's own font. Every
 * colour and size here matches the desktop's uk_look_for, so the two apps look the same.
 *
 * A look is worn through the THEME setting: its [id] is a ThemeSpec id (Theme.kt's APP_THEMES), so Prefs.appTheme
 * holds it like any theme.
 */
enum class RopeLook(
    val id: Int,
    val label: String,
    /** Font size per em of text size: the desktop kit sizes text by its line (stb_truetype's pixel height, ascent to
     * descent), Compose by the em box, so this is the font's units per em over ascent minus descent. */
    val fontScale: Float,
) {
    STICKER(30, "Sticker", 0.826f),
    HANDHELD(31, "Handheld", 0.833f),
    NIGHT(32, "Night trail", 0.794f);

    companion object {
        /** The look a THEME id is, or null for the older themes (they keep the pixel OPTION look). */
        fun of(themeId: Int): RopeLook? = entries.firstOrNull { it.id == themeId }
            // MY THEMES: a theme of the player's own keeps the look it was made from.
            ?: com.pokedaisy.app.companion.ui.theme.MyThemes.byId(themeId)?.let { t -> entries.firstOrNull { it.id == t.look } }
    }
}

/** One look's colours and shapes. Sizes are in "em", the look's base text size ([ropeEm]). */
data class LookColors(
    val look: RopeLook,
    val page: Color, val pageLow: Color,
    val bar: Color, val onBar: Color,
    /** HANDHELD: the LCD panel inside the shell; null = none. */
    val panel: Color?,
    val card: Color, val ink: Color, val edge: Color,
    val accent: Color, val onAccent: Color,
    val sel: Color, val onSel: Color,
    val muted: Color, val shadow: Color,
    val edgeW: Float, val radius: Float, val shadowX: Float, val shadowY: Float,
    val barEdge: Boolean, val dimArt: Boolean, val lcdArt: Boolean,
)

fun lookColors(look: RopeLook, dark: Boolean): LookColors = when (look) {
    RopeLook.HANDHELD -> LookColors(
        look, page = Color(0xFF6A6399), pageLow = Color(0xFF5C5589),
        bar = Color(0xFF1B2A22), onBar = Color(0xFFCFE8B0), panel = Color(0xFFCFE8B0),
        card = Color(0xFFCFE8B0), ink = Color(0xFF1F3A1C), edge = Color(0xFF1B2A22),
        accent = Color(0xFFD8392F), onAccent = Color.White, sel = Color(0xFF1F3A1C), onSel = Color(0xFFCFE8B0),
        muted = Color(0xFF4D6B45), shadow = Color(0xFF1B2A22),
        edgeW = 0.18f, radius = 0.35f, shadowX = 0f, shadowY = 0f, barEdge = false, dimArt = false, lcdArt = true,
    )
    RopeLook.NIGHT -> LookColors(
        look, page = Color(0xFF13110E), pageLow = Color(0xFF100E0B),
        bar = Color(0xFF13110E), onBar = Color(0xFFD6C9B0), panel = null,
        card = Color(0xFF1E1A15), ink = Color(0xFFD6C9B0), edge = Color(0xFF342C23),
        accent = Color(0xFFB89462), onAccent = Color(0xFF13110E), sel = Color(0xFFB89462), onSel = Color(0xFF13110E),
        muted = Color(0xFF8F826D), shadow = Color.Black,
        edgeW = 0.07f, radius = 0.9f, shadowX = 0f, shadowY = 0f, barEdge = true, dimArt = true, lcdArt = false,
    )
    RopeLook.STICKER -> LookColors(
        look, page = if (dark) Color(0xFF22302A) else Color(0xFFD6E7CF), pageLow = if (dark) Color(0xFF1B2621) else Color(0xFFC9DDC0),
        bar = Color(0xFF8A83B8), onBar = Color.White, panel = null,
        card = Color(0xFFFFFAF0), ink = Color(0xFF1B2A22), edge = Color(0xFF1B2A22),
        accent = Color(0xFFD8392F), onAccent = Color.White, sel = Color(0xFFCFE8B0), onSel = Color(0xFF1B2A22),
        muted = if (dark) Color(0xFFA9B8AE) else Color(0xFF5D6B62), shadow = if (dark) Color(0xFF0B100D) else Color(0xFF1B2A22),
        edgeW = 0.14f, radius = 1.0f, shadowX = 0.22f, shadowY = 0.22f, barEdge = true, dimArt = false, lcdArt = false,
    )
}

/** SETTINGS > MENU SCALE: every [ropeEm] this many percent of the mockups' size (90 to 150), as the desktop's
 * uk_set_scale. Compose state, so the open screens grow or shrink as it changes. */
object RopeScale {
    val CHOICES = listOf(90, 100, 110, 120, 130, 140, 150)
    var percent by androidx.compose.runtime.mutableIntStateOf(100)

    fun set(p: Int) { percent = p.coerceIn(90, 150) }
}

/** A phone's em comes from its width alone (this many widths as the screen size): 2.3, a tenth larger than the
 * mockups' 2.1, since a phone is held closer than a handheld's screen but its text read too small. */
const val PHONE_EM = 2.3f
/** An upright tablet's, the same way (1.45; it was 1.35). */
const val UPRIGHT_EM = 1.45f

/** The look's base text size for a screen of W x H dp: the mockups' proportions (the desktop's uk_em), times
 * MENU SCALE. */
fun ropeEm(w: Dp, h: Dp): Dp {
    val e = minOf(w.value / 50f, h.value / 31f) * RopeScale.percent / 100f
    return maxOf(e, 11f).dp
}

/** The look worn on this screen, with its colours and em. */
data class LookTheme(val c: LookColors, val font: FontFamily, val em: Dp)

val LocalLook = staticCompositionLocalOf<LookTheme?> { null }

/** The look's font (Fredoka, Pixelify Sans or Outfit: bundled, SIL Open Font License), regular and SemiBold. */
fun lookFont(context: Context, look: RopeLook): FontFamily = com.pokedaisy.app.lookFontFamily(
    context,
    when (look) {
        RopeLook.STICKER -> "fredoka"
        RopeLook.HANDHELD -> "pixelify"
        RopeLook.NIGHT -> "outfit"
    },
)

/** A card of the look: hard shadow (STICKER), outline, fill; [content] inside it. */
@Composable
fun LookCard(
    t: LookTheme,
    modifier: Modifier = Modifier,
    fill: Color = t.c.card,
    radius: Dp = t.em * t.c.radius,
    shadow: Boolean = true,
    content: @Composable BoxScope.() -> Unit,
) {
    val shape: Shape = RoundedCornerShape(radius)
    val edge = maxOf(1f, t.em.value * t.c.edgeW).dp
    Box(modifier) {
        if (shadow && t.c.shadowX > 0f) {
            Box(
                Modifier.matchParentSize().offset(t.em * t.c.shadowX, t.em * t.c.shadowY)
                    .clip(shape).background(t.c.shadow),
            )
        }
        Box(
            Modifier.matchParentSize().clip(shape).background(fill).border(edge, t.c.edge, shape),
        )
        Box(Modifier.padding(edge), content = content)
    }
}

/** ALL CAPS text (the app's labels) in sentence case, keeping DS, GBA, TV, button names and words with digits. */
fun sentenceCase(s: String): String {
    if (s.any { it.isLowerCase() }) return s
    val keep = setOf(
        "DS", "3DS", "GBA", "GB", "GBC", "TV", "UI", "FF", "ROM", "ROMS", "RA", "HUD", "PC", "HP", "EXP", "ID", "B", "X", "Y",
        "L", "R", "LB", "RB", "LT", "RT", "USB", "CRT", "LCD", "HDR", "SELECT", "START", "OK", "SGB", "BIOS", "RTC", "IV",
        "IVS", "EV", "EVS", "NPC", "API", "URL", "RPG", "D-PAD", "XBOX", "AI", "ES-DE",
    )
    val out = StringBuilder()
    var first = true
    val word = StringBuilder()
    fun flush() {
        if (word.isEmpty()) return
        val w = word.toString()
        out.append(
            when {
                w.any { it.isDigit() } || w in keep -> w
                first -> w.take(1) + w.drop(1).lowercase()
                else -> w.lowercase()
            },
        )
        first = false
        word.setLength(0)
    }
    for (ch in s) {
        if (ch.isLetterOrDigit() || ch == '-') word.append(ch) else {
            flush(); out.append(ch)
        }
    }
    flush()
    return out.toString()
        // A button's letter stays one: "GBA A", "Turbo B", a name that ends in one ("Hold A").
        .replace(Regex("""(\bGBA|\b[Tt]urbo) a\b"""), "$1 A").replace(Regex(""" a$"""), " A")
        .replace(Regex("""\b[Gg]ame boy\b"""), "Game Boy").replace("Game Boy advance", "Game Boy Advance").replace("Game Boy and color", "Game Boy and Color").replace("Game Boy color", "Game Boy Color").replace("Nintendo switch", "Nintendo Switch").replace(Regex("""\bROMS\b"""), "ROMs")
        .replace("Retroachievements", "RetroAchievements").replace("retroachievements", "RetroAchievements")
        .replace("Steamgriddb", "SteamGridDB").replace("steamgriddb", "SteamGridDB")
        .replace(Regex("""\b[Cc]laude\b"""), "Claude").replace(Regex("""\b[Cc]hatgpt\b"""), "ChatGPT")
        .replace(Regex("""\b[Gg]emini\b"""), "Gemini")
}

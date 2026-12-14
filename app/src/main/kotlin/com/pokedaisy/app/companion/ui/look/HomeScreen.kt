package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ColorFilter
import androidx.compose.ui.graphics.ColorMatrix
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

/* HOME: the game list's front page in Ropeaway's looks, the same as the desktop's (linux/home_screen.c): a large card
 * for the game you're on (box art, where its save is, its tags and words about it, its three save slots and one row of
 * buttons) over shelves of box art (Keep playing, Favorites, one a console). */

enum class HomeTagKind { PLAIN, RED, GREEN, PURPLE, TAN }

data class HomeTag(val label: String, val kind: HomeTagKind)

data class HomeGame(
    val key: String,
    val title: String,
    /** "GBA", "NDS"... */
    val console: String,
    val art: ImageBitmap?,
    val tags: List<HomeTag>,
    /** The no-art card's two colours. */
    val c1: Color = Color(0xFF2F7A55),
    val c2: Color = Color(0xFF7FE0A8),
)

data class HomeSlot(val name: String, val line1: String, val line2: String, val empty: Boolean, val active: Boolean)

data class HomeHero(
    val game: Int,
    /** "Played 2 h ago · GBA romhack · Hoenn" */
    val meta: String,
    /** GAME INFO's synopsis, "" when there's none. */
    val about: String,
    /** Where the save is ("Route 119 · 5 badges"), "" when unknown. */
    val where: String,
    /** The rope meter (badges of 8), null = none. */
    val progress: Float?,
    /** The three save slots, null when the game keeps no slots. */
    val slots: List<HomeSlot>?,
)

data class HomeShelf(val title: String, val why: String, val games: List<Int>)

class HomeModel(
    val games: List<HomeGame>,
    val shelves: List<HomeShelf>,
    val hero: HomeHero?,
    /** Shelves / Grid / List. */
    val view: Int = 0,
    val logo: ImageBitmap? = null,
    /** No games yet: the words in place of the card. */
    val empty: String? = null,
    /** Grid / List: the games shown, in order (indexes into [games]); null = every game. */
    val order: List<Int>? = null,
    /** The collections ("All 28", "GBA 12"...): a rail beside Grid, a row above List. */
    val tabs: List<String> = emptyList(),
    val tab: Int = 0,
)

class HomeActions(
    val onFocus: (Int) -> Unit = {},
    val onPlay: (Int) -> Unit = {},
    val onOptions: (Int) -> Unit = {},
    val onSlot: (Int) -> Unit = {},
    val onEditSave: () -> Unit = {},
    val onBoxArt: () -> Unit = {},
    val onBackUp: () -> Unit = {},
    val onView: (Int) -> Unit = {},
    val onSearch: () -> Unit = {},
    val onSettings: () -> Unit = {},
    val onTab: (Int) -> Unit = {},
    /** The library's tools (Patch a ROM, Link play...): a "Tools" pill in the bar when set. */
    val onTools: (() -> Unit)? = null,
)

/** The look worn on HOME's screen: the look's colours, its font, and the em for a screen that size. */
@Composable
fun rememberLookTheme(look: RopeLook, dark: Boolean, w: Dp, h: Dp): LookTheme {
    val context = LocalContext.current
    return LookTheme(lookColors(look, dark), lookFont(context, look), ropeEm(w, h))
}

@Composable
fun HomeScreen(look: RopeLook, dark: Boolean, model: HomeModel, actions: HomeActions, modifier: Modifier = Modifier) {
    BoxWithConstraints(modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val screenW = maxWidth
        // A phone: em from its width alone, so the card isn't tiny on a tall screen.
        // An upright tablet: em from its width too, a little larger than the width alone gives.
        val upright = !phone && maxHeight > maxWidth
        val t = when {
            phone -> rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM)
            upright -> rememberLookTheme(look, dark, maxWidth * UPRIGHT_EM, maxWidth * UPRIGHT_EM)
            else -> rememberLookTheme(look, dark, maxWidth, maxHeight)
        }
        val c = t.c
        Box(Modifier.fillMaxSize().background(Brush.verticalGradient(listOf(c.page, c.pageLow)))) {
            Column(Modifier.fillMaxSize()) {
                // The bar keeps to the screen's width: at a big MENU SCALE it alone stays the size that fits.
                TopBar(t.copy(em = minOf(t.em, screenW / if (phone) 24f else 37f)), model, actions, phone)
                val pad = t.em * 1.2f
                val inner: @Composable () -> Unit = LookInner@{
                    if (model.view != 0 && model.games.isNotEmpty()) {
                        if (model.view == 1) GridBody(t, model, actions, phone, screenW)
                        else ListBody(t, model, actions, phone || upright, screenW)
                        return@LookInner
                    }
                    LazyColumn(
                        Modifier.fillMaxSize(),
                        contentPadding = PaddingValues(start = pad, end = pad, top = t.em * 0.9f, bottom = t.em * 1.4f),
                        verticalArrangement = Arrangement.spacedBy(t.em * 0.9f),
                    ) {
                        // The categories ("All 28", "GBA 12"...) over the hero: the shelves show the one picked.
                        if (model.tabs.size > 1) item(key = "tabs") { TabRow(t, model, actions) }
                        val hero = model.hero
                        if (hero != null && hero.game in model.games.indices)
                            item(key = "hero") { HeroCard(t, model.games[hero.game], hero, actions, phone || upright, compact = phone) }
                        else if (model.empty != null)
                            item(key = "empty") {
                                LookCard(t, Modifier.fillMaxWidth()) {
                                    LookText(t, model.empty, 1f, Modifier.padding(t.em * 1.2f), maxLines = 4)
                                }
                            }
                        for ((si, shelf) in model.shelves.withIndex()) if (shelf.games.isNotEmpty())
                            item(key = "shelf$si") { ShelfRow(t, model, shelf, actions, screenW) }
                    }
                }
                if (c.panel != null) { // HANDHELD: the shell round an LCD panel
                    LookCard(t, Modifier.fillMaxSize().padding(t.em * 0.6f), fill = c.panel, radius = t.em * 0.4f, shadow = false) {
                        inner()
                    }
                } else inner()
            }
        }
    }
}

@Composable
internal fun LookText(
    t: LookTheme, text: String, sizeEm: Float, modifier: Modifier = Modifier, color: Color = t.c.ink,
    bold: Boolean = false, maxLines: Int = 1, alpha: Float = 1f,
) {
    androidx.compose.foundation.text.BasicText(
        text = text,
        modifier = modifier,
        style = TextStyle(
            color = color.copy(alpha = color.alpha * alpha),
            fontFamily = t.font,
            fontWeight = if (bold) FontWeight.SemiBold else FontWeight.Normal,
            fontSize = emSp(t, sizeEm * t.c.look.fontScale),
            lineHeight = emSp(t, sizeEm * 1.3f),
        ),
        maxLines = maxLines,
        overflow = TextOverflow.Ellipsis,
    )
}

/** SIZE em as text units (dp-sized, so the look keeps its proportions at any font scale). */
@Composable
internal fun emSp(t: LookTheme, size: Float): TextUnit {
    return with(androidx.compose.ui.platform.LocalDensity.current) { (t.em * size).toSp() }
}

@Composable
private fun Pill(
    t: LookTheme, label: String, on: Boolean, onClick: () -> Unit, filled: Boolean = false, h: Dp = t.em * 1.75f,
) {
    val c = t.c
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    val fill = when {
        on -> if (c.look == RopeLook.NIGHT) c.accent else c.sel
        filled -> c.card
        else -> Color.Transparent
    }
    val text = when {
        on -> if (c.look == RopeLook.NIGHT) c.onAccent else c.onSel
        filled -> c.ink
        else -> c.onBar
    }
    Box(
        Modifier.height(h)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, shape) else Modifier)
            .clip(shape).background(fill)
            .then(if (on && c.look == RopeLook.STICKER || filled && c.look != RopeLook.NIGHT) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .clickable(interactionSource = src, indication = null, onClick = onClick)
            .padding(horizontal = t.em * 0.9f),
        contentAlignment = Alignment.Center,
    ) { LookText(t, label, 0.85f, color = text, bold = true) }
}

@Composable
private fun TopBar(t: LookTheme, model: HomeModel, actions: HomeActions, phone: Boolean) {
    val c = t.c
    val h = t.em * 2.7f
    Column {
        Row(
            Modifier.fillMaxWidth().height(h).background(c.bar).padding(horizontal = t.em * 1.2f),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            model.logo?.let {
                Image(it, null, Modifier.size(t.em * 1.9f), alpha = if (c.dimArt) 0.82f else 1f)
                Spacer(Modifier.width(t.em * 0.45f))
            }
            if (!phone) LookText(t, "Ropeaway", 1.2f, color = c.onBar, bold = true)
            Spacer(Modifier.weight(1f))
            val views = listOf("Shelves", "Grid", "List")
            if (!phone) {
                for ((i, v) in views.withIndex())
                    Pill(t, v, model.view == i, { actions.onView(i) })
                Spacer(Modifier.width(t.em * 0.8f))
            } else { // a phone: one pill naming the view, a tap the next
                Pill(t, views[model.view.coerceIn(0, 2)], true, { actions.onView((model.view + 1) % 3) })
                Spacer(Modifier.width(t.em * 0.45f))
            }
            actions.onTools?.let {
                Pill(t, "Tools", false, it, filled = true)
                Spacer(Modifier.width(t.em * 0.45f))
            }
            Pill(t, "Search", false, actions.onSearch, filled = true)
            Spacer(Modifier.width(t.em * 0.45f))
            Pill(t, "Settings", false, actions.onSettings, filled = true)
        }
        if (c.barEdge) Box(Modifier.fillMaxWidth().height(maxOf(1f, t.em.value * c.edgeW).dp).background(c.edge))
    }
}

private fun tagColors(c: LookColors, kind: HomeTagKind): Pair<Color, Color> = when (kind) {
    HomeTagKind.RED -> c.accent to c.onAccent
    HomeTagKind.GREEN -> (if (c.look == RopeLook.NIGHT) Color(0xFF2E3B2A) else Color(0xFFCFE8B0)) to (if (c.look == RopeLook.NIGHT) Color(0xFFB8D49A) else Color(0xFF1B2A22))
    HomeTagKind.PURPLE -> (if (c.look == RopeLook.NIGHT) Color(0xFF3A3450) else Color(0xFF8A83B8)) to (if (c.look == RopeLook.NIGHT) Color(0xFFCFC8F0) else Color.White)
    HomeTagKind.TAN -> (if (c.look == RopeLook.NIGHT) Color(0xFF3A2F22) else Color(0xFFE8CF98)) to (if (c.look == RopeLook.NIGHT) c.accent else Color(0xFF1B2A22))
    HomeTagKind.PLAIN -> c.card to c.ink
}

@Composable
private fun Tag(t: LookTheme, tag: HomeTag) {
    val (fill, text) = tagColors(t.c, tag.kind)
    val shape = RoundedCornerShape(if (t.c.look == RopeLook.HANDHELD) t.em * 0.2f else t.em * 0.6f)
    Box(
        Modifier.clip(shape).background(fill)
            .border(maxOf(1f, t.em.value * t.c.edgeW * 0.8f).dp, if (t.c.look == RopeLook.NIGHT) t.c.edge else t.c.edge, shape)
            .padding(horizontal = t.em * 0.4f, vertical = t.em * 0.1f),
    ) { LookText(t, tag.label, 0.66f, color = text, bold = true) }
}

/** A cover: the art cropped to fill, or a coloured card with the name; the console's badge in the corner. */
@Composable
private fun Cover(t: LookTheme, g: HomeGame, modifier: Modifier, small: Boolean = false) {
    val c = t.c
    val shape = RoundedCornerShape(t.em * c.radius * 0.55f)
    Box(
        modifier.aspectRatio(3f / 4f).clip(shape)
            .background(Brush.linearGradient(listOf(g.c1, g.c2)))
            .border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape),
    ) {
        if (g.art != null) {
            Image(
                g.art, null, Modifier.fillMaxSize(), contentScale = ContentScale.Crop,
                alpha = if (c.dimArt) 0.82f else 1f,
                colorFilter = if (c.lcdArt) ColorFilter.colorMatrix(ColorMatrix().apply { setToSaturation(0.55f) }) else null,
            )
        } else if (small) {
            LookText(t, initialsOf(g.title), 0.6f, Modifier.align(Alignment.Center), color = Color.White, bold = true, maxLines = 1)
        } else {
            LookText(
                t, g.title, 0.62f, Modifier.align(Alignment.BottomStart).padding(t.em * 0.35f),
                color = Color.White, bold = true, maxLines = 4,
            )
        }
        if (g.console.isNotEmpty()) Box(
            Modifier.padding(t.em * 0.35f).clip(RoundedCornerShape(t.em * 0.25f)).background(Color(0xB3000000))
                .padding(horizontal = t.em * 0.3f),
        ) { LookText(t, g.console, 0.55f, color = Color.White, bold = true) }
    }
}

/** A game's name as the looks show it, the same rule as the desktop's home_short_name: less a leading "Pokemon"
 * ("Pokemon - Emerald", "Pokémon Gaia" -> "Emerald", "Gaia"). A name that is only that word is kept whole. */
fun shortGameName(title: String): String {
    val m = Regex("(?iu)^pok[eé]mon[ \\-_:]+").find(title) ?: return title
    val rest = title.substring(m.range.last + 1)
    return rest.ifBlank { title }
}

/** Two letters for a cover too small for the name: skips a leading series word ("Pokemon Gaia" -> "GA"). */
internal fun initialsOf(title: String): String {
    val words = title.split(' ', '-', '_').filter { it.any(Char::isLetterOrDigit) }
    val useful = words.filterNot { it.lowercase().replace("é", "e") == "pokemon" }.ifEmpty { words }
    return when {
        useful.isEmpty() -> "?"
        useful.size == 1 -> useful[0].filter(Char::isLetterOrDigit).take(2).uppercase()
        else -> (useful[0].first { it.isLetterOrDigit() }.toString() + useful[1].first { it.isLetterOrDigit() }).uppercase()
    }
}

@Composable
internal fun Rope(t: LookTheme, frac: Float, modifier: Modifier) {
    val c = t.c
    val h = t.em * 0.7f
    Box(modifier.height(h).clip(RoundedCornerShape(h / 2)).background(Color(0x33000000))) {
        Box(
            Modifier.fillMaxHeight().fillMaxWidth(frac.coerceIn(0f, 1f)).clip(RoundedCornerShape(h / 2))
                .background(
                    Brush.linearGradient(
                        listOf(Color(0xFFE8CF98), Color(0xFFB89462), Color(0xFFE8CF98)),
                        start = androidx.compose.ui.geometry.Offset(0f, 0f),
                        end = androidx.compose.ui.geometry.Offset(18f, 18f),
                        tileMode = androidx.compose.ui.graphics.TileMode.Repeated,
                    ),
                ),
        )
    }
}

@OptIn(ExperimentalFoundationApi::class, androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun HeroCard(t: LookTheme, g: HomeGame, hero: HomeHero, actions: HomeActions, phone: Boolean, compact: Boolean = phone) {
    val c = t.c
    val pad = t.em * 1.1f
    LookCard(t, Modifier.fillMaxWidth()) {
        androidx.compose.foundation.layout.BoxWithConstraints {
        // A big MENU SCALE: the card's room in em, so its parts stack rather than squeeze. Under 15 the cover goes
        // over the words, under 26 the play bar takes the phone's two rows, and the words about the game go beside
        // the name only from 40.
        val room = (maxWidth - pad * 2) / t.em
        val aboutBeside = !phone && room >= 40f
        val compactBar = compact || room < 26f
        Column(Modifier.padding(pad)) {
            Box {
                val texts: @Composable (Modifier) -> Unit = { m ->
                    Column(m) {
                        Row {
                            Column(Modifier.weight(1f)) {
                                LookText(t, hero.meta, 0.8f, color = c.muted, maxLines = 2)
                                LookText(t, g.title, 1.9f, bold = true, maxLines = 3)
                                Spacer(Modifier.height(t.em * 0.2f))
                                androidx.compose.foundation.layout.FlowRow(
                                    horizontalArrangement = Arrangement.spacedBy(t.em * 0.25f),
                                    verticalArrangement = Arrangement.spacedBy(t.em * 0.25f),
                                ) { for (tag in g.tags) Tag(t, tag) }
                            }
                            // The words about the game: beside the name where the card has room.
                            if (aboutBeside && hero.about.isNotEmpty()) {
                                Spacer(Modifier.width(t.em * 2.2f))
                                LookText(t, hero.about, 0.88f, Modifier.widthIn(max = t.em * 22f), color = c.muted, maxLines = 4)
                            }
                        }
                        if (!aboutBeside && hero.about.isNotEmpty()) {
                            Spacer(Modifier.height(t.em * 0.4f))
                            LookText(t, hero.about, 0.88f, color = c.muted, maxLines = 4)
                        }
                        if (hero.where.isNotEmpty() || hero.progress != null) {
                            Spacer(Modifier.height(t.em * 0.45f))
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                if (hero.where.isNotEmpty()) LookText(t, hero.where, 0.8f, color = c.muted)
                                if (hero.progress != null) {
                                    Spacer(Modifier.width(t.em * 0.8f))
                                    Rope(t, hero.progress, Modifier.width(t.em * 10f))
                                }
                            }
                        }
                        if (!phone && !compactBar) {
                            hero.slots?.let { Spacer(Modifier.height(t.em * 0.8f)); SlotCards(t, it, actions) }
                            Spacer(Modifier.height(t.em * 0.8f))
                            PlayBar(t, hero, actions)
                        }
                    }
                }
                if (room < 15f) Column {
                    Cover(t, g, Modifier.width(t.em * 5.5f))
                    Spacer(Modifier.height(t.em * 0.8f))
                    texts(Modifier.fillMaxWidth())
                } else Row {
                    Cover(t, g, Modifier.width(t.em * (if (phone) 5.5f else 8.2f)))
                    Spacer(Modifier.width(t.em * 1.3f))
                    texts(Modifier.weight(1f))
                }
            }
            if (phone || compactBar) {
                hero.slots?.let { Spacer(Modifier.height(t.em * 0.8f)); SlotCards(t, it, actions, phone = compactBar) }
                Spacer(Modifier.height(t.em * 0.8f))
                PlayBar(t, hero, actions, phone = compactBar)
            }
        }
        }
    }
}

@Composable
private fun SlotCards(t: LookTheme, slots: List<HomeSlot>, actions: HomeActions, phone: Boolean = false) {
    val c = t.c
    val chosen = slots.indexOfFirst { it.active }.coerceAtLeast(0)
    Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.5f)) {
        for ((i, s) in slots.withIndex()) {
            if (phone && i != chosen) continue
            val src = androidx.compose.runtime.remember { MutableInteractionSource() }
            val focused by src.collectIsFocusedAsState()
            val shape = RoundedCornerShape(t.em * c.radius * 0.8f)
            val fill = if (s.active) c.sel else if (s.empty) lerpColor(c.card, c.page, 0.5f) else c.card
            val ink = if (s.active) c.onSel else c.ink
            Column(
                Modifier.weight(1f)
                    .then(if (focused) Modifier.border(t.em * 0.22f, c.accent, shape) else Modifier)
                    .clip(shape).background(fill).border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape)
                    .clickable(interactionSource = src, indication = null) { actions.onSlot(if (phone) (i + 1) % slots.size else i) }
                    .padding(horizontal = t.em * 0.6f, vertical = t.em * 0.45f),
            ) {
                Row(verticalAlignment = Alignment.Bottom) {
                    LookText(t, if (phone) "${s.name} of ${slots.size}" else s.name, 0.78f, color = ink, bold = true)
                    if (s.active && !phone) LookText(t, " · selected", 0.66f, color = ink, alpha = 0.8f)
                    if (phone) {
                        Spacer(Modifier.weight(1f))
                        LookText(t, "Next slot ›", 0.72f, color = ink, alpha = 0.8f)
                    }
                }
                LookText(t, s.line1, 0.78f, color = ink, alpha = if (s.empty) 0.66f else 1f)
                LookText(t, s.line2, 0.78f, color = ink, alpha = if (s.empty) 0.6f else 0.75f)
            }
        }
    }
}

private fun lerpColor(a: Color, b: Color, f: Float) = Color(
    a.red + (b.red - a.red) * f, a.green + (b.green - a.green) * f, a.blue + (b.blue - a.blue) * f, 1f,
)

@Composable
internal fun LookButton(t: LookTheme, label: String, primary: Boolean, modifier: Modifier = Modifier, fill: Boolean = false, onClick: () -> Unit) {
    val c = t.c
    val h = t.em * 1.9f
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    val bg = if (primary) c.accent else c.card
    val text = if (primary) c.onAccent else c.ink
    Box(modifier.height(h).then(if (focused) Modifier.border(t.em * 0.22f, c.accent, RoundedCornerShape(h)) .padding(t.em * 0.3f) else Modifier)) {
        Box(Modifier.matchParentSize().shadowShift(c.shadowX, c.shadowY, t).clip(shape).background(if (c.shadowX > 0f) c.shadow else Color.Transparent))
        Box(
            Modifier.height(h).then(if (fill) Modifier.fillMaxWidth() else Modifier).clip(shape).background(bg).border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape)
                .clickable(interactionSource = src, indication = null, onClick = onClick)
                .padding(horizontal = if (fill) t.em * 0.4f else t.em * 1.1f),
            contentAlignment = Alignment.Center,
        ) { LookText(t, label, 0.95f, color = text, bold = true) }
    }
}

private fun Modifier.shadowShift(x: Float, y: Float, t: LookTheme): Modifier = this.offset(t.em * x, t.em * y)

@Composable
private fun PlayBar(t: LookTheme, hero: HomeHero, actions: HomeActions, phone: Boolean = false) {
    val slot = hero.slots?.indexOfFirst { it.active }?.takeIf { it >= 0 }
    if (phone) { // Play across the card, the rest shared out under it
        Column(verticalArrangement = Arrangement.spacedBy(t.em * 0.6f)) {
            LookButton(t, if (slot != null) "Play slot ${slot + 1}" else "Play", true, Modifier.fillMaxWidth(), true) { actions.onPlay(hero.game) }
            Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.5f)) {
                LookButton(t, "Edit save", false, Modifier.weight(1f), true, actions.onEditSave)
                LookButton(t, "Box art", false, Modifier.weight(1f), true, actions.onBoxArt)
                LookButton(t, "Back up", false, Modifier.weight(1f), true, actions.onBackUp)
            }
        }
        return
    }
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f), verticalAlignment = Alignment.CenterVertically) {
        LookButton(t, if (slot != null) "Play slot ${slot + 1}" else "Play", true) { actions.onPlay(hero.game) }
        LookButton(t, "Edit save", false, onClick = actions.onEditSave)
        LookButton(t, "Box art", false, onClick = actions.onBoxArt)
        Spacer(Modifier.weight(1f))
        LookButton(t, "Back up", false, onClick = actions.onBackUp)
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun ShelfRow(t: LookTheme, model: HomeModel, shelf: HomeShelf, actions: HomeActions, width: Dp) {
    val c = t.c
    // As on the desktop: covers a ninth of the width, never under 4.5 em.
    val cw = maxOf(width * 0.11f, t.em * 4.5f)
    Column {
        Row(verticalAlignment = Alignment.Bottom) {
            LookText(t, shelf.title, 1.05f, color = if (c.panel != null) c.ink else c.ink, bold = true)
            Spacer(Modifier.width(t.em * 0.6f))
            LookText(t, shelf.why, 0.75f, color = c.muted)
        }
        Spacer(Modifier.height(t.em * 0.4f))
        LazyRow(horizontalArrangement = Arrangement.spacedBy(t.em * 0.8f)) {
            items(shelf.games, key = { "${shelf.title}:$it" }) { gi ->
                val g = model.games[gi]
                val src = androidx.compose.runtime.remember { MutableInteractionSource() }
                val focused by src.collectIsFocusedAsState()
                LaunchedEffect(focused) { if (focused) actions.onFocus(gi) }
                val on = focused || model.hero?.game == gi
                val shape = RoundedCornerShape(t.em * c.radius * 0.7f)
                Box(
                    Modifier.width(cw)
                        .then(if (on) Modifier.border(t.em * 0.22f, c.accent, shape).padding(t.em * 0.3f) else Modifier.padding(t.em * 0.3f))
                        .combinedClickable(
                            interactionSource = src, indication = null,
                            onLongClick = { actions.onOptions(gi) },
                        ) { if (model.hero?.game == gi) actions.onPlay(gi) else actions.onFocus(gi) },
                ) { Cover(t, g, Modifier.fillMaxWidth()) }
            }
        }
    }
}

// ---------- Grid and List (the desktop's home_screen.c GRID / LIST) ----------

/** Text straight on the page: the ink, or the card's colour on a dark page with dark ink. */
private fun onPage(c: LookColors) = pageInk(c)

@Composable
private fun TabPill(t: LookTheme, label: String, on: Boolean, modifier: Modifier, onClick: () -> Unit) {
    val c = t.c
    val h = t.em * 1.9f
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    val night = c.look == RopeLook.NIGHT
    Box(
        modifier.height(h)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, shape) else Modifier)
            .clip(shape).background(if (on) (if (night) c.accent else c.sel) else Color.Transparent)
            .then(if (on && c.look == RopeLook.STICKER) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .clickable(interactionSource = src, indication = null, onClick = onClick)
            .padding(horizontal = t.em * 0.8f),
        contentAlignment = Alignment.CenterStart,
    ) {
        LookText(t, label, 0.85f, color = if (on) (if (night) c.onAccent else c.onSel) else onPage(c), bold = true, alpha = if (on) 1f else 0.82f)
    }
}

@Composable
private fun TabRow(t: LookTheme, model: HomeModel, actions: HomeActions) {
    if (model.tabs.size < 2) return
    LazyRow(horizontalArrangement = Arrangement.spacedBy(t.em * 0.3f), modifier = Modifier.padding(bottom = t.em * 0.6f)) {
        items(model.tabs.size) { i -> TabPill(t, model.tabs[i], i == model.tab, Modifier) { actions.onTab(i) } }
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun GridBody(t: LookTheme, model: HomeModel, actions: HomeActions, phone: Boolean, screenW: Dp) {
    val c = t.c
    val order = model.order ?: model.games.indices.toList()
    val pad = t.em * 1.2f
    Row(Modifier.fillMaxSize().padding(start = pad, end = pad, top = t.em * 0.9f)) {
        val rail = !phone && model.tabs.size > 1
        if (rail) {
            val rw = (screenW * 0.17f).coerceIn(t.em * 9f, t.em * 13f)
            LazyColumn(Modifier.width(rw).fillMaxHeight(), verticalArrangement = Arrangement.spacedBy(t.em * 0.25f)) {
                items(model.tabs.size) { i -> TabPill(t, model.tabs[i], i == model.tab, Modifier.fillMaxWidth()) { actions.onTab(i) } }
            }
            Spacer(Modifier.width(t.em * 1f))
        }
        Column(Modifier.weight(1f)) {
            if (!rail) TabRow(t, model, actions)
            BoxWithConstraints(Modifier.fillMaxSize()) {
                val w = maxWidth
                val cols = when {
                    phone -> 3
                    w > t.em * 60f -> 7
                    w > t.em * 44f -> 6
                    w > t.em * 30f -> 5
                    else -> 4
                }
                androidx.compose.foundation.lazy.grid.LazyVerticalGrid(
                    androidx.compose.foundation.lazy.grid.GridCells.Fixed(cols),
                    Modifier.fillMaxSize(),
                    contentPadding = PaddingValues(bottom = t.em * 1.4f),
                    horizontalArrangement = Arrangement.spacedBy(t.em * 0.9f),
                    verticalArrangement = Arrangement.spacedBy(t.em * 0.9f),
                ) {
                    items(order.size, key = { model.games[order[it]].key }) { k ->
                        val gi = order[k]
                        val g = model.games[gi]
                        val src = androidx.compose.runtime.remember { MutableInteractionSource() }
                        val focused by src.collectIsFocusedAsState()
                        LaunchedEffect(focused) { if (focused) actions.onFocus(gi) }
                        val on = focused || model.hero?.game == gi
                        val shape = RoundedCornerShape(t.em * c.radius * 0.7f)
                        Column(
                            Modifier.combinedClickable(
                                interactionSource = src, indication = null,
                                onLongClick = { actions.onOptions(gi) },
                            ) { if (model.hero?.game == gi) actions.onPlay(gi) else actions.onFocus(gi) },
                        ) {
                            Box(
                                if (on) Modifier.border(t.em * 0.22f, c.accent, shape).padding(t.em * 0.3f)
                                else Modifier.padding(t.em * 0.3f),
                            ) { Cover(t, g, Modifier.fillMaxWidth()) }
                            LookText(t, g.title, 0.85f, Modifier.padding(horizontal = t.em * 0.3f), color = onPage(c), bold = true, maxLines = 2)
                            LookText(
                                t, listOf(g.console, g.tags.firstOrNull()?.label.orEmpty()).filter { it.isNotEmpty() }.joinToString(" · "),
                                0.72f, Modifier.padding(horizontal = t.em * 0.3f), color = onPage(c), alpha = 0.66f,
                            )
                        }
                    }
                }
            }
        }
    }
}

@OptIn(ExperimentalFoundationApi::class, androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun ListBody(t: LookTheme, model: HomeModel, actions: HomeActions, narrow: Boolean, screenW: Dp) {
    val c = t.c
    val order = model.order ?: model.games.indices.toList()
    val pad = t.em * 1.2f
    Column(Modifier.fillMaxSize().padding(start = pad, end = pad, top = t.em * 0.9f)) {
        TabRow(t, model, actions)
        Row(Modifier.fillMaxSize()) {
            LazyColumn(
                if (narrow) Modifier.fillMaxSize() else Modifier.width(screenW * 0.36f).fillMaxHeight(),
                contentPadding = PaddingValues(bottom = t.em * 1.2f),
            ) {
                items(order.size, key = { model.games[order[it]].key }) { k ->
                    val gi = order[k]
                    ListRow(t, model, model.games[gi], gi, actions)
                }
            }
            if (!narrow) {
                Spacer(Modifier.width(t.em * 1.2f))
                val hero = model.hero
                if (hero != null && hero.game in model.games.indices)
                    ListDetail(t, model.games[hero.game], hero, actions, Modifier.weight(1f).fillMaxHeight().padding(bottom = t.em * 0.9f))
            }
        }
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun ListRow(t: LookTheme, model: HomeModel, g: HomeGame, gi: Int, actions: HomeActions) {
    val c = t.c
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    LaunchedEffect(focused) { if (focused) actions.onFocus(gi) }
    val on = model.hero?.game == gi
    val night = c.look == RopeLook.NIGHT
    val rad = if (c.look == RopeLook.HANDHELD) t.em * 0.25f else t.em * 0.6f
    val shape = RoundedCornerShape(rad)
    val ink = if (on) (if (night) c.ink else c.onSel) else onPage(c)
    Row(
        Modifier.fillMaxWidth().padding(vertical = t.em * 0.1f)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, RoundedCornerShape(rad + t.em * 0.2f)).padding(t.em * 0.2f) else Modifier)
            .clip(shape).background(if (on) (if (night) lerpColor(c.card, c.accent, 0.3f) else c.sel) else Color.Transparent)
            .combinedClickable(interactionSource = src, indication = null, onLongClick = { actions.onOptions(gi) }) {
                if (on) actions.onPlay(gi) else actions.onFocus(gi)
            }
            .padding(horizontal = t.em * 0.5f, vertical = t.em * 0.3f),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Cover(t, g.copy(console = ""), Modifier.width(t.em * 1.65f), small = true)
        Spacer(Modifier.width(t.em * 0.6f))
        Column(Modifier.weight(1f)) {
            LookText(t, g.title, 0.9f, color = ink, bold = true, maxLines = 2)
            Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.2f)) { for (tag in g.tags.take(3)) Tag(t, tag) }
        }
        Spacer(Modifier.width(t.em * 0.5f))
        LookText(t, g.console, 0.75f, color = ink, bold = true, alpha = 0.7f)
    }
}

@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun ListDetail(t: LookTheme, g: HomeGame, hero: HomeHero, actions: HomeActions, modifier: Modifier) {
    val c = t.c
    LookCard(t, modifier) {
        Column(Modifier.fillMaxSize().padding(t.em * 1.1f)) {
            Row {
                Cover(t, g, Modifier.width(t.em * 8f))
                Spacer(Modifier.width(t.em * 1f))
                Column(Modifier.weight(1f)) {
                    LookText(t, hero.meta, 0.78f, color = c.muted, maxLines = 2)
                    LookText(t, g.title, 1.6f, bold = true, maxLines = 3)
                    Spacer(Modifier.height(t.em * 0.15f))
                    androidx.compose.foundation.layout.FlowRow(
                        horizontalArrangement = Arrangement.spacedBy(t.em * 0.25f),
                        verticalArrangement = Arrangement.spacedBy(t.em * 0.25f),
                    ) { for (tag in g.tags) Tag(t, tag) }
                    if (hero.about.isNotEmpty()) {
                        Spacer(Modifier.height(t.em * 0.35f))
                        LookText(t, hero.about, 0.85f, maxLines = 5)
                    }
                    if (hero.where.isNotEmpty()) LookText(t, hero.where, 0.78f, color = c.muted)
                    hero.progress?.let { Spacer(Modifier.height(t.em * 0.2f)); Rope(t, it, Modifier.width(t.em * 14f)) }
                }
            }
            Spacer(Modifier.weight(1f))
            hero.slots?.let {
                LookText(t, "Saves", 1f, bold = true)
                Spacer(Modifier.height(t.em * 0.3f))
                SlotCards(t, it, actions)
                Spacer(Modifier.height(t.em * 0.8f))
            }
            PlayBar(t, hero, actions)
        }
    }
}

/** A look in miniature (PICK A LOOK's cards): its page, a card with the name, two tags and a Play button. */
@Composable
fun LookSample(look: RopeLook, dark: Boolean = false) {
    val t = LookTheme(lookColors(look, dark), lookFont(LocalContext.current, look), 8.dp)
    val c = t.c
    Box(Modifier.fillMaxSize().background(Brush.verticalGradient(listOf(c.page, c.pageLow))).padding(t.em * 0.9f)) {
        LookCard(t, Modifier.fillMaxSize(), fill = c.panel ?: c.card) {
            Column(Modifier.padding(t.em * 0.9f), verticalArrangement = Arrangement.spacedBy(t.em * 0.45f)) {
                LookText(t, look.label, 1.6f, bold = true)
                Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.3f)) {
                    Tag(t, HomeTag("Hard", HomeTagKind.RED))
                    Tag(t, HomeTag("Realmon", HomeTagKind.GREEN))
                }
                Rope(t, 0.5f, Modifier.width(t.em * 9f))
                LookButton(t, "Play", true) {}
            }
        }
    }
}

package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.gestures.animateScrollBy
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
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.verticalScroll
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
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.luminance
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.ui.focus.focusRequester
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
    /** A game the player hasn't got (ORIGINALS' Complete look): drawn faded, nothing to play. */
    val dim: Boolean = false,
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
    /** Edit save on the Play bar: off for a game the save editor can't read (a 3DS game). */
    val editSave: Boolean = true,
    /** The Play bar: off for a game not in the folder (ORIGINALS' Complete look). */
    val bar: Boolean = true,
    /** Back up on the Play bar: off for a game whose save another app keeps (a Switch game, in Peanuts Native). */
    val backUp: Boolean = true,
)

/** [showAll]: the shelf ends in "Show all", which opens its games in Grid or List. */
data class HomeShelf(
    val title: String, val why: String, val games: List<Int>, val showAll: Boolean = false,
    /** PLAY ORDER's phase: the band's colour behind the shelf, null = none. */
    val tint: Color? = null,
    /** PLAY ORDER: the first cover's place in the order (each cover numbered from it), 0 = no numbers. */
    val numberFrom: Int = 0,
)

/** A group in Grid / List (SORT AND GROUP's group by): its header folds it away; [games] is empty while folded. */
class HomeSection(val title: String, val count: Int, val collapsed: Boolean, val games: List<Int>)

/** A row of the Sort and group sheet: its words over its chips ([title] null = the Done row). */
class HomeSheetRow(val title: String?, val chips: List<String>, val on: List<Boolean>)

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
    /** Grid / List grouped: the groups in order (in place of [order]); empty = not grouped. */
    val sections: List<HomeSection> = emptyList(),
    /** The controls' words: "Sort: Name, A to Z", "Sort: Name", "Group: Platform", "Filter: Hard". */
    val sortLabel: String = "Sort",
    val sortShort: String = "Sort",
    val groupLabel: String = "Group",
    val filterLabel: String = "Filter",
    val filtered: Boolean = false,
    /** A shelf's Show all: the group to scroll to (-1 none), and a token that changes with each jump. */
    val jumpSection: Int = -1,
    val jumpToken: Int = 0,
    /** The Sort and group sheet, null while it's shut. */
    val sheet: List<HomeSheetRow>? = null,
    /** The sheet's title: "Sort and group" or "Filter". */
    val sheetTitle: String = "Sort and group",
    /** The controller's buttons along the foot ("A Play · X Options..."), null with no controller attached. */
    val hint: String? = null,
    /** SHELF LOOK: CARTRIDGES, the shelves' games as their console's cartridge on a plank ([Cart]). */
    val carts: Boolean = false,
)

/** The game tile the D-pad was last on: a window over HOME (a game's menu, Rename) gives the focus back to it when it
 * closes, rather than dropping it (the next D-pad press started over at the top). */
class HomeFocusMemo {
    var last: androidx.compose.ui.focus.FocusRequester? = null

    fun restore() {
        runCatching { last?.requestFocus() }
    }
}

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
    /** Sort, Group or Filter (0, 1, 2) tapped: the sheet opens at that row. */
    val onControl: (Int) -> Unit = {},
    /** A group's header in Grid / List: folds it away or back. */
    val onSection: (Int) -> Unit = {},
    /** A shelf's Show all. */
    val onShowAll: (Int) -> Unit = {},
    /** A chip in the sheet (row, chip). */
    val onSheetPick: (Int, Int) -> Unit = { _, _ -> },
    val onSheetClose: () -> Unit = {},
    val focusMemo: HomeFocusMemo? = null,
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
            // MY LOOK > APP BACKGROUND: the player's own picture behind Home.
            LookPictures.appPicture?.let { LookPicture(it) }
            Column(Modifier.fillMaxSize()) {
                // The bar keeps to the screen's width: at a big MENU SCALE it alone stays the size that fits.
                TopBar(t.copy(em = minOf(t.em, screenW / if (phone) 24f else 37f)), model, actions, phone)
                if (model.games.isNotEmpty() || model.filtered) ControlRow(t, model, actions, compact = phone || upright)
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
                            item(key = "shelf$si") { ShelfRow(t, model, si, shelf, actions, screenW) }
                    }
                }
                Box(Modifier.weight(1f).fillMaxWidth()) {
                    if (c.panel != null) { // HANDHELD: the shell round an LCD panel
                        LookCard(t, Modifier.fillMaxSize().padding(t.em * 0.6f), fill = c.panel, radius = t.em * 0.4f, shadow = false) {
                            inner()
                        }
                    } else inner()
                }
                // A controller's buttons, under it all as on the desktop (linux/home_screen.c's foot line).
                model.hint?.let { hint ->
                    LookText(
                        t, hint, 0.72f, Modifier.fillMaxWidth().padding(horizontal = t.em * 1.2f, vertical = t.em * 0.45f),
                        color = if (c.look == RopeLook.HANDHELD) Color(0xFFCFE8B0) else onPage(c), alpha = 0.75f, maxLines = 2,
                    )
                }
            }
            model.sheet?.let { SortSheet(t, model.sheetTitle, it, actions, screenW) }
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
internal fun Pill(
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

/** A cover's shape: 2:3, SteamGridDB's tall grid (600x900), so a full cover shows whole (the desktop's too). */
internal const val COVER_ASPECT = 2f / 3f

/** How [art] fills a [COVER_ASPECT] cover: a tall cover (near 2:3) fills it, anything else (a square box, a wide
 * banner) is shown whole on the game's colours, never cut. */
internal fun coverScale(art: ImageBitmap): ContentScale =
    if (kotlin.math.abs(art.width.toFloat() / art.height / COVER_ASPECT - 1f) > 0.12f) ContentScale.Fit else ContentScale.Crop

/** A cover: the art ([coverScale]), or a coloured card with the name; the console's badge in the corner. */
@Composable
private fun Cover(t: LookTheme, g: HomeGame, modifier: Modifier, small: Boolean = false) {
    val c = t.c
    val shape = RoundedCornerShape(t.em * c.radius * 0.55f)
    Box(
        modifier.aspectRatio(COVER_ASPECT).clip(shape)
            .background(Brush.linearGradient(listOf(g.c1, g.c2)))
            .border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape),
    ) {
        if (g.art != null) {
            Image(
                g.art, null, Modifier.fillMaxSize(), contentScale = coverScale(g.art),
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
        if (g.dim) Box(Modifier.matchParentSize().background(c.page.copy(alpha = 0.59f)))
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
    if (!hero.bar) return
    if (phone) { // Play across the card, the rest shared out under it
        Column(verticalArrangement = Arrangement.spacedBy(t.em * 0.6f)) {
            LookButton(t, "Play", true, Modifier.fillMaxWidth(), true) { actions.onPlay(hero.game) }
            Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.5f)) {
                if (hero.editSave) LookButton(t, "Edit save", false, Modifier.weight(1f), true, actions.onEditSave)
                LookButton(t, "Box art", false, Modifier.weight(1f), true, actions.onBoxArt)
                if (hero.backUp) LookButton(t, "Back up", false, Modifier.weight(1f), true, actions.onBackUp)
            }
        }
        return
    }
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f), verticalAlignment = Alignment.CenterVertically) {
        LookButton(t, "Play", true) { actions.onPlay(hero.game) }
        if (hero.editSave) LookButton(t, "Edit save", false, onClick = actions.onEditSave)
        LookButton(t, "Box art", false, onClick = actions.onBoxArt)
        Spacer(Modifier.weight(1f))
        if (hero.backUp) LookButton(t, "Back up", false, onClick = actions.onBackUp)
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun ShelfRow(t: LookTheme, model: HomeModel, si: Int, shelf: HomeShelf, actions: HomeActions, width: Dp) {
    val c = t.c
    // As on the desktop: covers a ninth of the width, never under 4.5 em.
    val cw = maxOf(width * 0.11f, t.em * 4.5f)
    // PLAY ORDER: a band of the phase's colour behind the shelf, fading out to the right, as the desktop's.
    val band = shelf.tint?.let { tint ->
        Modifier.clip(RoundedCornerShape(t.em * c.radius * 0.6f))
            .background(Brush.horizontalGradient(listOf(tint.copy(alpha = 0.6f), tint.copy(alpha = 0.12f))))
            .padding(horizontal = t.em * 0.6f, vertical = t.em * 0.45f)
    } ?: Modifier
    Column(band) {
        Row(verticalAlignment = Alignment.Bottom) {
            LookText(t, shelf.title, 1.05f, color = if (c.panel != null) c.ink else c.ink, bold = true)
            Spacer(Modifier.width(t.em * 0.6f))
            LookText(t, shelf.why, 0.75f, Modifier.weight(1f, fill = false), color = if (shelf.tint != null) c.ink.copy(alpha = 0.8f) else c.muted, maxLines = 1)
            if (shelf.showAll) {
                Spacer(Modifier.weight(1f))
                Pill(t, "Show all", false, { actions.onShowAll(si) }, filled = true, h = t.em * 1.5f)
            }
        }
        Spacer(Modifier.height(t.em * 0.4f))
        LazyRow(horizontalArrangement = Arrangement.spacedBy(t.em * 0.8f), verticalAlignment = Alignment.Bottom) {
            items(shelf.games, key = { "${shelf.title}:$it" }) { gi ->
                val g = model.games[gi]
                val src = androidx.compose.runtime.remember { MutableInteractionSource() }
                val focused by src.collectIsFocusedAsState()
                val req = androidx.compose.runtime.remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(focused) { if (focused) { actions.onFocus(gi); actions.focusMemo?.last = req } }
                val on = focused || model.hero?.game == gi
                val shape = RoundedCornerShape(t.em * c.radius * 0.7f)
                Box(
                    Modifier.width(cw)
                        .then(if (on && !model.carts) Modifier.border(t.em * 0.22f, c.accent, shape).padding(t.em * 0.3f) else Modifier.padding(t.em * 0.3f))
                        .focusRequester(req).combinedClickable(
                            interactionSource = src, indication = null,
                            onLongClick = { actions.onOptions(gi) },
                        ) { if (model.hero?.game == gi) actions.onPlay(gi) else actions.onFocus(gi) },
                ) {
                    if (model.carts) Cart(t, g, on, Modifier.fillMaxWidth()) else Cover(t, g, Modifier.fillMaxWidth())
                    if (shelf.numberFrom > 0) Box( // PLAY ORDER: its place, on a chip of the phase's colour
                        Modifier.align(Alignment.TopEnd).padding(t.em * 0.3f).clip(RoundedCornerShape(t.em))
                            .background((shelf.tint ?: Color.Black).copy(alpha = 0.92f)).padding(horizontal = t.em * 0.4f),
                    ) { LookText(t, "${shelf.numberFrom + shelf.games.indexOf(gi)}", 0.8f, color = Color.White, bold = true) }
                }
            }
            if (shelf.showAll) item(key = "${shelf.title}:all") {
                ShowAllTile(t, shelf, Modifier.width(cw), if (model.carts) 1f / CART_H else COVER_ASPECT) { actions.onShowAll(si) }
            }
        }
        if (model.carts) Plank(t, Modifier.offset(y = -t.em * 0.3f))
    }
}

/* SHELF LOOK > CARTRIDGES, as the desktop's home_screen.c cart(): a game as its console's cartridge standing on the
 * shelf, its box art as the label. Plain shapes of our own (no maker's marks or mouldings): a tall cart for GB / GBC,
 * a wide one for GBA, a small card for DS (a corner tab for 3DS), a disc in its case for a PC fan game. Each stands on
 * the foot of a slot [CART_H] times its width tall. */
internal const val CART_H = 1.12f

private enum class CartKind(val w: Float, val h: Float, val body: Long) {
    TALL(0.84f, 0.96f, 0xFFB8B5AD), WIDE(1f, 0.64f, 0xFF5A5764), CARD(0.74f, 0.82f, 0xFF34353B),
    CARD_TAB(0.74f, 0.82f, 0xFF3C3D45), DISC(0.94f, 1.02f, 0xFF24262C),
}

private fun cartKind(console: String) = when (console) {
    "GBA", "HACK" -> CartKind.WIDE
    "NDS" -> CartKind.CARD
    "3DS" -> CartKind.CARD_TAB
    "PC", "RPG" -> CartKind.DISC
    else -> CartKind.TALL
}

@Composable
private fun Cart(t: LookTheme, g: HomeGame, on: Boolean, modifier: Modifier) {
    val c = t.c
    val k = cartKind(g.console)
    var body = lerpColor(Color(k.body), g.c1, 0.28f) // each game's cart a shade of its own colour
    if (c.lcdArt) body = lerpColor(body, Color(0xFF1F3A1C), 0.5f)
    if (c.dimArt) body = lerpColor(body, Color.Black, 0.25f)
    val dark = lerpColor(body, Color.Black, 0.45f)
    val light = lerpColor(body, Color.White, 0.22f)
    val onBody = if (body.luminance() > 0.45f) lerpColor(body, Color.Black, 0.7f) else lerpColor(body, Color.White, 0.75f)
    BoxWithConstraints(modifier.aspectRatio(1f / CART_H)) {
        val cw = maxWidth * k.w
        val ch = maxWidth * k.h
        val edge = maxOf(1f, t.em.value * 0.06f).dp
        val rad = cw * 0.06f
        val ring = if (on) Modifier.drawBehind {
            val gap = (t.em * 0.14f).toPx()
            val th = maxOf(2f, (t.em * 0.22f).toPx())
            drawRoundRect(
                c.accent, androidx.compose.ui.geometry.Offset(-gap - th / 2, -gap - th / 2),
                androidx.compose.ui.geometry.Size(size.width + 2 * gap + th, size.height + 2 * gap + th),
                androidx.compose.ui.geometry.CornerRadius(rad.toPx() + gap), style = Stroke(th),
            )
        } else Modifier
        // The focused one lifted off the plank.
        Box(Modifier.align(Alignment.BottomCenter).offset(y = if (on) -t.em * 0.35f else 0.dp).size(cw, ch)) {
            if (k == CartKind.DISC) {
                val dr = cw * 0.4f
                Box(Modifier.offset(cw / 2 - dr, dr * 0.9f - dr).size(dr * 2).clip(CircleShape).background(if (c.dimArt) Color(0xFF8D9096) else Color(0xFFC9CCD3))) {
                    Box(Modifier.align(Alignment.Center).size(dr * 1.44f).clip(CircleShape).background(if (c.dimArt) Color(0xFF9EA2AA) else Color(0xFFE2E5EB))) {
                        Box(Modifier.align(Alignment.Center).size(dr * 0.32f).clip(CircleShape).background(groundOf(c)))
                    }
                }
                val bh = ch - dr * 0.9f
                val m = cw * 0.07f
                Box(Modifier.offset(y = dr * 0.9f).size(cw, bh).then(ring).clip(RoundedCornerShape(rad)).background(dark).padding(edge).clip(RoundedCornerShape(rad)).background(body)) {
                    Box(Modifier.offset(m * 0.45f - edge, m - edge).size(m * 0.5f, bh - m * 2).clip(RoundedCornerShape(m * 0.25f)).background(light))
                    CartLabel(t, g, Modifier.offset(m * 1.6f - edge, m - edge).size(cw - m * 2.6f, bh - m * 2))
                }
            } else {
            if (k == CartKind.CARD_TAB) Box(Modifier.offset(cw * 0.7f, -ch * 0.05f).size(cw * 0.2f, ch * 0.12f).clip(RoundedCornerShape(ch * 0.03f)).background(dark))
            Box(Modifier.size(cw, ch).then(ring).clip(RoundedCornerShape(rad)).background(dark).padding(edge).clip(RoundedCornerShape(rad)).background(body)) {
                Box(Modifier.fillMaxWidth().height(ch * 0.05f).background(light)) // light on its top edge
                when (k) {
                    CartKind.TALL -> {
                        repeat(3) { i -> Box(Modifier.offset(cw * 0.18f, ch * (0.05f + 0.03f * i)).size(cw * 0.64f, edge).background(dark.copy(alpha = 0.65f))) }
                        CartLabel(t, g, Modifier.offset(cw * 0.1f - edge, ch * 0.17f - edge).size(cw * 0.8f, ch * 0.56f).border(edge, dark, RoundedCornerShape(rad * 0.4f)))
                        if (g.art != null) LookText(t, g.title, 0.45f, Modifier.offset(cw * 0.1f - edge, ch * 0.76f).width(cw * 0.8f), color = onBody, bold = true, maxLines = 2)
                    }
                    CartKind.WIDE -> {
                        repeat(3) { i ->
                            Box(Modifier.offset(cw * 0.035f, ch * (0.3f + 0.1f * i)).size(cw * 0.05f, edge).background(dark.copy(alpha = 0.65f)))
                            Box(Modifier.offset(cw * 0.915f - edge * 2, ch * (0.3f + 0.1f * i)).size(cw * 0.05f, edge).background(dark.copy(alpha = 0.65f)))
                        }
                        CartLabel(t, g, Modifier.offset(cw * 0.12f - edge, ch * 0.12f - edge).size(cw * 0.76f, ch * 0.62f).border(edge, dark, RoundedCornerShape(rad * 0.4f)))
                        if (g.art != null) LookText(t, g.title, 0.42f, Modifier.offset(cw * 0.12f - edge, ch * 0.77f).width(cw * 0.76f), color = onBody, bold = true)
                    }
                    else -> { // a card: a ridge along the top, its label over most of the face
                        Box(Modifier.offset(cw * 0.12f, ch * 0.06f).size(cw * 0.5f, ch * 0.04f).background(dark.copy(alpha = 0.7f)))
                        CartLabel(t, g, Modifier.offset(cw * 0.09f - edge, ch * 0.15f - edge).size(cw * 0.82f, ch * 0.76f))
                    }
                }
            }
            }
        }
    }
}

/** A cartridge's label: the art cropped to fill, or the game's colours with its name. */
@Composable
private fun CartLabel(t: LookTheme, g: HomeGame, modifier: Modifier) {
    val c = t.c
    Box(modifier.clip(RoundedCornerShape(t.em * 0.12f)).background(Brush.linearGradient(listOf(g.c1, g.c2)))) {
        if (g.art != null) {
            Image(
                g.art, null, Modifier.fillMaxSize(), contentScale = ContentScale.Crop,
                alpha = if (c.dimArt) 0.82f else 1f,
                colorFilter = if (c.lcdArt) ColorFilter.colorMatrix(ColorMatrix().apply { setToSaturation(0.55f) }) else null,
            )
        } else {
            LookText(t, g.title, 0.5f, Modifier.align(Alignment.BottomStart).padding(t.em * 0.2f), color = Color.White, bold = true, maxLines = 3)
        }
    }
}

/** The plank a shelf of cartridges stands on: its top, then its darker front. */
@Composable
private fun Plank(t: LookTheme, modifier: Modifier) {
    val c = t.c
    var top = lerpColor(c.card, Color(0xFF9A7350), if (c.lcdArt) 0.25f else 0.55f)
    if (c.dimArt) top = lerpColor(top, Color.Black, 0.3f)
    Column(modifier.fillMaxWidth()) {
        Box(Modifier.fillMaxWidth().height(t.em * 0.35f).clip(RoundedCornerShape(t.em * 0.1f)).background(top))
        Box(Modifier.fillMaxWidth().height(t.em * 0.38f).clip(RoundedCornerShape(t.em * 0.12f)).background(lerpColor(top, Color.Black, 0.35f)))
    }
}

/** The tile at a shelf's end: "Show all" and how many, the size of a cover. */
@Composable
private fun ShowAllTile(t: LookTheme, shelf: HomeShelf, modifier: Modifier, aspect: Float = COVER_ASPECT, onClick: () -> Unit) {
    val c = t.c
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(t.em * c.radius * 0.55f)
    Box(
        modifier.then(if (focused) Modifier.border(t.em * 0.22f, c.accent, RoundedCornerShape(t.em * c.radius * 0.7f)) else Modifier)
            .padding(t.em * 0.3f),
    ) {
        Column(
            Modifier.fillMaxWidth().aspectRatio(aspect).clip(shape).background(c.card)
                .border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape)
                .clickable(interactionSource = src, indication = null, onClick = onClick),
            verticalArrangement = Arrangement.Center, horizontalAlignment = Alignment.CenterHorizontally,
        ) {
            LookText(t, "Show all", 0.95f, bold = true)
            LookText(t, shelf.why, 0.72f, color = c.muted)
            Spacer(Modifier.height(t.em * 0.3f))
            Chevron(t, false, c.ink, t.em * 0.9f)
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
                val state = androidx.compose.foundation.lazy.grid.rememberLazyGridState()
                // Grouped: a header item a group (the whole row), then its games; where each header sits.
                val heads = ArrayList<Int>()
                if (model.sections.isNotEmpty()) {
                    var at = 0
                    for (sec in model.sections) { heads += at; at += 1 + sec.games.size }
                }
                LaunchedEffect(model.jumpToken) { heads.getOrNull(model.jumpSection)?.let { state.scrollToItem(it) } }
                androidx.compose.foundation.lazy.grid.LazyVerticalGrid(
                    androidx.compose.foundation.lazy.grid.GridCells.Fixed(cols),
                    Modifier.fillMaxSize(),
                    state = state,
                    contentPadding = PaddingValues(bottom = t.em * 1.4f),
                    horizontalArrangement = Arrangement.spacedBy(t.em * 0.9f),
                    verticalArrangement = Arrangement.spacedBy(t.em * 0.9f),
                ) {
                    val tile: androidx.compose.foundation.lazy.grid.LazyGridScope.(List<Int>) -> Unit = { games ->
                        items(games.size, key = { model.games[games[it]].key }) { k -> GridTile(t, model, games[k], actions) }
                    }
                    if (model.sections.isEmpty()) tile(order)
                    else for ((si, sec) in model.sections.withIndex()) {
                        item(key = "head:${sec.title}", span = { androidx.compose.foundation.lazy.grid.GridItemSpan(maxLineSpan) }) {
                            SectionHeader(t, sec) { actions.onSection(si) }
                        }
                        tile(sec.games)
                    }
                }
                // The group scrolled into: its header pinned at the top.
                if (heads.isNotEmpty()) {
                    val first = state.firstVisibleItemIndex
                    val cur = heads.indexOfLast { it <= first }
                    if (cur >= 0 && (first > heads[cur] || state.firstVisibleItemScrollOffset > 0))
                        SectionHeader(t, model.sections[cur]) { actions.onSection(cur) }
                }
            }
        }
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun GridTile(t: LookTheme, model: HomeModel, gi: Int, actions: HomeActions) {
    val c = t.c
    val g = model.games[gi]
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val req = androidx.compose.runtime.remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(focused) { if (focused) { actions.onFocus(gi); actions.focusMemo?.last = req } }
    val on = focused || model.hero?.game == gi
    val shape = RoundedCornerShape(t.em * c.radius * 0.7f)
    Column(
        Modifier.focusRequester(req).combinedClickable(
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

@OptIn(ExperimentalFoundationApi::class, androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun ListBody(t: LookTheme, model: HomeModel, actions: HomeActions, narrow: Boolean, screenW: Dp) {
    val c = t.c
    val order = model.order ?: model.games.indices.toList()
    val pad = t.em * 1.2f
    Column(Modifier.fillMaxSize().padding(start = pad, end = pad, top = t.em * 0.9f)) {
        TabRow(t, model, actions)
        Row(Modifier.fillMaxSize()) {
            val state = androidx.compose.foundation.lazy.rememberLazyListState()
            // Grouped, the group being read has its header in a strip of its own above the list, so the header takes
            // room instead of lying over the rows (a pinned header used to cover the row under it, the selected one
            // too). In the list the first group has no header row (the strip shows it); each later group's header
            // scrolls up under the strip, and once it is gone the strip names that group.
            val secs = model.sections
            val heads = IntArray(secs.size) // the list item a group's header row is at (-1 for the first group)
            if (secs.isNotEmpty()) {
                heads[0] = -1
                var at = secs[0].games.size
                for (k in 1 until secs.size) { heads[k] = at; at += 1 + secs[k].games.size }
            }
            // The list item a game's row is at, -1 if it has no row (another tab, or its group is folded).
            val rowOf: (Int) -> Int = rowOf@{ gi ->
                if (secs.isEmpty()) return@rowOf order.indexOf(gi)
                for ((k, sec) in secs.withIndex()) {
                    val j = sec.games.indexOf(gi)
                    if (j >= 0) return@rowOf heads[k] + 1 + j
                }
                -1
            }
            LaunchedEffect(model.jumpToken) {
                if (model.jumpSection in secs.indices) state.scrollToItem(heads[model.jumpSection] + 1)
            }
            // The selected row scrolls fully into view whenever it changes (a tap on a half-shown row, a game picked
            // elsewhere, coming back from a game), not only when the pad moves focus onto it.
            val picked = model.hero?.game ?: -1
            LaunchedEffect(picked, order, secs) {
                val idx = rowOf(picked)
                if (idx < 0) return@LaunchedEffect
                androidx.compose.runtime.withFrameNanos { }
                val info = state.layoutInfo
                val row = info.visibleItemsInfo.firstOrNull { it.index == idx }
                val top = info.viewportStartOffset
                val bottom = info.viewportEndOffset - info.afterContentPadding
                when {
                    row == null -> state.scrollToItem(idx)
                    row.offset < top -> state.animateScrollBy((row.offset - top).toFloat())
                    row.offset + row.size > bottom -> state.animateScrollBy((minOf(row.offset - top, row.offset + row.size - bottom)).toFloat())
                }
            }
            Column(if (narrow) Modifier.fillMaxSize() else Modifier.width(screenW * 0.36f).fillMaxHeight()) {
                if (secs.isNotEmpty()) {
                    val cur by androidx.compose.runtime.remember(heads.contentToString()) {
                        androidx.compose.runtime.derivedStateOf {
                            val f = state.firstVisibleItemIndex
                            heads.indices.lastOrNull { heads[it] < f } ?: 0
                        }
                    }
                    val k = cur.coerceIn(secs.indices)
                    SectionHeader(t, secs[k]) { actions.onSection(k) }
                }
                LazyColumn(
                    Modifier.fillMaxWidth().weight(1f),
                    state = state,
                    contentPadding = PaddingValues(bottom = t.em * 1.2f),
                ) {
                    if (secs.isEmpty())
                        items(order.size, key = { model.games[order[it]].key }) { k ->
                            val gi = order[k]
                            ListRow(t, model, model.games[gi], gi, actions)
                        }
                    else for ((si, sec) in secs.withIndex()) {
                        if (si > 0) item(key = "head:${sec.title}") { SectionHeader(t, sec) { actions.onSection(si) } }
                        items(sec.games.size, key = { model.games[sec.games[it]].key }) { k ->
                            val gi = sec.games[k]
                            ListRow(t, model, model.games[gi], gi, actions)
                        }
                    }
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
    val req = androidx.compose.runtime.remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(focused) { if (focused) { actions.onFocus(gi); actions.focusMemo?.last = req } }
    val on = model.hero?.game == gi
    val night = c.look == RopeLook.NIGHT
    val rad = if (c.look == RopeLook.HANDHELD) t.em * 0.25f else t.em * 0.6f
    val shape = RoundedCornerShape(rad)
    val ink = if (on) (if (night) c.ink else c.onSel) else onPage(c)
    Row(
        Modifier.fillMaxWidth().padding(vertical = t.em * 0.1f)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, RoundedCornerShape(rad + t.em * 0.2f)).padding(t.em * 0.2f) else Modifier)
            .clip(shape).background(if (on) (if (night) lerpColor(c.card, c.accent, 0.3f) else c.sel) else Color.Transparent)
            .focusRequester(req).combinedClickable(interactionSource = src, indication = null, onLongClick = { actions.onOptions(gi) }) {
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
        // The buttons are pinned along the card's foot and what's above them scrolls: on a short screen (16:9, the
        // controls row taking a line) the card used to cut the buttons off below its edge.
        // The cover shrinks first, so the saves fit whole above the buttons and nothing needs scrolling on most screens.
        Column(Modifier.fillMaxSize().padding(t.em * 1.1f)) {
        BoxWithConstraints(Modifier.fillMaxWidth().weight(1f)) {
        val room = maxHeight - (if (hero.slots != null) t.em * 7.2f else t.em * 0.5f)
        val coverW = (room * COVER_ASPECT).coerceIn(t.em * 4.5f, t.em * 8f)
        Column(Modifier.fillMaxSize().verticalScroll(androidx.compose.foundation.rememberScrollState())) {
            Row {
                Cover(t, g, Modifier.width(coverW))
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
            Spacer(Modifier.height(t.em * 1f))
            hero.slots?.let {
                LookText(t, "Saves", 1f, bold = true)
                Spacer(Modifier.height(t.em * 0.3f))
                SlotCards(t, it, actions)
            }
        }
        }
            Spacer(Modifier.height(t.em * 0.8f))
            PlayBar(t, hero, actions)
        }
    }
}

// ---------- SORT AND GROUP (the desktop's home_screen.c control_row, section_header, sheet) ----------

/** The page's own colour behind the controls and the headers (opaque, so a pinned header hides what's under it). */
private fun groundOf(c: LookColors) = c.panel ?: c.page

/** A pill's fill when off on a panel (HANDHELD's LCD shows a plain pill otherwise not at all). */
private fun offFill(c: LookColors) = if (c.panel != null) lerpColor(c.panel, c.ink, 0.12f) else c.card

/** Under the bar: "View" and the Shelves / Grid / List switch, then Sort, Group and Filter. A tap on Sort, Group or
 * Filter opens the Sort and group sheet. Scrolls sideways on a narrow screen. */
@Composable
private fun ControlRow(t: LookTheme, model: HomeModel, actions: HomeActions, compact: Boolean) {
    val c = t.c
    val ink = pageInk(c)
    Row(
        Modifier.fillMaxWidth().horizontalScroll(androidx.compose.foundation.rememberScrollState())
            .padding(start = t.em * 1.2f, end = t.em * 1.2f, top = t.em * 0.7f),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        LookText(t, "View", 0.78f, color = ink, alpha = 0.72f)
        Spacer(Modifier.width(t.em * 0.5f))
        Segmented(t, listOf("Shelves", "Grid", "List"), model.view.coerceIn(0, 2)) { actions.onView(it) }
        Spacer(Modifier.width(t.em * 1f))
        val group = if (compact && model.groupLabel == "Group: None") "Group" else model.groupLabel
        val labels = listOf(if (compact) model.sortShort else model.sortLabel, group, model.filterLabel)
        for ((i, label) in labels.withIndex()) {
            ControlPill(t, label, on = i == 2 && model.filtered) { actions.onControl(i) }
            Spacer(Modifier.width(t.em * 0.45f))
        }
    }
}

@Composable
private fun ControlPill(t: LookTheme, label: String, on: Boolean, onClick: () -> Unit) {
    val c = t.c
    val h = t.em * 1.75f
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    val night = c.look == RopeLook.NIGHT
    val fill = if (on) (if (night) c.accent else c.sel) else offFill(c)
    val ink = if (on) (if (night) c.onAccent else c.onSel) else c.ink
    Row(
        Modifier.height(h)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, shape) else Modifier)
            .clip(shape).background(fill)
            .then(if (!night) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .clickable(interactionSource = src, indication = null, onClick = onClick)
            .padding(horizontal = t.em * 0.8f),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        LookText(t, label, 0.82f, color = ink, bold = true)
        Spacer(Modifier.width(t.em * 0.35f))
        Chevron(t, true, ink, t.em * 0.6f)
    }
}

/** One pill split in parts, the part picked filled. */
@Composable
private fun Segmented(t: LookTheme, labels: List<String>, sel: Int, onPick: (Int) -> Unit) {
    val c = t.c
    val h = t.em * 1.75f
    val night = c.look == RopeLook.NIGHT
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    Row(
        Modifier.height(h).clip(shape).background(offFill(c))
            .then(if (!night) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .padding(t.em * 0.15f),
    ) {
        for ((i, label) in labels.withIndex()) {
            val on = i == sel
            val src = androidx.compose.runtime.remember { MutableInteractionSource() }
            val focused by src.collectIsFocusedAsState()
            val inner = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.22f else h / 2)
            Box(
                Modifier.fillMaxHeight()
                    .then(if (focused) Modifier.border(t.em * 0.15f, c.accent, inner) else Modifier)
                    .clip(inner).background(if (on) (if (night) c.accent else c.sel) else Color.Transparent)
                    .clickable(interactionSource = src, indication = null) { onPick(i) }
                    .padding(horizontal = t.em * 0.75f),
                contentAlignment = Alignment.Center,
            ) {
                LookText(t, label, 0.82f, color = if (on) (if (night) c.onAccent else c.onSel) else c.ink, bold = true, alpha = if (on) 1f else 0.8f)
            }
        }
    }
}

/** A small arrow: down when [down], else right. Drawn, so every look's font shows it. */
@Composable
private fun Chevron(t: LookTheme, down: Boolean, color: Color, size: Dp) {
    androidx.compose.foundation.Canvas(Modifier.size(size)) {
        val w = this.size.width
        val sw = maxOf(1.5f, w * 0.16f)
        val p = androidx.compose.ui.graphics.Path()
        if (down) { p.moveTo(w * 0.15f, w * 0.35f); p.lineTo(w * 0.5f, w * 0.7f); p.lineTo(w * 0.85f, w * 0.35f) }
        else { p.moveTo(w * 0.35f, w * 0.15f); p.lineTo(w * 0.7f, w * 0.5f); p.lineTo(w * 0.35f, w * 0.85f) }
        drawPath(p, color, style = androidx.compose.ui.graphics.drawscope.Stroke(sw, cap = androidx.compose.ui.graphics.StrokeCap.Round, join = androidx.compose.ui.graphics.StrokeJoin.Round))
    }
}

/** A group's header in Grid / List: the arrow, the name, how many games, a line under; a tap folds it. */
@Composable
private fun SectionHeader(t: LookTheme, sec: HomeSection, onClick: () -> Unit) {
    val c = t.c
    val ink = pageInk(c)
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    Column(
        Modifier.fillMaxWidth().background(groundOf(c))
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, RoundedCornerShape(t.em * 0.4f)) else Modifier)
            .clickable(interactionSource = src, indication = null, onClick = onClick),
    ) {
        Row(Modifier.padding(vertical = t.em * 0.45f, horizontal = t.em * 0.2f), verticalAlignment = Alignment.CenterVertically) {
            Chevron(t, !sec.collapsed, ink, t.em * 0.8f)
            Spacer(Modifier.width(t.em * 0.4f))
            LookText(t, sec.title, 1f, color = ink, bold = true)
            Spacer(Modifier.width(t.em * 0.6f))
            LookText(t, if (sec.count == 1) "1 game" else "${sec.count} games", 0.75f, color = ink, alpha = 0.66f)
            if (sec.collapsed) {
                Spacer(Modifier.width(t.em * 0.6f))
                LookText(t, "folded", 0.7f, color = ink, alpha = 0.5f)
            }
        }
        Box(Modifier.fillMaxWidth().height(maxOf(1f, t.em.value * 0.06f).dp).background(ink.copy(alpha = 0.25f)))
    }
}

/** Sort and group (Sort by, Order, Group by) or Filter (a row for each of the filter's rows): a card over the screen
 * with a row a choice, then its buttons (Done; Clear all). A tap outside shuts it. */
@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun SortSheet(t: LookTheme, title: String, rows: List<HomeSheetRow>, actions: HomeActions, screenW: Dp) {
    val c = t.c
    Box(
        Modifier.fillMaxSize().background(Color(0x8C000000))
            .clickable(interactionSource = androidx.compose.runtime.remember { MutableInteractionSource() }, indication = null) { actions.onSheetClose() },
        contentAlignment = Alignment.Center,
    ) {
        LookCard(t, Modifier.widthIn(max = minOf(screenW * 0.92f, t.em * 40f)).padding(t.em * 0.6f)) {
            Column(
                Modifier.verticalScroll(androidx.compose.foundation.rememberScrollState())
                    .clickable(interactionSource = androidx.compose.runtime.remember { MutableInteractionSource() }, indication = null) {}
                    .padding(t.em * 1.2f),
                verticalArrangement = Arrangement.spacedBy(t.em * 0.7f),
            ) {
                LookText(t, title, 1.5f, bold = true)
                for ((ri, row) in rows.withIndex()) {
                    if (row.title == null) {
                        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(t.em * 0.5f)) {
                            Spacer(Modifier.weight(1f))
                            // Done first in the list (chip 0), drawn last: the primary button on the right.
                            for (ci in row.chips.indices.reversed())
                                LookButton(t, row.chips[ci], ci == 0) { if (ci == 0) actions.onSheetClose() else actions.onSheetPick(ri, ci) }
                        }
                        continue
                    }
                    Column(verticalArrangement = Arrangement.spacedBy(t.em * 0.35f)) {
                        LookText(t, row.title, 0.85f, color = c.muted, bold = true)
                        androidx.compose.foundation.layout.FlowRow(
                            horizontalArrangement = Arrangement.spacedBy(t.em * 0.35f),
                            verticalArrangement = Arrangement.spacedBy(t.em * 0.35f),
                        ) {
                            for ((ci, chip) in row.chips.withIndex())
                                SheetChip(t, chip, row.on.getOrElse(ci) { false }) { actions.onSheetPick(ri, ci) }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun SheetChip(t: LookTheme, label: String, on: Boolean, onClick: () -> Unit) {
    val c = t.c
    val h = t.em * 1.6f
    val src = androidx.compose.runtime.remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    val night = c.look == RopeLook.NIGHT
    val fill = if (on) (if (night) c.accent else c.sel) else lerpColor(c.panel ?: c.card, c.ink, 0.08f)
    Box(
        Modifier.height(h)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, shape) else Modifier)
            .clip(shape).background(fill)
            .then(if (!night) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .clickable(interactionSource = src, indication = null, onClick = onClick)
            .padding(horizontal = t.em * 0.8f),
        contentAlignment = Alignment.Center,
    ) { LookText(t, label, 0.82f, color = if (on) (if (night) c.onAccent else c.onSel) else c.ink, bold = true) }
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

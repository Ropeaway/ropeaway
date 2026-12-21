package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.focusable
import androidx.compose.foundation.gestures.animateScrollBy
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.verticalScroll
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.input.key.Key
import androidx.compose.ui.input.key.KeyEventType
import androidx.compose.ui.input.key.key
import androidx.compose.ui.input.key.onPreviewKeyEvent
import androidx.compose.ui.input.key.type
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tr
import kotlinx.coroutines.launch
import com.pokedaisy.app.companion.ui.SettingRow
import com.pokedaisy.app.companion.ui.filterRows

/**
 * SETTINGS in one of Ropeaway's looks, as the desktop draws it (linux/settings_view.c): the bar on top, the page's
 * title, the groups down the left as pills and the picked group's settings in a card on the right (label, NEW, value,
 * a chevron for a page). L / R jump a group. A page with no groups (or a phone) shows one pane of rows. Search filters
 * every group's rows, as the pixel page's box did.
 */
@Composable
fun LookSettings(
    look: RopeLook,
    dark: Boolean,
    title: String,
    pageRows: List<SettingRow>,
    logo: ImageBitmap?,
    /** The library's tab: "Games" beside "Settings" in the bar; else a "Back" pill. */
    tab: Boolean,
    onBack: () -> Unit,
    modifier: Modifier = Modifier,
    search: Boolean = true,
    footer: String? = null,
    /** Titles over rows that have [SettingRow.columns] (HOTKEYS: "Controller", "Keyboard"), as written. */
    columnTitles: List<String>? = null,
    /** In place of the rows, what the card shows for the picked group (LICENSES: its text); the rows' group titles
     *  still make the left pane. */
    body: (@Composable (t: LookTheme, group: Int) -> Unit)? = null,
    /** A card beside the rows (TOUCH CONTROLS: the live preview): on the right on a wide screen, above on a phone. */
    aside: (@Composable (t: LookTheme) -> Unit)? = null,
    /** The group picked when the page opens (ui-preview's shots of a later group). */
    initialGroup: Int = 0,
) {
    // Rows before the first group title (TOUCH CONTROLS' layout rows) make a group named after the page, so two panes
    // don't leave them out.
    val rows = if (pageRows.isNotEmpty() && !pageRows[0].header && pageRows.any { it.header })
        listOf(SettingRow(title, null, header = true) {}) + pageRows else pageRows
    BoxWithConstraints(modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val screenW = maxWidth
        val t = when {
            phone -> rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM)
            maxHeight > maxWidth -> rememberLookTheme(look, dark, maxWidth * UPRIGHT_EM, maxWidth * UPRIGHT_EM)
            else -> rememberLookTheme(look, dark, maxWidth, maxHeight)
        }
        val c = t.c
        var query by rememberSaveable { mutableStateOf("") }
        var searching by rememberSaveable { mutableStateOf(false) }
        val groups = rows.indices.filter { rows[it].header }
        var group by rememberSaveable(title) { mutableIntStateOf(initialGroup) }
        if (group >= groups.size) group = 0
        val two = groups.size >= 2 && query.isBlank()
        val shown: List<SettingRow> = when {
            query.isNotBlank() -> filterRows(rows, query)
            two -> {
                val from = groups[group] + 1
                val to = groups.getOrNull(group + 1) ?: rows.size
                rows.subList(from, to)
            }
            else -> rows
        }
        Box(
            Modifier.fillMaxSize().background(Brush.verticalGradient(listOf(c.page, c.pageLow)))
                .onPreviewKeyEvent { e ->
                    if (e.type != KeyEventType.KeyDown || !two) return@onPreviewKeyEvent false
                    when (e.key) {
                        Key.ButtonL1 -> { group = (group - 1 + groups.size) % groups.size; true }
                        Key.ButtonR1 -> { group = (group + 1) % groups.size; true }
                        else -> false
                    }
                },
        ) {
            // MY LOOK > APP BACKGROUND behind SETTINGS too.
            LookPictures.appPicture?.let { LookPicture(it) }
            Column(Modifier.fillMaxSize()) {
                SettingsBar(t, logo, tab, onBack, if (search) ({ searching = !searching; if (!searching) query = "" }) else null, searching)
                val body: @Composable () -> Unit = {
                    Column(Modifier.fillMaxSize().padding(horizontal = t.em * 1.2f)) {
                        Spacer(Modifier.height(t.em * 0.9f))
                        LookText(t, sentenceCase(tr(title)), 1.55f, color = pageInk(c), bold = true)
                        Spacer(Modifier.height(t.em * 0.5f))
                        if (searching) {
                            SearchBox(t, query) { query = it }
                            Spacer(Modifier.height(t.em * 0.6f))
                        }
                        if (two && phone) {
                            // A phone: the groups as a row of pills above the card.
                            LazyRow(horizontalArrangement = Arrangement.spacedBy(t.em * 0.3f)) {
                                itemsIndexed(groups) { i, g -> GroupPill(t, label(rows[g]), i == group, Modifier, rows[g].labelIcon) { group = i } }
                            }
                            Spacer(Modifier.height(t.em * 0.6f))
                        }
                        if (aside != null && phone) {
                            LookCard(t, Modifier.fillMaxWidth().height(t.em * 15f), fill = c.panel ?: c.card, shadow = c.panel == null) { aside(t) }
                            Spacer(Modifier.height(t.em * 0.6f))
                        }
                        Row(Modifier.weight(1f).fillMaxWidth()) {
                            if (two && !phone) {
                                val gw = (screenW * 0.3f).coerceIn(t.em * 11f, t.em * 17f)
                                LazyColumn(Modifier.width(gw).fillMaxHeight(), verticalArrangement = Arrangement.spacedBy(t.em * 0.25f)) {
                                    itemsIndexed(groups) { i, g -> GroupPill(t, label(rows[g]), i == group, Modifier.fillMaxWidth(), rows[g].labelIcon) { group = i } }
                                }
                                Spacer(Modifier.width(t.em * 0.9f))
                            }
                            val oneWide = !two && !phone && aside == null && screenW > t.em * 48f
                            Box(Modifier.weight(1f).fillMaxHeight(), contentAlignment = Alignment.TopCenter) {
                                LookCard(
                                    t, Modifier.fillMaxHeight().then(if (oneWide) Modifier.widthIn(max = t.em * 46f) else Modifier.fillMaxWidth())
                                        .padding(bottom = t.em * 0.2f),
                                    fill = c.panel ?: c.card, shadow = c.panel == null,
                                ) {
                                    if (body != null) body(t, group)
                                    else RowsCard(t, if (two) label(rows[groups[group]]) else null, shown, query, columnTitles)
                                }
                            }
                            if (aside != null && !phone) {
                                Spacer(Modifier.width(t.em * 0.9f))
                                LookCard(
                                    t, Modifier.width((screenW * 0.3f).coerceAtLeast(t.em * 12f)).fillMaxHeight().padding(bottom = t.em * 0.2f),
                                    fill = c.panel ?: c.card, shadow = c.panel == null,
                                ) { aside(t) }
                            }
                        }
                        Foot(t, footer, two)
                    }
                }
                if (c.panel != null) { // HANDHELD: the shell round an LCD panel
                    LookCard(t, Modifier.fillMaxSize().padding(t.em * 0.6f), fill = c.panel, radius = t.em * 0.4f, shadow = false) { body() }
                } else body()
            }
        }
    }
}

private fun label(r: SettingRow) = sentenceCase(tr(r.label))

/** [SettingRow.columns]' width and the gap between them, in em (the desktop's settings_view.c gives about the same). */
private const val COLUMN_W = 8.5f
private const val COLUMN_GAP = 0.6f

@Composable
private fun SettingsBar(t: LookTheme, logo: ImageBitmap?, tab: Boolean, onBack: () -> Unit, onSearch: (() -> Unit)?, searching: Boolean) {
    val c = t.c
    Column {
        Row(
            Modifier.fillMaxWidth().height(t.em * 2.7f).background(c.bar).padding(horizontal = t.em * 1.2f),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            logo?.let {
                Image(it, null, Modifier.size(t.em * 1.9f), alpha = if (c.dimArt) 0.82f else 1f)
                Spacer(Modifier.width(t.em * 0.45f))
            }
            LookText(t, "Ropeaway", 1.2f, color = c.onBar, bold = true)
            Spacer(Modifier.weight(1f))
            if (onSearch != null) {
                BarPill(t, "Search", searching, onSearch)
                Spacer(Modifier.width(t.em * 0.3f))
            }
            if (tab) {
                BarPill(t, "Games", false, onBack)
                Spacer(Modifier.width(t.em * 0.3f))
                BarPill(t, "Settings", true) {}
            } else BarPill(t, "Back", false, onBack)
        }
        if (c.barEdge) Box(Modifier.fillMaxWidth().height(maxOf(1f, t.em.value * c.edgeW).dp).background(c.edge))
    }
}

@Composable
private fun BarPill(t: LookTheme, text: String, on: Boolean, onClick: () -> Unit) {
    val c = t.c
    val h = t.em * 1.75f
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    val fill = if (on) (if (c.look == RopeLook.NIGHT) c.accent else c.sel) else Color.Transparent
    val ink = if (on) (if (c.look == RopeLook.NIGHT) c.onAccent else c.onSel) else c.onBar
    Box(
        Modifier.height(h)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, shape) else Modifier)
            .clip(shape).background(fill)
            .then(if (on && c.look == RopeLook.STICKER) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .clickable(interactionSource = src, indication = null, onClick = onClick)
            .padding(horizontal = t.em * 0.9f),
        contentAlignment = Alignment.Center,
    ) { LookText(t, text, 0.85f, color = ink, bold = true, alpha = if (on) 1f else 0.85f) }
}

@Composable
private fun GroupPill(t: LookTheme, text: String, on: Boolean, modifier: Modifier, icon: (@Composable () -> Unit)? = null, onClick: () -> Unit) {
    val c = t.c
    val h = t.em * 2.05f
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else h / 2)
    val fill = when {
        on -> if (c.look == RopeLook.NIGHT) c.accent else c.sel
        else -> Color.Transparent
    }
    val ink = if (on) (if (c.look == RopeLook.NIGHT) c.onAccent else c.onSel) else pageInk(c)
    Box(
        modifier.height(h)
            .then(if (focused) Modifier.border(t.em * 0.2f, c.accent, shape) else Modifier)
            .clip(shape).background(fill)
            .then(if (on && c.look == RopeLook.STICKER) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .clickable(interactionSource = src, indication = null, onClick = onClick)
            .padding(horizontal = t.em * 0.9f),
        contentAlignment = Alignment.CenterStart,
    ) {
        LookText(t, text, 0.92f, color = ink, bold = true, alpha = if (on) 1f else 0.8f)
        // SETUP DOCTOR: a group with something to look at says so at its right end.
        icon?.let { Box(Modifier.align(Alignment.CenterEnd).size(t.em * 0.8f)) { it() } }
    }
}

/** SETUP DOCTOR's status dot (the colours SetupDoctor.dotColor gives, as the desktop draws them): a filled circle in
 *  a thin dark ring, filling most of the box it is put in. */
@Composable
fun StatusDot(color: Color) {
    Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
        Box(
            Modifier.fillMaxSize(0.82f).clip(androidx.compose.foundation.shape.CircleShape).background(Color.Black.copy(alpha = 0.55f))
                .padding(1.5.dp).clip(androidx.compose.foundation.shape.CircleShape).background(color),
        )
    }
}

@Composable
private fun SearchBox(t: LookTheme, query: String, onChange: (String) -> Unit) {
    val c = t.c
    val shape = RoundedCornerShape(if (c.look == RopeLook.HANDHELD) t.em * 0.3f else t.em)
    val focus = remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(Unit) { runCatching { focus.requestFocus() } }
    Box(
        Modifier.fillMaxWidth().height(t.em * 2.1f).clip(shape).background(c.card)
            .border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape).padding(horizontal = t.em * 0.9f),
        contentAlignment = Alignment.CenterStart,
    ) {
        if (query.isEmpty()) LookText(t, sentenceCase(tr("SEARCH SETTINGS (e.g. KEY BINDINGS)")), 0.9f, color = c.muted)
        BasicTextField(
            query, onChange, singleLine = true,
            textStyle = TextStyle(color = c.ink, fontFamily = t.font, fontSize = with(androidx.compose.ui.platform.LocalDensity.current) { (t.em * 0.9f * c.look.fontScale).toSp() }),
            cursorBrush = SolidColor(c.accent),
            modifier = Modifier.fillMaxWidth().focusRequester(focus),
        )
    }
}

@Composable
private fun RowsCard(t: LookTheme, heading: String?, rows: List<SettingRow>, query: String, columnTitles: List<String>? = null) {
    val c = t.c
    val state = rememberLazyListState()
    LaunchedEffect(heading, query) { state.scrollToItem(0) }
    LazyColumn(
        Modifier.fillMaxSize(),
        state = state,
        contentPadding = PaddingValues(t.em * 0.7f),
    ) {
        val cols = columnTitles?.takeIf { titles -> rows.any { it.columns?.size == titles.size } }
        if (heading != null || cols != null) item(key = "heading") {
            // The group's title, and beside it the columns' titles over their columns (as the desktop's HOTKEYS).
            Row(Modifier.fillMaxWidth().padding(start = t.em * 0.8f, end = t.em * 0.8f, bottom = t.em * 0.3f), verticalAlignment = Alignment.Bottom) {
                LookText(t, heading ?: "", 1.2f, Modifier.weight(1f), bold = true)
                cols?.forEachIndexed { i, title ->
                    if (i > 0) Spacer(Modifier.width(t.em * COLUMN_GAP))
                    LookText(t, title, 0.78f, Modifier.width(t.em * COLUMN_W).padding(bottom = t.em * 0.12f), bold = true, alpha = 0.67f)
                }
            }
        }
        if (rows.isEmpty()) item(key = "none") {
            LookText(t, tr("NOTHING MATCHES \"{0}\"", query.trim()), 0.9f, Modifier.padding(t.em * 0.8f), color = c.muted, maxLines = 2)
        }
        itemsIndexed(rows) { _, r ->
            if (r.header) {
                LookText(
                    t, label(r), 0.8f, Modifier.padding(start = t.em * 0.8f, top = t.em * 0.9f, bottom = t.em * 0.2f),
                    bold = true, alpha = 0.67f,
                )
            } else LookRow(t, r)
        }
    }
}

/** One setting's row: label (NEW), its line under it, value, a chevron for a page. [selected] keeps the pick's fill on. */
@Composable
internal fun LookRow(t: LookTheme, r: SettingRow, modifier: Modifier = Modifier, selected: Boolean = false, rawValue: Boolean = false) {
    val c = t.c
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val rad = if (c.look == RopeLook.HANDHELD) t.em * 0.25f else t.em * 0.55f
    val shape = RoundedCornerShape(rad)
    val fill = if (c.look == RopeLook.NIGHT) lerp(c.card, c.accent, 0.28f) else c.sel
    val lit = focused || selected
    val onFill = lit && c.look != RopeLook.NIGHT
    val ink = if (onFill) c.onSel else c.ink
    val sub = if (onFill) c.onSel else if (c.look == RopeLook.STICKER) c.ink.copy(alpha = 0.72f) else c.muted
    val h = if (r.subtitle != null) t.em * 2.9f else t.em * 2.35f
    Box(Modifier.fillMaxWidth().padding(vertical = t.em * 0.12f)) {
        Row(
            modifier.fillMaxWidth().heightIn(min = h - t.em * 0.24f)
                .then(if (focused) Modifier.border(t.em * 0.18f, c.accent, RoundedCornerShape(rad + t.em * 0.18f)).padding(t.em * 0.22f) else Modifier)
                .clip(shape).background(if (lit) fill else Color.Transparent)
                .clickable(interactionSource = src, indication = null, enabled = r.enabled || r.opensPage, onClick = r.onClick)
                .padding(horizontal = t.em * 0.8f, vertical = t.em * 0.2f),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Column(Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    r.labelIcon?.let { Box(Modifier.size(t.em * 1.1f)) { it() }; Spacer(Modifier.width(t.em * 0.35f)) }
                    LookText(t, label(r), 0.95f, Modifier.weight(1f, fill = false), color = ink, bold = true, alpha = if (r.enabled) 1f else 0.6f, maxLines = 2)
                    if (r.labelBadge != null) {
                        Spacer(Modifier.width(t.em * 0.45f))
                        NewTag(t)
                    }
                }
                r.subtitle?.let { LookText(t, tr(it), 0.72f, color = sub, alpha = 0.85f, maxLines = 3) }
            }
            if (r.columns != null) r.columns.forEachIndexed { i, v ->
                Spacer(Modifier.width(t.em * if (i == 0) 0.8f else COLUMN_GAP))
                val none = v == sentenceCase(tr("NONE"))
                LookText(
                    t, v, 0.88f, Modifier.width(t.em * COLUMN_W), color = if (r.enabled && !none) ink else sub,
                    alpha = if (!r.enabled) 0.6f else if (none) 0.55f else 0.88f,
                )
            } else r.value?.let { v ->
                Spacer(Modifier.width(t.em * 0.8f))
                LookText(t, if (rawValue) v else sentenceCase(tr(v)), 0.88f, Modifier.widthIn(max = t.em * 14f), color = if (r.enabled) ink else sub, alpha = if (r.enabled) 0.88f else 0.6f)
            }
            r.badge?.let {
                Spacer(Modifier.width(t.em * 0.4f))
                LookText(t, sentenceCase(tr(it)), 0.7f, color = c.accent, bold = true)
            }
            if (r.opensPage) {
                Spacer(Modifier.width(t.em * 0.5f))
                LookText(t, ">", 0.95f, color = sub, bold = true, alpha = 0.8f)
            }
        }
    }
}

@Composable
private fun NewTag(t: LookTheme) {
    val c = t.c
    val shape = RoundedCornerShape(t.em * 0.6f)
    Box(
        Modifier.height(t.em * 1.2f).clip(shape).background(c.accent)
            .then(if (c.look == RopeLook.STICKER) Modifier.border(maxOf(1f, t.em.value * c.edgeW).dp, c.edge, shape) else Modifier)
            .padding(horizontal = t.em * 0.45f),
        contentAlignment = Alignment.Center,
    ) { LookText(t, "New", 0.65f, color = c.onAccent, bold = true) }
}

@Composable
private fun Foot(t: LookTheme, hint: String?, two: Boolean) {
    val c = t.c
    val ink = pageInk(c)
    val text = hint?.let { sentenceCase(tr(it)) } ?: ""
    val keys = if (two) "A Choose · B Back · L / R Group" else "A Choose · B Back"
    // The page's line in full, never cut short. A long one (COVER ART, RETROACHIEVEMENTS) takes the whole width, up to
    // six lines, with the keys under it; a short one keeps the keys on its right.
    if (text.length > 140) {
        Column(Modifier.fillMaxWidth().padding(vertical = t.em * 0.2f)) {
            LookText(t, text, 0.72f, Modifier.fillMaxWidth(), color = ink, alpha = 0.67f, maxLines = 6)
            LookText(t, keys, 0.72f, Modifier.align(Alignment.End), color = ink, alpha = 0.67f)
        }
        return
    }
    Row(Modifier.fillMaxWidth().heightIn(min = t.em * 1.9f).padding(vertical = t.em * 0.2f), verticalAlignment = Alignment.CenterVertically) {
        LookText(t, text, 0.75f, Modifier.weight(1f).padding(end = t.em * 0.8f), color = ink, alpha = 0.67f, maxLines = 3)
        LookText(t, keys, 0.75f, color = ink, alpha = 0.67f)
    }
}

/**
 * The look the app's pop-ups wear (null = the pixel OPTION windows). HOME in a Ropeaway look provides it, so the
 * library's pick-lists and questions ([com.pokedaisy.app.companion.ui.OptionSelector], OptionConfirm) are drawn as
 * the look's cards, the same as the desktop's, rather than the old pixel windows.
 */
val LocalPopupLook = androidx.compose.runtime.staticCompositionLocalOf<RopeLook?> { null }

/** A pick-list in the look (the pixel OPTION list's place): a card of the options over a dimmed page. */
@Composable
fun LookPicker(
    look: RopeLook,
    dark: Boolean,
    title: String,
    options: List<String>,
    current: String,
    onPick: (String) -> Unit,
    onDismiss: () -> Unit,
    badge: (String) -> String? = { null },
    /** A line under an option (POWER PROFILE's "LASTS LONGER, ALWAYS"), or null. */
    detail: (String) -> String? = { null },
) = LookSelect(look, dark, title, options, current, { it }, onPick, onDismiss, badge = badge, detail = detail)

/**
 * [LookPicker] for any kind of option: each a row of the look's list, [selected] ticked and focused first, Cancel
 * under them. The D-pad walks the rows, A picks, B (BACK) or a tap outside closes it. [icon]: a picture before a
 * row's words (a game's menu); [newTag]: the row's NEW tag; [note]: words over the rows.
 */
@Composable
fun <T> LookSelect(
    look: RopeLook,
    dark: Boolean,
    title: String,
    options: List<T>,
    selected: T?,
    label: (T) -> String,
    onPick: (T) -> Unit,
    onDismiss: () -> Unit,
    badge: (T) -> String? = { null },
    detail: (T) -> String? = { null },
    icon: (T) -> (@Composable () -> Unit)? = { null },
    newTag: (T) -> Boolean = { false },
    note: String? = null,
    /** A wide screen and this many options or more: two columns (a game's menu on a landscape screen). */
    twoColumnsFrom: Int = Int.MAX_VALUE,
) {
    com.pokedaisy.app.companion.ui.CompanionBackHandler(onBack = onDismiss)
    androidx.activity.compose.BackHandler(onBack = onDismiss)
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val screenH = maxHeight
        val t = if (phone) rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM) else rememberLookTheme(look, dark, maxWidth, maxHeight)
        val c = t.c
        val two = !phone && maxWidth > maxHeight && options.size >= twoColumnsFrom
        Box(
            Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f))
                .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = onDismiss),
            contentAlignment = Alignment.Center,
        ) {
            LookCard(
                t,
                Modifier.widthIn(max = t.em * if (two) 44f else 26f).fillMaxWidth(if (phone) 0.92f else if (two) 0.8f else 0.6f)
                    .heightIn(max = screenH * 0.88f)
                    .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = {}),
                fill = c.panel ?: c.card,
            ) {
                Column(Modifier.padding(t.em * 0.7f)) {
                    LookText(t, sentenceCase(tr(title)), 1.2f, Modifier.padding(start = t.em * 0.8f, bottom = t.em * 0.4f), bold = true, maxLines = 2)
                    note?.let { LookText(t, tr(it), 0.78f, Modifier.padding(start = t.em * 0.8f, end = t.em * 0.8f, bottom = t.em * 0.4f), color = c.muted, maxLines = 4) }
                    val start = options.indexOfFirst { it == selected }.coerceAtLeast(0)
                    val first = remember { androidx.compose.ui.focus.FocusRequester() }
                    LaunchedEffect(Unit) {
                        androidx.compose.runtime.withFrameNanos { }
                        runCatching { first.requestFocus() }
                    }
                    @Composable
                    fun Option(i: Int, o: T) {
                        val on = selected != null && o == selected
                        LookRow(
                            t,
                            SettingRow(
                                label(o), if (on) "\u2713" else null, badge = badge(o), subtitle = detail(o),
                                labelBadge = if (newTag(o)) "NEW" else null, labelIcon = icon(o),
                            ) { onPick(o) },
                            if (i == start) Modifier.focusRequester(first) else Modifier,
                        )
                    }
                    if (two) {
                        // Down the first column, then the second; the D-pad crosses between them.
                        val half = (options.size + 1) / 2
                        Row(Modifier.weight(1f, fill = false).verticalScroll(androidx.compose.foundation.rememberScrollState())) {
                            Column(Modifier.weight(1f)) { options.take(half).forEachIndexed { i, o -> Option(i, o) } }
                            Spacer(Modifier.width(t.em * 0.5f))
                            Column(Modifier.weight(1f)) { options.drop(half).forEachIndexed { i, o -> Option(half + i, o) } }
                        }
                    } else {
                        val state = rememberLazyListState(start)
                        LazyColumn(state = state, modifier = Modifier.weight(1f, fill = false)) {
                            itemsIndexed(options) { i, o -> Option(i, o) }
                        }
                    }
                    Spacer(Modifier.height(t.em * 0.4f))
                    LookButton(t, "Cancel", primary = false, Modifier.padding(start = t.em * 0.6f), onClick = onDismiss)
                }
            }
        }
    }
}

/**
 * A question or a notice in the look (the desktop's confirm card, linux/game_sheet.c): the title, the message, then
 * [cancel] on the left (focused first, so a stray press changes nothing) and [confirm] on the right. [cancel] null: a
 * notice with [confirm] alone.
 */
@Composable
fun LookConfirm(
    look: RopeLook,
    dark: Boolean,
    title: String,
    message: String,
    confirm: String,
    onConfirm: () -> Unit,
    onDismiss: () -> Unit,
    cancel: String? = "Cancel",
    onCancel: () -> Unit = onDismiss,
) {
    com.pokedaisy.app.companion.ui.CompanionBackHandler(onBack = onDismiss)
    androidx.activity.compose.BackHandler(onBack = onDismiss)
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val t = if (phone) rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM) else rememberLookTheme(look, dark, maxWidth, maxHeight)
        val c = t.c
        Box(
            Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f))
                .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = onDismiss),
            contentAlignment = Alignment.Center,
        ) {
            LookCard(t, Modifier.widthIn(max = t.em * 26f).fillMaxWidth(if (phone) 0.92f else 0.6f), fill = c.panel ?: c.card) {
                Column(Modifier.padding(t.em * 1.1f)) {
                    LookText(t, sentenceCase(tr(title)), 1.15f, bold = true, maxLines = 3)
                    if (message.isNotEmpty()) {
                        Spacer(Modifier.height(t.em * 0.45f))
                        LookText(t, message, 0.85f, color = c.muted, maxLines = 12)
                    }
                    Spacer(Modifier.height(t.em * 1.0f))
                    val first = remember { androidx.compose.ui.focus.FocusRequester() }
                    LaunchedEffect(Unit) { runCatching { first.requestFocus() } }
                    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                        if (cancel != null) {
                            LookButton(t, sentenceCase(tr(cancel)), primary = false, Modifier.focusRequester(first), onClick = onCancel)
                        }
                        Spacer(Modifier.weight(1f))
                        LookButton(
                            t, sentenceCase(tr(confirm)), primary = true,
                            if (cancel == null) Modifier.focusRequester(first) else Modifier, onClick = onConfirm,
                        )
                    }
                }
            }
        }
    }
}

/** A long text in the look's card (LICENSES): a heading, then paragraphs, scrolling; the D-pad scrolls it. */
@Composable
fun LookDocument(t: LookTheme, heading: String, paragraphs: List<String>) {
    val state = rememberLazyListState()
    val scope = androidx.compose.runtime.rememberCoroutineScope()
    val step = with(androidx.compose.ui.platform.LocalDensity.current) { (t.em * 6f).toPx() }
    LazyColumn(
        Modifier.fillMaxSize().onPreviewKeyEvent { e ->
            if (e.type != KeyEventType.KeyDown) return@onPreviewKeyEvent false
            when (e.key) {
                Key.DirectionDown -> { scope.launch { state.animateScrollBy(step) }; true }
                Key.DirectionUp -> { scope.launch { state.animateScrollBy(-step) }; true }
                else -> false
            }
        }.focusable(),
        state = state,
        contentPadding = PaddingValues(horizontal = t.em * 1.4f, vertical = t.em * 1.0f),
    ) {
        item { LookText(t, heading, 1.15f, bold = true, maxLines = 3, modifier = Modifier.padding(bottom = t.em * 0.5f)) }
        paragraphs.forEach { p ->
            item { LookText(t, p, 0.8f, maxLines = Int.MAX_VALUE, modifier = Modifier.padding(bottom = t.em * 0.45f)) }
        }
    }
}

/** One typed field on a [LookForm]: its label, text, hint while empty, and whether it hides what's typed. */
class LookField(
    val label: String,
    val value: String,
    val placeholder: String = "",
    val password: Boolean = false,
    /** Lines the box shows (a cheat code: 3); 1 = one line that scrolls. */
    val lines: Int = 1,
    val onChange: (String) -> Unit,
)

/**
 * A card that asks for typed text in the look (sign in, an API key): the title, a line under it, the fields, an error
 * line, then [extra] buttons on the left (Get key, Sign up) and [confirm] on the right. Tapping outside or [cancel]
 * closes it. The pixel pages' text boxes, drawn the look's way.
 */
@Composable
fun LookForm(
    look: RopeLook,
    dark: Boolean,
    title: String,
    message: String,
    fields: List<LookField>,
    confirm: String,
    confirmEnabled: Boolean,
    onConfirm: () -> Unit,
    onDismiss: () -> Unit,
    error: String? = null,
    extra: List<Pair<String, () -> Unit>> = emptyList(),
) {
    com.pokedaisy.app.companion.ui.CompanionBackHandler(onBack = onDismiss)
    androidx.activity.compose.BackHandler(onBack = onDismiss)
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val t = if (phone) rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM) else rememberLookTheme(look, dark, maxWidth, maxHeight)
        val c = t.c
        Box(
            Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f))
                .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = onDismiss),
            contentAlignment = Alignment.Center,
        ) {
            LookCard(
                t,
                Modifier.widthIn(max = t.em * 36f).fillMaxWidth(if (phone) 0.92f else 0.72f)
                    .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = {}),
                fill = c.panel ?: c.card,
            ) {
                Column(Modifier.padding(t.em * 1.1f)) {
                    LookText(t, sentenceCase(tr(title)), 1.15f, bold = true, maxLines = 2)
                    if (message.isNotEmpty()) {
                        Spacer(Modifier.height(t.em * 0.45f))
                        LookText(t, message, 0.8f, color = c.muted, maxLines = 6)
                    }
                    val first = remember { androidx.compose.ui.focus.FocusRequester() }
                    LaunchedEffect(Unit) { runCatching { first.requestFocus() } }
                    fields.forEachIndexed { i, f ->
                        Spacer(Modifier.height(t.em * 0.8f))
                        if (f.label.isNotEmpty()) {
                            LookText(t, sentenceCase(tr(f.label)), 0.8f, bold = true, maxLines = 1)
                            Spacer(Modifier.height(t.em * 0.3f))
                        }
                        FormBox(t, f, if (i == 0) Modifier.focusRequester(first) else Modifier)
                    }
                    if (!error.isNullOrBlank()) {
                        Spacer(Modifier.height(t.em * 0.5f))
                        LookText(t, error, 0.8f, color = c.accent, maxLines = 3)
                    }
                    Spacer(Modifier.height(t.em * 1.0f))
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f), verticalAlignment = Alignment.CenterVertically) {
                        extra.forEach { (label, act) -> LookButton(t, sentenceCase(tr(label)), primary = false, onClick = act) }
                        Spacer(Modifier.weight(1f))
                        LookButton(
                            t, sentenceCase(tr(confirm)), primary = confirmEnabled,
                            Modifier.alpha(if (confirmEnabled) 1f else 0.5f),
                            onClick = { if (confirmEnabled) onConfirm() },
                        )
                    }
                }
            }
        }
    }
}

/** A [LookForm] field's box: the look's card colour, its outline (the accent while focused), the look's font. */
@Composable
internal fun FormBox(t: LookTheme, f: LookField, modifier: Modifier) {
    val c = t.c
    val source = remember { MutableInteractionSource() }
    val focused by source.collectIsFocusedAsState()
    val edge = maxOf(1f, t.em.value * c.edgeW).dp
    val shape = RoundedCornerShape(t.em * minOf(c.radius, 0.6f))
    Box(
        Modifier.fillMaxWidth().clip(shape).background(c.card)
            .border(if (focused) edge * 2 else edge, if (focused) c.accent else c.edge, shape)
            .padding(horizontal = t.em * 0.7f, vertical = t.em * 0.55f),
    ) {
        if (f.value.isEmpty() && f.placeholder.isNotEmpty()) LookText(t, f.placeholder, 0.9f, color = c.muted, maxLines = 1)
        BasicTextField(
            f.value, f.onChange, modifier.fillMaxWidth(),
            singleLine = f.lines <= 1,
            minLines = f.lines.coerceAtLeast(1),
            interactionSource = source,
            textStyle = TextStyle(color = c.ink, fontFamily = t.font, fontSize = emSp(t, 0.9f * c.look.fontScale)),
            cursorBrush = SolidColor(c.accent),
            visualTransformation = if (f.password) androidx.compose.ui.text.input.PasswordVisualTransformation()
            else androidx.compose.ui.text.input.VisualTransformation.None,
            keyboardOptions = if (f.password) androidx.compose.foundation.text.KeyboardOptions(
                keyboardType = androidx.compose.ui.text.input.KeyboardType.Password,
            ) else androidx.compose.foundation.text.KeyboardOptions.Default,
        )
    }
}

/**
 * A slider setting's pop-up in the look (the pixel [com.pokedaisy.app.companion.ui.OptionSliderPopup]): the title with
 * the value, the value as a rope meter between - and + buttons, and Done. The meter takes the D-pad first (LEFT / RIGHT
 * step it) and a tap or drag on it sets the value; BACK or a tap outside closes it.
 */
@Composable
fun LookSlider(
    look: RopeLook,
    dark: Boolean,
    title: String,
    value: String,
    slider: com.pokedaisy.app.companion.ui.SettingSlider,
    onDismiss: () -> Unit,
) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val t = if (phone) rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM) else rememberLookTheme(look, dark, maxWidth, maxHeight)
        val c = t.c
        Box(
            Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f))
                .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = onDismiss),
            contentAlignment = Alignment.Center,
        ) {
            LookCard(
                t,
                Modifier.widthIn(max = t.em * 26f).fillMaxWidth(if (phone) 0.92f else 0.6f)
                    .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = {}),
                fill = c.panel ?: c.card,
            ) {
                Column(Modifier.padding(t.em * 1.1f)) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        LookText(t, sentenceCase(tr(title)), 1.15f, bold = true, maxLines = 2, modifier = Modifier.weight(1f))
                        Spacer(Modifier.width(t.em * 0.6f))
                        LookText(t, value, 1.15f, bold = true, color = c.accent, maxLines = 1)
                    }
                    Spacer(Modifier.height(t.em * 1.0f))
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        LookButton(t, "\u2212", primary = false) { slider.set(slider.value - slider.step) }
                        Spacer(Modifier.width(t.em * 0.7f))
                        SliderRope(t, slider, Modifier.weight(1f))
                        Spacer(Modifier.width(t.em * 0.7f))
                        LookButton(t, "+", primary = false) { slider.set(slider.value + slider.step) }
                    }
                    Spacer(Modifier.height(t.em * 1.0f))
                    LookButton(t, sentenceCase(tr("DONE")), primary = true, Modifier.fillMaxWidth(), fill = true, onClick = onDismiss)
                }
            }
        }
    }
}

/** The slider pop-up's meter: focused first, LEFT / RIGHT step it, tap or drag sets it. */
@Composable
private fun SliderRope(t: LookTheme, slider: com.pokedaisy.app.companion.ui.SettingSlider, modifier: Modifier) {
    val first = remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(Unit) { runCatching { first.requestFocus() } }
    val source = remember { MutableInteractionSource() }
    val focused by source.collectIsFocusedAsState()
    val latest = androidx.compose.runtime.rememberUpdatedState(slider)
    val span = (slider.range.last - slider.range.first).coerceAtLeast(1)
    val frac = (slider.value - slider.range.first) / span.toFloat()
    val edge = maxOf(1f, t.em.value * t.c.edgeW).dp
    Box(
        modifier
            .focusRequester(first)
            .onPreviewKeyEvent { latest.value.onKey(it) }
            .focusable(interactionSource = source)
            .border(if (focused) edge * 2 else 0.dp, if (focused) t.c.accent else Color.Transparent, RoundedCornerShape(t.em * 0.6f))
            .padding(t.em * 0.4f)
            .pointerInput(Unit) {
                fun at(x: Float) {
                    val s = latest.value
                    val f = (x / size.width.coerceAtLeast(1)).coerceIn(0f, 1f)
                    s.set(s.range.first + Math.round(f * (s.range.last - s.range.first)))
                }
                awaitEachGesture {
                    val down = awaitFirstDown()
                    at(down.position.x)
                    do {
                        val e = awaitPointerEvent()
                        e.changes.forEach { if (it.pressed) { at(it.position.x); it.consume() } }
                    } while (e.changes.any { it.pressed })
                }
            },
    ) {
        Rope(t, frac, Modifier.fillMaxWidth())
    }
}

private fun lerp(a: Color, b: Color, f: Float) = Color(
    a.red + (b.red - a.red) * f, a.green + (b.green - a.green) * f, a.blue + (b.blue - a.blue) * f, 1f,
)

/**
 * HOTKEYS' wait for a binding in the look (the desktop's card, linux/main.c hk_capture): what to do, the keys pressed
 * so far ([live], empty = none yet), CLEAR and CANCEL. Every key is the binding's (KeyCapture takes them), so these are
 * tapped; nothing pressed for 6 seconds cancels, as on the desktop.
 */
@Composable
fun LookKeyCapture(
    look: RopeLook,
    dark: Boolean,
    title: String,
    live: String,
    onClear: (() -> Unit)?,
    onCancel: () -> Unit,
    /** What the row asked for: the controller's buttons (true), the keyboard's keys (false). */
    pad: Boolean = true,
) {
    LaunchedEffect(live) { if (live.isEmpty()) { kotlinx.coroutines.delay(6000); onCancel() } }
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val phone = maxWidth < 600.dp
        val t = if (phone) rememberLookTheme(look, dark, maxWidth * PHONE_EM, maxWidth * PHONE_EM) else rememberLookTheme(look, dark, maxWidth, maxHeight)
        val c = t.c
        Box(
            Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f))
                .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null, onClick = {}),
            contentAlignment = Alignment.Center,
        ) {
            LookCard(t, Modifier.widthIn(max = t.em * 26f).fillMaxWidth(if (phone) 0.92f else 0.6f), fill = c.panel ?: c.card) {
                Column(Modifier.padding(t.em * 1.1f)) {
                    LookText(t, sentenceCase(tr(title)), 1.2f, bold = true)
                    Spacer(Modifier.height(t.em * 0.5f))
                    LookText(t, tr(if (pad) "Press the controller buttons" else "Press the keys"), 0.85f, alpha = 0.67f)
                    LookText(t, tr("Hold several together for a combo, then let go"), 0.85f, alpha = 0.67f, maxLines = 2)
                    Spacer(Modifier.height(t.em * 0.7f))
                    LookText(t, live.ifEmpty { tr("Waiting...") }, 1.3f, bold = live.isNotEmpty(), alpha = if (live.isEmpty()) 0.5f else 1f)
                    Spacer(Modifier.height(t.em * 0.7f))
                    LookText(t, tr("Nothing in 6 seconds: nothing changes"), 0.75f, alpha = 0.67f)
                    Spacer(Modifier.height(t.em * 0.8f))
                    Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.6f)) {
                        if (onClear != null) LookButton(t, sentenceCase(tr("CLEAR")), primary = false, onClick = onClear)
                        LookButton(t, sentenceCase(tr("CANCEL")), primary = true, onClick = onCancel)
                    }
                }
            }
        }
    }
}

/** The look's parts for a window drawn outside this package (the cover picker): its theme for a screen, words,
 * buttons, a typed box, a list row and a focusable tile. */
object LookUi {
    @Composable
    fun theme(look: RopeLook, phone: Boolean, w: Dp, h: Dp): LookTheme =
        if (phone) rememberLookTheme(look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, w * PHONE_EM, w * PHONE_EM)
        else rememberLookTheme(look, com.pokedaisy.app.companion.ui.theme.DarkMode.on, w, h)

    @Composable
    fun Text(t: LookTheme, text: String, size: Float, modifier: Modifier = Modifier, color: Color = t.c.ink, bold: Boolean = false, maxLines: Int = 1) =
        LookText(t, text, size, modifier, color = color, bold = bold, maxLines = maxLines)

    @Composable
    fun Button(t: LookTheme, label: String, primary: Boolean, modifier: Modifier = Modifier, fill: Boolean = false, onClick: () -> Unit) =
        LookButton(t, label, primary, modifier, fill, onClick)

    @Composable
    fun Field(t: LookTheme, f: LookField, modifier: Modifier = Modifier) = FormBox(t, f, modifier)

    /** A pixel window's row ([com.pokedaisy.app.companion.ui.OptionLine]) as the look's. */
    @Composable
    fun OptionRow(
        t: LookTheme, label: String, value: String?, selected: Boolean, enabled: Boolean, badge: String?, subtitle: String?,
        chevron: Boolean, modifier: Modifier, onFocus: (() -> Unit)?, onClick: () -> Unit,
    ) = LookRow(
        t,
        SettingRow(label, value, enabled = enabled, labelBadge = badge, subtitle = subtitle, opensPage = chevron, onClick = onClick),
        if (onFocus != null) modifier.onFocusChanged { if (it.hasFocus) onFocus() } else modifier,
        selected = selected, rawValue = value?.any { it.isLowerCase() } == true,
    )

    @Composable
    fun Row(t: LookTheme, label: String, modifier: Modifier = Modifier, onClick: () -> Unit) =
        LookRow(t, SettingRow(label, null, onClick = onClick), modifier)

    /** A picture tile: the accent outline while the D-pad is on it. */
    @Composable
    fun Tile(t: LookTheme, modifier: Modifier = Modifier, onClick: () -> Unit, content: @Composable () -> Unit) {
        val src = remember { MutableInteractionSource() }
        val focused by src.collectIsFocusedAsState()
        val shape = RoundedCornerShape(t.em * 0.6f)
        Column(
            modifier.then(if (focused) Modifier.border(t.em * 0.2f, t.c.accent, shape) else Modifier).padding(t.em * 0.25f)
                .clickable(interactionSource = src, indication = null, onClick = onClick),
        ) { content() }
    }
}

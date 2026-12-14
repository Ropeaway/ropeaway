package com.pokedaisy.app.companion.ui

import androidx.compose.ui.focus.focusProperties
import com.pokedaisy.app.companion.i18n.tr
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.SafetyNet
import com.pokedaisy.app.companion.StateSlots
import java.text.DateFormat
import java.util.Date
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

/**
 * Savestate slots for the bottom screen, in the SETTINGS tab's OPTION-screen
 * language (white title window, grey framed windows, grey/red pixel text)
 * straight over the game's backdrop - but as a grid of slot cards rather
 * than one list. Tap a slot's screenshot (or LOAD) to load it, SAVE to
 * overwrite. [tick] just forces a re-list after a save/load.
 */
@Composable
fun StatesScreen(slots: StateSlots?, tick: Long) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(textScale = 1f)
    if (slots == null) {
        Column {
            OptionTitleWindow(tr("SAVE STATES"), m)
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                GbaText(tr("NO GAME RUNNING"), OptionColors.label, OptionColors.labelShadow, m, Modifier.padding(m.u * 4))
            }
        }
        return
    }
    // Listing the slots stats ~50 files on shared storage: once on the way in, then off
    // the main thread whenever the sample ticks (every second while this tab is open).
    var list by remember(slots) { mutableStateOf(slots.list()) }
    // SAFETY NET's kept states, listed with the slots (a new one shows on the next tick).
    var safety by remember(slots) { mutableStateOf(slots.safety()) }
    val firstTick = remember(slots) { tick }
    LaunchedEffect(slots, tick) {
        if (tick != firstTick) withContext(Dispatchers.IO) { slots.list() to slots.safety() }.let { (l, k) -> list = l; safety = k }
    }
    // A SAVE / LOAD tap: re-list a few times over the next ~2 s rather than waiting for the
    // sample tick, so the new screenshot shows as soon as the emulator has written it.
    var requests by remember(slots) { mutableStateOf(0) }
    LaunchedEffect(slots, requests) {
        if (requests == 0) return@LaunchedEffect
        for (wait in longArrayOf(250, 500, 750, 1000)) {
            kotlinx.coroutines.delay(wait)
            withContext(Dispatchers.IO) { slots.list() to slots.safety() }.let { (l, k) -> list = l; safety = k }
        }
    }
    Column(modifier = Modifier.fillMaxSize()) {
        OptionTitleWindow(tr("SAVE STATES"), m, trailing = tr("SLOT {0}", slots.currentIndex))
        Spacer(Modifier.height(m.u * 4))
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
            OptionButton(tr("UNDO SAVE"), m, onClick = { slots.requestUndoSave(); requests++ }, rainbow = false, modifier = Modifier.weight(1f))
            OptionButton(tr("UNDO LOAD"), m, onClick = { slots.requestUndoLoad() }, rainbow = false, modifier = Modifier.weight(1f))
        }
        Spacer(Modifier.height(m.u * 4))
        BoxWithConstraints(Modifier.fillMaxSize()) {
            // SAFETY NET under the slots, as the desktop has it, where a whole row of cards still fits above it; on a
            // shorter screen it follows the first row of cards inside the grid and scrolls with them, so nothing is cut.
            val gap = m.u * 4
            val shown = slots.safetyNetShown
            val section: @Composable (Modifier) -> Unit = { mod ->
                SafetyNetSection(safety, slots.safetyNetOn, m, small, mod, onLoad = { slots.requestSafetyLoad(it); requests++ })
            }
            if (shown && maxHeight - safetySectionHeight(m, small) - gap >= slotCardMin(m, small)) {
                Column(Modifier.fillMaxSize()) {
                    SlotGrid(list, slots, m, small, Modifier.fillMaxWidth().weight(1f), flat = true, onRequest = { requests++ })
                    Spacer(Modifier.height(gap))
                    section(Modifier.fillMaxWidth())
                }
            } else {
                SlotGrid(
                    list, slots, m, small, Modifier.fillMaxSize(), onRequest = { requests++ },
                    header = if (shown) section else null,
                )
            }
        }
    }
}

/** The ten slots' cards, as many columns as [SLOT_MIN_WIDTH] allows (at least [MIN_SLOT_COLUMNS]), a whole row in view. */
@Composable
private fun SlotGrid(
    list: List<StateSlots.Slot>,
    slots: StateSlots,
    m: GbaTextMetrics,
    small: GbaTextMetrics,
    modifier: Modifier,
    /** SAFETY NET under the grid: cards go as flat as a line of text before a row of them stops fitting. */
    flat: Boolean = false,
    /** A full-width row after the first row of cards, scrolling with them (SAFETY NET on a short screen). */
    header: (@Composable (Modifier) -> Unit)? = null,
    onRequest: () -> Unit,
) {
    BoxWithConstraints(modifier) {
        // A whole row of cards in view, SAVE / LOAD included: the thumbnails are 3:2 where that
        // fits and flatter where it doesn't (a 4:3 screen - the Retroid Pocket Duo Lite's 1280x960 -
        // cut the buttons off). The grid's columns, as GridCells.Adaptive works them out.
        val gap = m.u * 4
        val natural = ((maxWidth + gap) / (SLOT_MIN_WIDTH + gap)).toInt().coerceAtLeast(1)
        val cols = maxOf(MIN_SLOT_COLUMNS, natural)
        // Cards narrower than SAVE + LOAD need at the normal size: the buttons take the smaller text.
        val buttons = if (cols > natural) small else m
        val frame = m.u * (OptionColors.listLayers.sumOf { it.second } + 2) * 2
        val inner = (maxWidth - gap * (cols - 1)) / cols - frame
        val chrome = slotCardChrome(m, small)
        val thumb = minOf(inner * 2f / 3f, maxHeight - chrome).coerceAtLeast(if (flat) slotThumbFlat(m) else inner * 0.4f)
        LazyVerticalGrid(
            // Wide enough for SAVE and LOAD side by side (at 150 dp the wide screen fit six and cut them to "S…").
            columns = GridCells.Fixed(cols),
            horizontalArrangement = Arrangement.spacedBy(gap),
            verticalArrangement = Arrangement.spacedBy(gap),
            contentPadding = PaddingValues(bottom = gap),
            modifier = Modifier.fillMaxSize(),
        ) {
            val card: @Composable (StateSlots.Slot) -> Unit = { slot ->
                SlotCard(
                    slot = slot,
                    isCurrent = slot.index == slots.currentIndex,
                    m = m, small = small, buttons = buttons, thumbHeight = thumb,
                    onLoad = { slots.requestLoad(slot.index); onRequest() },
                    onSave = { slots.requestSave(slot.index); onRequest() },
                )
            }
            // The first row of cards stays on top, whole; the header after it.
            val split = if (header == null) list.size else minOf(cols, list.size)
            items(list.take(split), key = { it.index }) { card(it) }
            if (header != null) item(key = "header", span = { GridItemSpan(maxLineSpan) }) { header(Modifier.fillMaxWidth()) }
            items(list.drop(split), key = { it.index }) { card(it) }
        }
    }
}

/** A slot card's height less its picture: frame, header, date, SAVE / LOAD and the gaps. */
private fun slotCardChrome(m: GbaTextMetrics, small: GbaTextMetrics): Dp {
    val frame = m.u * (OptionColors.listLayers.sumOf { it.second } + 2) * 2
    return frame + m.lineHeight + m.u * 7 + small.lineHeight + maxOf(m.rowHeight, m.lineHeight + m.u * 8) + m.u * 4 + m.u * 2
}

/** The flattest a card's picture goes with SAFETY NET under the grid. */
private fun slotThumbFlat(m: GbaTextMetrics): Dp = m.lineHeight * 1.5f

/** The least a row of slot cards needs, SAVE and LOAD in view. */
private fun slotCardMin(m: GbaTextMetrics, small: GbaTextMetrics): Dp = slotCardChrome(m, small) + slotThumbFlat(m)

/** SAFETY NET's height: its title and three rows. */
private fun safetySectionHeight(m: GbaTextMetrics, small: GbaTextMetrics): Dp {
    val u = m.u
    val frame = u * (OptionColors.listLayers.sumOf { it.second } + 2) * 2
    val title = m.lineHeight + u * 12
    return title + u * 2 + frame + safetyRowHeight(m, small) * SafetyNet.STATES
}

/** A row: the label a line high, or LOAD, with a little room. */
private fun safetyRowHeight(m: GbaTextMetrics, small: GbaTextMetrics): Dp = maxOf(m.rowHeight, small.rowHeight + m.u * 4)

/**
 * STATES' SAFETY NET (SETTINGS > GAMEPLAY, [SafetyNet]): the states it kept by itself before a boss, a legendary or a
 * shiny, newest first - a row each with its picture, its label and when it was kept, and LOAD (a slot's LOAD: UNDO
 * LOAD goes back). The title says OFF while the setting is off; what was kept stays.
 */
@Composable
private fun SafetyNetSection(
    kept: List<StateSlots.Safety>,
    on: Boolean,
    m: GbaTextMetrics,
    small: GbaTextMetrics,
    modifier: Modifier,
    onLoad: (Int) -> Unit,
) {
    val u = m.u
    Column(modifier) {
        OptionTitleWindow(tr("SAFETY NET"), m, trailing = if (on) null else tr("OFF"))
        Spacer(Modifier.height(u * 2))
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.fillMaxWidth()) {
                for (i in 0 until SafetyNet.STATES) {
                    val row = kept.getOrNull(i)
                    Box(
                        Modifier.fillMaxWidth().heightIn(min = safetyRowHeight(m, small)).drawWithContent {
                            drawContent()
                            // A line between rows, as the desktop's list has.
                            if (i < SafetyNet.STATES - 1) drawRect(OptionColors.muted, topLeft = androidx.compose.ui.geometry.Offset(0f, size.height - u.toPx()), size = androidx.compose.ui.geometry.Size(size.width, u.toPx()))
                        },
                        contentAlignment = Alignment.CenterStart,
                    ) {
                        if (row == null) {
                            GbaText(tr("EMPTY"), OptionColors.muted, OptionColors.mutedShadow, small, Modifier.padding(horizontal = u * 2))
                        } else {
                            SafetyRow(row, m, small, onLoad = { onLoad(row.file) })
                        }
                    }
                }
            }
        }
    }
}

/** What a kept state was kept before, in the player's language: BEFORE <boss>, LEGENDARY, SHINY <species>. */
private fun safetyLabel(kept: SafetyNet.Kept): String = when (kept.kind) {
    SafetyNet.Kind.BOSS -> tr("BEFORE {0}", kept.arg)
    SafetyNet.Kind.LEGENDARY -> tr("LEGENDARY")
    SafetyNet.Kind.SHINY -> tr("SHINY {0}", kept.arg)
    SafetyNet.Kind.NONE -> tr("SAFETY NET")
}

@Composable
private fun SafetyRow(row: StateSlots.Safety, m: GbaTextMetrics, small: GbaTextMetrics, onLoad: () -> Unit) {
    val u = m.u
    Row(
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(u * 4),
        modifier = Modifier.fillMaxWidth().padding(vertical = u * 2),
    ) {
        // The picture, 3:2, LOAD's height; a tap loads, as LOAD does (not a D-pad stop: LOAD is one).
        Box(
            contentAlignment = Alignment.Center,
            modifier = Modifier
                .height(small.rowHeight)
                .aspectRatio(1.5f)
                .clip(PixelRoundedShape(u * 2))
                .background(OptionColors.imageWell)
                .focusProperties { canFocus = false }
                .soundClickable(onClick = onLoad),
        ) {
            StateThumb(row.thumbPath, row.thumbPath?.let { "$it@${row.savedAtMillis}@${row.thumbModifiedMillis}" }, safetyLabel(row.kept))
        }
        GbaText(safetyLabel(row.kept), OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f))
        GbaText(remember(row.savedAtMillis) { safetyDateFormat().format(Date(row.savedAtMillis)) }, OptionColors.muted, OptionColors.mutedShadow, small)
        OptionButton(tr("LOAD"), small, onClick = onLoad, rainbow = false)
    }
}

/** A state's picture, decoded off the main thread and kept in [StateThumbs] by [key] (path + its times). */
@Composable
private fun StateThumb(thumbPath: String?, thumbKey: String?, description: String) {
    val bmp by produceKeyedState(thumbKey?.let(StateThumbs::get), thumbKey) {
        if (value != null || thumbPath == null || thumbKey == null) return@produceKeyedState
        value = withContext(Dispatchers.IO) {
            runCatching { BitmapFactory.decodeFile(thumbPath) }.getOrNull()
        }?.also { StateThumbs.put(thumbKey, it) }
    }
    bmp?.let {
        Image(
            bitmap = it.asImageBitmap(),
            contentDescription = description,
            modifier = Modifier.fillMaxSize(),
            contentScale = ContentScale.Crop,
            filterQuality = FilterQuality.None,
        )
    }
}

private val SLOT_MIN_WIDTH = 210.dp

/** At least this many cards a row (the Thor's bottom screen fit two at [SLOT_MIN_WIDTH]; the user wanted three). */
private const val MIN_SLOT_COLUMNS = 3

@Composable
private fun SlotCard(
    slot: StateSlots.Slot,
    isCurrent: Boolean,
    m: GbaTextMetrics,
    small: GbaTextMetrics,
    /** SAVE / LOAD's text: [m], or [small] on a narrow card. */
    buttons: GbaTextMetrics,
    thumbHeight: Dp,
    onLoad: () -> Unit,
    onSave: () -> Unit,
) {
    val u = m.u
    // The slot the hotkeys target gets the OPTION list's white "cursor" fill.
    OptionListWindow(m, Modifier.fillMaxWidth(), fill = if (isCurrent) OptionColors.rowSelected else OptionColors.listFill) {
        Column {
            // Fixed height: every card's header is one line, cursor or not.
            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.height(m.lineHeight).padding(horizontal = u * 2)) {
                GbaText(tr("SLOT {0}", slot.index), OptionColors.label, OptionColors.labelShadow, m, Modifier.weight(1f))
                if (isCurrent) {
                    PixelIcon(PixelIcons.cursorLeft, OptionColors.value, Modifier.width(m.lineHeight * 0.3f).height(m.lineHeight * 0.5f))
                }
            }
            Spacer(Modifier.height(u * 2))
            Box(
                contentAlignment = Alignment.Center,
                modifier = Modifier
                    .fillMaxWidth()
                    .height(thumbHeight)
                    .clip(PixelRoundedShape(u * 3))
                    .background(OptionColors.imageWell)
                    // A tap loads, as LOAD does; not a D-pad stop of its own (the companion's window): LOAD is one.
                    .focusProperties { canFocus = false }
                    .soundClickable(enabled = slot.present, onClick = onLoad)
                    // Frame on top of the screenshot: the list window's dark + blue lines.
                    .drawWithContent {
                        drawContent()
                        val px = u.toPx()
                        drawLayeredFrame(
                            listOf(OptionColors.frameDark to px, OptionColors.frameLight to px),
                            radius = 3 * px,
                        )
                    },
            ) {
                if (slot.present) {
                    val thumbPath = slot.thumbPath
                    // Keyed by the thumbnail's own write time, not the state's: a save writes
                    // the state, then the thumbnail, and a list read between the two paired the
                    // new save time with the old picture - cached, so the slot kept showing it.
                    // The time comes with the list (Slot.thumbModifiedMillis), not read here: an
                    // unchanged Slot skips this card's redraw, so a file read here went stale.
                    val thumbKey = thumbPath?.let { "$it@${slot.savedAtMillis}@${slot.thumbModifiedMillis}" }
                    StateThumb(thumbPath, thumbKey, tr("Slot {0}", slot.index))
                } else {
                    GbaText(tr("EMPTY"), OptionColors.muted, Color(0xFF101418), small)
                }
            }
            Spacer(Modifier.height(u * 2))
            GbaText(
                if (slot.present) {
                    remember(slot.savedAtMillis) { slotDateFormat.format(Date(slot.savedAtMillis)) }
                } else "-",
                OptionColors.muted, OptionColors.mutedShadow, small,
                modifier = Modifier.padding(horizontal = u * 2),
            )
            Spacer(Modifier.height(u * 3))
            Row(horizontalArrangement = Arrangement.spacedBy(u * 3)) {
                // The D-pad starts on the slot the hotkeys target (the companion's window).
                OptionButton(tr("SAVE"), buttons, onClick = onSave, emphasis = true, rainbow = false, modifier = Modifier.weight(1f).focusStart(isCurrent))
                OptionButton(tr("LOAD"), buttons, onClick = onLoad, enabled = slot.present, rainbow = false, modifier = Modifier.weight(1f))
            }
        }
    }
}

private val slotDateFormat: DateFormat by lazy { DateFormat.getDateTimeInstance(DateFormat.SHORT, DateFormat.SHORT) }

/** SAFETY NET's times, short as the desktop's (month, day and time, no year), in the player's own order. */
private fun safetyDateFormat(): DateFormat {
    val locale = java.util.Locale.getDefault()
    return java.text.SimpleDateFormat(android.text.format.DateFormat.getBestDateTimePattern(locale, "Mdjmm"), locale)
}

/** Decoded slot thumbnails by path + save / thumbnail time, so a STATES visit doesn't decode all ten again (internal:
 * a screenshot test puts its pictures in first, since a shot doesn't wait for the decode). */
internal object StateThumbs {
    private val map = object : LinkedHashMap<String, Bitmap>(16, 0.75f, true) {
        override fun removeEldestEntry(eldest: MutableMap.MutableEntry<String, Bitmap>?) = size > 16
    }
    fun get(key: String): Bitmap? = synchronized(map) { map[key] }
    fun put(key: String, bmp: Bitmap) = synchronized(map) { map[key] = bmp }
}

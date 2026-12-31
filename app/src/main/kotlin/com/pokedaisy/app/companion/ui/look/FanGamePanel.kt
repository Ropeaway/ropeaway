package com.pokedaisy.app.companion.ui.look

import androidx.compose.foundation.Image
import com.pokedaisy.app.companion.ui.PixelIcons
import com.pokedaisy.app.companion.ui.PixelIcon
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.draw.alpha
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.lazy.LazyListState
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.data.FanBook
import com.pokedaisy.app.companion.data.FanMon
import com.pokedaisy.app.companion.data.FanState
import com.pokedaisy.app.companion.data.FanTypes
import com.pokedaisy.app.companion.i18n.tr

/**
 * FAN GAMES' companion on Android (the mkxp-z player): what the desktop draws in a fan game's wings and its GAME
 * MENU's BAG, DEX and GUIDE (linux/pc_wings.c, main.c pc_book_page), in the look, with the desktop's words. PARTY is
 * the left wing and the right one together: the party, the battle's foes (WILD BATTLE / TRAINER BATTLE, WEAK TO, FOE
 * TEAM), HERE with WILD HERE, QUICK INFO and PARTY WEAK TO. BAG, DEX and GUIDE read the book. The host
 * (app/.../fangame/MkxpCompanion.kt) slides it over the game's right side and feeds it the companion's files.
 */
enum class FanTab { PARTY, BAG, DEX, GUIDE }

/** The battle cards' facts for a fan game's battle (look/BattleCards.kt): the first foe, and the player's moves tagged
 *  against its types by the modern chart. Null outside a battle. */
fun fanBattleCardInfo(s: FanState?): BattleCardInfo? {
    if (s == null || !s.battle) return null
    val foe = s.foes.firstOrNull() ?: return null
    return BattleCardInfo(
        foe = nameCase(foe.species), level = foe.level, hp = foe.hp, maxHp = foe.maxHp,
        kinds = foe.types.distinct().map(::nameCase),
        hint = if (s.trainerBattle) "" else catchHint(foe.hp, foe.maxHp, foe.status),
        moves = s.mine?.moves.orEmpty().filter { it.name.isNotBlank() }.take(4).map { m ->
            // A move that does no damage gets no tag, as on the GBA.
            val status = m.power <= 0 || m.category.equals("STATUS", ignoreCase = true)
            nameCase(m.name) to (if (status) -1 else FanTypes.pct(m.type, foe.types))
        },
    )
}

/** Play time as the desktop's wings show it: "12:05" (hours:minutes). */
fun fanPlayTime(seconds: Long): String {
    val s = seconds.coerceAtLeast(0)
    return "%d:%02d".format(s / 3600, (s / 60) % 60)
}

/** Money as the desktop shows it: 185,092. */
fun fanMoney(v: Long): String = if (v < 0) "-" else "%,d".format(java.util.Locale.ROOT, v)

@Composable
fun FanGamePanel(
    look: RopeLook,
    dark: Boolean,
    state: FanState?,
    book: FanBook?,
    tab: FanTab,
    onTab: (FanTab) -> Unit,
    /** The close button; null: none (the companion has the second screen to itself). */
    onClose: (() -> Unit)?,
    modifier: Modifier = Modifier,
    /** The game's own pictures (party and foe icons) by their path in [FanMon.icon]; none: a ball. */
    icons: Map<String, ImageBitmap> = emptyMap(),
    /** One list state per tab, so a controller can scroll it (the host keeps them). */
    lists: Map<FanTab, LazyListState>? = null,
    /** The views to pick from under the tabs (the host's: WINGS, FULL SCREEN, PANEL ONLY), with the one on; none: no row. */
    views: List<String> = emptyList(),
    view: Int = -1,
    onView: (Int) -> Unit = {},
    /** A controller steers the panel now (on the second screen, where it shows all the time): a line around it. */
    steered: Boolean = false,
) {
    BoxWithConstraints(modifier.fillMaxHeight()) {
        val em = (maxWidth.value / 21f).coerceIn(11f, 20f)
        val ctx = androidx.compose.ui.platform.LocalContext.current
        val font = remember(look) { lookFont(ctx, look) }
        val t = LookTheme(lookColors(look, dark), font, em.dp)
        val c = t.c
        val edge = maxOf(1f, t.em.value * c.edgeW).dp
        Row(Modifier.fillMaxSize()) {
            Box(Modifier.width(edge).fillMaxHeight().background(c.edge))
            Column(Modifier.fillMaxSize().background(c.panel ?: c.page)) {
                // The tabs on the look's bar, and the close button.
                Row(
                    Modifier.fillMaxWidth().background(c.bar).padding(horizontal = t.em * 0.5f, vertical = t.em * 0.4f),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(t.em * 0.3f),
                ) {
                    FanTab.entries.forEach { k ->
                        Pill(t, sentenceCase(tabLabel(k)), k == tab, { onTab(k) }, h = t.em * 1.6f)
                    }
                    Spacer(Modifier.weight(1f))
                    if (onClose != null) Pill(t, "X", false, onClose, filled = true, h = t.em * 1.6f)
                }
                if (c.barEdge) Box(Modifier.fillMaxWidth().height(edge).background(c.edge))
                // VIEW: where the game sits (R3 steps through them too).
                if (views.isNotEmpty()) Row(
                    Modifier.fillMaxWidth().horizontalScroll(rememberScrollState())
                        .padding(horizontal = t.em * 0.6f, vertical = t.em * 0.35f),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(t.em * 0.3f),
                ) {
                    LookText(t, word(tr("VIEW")), 0.66f, color = c.muted, bold = true)
                    views.forEachIndexed { i, v -> Pill(t, sentenceCase(v), i == view, { onView(i) }, h = t.em * 1.4f) }
                }
                val list = lists?.get(tab) ?: rememberLazyListState()
                LazyColumn(
                    Modifier.fillMaxSize().padding(horizontal = t.em * 0.6f),
                    state = list,
                    verticalArrangement = Arrangement.spacedBy(t.em * 0.35f),
                ) {
                    item { Spacer(Modifier.height(t.em * 0.2f)) }
                    when (tab) {
                        FanTab.PARTY -> partyPage(t, state, icons)
                        FanTab.BAG -> bagPage(t, book)
                        FanTab.DEX -> dexPage(t, book)
                        FanTab.GUIDE -> guidePage(t, state, book)
                    }
                    item { Spacer(Modifier.height(t.em * 0.8f)) }
                }
            }
        }
        if (steered) Box(Modifier.fillMaxSize().border(t.em * 0.25f, c.accent))
    }
}

/** The desktop's word (already translated) in the look's sentence case; {0} filled after, so a game's names keep
 *  their own case. */
private fun word(translated: String, vararg args: Any?): String {
    var s = sentenceCase(translated)
    args.forEachIndexed { i, a -> s = s.replace("{$i}", a.toString()) }
    return s
}

private fun tabLabel(k: FanTab): String = when (k) {
    FanTab.PARTY -> tr("PARTY")
    FanTab.BAG -> tr("BAG")
    FanTab.DEX -> tr("DEX")
    FanTab.GUIDE -> tr("GUIDE")
}

private fun LazyListScope.heading(t: LookTheme, text: String) {
    item { LookText(t, text, 0.72f, Modifier.padding(top = t.em * 0.4f), color = t.c.muted, bold = true) }
}

private fun LazyListScope.muted(t: LookTheme, text: String) {
    item { LookText(t, text, 0.8f, color = t.c.muted, maxLines = 3) }
}

// ---- PARTY: the wings ----

private fun LazyListScope.partyPage(t: LookTheme, s: FanState?, icons: Map<String, ImageBitmap>) {
    if (s == null) return waiting(t)
    if (s.party.isEmpty()) return noPartyYet(t, s, icons)
    battlePart(t, s, icons)
    partyPart(t, s, icons)
    placePart(t, s)
}

/** The game runs but the story hasn't given the player anyone yet: the place and its wild ones, and a word saying so,
 *  instead of waiting for a game that is already there. */
private fun LazyListScope.noPartyYet(t: LookTheme, s: FanState, icons: Map<String, ImageBitmap>) {
    battlePart(t, s, icons)
    herePart(t, s)
    muted(t, word(tr("NO PARTY YET")))
}

private fun LazyListScope.waiting(t: LookTheme) {
    heading(t, word(tr("HERE")))
    muted(t, word(tr("WAITING FOR THE GAME")))
}

/** In a battle: the foes, what they're weak to, your moves and the foe's team (the desktop's right wing then). */
private fun LazyListScope.battlePart(t: LookTheme, s: FanState, icons: Map<String, ImageBitmap>) {
    if (!s.battle || s.foes.isEmpty()) return
    heading(t, word(if (s.trainerBattle) tr("TRAINER BATTLE") else tr("WILD BATTLE")))
    // The first foe as the battle cards show it (look/BattleCards.kt), then what it's weak to and your moves.
    val info = fanBattleCardInfo(s)
    if (info != null) item { FoeCard(t, info, false, Modifier.fillMaxWidth()) }
    s.foes.forEachIndexed { i, foe ->
        if (i > 0) item { MonCard(t, foe, icons[foe.icon], foe = true) }
        val weak = FanTypes.weakTo(foe.types)
        if (foe.types.any(FanTypes::known)) item {
            Column(verticalArrangement = Arrangement.spacedBy(t.em * 0.2f)) {
                LookText(t, word(if (weak.isEmpty()) tr("NO WEAKNESS") else tr("WEAK TO")), 0.66f, color = t.c.muted, bold = true)
                if (weak.isNotEmpty()) Tags(t, weak)
            }
        }
        if (i == 0 && info != null && info.moves.isNotEmpty()) item { MovesCard(t, info, Modifier.fillMaxWidth()) }
    }
    if (s.foeTeam > 0) item {
        Column(verticalArrangement = Arrangement.spacedBy(t.em * 0.2f)) {
            LookText(t, word(tr("FOE TEAM")), 0.66f, color = t.c.muted, bold = true)
            Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.25f)) {
                repeat(minOf(s.foeTeam, 6)) { i -> Ball(t, i < s.foeAlive, t.em * 0.75f) }
            }
        }
    }
}

/** The party (the desktop's left wing). */
private fun LazyListScope.partyPart(t: LookTheme, s: FanState, icons: Map<String, ImageBitmap>) {
    heading(t, word(tr("PARTY")))
    s.party.forEach { m -> item { MonCard(t, m, icons[m.icon], foe = false) } }
}

/** Off a battle HERE: the place, then its wild ones. */
private fun LazyListScope.herePart(t: LookTheme, s: FanState) {
    if (s.battle) return
    heading(t, if (s.map.isNotBlank()) nameCase(s.map) else word(tr("HERE")))
    if (s.wild.isEmpty()) return
    item { LookText(t, word(tr("WILD HERE")), 0.66f, color = t.c.muted, bold = true) }
    s.wild.forEach { w ->
        item {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(Modifier.width(t.em * 0.2f).height(t.em * 0.8f).background(t.c.accent))
                Spacer(Modifier.width(t.em * 0.4f))
                LookText(t, nameCase(w.species), 0.8f, Modifier.weight(1f))
                LookText(t, if (w.min == w.max) "Lv ${w.min}" else "Lv ${w.min}-${w.max}", 0.72f, color = t.c.muted)
            }
        }
    }
}

/** Off a battle HERE with its wild ones; always QUICK INFO and PARTY WEAK TO (the desktop's right wing). */
private fun LazyListScope.placePart(t: LookTheme, s: FanState) {
    herePart(t, s)
    heading(t, word(tr("QUICK INFO")))
    item { Fact(t, word(tr("BADGES")), "${s.badges}") }
    if (s.money >= 0) item { Fact(t, word(tr("MONEY")), fanMoney(s.money)) }
    item { Fact(t, word(tr("TIME")), fanPlayTime(s.seconds)) }
    if (s.seen > 0 || s.caught > 0) {
        item { Fact(t, word(tr("SEEN")), "${s.seen}") }
        item { Fact(t, word(tr("CAUGHT")), "${s.caught}") }
    }
    val weak = FanTypes.partyWeak(s.party)
    heading(t, word(tr("PARTY WEAK TO")))
    if (weak.isEmpty()) muted(t, word(tr("NO SHARED WEAKNESS"))) else item { Tags(t, weak) }
}

/** Which wing: the party's, or the battle's and the map's. */
enum class FanWingSide { LEFT, RIGHT }

/**
 * A wing beside the game (the desktop's linux/pc_wings.c), PARTY's facts split in two: LEFT the party, RIGHT the
 * battle's foes (in a battle) and HERE, QUICK INFO and PARTY WEAK TO. The host (fangame/MkxpCompanion.kt) puts one on
 * each side of the player's picture, in the room FanLayout leaves.
 */
@Composable
fun FanWing(
    look: RopeLook,
    dark: Boolean,
    state: FanState?,
    side: FanWingSide,
    modifier: Modifier = Modifier,
    icons: Map<String, ImageBitmap> = emptyMap(),
    list: LazyListState? = null,
) {
    BoxWithConstraints(modifier.fillMaxHeight()) {
        val em = (maxWidth.value / 15f).coerceIn(10f, 18f)
        val ctx = androidx.compose.ui.platform.LocalContext.current
        val font = remember(look) { lookFont(ctx, look) }
        val t = LookTheme(lookColors(look, dark), font, em.dp)
        val c = t.c
        val edge = maxOf(1f, t.em.value * c.edgeW).dp
        Row(Modifier.fillMaxSize().background(c.panel ?: c.page)) {
            if (side == FanWingSide.RIGHT) Box(Modifier.width(edge).fillMaxHeight().background(c.edge))
            LazyColumn(
                Modifier.weight(1f).fillMaxHeight().padding(horizontal = t.em * 0.5f),
                state = list ?: rememberLazyListState(),
                verticalArrangement = Arrangement.spacedBy(t.em * 0.35f),
            ) {
                item { Spacer(Modifier.height(t.em * 0.4f)) }
                // LEFT waits for the game, then says when the story hasn't given a party yet; RIGHT shows the place and
                // QUICK INFO as soon as the game reports, party or not.
                when {
                    side == FanWingSide.LEFT -> when {
                        state == null -> waiting(t)
                        state.party.isEmpty() -> { heading(t, word(tr("PARTY"))); muted(t, word(tr("NO PARTY YET"))) }
                        else -> partyPart(t, state, icons)
                    }
                    state != null -> {
                        battlePart(t, state, icons)
                        placePart(t, state)
                    }
                }
                item { Spacer(Modifier.height(t.em * 0.8f)) }
            }
            if (side == FanWingSide.LEFT) Box(Modifier.width(edge).fillMaxHeight().background(c.edge))
        }
    }
}

@Composable
private fun MonCard(t: LookTheme, m: FanMon, icon: ImageBitmap?, foe: Boolean) {
    val fainted = !m.egg && m.maxHp > 0 && m.hp <= 0
    LookCard(t, Modifier.fillMaxWidth()) {
        Row(Modifier.fillMaxWidth().padding(t.em * 0.45f), verticalAlignment = Alignment.CenterVertically) {
            Box(Modifier.size(t.em * 2.4f), contentAlignment = Alignment.Center) {
                if (icon != null) Image(icon, null, Modifier.fillMaxSize(), alpha = if (fainted) 0.4f else 1f, filterQuality = FilterQuality.None)
                else Ball(t, !fainted, t.em * 1.1f)
            }
            Spacer(Modifier.width(t.em * 0.45f))
            Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(t.em * 0.15f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    LookText(t, if (m.egg) sentenceCase(tr("EGG")) else if (foe) nameCase(m.species) else m.shown, 0.82f, Modifier.weight(1f), bold = true)
                    if (m.status.isNotBlank()) {
                        CardTag(t, m.status, t.c.accent, t.c.onAccent)
                        Spacer(Modifier.width(t.em * 0.3f))
                    }
                    if (!m.egg && m.level > 0) LookText(t, "Lv ${m.level}", 0.66f, color = t.c.muted)
                }
                if (!m.egg && m.maxHp > 0) Row(verticalAlignment = Alignment.CenterVertically) {
                    Rope(t, m.hp.toFloat() / m.maxHp, Modifier.weight(1f))
                    Spacer(Modifier.width(t.em * 0.4f))
                    LookText(t, "${m.hp}/${m.maxHp}", 0.62f, color = t.c.muted)
                }
                if (!m.egg && m.types.isNotEmpty()) Row(horizontalArrangement = Arrangement.spacedBy(t.em * 0.3f)) {
                    m.types.distinct().forEach { CardTag(t, nameCase(it), t.c.card, t.c.ink) }
                    if (!foe && m.item.isNotBlank()) LookText(t, m.item, 0.6f, Modifier.weight(1f), color = t.c.muted)
                }
            }
        }
    }
}

@OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
@Composable
private fun Tags(t: LookTheme, types: List<String>) {
    androidx.compose.foundation.layout.FlowRow(
        horizontalArrangement = Arrangement.spacedBy(t.em * 0.3f),
        verticalArrangement = Arrangement.spacedBy(t.em * 0.25f),
    ) { types.forEach { CardTag(t, nameCase(it), t.c.card, t.c.ink) } }
}

@Composable
private fun Fact(t: LookTheme, label: String, value: String) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        LookText(t, label, 0.78f, Modifier.weight(1f), color = t.c.muted)
        LookText(t, value, 0.82f, bold = true)
    }
}

/** A ball: full for a Pokemon still standing, hollow for one down (the desktop's ui_ball). */
@Composable
private fun Ball(t: LookTheme, on: Boolean, size: Dp) {
    val edge = maxOf(1f, t.em.value * 0.12f).dp
    Box(
        Modifier.size(size).clip(CircleShape).background(if (on) t.c.accent else Color.Transparent)
            .border(edge, t.c.edge, CircleShape),
    )
}

// ---- BAG, DEX, GUIDE: the book ----

/** A row of a book page: a name, a value at its right, and a muted line under it. */
@Composable
private fun BookRow(t: LookTheme, name: String, value: String, hint: String, dim: Boolean = false) {
    Column(Modifier.fillMaxWidth().padding(vertical = t.em * 0.1f)) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            LookText(t, name, 0.82f, Modifier.weight(1f), color = if (dim) t.c.muted else t.c.ink)
            if (value.isNotEmpty()) LookText(t, value, 0.72f, color = t.c.muted, bold = true)
        }
        if (hint.isNotEmpty()) LookText(t, hint, 0.64f, color = t.c.muted, maxLines = 2)
    }
}

private fun LazyListScope.notRead(t: LookTheme) {
    muted(t, word(tr("NOT READ YET")))
    item { LookText(t, tr("The game sends this a few seconds after a save is loaded."), 0.66f, color = t.c.muted, maxLines = 3) }
}

private fun LazyListScope.bagPage(t: LookTheme, book: FanBook?) {
    val pockets = book?.pockets
    if (book == null || pockets == null) return notRead(t)
    val full = pockets.filter { it.items.isNotEmpty() }
    if (full.isEmpty()) return muted(t, word(tr("THE BAG IS EMPTY")))
    full.forEach { p ->
        heading(t, nameCase(p.name))
        p.items.forEach { i -> item { BookRow(t, i.name, "x${i.qty}", i.desc) } }
    }
}

private fun LazyListScope.dexPage(t: LookTheme, book: FanBook?) {
    val dex = book?.dex ?: return notRead(t)
    item {
        Row(horizontalArrangement = Arrangement.spacedBy(t.em * 1f)) {
            Box(Modifier.weight(1f)) { Fact(t, word(tr("SEEN")), "${book.seen}") }
            Box(Modifier.weight(1f)) { Fact(t, word(tr("CAUGHT")), "${book.caught}") }
        }
    }
    dex.forEachIndexed { i, sp ->
        val no = "%03d".format(i + 1)
        item {
            if (sp.mark == 0) BookRow(t, "$no -----", "", "", dim = true) // not seen: no name, as the game's own dex
            else {
                val where = book.whereWild(sp.name)
                val hint = listOfNotNull(
                    sp.types.joinToString(" / ") { nameCase(it) }.takeIf { it.isNotEmpty() },
                    if (where.isEmpty()) null else word(tr("WILD IN {0}"), where.joinToString(", ")),
                ).joinToString(". ")
                BookRow(t, "$no ${sp.name}", word(if (sp.mark == 2) tr("CAUGHT") else tr("SEEN")), hint)
            }
        }
    }
}

private fun LazyListScope.guidePage(t: LookTheme, s: FanState?, book: FanBook?) {
    if (book == null) return notRead(t)
    if (book.guide.isEmpty()) return muted(t, word(tr("NO WILD ONES IN THIS GAME'S DATA")))
    val here = book.areaAt(s?.mapId ?: 0, s?.map ?: "")
    val order = (if (here >= 0) listOf(here) else emptyList()) + book.guide.indices.filter { it != here }
    order.forEach { i ->
        val a = book.guide[i]
        heading(t, if (i == here) word(tr("HERE: {0}"), nameCase(a.name)) else nameCase(a.name))
        a.wild.forEach { w ->
            val lv = if (w.max > w.min) "Lv ${w.min}-${w.max}" else "Lv ${w.min}"
            val mark = when (book.markOf(w.name)) {
                2 -> word(tr("CAUGHT"))
                1 -> word(tr("SEEN"))
                0 -> word(tr("NOT SEEN YET"))
                else -> ""
            }
            val kind = if (w.kind.isBlank()) tr("WILD") else w.kind
            item { BookRow(t, w.name, lv, listOf(sentenceCase(kind), mark).filter { it.isNotBlank() }.joinToString(". ")) }
        }
    }
}

/**
 * The companion's button beside the player's menu button (fangame MainActivity's round see-through button): the same
 * round, see-through look and size, with the main app's open-the-companion chevron (SidePanelOpenTab), so the two read
 * as one pair of the player's controls. [dim]: over the game's picture it fades as the menu button does; in a
 * letterbox above the picture it's at full strength. [dot]: a small dot while the companion is new and not opened yet.
 */
@Composable
fun FanCompanionButton(look: RopeLook, dark: Boolean, dot: Boolean, dim: Boolean, onOpen: () -> Unit) {
    val tap = remember { MutableInteractionSource() }
    val desc = tr("Open the companion")
    Box(Modifier.size(40.dp).alpha(if (dim) 0.55f else 1f)) {
        Box(
            Modifier.fillMaxSize().clip(CircleShape).background(Color(0x66000000))
                .semantics { contentDescription = desc }.clickable(tap, null, onClick = onOpen),
            contentAlignment = Alignment.Center,
        ) {
            PixelIcon(PixelIcons.panelOpen, Color.White, Modifier.size(12.dp, 18.dp))
        }
        if (dot) Box(Modifier.align(Alignment.TopEnd).size(9.dp).clip(CircleShape).background(lookColors(look, dark).accent))
    }
}

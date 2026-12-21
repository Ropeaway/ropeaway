package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.unit.Dp
import com.pokedaisy.app.companion.HomeCard
import com.pokedaisy.app.companion.HomeTab
import com.pokedaisy.app.companion.data.MonView
import com.pokedaisy.app.companion.data.SnapshotView
import com.pokedaisy.app.companion.data.TrainerCardInfo
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

/**
 * The companion's HOME tab ([HomeTab]): the player's cards (PARTY, MAP, TRAINER) placed by [HomeLayouts], the same
 * layout as the desktop's HOME, with a strip of shortcuts under them (a tab, or a QUICK MENU action through [actions])
 * and EDIT (SETTINGS > HOME TAB). A status bar along the top: the game, where you are (without a MAP card), money, the
 * clock.
 */
@Composable
internal fun HomeScreen(
    snapshot: SnapshotView,
    cards: List<HomeCard>,
    shortcuts: List<String>,
    trainerCard: TrainerCardInfo?,
    gameName: String,
    onOpenMon: (Int) -> Unit,
    onOpenTab: (String) -> Unit,
    /** Where TRAINER goes: CARD where the game has it, else DEX; null = TRAINER opens nothing. */
    trainerTab: String?,
    /** The QUICK MENU's actions, for the shortcuts that are one; null = they're drawn only. */
    actions: QuickActions? = null,
    /** EDIT: SETTINGS > HOME TAB; null = no button. */
    onEdit: (() -> Unit)? = null,
    modifier: Modifier = Modifier.fillMaxSize(),
) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    val money = snapshot.money ?: trainerCard?.money
    // A card with nothing to show isn't drawn (and its room goes to the others).
    val shown = cards.filter { c ->
        when (c) {
            HomeCard.PARTY -> true
            HomeCard.MAP -> snapshot.location.mapSecName.isNotEmpty()
            HomeCard.TRAINER -> trainerCard != null || snapshot.pokedex != null
        }
    }
    Column(modifier.testTag("home")) {
        HomeStatusBar(gameName, snapshot.location.mapSecName.takeIf { HomeCard.MAP !in shown && it.isNotEmpty() }, money, m)
        Spacer(Modifier.height(u * HomeLayouts.GAP))
        BoxWithConstraints(Modifier.fillMaxWidth().weight(1f)) {
            val short = LocalShortCompanion.current
            val text = HomeLayouts.Text(line = m.lineHeight / u, small = small.lineHeight / u)
            val w = maxWidth / u
            val h = maxHeight / u
            val edit = onEdit != null
            val layout = remember(w, h, short, shown, shortcuts.size, text, edit) {
                HomeLayouts.layout(w, h, short, shown, shortcuts.size, text, true, edit)
            }
            fun Modifier.at(b: HomeLayouts.Box) = offset(u * b.x, u * b.y).size(u * b.w, u * b.h)
            layout.party?.let { b -> HomeParty(snapshot.party, small, Modifier.at(b), onOpenMon) }
            layout.map?.let { b ->
                OptionListWindow(m, Modifier.at(b).soundClickable { onOpenTab("MAP") }) {
                    BoxWithConstraints(Modifier.fillMaxSize().padding(u * 4), contentAlignment = Alignment.Center) {
                        val mw = (maxWidth / u).toInt().coerceAtLeast(16)
                        val mh = ((maxHeight / u).toInt() - (small.lineHeight / u).toInt() * 2).coerceAtLeast(16)
                        HudMiniMap(snapshot, mw, mh, m, nameLines = 2) { onOpenTab("MAP") }
                    }
                }
            }
            for (p in layout.cards) {
                val open = when (p.card) {
                    HomeCard.TRAINER -> trainerTab
                    HomeCard.MAP -> "MAP"
                    else -> null
                }
                OptionListWindow(m, Modifier.at(p.box).then(if (open != null) Modifier.soundClickable { onOpenTab(open) } else Modifier)) {
                    Column(Modifier.fillMaxSize().padding(horizontal = u * 6, vertical = u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                        when (p.card) {
                            HomeCard.TRAINER -> TrainerLines(trainerCard, snapshot, small)
                            HomeCard.MAP -> GbaText(snapshot.location.mapSecName, OptionColors.label, OptionColors.labelShadow, small)
                            else -> {}
                        }
                    }
                }
            }
            layout.shortcuts?.let { b ->
                Row(Modifier.at(b), horizontalArrangement = Arrangement.spacedBy(u * HomeLayouts.GAP)) {
                    shortcuts.take(layout.shortcutCount).forEach { id ->
                        val action = HomeTab.actionOf(id)
                        val label = action?.let { tr(it.label) } ?: companionTabLabel(id)
                        ShortcutTile(label.takeIf { layout.shortcutLabels }, small, Modifier.width(u * layout.shortcutTileW).height(u * b.h),
                            icon = { size ->
                                if (action != null && actions != null) QuickIcon(action, snapshot, actions, size)
                                else TabIcons.forTab(id)?.let { PixelArt(it.bitmap, it.palette, Modifier.size(size)) }
                            }) {
                            if (action != null) actions?.run(action) else onOpenTab(id)
                        }
                    }
                }
            }
            layout.edit?.let { b ->
                ShortcutTile(tk("EDIT").takeIf { layout.shortcutLabels }, small, Modifier.at(b), icon = { size ->
                    PixelArt(PixelIcons.gear, mapOf('1' to OptionColors.label), Modifier.size(size))
                }) { onEdit?.invoke() }
            }
        }
    }
}

/** A shortcut: its icon over its name (the name left out where the strip is short). */
@Composable
private fun ShortcutTile(label: String?, small: GbaTextMetrics, modifier: Modifier, icon: @Composable (Dp) -> Unit, onClick: () -> Unit) {
    val u = small.u
    // A thin frame, not a window's: the strip is only an icon and a line high.
    Column(
        modifier.background(optionLook.listFill).border(u, OptionColors.divider).soundClickable(onClick = onClick).padding(u * 2),
        horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.Center,
    ) {
        Box(Modifier.size(u * HomeLayouts.TILE_ICON), contentAlignment = Alignment.Center) { icon(u * HomeLayouts.TILE_ICON) }
        if (label != null) GbaText(label, OptionColors.label, OptionColors.labelShadow, small, maxLines = 1)
    }
}

/** PARTY: the six in rows (icon, name and level, HP bar and numbers); a tap opens that Pokémon's summary. */
@Composable
private fun HomeParty(party: List<MonView>, small: GbaTextMetrics, modifier: Modifier, onOpen: (Int) -> Unit) {
    val u = small.u
    OptionListWindow(small, modifier) {
        Column(Modifier.fillMaxSize().padding(u * 3)) {
            for (i in 0 until 6) {
                val mon = party.getOrNull(i)
                Row(
                    Modifier.fillMaxWidth().weight(1f).then(if (mon != null) Modifier.soundClickable { onOpen(i) } else Modifier)
                        .padding(horizontal = u * 3),
                    verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(u * 4),
                ) {
                    if (mon == null) return@Row
                    SpeciesIcon(mon.iconAsset, u * 24, Modifier.size(u * 24))
                    Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(u)) {
                        Row(verticalAlignment = Alignment.CenterVertically) {
                            GbaText(mon.name, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 1)
                            if (!mon.isEgg) GbaText(tr("Lv{0}", mon.level), OptionColors.muted, OptionColors.mutedShadow, small)
                        }
                        // The bar draws its own HP label and numbers.
                        if (!mon.isEgg) HpBar(mon.hp, mon.maxHp, Modifier.fillMaxWidth())
                    }
                }
            }
        }
    }
}

/** TRAINER: play time, badges and the POKéDEX's count. */
@Composable
private fun TrainerLines(card: TrainerCardInfo?, snapshot: SnapshotView, small: GbaTextMetrics) {
    GbaText(tk("TRAINER"), OptionColors.muted, OptionColors.mutedShadow, small)
    if (card != null) {
        LabelValue(tk("TIME"), "${card.hours}:${card.minutes.toString().padStart(2, '0')}", small)
        LabelValue(tk("BADGES"), "${Integer.bitCount(card.badges)}", small)
    }
    val caught = snapshot.pokedex?.caught?.size ?: card?.dexCaught
    if (caught != null) LabelValue(tk("POKéDEX"), "$caught", small)
}

@Composable
private fun LabelValue(label: String, value: String, small: GbaTextMetrics) {
    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
        GbaText(label, OptionColors.muted, OptionColors.mutedShadow, small, Modifier.weight(1f), maxLines = 1)
        GbaText(value, OptionColors.label, OptionColors.labelShadow, small)
    }
}

/** The status bar along the top: the game's name, where you are (when no MAP card says it), money and the clock. */
@Composable
private fun HomeStatusBar(gameName: String, place: String?, money: Long?, m: GbaTextMetrics) {
    val time = remember { java.text.SimpleDateFormat("H:mm", java.util.Locale.ROOT).format(java.util.Date()) }
    val right = listOfNotNull(money?.let { "$" + "%,d".format(java.util.Locale.ROOT, it) }, time).joinToString("   ")
    OptionTitleWindow(listOfNotNull(gameName.ifEmpty { null }, place).joinToString(" · ").ifEmpty { tk("HOME") }, m, trailing = right)
}

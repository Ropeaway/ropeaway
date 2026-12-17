package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.N3dsCompanion
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.theme.AppColors
import com.pokedaisy.app.companion.ui.theme.AppTheme

/**
 * A 3DS game's companion panel (N3dsActivity, in the GBA / DS player's SidePanel, where COMPANION OPENS AS says): the
 * GBA / DS companion's tab bar ([N3dsCompanion.TABS]: PARTY, DEX, MAP, BAG, GUIDE, the gear), its chips and OPTION
 * windows over the app's backdrop. PARTY is the 3DS wings' party ([N3dsPartyWing]), BAG the bag by pocket, SETTINGS
 * the desktop 3DS companion's facts (GAME, TRAINER, PLACE); DEX, MAP and GUIDE say the 3DS reader doesn't fill them
 * yet ([N3dsCompanion.Page.NOT_READ]), MAP with the place when it's known. L / R step the tabs, up / down scroll.
 */
@Composable
fun N3dsCompanionScreen(
    view: N3dsCompanion.View,
    back: CompanionBack? = null,
    keys: CompanionKeys? = null,
    clickSound: () -> Unit = {},
    /** The tab shown first (screenshots, which can't tap). */
    initialTab: String = "PARTY",
) {
    CompanionScreenSize {
        CompositionLocalProvider(LocalCompanionBack provides back, LocalCompanionKeys provides keys, LocalClickSound provides clickSound) {
            AppTheme {
                var tab by remember { mutableStateOf(initialTab) }
                val scroll = rememberScrollState()
                val m = rememberGbaTextMetrics()
                val open: (String) -> Unit = { t -> if (t != tab) { tab = t; clickSound() } }
                CompanionKeyHandler { key, repeat ->
                    when (key) {
                        MenuKey.L, MenuKey.R -> { if (!repeat) open(N3dsCompanion.step(tab, if (key == MenuKey.R) 1 else -1)); true }
                        MenuKey.UP, MenuKey.DOWN -> { scroll.dispatchRawDelta(if (key == MenuKey.UP) -SCROLL_PX else SCROLL_PX); true }
                        else -> false
                    }
                }
                Box(Modifier.fillMaxSize().background(AppColors.bgBottom)) {
                    AppBackdrop()
                    Column(Modifier.fillMaxSize().padding(12.dp)) {
                        Row(
                            Modifier.fillMaxWidth().height(IntrinsicSize.Min).padding(top = 8.dp),
                            horizontalArrangement = Arrangement.spacedBy(4.dp),
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            N3dsCompanion.TABS.forEachIndexed { i, id ->
                                TabChip(tabLabel(id), tab == id, Modifier.weight(1f).testTag("tab-$id"), slot = i) { open(id) }
                            }
                            IconTabChip(PixelIcons.gear, tr("Settings"), tab == N3dsCompanion.SETTINGS, { open(N3dsCompanion.SETTINGS) },
                                slot = N3dsCompanion.TABS.size)
                        }
                        Spacer(Modifier.height(8.dp))
                        Box(Modifier.weight(1f).fillMaxWidth()) {
                            Column(Modifier.fillMaxSize().verticalScroll(scroll)) { Pane(tab, view, m) }
                        }
                    }
                }
            }
        }
    }
}

/** The tab's word: the GBA / DS companion's, BAG for "ITEMS". */
private fun tabLabel(id: String): String = when (id) {
    "PARTY" -> tr("PARTY")
    "DEX" -> tr("DEX")
    "MAP" -> tr("MAP")
    "ITEMS" -> tr("BAG")
    "GUIDE" -> tr("GUIDE")
    else -> tr(id)
}

@Composable
private fun Pane(tab: String, v: N3dsCompanion.View, m: GbaTextMetrics) {
    val page = N3dsCompanion.page(tab, v)
    when {
        tab == N3dsCompanion.SETTINGS -> Facts(N3dsCompanion.infoRows(v), m)
        page == N3dsCompanion.Page.NOT_READ -> NotRead(tab, if (tab == "MAP") v.place else null, m)
        tab == "PARTY" -> N3dsPartyWing(
            v.party.map { N3dsWingMon(it.name, it.level, it.hp, it.maxHp, it.egg, it.icon) },
            waiting = page == N3dsCompanion.Page.WAITING, m = m, modifier = Modifier.fillMaxWidth(),
        )
        tab == "ITEMS" -> Bag(v, page, m)
    }
}

/** BAG: a window a pocket, each item's name and how many; WAITING / NONE as the party says them. */
@Composable
private fun Bag(v: N3dsCompanion.View, page: N3dsCompanion.Page, m: GbaTextMetrics) {
    Column(Modifier.fillMaxWidth().padding(m.u * 4), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
        if (page != N3dsCompanion.Page.FILLED) {
            OptionTitleWindow(tk("BAG"), m, Modifier.fillMaxWidth())
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                GbaText(tr(if (page == N3dsCompanion.Page.WAITING) "WAITING" else "NONE"), OptionColors.titleText, OptionColors.titleShadow, m,
                    Modifier.padding(m.u * 3))
            }
            return@Column
        }
        N3dsCompanion.pockets(v.bag).forEach { (pocket, items) ->
            OptionTitleWindow(pocket, m, Modifier.fillMaxWidth(), trailing = items.size.toString())
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(m.u * 3), verticalArrangement = Arrangement.spacedBy(m.u * 2)) {
                    items.forEach { item ->
                        Row(verticalAlignment = Alignment.CenterVertically) {
                            GbaText(item.name, OptionColors.titleText, OptionColors.titleShadow, m, Modifier.weight(1f))
                            GbaText("x${item.count}", OptionColors.titleText, OptionColors.titleShadow, m)
                        }
                    }
                }
            }
        }
    }
}

/** A tab the 3DS reader can't fill yet: its title and a line saying so (MAP with the place first, when known). */
@Composable
private fun NotRead(tab: String, place: String?, m: GbaTextMetrics) {
    Column(Modifier.fillMaxWidth().padding(m.u * 4), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
        OptionTitleWindow(if (tab == "ITEMS") "BAG" else tab, m, Modifier.fillMaxWidth())
        OptionListWindow(m, Modifier.fillMaxWidth().testTag("n3ds-not-read")) {
            Column(Modifier.padding(m.u * 3), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
                if (place != null) Column {
                    GbaText(tr("PLACE"), OptionColors.hintBar, Color.Transparent, m)
                    GbaText(place, OptionColors.titleText, OptionColors.titleShadow, m, maxLines = 2)
                }
                GbaText(tr("This tab isn't read in 3DS games yet."), OptionColors.titleText, OptionColors.titleShadow, m, maxLines = 3)
            }
        }
    }
}

/** SETTINGS: the desktop 3DS companion's facts, a label over its value. */
@Composable
private fun Facts(rows: List<Pair<String, String>>, m: GbaTextMetrics) {
    Column(Modifier.fillMaxWidth().padding(m.u * 4), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
        OptionTitleWindow(tk("SETTINGS"), m, Modifier.fillMaxWidth())
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(m.u * 3), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
                rows.forEach { (label, value) ->
                    Column {
                        GbaText(tr(label), OptionColors.hintBar, Color.Transparent, m)
                        GbaText(value, OptionColors.titleText, OptionColors.titleShadow, m, maxLines = 2)
                    }
                }
            }
        }
    }
}

/** How far up / down scrolls a pane, px. */
private const val SCROLL_PX = 160f

package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.Dp
import com.pokedaisy.app.companion.Fame
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

private val GOLD = Color(0xFFF0B84A)
private val GOLD_TEXT = Color(0xFF3A2600)
private val BAR_BACK = Color(0xFF404858)

/**
 * The FAME tab (HALL OF FAME, [Fame]), as on the desktop: the picked game's record (CHAMPION and the day, or ON THE
 * WAY; its badges, bosses, POKéDEX, play time and DONE with a bar; its team), then EVERY GAME played, newest first,
 * each with its DONE bar. A tap on a game shows its record.
 */
@Composable
fun FameScreen(
    modifier: Modifier = Modifier,
    records: List<Fame.Record> = Fame.records.value,
    current: String? = Fame.current.value,
) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    var picked by rememberSaveable { mutableStateOf<String?>(null) }
    val shown = records.firstOrNull { it.crc == picked } ?: records.firstOrNull { it.crc == current } ?: records.firstOrNull()
    Column(modifier.fillMaxSize()) {
        OptionTitleWindow(
            companionTabLabel("FAME"), m,
            trailing = records.takeIf { it.isNotEmpty() }?.let { r -> tr("{0} OF {1} CHAMPION", r.count { it.champion }, r.size) },
        )
        Spacer(Modifier.height(u * 4))
        OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
            if (shown == null) {
                GbaText(
                    tr("Play a game and its record starts here: badges, bosses, catches, play time and the day you become champion."),
                    OptionColors.label, OptionColors.labelShadow, small, Modifier.padding(u * 8), maxLines = 4,
                )
                return@OptionListWindow
            }
            LazyColumn(Modifier.fillMaxSize()) {
                item(key = "record") { RecordCard(shown, m, small) }
                if (records.size > 1 || shown.crc != current) {
                    item(key = "every") {
                        GbaText(tk("EVERY GAME"), OptionColors.muted, OptionColors.mutedShadow, small,
                            Modifier.padding(start = u * 6, top = u * 8, bottom = u * 2))
                    }
                    items(records.size, key = { records[it].crc }) { i ->
                        val r = records[i]
                        GameRow(r, r.crc == shown.crc, r.crc == current, small, u, stripe = i % 2 == 1) { picked = r.crc }
                    }
                }
            }
        }
    }
}

@Composable
private fun RecordCard(r: Fame.Record, m: GbaTextMetrics, small: GbaTextMetrics) {
    val u = m.u
    Column(Modifier.fillMaxWidth().padding(horizontal = u * 8, vertical = u * 4), verticalArrangement = Arrangement.spacedBy(u * 2)) {
        GbaText(r.game.ifEmpty { "?" }, OptionColors.value, OptionColors.valueShadow, m, maxLines = 1)
        Row(verticalAlignment = Alignment.CenterVertically) {
            if (r.champion) {
                Box(Modifier.background(GOLD, RoundedCornerShape(u * 3)).padding(horizontal = u * 4, vertical = u)) {
                    GbaText(tr("CHAMPION"), GOLD_TEXT, Color.Transparent, small, maxLines = 1)
                }
                if (r.championAt > 0) {
                    Spacer(Modifier.width(u * 6))
                    GbaText(dateOf(r.championAt), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
                }
                if (r.championHours != 0 || r.championMinutes != 0) {
                    Spacer(Modifier.width(u * 6))
                    GbaText(tr("AT {0}", "%d:%02d".format(r.championHours, r.championMinutes)), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
                }
            } else {
                GbaText(tr("ON THE WAY"), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
            }
        }
        Spacer(Modifier.height(u * 2))
        if (r.badges >= 0) Fact(tk("BADGES"), tr("{0} OF {1}", r.badges, 8), small)
        if (r.bossTotal > 0) Fact(tk("BOSSES"), tr("{0} OF {1}", r.bosses, r.bossTotal), small)
        if (r.dexTotal > 0) Fact(tk("CAUGHT"), tr("{0} OF {1}", r.dexCaught, r.dexTotal), small)
        if (r.hours != 0 || r.minutes != 0) Fact(tk("PLAY TIME"), "%d:%02d".format(r.hours, r.minutes), small)
        Fact(tk("DONE"), "${r.percent}%", small)
        DoneBar(r.percent, u * 4)
        if (r.team.isNotEmpty()) {
            Spacer(Modifier.height(u * 4))
            GbaText(if (r.champion) tk("THE CHAMPION'S TEAM") else tk("TEAM NOW"), OptionColors.muted, OptionColors.mutedShadow, small)
            r.team.chunked(2).forEach { pair ->
                Row(Modifier.fillMaxWidth()) {
                    pair.forEach { mon ->
                        Row(Modifier.weight(1f).padding(end = u * 8), verticalAlignment = Alignment.CenterVertically) {
                            GbaText(mon.name, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 1)
                            if (mon.level > 0) GbaText(tr("Lv{0}", mon.level), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
                        }
                    }
                    if (pair.size == 1) Spacer(Modifier.weight(1f))
                }
            }
        }
    }
}

@Composable
private fun GameRow(r: Fame.Record, picked: Boolean, playing: Boolean, small: GbaTextMetrics, u: Dp, stripe: Boolean, onClick: () -> Unit) {
    Column(
        Modifier.fillMaxWidth()
            .background(if (picked) OptionColors.muted.copy(alpha = 0.18f) else if (stripe) OptionColors.muted.copy(alpha = 0.06f) else Color.Transparent)
            .soundClickable(onClick = onClick)
            .padding(horizontal = u * 8, vertical = u * 3),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            GbaText(r.game.ifEmpty { "?" }, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 1)
            if (playing) { GbaText(tr("PLAYING"), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1); Spacer(Modifier.width(u * 6)) }
            if (r.champion) { GbaText("★", GOLD, Color.Transparent, small, maxLines = 1); Spacer(Modifier.width(u * 4)) }
            GbaText("${r.percent}%", OptionColors.value, OptionColors.valueShadow, small, maxLines = 1)
        }
        Spacer(Modifier.height(u * 2))
        DoneBar(r.percent, u * 3)
    }
}

@Composable
private fun Fact(label: String, value: String, small: GbaTextMetrics) {
    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
        GbaText(label, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 1)
        GbaText(value, OptionColors.value, OptionColors.valueShadow, small, maxLines = 1)
    }
}

@Composable
private fun DoneBar(pct: Int, h: Dp) {
    Box(Modifier.fillMaxWidth().height(h).background(BAR_BACK)) {
        if (pct > 0) Box(Modifier.fillMaxWidth(pct / 100f).height(h).background(GOLD))
    }
}

private fun dateOf(t: Long): String =
    java.text.SimpleDateFormat("yyyy-MM-dd", java.util.Locale.ROOT).format(java.util.Date(t * 1000))

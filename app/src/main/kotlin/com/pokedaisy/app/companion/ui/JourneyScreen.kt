package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Box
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
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import com.pokedaisy.app.companion.Journey
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

private val KIND_COLOR = listOf(0xFF9AA1B2, 0xFFF0B84A, 0xFF9B7BE0, 0xFF4FB27A, 0xFF58A8F0, 0xFFE85D4A, 0xFFF0B84A).map { Color(it) }

/** The chips: a kind each ([Journey.KINDS] = ALL), shown once it has lines. */
private val CHIPS = listOf(Journey.KINDS to "ALL", Journey.BADGE to "BADGES", Journey.BOSS to "BOSSES",
    Journey.CATCH to "CATCHES", Journey.SHINY to "SHINIES", Journey.FALLEN to "FALLEN")

/** BADGES keeps becoming champion too. */
private fun kept(filter: Int, kind: Int) = filter == Journey.KINDS || kind == filter || (filter == Journey.BADGE && kind == Journey.CHAMPION)

/**
 * The JOURNEY tab ([Journey]), as on the desktop: the save's timeline, newest at the top, a line down the left with
 * each kind's dot on it, the play time it happened at, and chips that keep one kind.
 */
@Composable
fun JourneyScreen(modifier: Modifier = Modifier, log: Journey.Log = Journey.log.value) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    var filter by rememberSaveable { mutableIntStateOf(Journey.KINDS) }
    Column(modifier.fillMaxSize()) {
        OptionTitleWindow(
            companionTabLabel("JOURNEY"), m,
            trailing = log.events.takeIf { it.isNotEmpty() }?.let { tr("{0} BADGES  {1} CAUGHT", log.count(Journey.BADGE), log.count(Journey.CATCH)) },
        )
        Spacer(Modifier.height(u * 4))
        val chips = CHIPS.filter { (k, _) -> k == Journey.KINDS || log.events.any { kept(k, it.kind) } }
        if (chips.size > 1) {
            Row(Modifier.fillMaxWidth().horizontalScroll(rememberScrollState()), verticalAlignment = Alignment.CenterVertically) {
                chips.forEach { (k, label) ->
                    OptionButton(tk(label), small, onClick = { filter = k }, emphasis = filter == k)
                    Spacer(Modifier.width(u * 4))
                }
            }
            Spacer(Modifier.height(u * 4))
        }
        OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
            if (log.events.isEmpty()) {
                Column(Modifier.padding(u * 8)) {
                    GbaText(tr("NOTHING YET"), OptionColors.value, OptionColors.valueShadow, m)
                    GbaText(tr("Badges, bosses, catches and shinies show up here as they happen."), OptionColors.label, OptionColors.labelShadow, small, maxLines = 3)
                }
                return@OptionListWindow
            }
            val shown = log.events.asReversed().filter { kept(filter, it.kind) }
            LazyColumn(Modifier.fillMaxSize()) {
                items(shown.size) { i ->
                    val e = shown[i]
                    Row(Modifier.fillMaxWidth().height(u * 34).padding(horizontal = u * 6), verticalAlignment = Alignment.Top) {
                        Box(Modifier.width(u * 44).padding(top = u * 2), contentAlignment = Alignment.TopEnd) {
                            GbaText("%d:%02d".format(e.hours, e.minutes), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
                        }
                        Spacer(Modifier.width(u * 6))
                        // The line down the left, with the kind's dot on it.
                        Box(Modifier.width(u * 10).fillMaxHeight()) {
                            Box(Modifier.align(Alignment.TopCenter).width(u * 2).fillMaxHeight().background(OptionColors.muted.copy(alpha = 0.4f)))
                            Box(Modifier.padding(top = u * 5).align(Alignment.TopCenter).size(u * 10)
                                .background(KIND_COLOR.getOrElse(e.kind) { KIND_COLOR[0] }, RoundedCornerShape(u * 3)))
                        }
                        Spacer(Modifier.width(u * 8))
                        Column(Modifier.weight(1f)) {
                            GbaText(e.title, OptionColors.value, OptionColors.valueShadow, small, maxLines = 1)
                            if (e.detail.isNotEmpty()) GbaText(e.detail, OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
                        }
                    }
                }
            }
        }
    }
}

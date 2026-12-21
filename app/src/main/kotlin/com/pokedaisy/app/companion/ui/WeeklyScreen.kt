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
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.Dp
import com.pokedaisy.app.companion.Weekly
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

private val DONE_FILL = Color(0xFF4FB27A)
private val DONE_TEXT = Color(0xFF0E2A18)
private val FAILED = Color(0xFFE85D4A)
private val BAR = Color(0xFF58A8F0)
private val BAR_BACK = Color(0xFF404858)

/**
 * The WEEKLY tab ([Weekly]), as on the desktop: this week's challenges, each with its rules, then START (OPEN), its bar
 * (running), DONE, or why it ended early in red with TRY AGAIN. Days left in the title.
 */
@Composable
fun WeeklyScreen(
    modifier: Modifier = Modifier,
    week: Weekly.Week? = Weekly.week.value,
    now: Long = System.currentTimeMillis() / 1000,
    onStart: (Int) -> Unit = { Weekly.start(it) },
) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    Column(modifier.fillMaxSize()) {
        val days = week?.let { Weekly.daysLeft(it, now) }
        OptionTitleWindow(
            companionTabLabel("WEEKLY"), m,
            trailing = days?.let { if (it == 1) tr("LAST DAY") else tr("{0} DAYS LEFT", it) },
        )
        Spacer(Modifier.height(u * 4))
        OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
            if (week == null) {
                Column(Modifier.padding(u * 8)) {
                    GbaText(tr("NO CHALLENGES YET"), OptionColors.value, OptionColors.valueShadow, m)
                    GbaText(tr("This week's challenges download when the device is online."), OptionColors.label, OptionColors.labelShadow, small, maxLines = 3)
                }
                return@OptionListWindow
            }
            LazyColumn(Modifier.fillMaxSize()) {
                items(week.list.size) { i ->
                    ChallengeRow(week.list[i], m, small, u, divider = i < week.list.lastIndex) { onStart(i) }
                }
            }
        }
    }
}

@Composable
private fun ChallengeRow(c: Weekly.Challenge, m: GbaTextMetrics, small: GbaTextMetrics, u: Dp, divider: Boolean, onStart: () -> Unit) {
    Column(Modifier.fillMaxWidth().padding(horizontal = u * 8, vertical = u * 5), verticalArrangement = Arrangement.spacedBy(u * 2)) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            GbaText(c.title, OptionColors.value, OptionColors.valueShadow, m, Modifier.weight(1f), maxLines = 1)
            when (c.state) {
                Weekly.OPEN -> OptionButton(tk("START"), small, onClick = onStart, emphasis = true)
                Weekly.FAILED -> OptionButton(tk("TRY AGAIN"), small, onClick = onStart)
                Weekly.DONE -> Box(Modifier.background(DONE_FILL, RoundedCornerShape(u * 3)).padding(horizontal = u * 5, vertical = u)) {
                    GbaText(tr("DONE"), DONE_TEXT, Color.Transparent, small, maxLines = 1)
                }
                else -> GbaText("${c.progress} / ${c.count}", OptionColors.value, OptionColors.valueShadow, small, maxLines = 1)
            }
        }
        Weekly.rules(c).forEach { (key, n) -> GbaText(tr(key, n), OptionColors.label, OptionColors.labelShadow, small, maxLines = 1) }
        if (c.state != Weekly.OPEN) {
            Spacer(Modifier.height(u))
            Box(Modifier.fillMaxWidth().height(u * 4).background(BAR_BACK)) {
                val f = if (c.count > 0) c.progress.toFloat() / c.count else 0f
                if (f > 0f) Box(Modifier.fillMaxWidth(f).height(u * 4).background(if (c.state == Weekly.DONE) DONE_FILL else BAR))
            }
        }
        if (c.state == Weekly.FAILED && c.why.isNotEmpty()) GbaText(c.why, FAILED, Color.Transparent, small, maxLines = 1)
    }
    if (divider) Box(Modifier.fillMaxWidth().padding(horizontal = u * 6).height(u).background(OptionColors.muted.copy(alpha = 0.25f)))
}

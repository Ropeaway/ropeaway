package com.pokedaisy.app.saveedit

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors

/** How near a Pokemon is to evolving by its beauty (linux/contest.h's CT_*): [need] is the BEAUTY the game asks for, 0
 * when it doesn't evolve that way. */
data class ContestInfo(val state: Int, val need: Int) {
    /** What the page says about it. */
    val hint: String get() = when (state) {
        LEVEL_100 -> tr("It can't evolve: it's at level 100, so it won't level up again.")
        EVERSTONE -> tr("It won't evolve while it holds an Everstone.")
        NATIONAL -> tr("This game stops its evolution until you have the National Dex.")
        LOW -> tr("Evolves at a level up once BEAUTY is {0} or more.", need)
        READY -> tr("Evolves at its next level up.")
        else -> tr("Each runs from 0 to 255.")
    }

    /** The row's value among a Pokemon's sections. */
    fun summary(stats: List<Int>): String = when (state) {
        NONE -> stats.joinToString("/")
        READY -> tr("BEAUTY {0}, READY TO EVOLVE", stats[BEAUTY])
        else -> tr("BEAUTY {0}, EVOLVES AT {1}", stats[BEAUTY], need)
    }

    companion object {
        const val NONE = 0
        const val LEVEL_100 = 1
        const val EVERSTONE = 2
        const val NATIONAL = 3
        const val LOW = 4
        const val READY = 5

        /** The six in the games' own order. */
        val NAMES = listOf(tk("COOL"), tk("BEAUTY"), tk("CUTE"), tk("SMART"), tk("TOUGH"), tk("SHEEN"))
        const val BEAUTY = 1
        const val MOST = 255

        internal fun of(v: IntArray?) = if (v == null || v.size != 2) ContestInfo(NONE, 0) else ContestInfo(v[0], v[1])
    }
}

/**
 * EDIT SAVE's CONTEST STATS, the desktop's page (linux/main.c's editor_contest): READY TO EVOLVE first for a Pokemon
 * that evolves by its beauty (it gives it the BEAUTY the game asks for, so it evolves in the game at its next level up),
 * then the six stats with steps of 1 and 10, 0 and the most.
 */
@Composable
internal fun ContestPage(stats: List<Int>, info: ContestInfo, m: GbaTextMetrics, onSet: (List<Int>) -> Unit) {
    fun put(stat: Int, v: Int) = onSet(stats.toMutableList().also { it[stat] = v.coerceIn(0, ContestInfo.MOST) })
    BoxWithConstraints(Modifier.padding(m.u * 4)) {
        // A phone held upright: the words go over their buttons, which don't fit beside them.
        val narrow = maxWidth < 480.dp
        Column(Modifier.verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
            GbaText(info.hint, OptionColors.muted, OptionColors.mutedShadow, m, maxLines = 3)
            if (info.need > 0) {
                val enough = stats[ContestInfo.BEAUTY] >= info.need
                Labelled(tr("READY TO EVOLVE"), narrow, 1f, m) {
                    OptionButton(
                        when {
                            !enough -> tr("SET BEAUTY TO {0}", info.need)
                            info.state == ContestInfo.READY -> tk("YES")
                            else -> tk("NOT YET")
                        },
                        m, onClick = { put(ContestInfo.BEAUTY, info.need) }, enabled = !enough, emphasis = !enough, modifier = Modifier.weight(1f),
                    )
                }
            }
            for (i in ContestInfo.NAMES.indices) Labelled(tr(ContestInfo.NAMES[i]) + "  " + stats[i], narrow, 1.6f / 6f, m) {
                OptionButton("0", m, onClick = { put(i, 0) }, modifier = Modifier.weight(0.8f))
                OptionButton("-10", m, onClick = { put(i, stats[i] - 10) }, modifier = Modifier.weight(1.15f))
                OptionButton("-1", m, onClick = { put(i, stats[i] - 1) }, modifier = Modifier.weight(0.9f))
                OptionButton("+1", m, onClick = { put(i, stats[i] + 1) }, modifier = Modifier.weight(0.9f))
                OptionButton("+10", m, onClick = { put(i, stats[i] + 10) }, modifier = Modifier.weight(1.15f))
                OptionButton("255", m, onClick = { put(i, ContestInfo.MOST) }, modifier = Modifier.weight(1.15f))
            }
        }
    }
}

/** A label with its buttons: beside it ([share] of the buttons' width), or over them when [narrow]. */
@Composable
private fun Labelled(label: String, narrow: Boolean, share: Float, m: GbaTextMetrics, buttons: @Composable RowScope.() -> Unit) {
    if (narrow) Column(Modifier.fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(m.u)) {
        GbaText(label, OptionColors.label, OptionColors.labelShadow, m)
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(m.u * 3), content = buttons)
    } else Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(m.u * 3)) {
        GbaText(label, OptionColors.label, OptionColors.labelShadow, m, modifier = Modifier.weight(share).padding(top = m.u * 2))
        Row(Modifier.weight(1f), horizontalArrangement = Arrangement.spacedBy(m.u * 3), content = buttons)
    }
}

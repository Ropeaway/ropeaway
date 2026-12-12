package com.pokedaisy.app.companion.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.produceState
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.unit.Dp
import com.pokedaisy.app.companion.Recap
import com.pokedaisy.app.companion.data.GuideRomSource
import com.pokedaisy.app.companion.data.SnapshotView
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.i18n.trGuide
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.withContext

/**
 * WHERE WAS I? ([Recap]) over the game, top centre: where the player is, the play time and badges, the party with its
 * levels, and the next boss with its top level beside the party's best. It goes by itself after [Recap.SECONDS].
 */
@Composable
fun RecapHost(snapshot: SnapshotView, modifier: Modifier = Modifier, cardModifier: Modifier = Modifier, maxWidth: Dp) {
    val ago = Recap.shownAgo
    LaunchedEffect(ago) {
        if (ago == null) return@LaunchedEffect
        delay(Recap.SECONDS * 1000L)
        Recap.dismiss()
    }
    Box(modifier.fillMaxWidth(), contentAlignment = Alignment.TopCenter) {
        AnimatedVisibility(visible = ago != null, enter = fadeIn(tween(220)), exit = fadeOut(tween(220))) {
            RecapCard(snapshot, ago ?: 0L, cardModifier.widthIn(max = maxWidth))
        }
    }
}

@Composable
private fun RecapCard(snapshot: SnapshotView, ago: Long, modifier: Modifier) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    val guide = rememberGuide(snapshot.game, snapshot.pokedex, snapshot.guideTables)
    // The next boss the save hasn't beaten and its first team's top level (GUIDE > NEXT BOSS's first section).
    val p = snapshot.progress
    val boss = if (p == null) null else guide?.text?.let { it.bossesFor?.invoke(snapshot.mapGroup) ?: it.bosses }.orEmpty()
        .firstOrNull { !it.isDone(p) }
    val live = guide?.live
    val trainer = if (p == null) null else boss?.teams(p)?.firstOrNull()?.second
    val bossLevel by produceState(
        if (live != null && trainer != null) GuideRomSource.cachedParty(live, trainer)?.maxOfOrNull { it.level } else null,
        live, trainer,
    ) {
        if (live != null && trainer != null) value = withContext(Dispatchers.IO) { GuideRomSource.party(live, trainer)?.maxOfOrNull { it.level } }
    }
    val party = snapshot.party.take(6)
    val best = party.filter { !it.isEgg }.maxOfOrNull { it.level }
    Column(
        modifier
            .soundClickable { Recap.dismiss() }
            .drawBehind { drawLayeredBox(OptionColors.listLayers.inPx(u.toPx()), OptionColors.titleFill, radius = 3 * u.toPx()) }
            .padding(start = u * 10, end = u * 10, top = u * 8, bottom = u * 6),
        verticalArrangement = Arrangement.spacedBy(u * 2),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            GbaText(tr("WHERE WAS I?"), OptionColors.value, OptionColors.valueShadow, m, Modifier.weight(1f), maxLines = 1)
            val (key, n) = Recap.agoKey(ago)
            GbaText(tr(key, n), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
        }
        val facts = buildList {
            snapshot.location.mapSecName.takeIf { it.isNotEmpty() }?.let { add(it.uppercase().replace('É', 'é')) }
            snapshot.trainerCard?.let { c ->
                add(tr("PLAY TIME {0}", "%d:%02d".format(c.hours, c.minutes)))
                add(tr("BADGES {0}", Integer.bitCount(c.badges)))
            }
        }
        if (facts.isNotEmpty()) GbaText(facts.joinToString("  ·  "), OptionColors.label, OptionColors.labelShadow, small, maxLines = 2)
        // The party, two to a line: name and level, or FAINTED / EGG.
        party.chunked(2).forEach { pair ->
            Row(Modifier.fillMaxWidth()) {
                pair.forEach { mon ->
                    val what = when {
                        mon.isEgg -> tk("EGG")
                        mon.hp == 0 -> tr("FAINTED")
                        else -> tr("Lv{0}", mon.level)
                    }
                    Row(Modifier.weight(1f), verticalAlignment = Alignment.CenterVertically) {
                        GbaText(if (mon.isEgg) "" else mon.shownName, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 1)
                        Spacer(Modifier.width(u * 4))
                        GbaText(what, OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
                        Spacer(Modifier.width(u * 8))
                    }
                }
                if (pair.size == 1) Spacer(Modifier.weight(1f))
            }
        }
        boss?.let { b ->
            val parts = listOfNotNull(
                tr("NEXT: {0}", trGuide(b.title)),
                bossLevel?.let { tr("UP TO LV {0}", it) },
                best?.let { tr("YOUR BEST LV {0}", it) },
            )
            GbaText(parts.joinToString(" · "), OptionColors.value, OptionColors.valueShadow, small, maxLines = 2)
        }
        Spacer(Modifier.height(u * 2))
        GbaText(tr("Tap or press any button to carry on."), OptionColors.muted, OptionColors.mutedShadow, small, maxLines = 1)
    }
}

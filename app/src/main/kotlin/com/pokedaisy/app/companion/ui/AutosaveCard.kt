package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.Image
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
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.foundation.rememberScrollState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.Autosave
import com.pokedaisy.app.companion.i18n.tr

/** AUTOSAVE's question at the start: the game's name, the two summaries, the autosave's picture, [now] in seconds. */
data class AutosaveCardModel(
    val game: String,
    val save: Autosave.Info,
    val autosave: Autosave.Info,
    val thumb: ImageBitmap?,
    val now: Long,
)

// The desktop's card (linux/autosave_card.c): the QUICK MENU's glass, as WHERE WAS I's card there.
private val GLASS_FILL = Color(0xB8121620)
private val GLASS_EDGE = Color(0x66FFFFFF)
private val FOCUS = Color(0xFFFF7331)
private val INK = Color(0xFFF8F8F8)
private val INK_SHADOW = Color(0xFF303840)
private val MUTED = Color(0xFFA8B0C0)
private val GOOD = Color(0xFF80E0A0)
private val BUTTON = Color(0xFF303A48)

/** What the autosave was kept after, in the player's language ("" for none). */
fun autosaveEventText(a: Autosave.Info): String = when (a.kind) {
    Autosave.Kind.BADGE -> tr("AFTER A NEW BADGE")
    Autosave.Kind.CHAMPION -> tr("AFTER THE HALL OF FAME")
    Autosave.Kind.TRAINER -> tr("AFTER A TRAINER BATTLE")
    Autosave.Kind.CAUGHT -> if (a.arg.isNotEmpty()) tr("AFTER NEW POKEMON {0}", a.arg) else tr("AFTER A NEW POKEMON")
    Autosave.Kind.AREA -> if (a.arg.isNotEmpty()) tr("AFTER REACHING {0}", a.arg) else tr("AFTER A NEW AREA")
    Autosave.Kind.PLAYED -> tr("AFTER 10 MINUTES OF PLAY")
    Autosave.Kind.NONE -> ""
}

/** When a summary was made, as the desktop's card says it: JUST NOW, 5 MIN AGO, YESTERDAY... ("?" not known). */
fun autosaveAgoText(then: Long, now: Long): String {
    val (key, n) = Autosave.agoKey(then, now) ?: return "?"
    return when (key) {
        "JUST NOW" -> tr("JUST NOW")
        "{0} MIN AGO" -> tr("{0} MIN AGO", n)
        "{0} H AGO" -> tr("{0} H AGO", n)
        "YESTERDAY" -> tr("YESTERDAY")
        "{0} DAYS AGO" -> tr("{0} DAYS AGO", n)
        "{0} WEEKS AGO" -> tr("{0} WEEKS AGO", n)
        else -> tr("LONG AGO")
    }
}

/**
 * AUTOSAVE ([Autosave]): YOUR SAVE IS BEHIND, over the game before it starts - the desktop's card. The save and the
 * autosave side by side (SAVED, PLAY TIME, BADGES, PLACE, PARTY; the further one's facts in green), the autosave's
 * picture top right, and the two answers: RESTORE AUTOSAVE ([selected] 0, orange when picked) and PLAY FROM SAVE (1).
 * A tap on one answers ([onPick]); the controller's directions, A and B are the activity's.
 */
@Composable
fun AutosaveCard(model: AutosaveCardModel, selected: Int, onPick: (Int) -> Unit) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    val none = remember { MutableInteractionSource() }
    BoxWithConstraints(
        Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.6f))
            .clickable(interactionSource = none, indication = null) {},
        contentAlignment = Alignment.Center,
    ) {
        val pic = model.thumb != null && maxWidth >= 420.dp
        val shape = RoundedCornerShape(u * 4)
        Column(
            Modifier.widthIn(max = 720.dp).fillMaxWidth(0.94f).clip(shape).background(GLASS_FILL)
                .border(1.dp, GLASS_EDGE, shape).verticalScroll(rememberScrollState()).padding(u * 8),
            verticalArrangement = Arrangement.spacedBy(u * 3),
        ) {
            Row(verticalAlignment = Alignment.Top) {
                Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(u * 2)) {
                    GbaText(tr("YOUR SAVE IS BEHIND"), FOCUS, INK_SHADOW, m)
                    val event = autosaveEventText(model.autosave)
                    GbaText(listOf(model.game, event).filter { it.isNotEmpty() }.joinToString(" | "), MUTED, INK_SHADOW, small, maxLines = 2)
                    GbaText(tr("AN AUTOSAVE IS FURTHER ON THAN YOUR SAVE."), MUTED, INK_SHADOW, small, maxLines = 2)
                }
                if (pic) {
                    Spacer(Modifier.width(u * 6))
                    Image(
                        model.thumb!!, contentDescription = null, contentScale = ContentScale.Fit, filterQuality = FilterQuality.None,
                        modifier = Modifier.border(1.dp, GLASS_EDGE).padding(1.dp).height(u * 54).width(u * 81),
                    )
                }
            }
            AutosaveTable(model, small, u)
            // The two answers, the picked one lit.
            Row(Modifier.fillMaxWidth().padding(top = u * 4), horizontalArrangement = Arrangement.spacedBy(u * 8)) {
                listOf(tr("RESTORE AUTOSAVE"), tr("PLAY FROM SAVE")).forEachIndexed { i, label ->
                    val on = selected == i
                    val bshape = RoundedCornerShape(u * 3)
                    Box(
                        Modifier.weight(1f).clip(bshape).background(if (on) FOCUS else BUTTON)
                            .border(1.dp, if (on) FOCUS else GLASS_EDGE, bshape)
                            .soundClickable { onPick(i) }.padding(vertical = u * 6, horizontal = u * 4),
                        contentAlignment = Alignment.Center,
                    ) { GbaText(label, INK, INK_SHADOW, m) }
                }
            }
            GbaText(tr("YOUR SAVE FILE ISN'T CHANGED. SAVE IN THE GAME TO KEEP IT."), MUTED, INK_SHADOW, small, maxLines = 2)
            Box(Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
                GbaText(tr("A CHOOSE") + " | " + tr("B PLAY FROM SAVE"), MUTED, INK_SHADOW, small)
            }
        }
    }
}

/** The rows' names, YOUR SAVE and AUTOSAVE: the further one's facts in green (SAVED never: it says when). */
@Composable
private fun AutosaveTable(model: AutosaveCardModel, small: GbaTextMetrics, u: androidx.compose.ui.unit.Dp) {
    val sides = listOf(model.save, model.autosave).map { a ->
        val s = Autosave.side(a)
        listOf(if (a.`when` > 0) autosaveAgoText(a.`when`, model.now) else "?", s.time, s.badges, s.place, s.party)
    }
    val rows = listOf(tr("SAVED"), tr("PLAY TIME"), tr("BADGES"), tr("PLACE"), tr("PARTY"))
    val further = Autosave.further(model.autosave, model.save)
    Column(verticalArrangement = Arrangement.spacedBy(u * 2)) {
        Row {
            Spacer(Modifier.weight(0.8f))
            GbaText(tr("YOUR SAVE"), INK, INK_SHADOW, small, Modifier.weight(1f))
            GbaText(tr("AUTOSAVE"), FOCUS, INK_SHADOW, small, Modifier.weight(1f))
        }
        Box(Modifier.fillMaxWidth().height(1.dp).background(GLASS_EDGE))
        rows.forEachIndexed { r, label ->
            val differ = sides[0][r] != sides[1][r]
            Row {
                GbaText(label, MUTED, INK_SHADOW, small, Modifier.weight(0.8f))
                GbaText(sides[0][r], if (differ && further < 0 && r > 0) GOOD else INK, INK_SHADOW, small, Modifier.weight(1f))
                GbaText(sides[1][r], if (differ && further > 0 && r > 0) GOOD else INK, INK_SHADOW, small, Modifier.weight(1f))
            }
        }
    }
}

/**
 * REPEL STEPS' question ([com.pokedaisy.app.companion.RepelAsk]), the desktop's card in the same glass: USE ANOTHER
 * [name]?, how many are left ([left]), and NOT NOW (0) / USE ONE (1, [selected] lit). A tap answers ([onPick]); the
 * controller's directions, A and B are the activity's.
 */
@Composable
fun RepelAskCard(name: String, left: Int, selected: Int, onPick: (Int) -> Unit) = AskCard(
    tr("USE ANOTHER {0}?", name), tr("THE LAST ONE WORE OFF. YOU HAVE {0} LEFT.", left),
    listOf(tr("NOT NOW"), tr("USE ONE")), tr("B NOT NOW"), selected, onPick,
)

/** HEAL's question, on the same card: NO (0) / YES (1, lit first). */
@Composable
fun HealAskCard(selected: Int, onPick: (Int) -> Unit) = AskCard(
    tr("HEAL YOUR WHOLE TEAM?"), tr("HP, PP AND STATUS, AS AT THE NURSE. SAVE IN THE GAME TO KEEP IT."),
    listOf(tr("NO"), tr("YES")), tr("B NO"), selected, onPick,
)

@Composable
private fun AskCard(ask: String, detail: String, answers: List<String>, back: String, selected: Int, onPick: (Int) -> Unit) {
    val m = rememberGbaTextMetrics()
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    val none = remember { MutableInteractionSource() }
    Box(
        Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f))
            .clickable(interactionSource = none, indication = null) {},
        contentAlignment = Alignment.Center,
    ) {
        val shape = RoundedCornerShape(u * 4)
        Column(
            Modifier.widthIn(max = 420.dp).fillMaxWidth(0.9f).clip(shape).background(GLASS_FILL)
                .border(1.dp, GLASS_EDGE, shape).padding(u * 8),
            verticalArrangement = Arrangement.spacedBy(u * 3),
        ) {
            GbaText(ask, FOCUS, INK_SHADOW, m, maxLines = 2)
            GbaText(detail, MUTED, INK_SHADOW, small, maxLines = 2)
            Row(Modifier.fillMaxWidth().padding(top = u * 4), horizontalArrangement = Arrangement.spacedBy(u * 8)) {
                answers.forEachIndexed { i, label ->
                    val on = selected == i
                    val bshape = RoundedCornerShape(u * 3)
                    Box(
                        Modifier.weight(1f).clip(bshape).background(if (on) FOCUS else BUTTON)
                            .border(1.dp, if (on) FOCUS else GLASS_EDGE, bshape)
                            .soundClickable { onPick(i) }.padding(vertical = u * 6, horizontal = u * 4),
                        contentAlignment = Alignment.Center,
                    ) { GbaText(label, INK, INK_SHADOW, m) }
                }
            }
            Box(Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
                GbaText(tr("A CHOOSE") + " | " + back, MUTED, INK_SHADOW, small)
            }
        }
    }
}

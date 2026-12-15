package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.IntSize
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.theme.AppColors

/*
 * A 3DS game's wing panels (3DS LAYOUT WINGS and TOUCH IN WING, N3dsActivity): the party beside the game and the
 * trainer's facts on the other side, as the desktop draws them (linux/n3ds/n3ds_companion.cpp's drawWing): each one in
 * the app's OPTION windows, the party a row each with its icon from the player's own cart, its name, level and HP.
 */

/** One party member as the wing shows it; [icon] 32 x 32 ARGB from the cart (null: none known). */
data class N3dsWingMon(val name: String, val level: Int, val hp: Int, val maxHp: Int, val egg: Boolean, val icon: IntArray?) {
    override fun equals(other: Any?) = other is N3dsWingMon && name == other.name && level == other.level && hp == other.hp &&
        maxHp == other.maxHp && egg == other.egg && (icon === other.icon || icon.contentEquals(other.icon))
    override fun hashCode() = name.hashCode() * 31 + level * 7 + hp
}

/** The left wing: PARTY's title over a row a member; WAITING while the game hasn't loaded a save. */
@Composable
fun N3dsPartyWing(party: List<N3dsWingMon>, waiting: Boolean, m: GbaTextMetrics, modifier: Modifier = Modifier) {
    Column(modifier.padding(m.u * 4), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
        OptionTitleWindow(tk("PARTY"), m, Modifier.fillMaxWidth())
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(m.u * 3), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
                if (waiting || party.isEmpty()) {
                    GbaText(tr(if (waiting) "WAITING" else "NONE"), OptionColors.titleText, OptionColors.titleShadow, m)
                }
                party.forEach { mon -> PartyRow(mon, m) }
            }
        }
    }
}

@Composable
private fun PartyRow(mon: N3dsWingMon, m: GbaTextMetrics) {
    val icon: ImageBitmap? = remember(mon.icon) {
        mon.icon?.let { android.graphics.Bitmap.createBitmap(it, 32, 32, android.graphics.Bitmap.Config.ARGB_8888).asImageBitmap() }
    }
    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(Modifier.size(m.u * 32)) {
            if (icon != null) Canvas(Modifier.fillMaxSize()) {
                drawImage(icon, IntOffset.Zero, IntSize(32, 32), IntOffset.Zero, IntSize(size.width.toInt(), size.height.toInt()), filterQuality = FilterQuality.None)
            }
        }
        Spacer(Modifier.width(m.u * 3))
        Column(Modifier.weight(1f)) {
            GbaText(if (mon.egg) tr("EGG") else mon.name, OptionColors.titleText, OptionColors.titleShadow, m)
            if (!mon.egg) {
                GbaText(tr("Lv{0}", mon.level), OptionColors.titleText, OptionColors.titleShadow, m)
                HpLine(mon.hp, mon.maxHp, m)
            }
        }
    }
}

/** The HP bar, the game's green / yellow / red, in whole GBA pixels. */
@Composable
private fun HpLine(hp: Int, maxHp: Int, m: GbaTextMetrics) {
    val frac = if (maxHp <= 0) 0f else (hp.toFloat() / maxHp).coerceIn(0f, 1f)
    val fill = AppColors.hpColor(hp, maxHp)
    Canvas(Modifier.fillMaxWidth().height(m.u * 4)) {
        drawRect(Color(0xFF383838), Offset.Zero, size)
        val u = m.u.toPx()
        drawRect(Color(0xFF586068), Offset(u, u), Size(size.width - 2 * u, size.height - 2 * u))
        drawRect(fill, Offset(u, u), Size((size.width - 2 * u) * frac, size.height - 2 * u))
    }
}

/** The right wing: TRAINER's title over the facts, each a label over its value (GAME, TRAINER, PLACE, PARTY, BAG). */
@Composable
fun N3dsFactsWing(facts: List<Pair<String, String>>, m: GbaTextMetrics, modifier: Modifier = Modifier) {
    Column(modifier.padding(m.u * 4), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
        OptionTitleWindow(tk("TRAINER"), m, Modifier.fillMaxWidth())
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Column(Modifier.padding(m.u * 3), verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
                facts.forEach { (label, value) ->
                    Column {
                        GbaText(tr(label), OptionColors.hintBar, Color.Transparent, m)
                        GbaText(value, OptionColors.titleText, OptionColors.titleShadow, m, maxLines = 2)
                    }
                }
            }
        }
    }
}

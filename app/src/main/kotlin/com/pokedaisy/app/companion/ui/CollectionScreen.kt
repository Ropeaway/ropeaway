package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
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
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import com.pokedaisy.app.companion.data.save.SaveCollection
import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

private val SHINY = Color(0xFFF0B84A)
private val SHINY_TEXT = Color(0xFF3A2600)

/**
 * TOOLS > COLLECTION, as the desktop has it: every Pokémon in the saves read ([items], from [games]' saves), party and
 * PC, in one list. SEARCH (a name or a species), GAME (one save or ALL GAMES), SHINY ONLY and SORT narrow and order it;
 * the picked one's game and place show under the list, with OPEN (that save in the editor, on that Pokémon). Read only.
 */
@Composable
fun CollectionScreen(
    items: List<SaveCollection.Item>,
    games: List<String>,
    m: GbaTextMetrics,
    onBack: () -> Unit,
    onOpen: (SaveCollection.Item) -> Unit,
    modifier: Modifier = Modifier,
) {
    val small = rememberGbaTextMetrics(1f)
    val u = m.u
    var query by rememberSaveable { mutableStateOf("") }
    var game by rememberSaveable { mutableIntStateOf(-1) }
    var shinyOnly by rememberSaveable { mutableStateOf(false) }
    var sort by rememberSaveable { mutableStateOf(SaveCollection.Sort.NUMBER) }
    var picked by remember { mutableStateOf<SaveCollection.Item?>(null) }
    var pickGame by remember { mutableStateOf(false) }
    val shown = remember(items, game, shinyOnly, query, sort) { SaveCollection.shown(items, game, shinyOnly, query, sort) }
    val chosen = picked?.takeIf { it in shown }
    Column(modifier.fillMaxSize()) {
        OptionTitleWindow(
            tk("COLLECTION"), m, onBack = onBack,
            trailing = tr("{0} POKéMON · {1} KINDS", items.size, SaveCollection.species(items)),
        )
        Spacer(Modifier.height(u * 4))
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(u * 4), verticalAlignment = Alignment.CenterVertically) {
            OptionTextField(query, { query = it }, m, Modifier.weight(1f), placeholder = tk("SEARCH"), leadingIcon = PixelIcons.search)
            OptionButton(if (game < 0) tk("ALL GAMES") else games.getOrElse(game) { "?" }, m, { pickGame = true }, sidePadding = 6)
            OptionButton(tk("SHINY ONLY"), m, { shinyOnly = !shinyOnly }, emphasis = shinyOnly, sidePadding = 6)
            OptionButton(tk(sort.label), m, { sort = SaveCollection.Sort.entries[(sort.ordinal + 1) % SaveCollection.Sort.entries.size] }, sidePadding = 6)
        }
        Spacer(Modifier.height(u * 4))
        OptionListWindow(m, Modifier.fillMaxWidth().weight(1f)) {
            if (shown.isEmpty()) {
                GbaText(
                    if (items.isEmpty()) tr("No Pokémon yet: COLLECTION reads the saves the save editor can open. Save once in a game first.")
                    else tr("Nothing matches. Try another name, or ALL GAMES."),
                    OptionColors.label, OptionColors.labelShadow, small, Modifier.padding(u * 8), maxLines = 4,
                )
                return@OptionListWindow
            }
            LazyColumn(Modifier.fillMaxSize()) {
                items(shown.size) { i ->
                    val it = shown[i]
                    MonRow(it, it == chosen, i % 2 == 1, small) { picked = it }
                }
            }
        }
        Spacer(Modifier.height(u * 4))
        OptionListWindow(m, Modifier.fillMaxWidth()) {
            Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                val line = chosen?.let { c ->
                    val (key, n) = SaveCollection.where(c)
                    "${games.getOrElse(c.source) { "?" }} · ${tr(key, n)}"
                } ?: tr("Pick one to see its game and where it is.")
                GbaText(line, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f).padding(horizontal = u * 4), maxLines = 1)
                if (chosen != null) OptionButton(tk("OPEN"), m, { onOpen(chosen) }, emphasis = true, sidePadding = 6)
            }
        }
    }
    if (pickGame) {
        OptionSelector(
            tk("GAME"), (-1 until games.size).toList(), game, { if (it < 0) tk("ALL GAMES") else games[it] }, m,
            onPick = { game = it; pickGame = false }, onDismiss = { pickGame = false },
        )
    }
}

@Composable
private fun MonRow(it: SaveCollection.Item, picked: Boolean, stripe: Boolean, small: GbaTextMetrics, onClick: () -> Unit) {
    val u = small.u
    Row(
        Modifier.fillMaxWidth()
            .background(if (picked) OptionColors.muted.copy(alpha = 0.18f) else if (stripe) OptionColors.muted.copy(alpha = 0.06f) else Color.Transparent)
            .soundClickable(onClick = onClick)
            .padding(horizontal = u * 8, vertical = u * 3),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        GbaText(if (it.national > 0) "No.%03d".format(it.national) else "No.---", OptionColors.muted, OptionColors.mutedShadow, small, Modifier.width(u * 50), maxLines = 1)
        val name = if (it.egg) tr("EGG") else it.nick.ifEmpty { it.speciesName }
        GbaText(name, OptionColors.label, OptionColors.labelShadow, small, Modifier.weight(1f), maxLines = 1)
        if (!it.egg && it.nick.isNotEmpty() && !it.nick.equals(it.speciesName, ignoreCase = true)) {
            GbaText(it.speciesName, OptionColors.muted, OptionColors.mutedShadow, small, Modifier.padding(end = u * 6), maxLines = 1)
        }
        if (it.shiny) {
            androidx.compose.foundation.layout.Box(Modifier.background(SHINY, RoundedCornerShape(u * 3)).padding(horizontal = u * 4, vertical = u)) {
                GbaText(tr("SHINY"), SHINY_TEXT, Color.Transparent, small, maxLines = 1)
            }
            Spacer(Modifier.width(u * 6))
        }
        GbaText(if (it.egg) "" else tr("Lv{0}", it.level), OptionColors.value, OptionColors.valueShadow, small, Modifier.width(u * 28), maxLines = 1)
    }
}

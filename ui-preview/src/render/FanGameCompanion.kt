package render

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.width
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.data.FanArea
import com.pokedaisy.app.companion.data.FanBook
import com.pokedaisy.app.companion.data.FanBookWild
import com.pokedaisy.app.companion.data.FanItem
import com.pokedaisy.app.companion.data.FanMon
import com.pokedaisy.app.companion.data.FanMove
import com.pokedaisy.app.companion.data.FanPocket
import com.pokedaisy.app.companion.data.FanSpecies
import com.pokedaisy.app.companion.data.FanState
import com.pokedaisy.app.companion.data.FanWild
import com.pokedaisy.app.companion.ui.look.FanCompanionButton
import com.pokedaisy.app.companion.ui.look.FanGamePanel
import com.pokedaisy.app.companion.ui.look.FanTab
import com.pokedaisy.app.companion.ui.look.RopeLook

/** FAN GAMES' companion on the mkxp-z player (look/FanGamePanel.kt) over a made-up 4:3 game, with made-up creatures. */
private fun fanState(battle: Boolean) = FanState(
    player = "Daisy", map = "Mossy Route", mapId = 12,
    party = listOf(
        FanMon("Emberpup", name = "Ember", level = 24, hp = 61, maxHp = 70, types = listOf("FIRE")),
        FanMon("Galefinch", level = 22, hp = 18, maxHp = 58, types = listOf("NORMAL", "FLYING"), status = "PAR"),
        FanMon("Bubblefin", level = 21, hp = 64, maxHp = 64, types = listOf("WATER"), item = "Calm Shell"),
        FanMon("Pebblon", level = 19, hp = 0, maxHp = 55, types = listOf("ROCK", "GROUND")),
        FanMon("Sproutling", egg = true),
    ),
    wild = listOf(
        FanWild("Thornlet", 17, 20, listOf("GRASS")),
        FanWild("Voltmouse", 18, 18, listOf("ELECTRIC")),
        FanWild("Mothwick", 16, 19, listOf("BUG", "FIRE")),
    ),
    badges = 3, money = 18450, seconds = 12 * 3600 + 34 * 60, seen = 41, caught = 17,
    battle = battle,
    foes = if (battle) listOf(FanMon("Thornlet", level = 19, hp = 22, maxHp = 51, types = listOf("GRASS", "POISON"))) else emptyList(),
    foeTeam = if (battle) 3 else 0, foeAlive = if (battle) 2 else 0,
    mine = if (battle) FanMon(
        "Emberpup", level = 24, hp = 61, maxHp = 70, types = listOf("FIRE"),
        moves = listOf(
            FanMove("Ember Burst", "FIRE", 60, "SPECIAL", 20, 25),
            FanMove("Quick Tackle", "NORMAL", 40, "PHYSICAL", 30, 30),
            FanMove("Rock Toss", "ROCK", 50, "PHYSICAL", 12, 15),
            FanMove("Stern Look", "NORMAL", 0, "STATUS", 20, 20),
        ),
    ) else null,
)

private fun fanBook() = FanBook(
    pockets = listOf(
        FanPocket("Items", listOf(FanItem("Berry Jam", 4, "Restores 20 HP."), FanItem("Fog Pellet", 1, "Helps you get away."))),
        FanPocket("Medicine", listOf(FanItem("Fizzy Tonic", 6, "Restores 50 HP."), FanItem("Wake Drops", 2, "Wakes a sleeping one."))),
        FanPocket("Key Items", listOf(FanItem("Bent Rod", 1, "Fish in any water."), FanItem("Area Chart", 1, ""))),
    ),
    dex = listOf(
        FanSpecies("Sproutling", 2, listOf("GRASS")), FanSpecies("Thornlet", 1, listOf("GRASS", "POISON")),
        FanSpecies("Emberpup", 2, listOf("FIRE")), FanSpecies("Mothwick", 1, listOf("BUG", "FIRE")),
        FanSpecies("Bubblefin", 2, listOf("WATER")), FanSpecies("Unknown", 0, emptyList()),
        FanSpecies("Galefinch", 2, listOf("NORMAL", "FLYING")), FanSpecies("Voltmouse", 1, listOf("ELECTRIC")),
        FanSpecies("Pebblon", 2, listOf("ROCK", "GROUND")), FanSpecies("Unknown", 0, emptyList()),
        FanSpecies("Wisplet", 0, emptyList()), FanSpecies("Cragmaw", 1, listOf("ROCK", "DARK")),
    ),
    guide = listOf(
        FanArea("Meadow Lane", listOf(5), listOf(FanBookWild("Sproutling", 3, 5, "GRASS"), FanBookWild("Galefinch", 3, 4, "GRASS"))),
        FanArea("Mossy Route", listOf(12), listOf(
            FanBookWild("Thornlet", 17, 20, "GRASS"), FanBookWild("Voltmouse", 18, 18, "GRASS"),
            FanBookWild("Mothwick", 16, 19, "GRASS"), FanBookWild("Bubblefin", 15, 25, "FISHING"),
        )),
        FanArea("Ember Cave", listOf(14, 15), listOf(FanBookWild("Pebblon", 20, 23, "CAVE"), FanBookWild("Cragmaw", 22, 24, "CAVE"))),
    ),
)

/** [short]: two in the party, so the shot reaches HERE, QUICK INFO and PARTY WEAK TO. [empty]: none yet, as early in a
 *  game before the story gives the first one. */
fun fanGameCompanion(look: RopeLook, tab: FanTab?, battle: Boolean = false, short: Boolean = false, empty: Boolean = false): () -> (@Composable () -> Unit) = {
    {
        BoxWithConstraints(Modifier.fillMaxSize().background(Color.Black)) {
            // The game: a 4:3 picture in the middle (blocks, not a game frame).
            val gh = maxHeight
            val gw = gh * 4f / 3f
            Box(Modifier.align(Alignment.Center).width(gw).fillMaxHeight()) {
                Canvas(Modifier.fillMaxSize()) {
                    fun block(x: Float, y: Float, w: Float, h: Float, c: Long) =
                        drawRect(Color(c), Offset(x * size.width, y * size.height), Size(w * size.width, h * size.height))
                    if (battle) {
                        block(0f, 0f, 1f, 0.75f, 0xFFB8D8F0); block(0f, 0.5f, 1f, 0.25f, 0xFF88C070)
                        block(0.08f, 0.08f, 0.4f, 0.16f, 0xFFF8F8E8); block(0.62f, 0.12f, 0.22f, 0.26f, 0xFF60A050)
                        block(0.14f, 0.42f, 0.26f, 0.3f, 0xFFD06030); block(0.52f, 0.48f, 0.42f, 0.18f, 0xFFF8F8E8)
                        block(0f, 0.75f, 1f, 0.25f, 0xFF283850)
                    } else {
                        block(0f, 0f, 1f, 1f, 0xFF78B060)
                        for (i in 0 until 6) block(0.05f + i * 0.16f, 0.08f, 0.1f, 0.14f, 0xFF3F7A3A)
                        block(0f, 0.45f, 1f, 0.12f, 0xFFD8C090); block(0.44f, 0f, 0.12f, 1f, 0xFFD8C090)
                        block(0.47f, 0.46f, 0.06f, 0.1f, 0xFFC04040)
                        block(0.65f, 0.65f, 0.25f, 0.25f, 0xFF4878C0)
                    }
                }
            }
            if (tab == null) {
                Box(Modifier.offset(x = maxWidth / 2 + 26.dp, y = 6.dp)) { FanCompanionButton(look, look == RopeLook.NIGHT, dot = true, dim = true) {} }
            } else {
                val w = (maxWidth * 0.42f).coerceIn(260.dp, 440.dp)
                FanGamePanel(
                    look, look == RopeLook.NIGHT, fanState(battle).let { if (empty) it.copy(party = emptyList()) else if (short) it.copy(party = it.party.take(2)) else it }, fanBook(), tab, {}, {},
                    Modifier.align(Alignment.CenterEnd).width(w).fillMaxHeight(),
                    views = listOf("WINGS", "FULL SCREEN", "PANEL ONLY"), view = 0,
                )
            }
        }
    }
}

/** The companion on a second screen of its own (fangame/FanSecondScreen.kt): no close button, no VIEW row; [steered] by
 * the controller, a line around it. */
fun fanSecondScreen(tab: FanTab, battle: Boolean = false, steered: Boolean = false): () -> (@Composable () -> Unit) = {
    { FanGamePanel(RopeLook.STICKER, false, fanState(battle), fanBook(), tab, {}, null, Modifier.fillMaxSize(), steered = steered) }
}

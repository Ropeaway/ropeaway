package render

import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.toComposeImageBitmap
import com.pokedaisy.app.companion.ui.look.*
import java.io.File
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.fillMaxSize

/** HOME in the Ropeaway looks with a made-up library (no ROM art), for the side-by-side with the desktop. */
fun ropeHomeModel(): HomeModel {
    val logoFile = File("ropeaway-logo.png")
    val logo = if (logoFile.exists()) org.jetbrains.skia.Image.makeFromEncoded(logoFile.readBytes()).toComposeImageBitmap() else null
    fun g(key: String, title: String, console: String, c1: Long, c2: Long, vararg tags: HomeTag) =
        HomeGame(key, title, console, null, tags.toList(), Color(c1), Color(c2))
    val games = listOf(
        g("rr", "Radical Red", "GBA", 0xFF8A2D2D, 0xFFE58A6A, HomeTag("Hardcore", HomeTagKind.RED), HomeTag("Realmon", HomeTagKind.GREEN), HomeTag("QoL", HomeTagKind.TAN)),
        g("em", "Emerald", "GBA", 0xFF2F7A55, 0xFF7FE0A8, HomeTag("Official", HomeTagKind.PLAIN)),
        g("ub", "Unbound", "GBA", 0xFF3B3F8F, 0xFF9AA6F0, HomeTag("Realmon", HomeTagKind.GREEN), HomeTag("New story", HomeTagKind.PURPLE)),
        g("ga", "Gaia", "GBA", 0xFF2D6A8A, 0xFF8AD0E5, HomeTag("New story", HomeTagKind.PURPLE)),
        g("ro", "Emerald Rogue", "GBA", 0xFF5A2D8A, 0xFFC08AE5, HomeTag("Roguelite", HomeTagKind.TAN)),
        g("fr", "FireRed", "GBA", 0xFFB0452A, 0xFFF2B26A, HomeTag("Official", HomeTagKind.PLAIN)),
        g("pt", "Platinum", "NDS", 0xFF4A4A5A, 0xFFB8B8C8, HomeTag("Official", HomeTagKind.PLAIN)),
        g("gl", "Glazed", "GBA", 0xFF2A7A7A, 0xFF8AE5D8, HomeTag("Mixed", HomeTagKind.GREEN)),
    )
    val hero = HomeHero(
        game = 0,
        meta = "Played 2 h ago · GBA romhack · Kanto",
        about = "A harder take on the classic Kanto journey: smarter trainers, every creature catchable, and a long list of quality of life fixes.",
        where = "Celadon City · 4 badges",
        progress = 4f / 8f,
        slots = listOf(
            HomeSlot("Slot 1", "Celadon City · 4 badges", "31 h · Red · backed up today", empty = false, active = true),
            HomeSlot("Slot 2", "Pewter City · 1 badge", "3 h · Leaf · backed up 2 days ago", empty = false, active = false),
            HomeSlot("Slot 3", "Empty", "Start a new run here", empty = true, active = false),
        ),
    )
    val shelves = listOf(
        HomeShelf("Keep playing", "Played this week", listOf(0, 2, 4)),
        HomeShelf("Hard runs", "Tagged Hard", listOf(0, 4)),
        HomeShelf("All games", "8 games", games.indices.toList()),
    )
    return HomeModel(games, shelves, hero, view = 0, logo = logo, tabs = listOf("All 8", "GBA 4", "DS 2", "GB 1", "Hacks 3"), tab = 0)
}

fun ropeHome(look: RopeLook): () -> (@Composable () -> Unit) = {
    val m = ropeHomeModel()
    val content: @Composable () -> Unit = { HomeScreen(look, dark = false, model = m, actions = HomeActions()) }
    content
}

fun ropeSplash(look: RopeLook, at: Long): () -> (@Composable () -> Unit) = {
    val m = ropeHomeModel()
    val content: @Composable () -> Unit = {
        RopeSplash(splashColors(look, false, Color.White, Color.White), m.logo, still = false, onDone = {}, atMs = at)
    }
    content
}

/** The in-game side sheet over a stand-in game picture. */
fun ropeSheet(look: RopeLook, ask: String? = null, selected: SheetItem? = SheetItem.RESUME): () -> (@Composable () -> Unit) = {
    val content: @Composable () -> Unit = {
        androidx.compose.foundation.layout.Box(
            androidx.compose.ui.Modifier.fillMaxSize()
                .background(androidx.compose.ui.graphics.Brush.linearGradient(listOf(Color(0xFF3A6B3A), Color(0xFF7FB27F)))),
        ) {
            GameSheet(
                look, false,
                GameSheetModel("Radical Red", "Celadon City", "Saved 12 min ago", "From 12 min ago", fast = false, selected = selected, ask = ask),
                onItem = {}, onAnswer = {}, onDismiss = {},
            )
        }
    }
    content
}

/** COMPANION VIEW > FULL SCREEN's battle cards over a stand-in battle (blocks where a GBA battle keeps its boxes, no
 * game frames), the game's picture scaled up in the middle as the desktop's FULL SCREEN puts it. */
fun ropeBattleCards(look: RopeLook, buttons: Boolean = false): () -> (@Composable () -> Unit) = {
    {
        androidx.compose.foundation.layout.BoxWithConstraints(androidx.compose.ui.Modifier.fillMaxSize().background(Color(0xFF304830))) {
            val d = androidx.compose.ui.platform.LocalDensity.current.density
            val sw = constraints.maxWidth.toFloat()
            val sh = constraints.maxHeight.toFloat()
            val scale = minOf(sw / 240f, sh / 160f).toInt().coerceAtLeast(1)
            val gw = 240f * scale
            val gh = 160f * scale
            val game = androidx.compose.ui.geometry.Rect((sw - gw) / 2, (sh - gh) / 2, (sw + gw) / 2, (sh + gh) / 2)
            androidx.compose.foundation.Canvas(androidx.compose.ui.Modifier.fillMaxSize()) {
                fun block(x: Float, y: Float, w: Float, h: Float, c: Long) = drawRect(
                    Color(c), androidx.compose.ui.geometry.Offset(game.left + x * gw, game.top + y * gh),
                    androidx.compose.ui.geometry.Size(w * gw, h * gh),
                )
                block(0f, 0f, 1f, 0.7f, 0xFFC8E0F0); block(0f, 0.45f, 1f, 0.25f, 0xFF90C878)
                block(0.04f, 0.06f, 0.42f, 0.2f, 0xFFF8F8E8); block(0.6f, 0.08f, 0.26f, 0.32f, 0xFFC07040)
                block(0.1f, 0.4f, 0.3f, 0.3f, 0xFF5070B0); block(0.52f, 0.44f, 0.44f, 0.22f, 0xFFF8F8E8)
                block(0f, 0.7f, 1f, 0.3f, 0xFF283850)
            }
            val info = BattleCardInfo(
                "Emberpup", 23, 17, 52, listOf("Fire"), catchHint(17, 52, ""),
                listOf("Water Jet" to 200, "Quick Tackle" to 100, "Leaf Blade" to 50, "Mud Splash" to 200),
            )
            @Suppress("UNUSED_VARIABLE") val unused = d
            LookBattleCards(look, look == RopeLook.NIGHT, info, game, showMoves = !buttons, onHide = {})
        }
    }
}

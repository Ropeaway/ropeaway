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
        HomeShelf("Keep playing", "3 games", listOf(0, 2, 4), showAll = true),
        HomeShelf("Game Boy Advance", "7 games", listOf(4, 1, 5, 3, 7, 0, 2), showAll = true),
        HomeShelf("Nintendo DS", "1 game", listOf(6), showAll = true),
    )
    return HomeModel(
        games, shelves, hero, view = 0, logo = logo, tabs = listOf("All 8", "GBA 7", "DS 1", "Hacks 6"), tab = 0,
        sortLabel = "Sort: Name, A to Z", sortShort = "Sort: Name", groupLabel = "Group: Platform",
    )
}

/** Grid or List grouped by platform, one group folded; [sheet]: the Sort and group card open over it. */
fun ropeHomeArranged(look: RopeLook, view: Int, sheet: Boolean = false): () -> (@Composable () -> Unit) = {
    val base = ropeHomeModel()
    val m = HomeModel(
        base.games, base.shelves, base.hero, view = view, logo = base.logo, tabs = base.tabs, tab = 0,
        sections = listOf(
            HomeSection("Game Boy Advance", 7, false, listOf(4, 1, 5, 3, 7, 0, 2)),
            HomeSection("Nintendo DS", 1, true, emptyList()),
        ),
        sortLabel = "Sort: Name, A to Z", sortShort = "Sort: Name", groupLabel = "Group: Platform",
        filterLabel = if (sheet) "Filter: Hard" else "Filter", filtered = sheet,
        sheet = if (!sheet) null else listOf(
            HomeSheetRow("Sort by", listOf("Name", "Recently played", "Platform", "Play order", "Difficulty", "Date added"), listOf(true, false, false, false, false, false)),
            HomeSheetRow("Order", listOf("A to Z", "Z to A"), listOf(true, false)),
            HomeSheetRow("Group by", listOf("None", "Platform", "Type", "Region", "Status"), listOf(false, true, false, false, false)),
            HomeSheetRow("Only show games tagged", listOf("Any", "Original 3", "Romhack 5", "Hard 1", "Hardcore 1", "Realmon 2", "Fakemon 1", "Mixed 1", "New story 2", "QoL 1"),
                listOf(false, false, false, true, false, false, false, false, false, false)),
            HomeSheetRow(null, listOf("Done"), listOf(true)),
        ),
    )
    val content: @Composable () -> Unit = { HomeScreen(look, dark = false, model = m, actions = HomeActions()) }
    content
}

/** HOME's Shelves with SHELF LOOK: CARTRIDGES, a DS card, a 3DS card, a GB cart and a PC disc among the GBA carts. */
fun ropeHomeCarts(look: RopeLook, dark: Boolean = false): () -> (@Composable () -> Unit) = {
    val base = ropeHomeModel()
    val games = base.games.toMutableList()
    games[3] = games[3].copy(console = "GB")
    games[7] = games[7].copy(console = "3DS")
    games += HomeGame("lr", "Lantern Road", "PC", null, listOf(HomeTag("Fakemon", HomeTagKind.PURPLE)), Color(0xFF5A4A2A), Color(0xFFE0C88A))
    val shelves = listOf(
        HomeShelf("Keep playing", "4 games", listOf(0, 6, 3, 8), showAll = true),
        HomeShelf("Everything", "9 games", listOf(4, 1, 7, 5, 3, 0, 2, 6, 8), showAll = true),
    )
    val m = HomeModel(
        games, shelves, base.hero, view = 0, logo = base.logo, tabs = base.tabs, tab = 0,
        sortLabel = base.sortLabel, sortShort = base.sortShort, groupLabel = base.groupLabel, carts = true,
    )
    val content: @Composable () -> Unit = { HomeScreen(look, dark = dark, model = m, actions = HomeActions()) }
    content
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

/** BATTLE > FULL SCREEN CARDS' four cards in their first places over a stand-in battle (blocks where a GBA battle keeps
 * its boxes, no game frames), the game's picture scaled up in the middle as the desktop's puts it. [buttons] no longer
 * changes them (the command and move cards are always there). */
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
                you = "Bubblefin", youLevel = 25, youHp = 61, youMaxHp = 70,
            )
            @Suppress("UNUSED_VARIABLE") val unused = d to game to buttons
            LookBattleSlots(look, look == RopeLook.NIGHT, info, 0, onAction = null, onMove = null, onPut = { _, _ -> })
        }
    }
}

/** MY LOOK's shots: a made-up picture (a dusk sky over hills), drawn here so no file is needed. */
fun lookSamplePicture(): androidx.compose.ui.graphics.ImageBitmap {
    val img = androidx.compose.ui.graphics.ImageBitmap(1600, 1000)
    val c = androidx.compose.ui.graphics.Canvas(img)
    val p = androidx.compose.ui.graphics.Paint()
    p.shader = androidx.compose.ui.graphics.LinearGradientShader(
        androidx.compose.ui.geometry.Offset(0f, 0f), androidx.compose.ui.geometry.Offset(0f, 1000f),
        listOf(androidx.compose.ui.graphics.Color(0xFF2B3A67), androidx.compose.ui.graphics.Color(0xFFE88D67), androidx.compose.ui.graphics.Color(0xFFF7C59F)),
    )
    c.drawRect(0f, 0f, 1600f, 1000f, p)
    val sun = androidx.compose.ui.graphics.Paint().apply { color = androidx.compose.ui.graphics.Color(0xFFFFE3A3) }
    c.drawCircle(androidx.compose.ui.geometry.Offset(1150f, 560f), 120f, sun)
    fun hill(y: Float, col: Long, amp: Float, phase: Float) {
        val path = androidx.compose.ui.graphics.Path()
        path.moveTo(0f, 1000f)
        var x = 0f
        while (x <= 1600f) { path.lineTo(x, y + amp * kotlin.math.sin(x / 260f + phase)); x += 20f }
        path.lineTo(1600f, 1000f); path.close()
        c.drawPath(path, androidx.compose.ui.graphics.Paint().apply { color = androidx.compose.ui.graphics.Color(col) })
    }
    hill(700f, 0xFF6B4E71, 40f, 0f); hill(780f, 0xFF3F3B6C, 50f, 1.7f); hill(870f, 0xFF1F2544, 35f, 3.1f)
    return img
}

/** [f] with MY LOOK's pictures set (APP BACKGROUND, and the companion's: [companionMode]). */
fun withLookPictures(companionMode: Int, f: () -> (@Composable () -> Unit)): () -> (@Composable () -> Unit) = {
    val pic = lookSamplePicture()
    com.pokedaisy.app.companion.ui.look.LookPictures.app = pic
    com.pokedaisy.app.companion.ui.look.LookPictures.companionMode = companionMode
    f()
}

package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import app.cash.paparazzi.DeviceConfig
import app.cash.paparazzi.Paparazzi
import com.android.resources.Density
import com.android.resources.ScreenOrientation
import com.pokedaisy.app.companion.FieldHudLook
import com.pokedaisy.app.companion.FieldHudStyle
import com.pokedaisy.app.companion.QuickAction
import com.pokedaisy.app.companion.data.FlyResult
import com.pokedaisy.app.companion.data.FlyTargets
import org.junit.After
import org.junit.Before
import org.junit.Rule
import org.junit.Test

/**
 * The QUICK MENU (the QUICK MENU hotkey, L3) over the HUD's game frame on a 1920x1080 screen: every action (FLY dimmed -
 * nobody in the sample party knows it), a highlighted one with its hint, WHITE GLASS, and FLY's destination list.
 *
 *     ./gradlew :app:recordPaparazziDebug --tests '*QuickMenuScreenshotTest'
 */
class QuickMenuScreenshotTest {
    @get:Rule
    val paparazzi = Paparazzi(
        deviceConfig = DeviceConfig.PIXEL_5.copy(screenWidth = 1920, screenHeight = 1080, orientation = ScreenOrientation.LANDSCAPE),
        theme = "android:Theme.Material.NoActionBar",
    )

    private val setup = FieldHudScreenshotTest()

    @Before fun game() = setup.game()

    @After fun reset() = setup.reset()

    internal class Actions(val onBike: Boolean = false, val wild: Int = 100, val rewind: Boolean = true, val slow: Boolean = false) : QuickActions {
        override fun offered(action: QuickAction) = true
        override fun run(action: QuickAction) {}
        override fun flyTo(mapsec: Int, targets: FlyTargets) {}
        override fun riding() = onBike
        override fun wildEncounters() = wild
        override fun rewindOn() = rewind
        override fun slowOn() = slow
    }

    private fun shot(
        look: FieldHudLook = FieldHudLook.GLASS, moves: Int = 0, fly: FlyTargets? = null, ring: Boolean = false, labels: Boolean = true,
        actions: QuickActions = Actions(), repels: List<Int>? = null, shown: Set<QuickAction> = QuickAction.DEFAULTS,
        snapshot: com.pokedaisy.app.companion.data.SnapshotView = FieldHudScreenshotTest.snapshot,
    ) = paparazzi.snapshot {
        val state = QuickMenuState().apply {
            trigger(true)
            this.ring = ring
            this.labels = labels
            // The tiles the menu draws (set as it composes; the keys come before that here).
            items = QuickAction.entries
            repeat(moves) { key(MenuKey.RIGHT) }
            if (fly != null) this.fly = fly
            if (repels != null) this.repels = repels
        }
        Box(Modifier.fillMaxSize().background(Color.Black)) {
            FieldHudScene(FieldHudStyle(look = look), FieldHudScreenshotTest.wild)
            QuickMenu(state, snapshot, actions, shown, look)
        }
    }

    /** Just opened: the first tile (PC) highlighted. */
    @Test fun open() = shot()

    /** On FLY, which nobody knows: dimmed, saying why. */
    @Test fun dimmed() = shot(moves = 1)

    /** On FLASH, which nobody knows: dimmed, saying why. */
    @Test fun flash() = shot(moves = 2)

    /** On FLASH in a dark cave, a party Pokémon knowing it (the tile only shows then). */
    @Test fun flashDark() = shot(moves = 2, actions = object : QuickActions by Actions() {
        override fun flashDark() = true
    }, snapshot = FieldHudScreenshotTest.snapshot.let { s ->
        s.copy(party = s.party.mapIndexed { i, m -> if (i == 1) m.copy(moves = m.moves + com.pokedaisy.app.companion.data.MoveView("FLASH", "Normal", 20, 0, id = 148)) else m })
    })

    /** On the bike: the bag's own icon. */
    @Test fun bike() = shot(moves = 4)

    @Test fun whiteGlass() = shot(FieldHudLook.WHITE_GLASS, moves = 4)

    @Test fun window() = shot(FieldHudLook.WINDOW, moves = 5)

    /** On a bike: BIKE says GET OFF. */
    @Test fun riding() = shot(moves = 3, actions = Actions(onBike = true))

    /** WILD ENCOUNTERS switched off: its tile tagged OFF. */
    @Test fun wildOff() = shot(moves = 5, actions = Actions(wild = 0))

    /** STYLE RING (a device with a left stick), LABELS ON: the named tiles round the ring, each the same gap from the next. */
    @Test fun ring() = shot(ring = true, moves = 2)

    /** LABELS OFF: icons alone, the highlighted one named in the middle. */
    @Test fun ringIcons() = shot(ring = true, labels = false, moves = 2)

    @Test fun ringWhiteGlass() = shot(FieldHudLook.WHITE_GLASS, ring = true, moves = 6)

    @Test fun ringIconsWindow() = shot(FieldHudLook.WINDOW, ring = true, labels = false, moves = 5, actions = Actions(wild = 0))

    /** GRID, LABELS OFF: the hint line names the highlighted one. */
    @Test fun gridIcons() = shot(labels = false, moves = 3)

    /** The ring with only some actions picked in SETTINGS > QUICK MENU: the first [n], the first highlighted. */
    private fun ringOf(n: Int, labels: Boolean) = shot(ring = true, labels = labels, shown = QuickAction.entries.take(n).toSet())

    @Test fun ring4() = ringOf(4, true)
    @Test fun ring5() = ringOf(5, true)
    @Test fun ring6() = ringOf(6, true)
    @Test fun ring7() = ringOf(7, true)
    @Test fun ring8() = ringOf(8, true)
    @Test fun ring9() = ringOf(9, true)
    @Test fun ring4Icons() = ringOf(4, false)
    @Test fun ring5Icons() = ringOf(5, false)
    @Test fun ring6Icons() = ringOf(6, false)
    @Test fun ring7Icons() = ringOf(7, false)
    @Test fun ring8Icons() = ringOf(8, false)
    @Test fun ring9Icons() = ringOf(9, false)

    /** Three kinds of REPEL in the bag: which one. */
    @Test fun repelList() = shot(repels = listOf(86, 83, 84))

    /** FLY's places (Kanto's towns). */
    @Test fun flyList() = shot(fly = FlyTargets(FlyResult.OK, listOf(88, 89, 90, 91, 92, 93, 94, 95, 96, 97)))

    /** The desktop test's ring (OPEN's new tiles): REWIND to GUIDE with the states and COMPANION, SLOW on, one aimed. */
    @Test fun wheelNewTiles() = shot(ring = true, moves = 5, shown = WHEEL_SET, actions = Actions(slow = true))

    @Test fun wheelNewTilesIcons() = shot(ring = true, labels = false, moves = 8, shown = WHEEL_SET, actions = Actions(slow = true))

    /** REWIND while it's off: dimmed, saying why (the desktop's "REWIND is off"). */
    @Test fun wheelRewindOff() = shot(ring = true, moves = 3, shown = WHEEL_SET, actions = Actions(rewind = false))

    /** Every action switched on: the ring opens out for all eighteen. */
    @Test fun wheelEveryTile() = shot(ring = true, moves = 11, shown = QuickAction.entries.toSet())

    @Test fun gridEveryTile() = shot(moves = 11, shown = QuickAction.entries.toSet())

    /** SETTINGS > QUICK MENU with OPEN on HOLD, the cursor on it. */
    @Test fun settingsPage() = paparazzi.snapshot {
        val rows = quickMenuRows(
            QuickAction.DEFAULTS, "L3", com.pokedaisy.app.companion.QuickMenuStyle.RING, labels = true,
            setShown = {}, setStyle = {}, setLabels = {}, onHotkey = {}, hold = true,
        )
        Box(Modifier.fillMaxSize().background(Color(0xFF101418))) {
            GroupedRows(rows, rememberGbaTextMetrics(1f), cursor = 2, onClick = {})
        }
    }

    internal companion object {
        /** linux/test_quick_menu.c's test_ring_shot tiles (the app's FLY, FLASH, REPEL, BIKE, ROD and WILD left out). */
        val WHEEL_SET = setOf(
            QuickAction.PC, QuickAction.SAVE_STATE, QuickAction.LOAD_STATE, QuickAction.REWIND, QuickAction.FF, QuickAction.SLOW,
            QuickAction.SCREENSHOT, QuickAction.COMPANION, QuickAction.PARTY, QuickAction.BAG, QuickAction.MAP, QuickAction.GUIDE,
        )
    }
}

/** The ring with OPEN's new tiles on other screens: a phone sideways and upright, and a 1920x1200 tablet. */
abstract class QuickWheelScreenshots(w: Int, h: Int, orientation: ScreenOrientation, density: Density = Density.XXHIGH) {
    @get:Rule
    val paparazzi = Paparazzi(
        deviceConfig = DeviceConfig.PIXEL_5.copy(screenWidth = w, screenHeight = h, orientation = orientation, density = density),
        theme = "android:Theme.Material.NoActionBar",
    )

    private val setup = FieldHudScreenshotTest()

    @Before fun game() = setup.game()

    @After fun reset() = setup.reset()

    private fun shot(shown: Set<QuickAction>, moves: Int, labels: Boolean = true) = paparazzi.snapshot {
        val state = QuickMenuState().apply {
            trigger(true)
            ring = true
            this.labels = labels
            items = QuickAction.entries.filter { it in shown }
            repeat(moves) { key(MenuKey.RIGHT) }
        }
        Box(Modifier.fillMaxSize().background(Color.Black)) {
            FieldHudScene(FieldHudStyle(look = FieldHudLook.GLASS), FieldHudScreenshotTest.wild)
            QuickMenu(state, FieldHudScreenshotTest.snapshot, QuickMenuScreenshotTest.Actions(slow = true), shown, FieldHudLook.GLASS)
        }
    }

    @Test fun newTiles() = shot(QuickMenuScreenshotTest.WHEEL_SET, 5)

    @Test fun newTilesIcons() = shot(QuickMenuScreenshotTest.WHEEL_SET, 8, labels = false)

    @Test fun everyTile() = shot(QuickAction.entries.toSet(), 11)
}

/**     ./gradlew :app:recordPaparazziDebug --tests '*QuickWheel*' */
class QuickWheelPhoneSidewaysScreenshotTest : QuickWheelScreenshots(2400, 1080, ScreenOrientation.LANDSCAPE)

class QuickWheelPhoneUprightScreenshotTest : QuickWheelScreenshots(1080, 2400, ScreenOrientation.PORTRAIT)

class QuickWheelTabletScreenshotTest : QuickWheelScreenshots(1920, 1200, ScreenOrientation.LANDSCAPE, Density.XHIGH)

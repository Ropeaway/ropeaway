package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import app.cash.paparazzi.DeviceConfig
import app.cash.paparazzi.Paparazzi
import com.android.resources.Density
import com.android.resources.ScreenOrientation
import com.pokedaisy.app.SafetyNet
import com.pokedaisy.app.companion.StateSlots
import com.pokedaisy.app.companion.data.GameKind
import com.pokedaisy.app.companion.data.activeGame
import org.junit.Before
import org.junit.Rule
import org.junit.Test

/**
 * STATES with SAFETY NET's section under the slots ([com.pokedaisy.app.SafetyNet]): two kept states (a boss and a
 * shiny) and the empty third, on the Thor's bottom screen, a phone held sideways (the companion as a window), a phone
 * held upright (the companion under the game) and a 10" tablet; then the setting off. The pictures are made up here
 * (blocks of colour), never a game's.
 *
 *     ./gradlew :app:recordPaparazziDebug --tests '*SafetyNetScreenshotTest'
 */
class SafetyNetScreenshotTest {
    @get:Rule
    val paparazzi = Paparazzi(
        deviceConfig = DeviceConfig.PIXEL_5.copy(
            screenWidth = 1240, screenHeight = 1080, orientation = ScreenOrientation.LANDSCAPE,
        ),
        theme = "android:Theme.Material.NoActionBar",
    )

    @Before
    fun game() {
        activeGame = GameKind.FIRERED
        OptionColors.inGame = true
    }

    /** A made-up picture, 160 wide as the engine keeps one: sky, hills in [tint] and a path. */
    private fun picture(tint: Int): android.graphics.Bitmap {
        val px = IntArray(160 * 106) { k ->
            val x = k % 160
            val y = k / 160
            val rgb = when {
                y < 40 -> 0x88C8F8
                y < 70 + (x / 20) % 3 * 4 -> tint
                (x / 8 + y / 8) % 5 == 0 -> 0xE8D8A0
                else -> 0x58A848
            }
            (0xFF shl 24) or rgb
        }
        return android.graphics.Bitmap.createBitmap(px, 160, 106, android.graphics.Bitmap.Config.ARGB_8888)
    }

    private inner class Slots(private val on: Boolean = true, private val kept: Boolean = true) : StateSlots {
        // Never read from disk: STATES' cache holds them, keyed as its rows key them (a shot doesn't wait for a decode).
        private val boss = "made-up/boss.png"
        private val shiny = "made-up/shiny.png"

        init {
            StateThumbs.put("$boss@$KEPT_BOSS@0", picture(0x407838))
            StateThumbs.put("$shiny@$KEPT_SHINY@0", picture(0x6870C0))
        }
        override fun list() = (0..9).map { StateSlots.Slot(it, it == 1 || it == 2, if (it == 1 || it == 2) KEPT_SHINY else 0L, null) }
        override val currentIndex = 1
        override fun requestSave(index: Int) {}
        override fun requestLoad(index: Int) {}
        override fun requestUndoSave() {}
        override fun requestUndoLoad() {}
        override val safetyNetShown = true
        override val safetyNetOn = on
        override fun safety() = if (!kept) emptyList() else listOf(
            StateSlots.Safety(2, SafetyNet.Kept(SafetyNet.Kind.BOSS, "LEADER BRINE"), KEPT_BOSS, boss),
            StateSlots.Safety(0, SafetyNet.Kept(SafetyNet.Kind.SHINY, "GLIMMOTH"), KEPT_SHINY, shiny),
        )
    }

    @Composable
    private fun States(slots: StateSlots) =
        CompanionScreen(SampleCompanion.snapshot, slots, SampleCompanion.Settings(), initialTab = "STATES")

    /** The companion as a window over the game (SETTINGS > COMPANION VIEW), as on a one-screen device. */
    @Composable
    private fun Window(content: @Composable () -> Unit) {
        Box(Modifier.fillMaxSize().background(Color(0xFF3A5A4A))) {
            SidePanelHost(window = true, onClose = {}, compactText = true, content = content)
        }
    }

    /** The Thor's bottom screen. */
    @Test fun thor() = paparazzi.snapshot { CompanionScreenSize { States(Slots()) } }

    /** A phone held sideways (2400x1080): the companion window over the game. */
    @Test fun phoneSideways() {
        paparazzi.unsafeUpdateConfig(deviceConfig = DeviceConfig.PIXEL_6.copy(orientation = ScreenOrientation.LANDSCAPE,
            screenWidth = 2400, screenHeight = 1080))
        paparazzi.snapshot { Window { States(Slots()) } }
    }

    /** A phone held upright: the game on top, the companion under it. */
    @Test fun phoneUpright() {
        paparazzi.unsafeUpdateConfig(deviceConfig = DeviceConfig.PIXEL_6)
        paparazzi.snapshot {
            Column(Modifier.fillMaxSize().background(Color.Black)) {
                Box(Modifier.fillMaxWidth().weight(0.4f).background(Color(0xFF303030)))
                Box(Modifier.fillMaxWidth().weight(0.6f)) { CompanionScreenSize { States(Slots()) } }
            }
        }
    }

    /** A 10" tablet held sideways (1920x1200 at 240 dpi): the companion window. */
    @Test fun tablet() {
        paparazzi.unsafeUpdateConfig(deviceConfig = DeviceConfig.PIXEL_5.copy(
            screenWidth = 1920, screenHeight = 1200, orientation = ScreenOrientation.LANDSCAPE, density = Density.HIGH,
        ))
        paparazzi.snapshot { Window { States(Slots()) } }
    }

    /** The setting off, nothing kept yet: OFF on the title, three EMPTY rows. */
    @Test fun off() = paparazzi.snapshot { CompanionScreenSize { States(Slots(on = false, kept = false)) } }

    private companion object {
        const val KEPT_BOSS = 1_765_650_000_000L
        const val KEPT_SHINY = 1_765_560_000_000L
    }
}

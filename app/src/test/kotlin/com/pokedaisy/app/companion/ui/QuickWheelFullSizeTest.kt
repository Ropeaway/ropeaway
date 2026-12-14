package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.requiredSize
import androidx.compose.foundation.layout.wrapContentSize
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clipToBounds
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalDensity
import app.cash.paparazzi.DeviceConfig
import app.cash.paparazzi.Paparazzi
import com.android.resources.Density
import com.android.resources.ScreenOrientation
import com.pokedaisy.app.companion.FieldHudLook
import com.pokedaisy.app.companion.FieldHudStyle
import org.junit.After
import org.junit.Assume.assumeTrue
import org.junit.Before
import org.junit.Rule
import org.junit.Test

/**
 * The ring with OPEN's new tiles at a screen's full size, one pixel for one: Paparazzi scales anything over 1000 px down,
 * so the screen ([w] x [h]) is drawn in [cols] x [rows] pieces, each its own shot, to be put back together
 * (part_<row>_<col>, left to right, top to bottom).
 *
 *     ./gradlew :app:recordPaparazziDebug --tests '*QuickWheelFullSize*'
 */
abstract class QuickWheelFullSize(private val w: Int, private val h: Int, private val cols: Int, private val rows: Int, density: Density) {
    private val cw = w / cols
    private val ch = h / rows

    @get:Rule
    val paparazzi = Paparazzi(
        deviceConfig = DeviceConfig.PIXEL_5.copy(
            screenWidth = cw, screenHeight = ch, density = density,
            orientation = if (cw >= ch) ScreenOrientation.LANDSCAPE else ScreenOrientation.PORTRAIT,
        ),
        theme = "android:Theme.Material.NoActionBar",
    )

    private val setup = FieldHudScreenshotTest()

    @Before fun game() = setup.game()

    @After fun reset() = setup.reset()

    private fun part(row: Int, col: Int) {
        assumeTrue(row < rows && col < cols)
        paparazzi.snapshot {
            val state = QuickMenuState().apply {
                trigger(true)
                ring = true
                items = QuickMenuScreenshotTest.WHEEL_SET.sortedBy { it.ordinal }
                repeat(5) { key(MenuKey.RIGHT) }
            }
            val px = LocalDensity.current
            Box(Modifier.fillMaxSize().background(Color.Black).clipToBounds()) {
                Box(
                    Modifier.wrapContentSize(Alignment.TopStart, unbounded = true)
                        .offset(x = with(px) { -(col * cw).toDp() }, y = with(px) { -(row * ch).toDp() })
                        .requiredSize(with(px) { w.toDp() }, with(px) { h.toDp() }),
                ) {
                    FieldHudScene(FieldHudStyle(look = FieldHudLook.GLASS), FieldHudScreenshotTest.wild)
                    QuickMenu(state, FieldHudScreenshotTest.snapshot, QuickMenuScreenshotTest.Actions(slow = true), QuickMenuScreenshotTest.WHEEL_SET, FieldHudLook.GLASS)
                }
            }
        }
    }

    @Test fun part_0_0() = part(0, 0)
    @Test fun part_0_1() = part(0, 1)
    @Test fun part_0_2() = part(0, 2)
    @Test fun part_1_0() = part(1, 0)
    @Test fun part_1_1() = part(1, 1)
    @Test fun part_1_2() = part(1, 2)
    @Test fun part_2_0() = part(2, 0)
    @Test fun part_2_1() = part(2, 1)
}

class QuickWheelFullSizeTablet1920x1200Test : QuickWheelFullSize(1920, 1200, 2, 2, Density.XHIGH)

class QuickWheelFullSizeHandheld1920x1080Test : QuickWheelFullSize(1920, 1080, 2, 2, Density.XHIGH)

class QuickWheelFullSizePhoneSidewaysTest : QuickWheelFullSize(2400, 1080, 3, 2, Density.XXHIGH)

class QuickWheelFullSizePhoneUprightTest : QuickWheelFullSize(1080, 2400, 2, 3, Density.XXHIGH)

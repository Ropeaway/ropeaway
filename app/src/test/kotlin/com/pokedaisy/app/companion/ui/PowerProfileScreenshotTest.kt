package com.pokedaisy.app.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalDensity
import app.cash.paparazzi.DeviceConfig
import app.cash.paparazzi.Paparazzi
import com.android.resources.Density
import com.android.resources.ScreenOrientation
import com.pokedaisy.app.companion.BatteryStatus
import com.pokedaisy.app.companion.CompanionSettings
import com.pokedaisy.app.companion.DeviceBattery
import com.pokedaisy.app.companion.PowerNow
import com.pokedaisy.app.companion.PowerProfile
import com.pokedaisy.app.companion.PowerProfiles
import com.pokedaisy.app.companion.PowerSetting
import com.pokedaisy.app.companion.PowerSignals
import com.pokedaisy.app.companion.PowerValues
import com.pokedaisy.app.companion.data.GameKind
import com.pokedaisy.app.companion.data.activeGame
import org.junit.After
import org.junit.Before
import org.junit.Rule
import org.junit.Test

/**
 * POWER PROFILES ([com.pokedaisy.app.companion.PowerProfiles]) in the companion's SETTINGS: APP's POWER PROFILE row
 * (AUTO, ON BATTERY, with the leaf by the battery in the title), its pick-list, and EDIT PROFILES' page (BATTERY's FF
 * LIMIT changed to 2x), on the Thor's bottom screen, a phone held sideways (the companion as a window), a phone held
 * upright (the companion under the game) and a 10" tablet (1920x1200); then the top screen's status bar with the leaf.
 *
 *     ./gradlew :app:recordPaparazziDebug --tests '*PowerProfileScreenshotTest'
 */
class PowerProfileScreenshotTest {
    @get:Rule
    val paparazzi = Paparazzi(
        deviceConfig = DeviceConfig.PIXEL_5.copy(
            screenWidth = 1240, screenHeight = 1080, orientation = ScreenOrientation.LANDSCAPE,
        ),
        theme = "android:Theme.Material.NoActionBar",
    )

    @Before
    fun onBattery() {
        activeGame = GameKind.FIRERED
        OptionColors.inGame = true
        PowerNow.setting = PowerSetting.AUTO
        PowerNow.signals = PowerSignals(docked = false, onBattery = true)
        DeviceBattery.status.value = BatteryStatus(64, false)
    }

    @After
    fun plugged() {
        PowerNow.setting = PowerSetting.AUTO
        PowerNow.signals = PowerSignals()
        DeviceBattery.status.value = null
    }

    /** The sample settings with POWER PROFILE's: AUTO, BATTERY's FF LIMIT at 2x, the rest as they come. */
    private class Settings : CompanionSettings by SampleCompanion.Settings() {
        private val values = PowerProfile.entries.associateWith { PowerProfiles.defaults(it) }.toMutableMap().also {
            it[PowerProfile.BATTERY] = it.getValue(PowerProfile.BATTERY).copy(ffLimit = 200)
        }
        override val powerSetting get() = PowerNow.setting
        override fun setPowerSetting(v: PowerSetting) { PowerNow.setting = v }
        override fun powerValues(profile: PowerProfile) = values.getValue(profile)
        override fun setPowerValues(profile: PowerProfile, v: PowerValues) { values[profile] = v }
    }

    /**
     * SETTINGS' APP group as the companion draws it, its title with the battery and the leaf. (SETTINGS' own list opens
     * on FF / SPEED: scrolling it to a row takes a frame more than a snapshot has.)
     */
    @Composable
    private fun PowerRow() = CompanionScreenSize {
        val m = rememberGbaTextMetrics()
        Column(Modifier.fillMaxSize().background(Color(0xFF2E7766)).padding(m.u * 6)) {
            OptionTitleWindow("SETTINGS", m, trailing = "POKéMON FIRERED") {
                androidx.compose.foundation.layout.Spacer(Modifier.width(m.u * 8))
                BatteryIndicator(m)
            }
            androidx.compose.foundation.layout.Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                GroupedRows(
                    listOf(groupTitle("APP"), tipsRow(true) {}) +
                        powerProfileRows(PowerSetting.AUTO, PowerNow.active, pick = {}, edit = {}) +
                        listOf(
                            SettingRow("RECAP ON START", "ON") {},
                            SettingRow("LANGUAGE", "AUTO") {},
                        ),
                    m, cursor = 2, onClick = {},
                )
            }
        }
    }

    @Composable
    private fun EditProfiles() = CompanionScreen(
        SampleCompanion.snapshot, SampleCompanion.Slots, Settings(), initialTab = "SETTINGS", initialSettingsPage = "POWER",
    )

    /** POWER PROFILE's pick-list over the page, as a tap on the row opens it. */
    @Composable
    private fun PickList() = Box(Modifier.fillMaxSize()) {
        EditProfiles()
        OptionSelector(
            "POWER PROFILE", powerSettingLabels(), PowerSetting.AUTO.label, { it }, rememberGbaTextMetrics(),
            onPick = {}, onDismiss = {}, detail = ::powerSettingDetail,
        )
    }

    /** The companion as a window over the game (SETTINGS > COMPANION VIEW), as on a one-screen device. */
    @Composable
    private fun Window(content: @Composable () -> Unit) {
        Box(Modifier.fillMaxSize().background(Color(0xFF3A5A4A))) {
            SidePanelHost(window = true, onClose = {}, compactText = true, content = content)
        }
    }

    /** The game on top, the companion under it, as a phone held upright. */
    @Composable
    private fun Upright(content: @Composable () -> Unit) {
        Column(Modifier.fillMaxSize().background(Color.Black)) {
            Box(Modifier.fillMaxWidth().weight(0.4f).background(Color(0xFF303030)))
            Box(Modifier.fillMaxWidth().weight(0.6f)) { CompanionScreenSize(content) }
        }
    }

    private fun sideways() = paparazzi.unsafeUpdateConfig(deviceConfig = DeviceConfig.PIXEL_6.copy(
        orientation = ScreenOrientation.LANDSCAPE, screenWidth = 2400, screenHeight = 1080,
    ))

    private fun upright() = paparazzi.unsafeUpdateConfig(deviceConfig = DeviceConfig.PIXEL_6)

    private fun tablet() = paparazzi.unsafeUpdateConfig(deviceConfig = DeviceConfig.PIXEL_5.copy(
        screenWidth = 1920, screenHeight = 1200, orientation = ScreenOrientation.LANDSCAPE, density = Density.HIGH,
    ))

    /** The Thor's bottom screen: APP's rows, AUTO, ON BATTERY and the leaf in the title. */
    @Test fun thorRow() = paparazzi.snapshot { PowerRow() }

    @Test fun thorEdit() = paparazzi.snapshot { CompanionScreenSize { EditProfiles() } }

    @Test fun thorPick() = paparazzi.snapshot { CompanionScreenSize { PickList() } }

    @Test fun phoneSidewaysRow() { sideways(); paparazzi.snapshot { Window { PowerRow() } } }

    @Test fun phoneSidewaysEdit() { sideways(); paparazzi.snapshot { Window { EditProfiles() } } }

    @Test fun phoneSidewaysPick() { sideways(); paparazzi.snapshot { Window { PickList() } } }

    @Test fun phoneUprightRow() { upright(); paparazzi.snapshot { Upright { PowerRow() } } }

    @Test fun phoneUprightEdit() { upright(); paparazzi.snapshot { Upright { EditProfiles() } } }

    @Test fun phoneUprightPick() { upright(); paparazzi.snapshot { Upright { PickList() } } }

    @Test fun tabletRow() { tablet(); paparazzi.snapshot { Window { PowerRow() } } }

    @Test fun tabletEdit() { tablet(); paparazzi.snapshot { Window { EditProfiles() } } }

    @Test fun tabletPick() { tablet(); paparazzi.snapshot { Window { PickList() } } }

    /** The top screen's status bar on battery: the leaf before the battery. */
    @Test fun statusBarLeaf() {
        paparazzi.unsafeUpdateConfig(deviceConfig = DeviceConfig.PIXEL_5.copy(
            screenWidth = 1920, screenHeight = 1080, orientation = ScreenOrientation.LANDSCAPE,
        ))
        paparazzi.snapshot {
            Box(Modifier.fillMaxSize().background(Color.Black), contentAlignment = Alignment.Center) {
                val w = with(LocalDensity.current) { 1480.toDp() }
                Column(Modifier.width(w)) {
                    GameStatusBar("FireRed", "Pallet Town", 224300, "14:05", battery = BatteryStatus(64, false))
                    Box(Modifier.fillMaxWidth().aspectRatio(1.5f).background(Color(0xFF3A6B3A)))
                }
            }
        }
    }
}

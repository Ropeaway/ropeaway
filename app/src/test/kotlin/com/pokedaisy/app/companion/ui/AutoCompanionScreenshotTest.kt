package com.pokedaisy.app.companion.ui

import app.cash.paparazzi.DeviceConfig
import app.cash.paparazzi.Paparazzi
import com.android.resources.ScreenOrientation
import com.pokedaisy.app.companion.data.DecompIconSource
import com.pokedaisy.app.companion.data.GameKind
import com.pokedaisy.app.companion.data.NATIVE_FIRERED_REV1
import com.pokedaisy.app.companion.data.RomFileReader
import com.pokedaisy.app.companion.data.activeGame
import com.pokedaisy.app.companion.data.romGameCode
import com.pokedaisy.app.companion.data.romLanguage
import org.junit.Before
import org.junit.Rule
import org.junit.Test

/**
 * A FireRed hack read through AUTO (AutoCompanion): PARTY and ITEMS with STATES and ACHIEVEMENTS, AUTO on the tab bar,
 * and SETTINGS' PLAYS AS: AUTO. Sized like CompanionScreenshotTest (the Thor's bottom screen).
 */
class AutoCompanionScreenshotTest {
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
        romLanguage = 'E'
        romGameCode = ""
        OptionColors.inGame = true
        RomFileReader.load(RomFileReader.FIRERED_REV1_PATH)?.let { rom ->
            DecompIconSource.reader = rom
            DecompIconSource.tables = NATIVE_FIRERED_REV1.iconTables
            SampleCompanion.snapshot.party.forEach { DecompIconSource.get(it.species) }
        }
    }

    private fun shot(tab: String) = paparazzi.snapshot {
        CompanionScreenSize {
            CompanionScreen(SampleCompanion.snapshot.copy(auto = true), SampleCompanion.Slots, SampleCompanion.Settings(), initialTab = tab)
        }
    }

    @Test fun autoParty() = shot("PARTY")

    @Test fun autoSettings() = shot("SETTINGS")
}

package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.AutoBattle.BATTLE_WINGS
import com.pokedaisy.app.companion.AutoBattle.FULL_SCREEN_CARDS
import com.pokedaisy.app.companion.AutoBattle.SAME_AS_OVERWORLD
import com.pokedaisy.app.companion.AutoOpensAs.OVERLAY
import com.pokedaisy.app.companion.AutoOpensAs.SECOND_SCREEN
import com.pokedaisy.app.companion.AutoOpensAs.SIDE_PANEL_RIGHT
import com.pokedaisy.app.companion.AutoOpensAs.UNDER_GAME
import com.pokedaisy.app.companion.AutoOverworld.BOTH_SCREENS
import com.pokedaisy.app.companion.AutoOverworld.GAME_ONLY
import com.pokedaisy.app.companion.AutoOverworld.SINGLE_SCREEN_DETAILS
import com.pokedaisy.app.fangame.FanView
import com.pokedaisy.app.n3ds.N3dsScreenLayout
import org.junit.Assert.assertEquals
import org.junit.Test

/** AUTO layout (AutoLayout): every cell of the table, every fallback, the device-class detector and the words. The
 * desktop's test_auto_layout.c checks the same cells. */
class AutoLayoutTest {
    private val wings = AutoOverworld.WINGS

    private fun expect(
        p: AutoPicks, opensAs: AutoOpensAs, overworld: AutoOverworld, battle: AutoBattle, expand: Boolean,
        ds: DsLayout? = null, n3ds: N3dsScreenLayout? = null, fan: AutoFanView? = null,
    ) {
        assertEquals(opensAs, p.opensAs)
        assertEquals(overworld, p.overworld)
        assertEquals(battle, p.battle)
        assertEquals(expand, p.expand)
        assertEquals(ds, p.ds)
        assertEquals(n3ds, p.n3ds)
        assertEquals(fan, p.fan)
    }

    private fun pick(g: AutoGame, d: AutoDevice, s: AutoSupport = AutoSupport()) = AutoLayout.resolve(g, d, s)

    @Test fun gba() {
        expect(pick(AutoGame.GBA, AutoDevice.PHONE), SIDE_PANEL_RIGHT, SINGLE_SCREEN_DETAILS, BATTLE_WINGS, true)
        expect(pick(AutoGame.GBA, AutoDevice.TABLET), SIDE_PANEL_RIGHT, SINGLE_SCREEN_DETAILS, BATTLE_WINGS, true)
        expect(pick(AutoGame.GBA, AutoDevice.UPRIGHT), UNDER_GAME, SINGLE_SCREEN_DETAILS, SAME_AS_OVERWORLD, false)
        expect(pick(AutoGame.GBA, AutoDevice.TWO_SCREENS), SECOND_SCREEN, SINGLE_SCREEN_DETAILS, BATTLE_WINGS, true)
        expect(pick(AutoGame.GBA, AutoDevice.TV), SIDE_PANEL_RIGHT, SINGLE_SCREEN_DETAILS, FULL_SCREEN_CARDS, true)
    }

    @Test fun gb() {
        expect(pick(AutoGame.GB, AutoDevice.PHONE), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false)
        expect(pick(AutoGame.GB, AutoDevice.TABLET), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false)
        expect(pick(AutoGame.GB, AutoDevice.UPRIGHT), UNDER_GAME, SINGLE_SCREEN_DETAILS, SAME_AS_OVERWORLD, false)
        expect(pick(AutoGame.GB, AutoDevice.TWO_SCREENS), SECOND_SCREEN, wings, BATTLE_WINGS, false)
        expect(pick(AutoGame.GB, AutoDevice.TV), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false)
    }

    @Test fun nds() {
        expect(pick(AutoGame.NDS, AutoDevice.PHONE), SIDE_PANEL_RIGHT, BOTH_SCREENS, FULL_SCREEN_CARDS, false, ds = DsLayout.TOUCH_IN_WING)
        expect(pick(AutoGame.NDS, AutoDevice.TABLET), SIDE_PANEL_RIGHT, SINGLE_SCREEN_DETAILS, BATTLE_WINGS, false, ds = DsLayout.ONE_SCREEN)
        expect(pick(AutoGame.NDS, AutoDevice.UPRIGHT), UNDER_GAME, BOTH_SCREENS, SAME_AS_OVERWORLD, false, ds = DsLayout.STACKED)
        expect(pick(AutoGame.NDS, AutoDevice.TWO_SCREENS), SECOND_SCREEN, BOTH_SCREENS, BATTLE_WINGS, false, ds = DsLayout.ONE_SCREEN)
        expect(pick(AutoGame.NDS, AutoDevice.TV), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false, ds = DsLayout.WINGS)
    }

    @Test fun n3ds() {
        expect(pick(AutoGame.N3DS, AutoDevice.PHONE), SIDE_PANEL_RIGHT, BOTH_SCREENS, FULL_SCREEN_CARDS, false, n3ds = N3dsScreenLayout.TOUCH_IN_WING)
        expect(pick(AutoGame.N3DS, AutoDevice.TABLET), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false, n3ds = N3dsScreenLayout.WINGS)
        expect(pick(AutoGame.N3DS, AutoDevice.UPRIGHT), UNDER_GAME, BOTH_SCREENS, SAME_AS_OVERWORLD, false, n3ds = N3dsScreenLayout.STACKED)
        expect(pick(AutoGame.N3DS, AutoDevice.TWO_SCREENS), SECOND_SCREEN, BOTH_SCREENS, BATTLE_WINGS, false, n3ds = N3dsScreenLayout.ONE_SCREEN)
        expect(pick(AutoGame.N3DS, AutoDevice.TV), SIDE_PANEL_RIGHT, SINGLE_SCREEN_DETAILS, BATTLE_WINGS, false, n3ds = N3dsScreenLayout.ONE_SCREEN)
    }

    @Test fun fan() {
        expect(pick(AutoGame.FAN, AutoDevice.PHONE), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false, fan = AutoFanView.WINGS)
        expect(pick(AutoGame.FAN, AutoDevice.TABLET), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false, fan = AutoFanView.WINGS)
        expect(pick(AutoGame.FAN, AutoDevice.UPRIGHT), UNDER_GAME, GAME_ONLY, SAME_AS_OVERWORLD, false, fan = AutoFanView.FULL_SCREEN)
        expect(pick(AutoGame.FAN, AutoDevice.TWO_SCREENS), SECOND_SCREEN, GAME_ONLY, BATTLE_WINGS, false, fan = AutoFanView.FULL_SCREEN)
        expect(pick(AutoGame.FAN, AutoDevice.TV), SIDE_PANEL_RIGHT, GAME_ONLY, BATTLE_WINGS, false, fan = AutoFanView.FULL_SCREEN)
    }

    @Test fun nothingFallsBackWithEverythingSupported() {
        for (g in AutoGame.entries) for (d in AutoDevice.entries) assertEquals(emptySet<AutoFallback>(), pick(g, d).fellBack)
    }

    @Test fun noExpandIsOriginalWithWings() {
        val s = AutoSupport(expand = false)
        val p = pick(AutoGame.GBA, AutoDevice.PHONE, s)
        expect(p, SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false)
        assertEquals(setOf(AutoFallback.NO_EXPAND), p.fellBack)
        expect(pick(AutoGame.GBA, AutoDevice.TV, s), SIDE_PANEL_RIGHT, wings, FULL_SCREEN_CARDS, false)
        // Upright doesn't use EXPAND, so nothing fell back.
        val up = pick(AutoGame.GBA, AutoDevice.UPRIGHT, s)
        expect(up, UNDER_GAME, SINGLE_SCREEN_DETAILS, SAME_AS_OVERWORLD, false)
        assertEquals(emptySet<AutoFallback>(), up.fellBack)
    }

    @Test fun aGameTheCompanionCantReadGetsNoWings() {
        val s = AutoSupport(companionReads = false)
        val p = pick(AutoGame.GBA, AutoDevice.PHONE, s)
        expect(p, OVERLAY, GAME_ONLY, SAME_AS_OVERWORLD, true)
        assertEquals(setOf(AutoFallback.NO_COMPANION_READ), p.fellBack)
        expect(pick(AutoGame.GBA, AutoDevice.TWO_SCREENS, s), SECOND_SCREEN, GAME_ONLY, SAME_AS_OVERWORLD, true)
        expect(pick(AutoGame.GB, AutoDevice.TABLET, s), OVERLAY, GAME_ONLY, SAME_AS_OVERWORLD, false)
        expect(pick(AutoGame.GB, AutoDevice.UPRIGHT, s), UNDER_GAME, GAME_ONLY, SAME_AS_OVERWORLD, false)
        expect(pick(AutoGame.NDS, AutoDevice.PHONE, s), OVERLAY, BOTH_SCREENS, SAME_AS_OVERWORLD, false, ds = DsLayout.LARGE_SMALL)
        expect(pick(AutoGame.NDS, AutoDevice.TV, s), OVERLAY, GAME_ONLY, SAME_AS_OVERWORLD, false, ds = DsLayout.ONE_SCREEN)
        expect(pick(AutoGame.N3DS, AutoDevice.TABLET, s), OVERLAY, BOTH_SCREENS, SAME_AS_OVERWORLD, false, n3ds = N3dsScreenLayout.BOTH_SCREENS)
        // A fan game's companion is its own: the console companion's flag doesn't touch it.
        expect(pick(AutoGame.FAN, AutoDevice.PHONE, s), SIDE_PANEL_RIGHT, wings, BATTLE_WINGS, false, fan = AutoFanView.WINGS)
    }

    @Test fun aDsGameNotFollowedNeverGetsOneScreen() {
        val s = AutoSupport(dsFollowed = false)
        val p = pick(AutoGame.NDS, AutoDevice.TABLET, s)
        expect(p, SIDE_PANEL_RIGHT, BOTH_SCREENS, FULL_SCREEN_CARDS, false, ds = DsLayout.LARGE_SMALL)
        assertEquals(setOf(AutoFallback.NOT_FOLLOWED), p.fellBack)
        expect(pick(AutoGame.NDS, AutoDevice.TV, s), SIDE_PANEL_RIGHT, BOTH_SCREENS, FULL_SCREEN_CARDS, false, ds = DsLayout.TOUCH_IN_WING)
        expect(pick(AutoGame.NDS, AutoDevice.PHONE, s), SIDE_PANEL_RIGHT, BOTH_SCREENS, FULL_SCREEN_CARDS, false, ds = DsLayout.TOUCH_IN_WING)
        // With two screens its touch screen is on the bottom one anyway.
        expect(pick(AutoGame.NDS, AutoDevice.TWO_SCREENS, s), SECOND_SCREEN, BOTH_SCREENS, BATTLE_WINGS, false, ds = DsLayout.ONE_SCREEN)
        // Neither followed nor read: no wings on a TV, and no ONE SCREEN: both screens, one large.
        val neither = pick(AutoGame.NDS, AutoDevice.TV, s.copy(companionReads = false))
        assertEquals(DsLayout.LARGE_SMALL, neither.ds)
        assertEquals(setOf(AutoFallback.NOT_FOLLOWED, AutoFallback.NO_COMPANION_READ), neither.fellBack)
        assertEquals(AutoFallback.NOT_FOLLOWED.bit or AutoFallback.NO_COMPANION_READ.bit, neither.fellBackBits)
    }

    @Test fun dsPiecesChangesNothingYet() {
        for (d in AutoDevice.entries) {
            assertEquals(pick(AutoGame.NDS, d).ds, pick(AutoGame.NDS, d, AutoSupport(dsPieces = false)).ds)
        }
    }

    @Test fun a3dsTitleTheCompanionDoesntKnowGetsNoWings() {
        val s = AutoSupport(n3dsGen6 = false)
        val p = pick(AutoGame.N3DS, AutoDevice.PHONE, s)
        expect(p, OVERLAY, BOTH_SCREENS, SAME_AS_OVERWORLD, false, n3ds = N3dsScreenLayout.BOTH_SCREENS)
        assertEquals(setOf(AutoFallback.NO_3DS_TITLE), p.fellBack)
        expect(pick(AutoGame.N3DS, AutoDevice.TABLET, s), OVERLAY, BOTH_SCREENS, SAME_AS_OVERWORLD, false, n3ds = N3dsScreenLayout.BOTH_SCREENS)
        expect(pick(AutoGame.N3DS, AutoDevice.TV, s), OVERLAY, GAME_ONLY, SAME_AS_OVERWORLD, false, n3ds = N3dsScreenLayout.ONE_SCREEN)
        expect(pick(AutoGame.N3DS, AutoDevice.UPRIGHT, s), UNDER_GAME, BOTH_SCREENS, SAME_AS_OVERWORLD, false, n3ds = N3dsScreenLayout.STACKED)
    }

    @Test fun aFanGameWithNoCompanionIsFullScreen() {
        for (d in AutoDevice.entries) {
            val p = pick(AutoGame.FAN, d, AutoSupport(fanCompanion = false))
            assertEquals(AutoFanView.PANEL, p.fan)
            assertEquals(GAME_ONLY, p.overworld)
            assertEquals(SAME_AS_OVERWORLD, p.battle)
            assertEquals(setOf(AutoFallback.NO_FAN_COMPANION), p.fellBack)
        }
    }

    private fun detect(w: Int, h: Int, dp: Int, second: Boolean = false, external: Boolean = false, pad: Boolean = false) =
        AutoDevices.detect(AutoDeviceSignals(w, h, dp, second, external, pad))

    @Test fun detector() {
        assertEquals(AutoDevice.PHONE, detect(2400, 1080, 411))
        assertEquals(AutoDevice.UPRIGHT, detect(1080, 2400, 411))
        assertEquals(AutoDevice.TABLET, detect(2560, 1600, 800))
        assertEquals(AutoDevice.UPRIGHT, detect(1600, 2560, 800))
        // A Thor with SINGLE SCREEN off (Screens.forGame has the bottom screen); with it on, a phone-sized 16:9.
        assertEquals(AutoDevice.TWO_SCREENS, detect(1920, 1080, 360, second = true, pad = true))
        assertEquals(AutoDevice.PHONE, detect(1920, 1080, 360, pad = true))
        // A TV: the game on an external display with a controller; without the controller it isn't one.
        assertEquals(AutoDevice.TV, detect(1920, 1080, 0, external = true, pad = true))
        assertEquals(AutoDevice.TV, detect(1920, 1080, 0, second = true, external = true, pad = true))
        assertEquals(AutoDevice.TABLET, detect(1920, 1080, 0, external = true))
        // No dp (as the desktop): 16:10 and 16:9 are a tablet's shape, 20:9 and ultrawide a phone's.
        assertEquals(AutoDevice.TABLET, detect(1920, 1200, 0))
        assertEquals(AutoDevice.TABLET, detect(1920, 1080, 0))
        assertEquals(AutoDevice.PHONE, detect(2400, 1080, 0))
        assertEquals(AutoDevice.PHONE, detect(3440, 1440, 0))
        // A square fold counts as sideways; a screen not laid out yet as a tablet.
        assertEquals(AutoDevice.TABLET, detect(2208, 2208, 673))
        assertEquals(AutoDevice.TABLET, detect(0, 0, 0))
    }

    @Test fun wordsAndIdsMatchTheSettingsAndTheDesktop() {
        // DS LAYOUT and 3DS LAYOUT picks are the settings' own values, so their words are the settings' labels.
        assertEquals("TOUCH IN WING", DsLayout.TOUCH_IN_WING.label)
        assertEquals("LARGE + SMALL", DsLayout.LARGE_SMALL.label)
        assertEquals("BOTH SCREENS", N3dsScreenLayout.BOTH_SCREENS.label)
        // The ids the desktop's auto_layout.h uses.
        assertEquals(listOf(0, 1, 2, 3, 4, 5), AutoOpensAs.entries.map { it.id })
        assertEquals(listOf(0, 1, 2, 3), AutoOverworld.entries.map { it.id })
        assertEquals(listOf(0, 1, 2), AutoBattle.entries.map { it.id })
        assertEquals(listOf(0, 1, 2, 3, 4), AutoGame.entries.map { it.id })
        assertEquals(listOf(0, 1, 2, 3, 4), AutoDevice.entries.map { it.id })
        assertEquals(5, DsLayout.TOUCH_IN_WING.id)
        assertEquals(6, N3dsScreenLayout.TOUCH_IN_WING.id)
        assertEquals("SIDE PANEL, RIGHT", AutoOpensAs.SIDE_PANEL_RIGHT.word)
        assertEquals("SINGLE SCREEN WITH DETAILS", SINGLE_SCREEN_DETAILS.word)
        assertEquals("FULL SCREEN CARDS", FULL_SCREEN_CARDS.word)
        assertEquals("GB / GBC", AutoGame.GB.word)
        assertEquals("PANEL ONLY", AutoFanView.PANEL.word)
        // The fan view's keys are FanView's saved ones.
        for (f in AutoFanView.entries) assertEquals(f.key, FanView.of(f.key).key)
        assertEquals(FanView.FULL_SCREEN, FanView.of(AutoFanView.FULL_SCREEN.key))
        assertEquals(FanView.PANEL, FanView.of(AutoFanView.PANEL.key))
    }

    /** DS LAYOUT, 3DS LAYOUT, ASPECT and the fan view (AutoFollow): a pick by hand wins; with none (AUTO), AUTO's pick
     * for the screen shows; with no AUTO pick for the game type, the old defaults. */
    @Test fun aPickByHandWinsOverAuto() {
        val auto = LayoutScopes.AUTO
        assertEquals(DsLayout.TOUCH_IN_WING, AutoFollow.ds(auto, pick(AutoGame.NDS, AutoDevice.PHONE).ds))
        assertEquals(DsLayout.STACKED, AutoFollow.ds(DsLayout.STACKED.id, pick(AutoGame.NDS, AutoDevice.PHONE).ds))
        assertEquals(DsLayout.ONE_SCREEN, AutoFollow.ds(auto, null))
        assertEquals(DsLayout.ONE_SCREEN, AutoFollow.ds(99, null))
        assertEquals(N3dsScreenLayout.WINGS, AutoFollow.n3ds(auto, pick(AutoGame.N3DS, AutoDevice.TABLET).n3ds))
        assertEquals(N3dsScreenLayout.SIDE_BY_SIDE, AutoFollow.n3ds(N3dsScreenLayout.SIDE_BY_SIDE.id, N3dsScreenLayout.WINGS))
        assertEquals(N3dsScreenLayout.BOTH_SCREENS, AutoFollow.n3ds(auto, null))
        assertEquals(GameAspect.WIDE, AutoFollow.aspect(null, pick(AutoGame.GBA, AutoDevice.PHONE).expand))
        assertEquals(GameAspect.STRETCH, AutoFollow.aspect(GameAspect.STRETCH, true))
        assertEquals(GameAspect.ORIGINAL, AutoFollow.aspect(GameAspect.ORIGINAL, true))
        assertEquals(GameAspect.ORIGINAL, AutoFollow.aspect(null, pick(AutoGame.GBA, AutoDevice.UPRIGHT).expand))
        assertEquals(AutoFanView.FULL_SCREEN, AutoFollow.fan(AutoFollow.FAN_AUTO, pick(AutoGame.FAN, AutoDevice.UPRIGHT).fan))
        assertEquals(AutoFanView.PANEL, AutoFollow.fan("panel", AutoFanView.WINGS))
        assertEquals(AutoFanView.WINGS, AutoFollow.fan(null, null))
    }

    /** EXPAND: AUTO's pick where the game has it; a game EXPAND doesn't know gets ORIGINAL with wings, and says why. */
    @Test fun autoExpandAndItsFallback() {
        val none = pick(AutoGame.GBA, AutoDevice.TABLET, AutoSupport(expand = false))
        assertEquals(GameAspect.ORIGINAL, AutoFollow.aspect(null, none.expand))
        assertEquals(wings, none.overworld)
        assertEquals("No EXPAND for this game", AutoFollow.reason(none.fellBack, AutoFollow.Key.EXPAND))
        assertEquals(null, AutoFollow.reason(pick(AutoGame.GBA, AutoDevice.TABLET).fellBack, AutoFollow.Key.EXPAND))
        val notFollowed = pick(AutoGame.NDS, AutoDevice.TABLET, AutoSupport(dsFollowed = false))
        assertEquals("Its touch screen isn't followed", AutoFollow.reason(notFollowed.fellBack, AutoFollow.Key.DS))
        val unknown3ds = pick(AutoGame.N3DS, AutoDevice.TABLET, AutoSupport(n3dsGen6 = false))
        assertEquals("The companion doesn't know this game", AutoFollow.reason(unknown3ds.fellBack, AutoFollow.Key.N3DS))
        assertEquals(N3dsScreenLayout.BOTH_SCREENS, AutoFollow.n3ds(LayoutScopes.AUTO, unknown3ds.n3ds))
        val noFan = pick(AutoGame.FAN, AutoDevice.TABLET, AutoSupport(fanCompanion = false))
        assertEquals("No companion for this game", AutoFollow.reason(noFan.fellBack, AutoFollow.Key.FAN))
    }

    /** ON TV: DS LAYOUT ON TV and 3DS LAYOUT ON TV that follow AUTO take its TV column (the old ON TV defaults, WINGS
     * and ONE SCREEN, for games it knows), GBA EXPAND with the full screen cards, Game Boy wings. A pick by hand stays. */
    @Test fun theTvColumn() {
        val auto = LayoutScopes.AUTO
        assertEquals(DsLayout.WINGS, AutoFollow.ds(auto, pick(AutoGame.NDS, AutoDevice.TV).ds))
        assertEquals(DsLayout.TOUCH_IN_WING, AutoFollow.ds(auto, pick(AutoGame.NDS, AutoDevice.TV, AutoSupport(dsFollowed = false)).ds))
        assertEquals(DsLayout.SIDE_BY_SIDE, AutoFollow.ds(DsLayout.SIDE_BY_SIDE.id, pick(AutoGame.NDS, AutoDevice.TV).ds))
        assertEquals(N3dsScreenLayout.ONE_SCREEN, AutoFollow.n3ds(auto, pick(AutoGame.N3DS, AutoDevice.TV).n3ds))
        val gba = pick(AutoGame.GBA, AutoDevice.TV)
        assertEquals(GameAspect.WIDE, AutoFollow.aspect(null, gba.expand))
        assertEquals(FULL_SCREEN_CARDS, gba.battle)
        assertEquals(wings, pick(AutoGame.GB, AutoDevice.TV).overworld)
    }

    /** The one-time move: only the old defaults (DS ONE SCREEN, 3DS BOTH SCREENS, ORIGINAL, fan WINGS or nothing) follow
     * AUTO after it; every other value stays a pick. */
    @Test fun theOneTimeMoveTakesOnlyTheOldDefaults() {
        assertEquals(listOf(DsLayout.ONE_SCREEN), DsLayout.entries.filter { AutoFollow.dsMoves(it.id) })
        assertEquals(listOf(N3dsScreenLayout.BOTH_SCREENS), N3dsScreenLayout.entries.filter { AutoFollow.n3dsMoves(it.id) })
        assertEquals(listOf(GameAspect.ORIGINAL), GameAspect.entries.filter { AutoFollow.aspectMoves(it) })
        assertEquals(false, AutoFollow.aspectMoves(null))
        assertEquals(listOf(AutoFanView.WINGS), AutoFanView.entries.filter { AutoFollow.fanMoves(it.key) })
        assertEquals(true, AutoFollow.fanMoves(null))
    }
}

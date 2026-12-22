package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.n3ds.N3dsScreenLayout

/*
 * AUTO layout: what a game is shown as when the player hasn't picked a layout by hand at any level (Global, console
 * profile, this game). Pure: from the game type, the kind of device it plays on and what the game supports, the picks
 * for COMPANION OPENS AS, OVERWORLD, BATTLE, EXPAND, DS LAYOUT, 3DS LAYOUT and the fan game view. The desktop has the
 * same table, ids and words in linux/auto_layout.h (test_auto_layout.c): change one, change the other. AutoLayoutTest
 * checks every cell.
 *
 *            phone sideways        tablet sideways        upright          two screens       TV
 *   GBA      battle wings, EXPAND  battle wings, EXPAND   under the game   second screen     full screen cards, EXPAND
 *   GB/GBC   wings                 wings                  under the game   second screen     wings
 *   NDS      TOUCH IN WING         LARGE + SMALL          STACKED          bottom screen     WINGS
 *                                  (ONE SCREEN if followed)
 *   3DS      BOTH SCREENS          BOTH SCREENS           STACKED          bottom screen     ONE SCREEN
 *            (TOUCH IN WING, Gen 6/7)  (WINGS, Gen 6/7)
 *   Fan RPG  wings                 wings                  full width       second screen     full screen
 *
 * When the game can't do the pick: no EXPAND known, ORIGINAL with wings; the companion can't read the game, no wings
 * and the companion as an overlay; a DS game whose touch-screen moments aren't followed, never ONE SCREEN; a 3DS title
 * the companion doesn't know, no wings; a fan game with no companion, full screen with the panel only. A two-screen DS
 * or 3DS game keeps its touch screen on the bottom screen, so its layout says ONE SCREEN for the main one. Battle wings
 * on a DS or 3DS game only where its main screen shows one screen; with both on it, the full screen cards.
 *
 * COMPANION OPENS AS, OVERWORLD and BATTLE follow it while no level picks them (LayoutScopes' AUTO level,
 * PokeDaisyActivity.autoPicks). DS LAYOUT, 3DS LAYOUT (and their ON TV picks, from the TV column), EXPAND and the fan
 * game view follow it until one is picked by hand ([AutoFollow]).
 */

/** The game types (the console profiles). */
enum class AutoGame(val id: Int, val word: String) {
    GBA(0, "GBA"),
    GB(1, "GB / GBC"),
    NDS(2, "NDS"),
    N3DS(3, "3DS"),
    FAN(4, "FAN RPG"),
}

/** The kinds of device a game plays on ([AutoDevices.detect]). */
enum class AutoDevice(val id: Int, val word: String) {
    /** A phone held sideways (about 20:9). */
    PHONE(0, "PHONE SIDEWAYS"),
    /** A tablet held sideways (16:10). */
    TABLET(1, "TABLET SIDEWAYS"),
    /** Held upright: taller than wide. */
    UPRIGHT(2, "UPRIGHT"),
    /** A second screen the game uses (a Thor or an RP Duo with SINGLE SCREEN off). */
    TWO_SCREENS(3, "TWO SCREENS"),
    /** The game on an external display, played with a controller (DOCKED's AUTO rule). */
    TV(4, "TV"),
}

/** What the game supports. */
data class AutoSupport(
    /** GBA: EXPAND knows this game (it can be shown wide). */
    val expand: Boolean = true,
    /** The companion reads this game (its support isn't `unsupported`). */
    val companionReads: Boolean = true,
    /** NDS: its touch-screen moments are followed ([DsLayout.followed]). */
    val dsFollowed: Boolean = true,
    /** NDS: DsPieces knows its touch screens. Kept for TOUCH PIECES, which AUTO doesn't pick yet. */
    val dsPieces: Boolean = true,
    /** 3DS: the title is one N3dsGen6 knows (Gen 6 / 7). */
    val n3dsGen6: Boolean = true,
    /** Fan RPG: it has a companion. */
    val fanCompanion: Boolean = true,
)

/** COMPANION OPENS AS (its ids, in its order). UNDER THE GAME isn't a choice: upright, the companion is under the game. */
enum class AutoOpensAs(val id: Int, val word: String) {
    SIDE_PANEL_RIGHT(0, "SIDE PANEL, RIGHT"),
    SIDE_PANEL_LEFT(1, "SIDE PANEL, LEFT"),
    OVERLAY(2, "OVERLAY"),
    FULL_SCREEN(3, "FULL SCREEN"),
    SECOND_SCREEN(4, "SECOND SCREEN"),
    UNDER_GAME(5, "UNDER THE GAME"),
}

/** OVERWORLD (its ids). */
enum class AutoOverworld(val id: Int, val word: String) {
    GAME_ONLY(0, "GAME ONLY"),
    SINGLE_SCREEN_DETAILS(1, "SINGLE SCREEN WITH DETAILS"),
    WINGS(2, "WINGS"),
    BOTH_SCREENS(3, "BOTH SCREENS"),
}

/** BATTLE (its ids). */
enum class AutoBattle(val id: Int, val word: String) {
    BATTLE_WINGS(0, "BATTLE WINGS"),
    FULL_SCREEN_CARDS(1, "FULL SCREEN CARDS"),
    SAME_AS_OVERWORLD(2, "SAME AS OVERWORLD"),
}

/** The fan game view: [key] is fangame.FanView's saved key, the same view. */
enum class AutoFanView(val id: Int, val word: String, val key: String) {
    WINGS(0, "WINGS", "wings"),
    FULL_SCREEN(1, "FULL SCREEN", "full"),
    PANEL(2, "PANEL ONLY", "panel"),
}

/** What the game lacked that the picks went around. */
enum class AutoFallback(val bit: Int) {
    NO_EXPAND(1 shl 0),
    NO_COMPANION_READ(1 shl 1),
    NOT_FOLLOWED(1 shl 2),
    NO_3DS_TITLE(1 shl 3),
    NO_FAN_COMPANION(1 shl 4),
}

/** AUTO's picks for one game on one device. [ds], [n3ds], [fan]: null for another game type. */
data class AutoPicks(
    val opensAs: AutoOpensAs = AutoOpensAs.SIDE_PANEL_RIGHT,
    val overworld: AutoOverworld = AutoOverworld.SINGLE_SCREEN_DETAILS,
    val battle: AutoBattle = AutoBattle.BATTLE_WINGS,
    /** EXPAND on (else ORIGINAL). */
    val expand: Boolean = false,
    val ds: DsLayout? = null,
    val n3ds: N3dsScreenLayout? = null,
    val fan: AutoFanView? = null,
    val fellBack: Set<AutoFallback> = emptySet(),
) {
    /** The desktop's bits (auto_picks.fellBack). */
    val fellBackBits get() = fellBack.fold(0) { bits, f -> bits or f.bit }
}

/**
 * What the device-class detector looks at. [w] x [h]: the game's screen in pixels as it's held now. [smallestDp]: the
 * smallest screen width in dp (Configuration.smallestScreenWidthDp; 0: the shape decides). [secondScreen]: the game has
 * a second screen to use (Screens.forGame isn't null). [gameOnExternal]: the game's own screen is an external display
 * (Screens.isExternal). [controller]: a game controller is connected.
 */
data class AutoDeviceSignals(
    val w: Int,
    val h: Int,
    val smallestDp: Int = 0,
    val secondScreen: Boolean = false,
    val gameOnExternal: Boolean = false,
    val controller: Boolean = false,
)

object AutoDevices {
    /** A tablet from this smallest width in dp; without one, a screen narrower than 19:10 is a tablet's. */
    const val TABLET_DP = 600
    const val PHONE_ASPECT_X100 = 190

    fun detect(s: AutoDeviceSignals): AutoDevice = when {
        // DOCKED's AUTO rule (linux/docked.h): a TV or monitor with a controller.
        s.gameOnExternal && s.controller -> AutoDevice.TV
        s.secondScreen -> AutoDevice.TWO_SCREENS
        s.h > s.w -> AutoDevice.UPRIGHT
        s.smallestDp > 0 -> if (s.smallestDp >= TABLET_DP) AutoDevice.TABLET else AutoDevice.PHONE
        s.h <= 0 -> AutoDevice.TABLET
        s.w.toLong() * 100 >= s.h.toLong() * PHONE_ASPECT_X100 -> AutoDevice.PHONE
        else -> AutoDevice.TABLET
    }
}

object AutoLayout {
    fun resolve(game: AutoGame, device: AutoDevice, s: AutoSupport = AutoSupport()): AutoPicks {
        val upright = device == AutoDevice.UPRIGHT
        val two = device == AutoDevice.TWO_SCREENS
        val fell = mutableSetOf<AutoFallback>()

        // Whether the companion has anything to show for this game.
        val reads = when (game) {
            AutoGame.N3DS -> {
                if (!s.n3dsGen6) fell += AutoFallback.NO_3DS_TITLE
                s.companionReads && s.n3dsGen6
            }
            AutoGame.FAN -> {
                if (!s.fanCompanion) fell += AutoFallback.NO_FAN_COMPANION
                s.fanCompanion
            }
            else -> s.companionReads
        }
        if (!s.companionReads && game != AutoGame.FAN) fell += AutoFallback.NO_COMPANION_READ

        // Under the game upright, on the second screen with two, an overlay over a game it can't read.
        val opensAs = when {
            upright -> AutoOpensAs.UNDER_GAME
            two -> AutoOpensAs.SECOND_SCREEN
            !reads -> AutoOpensAs.OVERLAY
            else -> AutoOpensAs.SIDE_PANEL_RIGHT
        }
        val base = AutoPicks(opensAs = opensAs)
        val picks = when (game) {
            AutoGame.GBA -> {
                if (!upright && !s.expand) fell += AutoFallback.NO_EXPAND
                base.copy(
                    expand = !upright && s.expand,
                    // ORIGINAL leaves room beside the game: wings in it.
                    overworld = when {
                        !reads -> AutoOverworld.GAME_ONLY
                        !upright && !s.expand -> AutoOverworld.WINGS
                        else -> AutoOverworld.SINGLE_SCREEN_DETAILS
                    },
                    battle = when {
                        upright || !reads -> AutoBattle.SAME_AS_OVERWORLD
                        device == AutoDevice.TV -> AutoBattle.FULL_SCREEN_CARDS
                        else -> AutoBattle.BATTLE_WINGS
                    },
                )
            }
            AutoGame.GB -> base.copy(
                overworld = when {
                    !reads -> AutoOverworld.GAME_ONLY
                    upright -> AutoOverworld.SINGLE_SCREEN_DETAILS
                    else -> AutoOverworld.WINGS
                },
                battle = if (upright || !reads) AutoBattle.SAME_AS_OVERWORLD else AutoBattle.BATTLE_WINGS,
            )
            AutoGame.NDS -> {
                if (!s.dsFollowed) fell += AutoFallback.NOT_FOLLOWED
                var ds = when (device) {
                    AutoDevice.PHONE -> DsLayout.TOUCH_IN_WING
                    AutoDevice.TABLET -> if (s.dsFollowed) DsLayout.ONE_SCREEN else DsLayout.LARGE_SMALL
                    AutoDevice.UPRIGHT -> DsLayout.STACKED
                    AutoDevice.TWO_SCREENS -> DsLayout.ONE_SCREEN // the touch screen on the bottom screen
                    AutoDevice.TV -> if (s.dsFollowed) DsLayout.WINGS else DsLayout.TOUCH_IN_WING
                }
                if (!reads) {
                    // No companion panels in the wings.
                    if (ds == DsLayout.TOUCH_IN_WING) ds = DsLayout.LARGE_SMALL
                    else if (ds == DsLayout.WINGS) ds = DsLayout.ONE_SCREEN
                }
                // ONE SCREEN can't bring in a touch screen it doesn't follow (DsLayout.forGame).
                if (!two) ds = ds.forGame(s.dsFollowed)
                // EXPAND where it knows the cart and the game isn't held upright, as for a GBA game (the desktop's ASPECT
                // follows the same rule): the overworld and a battle drawn past the top screen's edges.
                if (!upright && !s.expand) fell += AutoFallback.NO_EXPAND
                base.copy(
                    ds = ds,
                    expand = !upright && s.expand,
                    overworld = when {
                        two -> AutoOverworld.BOTH_SCREENS
                        ds == DsLayout.WINGS -> AutoOverworld.WINGS
                        ds == DsLayout.ONE_SCREEN ->
                            if (reads) AutoOverworld.SINGLE_SCREEN_DETAILS else AutoOverworld.GAME_ONLY
                        else -> AutoOverworld.BOTH_SCREENS
                    },
                    battle = when {
                        upright || !reads -> AutoBattle.SAME_AS_OVERWORLD
                        two || ds == DsLayout.ONE_SCREEN || ds == DsLayout.WINGS -> AutoBattle.BATTLE_WINGS
                        else -> AutoBattle.FULL_SCREEN_CARDS
                    },
                )
            }
            AutoGame.N3DS -> {
                val l = when (device) {
                    AutoDevice.PHONE -> if (reads) N3dsScreenLayout.TOUCH_IN_WING else N3dsScreenLayout.BOTH_SCREENS
                    AutoDevice.TABLET -> if (reads) N3dsScreenLayout.WINGS else N3dsScreenLayout.BOTH_SCREENS
                    AutoDevice.UPRIGHT -> N3dsScreenLayout.STACKED
                    // Two screens (the touch screen on the bottom one), a TV.
                    AutoDevice.TWO_SCREENS, AutoDevice.TV -> N3dsScreenLayout.ONE_SCREEN
                }
                base.copy(
                    n3ds = l,
                    overworld = when {
                        two -> AutoOverworld.BOTH_SCREENS
                        l == N3dsScreenLayout.WINGS -> AutoOverworld.WINGS
                        l == N3dsScreenLayout.ONE_SCREEN ->
                            if (reads) AutoOverworld.SINGLE_SCREEN_DETAILS else AutoOverworld.GAME_ONLY
                        else -> AutoOverworld.BOTH_SCREENS
                    },
                    battle = when {
                        upright || !reads -> AutoBattle.SAME_AS_OVERWORLD
                        two || l == N3dsScreenLayout.ONE_SCREEN || l == N3dsScreenLayout.WINGS -> AutoBattle.BATTLE_WINGS
                        else -> AutoBattle.FULL_SCREEN_CARDS
                    },
                )
            }
            AutoGame.FAN -> {
                val fan = when {
                    !reads -> AutoFanView.PANEL
                    device == AutoDevice.PHONE || device == AutoDevice.TABLET -> AutoFanView.WINGS
                    else -> AutoFanView.FULL_SCREEN
                }
                base.copy(
                    fan = fan,
                    overworld = if (fan == AutoFanView.WINGS) AutoOverworld.WINGS else AutoOverworld.GAME_ONLY,
                    // FULL SCREEN brings the wings back in a battle.
                    battle = if (upright || !reads) AutoBattle.SAME_AS_OVERWORLD else AutoBattle.BATTLE_WINGS,
                )
            }
        }
        return picks.copy(fellBack = fell)
    }
}

/**
 * DS LAYOUT, 3DS LAYOUT, EXPAND and the fan game view while they follow AUTO: a saved value of [LayoutScopes.AUTO] (or
 * none) shows AUTO's pick; any other is the player's own. The one-time move (Prefs' auto_moved_3, the desktop's
 * pd_auto_move): a value saved as the old default (DS ONE SCREEN, 3DS BOTH SCREENS, ORIGINAL, fan WINGS) wasn't
 * picked, so it follows AUTO from then on. DS LAYOUT ON TV and 3DS LAYOUT ON TV take AUTO's TV column.
 */
object AutoFollow {
    /** DS LAYOUT's id [saved], or (AUTO) [auto]; ONE SCREEN when AUTO has no DS pick. */
    fun ds(saved: Int, auto: DsLayout?): DsLayout = DsLayout.entries.firstOrNull { it.id == saved } ?: auto ?: DsLayout.ONE_SCREEN

    /** 3DS LAYOUT's id [saved], or (AUTO) [auto]; BOTH SCREENS when AUTO has no 3DS pick. */
    fun n3ds(saved: Int, auto: N3dsScreenLayout?): N3dsScreenLayout =
        N3dsScreenLayout.entries.firstOrNull { it.id == saved } ?: auto ?: N3dsScreenLayout.DEFAULT

    /** ASPECT: [picked], or (AUTO, null) EXPAND when AUTO's pick has it, else ORIGINAL (with wings beside it). */
    fun aspect(picked: GameAspect?, autoExpand: Boolean): GameAspect = picked ?: if (autoExpand) GameAspect.WIDE else GameAspect.ORIGINAL

    /** The fan game view's saved key [saved], or (AUTO: "auto", or nothing) [auto]'s; WINGS without one. */
    fun fan(saved: String?, auto: AutoFanView?): AutoFanView =
        AutoFanView.entries.firstOrNull { it.key == saved } ?: auto ?: AutoFanView.WINGS

    /** The saved key that follows AUTO (FanLayout's file). */
    const val FAN_AUTO = "auto"

    /** The one-time move: a saved id equal to the old default follows AUTO now. */
    fun dsMoves(saved: Int) = saved == DsLayout.ONE_SCREEN.id
    fun n3dsMoves(saved: Int) = saved == N3dsScreenLayout.BOTH_SCREENS.id
    fun aspectMoves(saved: GameAspect?) = saved == GameAspect.ORIGINAL
    fun fanMoves(saved: String?) = saved == null || saved == AutoFanView.WINGS.key

    /** Why AUTO went around its first pick, for a row that follows AUTO (the first that applies to [key]); null: none. */
    fun reason(fell: Set<AutoFallback>, key: Key): String? = when (key) {
        Key.EXPAND -> if (AutoFallback.NO_EXPAND in fell) tk("No EXPAND for this game") else null
        Key.DS -> when {
            AutoFallback.NOT_FOLLOWED in fell -> tk("Its touch screen isn't followed")
            AutoFallback.NO_COMPANION_READ in fell -> tk("The companion can't read this game")
            else -> null
        }
        Key.N3DS -> when {
            AutoFallback.NO_3DS_TITLE in fell -> tk("The companion doesn't know this game")
            AutoFallback.NO_COMPANION_READ in fell -> tk("The companion can't read this game")
            else -> null
        }
        Key.FAN -> if (AutoFallback.NO_FAN_COMPANION in fell) tk("No companion for this game") else null
    }

    enum class Key { DS, N3DS, EXPAND, FAN }
}

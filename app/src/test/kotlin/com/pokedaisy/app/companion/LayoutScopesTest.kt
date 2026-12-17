package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.LayoutScopes.Key
import com.pokedaisy.app.companion.LayoutScopes.Level
import com.pokedaisy.app.companion.LayoutScopes.Profile
import com.pokedaisy.app.companion.LayoutScopes.Where
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/** LAYOUT FOR ([LayoutScopes]): the most specific level wins, a level follows the one above until it has its own and
 * can follow it again, the keys a level is kept under, and the ids the desktop (3ds/core/pd_layout_scope.c) shares. */
class LayoutScopesTest {
    private class MapStore : LayoutScopes.Store {
        val map = mutableMapOf<String, Int>()
        override fun layoutInt(key: String) = map[key]
        override fun setLayoutInt(key: String, v: Int?) {
            if (v == null) map.remove(key) else map[key] = v
        }
    }

    private val game = Where(Profile.GBA, "1a2b3c4d")
    private val wings = CompanionView.BATTLE_WINGS.id

    @Test fun theMostSpecificLevelWins() {
        val store = MapStore()
        assertEquals(wings to Level.GLOBAL, LayoutScopes.inUse(store, Key.VIEW, game, wings))
        LayoutScopes.set(store, Key.VIEW, Level.PROFILE, game, CompanionView.SIDE_PANEL.id)
        assertEquals(CompanionView.SIDE_PANEL.id to Level.PROFILE, LayoutScopes.inUse(store, Key.VIEW, game, wings))
        LayoutScopes.set(store, Key.VIEW, Level.GAME, game, CompanionView.FULL_SCREEN.id)
        assertEquals(CompanionView.FULL_SCREEN.id to Level.GAME, LayoutScopes.inUse(store, Key.VIEW, game, wings))
        // Each level as its row shows it.
        assertEquals(wings to Level.GLOBAL, LayoutScopes.valueAt(store, Key.VIEW, Level.GLOBAL, game, wings))
        assertEquals(CompanionView.SIDE_PANEL.id to Level.PROFILE, LayoutScopes.valueAt(store, Key.VIEW, Level.PROFILE, game, wings))
        // Another game of the same console takes the profile's; another console Global's.
        assertEquals(CompanionView.SIDE_PANEL.id to Level.PROFILE, LayoutScopes.inUse(store, Key.VIEW, Where(Profile.GBA, "ffffffff"), wings))
        assertEquals(wings to Level.GLOBAL, LayoutScopes.inUse(store, Key.VIEW, Where(Profile.NDS, "ffffffff"), wings))
        // Global changing doesn't reach past a level with its own.
        assertEquals(CompanionView.FULL_SCREEN.id, LayoutScopes.inUse(store, Key.VIEW, game, CompanionView.WINDOW.id).first)
    }

    @Test fun aLevelFollowsTheOneAboveAgain() {
        val store = MapStore()
        LayoutScopes.set(store, Key.VIEW, Level.PROFILE, game, CompanionView.SIDE_PANEL.id)
        LayoutScopes.set(store, Key.VIEW, Level.GAME, game, CompanionView.WINGS.id)
        LayoutScopes.set(store, Key.VIEW, Level.GAME, game, null)
        assertNull(LayoutScopes.own(store, Key.VIEW, Level.GAME, game, wings))
        assertEquals(CompanionView.SIDE_PANEL.id to Level.PROFILE, LayoutScopes.inUse(store, Key.VIEW, game, wings))
        LayoutScopes.set(store, Key.VIEW, Level.PROFILE, game, null)
        assertEquals(wings to Level.GLOBAL, LayoutScopes.inUse(store, Key.VIEW, game, wings))
        assertTrue(store.map.isEmpty())
        // A bad value isn't kept, and one already stored is read as following.
        LayoutScopes.set(store, Key.VIEW, Level.PROFILE, game, 42)
        assertTrue(store.map.isEmpty())
        store.map["companion_view_gba"] = 99
        assertEquals(wings to Level.GLOBAL, LayoutScopes.inUse(store, Key.VIEW, game, wings))
    }

    @Test fun keysLevelsAndNames() {
        // Global is the setting's own key, so a COMPANION VIEW picked before LAYOUT FOR stays Global (nothing moves).
        assertEquals("companion_view", LayoutScopes.prefKey(Key.VIEW, Level.GLOBAL, game))
        assertEquals("companion_view_gba", LayoutScopes.prefKey(Key.VIEW, Level.PROFILE, game))
        assertEquals("companion_view_1a2b3c4d", LayoutScopes.prefKey(Key.VIEW, Level.GAME, game))
        assertNull(LayoutScopes.prefKey(Key.VIEW, Level.GAME, Where(Profile.NDS, null)))
        assertEquals(listOf(Level.GLOBAL, Level.PROFILE, Level.GAME), LayoutScopes.levels(game))
        assertEquals(listOf(Level.GLOBAL, Level.PROFILE), LayoutScopes.levels(Where(Profile.GB, null)))
        assertEquals(listOf(Level.GLOBAL), LayoutScopes.levels(Where.GLOBAL))
        assertEquals(Level.PROFILE, LayoutScopes.next(Level.GLOBAL, game))
        assertEquals(Level.GLOBAL, LayoutScopes.next(Level.GAME, game))
        assertEquals(Level.GLOBAL, LayoutScopes.next(Level.PROFILE, Where(Profile.GB, null)))
        assertEquals("GB/GBC PROFILE", LayoutScopes.levelName(Level.PROFILE, Where(Profile.GB, null)))
        assertEquals("THIS GAME", LayoutScopes.levelName(Level.GAME, game))
        assertEquals("GLOBAL", LayoutScopes.levelName(Level.GLOBAL, game))
        assertEquals(Level.PROFILE, LayoutScopes.above(Level.GAME, game))
        assertEquals(Level.GLOBAL, LayoutScopes.above(Level.PROFILE, game))
        assertEquals(Profile.N3DS, LayoutScopes.profileOf(ScreenRows.Kind.NATIVE_3DS))
        assertEquals(Profile.FAN, LayoutScopes.profileOf(ScreenRows.Kind.FAN))
    }

    @Test fun layoutForStartsWhereTheViewInUseComesFrom() {
        val store = MapStore()
        assertEquals(Level.GLOBAL, LayoutScopes.startLevel(store, game, wings))
        LayoutScopes.set(store, Key.VIEW, Level.GAME, game, CompanionView.STEP_BACK.id)
        assertEquals(Level.GAME, LayoutScopes.startLevel(store, game, wings))
    }

    /** COMPANION OPENS AS: Global follows AUTO until one is picked, a profile or a game follows the level above, and
     * Global can follow AUTO again. */
    @Test fun opensAsFollowsAutoAboveGlobal() {
        val store = MapStore()
        val auto = OpensAs.AUTO
        assertEquals(auto to Level.AUTO, LayoutScopes.inUse(store, Key.OPENS, game, auto))
        assertEquals(auto to Level.AUTO, LayoutScopes.valueAt(store, Key.OPENS, Level.GLOBAL, game, auto))
        assertNull(LayoutScopes.own(store, Key.OPENS, Level.GLOBAL, game, auto))
        assertEquals(Level.AUTO, LayoutScopes.above(Level.GLOBAL, game, Key.OPENS))
        assertEquals(Level.GLOBAL, LayoutScopes.above(Level.GLOBAL, game))
        assertEquals("AUTO", LayoutScopes.levelName(Level.AUTO, game))
        // Global picked: the profile and the game follow it.
        assertEquals(OpensAs.OVERLAY.id to Level.GLOBAL, LayoutScopes.inUse(store, Key.OPENS, game, OpensAs.OVERLAY.id))
        // A game's own wins; let go, it follows Global (or AUTO) again.
        LayoutScopes.set(store, Key.OPENS, Level.GAME, game, OpensAs.SIDE_LEFT.id)
        assertEquals("companion_opens_1a2b3c4d", LayoutScopes.prefKey(Key.OPENS, Level.GAME, game))
        assertEquals(OpensAs.SIDE_LEFT.id to Level.GAME, LayoutScopes.inUse(store, Key.OPENS, game, auto))
        assertEquals(auto to Level.AUTO, LayoutScopes.valueAt(store, Key.OPENS, Level.PROFILE, game, auto))
        LayoutScopes.set(store, Key.OPENS, Level.GAME, game, null)
        assertEquals(auto to Level.AUTO, LayoutScopes.inUse(store, Key.OPENS, game, auto))
        // A bad value follows; AUTO is never one of LAYOUT FOR's levels.
        store.map["companion_opens_gba"] = 9
        assertEquals(auto to Level.AUTO, LayoutScopes.inUse(store, Key.OPENS, game, auto))
        assertEquals(listOf(Level.GLOBAL, Level.PROFILE, Level.GAME), LayoutScopes.levels(game))
        // COMPANION VIEW's Global still always has its own.
        assertEquals(wings to Level.GLOBAL, LayoutScopes.inUse(store, Key.VIEW, game, wings))
    }

    /** OVERWORLD and BATTLE: Global follows AUTO until one is picked (FOLLOW AUTO AGAIN lets it go), and a profile or
     * a game with its own wins over AUTO. */
    @Test fun overworldAndBattleFollowAutoAboveGlobal() {
        for (key in listOf(Key.OVERWORLD, Key.BATTLE)) {
            val store = MapStore()
            val auto = LayoutScopes.AUTO
            assertEquals(auto to Level.AUTO, LayoutScopes.inUse(store, key, game, auto))
            assertEquals(auto to Level.AUTO, LayoutScopes.valueAt(store, key, Level.GLOBAL, game, auto))
            assertEquals(Level.AUTO, LayoutScopes.above(Level.GLOBAL, game, key))
            assertEquals(1 to Level.GLOBAL, LayoutScopes.inUse(store, key, game, 1))
            LayoutScopes.set(store, key, Level.PROFILE, game, 2)
            assertEquals(2 to Level.PROFILE, LayoutScopes.inUse(store, key, game, auto))
            LayoutScopes.set(store, key, Level.PROFILE, game, null)
            assertEquals(auto to Level.AUTO, LayoutScopes.inUse(store, key, game, auto))
        }
        // The details follow Global as before: they're never AUTO's.
        assertEquals(5 to Level.GLOBAL, LayoutScopes.inUse(MapStore(), Key.OW_DETAILS, game, 5))
    }

    @Test fun idsMatchTheDesktops() {
        val dir = listOf(File("../3ds/core"), File("3ds/core")).first { it.isDirectory }
        val source = File(dir, "pd_layout_scope.c").readText()
        val header = File(dir, "pd_layout_scope.h").readText()
        assertTrue(source.contains("PROFILE_IDS[PD_LPROFILES] = {" + Profile.entries.joinToString(", ") { "\"${it.id}\"" } + "}"))
        assertTrue(source.contains("PROFILE_NAMES[PD_LPROFILES] = {" + Profile.entries.joinToString(", ") { "\"${it.label}\"" } + "}"))
        assertTrue(source.contains("LEVEL_IDS[PD_LEVELS] = {" + Level.entries.filter { it != Level.AUTO }.joinToString(", ") { "\"${it.id}\"" } + "}"))
        for (key in Key.entries) assertTrue(key.id, source.contains("{\"${key.id}\", "))
        // COMPANION OPENS AS: the count and AUTO above Global, as the desktop's table says.
        assertTrue(source.contains("[PD_LAYOUT_OPENS] = {\"opens\", PD_OPENS_AS, true}"))
        // OVERWORLD and BATTLE follow AUTO above Global too; their details, pins and card places don't.
        assertTrue(source.contains("[PD_LAYOUT_OVERWORLD] = {\"overworld\", PD_OVERWORLDS, true}"))
        assertTrue(source.contains("[PD_LAYOUT_BATTLE] = {\"battle\", PD_BATTLES, true}"))
        assertEquals(listOf(Key.OPENS, Key.OVERWORLD, Key.BATTLE), Key.entries.filter { it.autoAbove })
        assertEquals(5, Key.OPENS.count)
        assertTrue(header.contains("PD_LPROFILE_GBA, PD_LPROFILE_GB, PD_LPROFILE_NDS, PD_LPROFILE_3DS, PD_LPROFILE_FAN"))
        // Both apps number COMPANION VIEW the same (the values a level keeps).
        assertEquals(7, Key.VIEW.count)
    }
}

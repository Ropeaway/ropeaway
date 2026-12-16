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

    @Test fun idsMatchTheDesktops() {
        val dir = listOf(File("../3ds/core"), File("3ds/core")).first { it.isDirectory }
        val source = File(dir, "pd_layout_scope.c").readText()
        val header = File(dir, "pd_layout_scope.h").readText()
        assertTrue(source.contains("PROFILE_IDS[PD_LPROFILES] = {" + Profile.entries.joinToString(", ") { "\"${it.id}\"" } + "}"))
        assertTrue(source.contains("PROFILE_NAMES[PD_LPROFILES] = {" + Profile.entries.joinToString(", ") { "\"${it.label}\"" } + "}"))
        assertTrue(source.contains("LEVEL_IDS[PD_LEVELS] = {" + Level.entries.joinToString(", ") { "\"${it.id}\"" } + "}"))
        for (key in Key.entries) assertTrue(key.id, source.contains("{\"${key.id}\", "))
        assertTrue(header.contains("PD_LPROFILE_GBA, PD_LPROFILE_GB, PD_LPROFILE_NDS, PD_LPROFILE_3DS, PD_LPROFILE_FAN"))
        // Both apps number COMPANION VIEW the same (the values a level keeps).
        assertEquals(7, Key.VIEW.count)
    }
}

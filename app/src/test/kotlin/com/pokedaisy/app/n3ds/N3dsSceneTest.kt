package com.pokedaisy.app.n3ds

import com.pokedaisy.app.n3ds.N3dsScene.Scene
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.nio.ByteBuffer
import java.nio.ByteOrder

/** A 3DS game's scene from its modules and menu ([N3dsScene]), and the reads steadied. */
class N3dsSceneTest {
    private fun menu6(open: Boolean) = ByteArray(N3dsScene.MENU_BYTES).also { if (open) { it[0] = 1; it[0x24] = 1 } }

    @Test fun xAndY() {
        val c = N3dsScene.X
        assertNull(N3dsScene.sceneOf(c, "", null))
        assertNull(N3dsScene.sceneOf(c, "DllTitle\nDllBackGround", null))
        assertEquals(Scene.FIELD, N3dsScene.sceneOf(c, "DllField\nDllPssMessageWindow", menu6(false)))
        assertEquals(Scene.MENU, N3dsScene.sceneOf(c, "DllField", menu6(true)))
        assertEquals(Scene.MENU, N3dsScene.sceneOf(c, "DllField\nDllReport", menu6(false)))
        assertEquals(Scene.BATTLE, N3dsScene.sceneOf(c, "DllBattle", null))
        assertEquals(Scene.SCREEN, N3dsScene.sceneOf(c, "DllBag", null))
    }

    @Test fun sunToUltraMoon() {
        for (c in listOf(N3dsScene.SM, N3dsScene.USUM)) {
            assertEquals(Scene.MENU, N3dsScene.sceneOf(c, "FieldRo", byteArrayOf(1, 2)))
            assertEquals("a text box", Scene.FIELD, N3dsScene.sceneOf(c, "FieldRo", byteArrayOf(1, 3)))
            assertEquals(Scene.FIELD, N3dsScene.sceneOf(c, "FieldRo", null))
            assertNull(N3dsScene.sceneOf(c, "Title", null))
        }
    }

    @Test fun readsAreSteadied() {
        val w = N3dsScene.Watch(N3dsScene.X)
        assertFalse(w.feed(Scene.FIELD, 0)); assertTrue(w.feed(Scene.FIELD, 0))
        assertFalse(w.feed(null, 0)); assertEquals(Scene.FIELD, w.scene)
        w.feed(Scene.SCREEN, 0); assertTrue(w.feed(Scene.SCREEN, 0))
        repeat(10) { assertFalse(w.feed(Scene.FIELD, 0)) }
        assertTrue(w.feed(Scene.FIELD, 0))
    }

    @Test fun sunsMenuNeedsX() {
        val w = N3dsScene.Watch(N3dsScene.SM)
        repeat(2) { w.feed(Scene.FIELD, 99_999) }
        repeat(5) { w.feed(Scene.MENU, 99_999) }
        assertEquals("a door", Scene.FIELD, w.scene)
        repeat(2) { w.feed(Scene.MENU, 200) }
        assertEquals(Scene.MENU, w.scene)
        repeat(2) { w.feed(Scene.MENU, 99_999) }
        assertEquals("it stays while it's open", Scene.MENU, w.scene)
    }

    @Test fun everyGameWithAPartyHasAScene() {
        for (id in listOf(N3dsCart.POKEMON_X_USA, N3dsCart.POKEMON_AS_USA, N3dsCart.POKEMON_SINKING_SAPPHIRE, N3dsCart.POKEMON_MOON_USA, N3dsCart.POKEMON_PRISMATIC_MOON))
            assertTrue(N3dsScene.configFor(id) != null)
        assertNull(N3dsScene.configFor(N3dsCart.PMD_GATES_USA))
    }

    @Test fun aMovedModuleIsFoundAndAPathFollowed() {
        fun le(v: Int) = ByteBuffer.allocate(4).order(ByteOrder.LITTLE_ENDIAN).putInt(v).array()
        val at = N3dsScene.X.staticModule + 4 * 0x1000
        assertEquals(at, N3dsScene.findModule(N3dsScene.X) { r -> if (r[0] == at + 0x80) le(0x304F5243) else le(0) })
        val words = mapOf(0x300002A0 to 0x30001000, 0x300012A8 to 0x30002000)
        assertEquals(0x30002235, N3dsScene.chained(0x300002A0, intArrayOf(0x2A8, 0x235)) { words[it] })
        assertNull(N3dsScene.chained(0x300002A0, intArrayOf(0x2A8, 0x235)) { 5 })
    }
}

package com.pokedaisy.app

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** SAVE SLOTS' switches keep every save and state, byte for byte. */
class SaveSlotsTest {
    @get:Rule val tmp = TemporaryFolder()

    private fun setup(): Triple<SaveSlots, File, File> {
        val root = tmp.newFolder("save-slots")
        val live = File(tmp.newFolder("roms"), "Game.sav")
        val states = tmp.newFolder("states")
        return Triple(SaveSlots(root, "abcd1234"), live, states)
    }

    @Test
    fun newGameKeepsTheOldSaveAndSwitchingBackRestoresIt() {
        val (slots, live, states) = setup()
        val first = ByteArray(131072) { (it * 7).toByte() }
        live.writeBytes(first)
        File(states, "ss1").writeBytes(byteArrayOf(1, 2, 3))
        val fresh = File(states.parentFile, "boot_fresh")
        var backups = 0
        assertEquals(1, slots.active)

        // Slot 2 is empty: a new game. The save in play is kept in slot 1, and nothing is left in the game's way.
        assertTrue(slots.switchTo(2, live, states, fresh) { backups++ } is SaveSlots.Result.Switched)
        assertEquals(2, slots.active)
        assertFalse(live.exists())
        assertTrue(states.listFiles()!!.isEmpty())
        assertArrayEquals(first, slots.saveOf(1, live)!!.readBytes())
        assertNull(slots.saveOf(2, live))
        assertEquals(1, backups)
        assertTrue(fresh.exists())

        // The new game saves; back to slot 1.
        val second = ByteArray(131072) { 9 }
        live.writeBytes(second)
        File(states, "resume").writeBytes(byteArrayOf(4))
        assertTrue(slots.switchTo(1, live, states, fresh) {} is SaveSlots.Result.Switched)
        assertEquals(1, slots.active)
        assertArrayEquals(first, live.readBytes())
        assertArrayEquals(byteArrayOf(1, 2, 3), File(states, "ss1").readBytes())
        assertFalse(File(states, "resume").exists())
        assertArrayEquals(second, slots.saveOf(2, live)!!.readBytes())
        // The slot in play has no stale copy of its own.
        assertFalse(slots.savedFile(1).exists())
    }

    @Test
    fun switchingToTheSlotInPlayDoesNothing() {
        val (slots, live, states) = setup()
        live.writeBytes(byteArrayOf(5))
        assertTrue(slots.switchTo(1, live, states, File(states, "f")) {} is SaveSlots.Result.Switched)
        assertArrayEquals(byteArrayOf(5), live.readBytes())
        assertFalse(slots.slotDir(1).exists())
    }
}

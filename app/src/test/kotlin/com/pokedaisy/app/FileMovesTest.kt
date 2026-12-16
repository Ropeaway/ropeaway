package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** [moveOver]: a temp file replaces the real one on every host, Windows included (where `File.renameTo` can't). */
class FileMovesTest {
    @get:Rule val tmp = TemporaryFolder()

    @Test fun replacesAFileThatIsThere() {
        val target = File(tmp.root, "log").apply { writeText("old") }
        val part = File(tmp.root, "log.tmp").apply { writeText("new") }
        assertTrue(part.moveOver(target))
        assertEquals("new", target.readText())
        assertFalse(part.exists())
    }

    @Test fun movesOntoNothing() {
        val target = File(tmp.root, "log")
        assertTrue(File(tmp.root, "log.tmp").apply { writeText("new") }.moveOver(target))
        assertEquals("new", target.readText())
    }

    @Test fun aMissingSourceLeavesTheTargetAlone() {
        val target = File(tmp.root, "log").apply { writeText("old") }
        assertFalse(File(tmp.root, "gone.tmp").moveOver(target))
        assertEquals("old", target.readText())
    }
}

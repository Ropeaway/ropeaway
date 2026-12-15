package com.pokedaisy.app.n3ds

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** A 3DS player that can't start on a device says so on the card once, instead of failing the same way on every PLAY;
 * a working one, a game's own error or an app update clears it. */
class N3dsHealthTest {
    @get:Rule val tmp = TemporaryFolder()

    private val v = 4040L

    @Test fun untriedIsFine() {
        assertNull(N3dsHealth.problem(tmp.root, v))
    }

    @Test fun aStartLeftBehindIsACrash() {
        N3dsHealth.starting(tmp.root, v)
        // The process died here: the next library start reads the marker.
        assertEquals(N3dsHealth.Problem.CRASH, N3dsHealth.problem(tmp.root, v))
    }

    @Test fun aFirstFrameClearsIt() {
        N3dsHealth.starting(tmp.root, v)
        N3dsHealth.started(tmp.root)
        assertNull(N3dsHealth.problem(tmp.root, v))
    }

    @Test fun loadAndInitFailuresAreKept() {
        N3dsHealth.starting(tmp.root, v)
        N3dsHealth.failed(tmp.root, v, N3dsHealth.Problem.LOAD)
        assertEquals(N3dsHealth.Problem.LOAD, N3dsHealth.problem(tmp.root, v))
        N3dsHealth.starting(tmp.root, v)
        N3dsHealth.failed(tmp.root, v, N3dsHealth.Problem.INIT)
        assertEquals(N3dsHealth.Problem.INIT, N3dsHealth.problem(tmp.root, v))
    }

    @Test fun aGamesOwnErrorClearsIt() {
        N3dsHealth.starting(tmp.root, v)
        N3dsHealth.clear(tmp.root)
        assertNull(N3dsHealth.problem(tmp.root, v))
    }

    @Test fun anUpdateTriesAgain() {
        N3dsHealth.failed(tmp.root, v, N3dsHealth.Problem.LOAD)
        assertNull(N3dsHealth.problem(tmp.root, v + 1))
    }

    @Test fun aDamagedFileIsIgnored() {
        File(tmp.root, N3dsHealth.FILE).writeText("garbage")
        assertNull(N3dsHealth.problem(tmp.root, v))
        File(tmp.root, N3dsHealth.FILE).writeText("$v\tSOMETHING")
        assertNull(N3dsHealth.problem(tmp.root, v))
    }

    @Test fun aMissingFolderIsMadeAndNeverThrows() {
        val dir = File(tmp.root, "not/yet")
        N3dsHealth.starting(dir, v)
        assertEquals(N3dsHealth.Problem.CRASH, N3dsHealth.problem(dir, v))
        N3dsHealth.clear(File(tmp.root, "nowhere"))
    }
}

package com.pokedaisy.app

import com.pokedaisy.app.PlayStatus.DONE
import com.pokedaisy.app.PlayStatus.DROPPED
import com.pokedaisy.app.PlayStatus.NEW
import com.pokedaisy.app.PlayStatus.ON_HOLD
import com.pokedaisy.app.PlayStatus.PLAYING
import com.pokedaisy.app.PlayStatus.Record
import com.pokedaisy.app.PlayStatus.UP_NEXT
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.nio.file.Files

/** The desktop's test_play_status.c, the same cases: both apps keep one file and move a status the same way. */
class PlayStatusTest {
    @Test
    fun rules() {
        var r = Record("Pokemon - Emerald.gba")
        // An hour of play with 2 caught: still NEW. A third catch: PLAYING, by itself.
        PlayStatus.auto(r, 59, 1, false, 100).let { (n, to) -> r = n; assertEquals(-1, to) }
        PlayStatus.auto(r, 5, 2, false, 200).let { (n, to) -> r = n; assertEquals(-1, to); assertEquals(64, n.minutes) }
        PlayStatus.auto(r, 0, 3, false, 300).let { (n, to) -> r = n; assertEquals(PLAYING, to) }
        assertEquals(Record("Pokemon - Emerald.gba", PLAYING, 300, false, 0, 3, 300), r)
        // Where the POKEDEX can't be read, the hour alone.
        r = Record("Reborn")
        PlayStatus.auto(r, 60, -1, false, 10).let { (n, to) -> r = n; assertEquals(PLAYING, to) }
        // ON HOLD by hand comes back to PLAYING after an hour.
        r = PlayStatus.set(r, ON_HOLD, 20, true)
        assertTrue(r.byHand); assertEquals(0, r.minutes)
        PlayStatus.auto(r, 30, -1, false, 30).let { (n, to) -> r = n; assertEquals(-1, to) }
        PlayStatus.auto(r, 30, -1, false, 40).let { (n, to) -> r = n; assertEquals(PLAYING, to) }
        // The Hall of Fame: DONE from anything but DROPPED; DONE and DROPPED never move.
        PlayStatus.auto(r, 0, -1, true, 50).let { (n, to) -> r = n; assertEquals(DONE, to) }
        PlayStatus.auto(r, 600, 400, true, 60).let { (n, to) -> r = n; assertEquals(-1, to); assertEquals(DONE, n.status) }
        r = PlayStatus.set(r, DROPPED, 70, true)
        PlayStatus.auto(r, 600, 400, true, 80).let { (n, to) -> r = n; assertEquals(-1, to); assertEquals(DROPPED, n.status) }
        r = PlayStatus.set(r, UP_NEXT, 90, true)
        assertEquals(DONE, PlayStatus.auto(r, 0, -1, true, 95).second)
    }

    @Test
    fun clock() {
        val c = PlayStatus.Clock()
        c.end(5000)
        assertEquals(0L, c.ms); assertFalse(c.started)
        c.input(1000)
        for (t in 2000L..61000L step 1000) c.input(t)
        assertEquals(60_000L, c.ms)
        c.input(600_000) // idle on a menu for nine minutes: two count
        assertEquals(60_000L + PlayStatus.IDLE_MS, c.ms)
        c.end(630_000)
        assertEquals(3, c.takeMinutes())
        assertEquals(30_000L, c.ms)
    }

    @Test
    fun file() {
        val book = HashMap<String, Record>()
        PlayStatus.parse(
            book,
            "# head\nA.gba\tplaying\t5\thand\t3\t7\t50\r\nB.gba\tnope\t1\thand\t0\t0\t1\n" +
                "A.gba\tdone\t4\tauto\t0\t0\t40\nC\tdropped\t9\tauto\t2\t-1\t60\nshort\tnew\n",
        )
        assertEquals(2, book.size)
        assertEquals(Record("A.gba", PLAYING, 5, true, 3, 7, 50), book["A.gba"])
        PlayStatus.parse(book, "A.gba\ton-hold\t70\thand\t0\t7\t70\n")
        assertEquals(ON_HOLD, book["A.gba"]!!.status)
        val back = HashMap<String, Record>().also { PlayStatus.parse(it, PlayStatus.text(book)) }
        assertEquals(book, back)
        assertEquals(Record("C", DROPPED, 9, false, 2, -1, 60), back["C"])
    }

    @Test
    fun files() {
        val dir = Files.createTempDirectory("play-status").toFile()
        val data = File(dir, "files").apply { mkdirs() }
        val games = File(dir, "gba").apply { mkdirs() }
        val game = File(games, "Emerald.gba")
        val game2 = File(games, "Unbound.gba")
        var r = PlayStatus.read(data, game)
        assertEquals(NEW, r.status); assertEquals("Emerald.gba", r.game)
        r = PlayStatus.set(r, PLAYING, 1000, true)
        assertTrue(PlayStatus.write(data, game, r))
        assertEquals(PLAYING, PlayStatus.read(data, game).status)
        // The desktop's file, line for line, reads the same.
        assertTrue(File(games, PlayStatus.FILE).readText().contains("Emerald.gba\tplaying\t1000\thand\t0\t-1\t1000\n"))
        // The other device's newer line in a conflict copy wins, and is merged away on the next write.
        val conflict = File(games, "ropeaway-status.sync-conflict-20261219-101010-ABCDEFG.txt")
        conflict.writeText("Emerald.gba\tdone\t2000\thand\t0\t8\t2000\nUnbound.gba\tup-next\t1500\thand\t0\t-1\t1500\n")
        assertEquals(DONE, PlayStatus.read(data, game).status)
        val cache = PlayStatus.Cache(data)
        assertEquals(UP_NEXT, cache.get(game2).status)
        assertEquals(DONE, cache.get(game).status)
        assertTrue(PlayStatus.write(data, game2, PlayStatus.set(PlayStatus.read(data, game2), PLAYING, 3000, true)))
        assertFalse(conflict.exists())
        assertEquals(DONE, PlayStatus.read(data, game).status)
        // A folder that can't be written: the app's copy alone keeps it.
        File(games, PlayStatus.FILE).delete(); File(games, PlayStatus.FILE).mkdirs()
        assertTrue(PlayStatus.write(data, game, PlayStatus.set(r, ON_HOLD, 4000, true)))
        assertEquals(ON_HOLD, PlayStatus.read(data, game).status)
        dir.deleteRecursively()
    }
}

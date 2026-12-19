package com.pokedaisy.app

import com.pokedaisy.app.companion.ui.look.RopeGameInfo
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.nio.file.Files

/** The desktop's test_play_order.c, the same cases: both apps read, write and match play orders the same way. */
class PlayOrdersTest {
    private fun rankOf(o: PlayOrders.Order, name: String) = PlayOrders.rank(o, listOf(RopeGameInfo.plain(name)))

    private val answer = "Here is your order!\n\n```\nROPEAWAY PLAY ORDER\n**NAME:** Story climb\n" +
        "ABOUT: Oldest engines first.\n## PHASE: Retro foundations | Simple engines first\n" +
        "1. Pokémon Light Platinum | A gentle start\n2) **Glazed** | More regions\n" +
        "PHASE: The finale\n- Unbound (v2.1.1) | The best for last\n#4 anime_version\n" +
        "5. Glazed | listed twice\nSKIP: Crown | Only two gyms so far\nEND\n```\nEnjoy!\nNAME: not this"

    @Test fun readsAChatsAnswer() {
        val o = PlayOrders.parse(answer)
        assertEquals(4, o.games.size)
        assertEquals("Story climb", o.name)
        assertEquals("Oldest engines first.", o.about)
        assertEquals(listOf(PlayOrders.Phase("Retro foundations", "Simple engines first"), PlayOrders.Phase("The finale", "")), o.phases)
        assertEquals(PlayOrders.Game("Pokémon Light Platinum", "lightplatinum", "A gentle start", 0), o.games[0])
        assertEquals("Glazed", o.games[1].title); assertEquals(0, o.games[1].phase)
        assertEquals("unbound", o.games[2].plain); assertEquals(1, o.games[2].phase)
        assertEquals("animeversion", o.games[3].plain)
        assertEquals(listOf(PlayOrders.Game("Crown", "crown", "Only two gyms so far", 1)), o.skipped)

        assertEquals(0, rankOf(o, "Pokemon - Light Platinum"))
        assertEquals(1, rankOf(o, "Glazed"))
        assertEquals(2, rankOf(o, "Pokémon Unbound v2.1.1"))
        assertEquals(3, rankOf(o, "Anime Version"))
        assertEquals(-1, rankOf(o, "Crown"))
        assertEquals(-1, rankOf(o, "Emerald"))
        assertEquals(1, PlayOrders.rank(o, listOf("notit", "", "glazed")))
    }

    @Test fun writesWhatItReads() {
        val o = PlayOrders.parse(answer)
        val text = PlayOrders.text(o)
        assertTrue(text.startsWith("ROPEAWAY PLAY ORDER\nNAME: Story climb\n"))
        assertTrue(text.contains("PHASE: Retro foundations | Simple engines first\n1. Pokémon Light Platinum | A gentle start\n"))
        assertTrue(text.contains("PHASE: The finale\n3. Unbound (v2.1.1) | The best for last\n4. anime_version\n"))
        assertTrue(text.contains("SKIP: Crown | Only two gyms so far\nEND\n"))
        val again = PlayOrders.parse(text)
        assertEquals(o.games.map { it.plain to it.phase }, again.games.map { it.plain to it.phase })
        assertEquals(2, again.phases.size); assertEquals(1, again.skipped.size)
    }

    @Test fun bareListsAndNothing() {
        val o = PlayOrders.parse("# my list\nGlazed\nUnbound\n")
        assertEquals(2, o.games.size); assertEquals("", o.name); assertTrue(o.phases.isEmpty()); assertEquals(-1, o.games[0].phase)
        assertEquals(0, PlayOrders.parse("ROPEAWAY PLAY ORDER\nNAME: x\nEND\n").games.size)
        assertEquals(0, PlayOrders.parse("").games.size)
        assertEquals(0, PlayOrders.parse(null).games.size)
    }

    @Test fun fileNames() {
        assertEquals("story-climb.txt", PlayOrders.fileName("Story climb!"))
        assertEquals("my-2nd-order.txt", PlayOrders.fileName("  My  2nd order "))
        assertEquals("play-order.txt", PlayOrders.fileName("***"))
    }

    @Test fun prompt() {
        val answers = PlayOrders.builtInAnswers()
        answers[2] = -1
        val games = listOf(
            PlayOrders.Listed("Glazed", "GBA", "romhack", "Emerald", "Tunod", "Complete", "Vanilla", "Mixed", "New region, Long",
                "A new journey. It adds more."),
            PlayOrders.Listed("Mystery Hack"),
        )
        val p = PlayOrders.prompt(answers, "No horror themes", games)
        assertTrue(p.contains("- How the order builds up: Save the best for last\n"))
        assertTrue(p.contains("- What matters most: no preference\n"))
        assertTrue(p.contains("- Difficulty: Keep difficulty hacks out, for replays\n"))
        assertTrue(p.contains("- Also: No horror themes\n"))
        assertTrue(p.contains("7. You may add games I don't have"))
        assertTrue(p.contains("- Glazed | GBA | romhack | Emerald | Tunod | Complete | Vanilla | Mixed | New region, Long | A new journey.\n"))
        assertTrue(p.contains("- Mystery Hack |  |  |"))
        assertTrue(p.contains("ROPEAWAY PLAY ORDER\nNAME: <"))
        answers[PlayOrders.QUESTIONS.size - 1] = 0
        val q = PlayOrders.prompt(answers, "", games.take(1))
        assertFalse(q.contains("You may add games")); assertFalse(q.contains("- Also:"))
    }

    @Test fun claudeKeyRoute() {
        val req = PlayOrders.claudeRequest("Say \"hi\"\nnow\\")
        assertTrue(req.contains("\"content\":\"Say \\\"hi\\\"\\nnow\\\\\"}]}"))
        assertTrue(req.contains("\"model\":\"${PlayOrders.CLAUDE_MODEL}\""))
        val got = PlayOrders.claudeAnswer("{\"id\":\"m\",\"content\":[{\"type\":\"text\",\"text\":\"ROPEAWAY PLAY ORDER\\n1. " +
            "Pok\\u00e9mon Glazed \\ud83d\\ude00\\n\"},{\"type\":\"text\",\"text\":\"2. Unbound\"}],\"stop_reason\":\"end_turn\"}")
        assertEquals("ROPEAWAY PLAY ORDER\n1. Pokémon Glazed \uD83D\uDE00\n2. Unbound", got.text)
        val err = PlayOrders.claudeAnswer("{\"type\":\"error\",\"error\":{\"type\":\"authentication_error\",\"message\":\"invalid x-api-key\"}}")
        assertNull(err.text); assertEquals("invalid x-api-key", err.error)
        assertEquals("sk-ant-api03-abcdefghijklmnopqrstuvwxyz_0123", PlayOrders.keyClean("  sk-ant-api03-abcdefghijklmnopqrstuvwxyz_0123\r\n"))
        assertNull(PlayOrders.keyClean("short")); assertNull(PlayOrders.keyClean("has a \"quote\" in it 0123456789"))
    }

    @Test fun store() {
        val dir = Files.createTempDirectory("play-orders").toFile()
        val s = PlayOrders.Store(File(dir, "play-orders"))
        assertEquals("", s.active())
        assertEquals("Story climb", s.current().name)
        assertTrue(s.current().games.size > 40)
        val f = s.saveNew(PlayOrders.parse(answer))
        assertEquals("story-climb.txt", f)
        assertEquals("story-climb-2.txt", s.saveNew(PlayOrders.parse(answer)))
        assertEquals(listOf("story-climb-2.txt", "story-climb.txt"), s.files())
        assertTrue(s.setActive("story-climb.txt"))
        assertEquals(4, s.current().games.size)
        assertNotNull(s.load("story-climb.txt"))
        assertTrue(s.delete("story-climb.txt"))
        assertEquals("", s.active())
        assertEquals("Story climb", s.current().name)
        assertNull(s.load("../x.txt"))
        dir.deleteRecursively()
    }
}

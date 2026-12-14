package com.pokedaisy.app

import com.pokedaisy.app.SafetyNet.Kind
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.nio.file.Files

/**
 * SAFETY NET ([SafetyNet]): which battles keep a state and once only, when it's off, the files and the ring of three -
 * the same cases as the desktop's linux/test_safety_net.c - and the files beside the slots ([SaveStates]).
 */
class SafetyNetTest {
    /** A battle seen from its first turn on: a trainer's or a wild one, foes read. */
    private fun battle(now: Long, trainer: Boolean, flags: Int) = SafetyNet.Seen(
        now = now, battle = true, foesRead = true, trainer = trainer, flagsKnown = true,
        battleTypeFlags = flags or (if (trainer) SafetyNet.TYPE_TRAINER else 0),
        foeSpecies = 74, foeLevel = 12, shinyName = "GLIMMOTH",
        bossSpecies = 95, bossLevel = 14, bossTitle = "GYM LEADER BRINE",
    )

    private val off = SafetyNet.Seen(now = 30000)

    @Test fun triggers() {
        val sn = SafetyNet.Battle()
        // An ordinary wild battle keeps none, all battle long.
        var s = battle(1000, false, 0)
        var t = 1000L
        while (t < 1000 + SafetyNet.WINDOW_MS + 2000) {
            assertEquals(Kind.NONE, SafetyNet.check(sn, s.copy(now = t)).kind)
            t += 500
        }
        // An ordinary trainer (its lead isn't the boss's) keeps none either.
        assertEquals(Kind.NONE, SafetyNet.check(sn, off).kind)
        assertEquals(Kind.NONE, SafetyNet.check(sn, battle(31000, true, 0)).kind)
        // The NEXT BOSS: lead species and level both match.
        SafetyNet.check(sn, off)
        s = battle(40000, true, 0).copy(foeSpecies = 95, foeLevel = 13) // the species alone isn't enough
        assertEquals(Kind.NONE, SafetyNet.check(sn, s).kind)
        s = s.copy(foeLevel = 14)
        val boss = SafetyNet.check(sn, s)
        assertEquals(SafetyNet.Kept(Kind.BOSS, "GYM LEADER BRINE"), boss)
        assertEquals("BEFORE GYM LEADER BRINE", SafetyNet.label(boss))
        // One per battle: the same battle never fires again.
        s = s.copy(now = s.now + 500)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s).kind)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s.copy(foeShiny = true)).kind)
        // A boss whose foes aren't read yet waits for them (the field read says "battle" first).
        SafetyNet.check(sn, off)
        s = battle(50000, true, 0).copy(foeSpecies = 95, foeLevel = 14, foesRead = false)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s).kind)
        assertEquals(Kind.BOSS, SafetyNet.check(sn, s.copy(foesRead = true, now = s.now + 500)).kind)
        // No boss known: a trainer is just a trainer.
        SafetyNet.check(sn, off)
        s = battle(60000, true, 0).copy(foeSpecies = 95, foeLevel = 14, bossSpecies = 0)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s).kind)

        // The legendary bit, where battleTypeFlags is known ...
        SafetyNet.check(sn, off)
        val legendary = SafetyNet.check(sn, battle(70000, false, SafetyNet.TYPE_LEGENDARY))
        assertEquals(SafetyNet.Kept(Kind.LEGENDARY, ""), legendary)
        assertEquals("LEGENDARY", SafetyNet.label(legendary))
        // ... and not where it isn't (the same bits, unread, are no legendary).
        SafetyNet.check(sn, off)
        assertEquals(Kind.NONE, SafetyNet.check(sn, battle(80000, false, SafetyNet.TYPE_LEGENDARY).copy(flagsKnown = false)).kind)
        // A shiny foe, wild, its species named.
        SafetyNet.check(sn, off)
        val shiny = SafetyNet.check(sn, battle(90000, false, 0).copy(foeShiny = true))
        assertEquals(SafetyNet.Kept(Kind.SHINY, "GLIMMOTH"), shiny)
        assertEquals("SHINY GLIMMOTH", SafetyNet.label(shiny))
        // A shiny legendary is kept as the shiny it is; still one state.
        SafetyNet.check(sn, off)
        s = battle(100000, false, SafetyNet.TYPE_LEGENDARY).copy(foeShiny = true)
        assertEquals(Kind.SHINY, SafetyNet.check(sn, s).kind)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s.copy(now = s.now + 500)).kind)
        // A link or co-op battle never keeps one.
        SafetyNet.check(sn, off)
        s = battle(110000, true, SafetyNet.TYPE_LINK).copy(foeSpecies = 95, foeLevel = 14, foeShiny = true)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s).kind)
        // A shiny first seen long after the battle started is no battle's start.
        SafetyNet.check(sn, off)
        s = battle(120000, false, 0)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s).kind)
        assertEquals(Kind.NONE, SafetyNet.check(sn, s.copy(now = s.now + SafetyNet.WINDOW_MS + 1, foeShiny = true)).kind)
    }

    @Test fun gate() {
        var g = SafetyNet.Gate(setting = -1)
        assertTrue(SafetyNet.on(g)) // ON at first
        g = g.copy(nuzlocke = true)
        assertFalse(SafetyNet.on(g)) // OFF at first in a NUZLOCKE game ...
        g = g.copy(setting = 1)
        assertTrue(SafetyNet.on(g)) // ... until the player turns it on
        g = g.copy(setting = 0, nuzlocke = false)
        assertFalse(SafetyNet.on(g)) // the setting off
        g = g.copy(setting = 1, hardcore = true)
        assertFalse(SafetyNet.on(g)) // never in RetroAchievements hardcore
        g = g.copy(hardcore = false, linked = true)
        assertFalse(SafetyNet.on(g)) // nor link play or a co-op battle
        assertFalse(SafetyNet.on(null))
        assertTrue(SafetyNet.settingOn(-1, false) && !SafetyNet.settingOn(-1, true))
        assertTrue(SafetyNet.settingOn(1, true) && !SafetyNet.settingOn(0, false))
    }

    @Test fun refresh() {
        assertTrue(SafetyNet.refreshDue(false, 0, 10)) // nothing kept yet: at once
        assertFalse(SafetyNet.refreshDue(true, 1000, 1000 + SafetyNet.REFRESH_MS - 1))
        assertTrue(SafetyNet.refreshDue(true, 1000, 1000 + SafetyNet.REFRESH_MS))
        // Long ms, no wrap: a clock far along still counts the same.
        assertTrue(SafetyNet.refreshDue(true, 0xFFFFF000L, 0xFFFFF000L + SafetyNet.REFRESH_MS))
    }

    @Test fun files() {
        assertEquals("safety2", SafetyNet.fileName(2))
        // The ring: the first missing, then the oldest.
        val whenKept = longArrayOf(0, 0, 0)
        assertEquals(0, SafetyNet.next(whenKept, -1))
        whenKept[0] = 100
        assertEquals(1, SafetyNet.next(whenKept, -1))
        whenKept[1] = 200
        whenKept[2] = 300
        assertEquals(0, SafetyNet.next(whenKept, -1))
        whenKept[0] = 400
        assertEquals(1, SafetyNet.next(whenKept, -1))
        // The same battle again (a boss tried twice) replaces its own.
        assertEquals(2, SafetyNet.next(whenKept, 2))
        // Newest first for STATES.
        assertEquals(listOf(0, 2, 1), SafetyNet.order(whenKept))
        assertEquals(listOf(1), SafetyNet.order(longArrayOf(0, 50, 0)))
        // The label file's line, and back.
        val line = SafetyNet.labelLine(SafetyNet.Kept(Kind.BOSS, "GYM LEADER BRINE"))
        assertEquals("BOSS\tGYM LEADER BRINE", line)
        assertEquals(SafetyNet.Kept(Kind.BOSS, "GYM LEADER BRINE"), SafetyNet.parseLabel(line))
        assertEquals("LEGENDARY\t", SafetyNet.labelLine(SafetyNet.Kept(Kind.LEGENDARY, "x")))
        assertEquals(SafetyNet.Kept(Kind.LEGENDARY, ""), SafetyNet.parseLabel("LEGENDARY\t\n"))
        assertEquals(SafetyNet.Kept(Kind.SHINY, "GLIMMOTH"), SafetyNet.parseLabel("SHINY\tGLIMMOTH\r\n"))
        assertEquals(Kind.NONE, SafetyNet.parseLabel("SHINYX\tA").kind)
        assertEquals(Kind.NONE, SafetyNet.parseLabel("").kind)
        assertEquals(Kind.NONE, SafetyNet.parseLabel(null).kind)
    }

    /** The files beside the slots, and STATES' list of them: newest first, label and picture read back, a missing or
     * empty state not listed. */
    @Test fun statesFolder() {
        val root = Files.createTempDirectory("safety-net").toFile()
        try {
            val states = SaveStates(root, "deadbeef")
            assertEquals(File(File(File(root, "states"), "deadbeef"), "safety1"), states.safetyFile(1))
            assertEquals("safety1.png", states.safetyThumbFile(1).name)
            assertEquals("safety1.label", states.safetyLabelFile(1).name)
            assertTrue(states.safetySlots().isEmpty())
            states.safetyFile(0).writeBytes(byteArrayOf(1))
            states.safetyLabelFile(0).writeText(SafetyNet.labelLine(SafetyNet.Kept(Kind.SHINY, "GLIMMOTH")) + "\n")
            states.safetyFile(0).setLastModified(1_000_000L)
            states.safetyFile(2).writeBytes(byteArrayOf(1))
            states.safetyLabelFile(2).writeText(SafetyNet.labelLine(SafetyNet.Kept(Kind.BOSS, "GYM LEADER BRINE")) + "\n")
            states.safetyThumbFile(2).writeBytes(byteArrayOf(1))
            states.safetyFile(2).setLastModified(2_000_000L)
            states.safetyFile(1).writeBytes(ByteArray(0)) // a write that never finished: not a state
            val list = states.safetySlots()
            assertEquals(listOf(2, 0), list.map { it.file })
            assertEquals(SafetyNet.Kept(Kind.BOSS, "GYM LEADER BRINE"), list[0].kept)
            assertEquals(2_000_000L, list[0].savedAt)
            assertEquals(states.safetyThumbFile(2), list[0].thumb)
            assertEquals(null, list[1].thumb)
            // Where the next goes: the empty one, then (all three kept) the oldest, or the same battle's own.
            assertEquals(1, states.safetyNext(SafetyNet.Kept(Kind.LEGENDARY)))
            states.safetyFile(1).writeBytes(byteArrayOf(1))
            states.safetyLabelFile(1).writeText("LEGENDARY\t\n")
            states.safetyFile(1).setLastModified(3_000_000L)
            assertEquals(0, states.safetyNext(SafetyNet.Kept(Kind.SHINY, "OTHER")))
            assertEquals(2, states.safetyNext(SafetyNet.Kept(Kind.BOSS, "GYM LEADER BRINE")))
            assertEquals(1, states.safetyNext(SafetyNet.Kept(Kind.LEGENDARY)))
            // The slots' list and the resume never take one for a slot.
            assertTrue(states.allSlots().none { it.present })
            assertEquals(null, states.latestResumeSource())
        } finally {
            root.deleteRecursively()
        }
    }
}

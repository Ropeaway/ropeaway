package com.pokedaisy.app.companion.data

import com.pokedaisy.app.companion.ui.look.fanBattleCardInfo
import com.pokedaisy.app.companion.ui.look.fanMoney
import com.pokedaisy.app.companion.ui.look.fanPlayTime
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * FAN GAMES' companion on Android reads what linux/pc_companion.rb writes. The fixtures are that script's own output
 * (state and book) in its Android setup, from the mock game of linux/test_companion_android.rb.
 */
class FanGameCompanionTest {
    private fun fixture(name: String) =
        javaClass.classLoader!!.getResourceAsStream("fixtures/fangame_companion/$name")!!.readBytes().decodeToString()

    @Test fun readsTheStateOutsideABattle() {
        val s = FanGameJson.state(fixture("state-field.json"))!!
        assertEquals("Daisy", s.player)
        assertEquals("Route 1", s.map)
        assertEquals(3, s.mapId)
        assertEquals(1, s.party.size)
        val m = s.party[0]
        assertEquals("Sparkit", m.species)
        assertEquals("Zap", m.shown)
        assertEquals(12, m.level)
        assertEquals(12, m.hp)
        assertEquals(34, m.maxHp)
        assertEquals(listOf("ELECTRIC"), m.types)
        assertEquals(1, s.badges)
        assertEquals(500L, s.money)
        assertEquals(2, s.seen)
        assertEquals(1, s.caught)
        assertFalse(s.battle)
        assertNull(fanBattleCardInfo(s))
        // What the views lay the game out by (fangame/FanLayout.kt).
        assertEquals("", s.scene)
        assertEquals(512, s.screenW)
        assertEquals(384, s.screenH)
        assertFalse(s.wideShown)
    }

    @Test fun readsTheSceneAndTheWideMap() {
        val s = FanGameJson.state("""{"v":1,"scene":"Scene_Map","screen_w":640,"screen_h":480,"wide_shown":1,"party":[]}""")!!
        assertEquals("Scene_Map", s.scene)
        assertEquals(640, s.screenW)
        assertEquals(480, s.screenH)
        assertTrue(s.wideShown)
    }

    @Test fun readsABattleAndTagsTheMoves() {
        val s = FanGameJson.state(fixture("state-battle.json"))!!
        assertTrue(s.battle)
        assertFalse(s.trainerBattle)
        assertEquals("Leafa", s.foes.single().species)
        assertEquals(listOf("GRASS", "POISON"), s.foes.single().types)
        val mine = s.mine!!
        assertEquals(listOf("Zap Shot", "Growl"), mine.moves.map { it.name })
        assertEquals("SPECIAL", mine.moves[0].category)
        val card = fanBattleCardInfo(s)!!
        assertEquals("Leafa", card.foe)
        assertEquals(5, card.level)
        assertEquals(listOf("Grass", "Poison"), card.kinds)
        // Electric on Grass / Poison: half. A status move gets no tag.
        assertEquals(listOf("Zap Shot" to 50, "Growl" to -1), card.moves)
        assertTrue(card.hint.isNotEmpty()) // a wild one: the catch hint
    }

    @Test fun readsTheBook() {
        val b = FanGameJson.book(fixture("book.json"))!!
        assertEquals(listOf("Items"), b.pockets!!.map { it.name })
        assertEquals(FanItem("Potion", 3, ""), b.pockets!![0].items.single())
        assertEquals(listOf("Sparkit" to 2, "Leafa" to 1), b.dex!!.map { it.name to it.mark })
        assertEquals(2, b.seen)
        assertEquals(1, b.caught)
        assertTrue(b.guide.isEmpty())
    }

    @Test fun theGuideFindsWhereYouAre() {
        val b = FanGameJson.book(
            """{"v":1,"dex":[{"n":"Leafa","s":1,"t":["GRASS"]}],"guide":[
              {"map":"Route 1","ids":[3,4],"wild":[{"n":"Leafa","lo":2,"hi":4,"k":"GRASS"}]},
              {"map":"Mossy Cave","ids":[9],"wild":[{"n":"Leafa","lo":8,"hi":8,"k":""},{"n":"Sparkit","lo":7,"hi":9,"k":"CAVE"}]}]}""",
        )!!
        assertNull(b.pockets) // no "bag": not read, not empty
        assertEquals(0, b.areaAt(3, ""))
        assertEquals(1, b.areaAt(9, "Route 1")) // the map id first
        assertEquals(1, b.areaAt(0, "mossy cave"))
        assertEquals(-1, b.areaAt(0, ""))
        assertEquals(listOf("Route 1", "Mossy Cave"), b.whereWild("Leafa"))
        assertEquals(1, b.markOf("Leafa"))
        assertNull(b.markOf("Sparkit"))
    }

    @Test fun skipsWhatItCantRead() {
        assertNull(FanGameJson.state(null))
        assertNull(FanGameJson.state(""))
        assertNull(FanGameJson.state("{\"v\":1,\"party\":[{\"spec")) // a half-written file
        val s = FanGameJson.state("""{"v":2,"party":[{"species":"Leafa","new_key":{"x":1}}],"something":[1,2]}""")!!
        assertEquals("Leafa", s.party.single().species)
        assertEquals(-1L, s.money) // not said
    }

    @Test fun theTypeChart() {
        assertEquals(200, FanTypes.pct("FIRE", listOf("GRASS")))
        assertEquals(400, FanTypes.pct("FIRE", listOf("GRASS", "BUG")))
        assertEquals(0, FanTypes.pct("DRAGON", listOf("FAIRY")))
        assertEquals(50, FanTypes.pct("fighting", listOf("fairy")))
        assertEquals(100, FanTypes.pct("NORMAL", listOf("WATER")))
        assertEquals(-1, FanTypes.pct("SOUND", listOf("WATER"))) // a fan game's own type
        assertEquals(-1, FanTypes.pct("FIRE", emptyList()))
        // Grass / Poison: Fire, Ice, Flying, Psychic, each double.
        assertEquals(setOf("FIRE", "ICE", "FLYING", "PSYCHIC"), FanTypes.weakTo(listOf("GRASS", "POISON")).toSet())
        assertEquals("ROCK", FanTypes.weakTo(listOf("FIRE", "BUG")).first()) // four times, first
    }

    @Test fun thePartysSharedWeakness() {
        fun mon(vararg t: String) = FanMon("X", types = t.toList())
        // Three or more: a type two of them are weak to.
        assertEquals(listOf("ELECTRIC"), FanTypes.partyWeak(listOf(mon("WATER"), mon("FLYING"), mon("NORMAL"))))
        // Under three: one is enough.
        assertEquals(setOf("FIGHTING"), FanTypes.partyWeak(listOf(mon("NORMAL"))).toSet())
        assertEquals(listOf("FIRE"), FanTypes.partyWeak(listOf(mon("GRASS"), mon("BUG"), mon("ICE"))).take(1))
        assertTrue(FanTypes.partyWeak(listOf(mon("WATER"), mon("FIRE"), mon("GRASS"))).isEmpty())
        assertTrue(FanTypes.partyWeak(listOf(mon("STEEL"), mon("GHOST"), mon("DRAGON"))).isEmpty())
        assertTrue(FanTypes.partyWeak(listOf(FanMon("EGG", egg = true))).isEmpty())
    }

    @Test fun theWingsNumbers() {
        assertEquals("0:00", fanPlayTime(0))
        assertEquals("12:05", fanPlayTime(12 * 3600 + 5 * 60 + 59))
        assertEquals("185,092", fanMoney(185092))
        assertEquals("500", fanMoney(500))
        assertEquals("-", fanMoney(-1))
    }
}

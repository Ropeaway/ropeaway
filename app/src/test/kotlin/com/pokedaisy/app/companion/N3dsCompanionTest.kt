package com.pokedaisy.app.companion

import com.pokedaisy.app.n3ds.N3dsBox
import com.pokedaisy.app.n3ds.N3dsCompanionData
import com.pokedaisy.app.n3ds.N3dsGen6
import com.pokedaisy.app.n3ds.N3dsPlacement
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** A 3DS game's companion panel on Android: what each tab gets from a 3DS game, its tabs' order, and what the game keeps
 * while the panel is open (it runs on; its buttons and touches as in the GBA / DS player). */
class N3dsCompanionTest {

    private fun mon(species: Int, nickname: String = "", egg: Boolean = false) =
        N3dsGen6.Mon(species, nickname, 20, 30, 40, 0, egg, false, false, false, 0, 0)

    private val sample = N3dsGen6.Sample(
        party = listOf(mon(1), mon(2, "SHELL"), mon(3, egg = true), mon(9)),
        bagItems = 4,
        trainer = "SERENA",
        language = 2,
        zone = 1,
        valid = true,
        bag = listOf(N3dsGen6.Item(1, 5, 0), N3dsGen6.Item(2, 1, 1), N3dsGen6.Item(7, 3, 3), N3dsGen6.Item(99, 2, 0)),
    )

    private val tables = N3dsGen6.Tables(
        species = listOf("", "SPROUTLE", "PEBBLIT", "EMBERKIT"),
        places = listOf("", "MOSSY TOWN"),
        zonePlaces = intArrayOf(0, 1),
        items = listOf("", "BALL", "BIKE", "", "", "", "", "TONIC"),
    )

    private val icon = IntArray(4)
    private val eggIcon = IntArray(4)
    private val icons = arrayOfNulls<IntArray>(10).also { it[1] = icon; it[8] = eggIcon }

    private fun read() = N3dsCompanionData.view("A GAME", true, sample, tables, icons, eggIcon = 8)

    @Test fun theTabsAreTheCompanionsInItsOrder() {
        assertEquals(listOf("PARTY", "DEX", "MAP", "ITEMS", "GUIDE"), N3dsCompanion.TABS)
        assertTrue(N3dsCompanion.TABS.size <= MAX_BAR_TABS)
        assertEquals(setOf("PARTY", "ITEMS"), N3dsCompanion.FILLED)
    }

    @Test fun lAndRStepRoundTheBarAndTheGear() {
        assertEquals("DEX", N3dsCompanion.step("PARTY", 1))
        assertEquals(N3dsCompanion.SETTINGS, N3dsCompanion.step("PARTY", -1))
        assertEquals("PARTY", N3dsCompanion.step(N3dsCompanion.SETTINGS, 1))
        assertEquals(N3dsCompanion.SETTINGS, N3dsCompanion.step("GUIDE", 1))
        assertEquals("DEX", N3dsCompanion.step("nothing", 1))
    }

    @Test fun partyIsReadNamedAndIconed() {
        val v = read()
        assertTrue(v.read)
        assertEquals(listOf("SPROUTLE", "SHELL", "EMBERKIT", "#9"), v.party.map { it.name })
        assertTrue(v.party[0].icon === icon)
        // An egg has the egg's icon, whatever its species.
        assertTrue(v.party[2].egg)
        assertTrue(v.party[2].icon === eggIcon)
        assertNull(v.party[3].icon)
        assertEquals(20, v.party[0].level)
        assertEquals(30, v.party[0].hp)
        assertEquals(40, v.party[0].maxHp)
        assertEquals(N3dsCompanion.Page.FILLED, N3dsCompanion.page("PARTY", v))
    }

    @Test fun bagIsNamedCountedAndByPocket() {
        val v = read()
        assertEquals(listOf("BALL", "BIKE", "TONIC", "#99"), v.bag.map { it.name })
        assertEquals(listOf(5, 1, 3, 2), v.bag.map { it.count })
        assertEquals(N3dsCompanion.Page.FILLED, N3dsCompanion.page("ITEMS", v))
        // Items first, then medicine, then key items; empty pockets left out, each pocket in the game's order.
        val p = N3dsCompanion.pockets(v.bag)
        assertEquals(listOf("ITEMS", "MEDICINE", "KEY ITEMS"), p.map { it.first })
        assertEquals(listOf("BALL", "#99"), p[0].second.map { it.name })
        assertEquals(listOf("TONIC"), p[1].second.map { it.name })
        assertTrue(N3dsCompanion.pockets(emptyList()).isEmpty())
    }

    @Test fun settingsHasTheDesktopsHostRows() {
        assertEquals(
            listOf("GAME" to "A GAME", "TRAINER" to "SERENA", "PLACE" to "MOSSY TOWN"),
            N3dsCompanion.infoRows(read()),
        )
        // Before the save is read (or for a game the reader doesn't know): only the game.
        val waiting = N3dsCompanionData.view("A GAME", true, null, null, null, 0)
        assertEquals(listOf("GAME" to "A GAME", "TRAINER" to "-", "PLACE" to "-"), N3dsCompanion.infoRows(waiting))
        assertEquals(N3dsCompanion.Page.FILLED, N3dsCompanion.page(N3dsCompanion.SETTINGS, waiting))
    }

    @Test fun tabsTheReaderCantFillShowTheirEmptyState() {
        val v = read()
        for (tab in listOf("DEX", "MAP", "GUIDE")) assertEquals(tab, N3dsCompanion.Page.NOT_READ, N3dsCompanion.page(tab, v))
    }

    @Test fun beforeTheSaveIsReadThePartyAndBagWait() {
        val v = N3dsCompanionData.view("A GAME", true, N3dsGen6.Sample(), tables, icons, 8)
        assertFalse(v.read)
        assertEquals(N3dsCompanion.Page.WAITING, N3dsCompanion.page("PARTY", v))
        assertEquals(N3dsCompanion.Page.WAITING, N3dsCompanion.page("ITEMS", v))
    }

    @Test fun anEmptyPartyOrBagIsNone() {
        val v = N3dsCompanionData.view("A GAME", true, N3dsGen6.Sample(valid = true), tables, icons, 8)
        assertEquals(N3dsCompanion.Page.NONE, N3dsCompanion.page("PARTY", v))
        assertEquals(N3dsCompanion.Page.NONE, N3dsCompanion.page("ITEMS", v))
    }

    @Test fun aGameTheReaderDoesntKnowShowsEveryTabEmptyButSettings() {
        val v = N3dsCompanionData.view("OTHER", false, null, null, null, 0)
        for (tab in N3dsCompanion.TABS) assertEquals(tab, N3dsCompanion.Page.NOT_READ, N3dsCompanion.page(tab, v))
        assertEquals(N3dsCompanion.Page.FILLED, N3dsCompanion.page(N3dsCompanion.SETTINGS, v))
        assertEquals("OTHER", N3dsCompanion.infoRows(v)[0].second)
    }

    @Test fun withoutTheCartsNamesTheNumbersShow() {
        val v = N3dsCompanionData.view("A GAME", true, sample, null, null, 0)
        assertEquals(listOf("#1", "SHELL", "#3", "#9"), v.party.map { it.name })
        assertEquals(listOf("#1", "#2", "#7", "#99"), v.bag.map { it.name })
        assertNull(v.place)
    }

    @Test fun theGameRunsOnUnderThePanel() {
        for (o in OpensAs.entries) for (takes in listOf(false, true)) {
            assertFalse(N3dsCompanion.gameInput(menu = false, panelOpen = true, panelTakesButtons = takes, opens = o).paused)
        }
        // Only the game's own menu pauses it.
        assertTrue(N3dsCompanion.gameInput(menu = true, panelOpen = false, panelTakesButtons = false, opens = OpensAs.SIDE_RIGHT).paused)
    }

    @Test fun theGameKeepsItsButtonsUnlessThePanelHasThem() {
        // Closed: the game's.
        assertTrue(N3dsCompanion.gameInput(false, panelOpen = false, panelTakesButtons = false, opens = OpensAs.OVERLAY).buttons)
        // A side panel locked open: the game's.
        assertTrue(N3dsCompanion.gameInput(false, panelOpen = true, panelTakesButtons = false, opens = OpensAs.SIDE_RIGHT).buttons)
        // OVERLAY, FULL SCREEN, a side panel not locked: the panel's.
        assertFalse(N3dsCompanion.gameInput(false, panelOpen = true, panelTakesButtons = true, opens = OpensAs.OVERLAY).buttons)
        assertFalse(N3dsCompanion.gameInput(false, panelOpen = true, panelTakesButtons = true, opens = OpensAs.SIDE_LEFT).buttons)
    }

    @Test fun theTouchScreenStaysTheGamesBesideASidePanel() {
        assertTrue(N3dsCompanion.gameInput(false, panelOpen = true, panelTakesButtons = true, opens = OpensAs.SIDE_RIGHT).touch)
        assertTrue(N3dsCompanion.gameInput(false, panelOpen = true, panelTakesButtons = false, opens = OpensAs.SIDE_LEFT).touch)
        assertFalse(N3dsCompanion.gameInput(false, panelOpen = true, panelTakesButtons = true, opens = OpensAs.OVERLAY).touch)
        assertFalse(N3dsCompanion.gameInput(false, panelOpen = true, panelTakesButtons = true, opens = OpensAs.FULL_SCREEN).touch)
        assertFalse(N3dsCompanion.gameInput(true, panelOpen = false, panelTakesButtons = false, opens = OpensAs.SIDE_RIGHT).touch)
    }

    @Test fun secondScreenOpensAsASidePanel() {
        assertEquals(OpensAs.SIDE_RIGHT, N3dsCompanion.shown(OpensAs.SECOND_SCREEN))
        for (o in OpensAs.entries - OpensAs.SECOND_SCREEN) assertEquals(o, N3dsCompanion.shown(o))
    }

    @Test fun aPlacementBesideALeftPanelMovesOver() {
        val p = N3dsPlacement(top = N3dsBox(10, 0, 400, 240), touch = N3dsBox(20, 240, 320, 240), party = N3dsBox(0, 0, 0, 0))
        val moved = N3dsCompanion.shifted(p, 300)
        assertEquals(N3dsBox(310, 0, 400, 240), moved.top)
        assertEquals(N3dsBox(320, 240, 320, 240), moved.touch)
        // A box that isn't shown stays as it is.
        assertEquals(p.party, moved.party)
        assertTrue(N3dsCompanion.shifted(p, 0) === p)
    }
}

package com.pokedaisy.app.companion.ui

import com.pokedaisy.app.companion.data.MonView
import com.pokedaisy.app.companion.data.PartyTarget
import com.pokedaisy.app.companion.data.SlotVerdict
import org.junit.Assert.assertEquals
import org.junit.Test

/** APPLY TO ALL picks one item for each Pokémon it helps, skips the rest and stops when the bag runs out. */
class ApplyAllSlotsTest {
    private fun mon(pid: Long) = MonView(25, "", 5, 1, 20, "", emptyList(), null, personality = pid)
    private val party = listOf(mon(1), mon(2), mon(3), mon(4))
    private val targets = listOf(
        PartyTarget(0, 1, 0, SlotVerdict.OK),
        PartyTarget(1, 2, 0, SlotVerdict.NO_EFFECT),
        PartyTarget(2, 3, 0, SlotVerdict.OK),
        PartyTarget(3, 4, 0, SlotVerdict.EGG),
    )

    @Test fun onlyTheOnesItHelps() = assertEquals(listOf(0, 2), applyAllSlots(targets, party, 9).map { it.slot })

    @Test fun noMoreThanTheBagHolds() = assertEquals(listOf(0), applyAllSlots(targets, party, 1).map { it.slot })

    @Test fun skipsASlotWhosePokemonChanged() {
        val swapped = listOf(mon(1), mon(2), mon(99), mon(4))
        assertEquals(listOf(0), applyAllSlots(targets, swapped, 9).map { it.slot })
        assertEquals(emptyList<Int>(), applyAllSlots(targets, party, 0).map { it.slot })
    }
}

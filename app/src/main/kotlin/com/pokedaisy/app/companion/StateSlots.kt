package com.pokedaisy.app.companion

/**
 * Bridge for the bottom-screen savestate panel: it lists slots (backed by
 * SaveStates on disk) and asks the emulator to save/load. Implemented by
 * PokeDaisyActivity so the companion module stays independent of the emulator.
 */
interface StateSlots {
    data class Slot(
        val index: Int,
        val present: Boolean,
        val savedAtMillis: Long,
        val thumbPath: String?,
        /** The thumbnail file's write time: it lands just after the state, so a list read
         * between the two must still change (and redraw the card) once it does. */
        val thumbModifiedMillis: Long = 0,
    )

    /** All slots, 0..9, in order. */
    fun list(): List<Slot>

    /** The slot the hardware save/load hotkeys currently target. */
    val currentIndex: Int

    fun requestSave(index: Int)
    fun requestLoad(index: Int)

    /** Undo the most recent save (restore the current slot's previous contents). */
    fun requestUndoSave()

    /** Undo the most recent load (return to the state from just before it). */
    fun requestUndoLoad()

    /** A state SAFETY NET kept by itself ([com.pokedaisy.app.SafetyNet]): [file] is which of the three it is, [kept]
     * what it was kept before (the row's label: BEFORE <boss>, LEGENDARY, SHINY <species>). */
    data class Safety(
        val file: Int,
        val kept: com.pokedaisy.app.SafetyNet.Kept,
        val savedAtMillis: Long,
        val thumbPath: String?,
        val thumbModifiedMillis: Long = 0,
    )

    /** STATES shows the SAFETY NET section: a game it works in (GBA and Game Boy). */
    val safetyNetShown: Boolean get() = false

    /** SETTINGS > GAMEPLAY > SAFETY NET is on for this game (the section's title says OFF while it isn't). */
    val safetyNetOn: Boolean get() = false

    /** The kept ones, newest first. */
    fun safety(): List<Safety> = emptyList()

    /** Load kept one [file], as a slot's LOAD does (UNDO LOAD goes back). */
    fun requestSafetyLoad(file: Int) {}
}

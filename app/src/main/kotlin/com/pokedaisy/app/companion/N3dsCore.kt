package com.pokedaisy.app.companion

/**
 * 3DS CORE ([com.pokedaisy.app.Prefs.n3dsCore]): which build of Azahar runs a 3DS game. AZAHAR (the n3ds module,
 * libpk_n3ds.so) everywhere; AZAHAR RF (the n3dsrf module, libpk_n3ds_rf.so) is rfandango's experimental fork made for
 * Adreno GPUs only, so it's offered only there ([rfRuns]) and never picked by itself. Taken when a 3DS game starts. The
 * saves are the same on both; a state only loads on the core that made it ([stateName]). From PokeDaisy 1.7.3
 * (docs/CREDITS.md).
 */
enum class N3dsCore(val id: Int, val label: String) {
    AZAHAR(0, "AZAHAR"),
    AZAHAR_RF(1, "AZAHAR RF"),
    ;

    /** The core this choice runs here: a saved AZAHAR RF where it can't run plays on Azahar. */
    fun runs(rf: Boolean = rfRuns): N3dsCore = if (this == AZAHAR_RF && rf) AZAHAR_RF else AZAHAR

    /** The file name of a game's state on this core: each core keeps its own, so neither writes over the other's. */
    fun stateName(game: String) = if (this == AZAHAR_RF) "$game.rf.state" else "$game.state"

    companion object {
        /** AZAHAR RF can run here: the build has it and the GPU is an Adreno (set by the app at start). */
        @Volatile var rfRuns = false

        fun of(id: Int) = values().firstOrNull { it.id == id } ?: AZAHAR
    }
}

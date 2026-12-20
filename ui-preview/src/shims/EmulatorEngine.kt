package com.pokedaisy.app

/** The real engine is native; Settings reads only its speed steps (GAME SPEED), copied from EmulatorEngine.kt. */
class EmulatorEngine {
    companion object {
        val SPEED_STEPS = arrayOf(1f, 1.5f, 2f, 3f, 4f, 0.5f, 0.25f, 0.75f, 1.25f)
    }
}

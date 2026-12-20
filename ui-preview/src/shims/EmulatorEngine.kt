package com.pokedaisy.app

/** Stand-in for the emulator engine (JNI): only what SETTINGS reads (GAME SPEED's steps, the app's own list). */
class EmulatorEngine {
    companion object {
        val SPEED_STEPS = floatArrayOf(1f, 1.5f, 2f, 3f, 4f, 0.5f, 0.25f, 0.75f, 1.25f)
    }
}

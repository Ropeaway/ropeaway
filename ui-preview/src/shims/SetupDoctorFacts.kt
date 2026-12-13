package com.pokedaisy.app

/** Stand-in for SETUP DOCTOR's device facts (app/.../SetupDoctorFacts.kt): the shots pass their own (previewDoctor). */
object SetupDoctorFacts {
    fun gather(context: Any, prefs: Prefs, sha: Boolean, updateAvailable: String?, checkingUpdates: Boolean) = SetupDoctor.Facts()
    fun copy(context: Any, text: String) = true
}

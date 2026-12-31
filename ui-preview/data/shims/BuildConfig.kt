package com.pokedaisy.app

/** The app's generated BuildConfig (AGP makes it; the preview has no AGP). */
object BuildConfig {
    const val DEBUG = true
    const val VERSION_NAME = "1.1.0"
    const val VERSION_CODE = 1010000
    const val SCREENSCRAPER_DEV_ID = ""
    const val SCREENSCRAPER_DEV_PASSWORD = ""
    /** Off as in a default build; the ScreenScraper shots turn it on (`withScreenScraper`). */
    @JvmField var FEATURE_SCREENSCRAPER = false
    /** On in the preview: the CO-OP group and the invite pages are what the co-op shots show. */
    @JvmField var FEATURE_COOP = true
    const val COOP_RELAY_URL = ""
    /** Off as in a default build (the preview has no Azahar); the 3DS library shots turn it on (`n3dsLibrary`). */
    @JvmField var FEATURE_N3DS = false
    @JvmField var FEATURE_N3DS_RF = false
}

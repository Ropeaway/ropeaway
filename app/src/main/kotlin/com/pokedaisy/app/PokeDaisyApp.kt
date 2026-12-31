package com.pokedaisy.app

import android.app.Activity
import android.app.Application
import android.content.SharedPreferences
import android.os.Bundle

/** Process start: counts the app open (for CrashReports' one-time ask) and applies the crash-report choice. */
class PokeDaisyApp : Application() {
    /** REPORT A BUG's steps from saved settings (held here: SharedPreferences keeps its listeners weakly). */
    private var bugPrefs: SharedPreferences.OnSharedPreferenceChangeListener? = null

    override fun onCreate() {
        super.onCreate()
        LookFiles.install()   // MY LOOK's pictures (LookPictures)
        // REPORT A BUG (BugReport): this run's steps, kept in memory only: screens opened, settings saved, games started.
        val home = runCatching { android.os.Environment.getExternalStorageDirectory()?.absolutePath }.getOrNull()
        BugReport.steps = BugReport.Steps(home)
        registerActivityLifecycleCallbacks(object : ActivityLifecycleCallbacks {
            override fun onActivityResumed(a: Activity) = BugReport.note("Opened " + a.javaClass.simpleName.removeSuffix("Activity"))
            override fun onActivityCreated(a: Activity, b: Bundle?) {}
            override fun onActivityStarted(a: Activity) {}
            override fun onActivityPaused(a: Activity) {}
            override fun onActivityStopped(a: Activity) {}
            override fun onActivitySaveInstanceState(a: Activity, b: Bundle) {}
            override fun onActivityDestroyed(a: Activity) {}
        })
        bugPrefs = SharedPreferences.OnSharedPreferenceChangeListener { sp, key ->
            if (BugReport.reportable(key)) BugReport.settingStep(key, sp.all[key], home)?.let(BugReport::note)
        }
        getSharedPreferences("pokedaisy", MODE_PRIVATE).registerOnSharedPreferenceChangeListener(bugPrefs)
        // The NEW tags' week starts with the first launch of a build that has the feature.
        com.pokedaisy.app.companion.NewFeatures.init(Prefs(this))
        val prefs = Prefs(this)
        com.pokedaisy.app.companion.ui.look.RopeScale.set(prefs.menuScale) // MENU SCALE, before any screen is drawn
        com.pokedaisy.app.companion.ui.theme.CompanionFont.clean = prefs.companionFontClean // FONT TYPE
        prefs.appOpenCount = (prefs.appOpenCount + 1).coerceAtMost(1000)
        CrashReports.apply(prefs.crashReportsEnabled)
        // SOUND > GAME VOLUME / MUTE GAME: every player of the game's sound reads it from here.
        GameVolume.load(prefs)
        AudioEffects.load(prefs)
        // TOUCH CONTROLS > SKIN: Delta skins' PDF / PNG pictures.
        com.pokedaisy.app.companion.ui.SkinImages.decode = SkinBitmaps::decode
        com.pokedaisy.app.companion.data.onGameIdentified = { kind, how -> CrashReports.gameIdentified(kind, how) }
        // 3DS CORE's AZAHAR RF: built in, and a Snapdragon (its Adreno GPU), the only GPU the fork is made for.
        com.pokedaisy.app.companion.N3dsCore.rfRuns = FeatureFlags.n3dsRf() && com.pokedaisy.app.n3ds.N3dsNative.adrenoGpu()
        SaveBackups.settings = SaveBackups.Settings.from(prefs)
        // DATA PACKS: the kept pack is the companion's from now on; a newer one downloads in the background, used from
        // the next start.
        com.pokedaisy.app.companion.data.DataPacks.load(filesDir, prefs.dataPacks, BuildConfig.VERSION_NAME)
        com.pokedaisy.app.companion.data.DataPacks.fetchIfDue(filesDir, prefs.dataPacks)
        ScreenScraperClient.enabled = FeatureFlags.screenScraper(this)
        // LIGHT COMPANION: the player's pick, and AUTO's verdict (a device that looks weak, or whose buttons came late before).
        com.pokedaisy.app.companion.LightCompanion.mode = com.pokedaisy.app.companion.LightCompanionMode.of(prefs.lightCompanion)
        com.pokedaisy.app.companion.LightCompanion.deviceWeak = prefs.lightCompanionMeasured || DevicePerformance.looksWeak(this)
        // POWER PROFILE: the player's pick, and AUTO's signals (the battery, Android's battery saver, a TV) as they change.
        com.pokedaisy.app.companion.PowerNow.setting = prefs.powerSetting
        PowerWatcher.start(this)
        // FAN GAMES: the companion's panel over a game on the mkxp-z player (its own process starts here too).
        com.hatkid.mkxpz.GameCompanion.Hook.factory = java.util.function.Supplier { com.pokedaisy.app.fangame.MkxpCompanion() }
    }
}

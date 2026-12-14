# fangame: RPG Maker fan games on Android

The Android app's FAN GAMES (the library's TOOLS): RPG Maker XP, VX and VX Ace fan games, most of them made with
Pokemon Essentials, played by [mkxp-z](https://github.com/mkxp-z/mkxp-z) inside the app. It is the Android side of
the desktop host's PC fan games (`linux/pc_game.c`), which run the same player on Windows.

## Where it comes from

`src/main/java`, `src/main/res` and `src/main/assets` are vendored from
[mkxp-z-android-reworked](https://github.com/BookerRues9/mkxp-z-android-reworked) (GPL-3.0, see `LICENSE` here) at
commit `88d16d3`, itself built on thehatkid's [mkxp-z-android](https://github.com/thehatkid/mkxp-z-android) and on
mkxp-z by Ancurio, Splendide Imaginarius and contributors (GPL-2.0 or later). That covers SDL's Android activity, the
player activity, its touch buttons and their editor, the controller map, the game library with SAF and ZIP import,
and the file manager. Ropeaway's own changes are in `AndroidManifest.xml` (the player in its own `:fangame`
process, the library opened from the app instead of the launcher) and `build.gradle.kts`, the player's own game
folders played in place (`Prefs.gameFolders`, `GameLibrary.scanFolder`, `GameInfo.Source.FOLDER`, the launcher's
`Play from a folder`) and each game's saves in its own folder (`MainActivity.saveDirFor`, a preload script that answers
`System.data_directory`: SDL's `SDL_GetPrefPath` on Android is the app's one files/ folder for every game).

The native libraries (mkxp-z, Ruby 3.1, SDL2 with SDL_image, SDL_ttf and SDL_sound, OpenAL Soft, OpenSSL, PhysicsFS,
pixman, libogg, libvorbis, libtheora, uchardet, libiconv) are built from the same commit by
`.github/workflows/fangame-player.yml` and published as a release asset. `player.properties` names the port's commit
and the asset's url and sha256; the build downloads and checks it. The zip carries every library's license text,
which Settings > LICENSES shows, and `SOURCE.txt` with the commit and the run that built it.

## The second player: Susanoo

[Susanoo](https://github.com/urioTV/susanoo) (GPL-3.0-or-later) is a Rust port of mkxp-z whose releases ship the engine
for other apps. `.github/workflows/fangame-susanoo.yml` copies a release's package into a `fangame-susanoo-<version>`
release of ours: `libsusanoo.so`, its Ruby renamed `libsusruby.so` (the mkxp-z player has its own `libruby.so`), the
GeneralUser GS SoundFont (an asset) and the license texts. `susanoo.*` in `player.properties` pin it.
`app/src/main/kotlin/dev/susanoo/app/engine/EngineBridge.kt` is Susanoo's, unchanged (the JNI names need its
package); `app/.../fangame/SusanooActivity.kt` is our host, in its own `:susanoo` process. The library's long press
picks the player per game (`LauncherActivity`, Ropeaway's part marked there).

## The companion

The desktop's own `linux/pc_companion.rb` runs in this player too: `build.gradle.kts` copies it into the assets at
build time (`companionScript`, never a second copy in the repo) and `MainActivity.prepareLaunch` adds it last to the
preload scripts of an RGSS1 (Essentials) game, after the save-folder one. `CompanionFiles` sets its environment in the
player's process before Ruby starts: `POKEDAISY_PC_OUT` (`state.json`: party, place, battle, with the player's moves
in a battle), `POKEDAISY_PC_BOOK` (`book.json`: BAG, DEX, GUIDE) and `POKEDAISY_PC_LOG` in
`cache/companion/<game id>/`, `POKEDAISY_PC_INPUT=native` (the player reads the controller itself),
`POKEDAISY_PC_LEAN` by the desktop's rule, and none of the desktop's asks, pad feed, restart or save folder (the
save-folder preload already answers `System.data_directory`). Without the asks file the script never resizes the
screen (no ZOOM or WIDE VIEW). The app side reads those files on a timer; the player runs in its own process, so
nothing else is shared. `linux/test_companion_android.rb` (ctest `companion-android`) runs the script with this
environment in a mock game.

## Updating the port

1. Copy the new commit's `app/src/main/{java,res,assets}` over `src/main/`, keeping this module's manifest.
2. Set `port.commit` in `player.properties` and run the "Fan-game player libraries" workflow by hand.
3. Put the url and sha256 from the run's summary into `player.properties`.

## Not yet

- The game's own saves go to the app's storage (`AppPaths.saves`), not beside the game as on Windows.
- A game whose `Game.ini` is broken gets a repaired one written into its folder (`GameAnalyzer.ensureIni`, the old one
  kept as `Game.ini.orig`).
- Ruby 1.8 games (older Essentials) need a second player build.
- The file manager's "share log" link needs the port's documents provider, which isn't registered here.

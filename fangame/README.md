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
process, the library opened from the app instead of the launcher) and `build.gradle.kts`.

The native libraries (mkxp-z, Ruby 3.1, SDL2 with SDL_image, SDL_ttf and SDL_sound, OpenAL Soft, OpenSSL, PhysicsFS,
pixman, libogg, libvorbis, libtheora, uchardet, libiconv) are built from the same commit by
`.github/workflows/fangame-player.yml` and published as a release asset. `player.properties` names the port's commit
and the asset's url and sha256; the build downloads and checks it. The zip carries every library's license text,
which Settings > LICENSES shows, and `SOURCE.txt` with the commit and the run that built it.

## Updating the port

1. Copy the new commit's `app/src/main/{java,res,assets}` over `src/main/`, keeping this module's manifest.
2. Set `port.commit` in `player.properties` and run the "Fan-game player libraries" workflow by hand.
3. Put the url and sha256 from the run's summary into `player.properties`.

## Not yet

- The game's own saves go to the app's storage (`AppPaths.saves`), not beside the game as on Windows.
- A game whose `Game.ini` is broken gets a repaired one written into its folder (`GameAnalyzer.ensureIni`, the old one
  kept as `Game.ini.orig`).
- The companion (party, battle, BAG, DEX, GUIDE) isn't wired in yet: `linux/pc_companion.rb` will join the player's
  preload scripts.
- Ruby 1.8 games (older Essentials) need a second player build.
- The file manager's "share log" link needs the port's documents provider, which isn't registered here.

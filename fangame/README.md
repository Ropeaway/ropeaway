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
`System.data_directory`: SDL's `SDL_GetPrefPath` on Android is the app's one files/ folder for every game), and the
launcher's list rescanned every few seconds while it is open, with a game whose folder went away caught before the
player starts (`LauncherActivity`, `GameLibrary.gone`).

The native libraries (mkxp-z, Ruby 3.1, SDL2 with SDL_image, SDL_ttf and SDL_sound, OpenAL Soft, OpenSSL, PhysicsFS,
pixman, libogg, libvorbis, libtheora, uchardet, libiconv) are built from the same commit by
`.github/workflows/fangame-player.yml`, with Ropeaway's patches in `player-patches/` applied, and published as a
release asset. `player.properties` names the port's commit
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
`POKEDAISY_PC_LEAN` by the desktop's rule, the desktop's asks file (`POKEDAISY_PC_CMD`, `asks.txt` there), and
none of its pad feed, restart or save folder (the save-folder preload already answers `System.data_directory`). The
app side reads those files on a timer; the player runs in its own process, so nothing else is shared.
`linux/test_companion_android.rb` (ctest `companion-android`) runs the script with this environment in a mock game,
without the asks file: then it never resizes the screen.

ZOOM and WIDE VIEW are the desktop's own (`apply_zoom` in the script: the map only, a message, a menu or a battle at
the game's own size, ZOOM OFF when a game's events keep taking it off). `FanZoom` keeps the player's zoom step and
WIDE VIEW for each game and writes them to the asks file (`zoom=`, and `shape=` with the game's room on the screen for
WIDE VIEW); a controller's L2 / R2 (keys or trigger axes), the touch set's zoom buttons (`KEYCODE_ZOOM_OUT` / `_IN`,
put in a game's set once) and the menu's View section change it. `linux/test_companion_android_zoom.rb` (ctest
`companion-android-zoom`, and `-ruby18` with the Ruby 1.8 preload) feeds the script that file, made from
`FanZoom.java`'s own format string. mkxp-z fits its picture box (the game's shape, centred in the window) only when the
window changes size, and on Android the window is the game's surface, which `Graphics.resize_screen` never resizes
(`SDL_SetWindowSize` does nothing to a full-screen Android window, and `resize_window` neither): a game made wider kept
the box of its first size, the 4:3 middle of the screen. `assets/patches/android_screen.rb` has `resize_screen` set
`Graphics.fixed_aspect_ratio` again, to the value it has, after the resize: its setter runs the same fit
(`recalculateScreenSize`, and the touch and mouse mapping with it), so the picture follows every new size, the
companion's WIDE VIEW and zoom steps and a game's own resize. `linux/test_fangame_android_screen.rb` and the zoom test
model that box.

The app also lays the game out by the desktop's views (`app/.../fangame/FanLayout.kt`): after `attach`, MainActivity
hands the companion a `GameCompanion.GameArea`, and the companion moves the player's surface there (between the wings,
or the whole screen) and draws the wings in the room beside it, under the touch buttons. SDL hears the new size and
the player draws its picture inside it; the touch buttons' mouse mode is told where the game starts.

## Ruby 1.8 games

Older Essentials games (v15 to v18: Awakening, Bushido, Empire, GS Vitro, Insurgence, Opalo, Realidea, Africanvs) were
written for Ruby 1.8: on Windows they ship a mkxp-z built with Ruby 1.8.7, or the RPG Maker XP player itself (Ruby
1.8.1). This player is Ruby 3.1, so `GameAnalyzer.ruby18Player` picks them out by the desktop's rule
(`pc_ruby18_player` in `linux/pc_game.c`: a big player exe with "1.8.7" in it, or no player beside `RGSS10xE.dll` but
the RPG Maker one) and `MainActivity` adds `assets/patches/ruby18.rb` to their preloads. It compiles every section of
`$RGSS_SCRIPTS` itself, mending what Ruby 3.1 refuses (a byte escape in a regexp, `when x:`, `f (a, b)`, `next`
outside a block, `retry` outside a rescue, a file's `read(1)[0]` byte) and leaves a one-line call to the compiled code
in its place; a game that loads its scripts from a folder (Bushido) goes through the same mending. It also brings
back what 1.8 had (`Object#type`, `Array#nitems`, `Hash#index`, `Thread.critical`, `File.exists?`, a folder opened as
a file failing with EACCES, disposing a Plane that was never made, `nil.id`, `String#getbyte` kept a byte where a
game aliases it to `[]`). A `proc` whose body returns is run as a lambda, as 1.8's `proc` was one, and StringInput's
`@string[@pos]` (the in-memory file the dex data is read from) reads a byte.

Just before the game's Main section the preload also does what the games' own 1.8.7 player did there: it reads the
compatibility script that player carries (from the game's own exe, never copied into this repo) and runs it, with
`Graphics.snap_to_bitmap` given back to the player (the games replace it with a Windows DLL call). Older Essentials
saves in Windows' Saved Games folder or beside the game; when the game's folder can't be written, `RTP.getSaveFolder`
answers with the game's folder in the app (a save in the game's folder is copied over first, never over one that is
there), and `ENV["TEMP"]` is set, which Windows always had. `linux/test_fangame_ruby18.rb` (ctest `fangame-ruby18`)
checks all of this, and `companion-android-ruby18` runs the companion with it.

## A game's last error

When the game's scripts end in an error nothing caught, the desktop's mkxp-z shows it in a message box; on Android that
box doesn't always show, so the game could just close, and when it does it has no backtrace.
`assets/patches/fan_error.rb`, the first preload (so its `at_exit` runs last, and is made before older Essentials
replaces `Kernel#at_exit` with a list of its own that never runs), reads the error from `$!` as the game ends, writes
its class, message and backtrace (sections named from `$RGSS_SCRIPTS`) to `<game>-error.log` beside the game's saves
(the path comes from `fan_error_env.rb`, written by `MainActivity`), and calls the bridge's `fan_error`.
`ScriptErrorScreen` shows the text over the game and the call returns once `A`, a tap or Back closes it; the game then
ends as before and the player closes. A quit (`exit`, the app's Quit, mkxp-z's reset) shows nothing. The patch uses only
plain indexing on arrays: the games replace core methods (GS Vitro's `Array#first` takes no count), and a failure there
would hide the error again. `linux/test_fangame_fan_error.rb` (ctest `fangame-fan-error`) checks it.

Many Essentials games catch that error themselves: Main's `pbCriticalCode { mainFunctionDebug }` (always in GS Vitro,
Rejuvenation, Indigo and Itinerant; only with `$DEBUG` in the others) rescues it and `pbPrintException` writes the
game's `errorlog.txt` and prints it. On a PC the print is the game's message box, then the game closes, or Reborn and
Rejuvenation sit on the last picture until F12. On Android the box shows too, then GS Vitro just closed and Rejuvenation
froze on that picture, with no screen or log of ours. So `fan_error.rb` also prepends a
`pbCriticalCode` to `Object`: the game's own (a top-level method, so Object's) comes after it through `super`. Only
for the call from `mainFunction` it wraps the game's block to see the error leave it, lets the game's handler run as
before, then shows the same screen and log and ends the game (`SystemExit`, which the `at_exit` above leaves quiet).
Its frames are taken out of the error's backtrace before the game's handler prints it, so the game's box reads as it
always did. A `pbCriticalCode` anywhere else (the debug editors), F12's `Reset` and a
game that ends well go on as before; the same test checks those with a game that catches its own error.

## Ropeaway's patches to the player

`player-patches/*.patch` are applied to the port, in name order, before it is built (paths from the port's root,
`git apply`). The release's tag ends in a hash of them, and the zip carries them in `patches/`.

- `0001-encoding-utf8-first-and-checked-iconv.patch`: mkxp-z runs every `mkxp.json`, the game's title and Ruby's
  `String#to_utf8` through uchardet and iconv. uchardet 0.0.8 reads short UTF-8 text with an accent ("Pokémon ...")
  as `MAC-CENTRALEUROPE`, GNU libiconv has no charset by that name, and mkxp-z called `iconv()` on the failed
  `iconv_open` handle: the player died with SIGSEGV before any script ran. Now text that is valid UTF-8 is kept as it
  is, a failed `iconv_open` or conversion falls back to Windows-1252, and failing that, stray bytes become `?`. It
  never throws, and what it returns is always UTF-8.

## Updating the port

1. Copy the new commit's `app/src/main/{java,res,assets}` over `src/main/`, keeping this module's manifest.
2. Set `port.commit` in `player.properties`, check that every patch in `player-patches/` still applies (drop one the
   port now has), and run the "Fan-game player libraries" workflow by hand.
3. Put the url and sha256 from the run's summary into `player.properties`.

## Not yet

- The game's own saves go to the app's storage (`AppPaths.saves`), not beside the game as on Windows.
- A game whose `Game.ini` is broken gets a repaired one written into its folder (`GameAnalyzer.ensureIni`, the old one
  kept as `Game.ini.orig`).
- The file manager's "share log" link needs the port's documents provider, which isn't registered here.

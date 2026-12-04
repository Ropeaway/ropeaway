---
title: Steam, Playnite and other launchers
summary: Start your games in PokeDaisy on Windows and Linux from Steam, a Steam Deck, Playnite, LaunchBox, the Xbox app or Winhanced, full screen and straight into the game.
section: start
order: 93
keywords: [steam, big picture, steam deck, deck, game mode, steamos, non-steam game, add a non-steam game, launch options, steam rom manager, srm, playnite, launchbox, big box, xbox app, xbox full screen experience, full screen experience, fse, rog xbox ally, my library, winhanced, frontend, launcher, command line, arguments, --fullscreen, --windowed, --docked, --handheld, --data, steamgriddb, grid, capsule, artwork, emulator, custom emulator]
---

Rather browse every game you own in one place, like Steam's Big Picture or Playnite? Any launcher that can start a
program with a game's file can start a game in PokeDaisy on Windows and Linux. The game opens straight away, skipping
the game list, and when you close it PokeDaisy closes too, so you land back in your launcher.

## What to give a launcher

The program is `PokeDaisy.exe` on Windows and `PokeDaisy` on Linux. After it, put the game's file in double quotes:
`PokeDaisy.exe --fullscreen "D:\Games\GBA\My Game.gba"`.

| Option | What it does |
| --- | --- |
| the game's file | Starts that game: a `.gba`, `.gbc`, `.gb` or `.nds` file, zipped ones too, or a PC fan game's folder. Leave it out for the game list. |
| `--fullscreen` or `-f` | Starts full screen this time. Your `FULLSCREEN` choice stays as it is. |
| `--windowed` or `-w` | Starts in a window this time. |
| `--docked` | Plays this run `DOCKED`, as on a TV with a controller, whatever `SETTINGS` says. See [Docked](windows.md#docked-playing-on-a-tv-or-monitor). |
| `--handheld` | Plays this run as a handheld, whatever `SETTINGS` says. |
| `--data FOLDER` | Uses another data folder than the one beside the program. |
| `--help` | Lists these. |

Started from Steam's Big Picture or a Steam Deck's Game Mode, PokeDaisy goes full screen by itself, so you don't need
`--fullscreen` there. An option PokeDaisy doesn't know is left alone and noted in `pokedaisy.log`.

Your saves, states and settings are the same wherever you start a game from: PokeDaisy keeps them in its data folder
and finds a game's save by its file name, as usual (see [Saves, backups and save states](saves.md)).

## Steam and Big Picture

The quickest way is from PokeDaisy itself. Close Steam, then in the game list press `X` or right click on a game for its options
and pick `ADD TO STEAM`, or pick `SETTINGS` > `LIBRARY` > `ADD ALL TO STEAM` for every game in the list. Each game
gets its own entry in your Steam library, tagged `PokeDaisy`, that starts straight into it. Its tall box art becomes
its cover and its icon. With a SteamGridDB key (`SETTINGS` > `LIBRARY` > `STEAMGRIDDB KEY`), the wide banner, the
background picture and the logo come from SteamGridDB too, while you carry on. Art you set in Steam yourself is never
replaced, and a game already in Steam is left as it is. Before it changes anything, PokeDaisy keeps a copy of Steam's
list beside it, as `shortcuts.vdf.pokedaisy-backup`.

To add one by hand instead:

1. In Steam, pick `Games` > `Add a Non-Steam Game to My Library`, then `Browse` and find `PokeDaisy.exe`. Tick it and
   pick `Add Selected Programs`.
2. Right-click PokeDaisy in your library and pick `Properties`. Give it your game's name.
3. In `LAUNCH OPTIONS`, put the game's file in double quotes: `"D:\Games\GBA\My Game.gba"`. Leave it empty for the game
   list.

Add PokeDaisy once for each game you want in your library this way. To give it its art, right-click it and pick `Manage` >
`Set custom artwork`; your box art folder (see [Your game list](windows.md#your-game-list)) has a tall picture for each game already.
For a whole folder of games at once, use Steam ROM Manager (below).

In Big Picture, the game opens full screen and the controller works as in Steam's own games. Steam keeps the Steam
button for itself, so put PokeDaisy's hotkeys on other buttons (see [Button layout and hotkeys](windows.md#button-layout-and-hotkeys)).

## Steam ROM Manager

Steam ROM Manager adds a whole folder of games to Steam at once, art and all. Add a parser with these values:

| Field | Value |
| --- | --- |
| Parser type | `Glob` |
| Steam category | `PokeDaisy` (or whatever you like) |
| Executable | `PokeDaisy.exe` (`PokeDaisy` on Linux) |
| Command line arguments | `--fullscreen "${filePath}"` |
| ROMs directory | your game folder, for example `D:\Games\GBA` |
| User's glob | `${title}@(.gba\|.GBA\|.gbc\|.GBC\|.gb\|.GB\|.nds\|.NDS\|.zip\|.ZIP)` |
| Local images (portrait) | `${romDir}/boxart/${title}.@(png\|PNG\|jpg\|JPG)` |

The last row uses the art PokeDaisy keeps beside your games (`BOX ART LOCATION`'s `BESIDE GAMES`): a game's tall
picture has its file's name, so Steam gets the same cover as PokeDaisy's list. Steam ROM Manager looks on SteamGridDB for
the rest. Close Steam before you save its changes.

## Steam Deck

PokeDaisy's Linux zip runs on a Steam Deck:

1. In Desktop Mode, unzip `PokeDaisy-linux-x86_64.zip` into a folder of its own, say `~/Applications/PokeDaisy`.
2. In Steam, add `PokeDaisy` from that folder as a non-Steam game (set the file picker to show all files), as above.
3. In its `Properties`, `START IN` must be that folder: on Linux, PokeDaisy keeps its data where it starts. Put a game's
   file in `LAUNCH OPTIONS` to start straight into it.

Or, still in Desktop Mode, quit Steam (Steam's menu, `Exit`), start PokeDaisy from its folder and use `ADD TO STEAM` or
`ADD ALL TO STEAM` as above: every game gets its own entry, ready for Game Mode.

Back in Game Mode, the game opens full screen at the Deck's 1280 x 800, with the Deck's controls as an Xbox pad. Pick
the `Gamepad` layout in Steam's controller settings if a button does something odd. The Linux zip plays DS games too,
as the Windows one does, and the Deck's touch screen works on the companion and on a DS game's touch screen.

## Playnite

Add PokeDaisy as an emulator once, and Playnite can bring in every game in your folders:

1. Pick `Library` > `Configure Emulators`, then `Add emulator`. Name it `PokeDaisy` and set `Installation Folder` to
   the folder with `PokeDaisy.exe`.
2. Add a custom profile with these values:

| Field | Value |
| --- | --- |
| Executable | `{EmulatorDir}\PokeDaisy.exe` |
| Arguments | `--fullscreen "{ImagePath}"` |
| Working Directory | `{EmulatorDir}` |
| Supported file types | `gba,gbc,gb,nds,zip` |
| Platforms | Nintendo Game Boy Advance, Nintendo Game Boy Color, Nintendo Game Boy, Nintendo DS |

3. Pick `Library` > `Import Emulated Games`, choose PokeDaisy and your game folder, and import.

Playnite's own `Fullscreen Mode` works with it as well. For covers, Playnite's SteamGridDB add on finds most of them.

## LaunchBox and Big Box

1. Pick `Tools` > `Manage` > `Emulators`, then `Add`. Name it `PokeDaisy` and set `Application Path` to
   `PokeDaisy.exe`.
2. In `Default Command-Line Parameters`, put `--fullscreen`. Leave `Don't use quotes` off: LaunchBox adds the game's
   file after it, in quotes.
3. In `Associated Platforms`, tick Nintendo Game Boy Advance, Nintendo Game Boy Color, Nintendo Game Boy and Nintendo
   DS, and make PokeDaisy the default for each.

Games you import for those platforms then start in PokeDaisy, from LaunchBox and from Big Box.

## The Xbox app and its full screen experience

On a Windows handheld that starts in the Xbox full screen experience, games you add to the Xbox app show up there.
Where your Xbox app has a `+` at the top of `My Library`:

1. Pick `+` and browse to `PokeDaisy.exe`.
2. Edit the new entry: give it your game's name, put the game's file in double quotes in its launch arguments, and pick
   its art.

With no launch arguments it opens the game list instead, which is handy as one entry for everything.

## Winhanced

Winhanced's emulator library doesn't list PokeDaisy yet. Add `PokeDaisy.exe` to its apps to open the game list from
there, or add your games to Steam (above) and start them from Winhanced's Steam library.

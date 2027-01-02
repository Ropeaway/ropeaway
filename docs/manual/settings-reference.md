---
title: Every setting
summary: A reference of every setting on the top screen's Settings and the companion's SETTINGS tab, with its choices, its default and where to read more.
section: help
order: 2
keywords: [options, preferences, configuration, config, defaults, menu, reference, list]
---

Ropeaway has two settings screens. **Settings** on the top screen opens from the library (`SETTINGS`, beside your games) and has everything, including the things that need a keyboard or a file picker. **SETTINGS** on the companion is the gear tab on the bottom screen, there while you play; changes made there show on the game straight away.

The tools (`PATCH A ROM`, `LINK PLAY`, `SAVE EDITOR`, `TRADE SAVES`, `COLLECTION`) aren't settings: they're under the library's `TOOLS`, beside `SETTINGS` (see [Games, tools and settings](library.md#games-tools-and-settings)).

Many rows are on both. They're the same setting, so changing it on one screen changes it on the other. The tables below list each screen's rows in the order the app shows them, with the default in **bold**. A row with an arrow at its right end opens a page of its own; the others flip, or open a short list to pick from. On a wide enough screen both lists have their groups as tabs down the left side: tap one to jump to that group, and the tab of the group you're in stays lit, following the cursor as you move through the list.

A screen row shows only for the games it works in: a game's own `SETTINGS` leaves out the rows that do nothing for that game, and the top screen's Settings leaves out the DS and 3DS rows until your library has such a game. See [Rows only where they work](screen.md#rows-only-where-they-work).

In Ropeaway's looks (`STICKER`, `HANDHELD`, `NIGHT TRAIL`) the top screen's Settings has two panes, as on Windows: the groups down the left and the picked group's settings on the right, with their values. `L` and `R` jump a group. On a phone the groups sit in a row above the settings. Its pick-lists open in the same look, and so do the pages `SHADERS`, `FIELD HUD`, `QUICK MENU`, `OVERLAY`, `ROMS FOLDER`, `GAME SAVES`, `SAVE BACKUPS`, `HIDDEN GAMES`, `COVER ART`, `ScreenScraper`, `RetroAchievements`, `CHEATS` (its `ADD CODE` is a card too), `LICENSES` (each license in the left pane, its text on the right) and `TOUCH CONTROLS` (its live preview in a card beside the settings, above them on a phone). Signing in and pasting a key happen on a small card with the boxes to type in, and a slider such as `GAME VOLUME` opens as a rope you drag, or move with `-`, `+` and the D-pad. On those pages a folder's path shows under its row, with `Change folder`, `Use default` and `Copy path` beside it. Questions such as "Remove all overlays?" ask on a small card with `Cancel` picked first.

![Settings in the STICKER look: the groups on the left, FF / speed's settings on the right](shots/rope-settings.png)

> [!TIP]
> The top screen's Settings has a search box (`Search` in the bar, in the looks). Type what you're after, even in other emulators' words ("rebind", "box art", "turbo"), and the matching rows show.

## Top screen Settings

### FF and speed

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `FF SPEED` | `INFINITE`, 1.5x, **2x**, 3x, 4x, 5x, 6x, 8x, 10x | How fast fast-forward runs. `INFINITE` means as fast as the device can go. On Windows and Linux also 1.75x, with `MAX` for `INFINITE`. | [Fast-forward](fast-forward.md) |
| `REWIND` | `ON`, **`OFF`** | Keeps the last 20 seconds or so, so the `REWIND HOLD` hotkey can play them backwards. Never touches your save file. | [Fast-forward](fast-forward.md) |
| `SPEED OPTIONS` | a page | `FF MODE` and `FF MUSIC`; see the next table. | [Fast-forward](fast-forward.md) |

The `SPEED OPTIONS` page:

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `FF MODE` | **`SMART`**, `NORMAL` | `SMART` drops to normal speed in menus, on the region map and while a battle waits for your command, and keeps the rest of a battle fast. `NORMAL` is fast everywhere. | [Fast-forward](fast-forward.md) |
| `FF MUSIC` | **`STEADY`**, `SPED-UP`, `OFF` | What you hear while fast-forwarding: the song at its normal tempo, the game's audio sped up, or silence. | [Fast-forward](fast-forward.md) |
| `SLOW SPEED` | `0.75x`, **`0.5x`**, `0.25x` | How slow `SLOWMO HOLD`, `SLOW TOGGLE` and the quick menu's `SLOW` play. | [Fast-forward](fast-forward.md#slow-motion) |

### Sound

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `GAME VOLUME` | a slider, **`100%`** down to `0%` | How loud the game is. `100%` is your device's own volume; the rest are quieter than that. Drag it, tap along it, or use left and right on the D-pad. Covers the game's music and sounds, `FF MUSIC` and the companion's click. | [Fast-forward](fast-forward.md#game-volume-and-mute-sound) |
| `MUTE GAME` | `ON`, **`OFF`** | No game sound at all, keeping your `GAME VOLUME` for when you turn it back on. The `MUTE` hotkey flips it too. | [Fast-forward](fast-forward.md#game-volume-and-mute-sound) |
| `AUDIO EFFECTS` | `ON`, **`OFF`** | Lets equalizer apps like JamesDSP change the game's sound, with a little delay. Works from the next game start. | [Fast-forward](fast-forward.md#game-volume-and-mute-sound) |

### Screen

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `ASPECT` | **`AUTO`**, `ORIGINAL`, `STRETCH`, `EXPAND` | The GBA's 3:2, stretched to fill the screen, or more of the map drawn past the game's edges. Opens a preview to pick from. `AUTO` picks by the game and the screen; `FOLLOW AUTO AGAIN` gives a pick back to it. | [Screen](screen.md) |
| `AUTO ZOOM IN` | **`ON`**, `OFF` | Only with `ASPECT` on `EXPAND`: conversations and signs ease the zoom back in. Battles and the game's menu screens always do. | [Screen](screen.md) |
| `MENU ON THE SIDE` | **`ON`**, `OFF` | Only with `ASPECT` on `EXPAND`, in GBA games: zoomed out, the game's START menu sits at the right edge of the screen, bigger, instead of in the middle. With `AUTO ZOOM IN` off, every box the game draws over the map moves to the edges, twice as big, the text box along the bottom, even with this off. | [Screen](screen.md) |
| `LOOK AROUND` | **`ON`**, `OFF` | Only with `ASPECT` on `EXPAND`: the right stick moves the view. | [Screen](screen.md) |
| `DS RESOLUTION` | **`ORIGINAL`**, `2x` to `8x` | The DS games' 3D drawn sharper by your device's graphics chip. `N/A` on a device that can't. | [Screen](screen.md#ds-resolution-sharper-3d) |
| `DS CPU BOOST` | `OFF`, **`ON`** | The DS's processor twice as fast, so the games' own slow frames go. | [Screen](screen.md#ds-cpu-boost-fewer-slowdowns) |
| `DS LAYOUT` | **`AUTO`**, `ONE SCREEN`, `SIDE BY SIDE`, `LARGE + SMALL`, `PICTURE IN PICTURE`, `STACKED`, `TOUCH IN WING`, `WINGS`, `TOUCH PIECES` | Only on a device with one screen (or with `SINGLE SCREEN` on): where a DS game's two screens go when you hold it sideways, and in `TOUCH IN WING` and `WINGS` your party and trainer beside the game. Opens a list with a picture of each. | [Devices](devices.md#ds-layout-two-screens-on-one) |
| `TOUCH GROWS` | **`OVER THE GAME`**, `BESIDE THE GAME` | Only with `DS LAYOUT` on `TOUCH IN WING`: whether a tap on the touch screen in the wing floats it in over the game or shrinks the game a little to make room for it beside it. | [Devices](devices.md#ds-layout-two-screens-on-one) |
| `MENU AT THE EDGE` | **`ON`**, `OFF` | On the `DS` page of `BY CONSOLE`, with `DS LAYOUT` on `ONE SCREEN`: keeps a slim column of the game's own menu buttons at the right edge while you walk. | [Devices](devices.md#ds-layout-two-screens-on-one) |
| `BATTLE BUTTON LOOK` | `GAME ART`, **`REDRAWN`**, `LOW ROW` | On the `3DS` page of `BY CONSOLE`: how the battle buttons of Sun, Moon, Ultra Sun and Ultra Moon look when `3DS LAYOUT` is `ONE SCREEN` or `WINGS`. | [3DS games on Android](n3ds-android.md#3ds-layout) |
| `DS WING SIDE` | `TOUCH LEFT`, **`TOUCH RIGHT`** | With `DS LAYOUT` on `TOUCH IN WING`, `WINGS` or `TOUCH PIECES`: which wing holds the touch screen (in `WINGS`, the party goes in the other one). | [Devices](devices.md#ds-layout-two-screens-on-one) |
| `DOCKED` | **`AUTO`**, `ON`, `OFF` | For playing on a TV or monitor with a controller. `AUTO` docks when the game is on a TV (plugged in, through a dock or cast to) and a controller is connected, and says which it picked. | [Devices](devices.md#docked-playing-on-a-tv-with-a-controller) |
| `UI SIZE ON TV` | `SMALL`, `MEDIUM`, **`LARGE`** | Unless `DOCKED` is `OFF`: how big the wings, HUD and side panel are while docked. | [Devices](devices.md#docked-playing-on-a-tv-with-a-controller) |
| `DS LAYOUT ON TV` | as `DS LAYOUT`, starting on **`AUTO`** (`WINGS`) | Unless `DOCKED` is `OFF`: where a DS game's two screens go on a TV. | [Devices](devices.md#docked-playing-on-a-tv-with-a-controller) |
| `3DS LAYOUT ON TV` | as `3DS LAYOUT`, starting on **`AUTO`** (`ONE SCREEN`) | Unless `DOCKED` is `OFF`: where a 3DS game's two screens go on a TV. | [Devices](devices.md#docked-playing-on-a-tv-with-a-controller) |
| `OVERWORLD` | **`AUTO`**, `GAME ONLY`, `SINGLE SCREEN WITH DETAILS`, `WINGS`, `BOTH SCREENS` | What shows while you walk, out of a battle: the game alone, the details in its corners, or the game at a whole size with the details in wings beside it. `BOTH SCREENS` only for DS games. `AUTO` picks by the game and the screen. Kept per console under `BY CONSOLE`. | [Devices](devices.md#the-overworld) |
| `DETAILS` | a page | Under `OVERWORLD`: `OVERWORLD DETAILS`, each detail `OFF` or the wing it's on (`KEPT` once you move it), and `BALANCE ALL AUTOMATICALLY`. | [Devices](devices.md#the-overworld) |
| `BATTLE` | **`AUTO`**, `BATTLE WINGS`, `FULL SCREEN CARDS`, `SAME AS OVERWORLD` | What shows in a battle: the battle's details in wings beside the game, four cards over the full screen game, or the same as on the field. `AUTO` picks by the game and the screen. A tap steps to the next one here. Kept per console under `BY CONSOLE`. | [Devices](devices.md#battles) |
| `AUTO LAYOUT` | `PHONE SIDEWAYS`, `TABLET SIDEWAYS`, `UPRIGHT`, `TWO SCREENS`, `TV` | Only while `BATTLE` or `COMPANION OPENS AS` follows `AUTO`: the kind of screen `AUTO` picks for. It can't be changed. | [Devices](devices.md#auto-layout) |
| `HUD` | **`ON`**, `OFF` (a page) | Your party, a minimap, your Poké Balls and `BAG` / `WILD` buttons on the game while you walk around, with `LAYOUT`, `LOOK`, `SIZE` and which parts show. | [HUD](hud.md) |
| `BATTLE BUTTONS` | **`ON`**, `OFF` | Only on a device with one screen (or with `SINGLE SCREEN` on), and on Windows and Linux: `FIGHT`, `POKéMON` and `RUN` at the top right, beside the battle. | [Battle](battle.md) |
| `DISPLAY OPTIONS` | a page | `STATUS BAR`, `SHADERS`, `OVERLAY`, `LIGHT COMPANION` and, on a phone, `COMPANION`; see the next table. | [Screen](screen.md) |
| `BY CONSOLE` | `ALL GAMES`, `GAME BOY ADVANCE`, `GAME BOY AND COLOR`, `DS`, `3DS` (Windows: and `PC FAN GAMES`) | A page per kind of game with its companion layout (`COMPANION OPENS AS`, `OVERWORLD`, `BATTLE`) and the rows only it has: `DS LAYOUT`, `DS RESOLUTION`, `TOUCH GROWS`, `3DS LAYOUT`, `BATTLE BUTTON LOOK`, `3DS RESOLUTION` (Windows). A console's own choice wins over `ALL GAMES`; `FOLLOW GLOBAL AGAIN` lets go of it. | [Devices](devices.md#a-view-per-console-or-per-game) |
| `COMPANION OPENS AS` | **`AUTO`**, `SIDE PANEL, RIGHT`, `SIDE PANEL, LEFT`, `OVERLAY`, `FULL SCREEN` | Only on a device with one screen (or with `SINGLE SCREEN` on), held sideways: where the companion goes when you open it, picked from small pictures. A panel beside the game (which moves aside and shrinks), a window over the dimmed game, or the whole screen. `AUTO` picks a side panel, or `OVERLAY` for a game the companion can't read. Kept per console under `BY CONSOLE`. | [Devices](devices.md#how-the-companion-opens) |
| `PANEL LOOK` | **`SOLID`**, `GLASS` | With `COMPANION OPENS AS` on a side panel: `GLASS` makes the panel see-through over the game, which keeps its place. | [Devices](devices.md#how-the-companion-opens) |
| `WING ROOM` | `GAME FIRST`, `BALANCED`, `WINGS FIRST`, **`AUTO`** | With `BATTLE` on `BATTLE WINGS` or `OVERWORLD` on `WINGS`, or a DS game's `DS LAYOUT` on `WINGS` or `TOUCH PIECES`: how wide the wings are against how big the game is. | [Devices](devices.md) |
| `FOLD LAYOUT` | **`ON`**, `OFF` | Only on a folding phone: half open, the game goes on one side of the fold and the companion on the other. | [Devices](devices.md#folding-phones) |
| `COMPANION BUTTON` | **`ON`**, `OFF` | On one screen held sideways: the small button at the bottom of the screen's right edge that opens the companion. Off, `BACK` and the HUD's `COMPANION` button still do. | [Devices](devices.md) |
| `SWAP SCREENS` | `ON`, **`OFF`** | Only on a device with two screens: the game on the second screen and the companion on the main one. With a TV as the second screen it starts `ON`: the game on the TV. | [Devices](devices.md) |
| `SINGLE SCREEN` | `ON`, **`OFF`** | Only on a device with two screens: play on one, the second screen free for other apps and the companion as a window over the game. | [Devices](devices.md#single-screen) |
| `THEME` | **`STICKER`**, `HANDHELD`, `NIGHT TRAIL` | Colours of the app and the companion, on both screens. | [Screen](screen.md#theme) |
| `CUSTOMIZE` | a page | A walk through the look one question a page, ending in `ALL SET` with `KEEP IT` and `UNDO ALL`. | [Screen](screen.md#customize) |
| `MY LOOK` | a page | Your own pictures behind Home and the companion, and themes of your own. | [Screen](screen.md#my-look) |
| `DARK MODE` | **`OFF`**, `ON`, `AUTO` | Dark windows on both screens. `AUTO` follows the device. | [Screen](screen.md) |
| `SHELF LOOK` | **`COVERS`**, `CARTRIDGES` | How Home's shelves show your games: box art, or each game as its console's cartridge on a plank. | [Screen](screen.md#shelf-look) |
| `MENU SCALE` | `90%`, **`100%`**, `110%` to `150%` | How big the home screen, menus and settings are drawn. Pick a bigger number if the text feels small. | [Screen](screen.md#menu-scale) |
| `FONT TYPE` | **`PIXEL`**, `CLEAN` | The companion's letters. `CLEAN` is a smooth font that's easier to read. | [Screen](screen.md#font-type) |
| `FPS / CPU` | `ON`, **`OFF`** | Frames per second and the app's CPU use in the game's corner. Tap it for more. | [Screen](screen.md) |

The `DISPLAY OPTIONS` page:

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `STATUS BAR` | **`OFF`**, `GAME`, `COMPANION` | A strip with the game, location, money, clock and battery, over the game or over the companion's tabs. | [Screen](screen.md) |
| `SHADERS` | a page (shows the current filter) | `FILTER`, `GRID`, `SMOOTHING`, `COLORS`, `UNLIT SCREEN` and `ON COMPANION`; see the next table. | [Screen](screen.md) |
| `OVERLAY` | **`NONE`**, `STICKER`, `BEZEL`, your imports (a page) | A frame around the game. Import your own RetroArch overlays here with `IMPORT FILE`. | [Screen](screen.md) |
| `LIGHT COMPANION` | **`AUTO`**, `ON`, `OFF` | For slow devices: the companion redraws less and without animations, so your buttons don't reach the game late. `AUTO` turns it on where it's needed. | [Screen](screen.md#light-companion-for-slow-devices) |
| `COMPANION` | `AT BOTTOM`, **`UNDER GAME`** | Only on a device with one screen: where the companion sits when you hold it upright. With `EXPAND`, `UNDER GAME` gives the touch controls their own strip at the bottom, and it's greyed out without touch controls. | [Devices](devices.md) |

The `SHADERS` page:

| Setting | Choices | What it does |
| --- | --- | --- |
| `FILTER` | **`NONE`**, `LCD`, `LCD PAPER`, `SCANLINES`, `CRT` | The screen effect over the game. Each tap steps to the next one. |
| `GRID` | `SOFT`, **`MEDIUM`**, `STRONG` | How strong the grid is for `LCD` and `LCD PAPER`. Greyed out for the others. |
| `SMOOTHING` | **`OFF`**, `xBRZ`, `xBR`, `SCALEFX` | Smooths the pixel art's edges on the game (never the companion). Shows `N/A` on devices that can't run it. |
| `COLORS` | **`ORIGINAL`**, `HANDHELD`, `OLED`, `BACKLIT`, `VBA` | The game's colours as it sends them, as the GBA's own screen showed them, toned down for an OLED, as the backlit GBA SP showed them, or as the old PC emulators did. Works with any filter. |
| `UNLIT SCREEN` | `ON`, **`OFF`** | The first GBA's screen with no light behind it: white shows the screen's grey green backing, and dark pixels cast a soft shadow. Works with any filter. |
| `ON COMPANION` | **`ON`**, `OFF` | `FILTER` and `COLORS` `HANDHELD` on the companion and the status bar too (Android 13 and newer). |

### Library

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `RESUME GAMES` | **`ON`**, `OFF` | On, a game opens right where you left it. Off, it starts at the title screen and loads your save. | [Saves](saves.md) |
| `GAME NAMES` | **`GAME TITLE`**, `FILE NAME` | How the library names your games. A name you gave a game with `RENAME` stays. | [Library](library.md#game-names) |
| `SUPPORTED ONLY` | `ON`, **`OFF`** | Leaves games the companion can't read out of the library. Your files stay where they are. | [Library](library.md) |
| `SYSTEMS ON HOME` | **`ALL`**, or how many are on (a page) | Which systems' games Home lists. Turn one off and its games leave Home, on every tab and in search. On Windows and Linux it has the consoles and PC fan games. | [Library](library.md#pick-which-systems-show) |
| `DUAL-SCREEN LAUNCHER` | **`ON`**, `OFF` | With two screens, the library shows the game list on one and the selected game's media on the other. Off, the plain library. | [Library](library.md#the-dual-screen-launcher) |
| `COVER ART` | `ON` once a key is saved, else **`OFF`** (a page) | Your own free keys for RetroAchievements box art and SteamGridDB icons (`GET KEY` opens the page to make one). `REPLACE ALL` fetches every cover again. | [Library](library.md) |
| `FOLDERS` | a page | A page for each: `ROMS FOLDERS`, your linked ROMs folders (`ADD FOLDER`, `RESCAN`, `REMOVE`); `GAME SAVES`, where new saves go (`SAVES GO`: **`BESIDE THE GAME`** or `SAVES FOLDER`) and the saves folder (`CHANGE FOLDER`, `USE DEFAULT`); `ALSO LOOK IN`, other emulators' save folders; `SAVE BACKUPS`, the backup taken each time a game starts (`BACKUPS` on or off, `KEEP PER GAME`, and a folder for all of them); `SYNC FOLDER`, a folder another app syncs between your devices, where each game's save goes when it closes and is offered from when it's newer (`CHOOSE FOLDER` or `OFF`); `SAVE STATES`, where save states are kept. | [Library](library.md), [Saves](saves.md) |
| `HIDDEN GAMES` | **`NONE`**, or how many | Games you hid from the library with `HIDE`. Tap one to `SHOW` it again, or `SHOW ALL`. On Windows and Linux it is under `LIBRARY` and lists hidden folders too. | [Library](library.md) |
| `CHEATS` | `ON`, **`OFF`** (a page) | The master switch for cheat codes, and each game's codes: `ADD CODE`, `IMPORT FILE`, `REMOVE` (with `REMOVE ALL`). | [Cheats](cheats.md) |

### Online

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `RetroAchievements` | your user name, or **`OFF`** (tagged `BETA`) | Sign in to earn achievements (softcore). Signed in means on; `SIGN OUT` turns it off. | [Achievements](achievements.md) |

### Controls

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `GAME BUTTONS` | a page | Which button presses A, B, L, R, `START`, `SELECT`, `TURBO A` and `TURBO B` in every game, the DS games' `X` and `Y`, and the GBA and Game Boy games' `START 2`, `SELECT 2` and `TO COMPANION`. Press the button you want on each row. | [Controls](controls.md) |
| `HOTKEYS` | **`ON`**, `OFF` (a page) | Shortcuts for save states, fast-forward, slow motion, rewind, `ZOOM`, muting the game, opening the companion and leaving the game. Each can be a combination of buttons, or cleared with `CLEAR`. Off, every button goes to the game. | [Controls](controls.md) |
| `RUMBLE` | `ON`, **`OFF`** | Your controller buzzes when a battle starts, harder for a shiny foe. | [Controls](controls.md#rumble) |
| `QUICK MENU` | a page | Its `STYLE` (**`RING`**, `GRID`), `OPEN` (**`PRESS`**, `HOLD`), `LABELS` (**`ON`**, `OFF`) and which actions it shows (all but `SLOW`, `SCREENSHOT`, `PARTY`, `BAG`, `MAP` and `GUIDE` to start with). Its button is the `QUICK MENU` hotkey. On Windows and Linux the actions are on an `ACTIONS` page. | [Controls](controls.md#the-quick-menu) |
| `TOUCH CONTROLS` | a page | The on-screen buttons: `SHOW` (**`AUTO`**, `ALWAYS`, `NEVER`), `LAYOUT` (**`SIDES`**, `CLASSIC`, `COMPACT`, `MIRRORED`, `RAISED`, `CUSTOM`), `EDIT LAYOUT`, `POSITION` (`TOP`, **`MIDDLE`**, `BOTTOM`), `COMPANION` (upright, one-screen devices), `SIZE`, `LOOK` (**`GLASS`**, `SOLID`, `OUTLINE`, `CONSOLE`), `COLORS` (**`DARK`** and eight more), `OPACITY`, `D-PAD`, `FADE WHEN IDLE`, `VIBRATION` (and its `STRENGTH` while it's on), the skins (`GBA SKIN`, `GAME BOY SKIN`, `IMPORT SKIN`, `DELETE SKIN`) and the extra buttons (`FF`, `QUICK MENU`, turbo, save and load state, `ZOOM`, `REWIND`, `X AND Y`). A preview shows the result. | [Controls](controls.md#touch-controls) |

### App

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `VERSION` | the version number | Tap to look for a newer version now. | [Install](install.md) |
| `RUN SETUP` | | Back to the library with the first-time setup open again (ROMs folder, saves folder, game buttons, cover art). | [Install](install.md) |
| `SETUP DOCTOR` | a page | Checks your setup in one go: game folders and file access, where saves go, free space, controllers, graphics, games the companion doesn't know yet, cover art and updates. Each row has a dot (green all right, amber worth a look, red a problem), and a row with a fix makes it when you pick it. `Copy report for Discord` puts it all on the clipboard to paste when you ask for help. | [Troubleshooting](troubleshooting.md#check-your-setup) |
| `REPORT A BUG` | a page | Gets a bug report ready: the version and device, the last game with its SHA-1, what `SETUP DOCTOR` found, the settings you set and your last 40 steps in the app. `Copy report`, `Copy and open a bug page` (Ropeaway's GitHub bug form) and `See the report`. `SETUP DOCTOR` has a `Report a bug` row too. | [Troubleshooting](troubleshooting.md#how-do-i-report-a-bug-or-ask-for-a-game) |
| `CRASH REPORTS` | `ON`, **`OFF`** | Sends a short report when the app crashes, only if you turn it on. Only in official builds. | [Troubleshooting](troubleshooting.md#what-does-ropeaway-send-over-the-internet) |
| `DATA PACKS` | **`ON`**, `OFF` | Downloads a small signed file of game data, so a new hack can work without an app update. It shows how many games the pack in use adds. Used from the next start. | [Data packs](data-packs.md) |
| `TIPS` | **`ON`**, `OFF` | Now and then, a card about a feature you haven't tried yet, shown in a game while you walk around. On Windows and Linux it's in the companion's `SETTINGS` too. | [The companion](companion.md#tips), [Windows and Linux](windows.md#tips) |
| `POWER PROFILE` | **`AUTO`**, `PLUGGED`, `BATTERY`, `DOCKED` | How much the app holds back to save power. `AUTO` picks `DOCKED` with a TV plugged in or cast to, `BATTERY` on battery (or with Android's battery saver on), else `PLUGGED`, and says which. In the companion's `SETTINGS` too. | [The companion](companion.md#power-profiles), [Windows and Linux](windows.md#power-profiles) |
| `EDIT PROFILES` | a page | Each profile's `FF LIMIT`, `DS RESOLUTION LIMIT`, `SHADERS` (`FULL` or `SIMPLE`: `SMOOTHING` off) and `REDRAW` (`FULL` or `HALF`), with `RESET TO DEFAULT`. | [The companion](companion.md#power-profiles) |
| `LICENSES` | a page | The credits: who Ropeaway gives credit to for what, what is Ropeaway's own work, its copyright and license (GNU GPL v3, with no warranty), where its source code is, PokeDaisy's attribution with its address, and the licenses of everything it includes. The line under the settings list gives the version. | |
| `LANGUAGE` | **`AUTO`**, `ENGLISH`, `日本語`, `FRANÇAIS`, `DEUTSCH`, `ITALIANO`, `ESPAÑOL`, `PORTUGUÊS (BR)`, `PORTUGUÊS (PT)`, `한국어` | The app's own text. `AUTO` follows the game's language in game and the device's in the library. Game names (Pokémon, moves, items) stay as the game has them. On Windows and Linux, without Japanese and Korean, and `AUTO` follows the computer's language in the library. | [Windows and Linux](windows.md#language) |
| `DISCORD` | | Opens PokeDaisy's Discord server, where you can get help, report a bug, share an idea or just chat. The `Discord` link under the list opens it too. | [Troubleshooting](troubleshooting.md#how-do-i-report-a-bug-or-ask-for-a-game) |
| `HELP` | a page | This manual, with a search box. It keeps a copy for reading offline. | [Welcome](welcome.md) |

## Companion SETTINGS

A setting that can't work in the game you're playing shows `N/A`, greyed out, with the reason on the line under it: `Only Emerald`, `This game has its own day and night`, `Its text code isn't found in the ROM` and so on. Windows and Linux show the same reasons in capitals.

The companion's list puts what you change while you play first: speed and `SOUND`, then `GAMEPLAY` (a group of its own), the screen and the companion itself, with the buttons and the app's language last. `CLOSE GAME` and `RESTART GAME` sit at the bottom of the list. Tabs you've taken off the tab bar are in the `MORE` tab, left of the gear.

### Game (for an unknown ROM)

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `PLAYS AS` | the game it's read as | Only for a ROM Ropeaway doesn't know but reads as one it does. Opens **WHICH GAME IS THIS?** to pick another. For a hack read through AUTO it says `AUTO` (party and bag found in the hack itself) and does nothing when tapped. | [Supported games](supported-games.md#which-game-is-this) |

### FF and speed

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `FF` | `ON`, **`OFF`** | Fast-forward on or off, like the `FF TOGGLE` hotkey. | [Fast-forward](fast-forward.md) |
| `FF SPEED` | as on the top screen | How fast fast-forward runs. | [Fast-forward](fast-forward.md) |
| `GAME SPEED` | 0.25x, 0.5x, **1x**, 1.5x, 2x, 3x, 4x | A pace that stays, saved for each game. Below 1x the sound is muted. Fast-forward, when on, wins. On Windows and Linux also 1.15x, 1.25x, 1.75x and 2.5x, with the sound at its own pitch. | [Fast-forward](fast-forward.md) |
| `REWIND` | as on the top screen | Keep the last seconds to rewind. | [Fast-forward](fast-forward.md) |
| `SPEED OPTIONS` | a page | `SCENE SPEEDS`, then `FF MODE` and `FF MUSIC`; see the next table. | [Fast-forward](fast-forward.md) |

The `SPEED OPTIONS` page:

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `SCENE SPEEDS` | each **`SAME`** | `BATTLE SPEED`, `TEXT SPEED`, `MENU SPEED`, `BIKE SPEED` and `SURF SPEED`: a speed of their own while fast-forward is off. | [Fast-forward](fast-forward.md) |
| `FF MODE` | as on the top screen | Where fast-forward slows down. | [Fast-forward](fast-forward.md) |
| `FF MUSIC` | as on the top screen | What fast-forward sounds like. | [Fast-forward](fast-forward.md) |

### Sound

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `GAME VOLUME` | as on the top screen | How loud the game is, from your device's volume (`100%`) down. You hear it change right away. | [Fast-forward](fast-forward.md#game-volume-and-mute-sound) |
| `MUTE GAME` | as on the top screen | The game's sound off, or back on. | [Fast-forward](fast-forward.md#game-volume-and-mute-sound) |
| `AUDIO EFFECTS` | as on the top screen | Equalizer apps on the game's sound, from the next game start. | [Fast-forward](fast-forward.md#game-volume-and-mute-sound) |

### Makeover

At the top of SETTINGS, in a blue frame, in the games where any of it works.

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `PLAYER LOOK` | **`OFF`**, another game's hero, or a Pokémon in your party | Plays as the hero of another FireRed, LeafGreen, Ruby, Sapphire or Emerald game (or Heart and Soul) you have, taken from your own copy, picked from tiles that show each one. With a game whose Pokémon follow you (Heart and Soul, R.O.W.E., Recharged Yellow or Emerald Seaglass), your party's Pokémon too. `N/A` until one is found. | [Companion](companion.md#player-look) |
| `RIVAL LOOK` | **`ON`**, `OFF` | Your rival wears the other hero of the game you picked. Ruby, Sapphire and Emerald only; `N/A` until you pick a `PLAYER LOOK`. | [Companion](companion.md#rival-look) |
| `TEXT LOOK` | **`OFF`**, or the other game | FireRed's text boxes and letters in Emerald, or Emerald's in FireRed and LeafGreen, from your own copy of that game. Shows once that game is found. | [Companion](companion.md#text-look) |
| `FOLLOWER` | `ON`, **`OFF`** | Your first Pokémon walks behind you on the map, drawn over the game. Needs Heart and Soul, R.O.W.E., Recharged Yellow or Emerald Seaglass too (their sprites); not in games whose Pokémon follow you already. | [Companion](companion.md#follower) |
| `IF NO SPRITE` | **`HIGHEST LEVEL`**, `NONE` | Under `FOLLOWER`: when your first Pokémon has no sprite, your highest-level Pokémon that has one walks behind you instead, or nobody does. | [Companion](companion.md#follower) |
| `DAY AND NIGHT` | `ON`, **`OFF`** | The map outdoors follows your clock: dawn, dusk and night tints. Text boxes, menus, buildings and battles keep their colours. Every GBA game but those with a day and night of their own. | [Companion](companion.md#day-and-night) |

### Gameplay

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `WILD ENCOUNTERS` | **`ON`**, `OFF` | Wild Pokémon jumping out in grass, caves and water, or none. `N/A` in a game where it can't work. | [Controls](controls.md) |
| `INSTANT TEXT` | `ON`, **`OFF`** | Words in a text box appear at once, and nothing else speeds up. `N/A` where it can't work. | [Fast-forward](fast-forward.md#instant-text) |
| `REUSABLE TMS` | `ON`, **`OFF`** | A TM stays in your bag after it teaches a move, like an HM. `ON` and greyed out where the game already keeps its TMs, `N/A` where it can't work. | [Bag](bag.md) |
| `SKIP ANIMATIONS` | `ON`, **`OFF`** | Keeps the game's own `BATTLE SCENE` option `OFF`, so moves land without their animations. Turn it off and the battle scene comes back on. FireRed, LeafGreen, Emerald, Ruby and Sapphire only; `N/A` elsewhere. | [Fast-forward](fast-forward.md#skip-animations) |
| `TRADE EVOS` | `ON`, **`OFF`** | A Pokémon that evolves by trading can evolve from its summary's `EVOLVE` button, through the game's own evolution. `N/A` where it can't work. | [Party](party.md#trade-evolutions) |
| `WILD PIN` | **`ON`**, `OFF` | A `PIN` on the wild rows of GUIDE > HERE and the HUD's `WILD` (grass and caves, surfing, rock smash and the rods): your next wild Pokémon met that way there is the one you pinned. `OFF` hides every `PIN`. `N/A` where it can't work. | [Guide](guide.md#pin-your-next-wild-encounter) |
| `UNCAUGHT ALERT` | `ON`, **`OFF`** | When a wild Pokémon you haven't caught yet shows up, a line on the game screen names it, once a battle, never in a trainer's battle. The game isn't stopped. `N/A` where the Pokédex isn't read. | [Guide](guide.md#uncaught-alert) |
| `LEVEL CAP` | `ON`, **`OFF`** | Takes the top level of the next boss you haven't beaten as your cap: NEXT BOSS names it, and a party level past it shows orange. Nothing in the game changes. `N/A` where it can't work. | [Guide](guide.md#level-cap) |
| `SAFETY NET` | **`ON`**, `OFF` | Keeps a state from just before a next boss battle, a legendary encounter or a shiny foe, apart from the ten slots, up to three per game. Off at first in a `NUZLOCKE` game. Never during hardcore or link play. | [Saves](saves.md#safety-net) |
| `AUTOSAVE` | **`ON`**, `OFF` | Keeps a state after a badge, a trainer won, a new Pokémon, a new area, the Hall of Fame and every ten minutes of play. When it's further on than your save at the start, you're asked whether to restore it. GBA games on Android, Windows and Linux, DS and 3DS games on Windows and Linux, and PC fan games on Windows (the game's own save code writes it next to your save; restoring puts it in your save's place after a backup). Never during hardcore or link play. | [Saves](saves.md#autosave) |
| `QUICK HATCH` | `ON`, **`OFF`** | An Egg in your party gets a `HATCH` button on its summary: it hatches on your next step, the game's own way. Emerald only, `N/A` elsewhere. | [Party](party.md#quick-hatch) |
| `LEVEL UP ALL` | **`PARTY AND PC`**, `PARTY ONLY`, `PC ONLY`, then `HIGHEST`, `NEXT BOSS`, `PICK A LEVEL`, then **`SKIP THEM ALL`**, `ASK FOR EACH` | Brings your party and PC up to one level, in Monomyth v1.0 and v1.1 (and v1.2 on Android). Achievements pause for the rest of the game once you use it. | [Party](party.md#level-up-all), [Windows and Linux](windows.md#level-up-all) |
| `SHINY ODDS` | **`NORMAL`**, `1 IN 4096`, `1 IN 1024`, `1 IN 512`, `1 IN 128`, `1 IN 64`, `1 IN 32`, `1 IN 16`, `1 IN 8`, `1 IN 4`, `1 IN 1` | How often a wild Pokémon is shiny. Pauses achievements while raised. `N/A` where it can't work. PC fan games follow it too (their game menu). | [Controls](controls.md#shiny-odds) |
| `NUZLOCKE` | `ON`, **`OFF`** | Keeps score of a Nuzlocke run in this game: one catch per area, a faint is final. Adds the `NUZLOCKE` tab. `N/A` in the Game Boy and DS games, and in Emerald Rogue. | [Nuzlocke](nuzlocke.md) |
| `AUTO-RUN` | `ON`, **`OFF`** | Walking on the field runs without holding B; holding B walks instead. Greyed out in games with their own. | [Controls](controls.md) |
| `RUN INDOORS` | `ON`, **`OFF`** | Lets you run inside buildings too. `N/A` on Ruby and Sapphire. | [Controls](controls.md) |
| `CHEATS` | **`OFF`**, or how many are on (a page) | The master switch, then this game's cheats, each flipped live. Codes are added on the top screen. | [Cheats](cheats.md) |

### Screen

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `ASPECT` | as on the top screen | A pick-list here. `EXPAND` is tagged `NOT YET` in a game that doesn't have it. | [Screen](screen.md) |
| `ZOOM` | **`1x`**, then each step out (`1.4x`, `1.7x`...) | Only with `ASPECT` on `EXPAND`: how much of the map you see, the same steps as the `ZOOM` hotkey. Each game keeps its own. | [Screen](screen.md) |
| `AUTO ZOOM IN` | as on the top screen | Only with `ASPECT` on `EXPAND`. | [Screen](screen.md) |
| `LOOK AROUND` | as on the top screen | Only with `ASPECT` on `EXPAND`. | [Screen](screen.md) |
| `DS RESOLUTION` | as on the top screen | Only while a DS game is running. Changes the game straight away. | [Screen](screen.md#ds-resolution-sharper-3d) |
| `DS CPU BOOST` | as on the top screen | Only while a DS game is running. Changes the game straight away. | [Screen](screen.md#ds-cpu-boost-fewer-slowdowns) |
| `DS LAYOUT` | as on the top screen | Only while a DS game is running on one screen, or on a TV while docked (then it reads `DS LAYOUT ON TV`). Changes the game straight away. | [Devices](devices.md#ds-layout-two-screens-on-one) |
| `DS WING SIDE` | as on the top screen | With `DS LAYOUT` on a layout with wings. Changes the game straight away. | [Devices](devices.md#ds-layout-two-screens-on-one) |
| `DOCKED` | as on the top screen | The same setting. Changes the game straight away. | [Devices](devices.md#docked-playing-on-a-tv-with-a-controller) |
| `UI SIZE ON TV` | as on the top screen | Unless `DOCKED` is `OFF`. Changes the wings, HUD and side panel straight away. | [Devices](devices.md#docked-playing-on-a-tv-with-a-controller) |
| `AUTO LAYOUT` | `PHONE SIDEWAYS`, `TABLET SIDEWAYS`, `UPRIGHT`, `TWO SCREENS`, `TV` (on Windows and Linux: `WIDE WINDOW`, `WINDOW`, `TALL WINDOW`, `TV`) | Only while `OVERWORLD`, `BATTLE` or `COMPANION OPENS AS` follows `AUTO`: the kind of screen `AUTO` picks for. It can't be changed. | [Devices](devices.md#auto-layout) |
| `OVERWORLD` | as on the top screen | At the level `LAYOUT FOR` shows; `FOLLOW ... AGAIN` lets it go (`FOLLOW AUTO AGAIN` at `GLOBAL`). Switches right away. | [Devices](devices.md#the-overworld) |
| `DETAILS` | a page | As on the top screen; the wings change as you tap. | [Devices](devices.md#the-overworld) |
| `BATTLE` | as on the top screen | Picked from a list that says what each look does, at the level `LAYOUT FOR` shows; `FOLLOW ... AGAIN` lets it go. Not in a PC fan game, which keeps `COMPANION VIEW`. | [Devices](devices.md#battles) |
| `BATTLE DETAILS` | a page | Under `BATTLE` on `BATTLE WINGS`: `FOE`, `MOVES`, `YOUR SIDE`, `PARTY`, `CAUGHT` and `SPEED` (all on at first), each `OFF` or the wing it's on (`KEPT` once you move it), and `BALANCE ALL AUTOMATICALLY`. | [Devices](devices.md#battles) |
| `CARD PLACES` | a page | Under `BATTLE` on `FULL SCREEN CARDS`: where each of the four cards is, out of six places; a tap steps a card on (a card there swaps with it), and `PUT THE CARDS BACK`. | [Devices](devices.md#battles) |
| `HUD` | a page | The same rows as on the top screen; the game changes as you tap. | [HUD](hud.md) |
| `BATTLE BUTTONS` | as on the top screen | Only on a device with one screen (or with `SINGLE SCREEN` on): `FIGHT`, `POKéMON` and `RUN` beside the battle. | [Battle](battle.md) |
| `DISPLAY OPTIONS` | a page | As on the top screen. | [Screen](screen.md) |
| `LAYOUT FOR` | `GLOBAL`, the game's console profile, `THIS GAME` | The level `OVERWORLD`, `BATTLE` and `COMPANION OPENS AS` are kept at. Starts at the level the view in use comes from. | [Devices](devices.md#a-view-per-console-or-per-game) |
| `COMPANION VIEW` | `BATTLE WINGS`, **`GAME ONLY`**, `WINGS`, `FULL SCREEN` | Only in a PC fan game, on one screen held sideways: where the game and the wings go, picked from small pictures. Switches right away. | [Devices](devices.md#single-screen-handhelds) |
| `COMPANION OPENS AS` | as on the top screen | On one screen held sideways, at the level `LAYOUT FOR` shows; `FOLLOW ... AGAIN` lets it go. | [Devices](devices.md#how-the-companion-opens) |
| `PANEL LOOK` | as on the top screen | With a side panel in use. | [Devices](devices.md#how-the-companion-opens) |
| `WING ROOM` | as on the top screen | With `BATTLE` on `BATTLE WINGS` or `OVERWORLD` on `WINGS` while the wings can show (held sideways, a Game Boy or GBA game, no fold or skin), or a DS game's `DS LAYOUT` with wings. Switches right away. | [Devices](devices.md) |
| `FOLD LAYOUT` | as on the top screen | Only on a folding phone. Switches right away. | [Devices](devices.md#folding-phones) |
| `COMPANION BUTTON` | as on the top screen | On one screen held sideways. Switches right away. | [Devices](devices.md) |
| `SWAP SCREENS` | as on the top screen | Only with two screens. | [Devices](devices.md) |
| `SINGLE SCREEN` | as on the top screen | Only with two screens. Switches right away, and the companion opens over the game. | [Devices](devices.md#single-screen) |
| `THEME` | as on the top screen | Colours of the app and the companion, on both screens. | [Screen](screen.md#theme) |
| `DARK MODE` | as on the top screen | Dark windows on both screens. | [Screen](screen.md) |
| `FPS / CPU` | as on the top screen | The performance readout. | [Screen](screen.md) |

The `DISPLAY OPTIONS` page:

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `STATUS BAR` | as on the top screen | The strip with game, location, money, clock and battery. | [Screen](screen.md) |
| `SHADERS` | a page | The same five rows as on the top screen; the game changes as you tap. | [Screen](screen.md) |
| `OVERLAY` | as on the top screen | Pick a frame. Importing happens on the top screen. | [Screen](screen.md) |
| `COMPANION` | as on the top screen | Only on a phone held upright. | [Devices](devices.md) |

### Companion

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `BATTLE INFO` | **`ON`**, `OFF` | Off, the `BATTLE` tab has only your battle buttons: no `INFO`, `SUGGESTIONS` or move ratings. | [Battle](battle.md) |
| `BATTLE HINTS` | **`ON`**, `OFF` | Move ratings, the foe's weaknesses and suggestions during battles. | [Battle](battle.md) |
| `BATTLE VIEW` | **`BUTTONS`**, `INFO` | What the `BATTLE` tab opens on. | [Battle](battle.md) |
| `ONE-TAP MOVES` | `ON`, **`OFF`** | Puts your moves on the battle's first menu, so one tap picks FIGHT and the move. | [Battle](battle.md) |
| `BATTLE STYLE` | **`GEN 4`**, `GEN 5` | The battle buttons' look: big coloured buttons, or dark plates round a red and white ball. Both work the same way. | [Battle](battle.md#battle-style) |
| `FOE IVS` | `ON`, **`OFF`** | A STATS page in battle with the foe's IVs, EVs and nature. | [Battle](battle.md) |
| `BATTLE FOCUS` | `ON`, **`OFF`** | Battle `INFO` as one page with no scrolling: one Pokémon's ability, item, stats, moves and matchups, a button to turn from the foe to yours, the foe's team down the side. No `SUGGESTIONS` or `STATS` there. | [Battle](battle.md) |
| `SPOILERS` | `SHOW`, `HIDE` | Per game. `HIDE` keeps the companion to what the game has shown you: Pokémon you haven't seen, moves still to come and the bosses past the next are "???". Asked once on a new save. | [Playing without spoilers](spoilers.md) |
| `TAB BAR` | **5 tabs** (a page) | Which tabs sit next to the gear: up to 5, `SHOWN` or `HIDDEN`. By default `PARTY`, `DEX`, `MAP`, `BAG` and `GUIDE`. A tab the game doesn't have gives its place to another of the game's tabs. The rest open from `MORE`, left of the gear. | [The companion](companion.md) |
| `CLICK SOUND` | **`ON`**, `OFF` | The game's own menu click on every companion button. | [The companion](companion.md) |
| `TWEAKS` | a page, each **`ON`** | `PARTY ICONS MOVE`, `MAP CURSOR BLINK`, `TAB ANIMATIONS` and `JUMP TO BATTLE` (a battle opens the battle tab by itself). | [The companion](companion.md) |

### Controls

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `GAME BUTTONS` | a page | As on the top screen: press the button you want on each row. | [Controls](controls.md) |
| `HOTKEYS` | a page | As on the top screen: turn hotkeys on or off, and press new buttons for each. | [Controls](controls.md) |
| `QUICK MENU` | a page | As on the top screen. | [Controls](controls.md) |
| `TOUCH CONTROLS` | a page | As on the top screen; its `EDIT LAYOUT` opens over the game. Skins are picked here but imported from the top screen. | [Controls](controls.md#touch-controls) |

### App

| Setting | Choices | What it does | More |
| --- | --- | --- | --- |
| `TIPS` | as on the top screen | The same switch: a card now and then about a feature you haven't tried yet. | [The companion](companion.md#tips) |
| `POWER PROFILE` | as on the top screen | The same setting: how much the app holds back to save power. `AUTO` picks `DOCKED` on a TV, `BATTERY` on battery, else `PLUGGED`, and says which. | [The companion](companion.md#power-profiles), [Windows and Linux](windows.md#power-profiles) |
| `EDIT PROFILES` | a page | The same page: each profile's `FF LIMIT`, `DS RESOLUTION LIMIT`, `SHADERS` (`FULL` or `SIMPLE`) and `REDRAW` (`FULL` or `HALF`). | [The companion](companion.md#power-profiles), [Windows and Linux](windows.md#power-profiles) |
| `THIS GAME ONLY` | **`OFF`**, `ON` | The game you're playing keeps its own settings; your other games keep your usual ones. | [The companion](companion.md#this-game-only) |
| `RECAP ON START` | **`ON`**, `OFF` | Back in a game after an hour or more, a `WHERE WAS I?` card shows where you are, your party and the next boss. | [The companion](companion.md#where-was-i) |
| `WEEKLY CHALLENGES` | **`ON`**, `OFF` | The `WEEKLY` tab and the download of this week's challenges. | [Weekly challenges](weekly-challenges.md) |
| `LANGUAGE` | as on the top screen | The app's own text, on both screens at once. | [The companion](companion.md) |
| `DISCORD` | | Opens PokeDaisy's Discord server on the main screen, as on the top screen. | [Troubleshooting](troubleshooting.md#how-do-i-report-a-bug-or-ask-for-a-game) |
| `HELP` | a page | This manual, without the search box (the bottom screen has no keyboard). | [Welcome](welcome.md) |

### Buttons at the bottom

| Button | What it does |
| --- | --- |
| `CLOSE GAME` | Back to the library. With `RESUME GAMES` on, your place is kept; off, anything since your last in-game save is lost. |
| `RESTART GAME` | Reboots the game from its save file. Unsaved progress is lost. |
| `CLOSE COMPANION` | On two screens: frees the companion's screen (the top one with `SWAP SCREENS` on) for other apps while the game keeps running. Press BACK on the game to bring the companion back. With `SWAP SCREENS` on, BACK opens it over the game instead, and its `SETTINGS` shows `OPEN COMPANION` here to put it back on the top screen. |

See [The companion](companion.md) for the tabs themselves.

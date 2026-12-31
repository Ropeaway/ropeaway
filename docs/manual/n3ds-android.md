---
title: 3DS games on Android
summary: Play your own decrypted 3DS carts on the phone or handheld through Azahar, with both screens, touch, save states and your save beside the game.
section: player
order: 6.9
keywords: [3ds, nintendo 3ds, azahar, citra, cci, .3ds, decrypted, encrypted, skipped, not a us cart, region, europe, japan, unzip, needs android 10, no 3ds player, x, y, omega ruby, alpha sapphire, sun, moon, ultra sun, ultra moon, legacy, rising ruby, sinking sapphire, prismatic moon, gates to infinity, super mystery dungeon, two screens, thor, retroid pocket duo, 3ds layout, battle button look, redrawn, game art, low row, layout, wings, party, trainer, touch in wing, picture in picture, side by side, stacked, r3, l2]
---

The app plays a few Nintendo 3DS games on Azahar, the same 3DS emulator the
Windows version uses. They sit in your library with the other games, under
their own `3DS` quick view, and play with both screens. The companion's tabs
don't read them on Android yet, so each one is tagged `Play only`, but the
`WINGS` layout shows your party and trainer beside the game (see
[3DS LAYOUT](#3ds-layout)).

3DS games are a **beta**: they are not yet checked on a device. Each 3DS game
is tagged `Beta`, and its card in the library says so.

The games are the US carts of Pokémon X and Y, Omega Ruby and Alpha Sapphire,
Sun and Moon, Ultra Sun and Ultra Moon, X Legacy and Y Legacy, Rising Ruby
and Sinking Sapphire, Prismatic Moon, and the two Mystery Dungeon games, Gates
to Infinity and Super Mystery Dungeon. A US cart holds every language.

What you need:

- Android 10 or newer, and a strong chip: 3DS games ask more of a device than
  DS games do.
- Your own cart dumped as a `.3ds` or `.cci` file, **decrypted**. Ropeaway
  never comes with a game or a console's keys, so an encrypted dump doesn't
  start: tapping it says so.
- The file unzipped, in one of your ROMs folders. A 3DS game is played where
  it is and never unpacked, so a zipped one doesn't play.

## Carts that don't play here

A `.3ds` or `.cci` in your ROMs folders that can't play on this device still
gets a tile, tagged with what's in the way. Tap it and one sentence says why.

| Tag | Why | What to do |
| --- | --- | --- |
| `Europe cart` (or the cart's region) | It isn't a US cart of a game Ropeaway plays. The sentence names the game when the cart says which. | Use the US cart. |
| `Not playable` | It isn't one of the 3DS games Ropeaway plays. | Nothing: the games are listed above. |
| `Needs Android 10` | Azahar needs Android 10 or newer. | Play it on a newer device, or on Windows. |
| `No 3DS player` | This copy of the app was built without the 3DS player. | Install the release APK (0.4.46 or later). |
| `Unzip it` | The cart is inside a `.zip` or `.7z`. | Unzip it into the folder. The next look finds it. |
| `Encrypted` | The dump is encrypted. | Dump it again, decrypted. Tapping it starts it, and the player says why it stops. |

These tiles are never new games, so they don't count in what the refresh
finds. `HIDE` in the game's menu takes one out of the library.

## Playing

Tap the game in the library. The first start takes longer while Azahar sets
itself up and builds its shaders. In an app built with NATIVE 3DS too, X plays
as native code instead once you've picked its built game (see
[Playing X as native code](library.md#playing-x-as-native-code)).

On a device with two screens (the AYN Thor, the Retroid Pocket Duo) the top
screen is on the main display and the touch screen on the other. With
`SINGLE SCREEN` on in `SETTINGS` > `SCREEN`, or on a device with one screen,
both go on the main display, where `3DS LAYOUT` says (see below), and the
second screen stays free. Touch the touch screen with your finger. The companion shares that second screen: with `SWAP BY ITSELF` on it is there
while you walk around, and the touch screen comes back for battles, menus and
the game's own pages. Press L2 (your `TOUCH SCREEN` hotkey) or tap the slim tab
on the second screen's left edge to flip it yourself. The Mystery Dungeon games
only flip by hand. (Before
0.4.76, a 3DS game used both screens even with `SINGLE SCREEN` on.)

Your controller works with the buttons you set in `GAME BUTTONS` for DS games,
`X` and `Y` included. The left stick is the 3DS circle pad. Without a
controller, the touch controls show over the game as in your other games, and
their `FF` button turns fast forward on and off.

## 3DS RESOLUTION

`SETTINGS` > `BY CONSOLE` > `3DS` > `3DS RESOLUTION` draws a 3DS game's 3D
sharper than the 3DS did: `ORIGINAL`, or `2x` to `6x` as many pixels each way.
It starts on `3x`. A new pick shows in the next 3DS game you open. Higher picks
work your device harder: if a game slows down, step back one. A state you saved
at another resolution can show wrong colours until the game draws a new scene,
so save in the game before you change it.

## 3DS CORE

`SETTINGS` > `BY CONSOLE` > `3DS` > `3DS CORE` picks which emulator plays your
3DS games. `AZAHAR` is the one every device uses. `AZAHAR RF` is an
experimental version of it made only for devices with an Adreno graphics chip
(the ones with a Snapdragon inside, such as the Retroid Pocket Duo), so the row
only shows on those. Try it if you want a higher `3DS RESOLUTION` than
`AZAHAR` runs smoothly, and go back if something looks wrong.

A new pick plays in the next 3DS game you open. Your saves are the same on both.
Each one keeps its own save state, so a state you made on one isn't there on
the other. If `AZAHAR RF` can't start on your device, the app goes back to
`AZAHAR` and says so.

## 3DS LAYOUT

`SETTINGS` > `SCREEN` > `3DS LAYOUT`, or `3DS LAYOUT` in the game menu, picks
where a 3DS game's two screens go on one screen. Each layout in the list has a
small picture of it. It is the same eight layouts as the Windows version, and
the one you pick is kept for your next 3DS game.

| Layout | What you see |
| --- | --- |
| `BOTH SCREENS` | Both screens one over the other or side by side, whichever draws them larger. The default. |
| `ONE SCREEN` | The game fills the screen. When there's room beside it, the touch screen is there, live; otherwise it floats in when you ask for it. In X, Y, Omega Ruby and Alpha Sapphire, while a battle waits on you, its buttons (`FIGHT`, `BAG`, `RUN`, `POKEMON`, then your moves and back) line up along the bottom right of the picture, clear of your HP box. The command menu's buttons keep the places they have on the touch screen, the big `FIGHT` button over the other three, each cut along its own edge with a soft shadow, at the bottom right of the picture. The moves are cut the same way. Tap one to press it. `BAG` and `POKEMON` bring the touch screen in for their pages. In X, Y, Omega Ruby and Alpha Sapphire the X menu stands in a column at the right of the picture, with the game's red cursor round the option it is on; tap one or use the D-pad and A. Their pages (your party, the bag, a summary, the Pokedex, the map, your trainer card, the save question) show both screens side by side while they are up, and the game comes back when you leave them. In Ultra Sun and Ultra Moon, a battle's buttons stand at the bottom right of the picture (`FIGHT`, `POKEMON`, `BAG` and `RUN`, then the moves with the big power button beside them, the targets, the yes and no bars), in the look you pick with `BATTLE BUTTON LOOK` (below), with a gold edge round the one the game's cursor is on; the X menu is drawn at the right with `L` and `R` keys for its two pages, back and `SAVE`; and their pages show the touch screen alone while they are up. Sun and Moon work the same way, with `SAVE` among their X menu's six options. `WINGS` does the same. The hacks built on these games get the same: X Legacy and Y Legacy as X and Y, Rising Ruby and Sinking Sapphire as Omega Ruby and Alpha Sapphire, Prismatic Moon as Ultra Moon. |
| `PICTURE IN PICTURE` | The touch screen small in a corner of the game. |
| `LARGE + SMALL` | The game large, the touch screen small beside it. |
| `STACKED` | The touch screen under the game. |
| `SIDE BY SIDE` | Both screens at the same height. |
| `TOUCH IN WING` | The game centred, the touch screen small at its side. Tap it and it grows over the game, or beside it when `TOUCH GROWS` says `BESIDE THE GAME`. Tap the game to put it back. |
| `WINGS` | The game centred, your party on one side and your trainer on the other: each one's name, level and health, and the game, trainer, place and bag. |

`WINGS` reads the party from the running game every second or so, and the names
and pictures from your cart, in your save's language. It reads X, Y, Omega
Ruby, Alpha Sapphire, Sun, Moon, Ultra Sun and Ultra Moon and the hacks built
on them; Ultra Sun and Ultra Moon show no pictures or place yet. For the
Mystery Dungeon games the wings show the game's name only.

`DISPLAY LAYOUT` (`R3` unless you changed your hotkeys) moves to the next
layout while you play and names it. Your `TOUCH SCREEN` hotkey (`L2`) brings
the touch screen in over the game in `ONE SCREEN`, or grows it in `TOUCH IN
WING`: press it to bring it in and again to put it away, or hold it and let go.

`BATTLE BUTTON LOOK` (`SETTINGS` > `BY CONSOLE` > `3DS`) picks how the battle
buttons of Sun, Moon, Ultra Sun, Ultra Moon and Prismatic Moon look in
`ONE SCREEN` and `WINGS`. Tap it to step through the three:

- `REDRAWN` (the first pick): slanted buttons in the game's colours, with an
  icon and large letters, `FIGHT` the biggest, and your moves stacked.
- `GAME ART`: the game's own buttons cut out along their edges, large, with a
  thick light rim.
- `LOW ROW`: the redrawn buttons in one row along the bottom, and your moves two
  by two, so more of the battle stays in view.

`3DS LAYOUT` is in `SETTINGS` when the game has one screen to use: on a device
with one, or with `SINGLE SCREEN` on. With a second screen in use, the top
screen stays on the main display and the touch screen on the other, as before.

## If the 3DS player doesn't start

If the 3DS player can't start on your device, or the app closes while a 3DS
game starts, the 3DS games' cards say `Didn't start` the next time you open
the library. Nothing else changes: your GBA and DS games and the companion work
as before. Tapping `PLAY` on a 3DS game then tells you once, and the next tap
tries again. An update of the app also tries again.

## The game menu

`BACK` (or the touch controls' `MENU`) pauses the game and opens its menu:

| Item | What it does |
| --- | --- |
| `RESUME` | Back to the game. |
| `COMPANION` | Opens the companion panel (see [The companion](#the-companion)). |
| `3DS LAYOUT` | Where the two screens go (see [3DS LAYOUT](#3ds-layout)). |
| `SHADERS` | The game's look and the status bar (see [Shaders and the status bar](#shaders-and-the-status-bar)). |
| `SAVE STATE` | Keeps the running game in this game's state slot. |
| `LOAD STATE` | Goes back to that state. |
| `EXIT GAME` | Stops the game and takes you back to the library. |

A state holds the running game only. Your save is the one the game writes
when you save in it.

## Shaders and the status bar

3DS games use the same `SHADERS` and `STATUS BAR` settings as your GBA and DS
games. Change them in `SETTINGS` > `DISPLAY OPTIONS`, or in the game menu's
`SHADERS`, where each tap on a row steps to its next value and the game shows
it at once:

| Row | What it does |
| --- | --- |
| `FILTER` | `NONE`, `LCD`, `LCD PAPER`, `SCANLINES` or `CRT`, over both screens. |
| `GRID` | How strong the grid of `LCD` and `LCD PAPER` is. |
| `SMOOTHING` | Smooths the game's textures: `xBRZ`, `xBR` or `SCALEFX`. |
| `STATUS BAR` | `OFF`, or the game's name, where you are, the clock and the battery above the top screen. |

A 3DS game looks a little different from a GBA game with the same settings:

- The filter is laid over the picture, one line per 3DS pixel. It darkens and
  tints, but doesn't blur or glow, so `CRT` is plainer than on a GBA game.
  `COLORS` and `UNLIT SCREEN` don't change a 3DS game.
- `SMOOTHING` smooths the textures the game draws with, before the picture is
  made, not the finished picture. `xBR` uses MMPX and `SCALEFX` uses
  ScaleForce, the nearest that Azahar has.
- The status bar sits over the top of the top screen when there's no room
  above it. It shows where you are in the games that `WINGS` reads (X to Ultra
  Moon), and no money. `COMPANION` shows it over the game, as the companion
  panel has no status bar of its own in a 3DS game.

## The companion

The companion opens in a 3DS game as it does in a GBA or DS game. Pick
`COMPANION` in the game menu, press the `COMPANION` hotkey if you've set one in
`SETTINGS` > `CONTROLS` > `HOTKEYS`, or tap the tab on the screen's edge. It
opens where `SETTINGS` > `COMPANION OPENS AS` says: a side panel on the right
or the left, a window over the game, or the full screen. With `SECOND SCREEN`
it opens as a side panel on the right, since a 3DS game's second screen is its
touch screen.

The game keeps running while the companion is open. A side panel moves both
screens into the room it leaves, unless `PANEL LOOK` is `GLASS`. While the
companion has your buttons (a window, or a side panel that isn't locked open),
they steer it: `L` and `R` change tabs, `B` goes back, `START` closes it, and
the game gets none of them. Lock a side panel open with the tab at its top,
and the game has the buttons again. `BACK` goes back in the companion while it
has your buttons, and opens the game menu otherwise.

The tabs:

| Tab | What it shows |
| --- | --- |
| `PARTY` | Your party: name, level and health, read from the game as the 3DS `WINGS` are. |
| `BAG` | Your bag by pocket (items, medicine, machines, berries, key items), with how many of each. |
| `DEX`, `MAP`, `GUIDE` | Say they aren't read in 3DS games yet. |
| Settings (the gear) | The game, your trainer's name and where you are. |

The party and bag are read in X to Ultra Moon and the hacks built on them.
Until the game has loaded your save they say they're waiting. In the two
Mystery Dungeon games every tab says it isn't read yet.

## Your save

The save is a file beside the game, named like the game with `.sav` on the
end, or in your saves folder or the game's `SAVE FOLDER` if you set one, as
with your other games. Before the game starts, Ropeaway backs it up and copies
it into Azahar's own folder. When you leave the game, or the app goes to the
background, the game's save is copied back beside the game, with a backup of
the old one first.

A game with no save beside it yet starts as a new game, and makes its own save
the first time you save in it. (Before 0.4.55, such a game said its save data
was corrupted at every start.)

If something else changed the save beside the game while you played (another
app, a sync), Ropeaway keeps that one and puts the game's in its 3DS backups,
and says so. The game menu's `RESTORE BACKUP` in the library brings back an
earlier save.

The two Mystery Dungeon games keep their save in Azahar's folder inside the
app's own storage, backed up before each start, as on Windows.

## What isn't there yet

- The companion's `DEX`, `MAP`, `GUIDE` and `BATTLE` in 3DS games, the HUD,
  and `SWAP SCREENS`.
- Fast forward from a controller, more state slots, the game's own settings
  and texture packs.
- A home screen shortcut, `LINK PLAY`, `SAVE SLOTS`, `IMPORT SAVE` and
  `CHEATS` for 3DS games. The save editor is there (see
  [Save editor and save trades](save-trade.md#3ds-games)).

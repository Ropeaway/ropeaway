---
title: PC fan games
summary: Play PC fan games made with RPG Maker inside Ropeaway on Windows, full screen, with your party and the battle in the wings, and on Android (beta).
section: start
order: 92
keywords: [android, two screens, second screen, thor, retroid pocket duo, wings on android, panel only, display layout, r3, view row, companion button, older fan games, ruby 1.8, essentials v16, essentials v17, essentials v18, gs vitro, opalo, realidea, africanvs, phone, tablet, companion, panel, select button, save, saves, rxdata, game.rxdata, appdata, saved games, sync, play from a folder, joiplay, susanoo, two players, touch buttons, pc, fan game, bag, dex, guide, wild, items, pokedex, left stick, analog stick, thumbstick, button layout, alt tab, control hints, keyboard, language, english, spanish, idioma, fan games, rpg maker, rpg maker xp, essentials, mkxp, mkxp-z, game.exe, game.ini, restart, vsync, skips rows, cursor jumps, lag, input lag, latency, reborn, tectonic, fire ash, insurgence, phoenix rising, rejuvenation, desolation, awakening, bushido, empire, eon guardians, wing room, wide view, wide, zoom, zoom in, zoom out, l2, r2, magnifying glass, camera, pan, xbrz, play time, fast forward, instant text, controller, full screen, pc game, windows, save location, sync saves, indigo, itinerant, keishou, giovanni origins, floral tempest, floral tempus, reminiscencia, games checked, rgss104e, game missing, folder is gone, list not updating, new game not showing, refresh]
---

On Windows, Ropeaway plays PC fan games made with RPG Maker (most of them are
built on Pokemon Essentials) as well as cartridge games. The game fills the
screen at a sharp, even scale, and on most of them the wings beside it show
your party, where you are and the battle you're in, the way they do for a Game
Boy Advance game.

You play the game you already have: Ropeaway doesn't change its files, and
the game saves in its own folder, so a folder you sync with your phone plays
the same save there (see [Where the game saves](#where-the-game-saves)).

## Add your games

Pick `GAME FOLDERS` in the bar at the top of the game list, then `ADD A FOLDER`,
and pick the folder that holds your fan games (each game in a folder of its
own, the way it unzipped). A folder above it works too: Ropeaway looks up to
three folders down for a game. A game's folder is one with a `Game.ini` and the
game's own program in it.

Each fan game gets a tile with `PC`, `FAN GAME` and a tag:

- `PARTLY`: the game plays with the wings beside it (your party, where you are,
  the battle), and the game menu has `BAG`, `DEX` and `GUIDE`
  ([Bag, dex and guide](#bag-dex-and-guide)). There's no `MAP` for fan games.
- `PLAY ONLY`: the game plays full screen through Ropeaway, with no wings.

When the game's folder or title has a version in it (for example `19.5`), the
tile shows it. The cover is the game's own title picture until you pick another
with `SYNC BOX ART` or the game menu.

## How a game starts

Ropeaway makes a folder for the game in `DATA\pc` and starts the game from
there with its own player program, the one that came with the game, set up to
draw at the size Ropeaway picked and to tell the wings what's happening. The
game still reads its maps and pictures from its own folder, and saves there
too. The only files that change in the game's folder are its saves (and, with
`AUTOSAVE` on, the autosave next to your save: see
[Autosave](saves.md#autosave)).

### Where the game saves

Played on its own, a fan game saves somewhere of its own choosing: newer
Pokemon Essentials games (version 19 and later) in `AppData\Roaming\<game name>`,
older ones in your `Saved Games` folder, a few in the game's folder. Through
Ropeaway, every game that gets the wings saves in its own folder instead, next
to `Game.ini`, the same place the Android app keeps it. Sync that folder with
your phone and both play one save.

The first time you play a game this way, Ropeaway copies the saves it finds in
the game's old place (`Game.rxdata`, `Game_2.rxdata` and the rest) into the
game's folder, each one only if the folder has no file of that name yet. The old files stay where
they were, untouched, as a backup. After that, the game plays the save in its
folder; if you play the game outside Ropeaway, it still opens the old copy.

If the game's folder can't be written to, the game saves where it always did.
To keep every game's saves in their old places, start Ropeaway with
`POCKET_PC_GAME_SAVES=0` set. Games on their own player (`PLAY ONLY`) always
save where they always did.

Press the controller's Guide button (or hold `SELECT` and `START` for a second)
for the game menu: `BACK TO THE GAME`, `CLOSE GAME`, and on games with wings,
`BAG`, `DEX`, `GUIDE`, `FAST FORWARD`, `INSTANT TEXT`, `WIDE VIEW` and `SHINY ODDS`. `CLOSE GAME` asks the game to close the way
its own close button would; if it hasn't closed after a few seconds, you're
asked whether to wait or end it (unsaved play is lost).

## The screen

The game is drawn in the middle of the screen at a whole or near whole multiple
of its size, so its pixels stay even, and `WING ROOM` (in `SETTINGS`) decides how
much room the wings get:

- `AUTO` (the first choice): wings of about 240 to 320 pixels each, and a bar
  above and below the game. On a 1920 x 1200 screen the game is 1408 x 1056; on a
  1920 x 1080 screen it's 1280 x 960.
- `GAME FIRST`: the game as tall as the screen, the wings in what's left.
- `BALANCED`: the same as `AUTO`.
- `WINGS FIRST`: a smaller game and wider wings.

The bar above the game shows where you are, the clock and the battery (`BATTERY`
and its percent), and your badges, play time and money. The bar below shows how
many you've seen and caught, the zoom and the speed, and what's wild where
you're standing. While `CONTROL HINTS` are on, the bar below shows the buttons
instead, and the zoom moves up to the bar above when there's room.

A `PLAY ONLY` game is as tall as the screen, with nothing beside it.

A game runs at its own speed, whatever its `mkxp.json` says about waiting for the
screen: Ropeaway turns that waiting off, since it slowed some games (Eon
Guardians) to a crawl in the window over Ropeaway's.

## The wings

The left wing is your party: each one's name, types, level and HP. The right
wing shows where you are, a quick look at your badges, money and play time, and
the types your party is weak to. In a battle the right wing turns into the foe's
card: its name, level, types and HP, and what it's weak to.

The wings and the bars use the same text size as a Game Boy Advance game's
wings, and they never cover the game.

## Bag, dex and guide

On games with wings, the game menu (the Guide button, or `SELECT` and `START`
held a second) has three pages. The game waits behind them, and `B` takes you
back to the game menu.

- `BAG`: what you carry, pocket by pocket, with how many of each. The line
  under the list is the item's own text from the game.
- `DEX`: every species in the game's dex, in its order, with `SEEN` or
  `CAUGHT`, and the counts at the top. One you haven't seen shows as `-----`,
  the way the game's own dex hides it. The line under the list gives its types
  and where it's wild.
- `GUIDE`: the wild Pokemon of every area in the game's data, with their levels.
  The area you're in comes first, under `HERE`. Areas that share a name (a long
  route in parts) are one area. The line under the list says how each one is
  found (`GRASS`, `CAVE`, `SURF`, `FISHING`, `ROCK SMASH`, `HEADBUTT`) and
  whether you've seen or caught it.

The game sends these a few seconds after a save is loaded, and again whenever
your bag or dex changes, so a page shows what you had a moment ago. Names are
the game's own, in the game's language. Trainers aren't in the `GUIDE` yet.

## Zoom, fast forward and instant text

On games with wings:

- `LT` shows more of the map around you (the camera zooms out), and `RT` shows
  less (it zooms in). The steps are 67%, 80%, 100%, 133% and 200%: how big
  things look next to the game's own size.
- The zoom is used on the map. A message, a menu or a battle shows at the
  game's own size, and your zoom comes back a second after it ends. Walking past
  things that start a short event doesn't change the zoom; only an event that
  goes on for a couple of seconds, like a scene, takes it off.
- The bar below the game shows the zoom you're seeing right now, so it reads
  100% in a menu or a battle. For a few seconds after you press `LT` or `RT` it
  shows the zoom even while `CONTROL HINTS` are on.
- If a game's own events keep taking the zoom off, Ropeaway turns zoom off for
  the rest of that play so the picture stays still, and the bar says
  `ZOOM OFF`. Your zoom is tried again the next time you start the game.
- Reborn, Desolation and Rejuvenation draw their maps with the player's own
  tile drawing, which only reaches as far as an RPG Maker XP screen. In those
  games the zoom goes out to 80% at most, and `WIDE VIEW` widens the map only
  that far, with black bars beside it, so the map never stops part way.
- `L3` turns fast forward on and off.
- `INSTANT TEXT` in the game menu shows each message whole instead of letter by
  letter.
- `WIDE VIEW` in the game menu widens the game on the map to fill the room
  beside it: the wings get narrower and you see more of the map left and right.
  Menus and battles keep the game's own shape, in the middle of that room. The
  bar below the game says `WIDE` while it's on.
- `FULL SCREEN` (`COMPANION VIEW` in `SETTINGS`, the same pick as for GBA and DS games) turns `WIDE VIEW` on in
  your whole screen's shape: on the map the game fills the screen edge to edge, showing more of the map rather than a
  stretched picture, with no wings. A menu, a text scene or a battle is drawn at the game's own shape, so for those it
  goes back between the wings, with your party and the foe's card beside it, and fills the screen again when you're
  back on the map. Turning `WIDE VIEW` off in the game menu keeps the game between the wings.

`SHINY ODDS: NORMAL` in the game menu steps through `1 IN 4096`, `1 IN 1024`, `1 IN 512`, `1 IN 128` and on down to
`1 IN 1` each time you pick it: from the next wild Pokemon on, about one in that many is shiny. It's the same pick as `SHINY ODDS` in the
GBA games' `GAMEPLAY` group, so changing one changes the other. It works through the game's own step for a new wild
Pokemon, after its own shiny roll, so trainers' Pokemon, gifts and eggs stay as they are, and a game whose own odds
are already as good keeps them. A shiny made this way keeps its nature, gender, ability, IVs and moves. It works in
Essentials games from v15 on and in Reborn, Rejuvenation and Desolation; Phoenix Rising, on its own player, isn't
changed. Nothing in the game's files is changed.

Your zoom, `INSTANT TEXT` and `WIDE VIEW` are kept for each game for next time. Fast forward
starts off. Most fan games have their own running shoes or auto run option in
their own options menu; use that one.

## Controllers

The controller goes to the game through Ropeaway, so the D-pad, the left
stick, `A`, `B` and the rest work in every game with wings, whichever
controller your handheld lists first. Ropeaway hands your buttons straight
to the game, the way a game reads its own controller: it never presses a
keyboard key for you, so nothing gets stuck down and the game never moves or
picks by itself. Your buttons work even when Windows keeps another window in
front of the game or the game's own key settings were changed. The keyboard
works as the game sets it up. One press of the D-pad moves a menu's cursor one
row; hold it to keep moving. Your presses reach the game right away even though
the game's window is in front of Ropeaway's.

Here is what each button does in a game with wings. The buttons are named the
way `BUTTON LAYOUT` names them, so `A` is always the one that confirms:

| Button | What it does |
| --- | --- |
| `A` | Confirms, talks to people and picks things up. |
| `B` | Goes back in menus, messages and battles. On the map it also opens the game's menu, since most fan games use one key for both. |
| `X` | The game's action key: in most fan games, hold it to run. |
| `Y` | A spare key: often unused, a registered item in some games. |
| `START` | Opens the game's menu. |
| `SELECT` | Uses your registered item in games that have one. |
| `LB` and `RB` | The game's own `L` and `R` (turning pages in some menus). |
| `R3` | The game's own `Z` key. |
| `LT` | Zooms out: you see more of the map around you. |
| `RT` | Zooms in: you see less of the map. |
| `L3` | Turns fast forward on and off (the bar under the game shows `SPEED`). |
| `GUIDE`, or `SELECT` and `START` held for a second | Opens the game menu (back to the game, close it, fast forward, instant text, wide view). |

Some newer fan games give `B` and `X` other jobs (`B` runs, `X` opens the
menu). The bar under the picture always shows what each button does in the
game you're playing.

Each button does one thing: `LT` and `RT` only zoom, and only `L3` turns fast
forward on and off. The other `HOTKEYS` you set in `SETTINGS` (on the `GUIDE`
button or your handheld's extra buttons) can open the game menu, turn fast
forward on and off, or zoom in fan games too; the others do nothing while a fan
game is on.

In Indigo, Añil, Reminiscencia, Reborn and Rejuvenation, Ropeaway hands your
buttons to the game where it reads its own keys, so its menus move just as they
do on a keyboard. A quick press moves the cursor once, and holding the D-pad
keeps it moving at the game's usual pace, however busy the game is.

When a game asks you to type a name (yours, a creature's or a box's) and you
play with a controller, the name screen opens as the game's own letter grid
instead of waiting for a keyboard. Move with the D-pad, press the confirm
button to add the letter under the cursor, press the back button to rub out
the last one, and pick `OK` when you're done. In Reborn and Rejuvenation the grid has a cell that switches
between letters and symbols, and one that adds a space. If you haven't pressed
a controller button yet in this play, the game keeps its keyboard screen, so
you can still type on a keyboard. The game's own text entry option stays as
you set it.

Some games ask to restart after you change one of their options (a `VSync`
option, for example). Pick yes: the game closes and Ropeaway starts it again
for you, with its wings and your controller.

The bar under the picture shows your controller's buttons and what each one
does in the game you're playing: confirm, back, the menu, running, and the
game's other keys. Turn `CONTROL HINTS` off in `SETTINGS`, `CONTROLS` to show
the dex and the wild ones there instead.

`BUTTON LAYOUT` in `SETTINGS` decides which face button confirms, the same as
in your cartridge games: on `XBOX` (the first choice) the bottom button
confirms and the right one goes back; on `NINTENDO` the right one confirms and
the bottom one goes back. The `F1` key binding window some games' players
have stays shut, since only a mouse and a keyboard could close it.

If you switch to another window and come back (`Alt` + `Tab`, the Windows key,
your handheld's side app, sleep), the game goes back where it was, full screen
with its wings, and gets the controller and keyboard back. If your screen's
resolution changed meanwhile, the game and the wings are laid out for the new
one.

## Languages

Some fan games come in more than one language, and a few list another
language before English, so a first start would pick that one. When a game has
English text, Ropeaway starts it in English the first time: its language
choice, if it asks, starts on `English`, and a new adventure's options start on
English. You can still pick another language in the game, and your save keeps
what you picked. The game's files aren't changed.

## Games made for the original RPG Maker XP player

A few older games (Insurgence is one) were made for the original RPG Maker XP
player and come without the newer player the wings need. When another fan game
in the same folder has a newer player built for those older games, Ropeaway
starts the older game with that player instead, and the older game gets the
wings too. The game's extras that only the original player can do are left out:
its special tilted maps are drawn flat, and its own animated picture and
screenshot extras are off. It saves in its own folder like the other games
(see [Where the game saves](#where-the-game-saves)), and the first play copies
the save the original player wrote there, so you carry on where you were.

## Games on their own player

A game with its own player (Phoenix Rising is one) plays `PLAY ONLY`. Ropeaway
leaves its window the size the game makes it and draws the game's picture as
tall as the screen, whole, through your `SHADER` and `COLORS`.

- `RT` zooms in a step at a time (125%, 150%, 175%, 200%) and `LT` zooms back
  out; each step glides rather than jumps. While you're zoomed in, the right
  stick moves the view around the picture. Back at 100% the whole picture
  shows again.
- With `SHADER` on `xBRZ`, a game that draws its art at half size and doubles it
  (Phoenix Rising does) is smoothed from its real pixels, so edges come out
  round instead of blocky.
- The room beside the picture shows the clock and the battery on the left, and
  on the right the play time Ropeaway has counted for the game and the zoom.
  The play time is kept for each game and goes on from where it was next time.

Phoenix Rising reads an Xbox style controller (most handheld PCs' built in
controls are one) by itself, so the D-pad and buttons go straight to the game,
by the buttons' places whatever `BUTTON LAYOUT` says. The game doesn't read the
left stick, so Ropeaway turns the stick into the arrow keys for it: push the
stick and you walk or move through menus as with the D-pad, one direction at a
time. Let the stick go back to the middle and you stop. The game keeps
the keyboard and the mouse too. If the game stops with a script error while it's
starting, Ropeaway starts it again for you.

## Tested games

Every game here with `PARTLY` also has `BAG`, `DEX` and `GUIDE` in the game
menu, and the foe's card in a battle (a game that sets up its battles again
after it starts is followed too).

Zoom (`LT` and `RT`) and `WIDE VIEW` were checked on the map
in Reborn, Tectonic, Fire Ash, Eon Guardians, Awakening, Bushido, Desolation,
Empire, Insurgence, Indigo, Opalo, Realidea, GS Vitro, Africanvs, Reminiscencia,
Rejuvenation, Floral Tempus, Itinerant, Keishou and Giovanni Origins, and none
of them turned `ZOOM OFF`. Reborn, Desolation and Rejuvenation zoom out to 80%
at most (see [Zoom, fast forward and instant text](#zoom-fast-forward-and-instant-text)).

| Game | Tag | Notes |
| --- | --- | --- |
| Reborn | `PARTLY` | Party, place, battle with the foe's card |
| Tectonic | `PARTLY` | Party, place, dex counts |
| Fire Ash | `PARTLY` | Party, place, battle, zoom |
| Eon Guardians | `PARTLY` | Party, place, battle |
| Awakening | `PARTLY` | Party, place; controller works |
| Bushido | `PARTLY` | Party, place |
| Desolation | `PARTLY` | Party, place |
| Empire | `PARTLY` | Party, place |
| Insurgence | `PARTLY` | Runs on another game's newer player (above); party, place, zoom, `WIDE VIEW` |
| Indigo | `PARTLY` | Party, place; starts in English |
| Opalo | `PARTLY` | Party, place; starts in English |
| Realidea | `PARTLY` | Party, place; starts in English |
| Africanvs | `PARTLY` | Party, place; starts in English |
| Reminiscencia | `PARTLY` | Party, place; starts in English |
| Rejuvenation | `PARTLY` | Party, place |
| Floral Tempus | `PARTLY` | Party, place |
| Itinerant | `PARTLY` | Party, place |
| Phoenix Rising | `PLAY ONLY` | Its own player, drawn whole full screen; xBRZ from its real pixels, the left stick moves you, zoom with the right stick, clock and play time beside it |

A game in a folder whose name has an accented letter in it plays too, and so does a game when Ropeaway's own data
folder has one (a Windows user name like José): Ropeaway gives the game plain paths to its folder and to its own
scripts (the folder's short name, or a Windows junction in `DATA\pc\links`, or in `C:\ProgramData\Ropeaway\links`
when the data folder isn't plain) without moving anything.

## On Android (beta)

The Android app plays RPG Maker fan games too, with the same player program
(mkxp-z) built into the app. It's a first version, and the companion is there:
your party and the battle in the wings beside the game, as on Windows, and
`BAG`, `DEX` and `GUIDE` in a panel over the game (see
[The companion on Android](#the-companion-on-android) and
[Wings and full screen on Android](#wings-and-full-screen-on-android)).

1. Keep your games in a folder on your phone or tablet, each in a folder of its
   own the way it unzipped (a folder Syncthing copies from your PC works as is).
2. In the library, open `TOOLS`, then `FAN GAMES`.
3. Pick `Play from a folder` (in the menu, or `Add game` when the list is empty)
   and choose that folder. The first time, the app asks for All files access.
   Every game in it, up to two folders down, gets a tile; tap one to play.

The list keeps up with your folders while it's open: copy a game in with a file
manager or over USB and it shows up within a few seconds, delete or move one
and it goes away, with no need to leave the list and come back. If you tap a
game whose folder is gone, the app says so in a sentence instead of starting
it, and takes it off the list.

A game in your own folder is played right where it is, nothing is copied, and
`Your game folders` in the menu lists the folders (tap one to take it off the
list; its files stay). You can still copy a game into the app instead with
`Pick game folder` or a `.zip`, or use the `mkxp-z` folder.

A fan game in one of the library's ROMs folders (Settings > `FOLDERS` >
`ROMS FOLDERS`), up to two folders down, also gets its own tile in the main
library, tagged `Fan game`, with its title from `Game.ini` and its title screen
or icon as the cover. Tap it and it plays right where it is, on the player you
picked for it here, the same as `Play from a folder`. Its files are never copied
or changed. If the app doesn't have All files access yet, the tap asks for it
first. A game in both places is the same game: it keeps one save. See
[Fan games and 3DS carts in your folders](library.md#fan-games-and-3ds-carts-in-your-folders).

### Where the game saves on Android

On Android a game saves in its own folder, next to `Game.ini`: the same
`Game.rxdata` (or `Game_1.rxdata` and so on) it writes on a PC when it saves
beside the game. So a game folder synced between your PC and your phone plays
the same save on both: through Ropeaway on Windows the game saves in its folder
too (see [Where the game saves](#where-the-game-saves) above). If the app can't
write to the game's folder, the save goes to a folder of the game's own in the
app's storage instead.

Played outside Ropeaway on a PC, most fan games save somewhere else: newer
Pokemon Essentials games (version 19 and later) in `AppData\Roaming\<game name>`,
older ones in your `Saved Games` folder. Playing the game once through Ropeaway
on Windows copies that save into the game's folder; or copy its `Game.rxdata`
there yourself.

A save made on Android before this version sits in the top folder of the app's
storage (the fan-game library's file manager shows it): copy it into the game's
folder to keep playing it.

The player `Susanoo` keeps its own saves inside the app for now.

The game runs full screen in landscape, in a part of the app of its own, so a
game that stops never closes Ropeaway. Touch buttons sit over the game, and you
can move and resize them. A controller works as soon as it's connected, in
every game: on `mkxp-z` its buttons press the keys the desktop presses
(`A` confirms, `B` goes back, `START` opens the game's menu, `X`, `Y`, `L`
and `R` are the game's other buttons), and the D-pad and the left stick
move you, one direction at a time with the stick. A few games open their
menu with `A` instead of `B`: that is the game's own choice, the same on a PC. An older game that names
other keys for one of its buttons (Awakening's `X`, `Y` and `Z`, Empire's
`R`, Opalo's `A`) takes the controller's button for it too, so `R3` opens
Awakening's quick save. With the companion's
panel open, the D-pad and the stick scroll the panel instead. On
`mkxp-z` a game with English text starts in English the first time, as on
Windows (see [Languages](#languages)).

### Two players

Each game can play on one of two players. Long press a game and pick
`Play with mkxp-z` (the default) or `Play with Susanoo`; a tap plays it with
the one you picked last, and the game's line says `Susanoo` when that's its
player.

On Susanoo, the buttons at the top right are:

- `Party`: a panel at the side with your party, bag, money, badges and dex
  count, for games made with Pokemon Essentials. In a battle it also shows the
  battle's choices and your moves; tap one to pick it. The Back button opens
  and closes it too.
- `>>`: fast forward (3x), and back.
- `Pad`: shows or hides the touch buttons.
- `Quit`: leaves the game. Save in the game first.

### The companion on Android

On `mkxp-z` a game made with Pokemon Essentials gets the companion the wings
show on Windows, in a panel that slides over the right side of the game:

- `PARTY`: your party with its HP, the place you're in with its wild Pokemon,
  your badges, money and play time, and the types your party is weak to. In a
  battle it starts with the foe's card, what the foe is weak to, your moves
  tagged `Strong`, `Weak` or `No effect`, and how many of a trainer's team are
  still standing. Before the story gives you your first one, it shows the place
  you're in with its wild Pokemon and `No party yet`; `Waiting for the
  game` is only for the moment before the game first reports.
- `BAG`, `DEX` and `GUIDE`: the same pages as the `GAME MENU` on Windows, with
  the area you're in first in `GUIDE`. They fill in a few seconds after you
  load a save.

To open it, tap the round button with an arrow at the top of the screen, next
to the menu button, and tap `X` to close it. The two buttons look alike and fade
when they're over the game's picture. Where the screen has room above the
picture, as on a phone held upright, they're shown clearly instead. A small dot
on the companion's button means it has something new, and it goes once you've
opened the companion. With a controller, `SELECT` opens and closes it. While it's
open, `L` and `R` (or left and right) turn its pages, up and down scroll, `B`
closes it, and the game doesn't get your buttons. The Back button closes it
too.

The panel wears your look (`STICKER`, `HANDHELD` or `NIGHT TRAIL`). With one of
the older themes it wears `STICKER`.

### Two screens on Android

On a device with two screens (the AYN Thor, the Retroid Pocket Duo) the
companion has the second screen to itself, all the time, and the game gets the
whole main screen, with no wings and no companion button. Tap the pages on the
second screen, or press `SELECT` to steer them with your controller: a line
goes around the companion, `L` and `R` turn its pages, up and down scroll, and
`SELECT` or `B` gives the buttons back to the game. On `Susanoo` its own panel
(party, bag and the battle's choices) moves there too.

With `SINGLE SCREEN` on in `SETTINGS` > `SCREEN`, the game and its companion
stay on one screen, as below. A game with no companion leaves the second screen
free.

### Wings and full screen on Android

A game with the companion is laid out the way Windows lays it out, in one of
three views. The companion's `VIEW` row, under its tabs, shows the three, with the
one you're in lit; tap another to change. With a controller, the `DISPLAY
LAYOUT` hotkey (`R3` unless you changed it in `HOTKEYS`) does the same, and the
game doesn't get that button. The view you pick is kept for every fan game.

- `Wings` (the first choice): the game sits between two wings. The left one is
  your party, the right one shows where you are with its wild Pokemon, your
  badges, money and play time and the types your party is weak to, and in a
  battle the foe's card, your moves and how many of a trainer's team are
  left. Until the story gives you your first one, the left wing says `No party
  yet`. On a phone held sideways the game is as tall as the screen; on a
  tablet it gets a little smaller so the wings have room. Held upright there is
  no room for wings, and the game fills the width.
- `Full screen`: on the map the game fills the screen, with no wings. In a
  battle, or a scene that isn't the map, it goes back between the wings, and
  fills the screen again when you're back on the map.
- `Panel only`: the game fills the screen, and the companion is only in its
  panel.

The wings are drawn under the touch buttons, so the buttons stay where you put
them. The panel opens over the game in every view.

### Zoom on Android

On `mkxp-z` a game made with Pokemon Essentials zooms the way it does on
Windows (see [Zoom, fast forward and instant text](#zoom-fast-forward-and-instant-text)):

- A controller's `L2` shows more of the map around you (zoom out) and `R2` shows
  less (zoom in): 67%, 80%, 100%, 133% and 200%. While the companion panel is
  open, `L2` and `R2` turn its pages instead.
- With the touch buttons, the two magnifying glass buttons do the same: the one
  with a minus zooms out, the one with a plus zooms in. They start beside `L`
  and `R`, and you move, resize or delete them like the other touch buttons
  (the menu's `Edit touch controls`). Deleted, they stay away; `Add` brings
  them back (`Zoom out` and `Zoom in` in its list).
- The menu (the button at the top of the screen) has a `View` part with
  `Wide view`, `Zoom in`, `Zoom out` and `Shiny odds`.
- The zoom is used on the map only. A message, a menu or a battle shows at the
  game's own size, and your zoom comes back a second after it ends. If a game's
  own events keep taking the zoom off, the app turns zoom off for the rest of
  that play and says `ZOOM OFF` under the menu button.
- For a moment after you change it, the zoom shows under the menu button
  (`ZOOM 133%`).
- As on Windows, Reborn, Desolation and Rejuvenation zoom out to 80% at most.

- `Wide view` (in the menu's `View` part) widens the game on the map to the
  shape of its room on the screen: between the wings, or the whole screen in
  `Full screen`. You see more of the map left and right, where the game's own
  4:3 picture had black bars beside it. Menus, messages and battles keep the
  game's own shape in the middle. For a moment after you turn it on, the zoom
  shows under the menu button with `WIDE` beside it (`ZOOM 100% WIDE`).
- As on Windows, Reborn, Desolation and Rejuvenation widen only as far as an
  RPG Maker XP screen, with black bars beside it.

Your zoom and `Wide view` are kept for each game for next time.

- `Shiny odds: normal` steps through `1 in 4096`, `1 in 1024`, `1 in 512`,
  `1 in 128` and on down to `1 in 1` each time you tap it, as `SHINY ODDS` does in the Windows game
  menu. It's kept for every fan game, and starts as the app's own `SHINY ODDS`.

### Older fan games on Android

Fan games made with older Pokemon Essentials (Awakening, Bushido, Empire, GS
Vitro, Insurgence, Opalo, Realidea, Africanvs and others of their age) were
written for an older version of the language RPG Maker games are scripted in.
The app tells them apart by the game's own program and gets their scripts ready
for its player as the game starts, so they play on `mkxp-z` like the newer
games, with the companion. You don't have to do anything; the first seconds of
the start take a little longer while the scripts are read.

They save next to `Game.ini` like the others. If the app can't write to the
game's folder, they save in a folder of the game's own in the app's storage,
and a save already in the game's folder is copied there the first time (the one
in the game's folder stays as it was).

Some of them (GS Vitro, Realidea) never set the size of their own picture, so
the app sizes the player to the game before it starts and the game fills the
screen.

GS Vitro asks, each time it starts, whether to open its web page for a newer
version: pick `Non` to go on. Its name screen is a grid of letters you pick with
the D-pad and `C`, and `B` opens its menu, with its save. It keeps each game in
a save slot of its own (`Game_2.rxdata` for the second, and so on) next to
`Game.ini`.

Realidea waits on its first screen until you press `C`. Its name screen reads
letters from a keyboard, so the `C` button types a "c" there; type the name
with a keyboard and hold Enter to confirm. The `A` button opens its save
screen, and `B` its menu.

Insurgence, made for the original RPG Maker XP player, needs nothing else on
Android: no other game has to sit next to its folder, as it does on Windows.
Its flying maps are drawn flat, as on Windows. Each time it starts it says
some fonts are missing and asks you to copy them in Control Panel; press `C`
to go on (its text still uses the game's own font). Its name screen reads
letters from a keyboard, so the `C` button types a "c" there: type the name
with a keyboard and press Enter.

Empire shows a picture of its controls as a new game begins: press `B` to
close it, as the picture says. Its name screen opens the phone's keyboard;
type the name and confirm with the keyboard's Enter key. Its story opens with
long talks: hold `B` to hurry the text along. `B` opens its menu, with
its save, and `Quit Game` there takes you back to your library. It saves next
to `Game.ini`.

Bushido checks your phone's graphics chip as it starts and, on many phones,
would close at once. The app lets it go on, so you don't have to do anything.
Bushido's name screen opens the phone's keyboard: type the name, take a
letter back with its delete key, and press its Enter key to confirm. `B` opens
the game's menu, with its save. The battle at the end of its opening uses
creatures the story lends you: the companion shows them as your party while
you have them. It doesn't ask to install its fonts on Android: the
game's own fonts are used.

Awakening asks for its language (English or Spanish) the first time it
starts and keeps your choice. Its first text box closes with `B`. Its name
screen opens the phone's keyboard: type the name, take a letter back with its
delete key, and press its Enter key to confirm (a controller's `A` confirms
too). `B` opens its menu, with its save, and it saves next to `Game.ini`.

Opalo asks for its language (Spanish or English) each time it starts. Its
name screen reads letters from a keyboard too: type the name with a keyboard
and press Enter. A small file it writes as a new game begins (which save you
played last) goes to the game's save folder in the app when its own folder
can't be written.

Africanvs asks for its language (Spanish or English) the first time it
starts and keeps your choice: English is picked to begin with, so press `A`.
On its title, press `A` where it says to press Enter. `B` or `START` opens its
menu, with its save, and it saves next to `Game.ini`. The game's own save
screen and some of its place names stay in Spanish, as the game wrote them.

### Games checked on Android

Each game below was started in the app on `mkxp-z`, from a copy of its
folder, on an Android emulator (not yet on a phone). `Plays` means it went
from its title screen into a new game or a save with the touch buttons, and
the companion read it. In the last sweep each game also loaded a save onto
its map, walked, saved from its own menu and loaded that save back.

| Game | On Android |
| --- | --- |
| Fire Ash | Plays: a save loads onto the map, you walk, save from its menu and load that save back; `BAG` and `GUIDE` fill in |
| Tectonic | Plays: a new game starts; a save loads onto the map, you walk, save from its menu and load that save back |
| Desolation | Plays: a new game starts; a save loads onto the map, you walk, save from its menu and load that save back |
| Eon Guardians | Plays: a save loads onto the map, you walk, save from its menu and load that save back. `A` opens its menu. A save made on Android before version 0.4.93 keeps the far too long play time it shows; the app doesn't change your saves, and from now on the time counts right |
| Indigo | Plays: a new game starts, in English; a save loads onto the map, you walk, save from its menu and load that save back. Its play time is as for Eon Guardians |
| Itinerant | Plays: a new game starts; a save loads onto the map, you walk, save from its menu and load that save back. `A` opens its menu |
| Keishou | Plays: a new game, a save, and that save loaded back; your party, the place, `BAG`, `DEX` and `GUIDE` fill in. You type names with the phone's keyboard and confirm with its Enter key. To bring a PC save, copy `Keishou.rxdata` with `File A.rxdata`: the game's load screen reads both |
| Reborn | Plays: a new game starts; a save loads onto the map, you walk, save from its menu and load that save back. Zoom with `L2` / `R2` and the touch zoom buttons, back to the game's size in its menu |
| Rejuvenation | Plays: a new game starts; a save loads onto the map, you walk, save from its menu and load that save back; its `Updates` line reads `Up to date` (see below) |
| Floral Tempus | Plays: a new game starts; a save loads onto the map, you walk, save from its menu and load that save back. `A` opens its menu |
| Giovanni Origins | Plays: a new game starts; a save loads onto the map, you walk, save from its menu and load that save back. `A` opens its menu |
| Reminiscencia | Plays: a new game starts, in English; a save loads onto the map, you walk, save from its menu and load that save back. Its download has the game one folder down: copy that inner folder |
| Insurgence | Plays: a new game onto its first maps, a save, and that save loaded back; your party and the place fill in. See [Older fan games on Android](#older-fan-games-on-android) |
| Opalo | Plays: a new game, a save, and that save loaded back, filling the screen; the place fills in. Zoom with `L2` / `R2` and the touch zoom buttons, back to the game's size in its menu. See [Older fan games on Android](#older-fan-games-on-android) |
| Realidea | Plays: a new game onto its first map, in English, a save, and that save loaded back; the place fills in (the party shows once the story gives you one). See [Older fan games on Android](#older-fan-games-on-android) |
| GS Vitro | Plays: a new game, a walk over its first maps, its menu, a save, and that save loaded back, filling the screen; the place, `BAG`, `DEX` and `GUIDE` fill in (the party shows once the story gives you one). See [Older fan games on Android](#older-fan-games-on-android) |
| Empire | Plays: a new game, a walk over its first two maps, its menu, a save, quitting, and that save loaded back; the place, `BAG`, `DEX` and `GUIDE` fill in (the party shows once the story gives you one). See [Older fan games on Android](#older-fan-games-on-android) |
| Bushido | Plays: a new game onto its first maps, a walk, its menu, a save, and that save loaded back; the place, `GUIDE`, the battle and the party fill in. See [Older fan games on Android](#older-fan-games-on-android) |
| Awakening | Plays: its language menu and title filling the screen, a new game onto its first map, a walk, its menu, a save, quitting, and that save loaded back; `BAG`, `DEX` and `GUIDE` fill in (the party shows once the story gives you one). Its name screen opens the phone's keyboard: see [Older fan games on Android](#older-fan-games-on-android) |
| Africanvs | Plays: its language menu, its title filling the screen, a new game onto its first map, in English, a walk, its menu, a save, quitting, and that save loaded back, all with a controller; the place fills in (the party shows once the story gives you one). See [Older fan games on Android](#older-fan-games-on-android) |

Rejuvenation's main menu starts with an `Updates` line. On Android it
always reads `Up to date`, and picking it tells you the game is up to date.
The game's own updater would download a patch into the game's folder and
then close the game, so the app keeps it from doing that, without changing
any of the game's files. To update Rejuvenation, put a newer copy of the
game in your folder.

For now on Android:

- If a game's `Game.ini` is broken, the app writes a fixed one into the game's
  folder and keeps the old one as `Game.ini.orig`.
- A game whose `mkxp.json` or title has a letter outside plain English in it
  (an accent in its title, say) starts as any other: the player reads those
  letters as they are.
- A game whose scripts are loose files in its `Data` folder (Reminiscencia) is
  checked through those files too, so its calls to Windows get safe answers.

### When a game stops with an error on Android

When a game's own scripts stop with an error, the game doesn't just close: a
screen over it says what went wrong, the way the game's message box does on a
PC. Its first line names the script, the line and the kind of error
(`Script 'Main' line 1: TypeError occurred.`), then comes the game's own
message and the first lines of where it happened. Press `A` or tap the screen
(Back works too) and the game closes, back to Ropeaway. Some games first show a
short box of their own with the same first line: press `OK` there and the full
screen follows.

Many games catch their own errors and show them in a message of their own
(`Exception: TypeError`, `Message: ...`, "This exception was logged in
errorlog.txt"). Press `OK` there and the same screen follows, then the game
closes the same way. On a PC some of these games stay on their last picture
after the message so that `F12` can start them again; on Android there's no
`F12`, so the screen closes the game instead of leaving it frozen.

The same text is saved in a file named after the game's folder,
`<game>-error.log`, beside the game's saves: next to the game's folder when it
saves in its own folder (`FanGames/My Game-error.log` for a game in
`FanGames/My Game`), else next to the game's save folder in the app's storage.
Send that file when you tell us about the game. A game you quit yourself shows
nothing.

## When something goes wrong

- **The game isn't in the list.** Check that its folder has a `Game.ini` and
  the game's program, and that it's no more than three folders below the folder
  you added.
- **The wings are empty.** The game hasn't started your adventure yet; they fill
  in once you're playing.
- **A game closes on Android with an error screen.** Its `<game>-error.log`
  beside the game's saves has the whole text: send it with the game's name (see
  [When a game stops with an error on Android](#when-a-game-stops-with-an-error-on-android)).
- **A game lags or its cursor skips rows with the controller.** Play it for a
  minute, close it, and send `pokedaisy.log` from Ropeaway's folder. Its
  `PC companion: stats` lines say how fast the game ran and how it read your
  buttons.
- **The game asks to close and doesn't.** Pick `END IT` when Ropeaway asks; you
  lose anything you haven't saved.

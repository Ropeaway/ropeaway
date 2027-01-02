---
title: Windows handhelds and PCs
summary: Run the Linux host's Ropeaway on a Windows handheld or PC from a portable zip, with your own games and saves.
section: start
order: 91
keywords: [battle button look, redrawn, game art, low row, filter, built on, base game, fakemon, new creatures, release, beta, demo, play status, clear all, phone as a second screen, tablet, browser, qr code, scan, local network, wifi, wi-fi, same network, lan, firewall, auto, auto companion, unknown hack, hack not supported, not a version the companion knows, any hack, rom hack party, copy team, copy as showdown, export team, clipboard, native 3ds, zakuro, 3dsrecomp, recompiled, native code, windows, combo, combos, key combo, button combo, shortcut, shortcuts, keyboard shortcuts, ff faster, ff slower, zoom toggle, leave fullscreen, hotkeys.ini, pc, ropeaway, name, rename, about, 3ds, nintendo 3ds, resume 3ds, continue where you left off, 3ds companion, gates to infinity, super mystery dungeon, azahar, citra, .3ds, .cci, decrypted, encrypted, x and y, omega ruby, alpha sapphire, sun and moon, x legacy, y legacy, circle pad, zl, zr, app theme, themes, look, showcase, carousel, retro, classic, console home, 16-bit, scanlines, clock, docked, dock, tv, television, couch, tv safe area, overscan, cut off edges, ui size on tv, big screen, big picture, playnite, launchbox, --docked, --handheld, stylus, right stick, pointer, 4k, uhd, 2160p, 1440p, high dpi, hidpi, display scale, ui size, too big, smaller, wing room, stretch, update, updates, check for updates, new version, rog ally, legion go, onexplayer, steam deck, portable, zip, exe, sdl, controller, fullscreen, full screen, f11, alt+enter, borderless, windowed, button layout, xbox, nintendo, a and b swapped, hotkeys, paddles, back buttons, guide, home button, share, screenshot, controls, touch, touch screen, mouse, tap, game touch, orientation, portrait, landscape, rotate, rotation, flipped, upside down, vertical screen, companion view, battle wings, side panel, glass drawer, step back, nds, ds, nintendo ds, melonds, touch screen, mouse, ds layout, touch window, second monitor, second screen, pop out, one screen, picture in picture, touch in wing, stacked, side by side, large + small, shader, shaders, xbrz, sharp, colors, colours, handheld, oled, dim companion, black panels, brightness, bezel, bezel bars, bezel style, glow, zoom in, zoom out, remap, r3, view, game folders, roms folders, roms-folders.txt, other folders, emulation folder, retroarch, saves beside games, save next to game, sav, time of day, night, berries, plant pots, heartgold, soulsilver, black, white, black 2, white 2, patch a rom, bps, patch, rom hack patch, makeover, day and night, trade saves, trade, trading, here, quick bag, save state button, close game, zoom percent, light mode, dark mode, sun, moon, theme button, layout, top bar, bottom bar, right wing, party types, next leader, level cap, area encounter, caught and seen, tip or weaknesses, retroachievements, achievements, cheevos, sign in, sign out, account, battle top bar, battle bottom bar, battle right wing, foe ivs, switch to, foe team, best matchup, catch chance, physical, special, accuracy, filter, lcd, lcd paper, scanlines, crt, subpixel, grid, gba colors, audio effects, equalizer, link play, link cable, cable club, start link, add a game, add any item, add an item, search by name, bag editor, items, balls, tms, friendship, pp boosts, pp, exp, experience, legal, legality, contest stats, beauty, cool, cute, smart, tough, sheen, ready to evolve, evolve, evolution, learnable moves, learnset, search all moves, egg moves, presets, sets, import sets, paste set, showdown, smogon, competitive, battle ready, button prompts, shapes, cross, circle, square, triangle, per game buttons, game buttons per game, language, translation, translated, french, german, italian, spanish, portuguese, brazilian, francais, deutsch, italiano, espanol, portugues, menus in my language, tips, feature tips, tip card, no thanks, try it, collection, all my pokemon, every save, find a pokemon, shiny only, my look, app background, companion background, side bars, my pictures, left bar, right bar, wallpaper, background picture, own picture, custom background, my themes, create a theme, add a theme, edit theme, theme file, json, export theme, delete theme, window tint, text color, second color, own theme, custom theme, my fonts, add a font, font type, font, fonts, ttf, otf, truetype, opentype, typeface, own font, custom font, remove font, letters, customize, customise, personalize, personalise, make it yours, wizard, walkthrough, look setup, see before, see after, undo all, all set, keep your changes, mystery dungeon, pmd, rescue team, red rescue team, dungeon floor, belly, iq, job list, bulletin board, toolbox, rank points, ds resolution, upscaling, upscale, internal resolution, sharper 3d, jagged, hd, opengl]
---

The Windows version is the [Linux host](linux.md) built for Windows: the same
emulator, quick menu, HUD and companion, on a Windows handheld (an ROG Ally, a
Legion Go, a OneXPlayer) or any PC. It plays Game Boy, Game Boy Color and Game
Boy Advance games you own, and Nintendo DS games (below), all from one download. It is early, like the Linux version, so keep a copy
of your saves. [Desktop and Android compared](android-parity.md) lists what it
shares with the Android app and what it doesn't have yet.

The desktop program is called Ropeaway, and its icon is the Ropeaway logo: a
handheld in a cap, held in a lasso. It began as a fork of PokeDaisy and
still carries a lot of PokeDaisy's work: the About box and [Credits](https://github.com/otherwurld/ropeaway/blob/main/docs/CREDITS.md)
give credit to whoever made each part. If you had a PokeDaisy desktop build before, it updates
itself to Ropeaway (see [Updates](#updates)).

## Install it

There is no installer. Download `Ropeaway-<version>-windows-x86_64.zip` (for example `Ropeaway-0.1.0-windows-x86_64.zip`) from the
[Releases page](https://github.com/otherwurld/ropeaway/releases) (the top `ropeaway-v` one: desktop builds are a beta, marked pre-release), unzip it anywhere you can write to (your Documents folder is
fine, `Program Files` isn't), and you get:

- `Ropeaway.exe` and `SDL2.dll`, which must stay side by side
- a `DATA` folder with `roms`, `saves` and `states` in it
- the licenses and this program's source record

Put your `.gba`, `.gbc`, `.gb` and `.nds` files in `DATA\roms`, then open
`Ropeaway.exe`. It lists your games; pick one with the D-pad and press A.
Everything the program writes stays in that `DATA` folder, so you can move the
whole folder to another PC or a memory card.

The game list shows each game by its own name, the way the Android app's
library does: a file's region and dump tags, version numbers, underscores and
dashes are left out, the game's own spelling is used, and "Pokémon" goes first.
Your files keep their names.

## Launch splash

When Ropeaway opens to your game list, its logo shows first for about a
second and a half: a rope ring draws itself round it, red over the top and
white round the bottom, and the logo pops in. It wears your `APP THEME`'s
colours (`NIGHT TRAIL` dims it). Press any key or button, click or tap to skip
it. With `REDUCE MOTION` on, the finished picture shows for a moment instead.
A game started straight from a shortcut or a launcher skips it.

## Home

With one of Ropeaway's own looks (`STICKER`, `HANDHELD` or `NIGHT TRAIL`) and
`LIBRARY VIEW` on `THEME'S OWN` or `SHELF`, the game list opens on `HOME`,
drawn sharp at your screen's own resolution in the look's own font.

- **The top card** shows the game you're on: its box art, console and kind,
  when you last played it, its tags, where its save is with a rope that fills
  as you earn badges, its three save slots and one row of buttons:
  `Play`, `Edit save`, `Box art` and `Back up`.
- **Game info**: every game Ropeaway supports has an entry, so the top card
  also shows the game's region, who made it (for a romhack or fan game), a
  few sentences about it, and tags for how hard it is (`Hard`, `Hardcore`),
  which creatures it has (`Realmon` for only official ones, `Fakemon` for all
  new ones, `Mixed`) and what stands out (`New region`, `QoL`, `Villain side`
  and so on). A file name with a version in brackets, such as
  `Generation 3 Evolved (v1.1.3)`, still finds its entry.
- **The shelves** under it: `Keep playing` (the games you played, the last
  one first), `Favorites`, then one shelf a group (a console by default, see
  [Sort and group](#sort-and-group)). Each shelf ends in `Show all`, also
  on the right of its title: it opens that shelf's games in `Grid` or `List`
  (whichever you used last), in the same order, scrolled to its group.

Move along a shelf with left and right, between shelves with up and down. Up
from the first shelf reaches the buttons, up again the save slot cards. `A`
plays the game, or presses the button you're on; on a slot card it opens
`SAVE SLOTS` so you can switch to it safely. `Back up` copies the save now
into its backups (nothing is copied when it hasn't changed since the last
one). `X` opens the game's options, `Y` `SETTINGS`, `START` `SEARCH`, and `B`
goes back down to the shelves, then leaves. With a mouse or a touch screen,
click a cover to pick it and click it again to play, or click a button or a
slot card. `SELECT` or `RT`, or `Grid` in the `View` switch at the top, switches to
`GRID`; `LT` goes back a view.

A row of category pills sits over the hero: `All`, `Play order`, then each
console you have games for, `RPG` (the PC fan games), `ROM hacks`,
`Originals` and `Favorites`, each with how many games it holds. Press `LB` or `RB` (the shoulders, not the triggers) to step
through them, or tap or click one: the shelves and the hero then show only
that category. The same pills are in `Grid` and `List`, and the one you pick
stays picked when you switch views.

`Play order` shows your games in the play order in use, a shelf a phase: each
phase on a band of its own colour with how many of its games are done and why
they come there, each cover numbered with its place. It opens on the game
you're playing in the order, the card says which game comes next, and `Order`
at the top picks another play order. `Originals` shows the official games in
one of three looks, picked with `Look` at the top: `Plain` (your own sort and
group), `By generation` (a shelf a generation, oldest first, each game tagged
with how many of your hacks are built on it) or `Complete` (the same, plus the
main series games you don't have yet, faded and tagged `Not in your folder`).
See [the library's manual](library.md#the-play-order-and-originals-tabs).

### Grid and List

The `View` switch at the top (`Shelves`, `Grid`, `List`, or `SELECT` to go
round them) shows the same games another way, drawn in the same look:

- **`Grid`**: every game as a cover with its name, console and kind under it,
  your collections (`All`, each console, `ROM hacks`...) down the left. Move
  with the D-pad, `LB` / `RB` change the collection.
- **`List`**: your games in a tight list, each with a small cover, its name and
  tags; the game you're on is in a card on the right, with what it is, its
  save, its three save slots and the same `Play`, `Edit save`, `Box art`
  and `Back up` buttons. Right from the list reaches the buttons, left from
  `Play` goes back.

The view you pick is kept (it's `LIBRARY VIEW` in `SETTINGS` > `SCREEN`).

### Sort and group

Beside the `View` switch are three buttons: `Sort`, `Group` and `Filter`.
`Sort` and `Group` open the `Sort and group` card (up from the top row
reaches them with the D-pad):

- **Sort by**: `Name`, `Recently played`, `Platform` (oldest console first),
  `Play order` (the play order in use, see [Play orders](#play-orders)),
  `Difficulty`, `Date added` or `Release` (the year an original came out).
- **Order**: either way round, such as `A to Z` or `Z to A`, `Newest first` or
  `Oldest first`. Games with nothing to sort by (never played, no difficulty
  known) always come last.
- **Group by**: `None`, `Platform`, `Type` (`Original`, `Romhack`,
  `Fan game`; an original whose file name has a revision such as `Rev 1`
  or `v1.1` stays `Original`), `Region` (the first known region of the game, or `New
  regions`), `Status` (the play status you gave each game, in its order:
  `New`, `Up next`, `Playing`, `On hold`, `Done`, `Dropped`), `Built on` (the
  game a romhack is made from), `Fakemon`, `Generation` (an original's) or
  `Phase` (its phase in the play order).

`Filter` opens its own `Filter` card, a row for each thing you can narrow the
list by: `Play status`, `Fakemon` (`No Fakemon`, `Some Fakemon`, `All
Fakemon`), `Built on` (`FireRed`, `Emerald` and so on, the most common
first), `Release` (`Complete`, `Beta`, `Demo`), `Console`, `Type`, `Region`,
`Difficulty`, `Companion` (`Full`, `Partly`, `Play only`) and `Features` (the
game's own tags, such as `QoL` or `Open world`). Each choice shows how many
games it would leave with the rest of your picks, and a row only shows when
your games differ in it. Picks in one row add up (`Harder` and `Hardcore`
shows both); picks in different rows narrow each other. In `Features` a game
needs every tag you pick. `Clear all` at the foot drops every pick. When the
card is taller than the window it scrolls with the D-pad or the mouse wheel.

In `Grid` and `List` each group gets a header with its name and how many
games it holds. The header stays at the top while you scroll through its
group; click it, or press `A` on it, to fold the group away and again to
open it. `Shelves`, `Grid` and `List` each keep their own choice.

Game names are shown whole, on a second line where they need one, and without a leading "Pokemon" (`Pokemon - Emerald` shows as `Emerald`). Your files keep their names.

## The game menu

With one of Ropeaway's own looks, the game menu (`SELECT` and `START` held
together, the controller's Guide button, or Escape) slides in from the right
as a sheet over the paused game, drawn sharp in the look's own font.

- **At the top**: `Paused`, the game's name and where you are.
- **Four tiles**: `Resume`, `Party`, `Save state` (with how long ago you last
  saved one) and `Load state` (how old that state is).
- **Under them**: `Switch game`, `Fast-forward` and `Full screen` (each shows
  `On` or `Off`), `Achievements`, `About Ropeaway` and `Back to games`.

Move with the D-pad, press `A` to choose and `B` to go back to the game.
Saving over a state, loading one and going back to your games ask first on a
small card in the sheet, with `Cancel` picked so a stray press changes
nothing. With a mouse or a touch screen, click a tile or a row. `About Ropeaway`
opens a card with the logo and the credits: who Ropeaway gives credit to for
what, what is Ropeaway's own work, the copyright and license (GNU GPL v3, with
no warranty), where to find the source code and the other licenses, and
PokeDaisy's attribution with its address, `Achievements` and `Switch game`
open a page drawn like `SETTINGS`, and the `Continue where you left off?`
question when a game opens is a card too, with `Continue` picked. The older
looks keep their pixel menu.

## Settings in the new looks

With one of Ropeaway's own looks, `SETTINGS` is drawn sharp in the look's own
font in two panes: the groups (`Screen`, `Library`, `Controls` and so on) down
the left and the picked group's settings on the right, each with its value at
the right and an arrow where it opens a page of its own.

Move with up and down, press `A` to change a setting or open its page and `B`
to go back. `L` and `R` jump a group up or down. Left reaches the `Games` and
`Settings` tabs at the top. With a mouse or a touch screen, click a group to
jump to it or click a setting to change it. A page without groups, and the
lists you pick a value from, show one pane. The settings themselves, and what
each one does, are the same as in the older looks.

## Get started

The first time you open Ropeaway with no games yet, `GET STARTED` walks you
through the choices that matter most, one page each, like the app's first
time setup: `PICK A LOOK` (one of Ropeaway's own looks, `STICKER`,
`HANDHELD` or `NIGHT TRAIL`; the rest of setup wears it at once),
`GAME FOLDERS` (add the folders that hold your games),
`BUTTON LAYOUT`, `FULLSCREEN`, `COMPANION VIEW`, `DS LAYOUT`, `COLORS`
(`OLED` keeps everything around the game black) and `MAKE IT YOURS`, which
opens [`CUSTOMIZE`](#customize) or lets you skip it, then your game list. A picks
a row and moves on, B goes back a page, and each choice is saved as you make
it. `SKIP SETUP` on the welcome page leaves it for later. To see it again, open
`SETTINGS` > `APP` > `RUN SETUP`.

Its pages are drawn in the look you picked, like `SETTINGS`: the page's name
and what it's for at the top, then its choices in a card. `COMPANION VIEW`
and `DS LAYOUT` show a tile for each layout: a small drawing of the screen
with the game as the bright box, its name under it, and `In use` on the one
you have. Move with the D-pad and press `A`, or tap a tile. The same tiles
open from `SETTINGS`.

## Customize

`SETTINGS` > `SCREEN` > `CUSTOMIZE` walks you through how Ropeaway looks, one
question a page, as on Android. With one of Ropeaway's own looks its pages are
drawn in that look, like `SETTINGS`, with `Y` (see before) named at the foot:

1. **`VIEW`**: `RETRO` or `MODERN`.
2. **`THEME`**: `THE LOOK'S` (the companion wears the `APP THEME`'s colours) or a theme of your own.
3. **`DARK MODE`**: `OFF`, `ON`, or `AUTO` to follow your computer.
4. **`FONT TYPE`**: `PIXEL`, `CLEAN` (easier to read), or a font you added, and `ADD A FONT`.
5. **`UI SIZE`**: `SMALL`, `MEDIUM` or `LARGE` (`UI SIZE ON TV` while
   docked).
6. **`APP BACKGROUND`**: `DEFAULT`, your picture, or `ADD A PICTURE` to pick
   one.
7. **`COMPANION BACKGROUND`**: the same, or `SAME AS APP`.
8. **`APP THEME`**: `STICKER`, `HANDHELD` or `NIGHT TRAIL`.

The choice you're on shows at once on the page itself, so move UP and DOWN to
try each one. `COMPANION BACKGROUND`'s page shows that picture behind it, the
way the companion will. Press A to keep the choice and go on (the one already on
is where you start, so A all the way through changes nothing), B to go back a
page, and Y (`SEE BEFORE`) to look at the page as it was, then Y again
(`SEE AFTER`). Each choice is saved as you make it.

`ALL SET` at the end lists what you changed, each with what it was. `KEEP IT`
keeps it all and `UNDO ALL` puts everything back as it was. B on the first page
leaves, and asks first whether to keep your changes. Pictures and fonts you
added stay in `MY LOOK` either way. The game's own screen settings (`SIDE BARS`,
`HUD`, shaders), the companion's `TAB BAR` and `HOME TAB` stay in their usual
places, since they depend on the game.

## App theme

`SETTINGS` > `SCREEN` > `APP THEME` changes how Ropeaway looks outside a game:
the game list's layout and the windows of its menus. `DARK MODE` (the moon or
sun in the bar) still picks the light or dark side of each theme. PokeDaisy's
colour and holiday themes are gone: if you wore one, the companion follows the
look now.

Inside a game the companion wears the same look while `THEME` is on `THE
LOOK'S` (the default): its tabs, its `SETTINGS` and its questions (such as
`PLAY WITHOUT SPOILERS?`) are the look's rounded cards, rims, picked row and
page, as in the game list's `SETTINGS`. Its letters are the look's own font too
(round letters for `STICKER`, pixel letters for `HANDHELD`, plain letters for
`NIGHT TRAIL`) while `FONT TYPE` is on `PIXEL`; a font of your own from `MY
LOOK` still wins. Pick a theme in `THEME` (one of your own, or a look by name)
to get the pixel windows and `VIEW` back. Game Boy games keep their own black
and white windows.

There are three, all Ropeaway's own, and `STICKER` is the default. The older
themes (`CLASSIC`, `SHOWCASE`, `CAROUSEL` and `RETRO`) are gone: if you had
one, you get `STICKER`, and `LIBRARY VIEW` still lays your games out as a
shelf, a grid or a list.

- **`STICKER`**: Ropeaway's own look, in the colours of its logo. Cream tiles
  with dark ink rims on a sage green page (a deep moss when it's dark), with the
  cap's red on the button you're on. It opens on `HOME`.
- **`HANDHELD`**: Ropeaway's own look, a purple shell round green screen
  windows with dark ink, like the handheld in the logo. It opens on `HOME`.
- **`NIGHT TRAIL`**: Ropeaway's own look for playing in a dark room. A dim,
  warm near black with soft tan words and an amber focus, and nothing bright or
  white anywhere. It stays dark even with `DARK MODE` off, and opens on `HOME`.

Every menu outside a game wears the theme too, wherever it opens from: the
game list, a game's menu or `SETTINGS`. That covers `MY LOOK`, the lists you
pick from, the short waits, and the keyboard you type a name, a key or a search
on. The keyboard shows its field and keys in the theme. Press `A` on a key,
tap it, or just type on your own keyboard.

In every theme `A` plays, `X` opens the game's options, `LB` and `RB` change
the collection, the mouse wheel or a drag scrolls, and a tap on a game plays
it. With `UI SIZE` on `LARGE` everything grows, and the row keeps the game
you're on in view.

## Library view

`SETTINGS` > `SCREEN` > `LIBRARY VIEW` picks how the game list lays out your
games, whatever the `APP THEME`:

- **`THEME'S OWN`** (the default): the layout the `APP THEME` comes with.
- **`SHELF`**: the game you're on large at the top, your games in one row of
  covers along the bottom.
- **`GRID`**: tiles in rows, with each game's name, tags and support.
- **`LIST`**: your games by name in a window, the one you're on with its art
  and tags in a window beside it.

On the game list, `SELECT` (`BACKSPACE` on a keyboard) switches between
`SHELF`, `GRID` and `LIST` straight away and keeps your choice. Every view
wears the `APP THEME`'s colours.

## Shelf look

`SETTINGS` > `SCREEN` > `SHELF LOOK` picks how `HOME`'s shelves show your
games:

- **`COVERS`** (the default): each game's box art, as always.
- **`CARTRIDGES`**: each game stands on a wooden plank as its console's
  cartridge, with its box art as the label. Game Boy games are tall carts,
  Game Boy Advance games are wide carts, DS games are small cards (3DS cards
  have a little tab on the corner) and PC fan games are a disc in its case.
  The game you're on lifts off the plank. The carts are shorter than covers,
  so more shelves fit under the game's card.

`GRID` and `LIST` stay as they are. Sort, group, filter and `Show all` work
the same in both looks.

## View

`SETTINGS` > `SCREEN` > `VIEW` picks the companion's look, as on Android:

- **`RETRO`** (the default): the pixel windows of the Game Boy Advance games.
- **`MODERN`**: a smooth, modern look. White cards with a thin rim, larger
  round corners and a soft shadow sit on a pale page with a blue and a coral
  glow, and text has no shadow. In `DARK MODE` the cards and the page are deep
  blue slate.

`VIEW` is in the game list's `SETTINGS` and in the companion's, and the two are
the same setting. While `THEME` is on `THE LOOK'S` the `APP THEME`'s own cards
dress the companion instead (see [App theme](#app-theme)), so `VIEW` takes effect once
you pick a theme in `THEME`. It dresses the companion in every game but the Game Boy ones,
which keep their own black and white windows. Outside a game the `APP THEME`'s
own windows dress the menus. The party and the bag still show the game's own art, and
`THEME`'s colours don't change `MODERN` yet.

## My look

`SETTINGS` > `SCREEN` > `MY LOOK` puts your own pictures in Ropeaway, as on
Android:

- **`APP BACKGROUND`**: a picture behind the game list and its menus.
- **`COMPANION BACKGROUND`**: a picture behind the companion's tabs, in a
  game. `SAME AS APP` uses the app's picture there too.
- **`SIDE BARS`**: what fills the room left and right of the game when it
  doesn't fill the screen. `DEFAULT` is the look's own colour, `BLACK` is
  black, and `MY PICTURES` shows your `LEFT BAR` and `RIGHT BAR` pictures,
  each cut to fill its side.

Pick a row, then `CHOOSE A PICTURE` to find one on your computer, or drop a
picture on the window to use it for the row you're on. PNG, JPEG, GIF (its
first frame) and BMP pictures work, from 16 pixels a side up to 8192, and up
to 40 MB. A picture is checked before it's kept, and kept in `DATA\look`, so
the file you picked can move or go. `REMOVE PICTURE` takes one away. Each
picture fills its place, cut to its shape from the middle, and in
`DARK MODE` it shows a little darker so the windows over it stay easy to
read.

In a game, the companion's `SETTINGS` > `SCREEN` has `SIDE BARS` and
`COMPANION BACKGROUND` too, to switch between the pictures you've added. DS
games keep their own look for now.

### My themes

The `MY THEMES` group on the same page makes themes of your own, which then
sit in `SETTINGS` > `SCREEN` > `THEME` after `THE LOOK'S`:

- **`CREATE A THEME`** starts one named `MY THEME` in the colour of the theme
  you're wearing, wears it, and opens it to edit.
- **`ADD A THEME`** takes a theme file someone shared (a `.json` file), checks
  it, keeps a copy in `DATA\look\themes` and wears it. You can drop a theme
  file on the window too.
- Each theme of yours has a row (`WORN` on the one you're wearing). Pick it to
  edit it: `NAME`, `COLOR` (a ready colour or `TYPE A COLOR`, like `3D6FE0`),
  `WINDOW TINT` (how much the windows take the colour, `0` for plain grey),
  `TEXT COLOR` (`AUTO`, `THEME COLOR` or one you pick) and `SECOND COLOR` (the
  title bars and tabs, `SAME AS COLOR` by default). Every change is kept and
  shows at once. `WEAR IT` puts it on, `EXPORT` saves its file in a folder you
  pick to share or take to another PC, and `DELETE THEME` takes it away (the
  app's own theme comes back if you were wearing it).

You can keep 7 themes of your own. A theme works out its windows from its
colour the way the app's own themes do: values and section titles in the
colour, a lighter one in `DARK MODE`, and the greys leaning to its colour as
far as `WINDOW TINT` says. Names are kept in capitals, up to 20 letters, and a
name that's already taken gets a number.

### My fonts

The `MY FONTS` group puts the app's words in a font of your own:

- **`ADD A FONT`** takes a TrueType or OpenType font (`.ttf` or `.otf`, up to
  10 MB) from your computer, checks it, keeps a copy in `DATA\look\fonts` and
  puts it on. You can drop a font file on the window too. A font with the same
  file name as one you added replaces it.
- **`FONT TYPE`** picks the font: `PIXEL` (the app's own), `CLEAN` (a font made to be easy to read, built in) or one you added.
- Each font you added has a row (`WORN` on the one that's on), with `WEAR IT`
  and `REMOVE FONT`. Removing the font that's on puts `PIXEL` back.

Your font is drawn in the app's crisp pixels, sized so its capitals stand as
tall as the app's own, so every window still fits. Bold fonts and fonts made
for screens read best this small. Any letter your font doesn't have comes from
`PIXEL`. It shows in the game list's menus, `SETTINGS` and the companion. You
can keep 30 fonts. A file that isn't a font, a font collection (`.ttc`), a web
font (`.woff`) or a damaged font is turned away with the reason.

A theme file is the same as on Android. It needs only a name and a colour,
like `{ "name": "MIDNIGHT", "color": "#3D6FE0" }`, and can also have `tint`
(`0` to `1`), `textColor`, `secondColor`, `darkColor` (the values in `DARK MODE`), `darkTextColor`,
`gameTint` (laid over a game's backdrop, or `null` for none), and Android's
`page`, `darkPage`, `glows` and `fontFile`. Colours are `#RRGGBB`. A file over
16 KB, one that isn't JSON, or one with no name, no colour or a colour that
isn't `#RRGGBB` is turned away with the reason. The desktop doesn't draw
`page`, `darkPage`, `glows` or a theme's own font yet, but keeps them, so a theme you
export gives them back.

## Your game list

Your games open as a grid of box art. `SETTINGS` > `LIBRARY` > `ART STYLE`
picks the tiles' shape: `TALL` (the default) is SteamGridDB's tall 600 x 900
art, and `BOX` is the shape of the game's own box. Art of the tile's shape fills
it edge to edge. Art of another shape is shown whole on a flat, darker matte of
its own colour, so there's never a black bar. Every `APP THEME` uses this shape,
so with `TALL` a game that has only its square box shows it on a matte, and with
`BOX` a game that has only tall art does. Pick the style most of your art has. The
home screen's shelves, grid, list and game card always use the tall 600 x 900 shape, and
show art of any other shape whole on the game's colour. Each game
shows its name (on up to two lines, cut with "..." when it is longer), the
system (`GBA`, `GBC`, `GB` or `NDS`) and `ORIGINAL` or `ROMHACK` on one row, then
its version when the file name has one at the left of the last row and how much
of the companion it gets at the right. Every tile has these in the same places,
so they line up across a row:

- **`FULL`**: every companion tab, including the `DEX`, the `GUIDE` (with
  `NEXT BOSS` and the people and items in `HERE`) and the foe's team in `BATTLE`.
- **`PARTLY`**: the companion, with some of that missing (a hack whose `GUIDE`
  has only its wild creatures is one). Press `X` on the game and pick
  `COMPANION` to see what.
- **`PLAY ONLY`**: the game runs, without a companion.

Move with
the D-pad, the mouse or a finger; `A` or a tap plays, the mouse wheel or a drag
scrolls, and `Y` opens `SETTINGS`. `SORT`, `SYNC BOX ART`, `GAME FOLDERS` and
`SETTINGS` sit in the bar along the top: press UP from the first row to reach
them. The
small button at the bar's right end switches between light and dark: a moon
while it's dark, a sun while it's light. It's the same switch as `DARK MODE` in
`SETTINGS`, and your choice stays through restarts and updates. Ropeaway starts
dark until you pick light. In a game's companion, `DARK MODE` steps through
`OFF`, `ON` and `AUTO`; on `AUTO` Ropeaway follows your system's light or dark
choice and changes with it within a few seconds. Pressing the moon or sun turns
`AUTO` off. The
bar's left end shows the Ropeaway daisy and name (the name steps aside when the buttons need the room); the window's title and
`SETTINGS` > `HOST` still say whether it's the Windows or the Linux build.

`SORT` puts the list in another order, and its button says which one you
picked:

- **`NAME A-Z`** and **`NAME Z-A`**: by the name the list shows.
- **`RECENTLY ADDED`**: the games you added last come first. A game counts as
  added when the list first sees it; games that were already there are ordered
  by when their files arrived.
- **`RECENTLY PLAYED`**: the game you played last comes first, then the ones
  you haven't played yet, by name.
- **`CONSOLE`**: Game Boy, then Game Boy Color, Game Boy Advance, DS and the PC
  fan games, each by name.

Your choice stays through restarts and updates, and the game you had selected
stays selected.

A row of tabs under the bar splits the list into collections: `ALL`, then
`GBA`, `GBC`, `GB`, `NDS`, `3DS`, `RPG` (the PC fan games), `ROM HACKS`, `ORIGINALS`,
`FAVORITES` and `HIDDEN`. Each tab shows how many games it holds, and a tab with none
is left out. Press `LB` or `RB` (`L` or `R` with the `NINTENDO` button layout)
to go to the tab before or after, or tap or click one. To add a game to
`FAVORITES`, press `X` on it and pick `FAVORITE`; `UNFAVORITE` takes it out.
Favorites are kept in `DATA\favorites.txt`.

Games kept in a `.zip` or `.7z` are listed too: the game inside (the first
`.gba`, `.gbc`, `.gb` or `.nds` file) is unpacked once into `DATA\unpacked`,
and that copy is the one you play. The archive itself is never changed. Its
save goes where a save for that game's file name would go. When the archive
holds a new version of the game, the copy is unpacked again the next time the
list loads; anything else in that folder, such as a save beside a DS game,
stays. Each unpacked game takes as much room as the game itself.

To find a game, press `START` or pick `SEARCH` on the bar, type a word or two
of its name and pick `DONE`. Only the games with every word you typed in their
name (or their file's name) stay, in every tab, and the button shows what you
searched for. Capitals don't matter, and a plain e finds an accented one too. On a
keyboard you can also press `/` or `CTRL` + `F` and just type: the list narrows
with each letter, `ENTER` keeps the search and `ESC` clears it. `B` clears a
search, so the whole list comes back before `B` quits.

To keep a game out of the list without touching its file, press `X` on it and
pick `HIDE`. It moves to the `HIDDEN` tab, and nowhere else. Pick it there,
press `X` and pick `INCLUDE` to put it back. Hiding goes by the file, so when
you have the same game twice you can hide one copy and keep the other. The
hidden files are listed in `DATA\hidden.txt`. Nothing is ever deleted or moved.
`HIDE FOLDER` hides every game in the folder the game is in, and in the folders
inside it, games added there later included. On any of them, `INCLUDE FOLDER`
puts the whole folder back.

`SETTINGS` > `LIBRARY` > `HIDDEN GAMES` lists everything you've hidden, each
game and folder with `SHOW`, as on Android. Pick one to put it back in the
list, or `SHOW ALL` to bring them all back. The row says how many are hidden.

`SETTINGS` > `LIBRARY` > `SYSTEMS ON HOME` picks which systems' games the list
shows: Game Boy, Game Boy Color, Game Boy Advance, DS, 3DS and PC fan games, each
with its own switch. Turn one off and its games leave the list, its tab and search
until you turn it on again. Your files and saves stay where they are.

Box art is looked for by itself in the background (`SETTINGS` > `LIBRARY` >
`BOX ART DOWNLOAD`, on): first the libretro thumbnails, which have the original
games, by the file's name and then by the game the file itself says it is (so a
game under a name of your own still gets its box), then SteamGridDB when you add
your own key, which has many ROM hacks. With `ART STYLE` on `TALL` and a key,
SteamGridDB's tall art is looked for first. The box a game had stays in its art
folder as an alternate, and `BOX` still shows it. When you switch to `TALL`, the
list looks for tall art for each game that has none. When nobody has tall art for
a Game Boy Advance game (most ROM hacks), or you have no key, the list makes its
cover from your own ROM: the game's title screen with its logo, its hero, and
the creature from the box of the game it was made from in official artwork,
smoothed so nothing looks blocky. It is saved in the art folder like any other
cover, so a pick in `CHOOSE BOX ART` or a picture of your own replaces it. SteamGridDB's art is only used when its
game has the same name as yours, and only in English, so a hack never gets the
box of a sequel or a spin off. Spaces and "and" don't count, so "Ash Gray" finds
"AshGray" and "Heart and Soul" finds "Heart & Soul". To add one, make a free key on
steamgriddb.com (Preferences, API), copy it, then pick `SETTINGS` > `LIBRARY` >
`STEAMGRIDDB KEY` > `PASTE THE KEY FROM THE CLIPBOARD`. A ROM hack nobody has art
for gets the box of the game it was made from, with the hack's name on an orange
banner across the bottom. A game with no art at all, such as a PC fan game
SteamGridDB doesn't have, shows a title card: its name on a tile in its
console's colour. A fan game's own title screen is never used as its cover.

The art you choose is kept as a plain picture you can see and change yourself.
`SETTINGS` > `LIBRARY` > `BOX ART LOCATION` says where:

- `BESIDE GAMES` (the default): a `boxart` folder in each folder of games. It is
  made only when the first picture is saved there, and it holds only pictures.
- `ONE FOLDER`: a folder you pick, with a folder per console inside it (`gba`,
  `gbc`, `gb` and `nds`). A picture straight in the folder, outside the console
  folders, is used too, unless two consoles have a game of that name.
- `A FOLDER PER CONSOLE`: pick a folder of your own for each console (`GBA`,
  `GBC`, `GB`, `NDS`, `PC GAMES`, `3DS`), anywhere you like. A console you
  don't pick a folder for keeps its art beside its games.
- `NAMES THAT MATCH NO GAME`: lists the pictures in your box art folders that no
  game claims (a typo, or a game file you renamed), so you can rename them.

A picture is named like the game's file without its extension: the art of
`Pokemon - Emerald.gba` is `Pokemon - Emerald.png`. The name the game list shows
works too, for example `Pokemon Emerald.png`, and art the program saves for you
takes the file's name unless you already name that game's pictures another way.
Capital letters don't matter, and the name works with or
without the accent and with or without the "Pokemon " in front. A dash after
"Pokemon" is fine too: `Pokemon - Emerald.png` works. PNG and JPG
files are read (WebP isn't). `Pokemon Emerald 1.png`, `Pokemon Emerald 2.png` and
so on are alternates: you can add your own, and they show up when the program
starts or after `SYNC BOX ART`. When you choose new art, the old picture becomes
the next free alternate, so nothing is ever overwritten. Art you chose in an
older version is copied into the folder once, and the old copy stays in
`DATA\boxart`, where downloads that aren't your choice are kept too.

`SYNC BOX ART` looks for every game at once, with its progress along the bottom
of the screen. `MISSING ONLY` tries the games that have no art yet, even those it
found nothing for before. `ALL AGAIN` looks again for every game and replaces the
art it found before (for a hack that got a new box on SteamGridDB, say). Your own
pictures always stay.

Press `X`, right click or hold a finger on a game for its options:

- **`COMPANION`** says how much of the companion the game gets and, for
  `PARTLY` and `PLAY ONLY`, what's missing.
- **`CHOOSE BOX ART`** shows every cover for the game as a grid, so you can pick
  the one you like. The pictures in its box art folder come first (marked
  `IN FOLDER`: the one the list shows now, marked `Its box art now`, then the
  others), then the cover from
  libretro and the base game's box, then every cover SteamGridDB has for the
  game (with your key), loaded as you scroll. Each tile says where the cover
  comes from and its size. Press `A`, click or tap one to use it: a picture
  from the folder becomes the one the list shows, and its files keep their names;
  any other cover is saved as the new box art.
  Your pick stays, and `SYNC BOX ART` never replaces it. Along the top bar:
  - `SEARCH AGAIN` (or `Y`): type another name, then pick the right game from
    SteamGridDB's list to see its covers.
  - `SHAPE` (or `X`): covers of your `ART STYLE`'s shape only, or every shape.
  - Your pick belongs to the `ART STYLE` you made it in. A game can keep a
    tall pick and a box pick, and each style shows its own.
  - `FROM URL`: use a copied https link to a PNG or JPG, or type one.
  - `FROM FILE`: browse your folders for a PNG or JPG. You can also drop an image
    on the window to set the selected game's art.

  Without a SteamGridDB key the grid shows the libretro covers only, and says
  where to add a key.
- **`INFO`** shows what the list knows about the game: its name (and the
  automatic name under one of your own), console, kind, version, companion
  support, its file and folder, its size, where its save is (or will be), when
  it was added and last played. For a PC fan game it shows the game's folder
  and its own program (`PROGRAM`), both as whole paths. An older fan game that
  plays on another game's player shows that player too (`RUNS ON`). Pick a row to read it whole. When the list has
  the game more than once, `COPIES` lists the other files with their size and
  folder (for a PC fan game, each copy's folder and program), so you can see
  which is which. Pick one and choose `KEEP THIS ONE` to
  hide every other copy, `HIDE THIS ONE`, or `INCLUDE THIS ONE` for a copy
  that is hidden.
- **`STATUS`** says where you are with the game: `NEW`, `UP NEXT`, `PLAYING`,
  `ON HOLD`, `DONE` or `DROPPED` (see [Play status](#play-status)).
- **`WORKS`** lists the game features that work in this game, found in the ROM
  itself: `EXPAND`, `AUTO-RUN`, `INSTANT TEXT`, `REUSABLE TMS` and `DAY AND
  NIGHT`. Pick it to read the whole list. It sits under `COMPANION`, which says
  how much of the companion reads the game. `INFO` shows it too. A game with
  none of them (a DS or 3DS game, or a PC fan game) has no `WORKS` row. Inside a
  game, a setting that can't work there shows `N/A` with the reason on the line
  under it, such as `ONLY EMERALD` or `THIS GAME HAS ITS OWN DAY AND NIGHT`.
- **`FAVORITE`** adds the game to the `FAVORITES` tab (`UNFAVORITE` takes it
  out again).
- **`HIDE`** keeps the game out of the list (see above); on a hidden game it
  reads `INCLUDE` and puts it back. **`HIDE FOLDER`** does the same for every
  game in its folder (`INCLUDE FOLDER` on a hidden one).
- **`GAME BUTTONS`** gives the game its own buttons, or puts it back on the
  buttons every game uses (see [Button layout and hotkeys](#button-layout-and-hotkeys)).
- **`ADD TO DESKTOP`** puts a shortcut on your desktop that starts Ropeaway
  straight into this game, with the game's box art as its icon (a PC fan game
  with no box art gets its own program's icon). On Linux it is a `.desktop`
  file in your desktop folder. A file of that name already on your desktop is
  never replaced. A game started this way still counts as recently played.
- **`ADD TO STEAM`** puts the game in your Steam library, starting straight
  into it, with its tall box art as the cover and its icon. With a SteamGridDB
  key, the wide banner, the background picture and the logo come from
  SteamGridDB too, in the background. Close Steam first: it rewrites its library
  as it closes. `SETTINGS` > `LIBRARY` > `ADD ALL TO STEAM` does every game in
  the list at once. See [Steam, Playnite and other launchers](launchers.md#steam-and-big-picture).
- **`RENAME`** gives the game a name of your own. It opens with the name the
  game has now and the cursor at its end, so you can fix one word and keep the
  rest. Type on a real keyboard (the arrow keys, `HOME` and `END` move the
  cursor) or pick key by key with a controller: `B` or `X` deletes the letter
  before the cursor, `Y` is a space, `LB` and `RB` move the cursor, and `START`
  is done. You can also tap where the cursor should go. The same keys work
  wherever you type, such as a search or a number in `EDIT SAVE`.
  `RESET NAME` goes back to the name the list gave it. A new name keeps the
  game's box art, saves, play time and picks. Names are kept in
  `DATA\names.txt`; the files themselves are never renamed.
- **`EDIT SAVE`** changes the game's save file: see "Editing a save" below.
- **`SAVE SLOTS`** keeps up to three saves of the game side by side: see
  "Save slots" below.
- **`SAVE BACKUPS`** lists the game's save backups and puts one back: see
  "Save backups" below.
- **`IMPORT SAVE`** brings in this game's save from another emulator: see
  "Importing saves from other emulators" below.
- **`TRADE SAVES`** (GBA games) moves Pokemon between this game's save and
  another's: see "Trading between saves" below.
- **`LINK PLAY`** (GBA games) runs this game with up to three others, joined
  as if by a link cable: see "Link play" below.

### Play status

Each game has a play status: `NEW`, `UP NEXT`, `PLAYING`, `ON HOLD`, `DONE` or `DROPPED`. Every game starts as `NEW`. Press `X` on a game and pick `STATUS` to change it. Home's cards show every status but `NEW` as a tag.

Two changes happen by themselves:

- A game that is `NEW`, `UP NEXT` or `ON HOLD` becomes `PLAYING` after an hour of real play since its status was set, with at least 3 Pokémon caught where the companion reads the Pokédex. Only time with a button pressed in the last two minutes counts, so a game left idle on its title or menu stops counting. A PC fan game plays in its own window, so the time it was open counts.
- A game becomes `DONE` when you enter the Hall of Fame while playing it, unless you set it to `DROPPED`.

`DONE` and `DROPPED` never change by themselves. Picking a status yourself starts its hour again.

The status is kept in a small file, `ropeaway-status.txt`, in the folder that holds the game (for a fan game, the folder that holds its folder). When that folder is synced between devices, for example with Syncthing, the status follows the game to every device that opens it, Windows, Linux and Android alike. If two devices change it at once, the newest change wins. Ropeaway also keeps a copy in `DATA\play-status.txt`, so a folder you can't write to still works on that device.

## Games in other folders

Your games can stay where they are, in a folder another emulator or a sync app
already uses. Pick `GAME FOLDERS` in the bar at the top of the game list (or
`SETTINGS` > `LIBRARY` > `GAME FOLDERS`), then `ADD A FOLDER`: you see your drives, `A` opens a folder, `B` goes back up, and
`USE THIS FOLDER` adds the one you're in, with a controller or the keyboard.
Pick a folder on the `GAME FOLDERS` list to take it off the list again; its
games and saves stay where they are.

Ropeaway lists the games in each of those folders and in the folders inside
them, up to three folders down (so `D:\Emulation\roms` also finds
`D:\Emulation\roms\gba`, `D:\Emulation\roms\nds` and
`D:\Emulation\roms\gba\hacks\new`, but not a folder deeper than that).
`DATA\roms` and the folders inside it are always listed too, and folders whose name starts with a
dot are skipped. The list is kept in `DATA\roms-folders.txt`, one folder a
line, if you'd rather write it yourself.

PC fan games made with RPG Maker are found in the same folders, up to three
folders down (so `D:\Emulation\roms` finds `D:\Emulation\roms\rpg\<game>`).
[PC fan games](pc-fan-games.md) says how they play. Their names are written the
same way as your other games': Pokemon first, then the title the game gives
itself, so the list reads the same whichever way the game spelled it. That covers
every spelling a file or folder might use: capitals or not, with or without the
accent, `PKMN`, the word split in two, or the word at the end ("Fire Ash,
Pokemon"). The word is never written twice, and Japanese `Pocket Monsters`
carts keep that name. A name you give a game with `RENAME` always wins.

## Updates

Each time it starts, Ropeaway looks for a newer release in the background, so
your game never waits on it and nothing shows when you're offline. When there
is one, the game list asks what to do (in a game, a line at the top tells you
first):

Coming from a PokeDaisy desktop build (a `desktop-v` 1.x release)? It first
updates to one last PokeDaisy release, which then offers Ropeaway 0.1 like any
other update. Version numbers start again at 0.1 with the new name, and the
update still counts as newer. Your `DATA` folder stays as it is, and the update
leaves a copy of the program under the old `PokeDaisy.exe` name too, so your
shortcuts keep working. If yours was installed before 1.18.2, its
`pokedaisy.exe` renames itself `PokeDaisy.exe` on the way.

- **`UPDATE NOW`** downloads it and checks it is the release's own file. It
  goes in when you close Ropeaway, and the next start is the new version. Only
  the program's files change: the `DATA` folder (your settings, saves, states
  and games) is left as it is.
- **`LATER`** asks again the next time you start it.
- **`SKIP THIS VERSION`** doesn't ask about that release again, only a newer
  one.

The question is a card in your app look over the game list. Pick an answer
with the D-pad (left, right, up or down) and `A`, or click it. While the update
downloads, a rope runs along the foot of the card.

On Linux `UPDATE NOW` reads `OPEN DOWNLOAD PAGE` and opens the release in your
browser. To stop looking for updates, turn `CHECK FOR UPDATES` off in the
companion's `SETTINGS`.

## RetroAchievements

Game Boy, Game Boy Color, Game Boy Advance and DS games earn
[RetroAchievements](achievements.md) on the desktop too, in softcore, as on
Android.

1. On the game list, open `SETTINGS` and go down to `RETROACHIEVEMENTS`.
2. Pick `ACCOUNT`, then `SIGN IN`.
3. Type your user name, then your password, on the keyboard that comes up (a
   real keyboard types too; press Enter or `DONE`).

The row then shows your name. Your password is sent once and never kept: the
app keeps only the site's token, in `DATA\retroachievements.ini`, and signs
you in with it each time it starts. Pick `ACCOUNT` again to `SIGN OUT`.

When a game starts, a line says how many of its achievements you have, or that
the site has none for that exact ROM. Each one you earn pops up as you play.

The companion's `CHEEVOS` tab (under `MORE`, or on the bar from `TAB BAR`) has
the whole set, as on Android: each achievement with its trophy, what it asks
for, its points and a bar for one that counts up. The title shows how many you
have and your points. `FILTER` shows all of them, only the locked ones or only
the ones you have. When the game has leaderboards, `LEADERBOARDS` lists them;
pick one to see the top 10 and the players round your own entry, your row
highlighted. If you aren't signed in, the tab says so, and if the site can't be
reached, `TRY AGAIN` asks it again. Sign in while a game runs and its
achievements start at once. The game menu's `Achievements` still lists the set
too: pressing A on one shows what it asks for.

A save state keeps the progress your achievements had
made, and loading it puts that back. Raising `SHINY ODDS` pauses them until you
set it back to `NORMAL`, as on Android.

In a DS game, the same lines show one after another at the top of the game:
how many you have when it starts, then each one you earn. Saving and loading a
state from the DS pause menu keeps your progress the same way. Achievements
pause while any DS cheat is on, and pick up again once they're all off. The
`ACCOUNT` row wears a green `NEW` for a week after you update.

The DS companion has the `CHEEVOS` tab too, under `MORE` (or on the bar from
`TAB BAR`), with the same list, `FILTER` and `LEADERBOARDS` as a Game Boy
Advance game's. Up and down scroll the list, left and right move between its
buttons, A presses one and B steps back.

## Saves

Your in-game saves go to `DATA\saves`, named after the game's file
(`My Game.gba.sav`). To bring a save from another emulator, copy a backup of it
there under that name before you start the game.

A game from one of your own game folders (above) keeps its save next to it
instead, the way RetroArch and the Android app keep them: `My Game.gba` saves as
`My Game.sav` in the same folder. If that file isn't there yet but the game has
a save in `DATA\saves`, a copy of it is put beside the game first; the one in
`DATA\saves` is left as it was. To keep those saves in `DATA\saves` too, turn
off `SAVES BESIDE GAMES` in the companion's `SETTINGS`. DS games always keep
their save beside the game.

Each time a game starts, its save is first copied to a `pokedaisy-backups`
folder next to it (`DATA\saves\pokedaisy-backups` unless the save sits beside
the game), and the newest ten
different copies are kept. `SETTINGS` > `SAVES` > `SAVE BACKUPS` sets how
many each game keeps: 1, 3, 5, 10, 20 or 50. A lower number takes effect the
next time a game starts, and the oldest copies go then.

### Save backups

`SAVE BACKUPS` in a game's options in the game list (press `X`, right click or
hold) lists its backups, newest first, under `NOW, IN USE` (the save the game
plays). Each row says when the copy was made and checks it: for a GBA save
that reads like Ruby, Sapphire, FireRed, LeafGreen or Emerald's own you see
`OK` with its play time and how many are in the party, or `DAMAGED` when its
data is broken. Other saves just say `SAVED`.

Pick a backup and `RESTORE` puts it back as the game's save. The save in use is
backed up first, so you can always go back to it: it's the newest row next
time. The game then starts from the restored save, not from where you left it.

When a game starts with a GBA save that looks `DAMAGED`, a message says so and
points you here.

### Sync saves between devices

Play the same save on your PC and your handheld: `SETTINGS` > `SAVES` >
`SYNC FOLDER` > `PICK A FOLDER`, then pick a folder that another program keeps
the same on both, such as a Syncthing folder or a cloud drive's folder. `OFF`
(the default) turns it off again. Ropeaway doesn't sync anything over the
internet itself: it only reads and writes that folder.

- **When you close a game**, its save is copied into the folder as
  `<game>.sav`, named after the game's file without its extension
  (`My Game.gba` gives `My Game.sav`), with a small `<game>.json` beside it
  that says when the save was written and on which device. A message says
  `Save synced`.
- **When you start a game** and the folder's copy is newer than yours, you're
  asked which to play: `USE SYNCED SAVE` puts the folder's copy in place of
  yours (yours is backed up first, and `CONTINUE` starts from the synced save),
  `KEEP THIS ONE` plays yours and puts it in the folder when you close the
  game, and `LATER` plays yours and leaves the folder alone, so you're asked
  again next time.
- **If both saves changed** since the last sync (you played on both devices
  without syncing in between), the question says `TWO DIFFERENT SAVES` and
  shows when each was written. Pick the one to keep. Saves are never merged.

Your save is never lost. Every save that's replaced, on this device or in the
folder, goes to `SAVE BACKUPS` first, and nothing is written while a game is
running. If the folder's copy is still arriving (its `.sav` and `.json` don't
match yet), it's left alone and you're not asked. If the folder can't be
reached, say a drive is unplugged, the game plays as usual and a message tells
you the save wasn't synced.

Name the game's file the same way on every device, since that's how its save
is found in the folder. This works for GBA, Game Boy and DS games.

### Save slots

A game can have up to three saves of its own. Finished Emerald and want to start
over without losing it? Open `SAVE SLOTS` in the game's options (press `X`, right
click or hold), pick an `EMPTY` slot and `NEW GAME`. Your finished save
goes to its slot as it is, and the game starts from the beginning.

Each slot shows what's known of its save: badges, how many Pokemon are in the
party and the play time, and on the line under it the trainer's name and
`LAST PLAYED` with the day and time. Under the list: where you were, the next
boss, how many you've caught, your top level and `HALL OF FAME` once you've
beaten the champion. A game's companion fills this in when you
leave the game; a Gen 3 retail save is read straight from the file too. A slot
with nothing known says `SAVED`.

Once two slots have saves, starting the game asks `WHICH SAVE?`, with the slot
you played last (`*`) picked: `A` plays it, another slot puts that one in play,
`B` goes back to the list. Pick a slot in `SAVE SLOTS` for `PLAY THIS SAVE`,
`UPLOAD A SAVE FILE`, `MOVE TO ANOTHER SLOT`, `RENAME` (a name of your own, like
`NUZLOCKE`) or `ERASE`. `ERASE` doesn't delete: the save is moved aside to
`DATA\save-slots\<game>\erased-...`.

`UPLOAD A SAVE FILE` puts a save file you pick (a `.sav`, or another emulator's
`.srm`, `.dsv` or `.duc`) into that slot, even an empty one. It's fixed on the
way in as `IMPORT SAVE` does and written as the slot's own save file; the save
the slot had is backed up first, and the slot you play stays the one in play.
GBA, Game Boy and DS games only.

`MOVE TO ANOTHER SLOT` rearranges your slots: pick where it goes, and the two
slots trade places, saves, names and all. Nothing is copied, so nothing can
be lost; the save you play stays in play under its new number.

How it works: the game always plays the save in its usual place, so `EDIT SAVE`,
`SAVE BACKUPS`, `CONTINUE` and other emulators see what they always did. The
other slots wait in `DATA\save-slots\<game file>\slot1` to `slot3`, each with
its save states and `CONTINUE` point. Switching copies the save in play to its
slot and checks every byte before anything is cleared, and if anything goes
wrong the save you had is put back.

- **GBA, Game Boy and DS games**: the battery save (beside the game and in
  `DATA\saves`) and the game's states.
- **3DS games**: the game's whole save folder under `DATA\n3ds`.
- **PC fan games**: the game's `Game.rxdata` and its other save files
  (`Game_2.rxdata`, autosaves, `AUTOSAVE`'s `.autosave` files), in the game's folder (where Ropeaway has the
  game save) or wherever a game on its own player keeps them. Play the game once
  with Ropeaway first so its companion can say where that is. Games on their
  own player (Insurgence, Phoenix Rising) can't have slots.

Save states go to `DATA\states`. A state is written
to a new file first and then put in place in one step, so a crash while saving a
state never leaves half a file behind.

In GBA and Game Boy games each game has ten state slots, in the companion's
`STATES` tab (on the tab bar, or under the tiles button). Each card shows a
small picture of the game from the moment you saved and when it was saved. Pick
a card, then `SAVE` or `LOAD` under it. The `SAVE STATE` and `LOAD STATE`
hotkeys use the card you picked last. Slot 0 is the one state file from earlier
versions, so a state you already had is still there.

Saved over the wrong card? `UNDO SAVE` puts back what that card held. Loaded by
mistake? `UNDO LOAD` takes you back to where you were just before. Each undoes
only the last save or load, until you leave the game.

`SAFETY NET` (in `SETTINGS`, `GAMEPLAY`, on at first) keeps a state for you from
just before a battle you can't afford to lose: the boss `NEXT BOSS` names, a
legendary encounter or a shiny foe. While you walk around, a copy of the last
few seconds waits in memory, and nothing is written. When such a battle starts,
that copy goes to `DATA\states` with a picture and `SAFETY NET KEPT` shows over
the game. You get one per battle and up to three per game, the oldest replaced
first. They're listed under the ten slots in `STATES`, labelled `BEFORE` and the
boss, `LEGENDARY` or `SHINY` and its name. Tap one and confirm to load it, and
`UNDO LOAD` works as for a slot. It's off at first in a `NUZLOCKE` game (turn it
on there if you like), and it never runs with hardcore achievements, in link play
or in a co-op battle. It works in GBA and Game Boy games: DS and 3DS games come
later. See [Saves](saves.md#safety-net).

`AUTOSAVE` (in `SETTINGS`, `GAMEPLAY`, on at first) keeps a state for you after
every big moment: a new badge, a trainer battle won, a new Pokémon in your
Pokédex, a new area, the Hall of Fame, and every ten minutes of play without a
save. It waits until you're back on the field, then goes to `DATA\states` with a
picture, and `AUTOSAVED` shows over the game. When you start the game again and
the autosave is further on than your save (you closed it without saving), a card
shows the two side by side and asks: `RESTORE AUTOSAVE` or `PLAY FROM SAVE`.
Restoring never writes your save file, so save in the game to keep it. It works in
GBA, DS and 3DS games (a DS game also has it in its companion's own `SETTINGS`;
a 3DS game keeps one after a new area, a new Pokémon in your party and every ten
minutes), and in PC fan games with the wings. A fan game has no states, so its
own save code writes the autosave next to your save (`Game.rxdata.autosave`),
and its question comes before the game starts. There `RESTORE AUTOSAVE` puts the
autosave in your save's place, after a copy of your save goes into
`pokedaisy-backups` beside it. See [Saves](saves.md#autosave).

`RESUME GAMES` (in `SETTINGS`, `APP`, `ASK` at first) keeps your place when you
leave a GBA, Game Boy or 3DS game. With `ASK`, the next time you open it you're asked
`Continue where you left off?`: `Continue` puts you back where you were,
`Start from save` (or B) starts from your save as usual. `INSTANT` skips the
question and drops you straight back on the exact frame you left. `OFF` forgets
your place. Your save file is never changed by this. If the save was played
somewhere else since, the game starts from the save.

`SWITCH GAME` (in the `GAME` menu, or on a button in `HOTKEYS`) lists the six
games you played last, newest first, with when you last played each. Pick one
and the game you're in is kept exactly as it is, the one you picked opens
where you left it, and you can switch back the same way. It keeps your place
even with `RESUME GAMES` off.

`RECAP ON START` (in `SETTINGS`, `APP`, on at first) reminds you where you were
when you come back to a game after a break of an hour or more. The first time
you're out walking, a `WHERE WAS I?` card shows where you are, your play time,
your badges, your party with their levels, the next boss and its top level
next to yours, and what's left to do in this area when the `GUIDE` knows. Press
any button to carry on, or wait eight seconds. A new game with no party yet
gets no card.

`THIS GAME ONLY` (in the companion's `SETTINGS`, `APP`) gives the game you're
playing its own settings. Turn it on and every change you make while that game
runs (fast forward, `ASPECT`, the `HUD`, `LEVEL CAP`, the shader and so
on) stays with that game; your other games keep your usual settings. Your
buttons, `HOTKEYS`, `FULLSCREEN`, `RUMBLE`, `POWER PROFILE`, `RESUME GAMES`,
`RECAP ON START` and `CHECK FOR UPDATES` are the same for every game, so changing one of them here
still changes it everywhere. Turn `THIS GAME ONLY` off to put the game back on
your usual settings; what it had of its own is forgotten. `COMPANION VIEW`
isn't one of them: set it with `LAYOUT FOR` at `THIS GAME` (see
[Companion views](#companion-views)).

### Tips

`TIPS` (in `SETTINGS`, `APP`, on at first) shows a small card now and then
about a feature you haven't tried yet, like `EXPAND` and the zoom, the
`QUICK MENU`, clicking the `HUD`, the PC from anywhere or `AUTO-RUN`. The first
one waits until you've played about half an hour, and there are always at least
5 minutes of play between two cards. A card only comes up while you're walking
around the field, at the top of the game, never in a battle, a menu or the
companion.

Some cards come when the feature would help right then: `AUTO-RUN` after you've
held B to run for a while, `WILD ENCOUNTERS` after a few wild battles in a row,
and `REUSABLE TMS` right after a TM gets used up.

- Click its right button (`TURN ON`, `SHOW ME`, `OPEN IT` and so on) and it
  does the thing at once.
- Click `NO THANKS` and that card never comes back.
- Leave it and it goes by itself when its bar runs out. It may come back once,
  much later. With only a controller, this is how a card goes away.

A feature you already use never gets a card. What the cards have shown is kept
in `tips.ini` in your data folder. Turn `TIPS` off to stop them.

### Power profiles

`POWER PROFILE` (in `SETTINGS`, `APP`) helps a handheld PC last longer on its
battery and keeps the full looks when you play on a TV. There are three
profiles:

- `PLUGGED` holds nothing back.
- `BATTERY` saves power: fast forward goes no faster than 3x, the `xBRZ` and
  `PRESET` shaders draw as `SHARP`, the companion and the game list are redrawn
  half as often, and a DS game's `DS RESOLUTION` goes no higher than 2x. The
  game itself still runs at its full speed.
- `DOCKED` keeps the full looks and only holds fast forward to 4x.

`AUTO`, the first choice, picks one by itself: `DOCKED` while you're
[docked](#docked-playing-on-a-tv-or-monitor) (`--docked` counts too), else `BATTERY` while your
computer runs on its battery, else `PLUGGED`. The row says which it picked,
like `AUTO, ON BATTERY`, and a short notice names the new profile when it
changes (you plug in, unplug, or dock). Pick `PLUGGED`, `BATTERY` or `DOCKED`
to keep that one whatever happens. While `BATTERY` is in use, a small leaf shows
beside the clock and the battery at the top of the companion's `HOME` tab and of
the game list.

`EDIT PROFILES`, under it, sets what each profile does:

- `FF LIMIT`: fast forward's top speed, `NO LIMIT`, `2x`, `3x`, `4x` or `6x`.
  With `FF SPEED` faster than this, or on `MAX`, fast forward runs at the limit.
- `DS RESOLUTION LIMIT`: the highest `DS RESOLUTION` a DS game draws at,
  `NO LIMIT`, `ORIGINAL`, `2x` or `4x`. A DS game's `DS RESOLUTION` row says
  when the profile holds it lower.
- `SHADERS`: `FULL`, or `SIMPLE` to draw `xBRZ` and `PRESET` as `SHARP`.
- `REDRAW`: `FULL`, or `HALF` to redraw the companion and the game list half as
  often.

Pick a row to step to its next choice. Under `ALL PROFILES`, `RESET TO DEFAULT`
puts all three profiles back as they came, and `IN USE NOW` shows the profile in
use. The
profiles are the same for every game. If you had `BATTERY SAVER` set before,
its `AUTO` stays `AUTO`, `ON` becomes `BATTERY` and `OFF` becomes `PLUGGED`.

The Android app has the same profiles, with the same defaults, in its
`SETTINGS` > `APP` (see [Power profiles](companion.md#power-profiles)). Each app
keeps its own choices.

### Rumble

`RUMBLE` (in `SETTINGS`, `CONTROLS`, off at first) makes your controller buzz
briefly when a battle starts in a GBA or Game Boy game, and harder when the foe
is a shiny one. A Game Boy cartridge with a rumble motor shakes the controller
too. Turning it on in the program's own settings gives you a short buzz, so you
know it works.

### Editing a save

`EDIT SAVE` in a game's options in the game list (press `X`, right click or hold
a finger on the game) changes the game's save file while the game
isn't running. It covers FireRed, LeafGreen, Emerald, Ruby and Sapphire in
English and the other Western languages, the hacks that kept those games' save
layout, English HeartGold, SoulSilver and Platinum, and English Black, White,
Black 2 and White 2 (with the hacks built on them, such as Blaze Black and
Volt White 2 Redux). It also opens the saves
of Gaia, Odyssey, Unbound and Radical Red, which keep their Pokemon, bag and
extra PC boxes their own way (Unbound and Radical Red have 25 boxes), and of
Wishes of Tomorrow, Petalburg Dynasty and Heart and Soul (whose bag has a
`MEDICINE` pocket too). In those three a Pokemon's ability stays as it is and a
nickname takes 9 letters at most. R.O.W.E.'s saves open too, with its 21 boxes
and its ten bag pockets. It keeps no IVs, so they stay 0, and its bag takes
changes to how many you have or an item taken out, not new items. Its TM case
isn't in the save, so that pocket stays as it is. Modern Emerald's saves open
with its 15 boxes and its bigger Items pocket. In Black, White, Black 2 and White 2 a
Pokemon keeps a hidden ability unless you pick another one, and TMs and HMs stay
at one each, as the game never uses them up.

3DS games' saves open too (new in this version): X, Y, Omega Ruby, Alpha
Sapphire, Sun, Moon, Ultra Sun and Ultra Moon, and the hacks built on them that
keep their save. The names come from your own game file, in the save's language.
You change money, how many of an item you have or take one out (key items, HMs
and the Z pocket stay, and each TM stays at one), and your Pokemon in the party and
all the boxes (31, or 32 from Sun and Moon on) the same way as in the other
games. A Pokemon keeps a hidden ability unless you pick another one, and can
hold an item your bag carries. A Pokemon on a battle team you locked in the game
stays as it is until you unlock the team there. Sun, Moon, Ultra Sun and Ultra
Moon sign their saves, and the editor signs a changed save again the same way,
so the game takes it. The old save is kept beside the
game's save folder, as `00000001.before-edit-<date>.main` under
`DATA\n3ds\...\data`. With `PLAYER` set to `NATIVE 3DS`, the native player
takes the edited save the next time it starts. Any other
game, or a save that doesn't check out, is refused and left alone.

With a controller, the bar along the bottom of each editor screen shows what the
buttons do there. It names the shoulder buttons `LB` and `RB`, or `L` and `R`
when `BUTTON LAYOUT` is `NINTENDO`. In a long list of names (the species, the
moves, the items) `RB` jumps to the first name starting with the next letter
and `LB` to the previous letter, so you don't have to scroll through it.
In `STICKER`, `HANDHELD` and `NIGHT TRAIL` these buttons show along the foot of
the screen in the theme's own font, in place of the usual `A Choose` and `B Back`.

- `MONEY` and `COINS`: type a new amount, up to what the game allows.
- `TRAINER` (GBA games): `PLAY TIME` takes hours and minutes. `BADGES` lists the
  eight, and A switches one on or off (or pick `ALL EIGHT` or `NONE`).
  `POKEDEX` shows how many you've seen and caught, and fills the regional
  Pokedex (or the national one, once the game has it on), marking each entry seen
  and caught. Badges and the Pokedex are offered for the original games only,
  since a ROM hack can keep them elsewhere.
- `BAG`: change how many of an item you have, take one out, or `ADD AN ITEM`
  (GBA games, Platinum, HeartGold and SoulSilver). A pocket's `ADD AN ITEM`
  lists only the items that go in that pocket (balls in the balls pocket, and
  so on), from the game's own item list, so you scroll to it; `SEARCH BY NAME`
  at the top narrows the list as you type. `ADD ANY ITEM` under the pockets
  lists the items of every pocket at once and puts the one you pick in its own
  pocket. An item you already carry goes onto that stack, up to a full stack.
  Key items and HMs stay as they are.
  - How many is a stepper: left and right step it by one (hold to keep going),
    LB and RB by ten, `Y` sets the most, `X` the least, A keeps it, and
    `TYPE A NUMBER` opens the keyboard.
  - `MAX ALL` fills every stack in the pocket to its most. The TM pocket has
    `ADD ALL TMS` (one of each you don't have) and the berry pocket has
    `ADD ALL BERRIES` (a full stack of each). If the pocket fills up first, it
    tells you how many didn't fit.
  - The items you added last are at the top of `ADD AN ITEM`, marked
    `ADDED LAST`, and each pocket shows how many of its slots are used.
- `PARTY` and `PC BOXES`: pick a Pokemon to change its species, nickname,
  level, nature, ability, held item, moves, IVs, EVs and whether it's shiny.
  Its screen comes in sections, each row showing what's in it at a glance;
  A opens one and B comes back (new in this version: a game's `EDIT SAVE` row
  wears a green `NEW` for a week):
  - `SETS`: `PRESETS`, `PASTE SET`, `QUICK SET` and `QUICK EVS`.
  - `BASICS` (its species, ability and item): which Pokemon, its name,
    `SHINY`, `ABILITY` and what it `HOLDS`.
  - `LEVEL`: the level, and in a GBA game its EXP and friendship.
  - `BATTLE STATS` (such as `ADAMANT, IVS 31x6, EVS 510`): `NATURE`, `IVs`,
    `ALL IVS TO 31`, `EVs` and `STATS`.
  - `CONTEST STATS` (such as `BEAUTY 20, EVOLVES AT 170`): `COOL`, `BEAUTY`,
    `CUTE`, `SMART`, `TOUGH` and `SHEEN`, 0 to 255 each. Left and right change
    one by 1, LB and RB by 10, Y sets 255 and X sets 0. A Pokemon that evolves
    once its Beauty is high enough has `READY TO EVOLVE` at the top: one press
    sets `BEAUTY` to what it needs, and it evolves in the game at its next level
    up. The line above the rows says so if something would stop it: an
    item it holds, level 100, or a game that needs the National Pokedex first. A
    hack whose saves don't keep these stats doesn't show the row.
  - `MOVES` (its four moves): each move, and `PP BOOSTS` in a GBA game.
  - `ORIGIN AND LEGALITY` (its `LEGAL`, `CHECK` or `NOT LEGAL` on the row):
    its trainer, where it came from, `BALL` and `LEGALITY`. `BALL` shows the
    ball it was caught in, and A opens `CAUGHT IN WHICH BALL?`, a list of the
    balls that game has: a GBA game's twelve, the DS games' more. A fan game that
    numbers its balls its own way doesn't show the row.
  - Then `KEEP THESE CHANGES`, `MOVE IT`, `COPY IT` and, on a starter,
    `MAKE THE OTHER STARTERS` (all below). B on the sections leaves the
    Pokemon as it was; it opens on the section and row you used last.

  `ALL IVS TO 31` fills them in one go. `IVs` and `EVs` open a slider for each
  stat: left and right on the stick or D-pad step it by one (hold to keep going),
  LB and RB (or the triggers) step it by ten, `Y` sets it as high as it can go,
  `X` sets it to 0 and A lets you type it. The EV page shows the total out of 510
  and how many are left, and a step up stops at 252 for a stat or when the 510 run
  out. In a GBA game you also set its EXP
  within the level, its friendship (0 to 255) and each move's PP boosts (`PP BOOSTS`:
  A adds one, up to 3, and the most PP grows with them as in the game). A new
  level starts at that level's least EXP. Only values the game itself could
  have are taken: a move the game doesn't have, the same move twice, EVs over
  510, a level over 100 or EXP outside the level are refused with the reason.
- Each Pokemon in `PARTY` and `PC BOXES` carries a badge: `LEGAL`, `CHECK` or
  `NOT LEGAL`. `LEGALITY` on a Pokemon lists what the game itself couldn't have
  made: IVs over 31, EVs over 255 for a stat or 510 in all, a move or held item
  the game doesn't have, or met at a level over its own. Most have `FIX` next to
  them, and `FIX ALL` puts every one right; `KEEP THESE CHANGES` keeps it. `CHECK`
  means a move it can't learn by level, TM, tutor or egg in this game. That may
  still be fine, since an event can teach one, so it's never changed for you.
- `STATS` on a Pokemon shows each stat's base, what it is now (and what it was
  before your changes), and its range from 0 IVs and EVs up to 31 IVs and 252
  EVs with its nature, with a bar towards the most. The stat its nature raises
  has a `+` and the one it lowers a `-`. Everything is worked out again as you
  change the IVs, EVs, nature or level.
- Every suggestion here goes by the Pokemon's last form, what it finally
  evolves into, not the form it is now: `PRESETS`, `NATURE`, `QUICK EVS` and
  `QUICK SET`'s `PERFECT` (GBA games; a ROM hack whose evolutions aren't known,
  and the DS games, go by the form it is now). When its line branches into more
  than one last form, `NATURE`, `QUICK EVS` and `PERFECT` first ask `WHICH LAST
  FORM?`, once for that Pokemon, and the screen names the form it goes by.
- `QUICK EVS` sets a spread by role: `PHYSICAL SWEEPER`, `SPECIAL SWEEPER`,
  `MIXED ATTACKER`, `PHYSICAL TANK`, `SPECIAL TANK`, `BULKY ATTACKER`,
  `BULKY SPECIAL ATTACKER`, a slow attacker with no Speed EVs, or `BALANCED`. Each shows its
  spread and nature, the one that fits its last form's base stats best is marked
  `BEST FIT` and picked first, and after you choose you can take its nature too.
- `NATURE` lists two or three natures that suit the Pokemon at the top: the ones
  its last form's battle sets use most (once you have sets, see `PRESETS`; its
  own sets when that form has none), else the ones that fit that form's base
  stats. The one that goes with the `QUICK EVS` role you picked
  says `FITS THE ROLE`. All 25 follow, each with the stat it raises and lowers,
  or `NEUTRAL`.
- `QUICK SET` on a Pokemon:
  - `LEVEL 50` and `LEVEL 100` set the level in one press.
  - `PERFECT` sets every IV to 31 and gives it the `BEST FIT` role's EVs and
    nature, from its last form's base stats.
  - The next row picks the type of the move whose type comes from the IVs. Each
    IV moves by one point at most, so a low one stays low.
  - `COPY AS SHOWDOWN` copies the Pokemon as a Showdown set, ready for
    `PASTE SET` or a team builder, and shows what it copied.
  `MOVES` opens a page with its four moves beside what it can learn (above it in a
  narrow window). Pick one of the four, then a move for it. Each move shows its
  type, power and PP and how it's learned: the level, the TM or HM, a tutor or an
  egg. `NOW` has the moves it can have at its level, `LATER` the ones it learns by
  leveling up and at what level; LB and RB switch between them. Moves for later
  can't be picked until its level is high enough. `EMPTY THIS SLOT` takes a move
  out, and `PP BOOSTS` (GBA games) is under the four.
  In most GBA ROM hacks too, TMs, HMs and egg moves are read from the hack itself,
  and a Pokemon also has the moves of the ones it evolved from.
  When a game's list can't tell everything, such as a ROM hack's tutors, the page
  says which kinds are missing and `SEARCH ALL MOVES` finds any other. With no
  list at all, it shows every move the game has and says so.
  If moves you picked, or a set you filled in, can't be used, one message names
  all of them: the ones that aren't in this game, and the ones it can't learn yet
  with their level. `KEEP THE REST` leaves those out and `PICK ANOTHER` opens the
  page. A move it already knows always stays.
  `PRESETS`, the first row in a Pokemon's `SETS` with `PASTE SET` under it, lists
  battle sets (see below) from this game's
  generation, with `OTHER GENERATIONS` for the rest: its last form's sets first,
  each starting with that form's name (every last form's, when its line
  branches), then its own. Picking
  one fills in its moves, nature, EVs, IVs, held item and ability, and lists
  what the game can't do: a move it can't learn or that the game doesn't have,
  an ability it doesn't have, an item the game doesn't have. A set for a later
  form of its own line never changes the species, even with `COPY ALL OF IT`:
  the ability is the one of its own with that name, and a move it can't learn
  yet at its level is listed rather than filled in. A set for another line's
  Pokemon changes the species. A move whose type
  comes from the IVs gets IVs that give the set's type. `PASTE SET` does the
  same with a set you copied, as Showdown exports it. Before either fills
  anything in, `COPY WHAT?` asks how much of the set to take: `COPY ALL OF
  IT`, `STATS ONLY` (its nature, IVs and EVs, so your Pokemon keeps its own
  moves), or switch `NATURE`, `IVS`, `EVS`, `MOVES`, `HELD ITEM` and `ABILITY`
  each between `COPY` and `KEEP MINE`, then `COPY THESE`. Nothing is kept until
  `KEEP THESE CHANGES`.
- The first time you open a Pokemon's `PRESETS` with no sets yet, Ropeaway
  downloads Smogon's sets for every generation, as the pkmn project publishes
  them, into the `presets` folder in your data folder. `PRESETS` > `GET SETS`
  downloads them again, for newer ones.
- `PRESETS` > `IMPORT SETS` adds your own: pick a file of battle sets: Showdown's text export,
  a `.csv` or `.json` list, or a `.zip` or `.rar` holding them. It's copied
  into the `presets` folder in your data folder (an archive is unpacked there),
  and the same set found in several files is listed once. `SETS` shows how many
  you have, and how many are for this game's generation.
- `MOVE IT` on a Pokemon (GBA games) moves it: pick `PARTY` or a box, then a
  slot. A Pokemon already there swaps places with it, and an empty slot takes
  it. The game's own rules apply: one joining the party goes last with full HP,
  one leaving it closes the gap, the party always keeps one that can battle, and
  a Pokemon holding mail stays in the party. Eggs move the same way, from the
  `EGG` row. Finish or drop a Pokemon's other changes before you move it.
- `COPY IT` on a Pokemon (GBA games) puts a copy of it in an empty slot: last in
  the party, or a box slot you pick. The copy keeps its nature, shininess, gender
  and everything else but gets a personality of its own, and opens straight away
  so you can change it. Eggs, Bad Eggs and a Pokemon holding mail aren't copied.
- An empty slot in `PARTY` or a box (GBA games) offers `MAKE AN EGG` and `COPY A
  POKEMON HERE`. `MAKE AN EGG` (the official games) picks a Pokemon that hatches
  from an egg in the game's Pokedex (the regional one until the national one is
  on), its nature (the ones the stats of what it grows into suit come first, as
  `IN-GAME` picks them below), IVs (`PERFECT`,
  `NEAR PERFECT` or each one), shiny or not, and up to four moves: its egg moves
  first, then the moves it learns by level. It's made the way the day care makes
  one (level 5, your Pokemon, in the plain ball) and hatches within 256 steps in
  the party. Eggs can wait in a box; they hatch only in the party.
- `MAKE THE OTHER STARTERS` on a starter (the official games: any of the first
  three generations' nine starter lines, at any stage) makes the other two of its
  generation at the same stage: the same EXP and IVs, their own names and the
  last four moves they learn by that level. Pick `IN-GAME` or `COMPETITIVE` (the
  nature their sets use most). `IN-GAME` goes by the stats of each one's last
  form: one whose Attack and Sp. Atk are close and that learns strong moves of
  both kinds gets a nature that raises an attack and lowers a defense (`HASTY`
  when it's fast, else `LONELY` or `MILD`); any other has its stronger attack
  raised and the other lowered (`ADAMANT` or `MODEST`, or `JOLLY` or `TIMID` when
  Speed is its best stat). They go
  in the party's empty slots, then the first box with room, and you're told where;
  without two empty slots nothing is made.
- A Pokemon's `OT` row shows its original trainer's name and ID, and `FROM`
  shows the game it came from and the level it was met at (or that it hatched).
- `HEAL THE PARTY` puts every party Pokemon back to full HP and PP with no
  status.
- `SAVE CHANGES` writes it all. Before anything is written, the old save is
  copied next to it as `<save>.before-edit-<date>-<time>.sav`, and the new file
  is read back and checked; if that fails, the old save is put back.

`SAVE CHANGES` first lists every change, compared with the save as it is on
disk: money, coins, each item stack, and each Pokemon with what changed on it
(nature, EVs, moves and so on). Press A on a change to put just that one back,
or pick `SAVE THESE CHANGES` to write them. A Pokemon you moved goes back only
with `UNDO ALL`.

`UNDO ALL` (shown once something changed) drops every change you haven't
saved and reads the save again. Leaving with changes you haven't saved asks
you first. Saving also sets aside
the game's `Continue where you left off?` point from before the edit (it would
take you back to the old save), so the next start is from the edited save. That
point isn't deleted: it's kept in `DATA\states` with `.before-edit-` and the date
added to its name.

### Importing saves from other emulators

Played a game in RetroArch, mGBA, DeSmuME, melonDS, NO$GBA, Azahar or Citra
before? `SETTINGS` > `SAVES` > `IMPORT SAVES` looks for their saves and lists
each one next to the game in your list it belongs to:

- It looks in the usual places: RetroArch's `saves` folder (installed, Steam,
  Flatpak or Snap), `Emulation\saves` (EmuDeck and the like), Azahar, Azahar
  Plus, Lime3DS and Citra's folders, `saves` folders next to your game folders,
  and the game folders themselves. `LOOK IN A FOLDER` adds any other folder.
  The save a game already plays, beside it or in `DATA\saves`, isn't listed.
- A save matches a game by its file name: `Emerald.srm`, `Emerald.sav` and
  `Emerald.gba.sav` all belong to `Emerald.gba`. 3DS saves match by the game's
  title.
- Each row says where the save came from and how it compares with the game's
  own save: `NEW` (the game has none yet), `NEWER`, `OLDER`, `SAME` or
  `CAN'T USE`, with the reason underneath. A GBA save that reads like Ruby,
  Sapphire, FireRed, LeafGreen or Emerald's own also shows its play time and
  party.
- `IMPORT ALL NEW` brings in every save for a game that has none yet, in one go.
  Games that already have a save are never changed by it: pick those one by one.

A game's options (press `X`, right click or hold) have `IMPORT SAVE` too: it
lists only that game's saves, and `PICK A FILE` takes any save file you choose.

Saves are fixed on the way in, and the line under the list says what was done:

- RetroArch's compressed saves are unpacked. (Saves compressed with its newer
  method can't be read: turn off `Save File Compression` in RetroArch first.)
- NO$GBA's header, the Action Replay header and DeSmuME's footer come off.
- Odd sizes are evened out to the size the game uses: extra bytes after the save
  go, a short one is filled out. A DS save is made the size of the game's own.
  Boundless Black 2's save is 1 MB here: one another emulator kept at 512 KB is
  filled out to 1 MB, so bring such a save in with `IMPORT SAVE` rather than
  copying it beside the game.
  The clock data some emulators add after a GBA or Game Boy save is kept.
- An empty save (never written by a game) and a file too small or too big for
  the game are refused.

Before anything is written, the game's own save is backed up (see "Save backups"
above), and the new one is read back to check it. The game then starts from the
imported save, not from where you left it. The other emulator's file is never
changed. A 3DS game's whole save folder is copied in, and the old one is kept in
`DATA\backups\3ds-import`.

### Trading between saves

`TRADE SAVES` in a GBA game's options, or `SETTINGS` > `LIBRARY` > `TRADE
SAVES`, opens two games' saves side by side, the way a link cable trade would.
It works with the same GBA saves as `EDIT SAVE`, except Gaia, Odyssey, Unbound,
Radical Red, Wishes of Tomorrow, Petalburg Dynasty and Heart and Soul, whose
Pokemon don't fit the other games.

- Each game's row picks a PC box slot: a Pokemon, or an empty slot.
- `TRADE` swaps the two Pokemon. With one slot empty it reads `SEND` and moves
  the other one over.
- The games' rules apply, and the bottom line says why a trade is refused:
  FireRed and LeafGreen trade with Ruby, Sapphire and Emerald only after the
  islands part of their story, and a game without its National Pokedex only takes
  Pokemon from its own regional one.
- A Pokemon that evolves by trading asks `EVOLVE` or `DON'T EVOLVE` first.
- `UNDO ALL` drops the trades you haven't saved. `SAVE BOTH` writes both saves,
  each backed up first and checked the same way as `EDIT SAVE`. If the second
  can't be written, the first is put back.

### Collection

`SETTINGS` > `LIBRARY` > `COLLECTION` shows every Pokemon in all your saves in
one list: the party and every box of each game whose save `EDIT SAVE` can read.
The title counts them, and how many different kinds you have. Each row shows the
Pokemon's number, name and level, with a `SHINY` tag on a shiny one, and the
line under the list says which game it's in and where (`PARTY` or its box).

- `SEARCH` types a part of a name or a species to find.
- `GAME` shows one game's Pokemon, or `ALL GAMES`.
- `SHINY ONLY` shows just the shiny ones.
- `SORT` puts them `BY NUMBER` (the Pokedex's order), `BY LEVEL` (highest first)
  or `BY GAME` (each save's party, then its boxes).

Pick a Pokemon to `OPEN` its save in the save editor, straight on that Pokemon,
or to `TRADE` it to another of your saves with `TRADE SAVES`, already picked on
its side. `TRADE` is for a Pokemon in a PC box of a GBA game, when you have a
second one. `COLLECTION` itself never changes a save: the editor and the trade
back each one up before they write it.

### Play orders

`SETTINGS` > `LIBRARY` > `PLAY ORDERS` makes and keeps the orders that the
library's `Play order` sort follows. The built-in one, `Story climb`, starts
with the games closest to the originals and saves the biggest custom regions
for last.

- `MAKE A PLAY ORDER` asks a few questions (best games first or last, new
  made-up creatures, phases, difficulty, length and more), each showing the
  built-in order's answer, then writes a prompt listing every game you have.
  `COPY THE PROMPT` or `SAVE IT AS A FILE`, give it to any AI chat, then
  `PASTE THE ANSWER` or `OPEN THE ANSWER FILE`. The answer doesn't need tidying.
- With your own Claude key (`CLAUDE KEY`), `ASK CLAUDE NOW` does it in one step.
  The key is kept in your data folder and nowhere else.
- Each kept order can be used, seen phase by phase, replaced from the clipboard
  or a file, renamed, copied or deleted. Games an order names that you don't
  have show as `NOT IN YOUR GAMES`.

The orders are text files in `play-orders` in your data folder, so you can
share one or edit it by hand.

### Link play

`LINK PLAY` in a GBA game's options, or `SETTINGS` > `LIBRARY` > `LINK PLAY`,
runs two to four GBA games side by side in the window, joined as if by a link
cable. You trade, battle and mix records through the games' own Pokemon
Centers, as [Link play](link-play.md) explains.

1. That game is `GAME 1` (from `SETTINGS`, pick it with `ADD A GAME`).
   `ADD A GAME` adds the next one, up to four. A game's row swaps it for another
   or removes it.
2. `START LINK` starts them all.

Each game plays its own save, backed up first as when you open it. The same
game picked twice plays a second save next to the first, named after it with
`(link 2)`. It starts empty: start a new game in it, or copy a save there.

While the link runs:

- One game has the buttons and the sound, in an orange frame. The others keep
  running behind a dim.
- `L2` / `R2` (`1` / `2` on the keyboard), a stick click or `X` (`Tab`) moves
  the buttons to the previous or next game. A click on a game picks it.
- The `FF TOGGLE` hotkey fast-forwards every game at once at `FF SPEED`. With
  `FF MUSIC` on you hear the game with the buttons sped up; with it `OFF`, no
  sound.
- `MENU` (`Esc`) asks `KEEP PLAYING` or `LEAVE`. Save in each game first: a
  game in the middle of saving finishes before it closes, and anything after a
  game's last save is lost, as when you turn a console off.

Link play is only the games: no companion, `EXPAND`, HUD, rewind or states
while it runs.

### Online link play

`ONLINE` in `LINK PLAY` joins your game to one other player's over the
internet, through the co-op relay Ropeaway's phone app uses for co-op. You each
play one GBA game, and trade or battle at the cable club as you would with a
cable between two consoles.

1. Pick `GAME` (the game you picked for `LINK PLAY` is there to begin with).
2. One of you picks `HOST`. Ropeaway shows a six character `ROOM CODE`, like
   `K7Q-4MX`. Tell it to the other player.
3. The other player picks `JOIN` and types the code.
4. The host sees `SOMEONE WANTS TO LINK` with the other player's trainer name
   and ID. `LET THEM IN` starts both games; `SAY NO` turns them away and keeps
   the room open for someone else. Only let in someone you know.

The host's game is the one the other waits for, so when the cable club asks
you to confirm the link, the host confirms it. A bar under the game shows the
cable: green when both games are at the cable club, orange while the other
player's game isn't, and grey once the link closed.

Each game plays its own save, backed up first as when you open it, and only
the game itself writes to it. The other player's game never touches your save:
what crosses the internet is only what a link cable carries. `LINK PLAY`
won't link a save with a copy of itself, or with someone on another version of
Ropeaway.

`RELAY` says which relay is used. A release has one built in (`BUILT-IN`).
To use another, pick `RELAY` and type its address, like `relay.example.com`
(an `https` one); leave it empty to go back to the built-in one. Both players
need the same relay.

Over the internet every exchange between the games waits for the other side,
so the link runs slower than a cable when your connection to the relay is
slow. Trades and battles still work; they just take longer. There is no
fast-forward, rewind or states while it runs. `MENU` (`Esc`) asks
`KEEP PLAYING` or `LEAVE`. If the other player leaves, you're told so and your
game carries on as if the cable were pulled: save, then leave.

## Full screen and controllers

Press F11 or Alt+Enter to switch between full screen and a window, any time: in
the game list, in a GBA game or in a DS game. On a controller, press both
sticks down together (L3 and R3). The game's menu has `Toggle fullscreen` too,
and the companion's `SETTINGS` has a `FULLSCREEN` row. Full screen covers the
whole display at its own resolution, with no black flash, and your choice is
remembered for the next start.

The first time Ropeaway starts it picks for you: full screen on a handheld's
screen (under about 10 inches), a window on a bigger one. A window can be
resized. `POCKET_FULLSCREEN=1` still starts it full screen whatever you chose,
for a frontend or a shortcut, and `POCKET_WINDOW=1920x1080` opens the window at
a size you choose, to try a handheld's layout on a desktop.

### Docked: playing on a TV or monitor

`DOCKED` (in `SETTINGS`, `SCREEN`) is for playing on a TV or monitor with a
controller in your hands and nothing touching the screen. It starts on `AUTO`:
docked when the game's window is on a screen plugged into your machine (HDMI,
DisplayPort or a dock, or any screen of a desktop PC) and a controller is
connected. A handheld's own screen stays a handheld's, even with a controller
plugged in, and a monitor played with the mouse stays as it was. The row says
what `AUTO` decided (`AUTO, ON A TV` or `AUTO, HANDHELD`). Set it to `ON` or `OFF`
to decide yourself. Drag the window to the TV, or plug the dock in, and the
game follows within a couple of seconds.

A launcher that knows it's on the TV (Steam's Big Picture, Playnite, LaunchBox)
can decide for one run: add `--docked` (or `--handheld`) to the command line,
or set `POCKET_DOCKED=1` (or `0`).

While docked, DS games keep a `DS LAYOUT` of their own, so the TV and the
handheld each remember their pick. It starts on `AUTO`, `WINGS` there: the top screen as
large as it goes, with your party and the map in the bars beside it, and the
touch screen only when the game wants it. The `SETTINGS` row reads
`DS LAYOUT ON TV` while you're docked.

`UI SIZE` has a pick of its own for the TV too, `LARGE` to begin with, so the
menus, wings and companion are easy to read from the couch. While you're
docked its row (in `DISPLAY OPTIONS`) reads `UI SIZE ON TV`, and changing it
leaves the handheld's size alone.

If your TV cuts off the edges of the picture (overscan), set `TV SAFE AREA`
(under `DOCKED`) to `SMALL` or `LARGE`. Everything is then drawn a little in
from each edge, still at whole pixels, with black around it. It only applies
while you're docked.

With `POWER PROFILE` on `AUTO`, being docked switches to the `DOCKED` profile:
full looks, fast forward up to 4x (see [Power profiles](#power-profiles)).

**The controller stylus.** In a DS game, push the right stick and a pointer
appears on the touch screen, which floats in over the game if your layout
hides it. Press R3 (the right stick) to tap where the pointer is; hold it and
move the stick to drag. A small push moves the pointer slowly for small
buttons, a full push crosses the screen in about a second. The pointer fades a
few seconds after you last move it, and R3 then goes back to stepping
`DS LAYOUT`. This works docked or not, in every layout and in `TOUCH WINDOW`.

### 4K and high DPI screens

Ropeaway draws at your screen's own resolution, 4K (3840 x 2160) included, so
nothing is stretched up from a smaller picture. In full screen on a 4K screen a
GBA game gets about 13 times its size and the menus and companion are drawn as
on 1080p, twice as big, so they're as easy to read. A 1440p screen works the
same way in between.

In a window, Ropeaway follows Windows' display scale (`Settings` > `System` >
`Display` > `Scale`): at 150% or 200% the first window opens that much bigger,
and the menus and companion in it are drawn at least that much bigger too, so
they aren't tiny on a 4K monitor. Full screen goes by `UI SIZE` alone.

A GBA game is 240 x 160 pixels, so on a 4K screen each of its pixels is a
block about 13 screen pixels wide. `SHADER` is what changes that: `xBRZ` rounds
off the pixel art's edges (and smooths the creatures on the panels beside the
game too), and `SHARP` keeps the pixels square but evenly sized. The first time Ropeaway
starts on a 4K screen, `SHADER` starts on `xBRZ`; set it back to `OFF` or to
`SHARP` any time, and your choice is kept. Both stay crisp
at 4K: the picture is scaled up whole as far as the screen needs and only the
last fraction is smoothed, the same as on a 1080p screen.

Built in handheld controls and any SDL controller work as they come. A
controller can be plugged in, switched on or pulled out while you play, and on a
handheld its own controls and an Xbox controller both work at once. For a controller it
doesn't know, put a line for it in `DATA\gamecontrollerdb.txt` (the community
file's format). On a keyboard: the arrow keys, Z for A, X for B, Enter for
START, Backspace for SELECT, Q and E for L and R, Tab for the companion, F for
the quick menu, V for the next companion view, K for the companion (as L3) and
Escape for the game menu.

### Button layout and hotkeys

`SETTINGS` > `CONTROLS` on the game list's rail sets up your controller.
`GAME BUTTONS` > `BUTTON LAYOUT` says which face button is the game's A. Pick the one printed on
your controller: `XBOX` (the default) makes the button labelled A, the bottom one, the game's A,
and the right one B. `NINTENDO` makes the right button A and the bottom one B, as on a
Nintendo style controller or a handheld with the A on the right. If you set up an
earlier version, it keeps the layout you had. The companion's `SETTINGS` has the same
`BUTTON LAYOUT` row.

Under it, `GAME BUTTONS` lists each of the game's buttons twice: under
`CONTROLLER` with the controller button that presses it, and under `KEYBOARD`
with its key. Pick a row, then press the button or key you want for it within six
seconds (nothing pressed, nothing changes). If another button had that one, the
two swap, so no button is ever left out by accident. `RESET CONTROLLER` and
`RESET KEYBOARD` put each side back the way it came. Your choices are kept in
`DATA\controls.ini`. They work in Game Boy Advance and Game Boy games and in
every menu; a DS game keeps its own buttons. While you haven't changed a side,
the controller follows `BUTTON LAYOUT` as before.

A game can have buttons of its own. In the game list, press X on the game and
pick `GAME BUTTONS` (it reads `ALL GAMES'` until you change it). `GIVE IT ITS OWN
BUTTONS` starts from the buttons every game uses and opens `GAME BUTTONS` for that
game alone, with its name at the top. Change rows the same way; `CONTROLLER AS ALL
GAMES` and `KEYBOARD AS ALL GAMES` copy that side back. They are kept in
`DATA\game-controls\`, one file per game, and used whenever that game runs.
`USE ALL GAMES' BUTTONS` deletes that game's own file. `BUTTON LAYOUT` and
`BUTTON PROMPTS` stay the same for every game.

`BUTTON PROMPTS`, under `BUTTON LAYOUT`, says how the help bars at the foot of
each menu name the buttons. `AUTO` (the default) writes what is printed on your
controller: on a controller with shapes on its buttons you see the cross,
circle, square and triangle, and on a lettered one the letter of the button that
does the job, even when `BUTTON LAYOUT` or `GAME BUTTONS` moved it. `LETTERS`
always writes the game's own A, B, X and Y, and `SHAPES` always writes shapes.
With only a keyboard, the bars keep the game's letters.

`TURBO A` and `TURBO B`, at the end of each list, press A or B over and over
for as long as you hold them: good for mashing through text. `TURBO RATE` (in
`SPEED OPTIONS`) sets how fast: 8, 15 (the default) or 30 times a second.
They aren't on any button until you give them one here.

`HOTKEYS` lists every job a button can do, in groups down the left: `SPEED`,
`ZOOM`, `SCREEN`, `MENUS`, `STATES` and `GAME`. Each row has two columns:
`Controller` (a button, or a combo of up to three held together, such as
`SELECT` + R) and `Keyboard` (a key or a combo of keys). Pick a row and choose
`SET CONTROLLER`, `SET KEYBOARD`, `CLEAR CONTROLLER` or `CLEAR KEYBOARD`. Then
press what you want and let go: hold `SELECT` and press R, and `SELECT` + R is
the combo. What you press replaces only its own column, so a new key leaves the
controller's buttons as they were. Every button you press goes to the hotkey, so to
leave without a change tap `CANCEL` or wait 6 seconds. A combo another job had
moves to the one you picked, and a notice says which job it came from.
`RESET HOTKEYS` (under `ALL`) puts every one back as it came.

Out of the box:

| Job | Keyboard | Controller |
| --- | --- | --- |
| `FF TOGGLE` | Space | R2 |
| `FF HOLD` | | |
| `FF FASTER` / `FF SLOWER` | Page Up / Page Down | `SELECT` + Right / `SELECT` + Left |
| `ZOOM TOGGLE` (`SWAP SCREENS` in a DS or 3DS game) | C | L2, `SELECT` + R3 |
| `ZOOM IN` / `ZOOM OUT` | Period / Comma | `SELECT` + Up / `SELECT` + Down |
| `COMPANION` | K | L3 |
| `DISPLAY LAYOUT` | | R3 |
| `HIDE CARDS` | | `SELECT` + L3 |
| `DS LAYOUT BACK` / `DS LAYOUT` (DS and 3DS games) | | `SELECT` + L2 / `SELECT` + R2 |
| `SAVE STATE` / `LOAD STATE` | F1 / F2 | `SELECT` + R / `SELECT` + L |
| `UNDO SAVE` / `UNDO LOAD` | F3 / F4 | |
| `SLOT NEXT` / `SLOT PREV` | Right bracket / Left bracket | |
| `SPEED CYCLE`, `SLOW HOLD` | Equals, Minus | |
| `SCREENSHOT`, `SOFT RESET`, `MUTE` | F12, H, M | |
| `HEAL PARTY` | | |

`FF FASTER` and `FF SLOWER` step `FF SPEED` up and down (1.5x up to `MAX`) and
say where it is. `ZOOM TOGGLE` jumps to the closest view and, pressed again,
back to the zoom you were at. `LEAVE FULLSCREEN` only ever leaves full screen;
F11, Alt+Enter and L3 + R3 always switch it either way. `QUICK MENU` opens and
closes the quick menu, as Y does (in a DS game too). `DISPLAY LAYOUT` is the next
layout of whatever you play: in a Game Boy Advance or Game Boy game a tap switches
`OVERWORLD` between `WINGS` and `SINGLE SCREEN WITH DETAILS`, or in a battle
`BATTLE` between `BATTLE WINGS` and `FULL SCREEN CARDS`, and a hold opens that
setting's picker (as R3 does), in a DS game the next `DS LAYOUT` (hold for the
picker), in a 3DS game the next layout.

The first time you open this version, L3, R3, L2, R2 and `SELECT` + the D-pad move
to the jobs in the table above, even if you had changed them; every other hotkey
you set stays. After that, change them however you like. This version also adds
`SELECT` + L2, `SELECT` + R2 and K to the table's jobs, once, where you haven't
put another job on them.

The same buttons do the same jobs in Game Boy Advance, DS and 3DS games: L3 the
companion, R3 the next layout, R2 fast forward, `SELECT` + R and L the states,
`SELECT` + Right and Left the fast forward speed, and `SELECT` + R3 (C on a
keyboard) the view toggle, which in a DS or 3DS game swaps the two screens. `HIDE CARDS` puts every card
of `FULL SCREEN CARDS` away for a clean screen (for screenshots or streaming) until
you press it again.

`SELECT` or `START` held as the start of a combo waits until you let go, in DS
and 3DS games too: let go with no combo and the game gets its press then, press another of the game's
buttons and it goes through at once (so A, B, `SELECT` and `START` still reset
the game). L3 alone and L3 + R3: L3's job happens as you let it go.

The pad's triggers, sticks and extra buttons (`GUIDE / HOME`, `SHARE` and the
four back `PADDLE` buttons) given a job on their own work in DS games too, and
a PC fan game takes `GAME MENU`, `FF TOGGLE` and the zooms from them. The
controller buttons start the same as on the Android app. In a DS game, LT and
RT left on `ZOOM TOGGLE`, `FF HOLD`, `SPEED CYCLE` or nothing are the DS's own: either
one swaps the screens, which in `ONE SCREEN` brings the touch screen in, as L2 does on the
Android app; R2 on `FF TOGGLE` (as it comes) fast-forwards. Give them `ZOOM IN` and `ZOOM OUT` and in a DS
game they make the game smaller or larger against the wings (`WINGS FIRST`,
`BALANCED`, `GAME FIRST`, for as long as you play; in a layout without wings the
game says so). R3 on `DISPLAY LAYOUT` or nothing is the DS layout and `GUIDE / HOME` opens the quick menu. Keyboard keys and combos work in Game Boy
Advance, Game Boy, DS and 3DS games.

The `STATES` and `GAME` jobs, and `FF HOLD`, `SPEED CYCLE` and the slow motion ones, work in Game Boy Advance and Game Boy games. `FF FASTER` and `FF SLOWER` work in DS and 3DS games too. `UNDO SAVE` and
`UNDO LOAD` take back your last state save or load, as in the companion's
`STATES`. `SLOT NEXT` and `SLOT PREV` pick the state slot that save and load
use, and say which one and whether it's empty. `FF HOLD` fast forwards for as
long as you hold it. `SPEED CYCLE` steps through `GAME SPEED`. `SOFT RESET`
presses A, B, `SELECT` and `START` together for a moment, the game's own
reset; `RESTART` starts the game over from its power on. `MUTE` turns the
game's sound off and on (`MUTE GAME`). `HEAL PARTY` asks, then
heals your whole team ([where it works](controls.md#where-heal-works), DS games
included); give it a key or button yourself. `SWITCH GAME` opens the list of your
recent games. `SLOW HOLD` plays the game in slow
motion for as long as you hold it, and `SLOW TOGGLE` turns slow motion on until
you press it again: handy for a tricky dodge or a frame perfect catch. How slow
is `SLOW SPEED` (in `SPEED OPTIONS`): 0.75x, 0.5x (the default) or 0.25x. Slow
motion wins over fast forward while it's on. `RUN TOGGLE` turns `AUTO-RUN` on and
off. Your save file is never touched by any of them.

`REWIND` (in `FF / SPEED`) keeps the last 20 seconds or so. While you hold the
button you gave `REWIND HOLD` (or R on a keyboard, with `REWIND` on), the game
runs backwards, muted, and stops at the oldest moment it kept. A button with
`REWIND HOLD` keeps the rewind running even with `REWIND` off. In a Game Boy
Advance or Game Boy game it steps back frame by frame; in a DS game it goes back
a second at a time. Rewinding never takes back a save the game wrote.

R3's usual use is the layout. In a Game Boy Advance or Game Boy game a tap
switches `OVERWORLD` between `WINGS` and `SINGLE SCREEN WITH DETAILS` (from
`GAME ONLY`: `WINGS`), and in a battle `BATTLE` between `BATTLE WINGS` and
`FULL SCREEN CARDS` (from `SAME AS OVERWORLD`: `BATTLE WINGS`). Holding R3
opens that setting's choices as small pictures to pick from (A takes one, B
leaves it as it was). In a DS game a tap steps through the `DS LAYOUT`s (in a
battle with `FULL SCREEN CARDS` it peeks at the touch screen instead) in the
picker's order, leaving out any that would look the same as one before it on
your screen, and a hold opens them all. The new choice's name shows for a
moment when it changes. A button with
a job no longer reaches the game. Screenshots go to `DATA\screenshots`, named
after the game. Fast forward runs a DS game at `FF SPEED` too, with its sound sped
up when `FF MUSIC` is on (`STEADY` plays it sped up there as well). The DS LAYOUT and
SWAP SCREENS jobs work only in DS games. Everything is kept in `DATA\settings.ini`.

### The quick menu

Y (or the `QUICK MENU` hotkey, once you give it a button) opens the
[quick menu](controls.md#the-quick-menu) over a Game Boy Advance or Game Boy
game. Besides `PC`, `HEAL`, `FLY`, the spray, `BIKE`, `WILD`, the states, `FF` and
`COMPANION`, it has `REWIND` (about five seconds back), `SLOW` (slow motion on
or off), `SCREENSHOT`, and `PARTY`, `BAG`, `MAP` and `GUIDE`, which open the
companion at that tab. `SETTINGS` > `CONTROLS` > `QUICK MENU` > `ACTIONS` turns
each one on or off; of the new ones only `REWIND` is on to start with.

On the ring, point the left stick at an action to pick it. `QUICK MENU` >
`OPEN` says how the button works: `PRESS` (the default) opens the menu and
closes it on the next press, and `HOLD` shows it only while you hold the button,
so you point the stick and let go to use the action (let go with the stick in
the middle to close it without doing anything). The Android app has the same
actions and `OPEN`. See
[the quick menu on Windows and Linux](controls.md#the-quick-menu-on-windows-and-linux).
A DS game's quick menu has `HEAL` too, where it works.

### Screen, touch and orientation

The game list's `SETTINGS` (in the bar at its top, or `Y`) is in the app's groups: `SCREEN`
(`APP THEME`, `VIEW`, `MY LOOK`, `COMPANION VIEW`, `DS LAYOUT`, `DS WING SIDE`, `TOUCH WINDOW`, `LAYOUT` and `DISPLAY OPTIONS`, which has
`SHADER`, `COLORS`, `DIM COMPANION`, `FULLSCREEN`, `ORIENTATION` and
`GAME TOUCH`), `LIBRARY` (`GAME FOLDERS`, `PATCH A ROM`, `COLLECTION`, `PLAY ORDERS`, `LINK PLAY`, `BOX ART DOWNLOAD`,
`ART STYLE`, `STEAMGRIDDB KEY`, `BOX ART LOCATION`, `ADD ALL TO STEAM`), `SAVES` (`IMPORT SAVES`, `TRADE SAVES`,
`SAVE BACKUPS`, `SYNC FOLDER`), `CONTROLS` (`GAME BUTTONS`,
`HOTKEYS`) and `APP` (`LANGUAGE`, `CHECK FOR UPDATES`, `RUN SETUP`, `VERSION`). The companion's
`SETTINGS` has the same rows (see "Where the settings are" below).

`PATCH A ROM` takes `.bps`, `.ups`, `.ips` and `.xdelta` patches (and IPS32),
picked in its browser or dropped on the window. An `.ips` or `.xdelta` names no
game, so `PICK ITS GAME` lists the games it fits, a known clean copy first. An
`.xdelta` (most DS hacks) shows the file it was made from as `MADE FROM`, and
`PATCHING` shows how far along it is: `B` stops it and saves nothing. An
`.xdelta` that xdelta3 compressed a second time (LZMA, its default, or DJW)
works the same. `NAME`
fills in `Pokemon - <title>` for the new game (pick it to type your own), its
box art is looked for at once, and once the game info knows a newer version of
a hack you patched, its card says `NEW VERSION`. Every other game it recognises
shows its version too, and says `NEW VERSION` the same way
([Which version you have](library.md#which-version-you-have-and-newer-ones)).
[Patch a ROM hack](library.md#patch-a-rom-hack) has the details.

`ORIENTATION` turns the whole picture for a screen that is mounted another way:
`LANDSCAPE` (the usual), `PORTRAIT` (a quarter turn clockwise),
`LANDSCAPE FLIPPED` (upside down) or `PORTRAIT FLIPPED` (a quarter turn the
other way). The game list, the games and the companion all lay themselves out
for the turned screen, and touch follows the turn.

Touch and the mouse work on the game list, its screens, the game menu and the
companion: tap a row or a tab as you would press A on it. `GAME TOUCH` says what
touch does on a game itself, and is in a DS game's Settings, not a Game Boy or
GBA game's (they have no touch screen). `DS SCREEN ONLY` (the default) presses a DS game's
touch screen wherever it is drawn and leaves the rest alone, so a stray finger
never moves your character; `OFF` leaves the touch screen to the D-pad
(SELECT + D-pad + A). A DS game's own companion and menus are still worked with
the controller.

To start a game straight away, for a frontend or a shortcut, give its file:
`Ropeaway.exe "D:\Games\My Game.gba"`. `--fullscreen` or `--windowed` before
it picks the screen for that start, and `--data FOLDER` uses another data
folder than the one beside the program. Started from Steam's Big Picture or a
Steam Deck's Game Mode, it goes full screen by itself. See
[Steam, Playnite and other launchers](launchers.md) for each launcher's setup.

### Language

`LANGUAGE` (in `SETTINGS`, `APP`, in the game list and in the companion) puts
the menus in French, German, Italian, Spanish, Portuguese (Brazil's and
Portugal's as two choices), Japanese or Korean. Each language is listed in its own words,
so you can find yours whatever the menus are in, and the menus switch as soon
as you pick it.

It starts on `AUTO`. In a game, `AUTO` follows the game's language: a German
cart puts the menus in German, and a Japanese or Korean cart in Japanese or
Korean. In the game list, and in a game whose language
the menus don't have, it follows your computer's language, and English when the
menus don't have that one either. No game came out in Portuguese, so with your
computer set to Portuguese, `AUTO` shows Portuguese over an English game too.

The words are the Android app's. The rows only the desktop has (the shaders,
`DOCKED`, the box art rows and the like) stay in English for now, and the
names from your game (its Pokemon, moves, items and places) are always in the
game's own language. In Japanese and Korean, the words the Android app's
tables don't have yet stay in English too.

## Companion views

On a wide screen the companion doesn't have to cover the game. `OVERWORLD`
(what shows while you walk) and `BATTLE` (what shows in a battle), in the
companion's `SETTINGS` > `SCREEN` and in the game list's `SETTINGS`, pick how a
Game Boy, GBA or DS game shares the screen; press the right stick (V on a
keyboard) to switch either as you play. Each picker draws its choices as small
pictures of the screen, so you can see where the game and the details go before
you choose; the new one takes over at once. PC fan games keep `COMPANION VIEW`
(`BATTLE WINGS`, `GAME ONLY`, `WINGS` or `FULL SCREEN`), shown only under the
`FAN RPG PROFILE`. Where the companion goes when you open it is
`COMPANION OPENS AS`.

### How the companion opens

`COMPANION OPENS AS` (in the companion's `SETTINGS` > `SCREEN`, and in the game
list's `SETTINGS`) picks where the companion goes when you press `X`, in every
`COMPANION VIEW`. Its picker draws each choice as a small picture of the screen:

- **`SIDE PANEL, RIGHT`** (the first choice): the companion slides in from the
  right and takes a little under half the screen, and the game moves left and
  shrinks to the largest whole size that fits beside it, so nothing covers the
  game. Press the left stick (K on a keyboard) while it's open to lock it: the
  panel then stays beside the game while you play.
- **`SIDE PANEL, LEFT`**: the same on the left side.
- **`OVERLAY`**: a window in the middle, over the dimmed game (what `WINDOW` used
  to do). The game keeps its size.
- **`FULL SCREEN`**: the companion takes the whole screen while it's open.
- **`SECOND SCREEN`**: the companion stays on your other display all the time,
  in a window that fills it, and the game keeps its own window. It's offered
  once a second display is found. `X`, or a click on that display, gives the
  companion your buttons; `X` again gives them back to the game. While you
  play, it shows the companion's last page, brought up to date twice a second.
  Without a second display the companion opens as `SIDE PANEL, RIGHT`.

With `SIDE PANEL, RIGHT` or `SIDE PANEL, LEFT` in use, `PANEL LOOK` picks
`SOLID` (the game moves aside) or `GLASS` (the panel is see-through over the
game, which keeps its size).

When you've never picked one, `COMPANION OPENS AS` says `AUTO: ...` with the
choice the app makes for this window: `SIDE PANEL, RIGHT`, `OVERLAY` for a game
the companion can't read, and the companion under the game when the window is
taller than it is wide. A window held that way always puts the companion under
the game, whatever you pick, except `SECOND SCREEN`. Each page under
`BY CONSOLE` keeps its own `COMPANION OPENS AS` (see [The views](#the-views)),
and `FOLLOW AUTO AGAIN` on `ALL GAMES` gives its choice back to `AUTO`.

If you used `WINDOW`, `SIDE PANEL`, `GLASS DRAWER` or `STEP BACK` before, the
app moved it over once: `COMPANION VIEW` became `GAME ONLY`, and
`COMPANION OPENS AS` became `OVERLAY` (from `WINDOW`) or `SIDE PANEL, RIGHT`
(the others, with `PANEL LOOK` on `GLASS` for `GLASS DRAWER`).

`COMPANION OPENS AS` is for Game Boy and GBA games. DS games and PC fan games
keep their own way of showing the companion for now.

### The overworld

`OVERWORLD` (in the companion's `SETTINGS` > `SCREEN`, and in the game list's
`SETTINGS`) picks what shows while you walk around, out of a battle. Its picker
draws each choice as a small picture of the screen:

- **`GAME ONLY`**: the game fills the screen with nothing over it.
- **`SINGLE SCREEN WITH DETAILS`**: the game fills the
  screen with the HUD's details in its corners, as before.
- **`WINGS`**: the game at the largest whole size that leaves room on both
  sides, with the details in the wings beside it.
- **`BOTH SCREENS`**: offered for DS games, which show both of their screens.

`DETAILS`, under it, opens `OVERWORLD DETAILS`: `PARTY`, `MINIMAP`, the steps left
on the spray, `WILD HERE`, `BAG`, `PC BOX`, `MONEY`, `TRAINER CARD` (your
badges and play time), `NEXT LEADER` (the next leader and the level cap, the top level on their team; click `SHOW TEAM` to see the team),
`WEAK TO` (the kinds your party is weak to) and `DEX` (how many kinds you have
caught and seen), each on or off. `NEXT LEADER` and `WEAK TO` are on to begin
with. `QUICK SET`, at the top of the page, steps through ready lists of details
to start from: `EXPLORER`, `NUZLOCKE`, `COLLECTOR` and `MINIMAL`. It says
`MINE` once you change a detail yourself.

In the wings, each creature in the party gets its full name, its level, its
kinds and its HP, and a game with no map of its own puts the other cards in the
map's place. The same details show in the HUD's
corners and in the wings, and the HUD's own part switches change them too.
Where the window leaves room for a bar above the game, your money, badges and
play time show in that bar, so `MONEY` and `TRAINER CARD` don't repeat them in
a wing.

With `WINGS`, the details share the two wings so that neither side is much
fuller than the other: the party counts the most, then the minimap, then the
wild ones here. Each row says which wing a detail is on. To move one, drag it
to the other wing with the mouse or a finger, or pick it on the
`OVERWORLD DETAILS` page and press Left or Right on the D-pad. It then stays
there (the row says `KEPT`), and the others only move as little as they need
to keep the sides even. `BALANCE ALL AUTOMATICALLY` lets every detail go back
to wherever the balance puts it. In the game list's `SETTINGS`, pick a detail
again to keep it on the other wing, and once more to turn it off.

A battle shows the way `BATTLE` says (below). `OVERWORLD` and its details are
kept per console (`BY CONSOLE`) and per game, the same way as `COMPANION VIEW`
(below).

### Battles

`BATTLE` (in the companion's `SETTINGS` > `SCREEN`, and in the game list's
`SETTINGS`, just under `OVERWORLD`) picks what shows in a battle. Its picker
draws each choice as a small picture of the screen:

- **`BATTLE WINGS`**: the game shrinks to the largest whole
  size that leaves room on both sides, with the battle's details in the wings
  beside it. DS games get them too, in `DS LAYOUT` `WINGS` (one screen beside
  the wings); a DS layout that shows both screens shows the cards instead.
- **`FULL SCREEN CARDS`**: the game fills the screen and four cards sit over it,
  as in a DS game.
- **`SAME AS OVERWORLD`**: a battle looks just like the field, as `OVERWORLD`
  says. With `OVERWORLD` on `WINGS`, the wings stay and fill with the battle's
  details, as in `BATTLE WINGS`.

`BATTLE DETAILS`, under `BATTLE WINGS`, picks the wings' details: `FOE` (its
name, level, HP, kinds and what it's weak to), `MOVES` (how each of your moves
does against it), `YOUR SIDE` (your own fighter, with its ability, item and
stat changes), `PARTY` (your whole party in a list, each with its name, level,
kinds and HP, the one fighting framed), `CAUGHT` (whether you have its kind,
with your chance to catch a wild one as a bar) and `SPEED` (your speed and the
foe's as two bars, and who moves first). All six are on to begin with:
`PARTY`, `YOUR SIDE` and `SPEED` go on the left, `FOE`, `MOVES` and `CAUGHT` on
the right. If you turned some off before, `YOUR SIDE` and `SPEED` come on once.
Drag one to the other wing, or press Left or Right on it on the `BATTLE
DETAILS` page, to keep it there; `BALANCE ALL AUTOMATICALLY` lets them all go
again. These are
kept apart from `OVERWORLD DETAILS`.

`FULL SCREEN CARDS` shows four cards: the foe's (its name, level, an HP rope,
its kinds and, for a wild one, your chance to catch it), your side's (your
fighter's name, level and HP), `FIGHT / BAG / PARTY / RUN`, and your moves,
each tagged `Strong`, `Weak` or `No effect` against the foe. Tap or click a
button on the command or move card to press it in the game (`RUN` is greyed
in a trainer battle). The cards start with the foe top left, your side top
right, the commands bottom left and the moves bottom right. Drag a card to
any of six places (the top or bottom of the screen, on the left, in the middle
or on the right): a card already there swaps places with it. `CARD PLACES`,
under `FULL SCREEN CARDS`, lists where each card is; pick one to step it to
the next place, and `PUT THE CARDS BACK` puts them where they started. A
double battle shows no cards (the companion's `BATTLE` tab has both sides).
`HIDE CARDS` puts them away until you press it again, and the cards go away
while the companion is open.

With `FULL SCREEN CARDS`, a DS game's battle plays in `ONE SCREEN`, whatever
`DS LAYOUT` says, and your `DS LAYOUT` comes back when the battle ends. The battle's buttons stay in their strip along the bottom, and the foe's
card sits at the strip's left end, so nothing covers the foe. When you pick a
move, each move button carries its `Strong`, `Weak` or `No effect` tag. When the
side bars are wide enough both cards sit in the bars instead. A DS game's cards
can't be moved.

`BATTLE`, its details and its card places are kept per console and per game,
the same way as `OVERWORLD`. If you used `COMPANION VIEW` before, the
app moved it over once: `FULL SCREEN` became `FULL SCREEN CARDS`,
`BATTLE WINGS` and `WINGS` became `BATTLE WINGS`, and every other view
(`GAME ONLY`, `WINDOW`, `SIDE PANEL`, `GLASS DRAWER`, `STEP BACK`) became
`SAME AS OVERWORLD`. The old two card design and the `WINDOW`, `GLASS DRAWER`
and `STEP BACK` battle layouts are gone.

### AUTO layout

Until you pick a look, `OVERWORLD` and `BATTLE` follow `AUTO`, as
`COMPANION OPENS AS` does. Their rows say `AUTO: ...` with what the program
picks for this game in this window, and the `AUTO LAYOUT` row says what kind
of screen it sees: `WIDE WINDOW` for a window about as wide as a phone held
sideways (21:9 or wider), `WINDOW` for a 16:9 or 16:10 one, `TALL WINDOW` for a
window taller than it is wide, and `TV` while `DOCKED` says you're playing on a
TV. On Android the same row says `PHONE SIDEWAYS`, `TABLET SIDEWAYS` or
`UPRIGHT`. `AUTO` looks again as the window changes, so resizing it
or plugging in a controller can change its pick at once.

For a GBA game held sideways `AUTO` picks `SINGLE SCREEN WITH DETAILS` (or
`WINGS` for a game `EXPAND` doesn't know) and `BATTLE WINGS`, with
`FULL SCREEN CARDS` on a TV. A Game Boy game gets `WINGS` and `BATTLE WINGS`.
Upright, both get `SINGLE SCREEN WITH DETAILS` and `SAME AS OVERWORLD`. A game
the companion can't read gets `GAME ONLY` and `SAME AS OVERWORLD`.

Pick a look and it's yours: `AUTO` stops changing it. `FOLLOW AUTO AGAIN`, at
`GLOBAL`, gives the choice back to `AUTO`, and a console's profile or a game
with its own look keeps it. If `OVERWORLD` was on `SINGLE SCREEN WITH DETAILS`
or `BATTLE` on `BATTLE WINGS` (the old first choices) at `GLOBAL`, the program
moved them over to `AUTO` once; any other look you had stays.

`ASPECT`, `DS LAYOUT`, `3DS LAYOUT` and a PC fan game's `COMPANION VIEW`
follow `AUTO` too, until you pick one, and their rows say `AUTO: ...` with the
pick. `FOLLOW AUTO AGAIN` under a row you picked gives it back.

- `ASPECT`: `EXPAND` in a window wider than it is tall, `ORIGINAL` upright or
  in a game `EXPAND` doesn't know (its details then go in `WINGS`).
- `DS LAYOUT`: `ONE SCREEN` in a usual window, `TOUCH IN WING` in a very wide
  one, `STACKED` upright, `WINGS` on a TV.
- `3DS LAYOUT`: `WINGS` in a usual window, `TOUCH IN WING` in a very wide one,
  `STACKED` upright, `ONE SCREEN` on a TV.
- A fan game's `COMPANION VIEW`, at the `FAN RPG` profile: `WINGS` in a window
  held sideways, `FULL SCREEN` upright or on a TV. It follows `AUTO` while
  nothing but `GLOBAL`'s `BATTLE WINGS` sets it, and is read as the game starts.

`DS LAYOUT ON TV` and `3DS LAYOUT ON TV` stay your own picks for the TV; until
you pick one, they follow `AUTO` on the TV. The DS and 3DS layouts look again
as the window changes, while the game runs. If `DS LAYOUT` was on
`ONE SCREEN`, `DS LAYOUT ON TV` on `WINGS`, `3DS LAYOUT` on `BOTH SCREENS`,
`3DS LAYOUT ON TV` on `ONE SCREEN` or `ASPECT` on `EXPAND` (the old first
choices), the program moved it over to `AUTO` once, even if you had picked it
yourself. Any other choice you had stays.

### The views

Settings' `BY CONSOLE` group has a page for each kind of game: `ALL GAMES`,
`GAME BOY ADVANCE`, `GAME BOY AND COLOR`, `DS`, `3DS` and `PC FAN GAMES`. A
page holds the companion's layout for those games (`COMPANION OPENS AS`,
`OVERWORLD`, `BATTLE` and their details; a PC fan game's `COMPANION VIEW`), and
the DS and 3DS pages a `SCREENS` group with the rows only they have:

- `DS`: `DS LAYOUT`, `DS WING SIDE`, `TOUCH WINDOW`, `TOUCH GROWS`,
  `MENU AT THE EDGE`, `GAME TOUCH` and `DS RESOLUTION` (`ORIGINAL` to `8X`, the same row as the
  DS menu's).
- `3DS`: `3DS LAYOUT`, `TOUCH GROWS`, `BATTLE BUTTON LOOK` (`REDRAWN`,
  `GAME ART` or `LOW ROW`) and `3DS RESOLUTION` (`ORIGINAL` to
  `10X`; higher draws the 3D smoother and needs a stronger graphics card).

A new resolution starts with the next game you open. `TOUCH GROWS` is set
apart for DS and 3DS games. `ALL GAMES` is for every game; a console's page is
for its games only. A game can have its own as well: `LAYOUT FOR` at
`THIS GAME`, in the companion while it runs. The game's own view wins, then its
console's, then `ALL GAMES`. The rows under `COMPANION VIEW` say where its view is set and, when a
more specific level has its own, which one is in use. `FOLLOW GLOBAL AGAIN`
(or `FOLLOW GBA PROFILE AGAIN` and the like) lets go of the level's own view.
The right stick keeps the view it steps to at the level `LAYOUT FOR` shows.
A profile's views are kept in `layout-profiles` in the data folder, a game's
in `game-settings` beside its `THIS GAME ONLY` file. A game that had its own
view under `THIS GAME ONLY` keeps it, as its `THIS GAME` view.

- **`BATTLE WINGS`** (the first choice): on the field the game fills the screen
  with the HUD. When a
  battle starts, the game shrinks to the largest whole size that leaves room on
  both sides: your party on the left, the matchup on the right (the foe, its
  types, the types it's weak to, how each of your moves does against it and,
  at the foot, the Pokemon in your party that would do better against it). On a 16:10 screen a strip
  above the game shows where you are, the time and your badges, and one below
  it the buttons and the steps left on the spray.
- **`GAME ONLY`**: the game fills the screen, battles too, with nothing around
  it.
- **`WINGS`**: the battle layout all the time, with the map on the right when
  you're not in a battle. `SELECT` + Up and Down zoom the game's own area
  beside the wings.

On a narrow wing, such as a 1920 x 1080 handheld's, the wings make room rather
than cut words short: a long move name gets its own line with its PP moved
down beside its power, the matchup shows only its multiplier (`2x`, `1/2x`),
and `SPEED` and `SWITCH TO` use shorter words. For roomier wings, set
`WING ROOM` to `WINGS FIRST`: the game is a size smaller and each wing half as
wide again.

Tap or click the HUD's buttons to use them: a party slot opens its summary, the
minimap opens `MAP`, the balls and `BAG` open the bag, `PC` turns on the game's
PC, `HEAL` asks and then heals your team, `WILD` opens `GUIDE`, a [shiny hunt](shiny-hunt.md)'s count opens `HUNT`
(or counts one on a `BY HAND` hunt), and `COMPANION` opens the companion. A tap on a wing
opens the companion on that wing's page (the party wing on `PARTY`, even in a
battle).
- **`FULL SCREEN`**: the game always fills the screen. A Game Boy or GBA
  battle shows as `BATTLE` says (see [Battles](#battles)).

  PC fan games with the companion fill the whole screen on the map in
  `FULL SCREEN` (`WIDE VIEW` in the screen's shape) and go back between the
  wings for their menus and battles. See [PC fan games](pc-fan-games.md).

  A DS game's battle with `FULL SCREEN CARDS` plays in `ONE SCREEN` (see
  [Battles](#battles)). In that battle, `R3` peeks at the touch screen: tap it to bring the touch screen in over the
  dimmed game and keep it there, or hold it to look for as long as you hold.
  While the touch screen shows, a pointer appears: the D-pad moves it, A taps
  (hold A to drag) and B, or `R3` again, puts the touch screen away. When the
  game asks for the touch screen on its own, it floats in over the game the
  same way, and `R3` gives you the pointer. A battle's bag and party, and the
  menus `ONE SCREEN` shows side by side, still show both screens.

Click a wing (or touch it) to open the companion on that wing's page: the
party's wing opens `PARTY`, the other `MAP`, or `BATTLE` during a battle. Under
the map, `HERE` lists this area's wild kinds, each with its icon, the levels
you meet it at and a tick once you've caught one (the ones you haven't are
faded). `QUICK BAG` counts your balls, your healing items and your keep-away
sprays, and while a spray works it shows the steps it has left. At the foot of
the wing, `SAVE STATE` saves a state at once (the same one the hotkey and the
quick menu save), and `CLOSE GAME` asks before it takes you back to the game
list: `Cancel` is picked first, and `B` or `Esc` keeps playing. Both take a tap, a click or a pen. Whatever doesn't
fit the wing, or your game doesn't tell the app, is left out. When no strip runs above or below the game, a
small card at the bottom of the left wing shows the buttons for a few seconds
as a game starts, and again when you've been idle a while.

The game moves into its new place smoothly when a view changes.

A move running low on PP shows its PP in orange (a quarter of its PP left, or 2
in games where the full amount isn't known) and in red once it's out, in a
Pokemon's summary and in the battle's move list, so you know to heal before the
next fight.

`LEVEL CAP` (in `SETTINGS`, `GAMEPLAY`, off at first) is for runs with a level
rule. It takes the top level of the next leader you haven't beaten as your cap:
`NEXT BOSS` in the `GUIDE` names it, and a party slot whose level is past it
shows that level in orange. It follows the guide, so games without a `NEXT BOSS`
page have no cap.

`TEAM CHECK`, under the next boss's team in `NEXT BOSS`, puts your party up
against it by type and moves: `LEAD WITH` names your best opener, each of the
boss's Pokémon gets `BEST` (which of yours hits it hardest) and `RISK` (which of
yours it hits hardest), and `NO ANSWER` in orange marks one nothing of yours hits
super effectively. Stats, abilities and items don't count.
[The guide](guide.md#team-check) has the details.

## The HOME tab

`HOME` is the first tab, the house at the start of the bar, and the companion
opens on it in GBA and Game Boy games. It puts the things you check most on one
page:

- Along the top, a status bar with your game's name, your money, the time on
  your computer's clock and, on a laptop, how much battery is left.
- `PARTY`: your six, with each one's level and HP. Tap one to open its summary.
- `MAP`: the region with you on it and the name of the place you're in. Tap it
  to open `MAP`. When the game has no map to draw, it's a line with the place's
  name.
- `TRAINER`: your badges, your play time and how many you've caught and seen.
  Tap it to open your trainer card.
- Along the bottom, shortcuts to tabs that aren't on the bar.

HOME fits itself to the companion's size. In a small window the party becomes
a column of icons and the shortcuts show icons alone; in a wide one the map gets
a column of its own, and in a tall one it goes across the top. Nothing scrolls:
a card that doesn't fit is left out until the window is bigger.

When you open a tab from HOME, BACK takes you back to HOME.

To choose what HOME shows, open `SETTINGS` and pick `HOME TAB` in the
`COMPANION` group. Under `CARDS`, pick a card to switch it between `SHOWN` and
`HIDDEN`. Under `SHORTCUTS`, switch each tab `ON` or `OFF`: up to six sit along
the bottom, in the tab bar's order. Your choice is shared by every game. Don't
want HOME? Hide it in `TAB BAR` like any other tab, and the companion opens on
`PARTY` instead. A DS game's companion has no HOME.

## Second screen: the companion on your phone

Playing on a handheld and want its whole screen for the game? Turn on
`SECOND SCREEN` (in the companion's `SETTINGS`, `COMPANION` group; off at
first; in a DS game, the row after `DS RESOLUTION` in the gear tab's `SETTINGS`) and your phone
or tablet shows the companion's `PARTY`, `BAG`, `GUIDE` and the battle card in
its web browser, while the game keeps the handheld's screen. It's one setting
for every game: turn it on in a DS game and it's on in your GBA games too.

1. Connect the phone and the computer to the same network (the same Wi-Fi at
   home, say).
2. In a game, open the companion, then `SETTINGS`, and turn on
   `SECOND SCREEN`.
3. Under it, Ropeaway shows an address and a QR code. Scan the code with the
   phone's camera, or type the address into its browser. In a DS game the code
   shows beside the list while `SECOND SCREEN` is picked, and the address sits
   at the top of the list too.

The page has four tabs: `PARTY` (each one's level, HP, kinds, held item and
moves), `BAG` (pocket by pocket), `GUIDE` (where you are, your badges, money,
play time, the next boss and its team, what's wild here and the items left to
pick up) and `BATTLE` (the foe's card and what each of your moves does to it).
A battle opens `BATTLE` by itself and its end goes back to `PARTY`. The page
wears the companion's look and theme, follows `SPOILERS`, and catches up twice
a second. The dot at its top turns red when it can't reach the game.

The page only shows: nothing you tap on the phone changes the game. It works
inside your own network, with no account and nothing sent anywhere else. The
address carries a code of its own that changes each time `SECOND SCREEN` turns
on, so only someone who sees it can open the page. Ropeaway stops serving the
page when you turn `SECOND SCREEN` off or close the game, and starts again
with a new address the next time.

Things to know:

- The first time, Windows may ask whether Ropeaway can use your network. Allow
  it on private networks, or the phone can't reach the page.
- `NO HOME NETWORK` under the row means the computer isn't on a home or office
  network the phone could share (a phone hotspot works too).
- The line under the QR code says how many screens are watching.
- It works in Game Boy, GBA and DS games. In a DS game, `GUIDE` shows the
  next boss's team the way the DS companion's `GUIDE` does (tap `SHOW` to see
  who each one is) and what's wild where you are; it has no play time. A DS
  game the companion can't read says so on the page instead.

## Copy your team as Showdown text

A Pokemon's summary on `PARTY` has `COPY AS SHOWDOWN` and `COPY TEAM` along
its bottom, beside `STATS`. `COPY AS SHOWDOWN` copies that Pokemon to your
clipboard as a Showdown set; `COPY TEAM` copies your whole party, a blank line
between each one. A short `COPIED AS SHOWDOWN` message says it worked. The set
holds what the companion can read for sure: its nickname, held item, ability
when the game settles it, level, shiny, EVs and IVs when the stats can be read,
nature and moves, with your game's own names. Eggs are left out. See
[Party and summaries](party.md#copy-as-showdown-your-team-as-text) for what each
line means.

## Where the settings are

The companion's `SETTINGS` has the same groups in the same order as the app on
a phone or handheld, so a page you know there is where you expect it here. Rows
only this version has sit in the group they fit best, and rows that only make
sense on a phone (touch controls, a dual-screen device's own rows, sign ins) are left out.

| Group | Rows | Added for Windows and Linux |
| --- | --- | --- |
| `MAKEOVER` | `PLAYER LOOK` and `RIVAL LOOK` (FireRed, LeafGreen, Emerald, Ruby and Sapphire), `TEXT LOOK` (FireRed, LeafGreen and Emerald), `FOLLOWER` and `IF NO SPRITE`, `DAY AND NIGHT` (GBA games) | |
| `FF / SPEED` | `FF`, `FF SPEED`, `GAME SPEED`, `REWIND`, `SPEED OPTIONS` (`SCENE SPEEDS`, `FF MODE`, `FF MUSIC`, `SLOW SPEED`, `TURBO RATE`) | |
| `SOUND` | `GAME VOLUME`, `MUTE GAME`, `CLICK SOUND` | |
| `GAMEPLAY` | `WILD ENCOUNTERS`, `AUTO-RUN`, `RUN INDOORS`, `INSTANT TEXT`, `REUSABLE TMS`, `SKIP ANIMATIONS`, `TRADE EVOS`, `QUICK HATCH`, `LEVEL UP ALL`, `WILD PIN`, `UNCAUGHT ALERT`, `SHINY ODDS`, `NUZLOCKE`, `CHEATS` (GBA games) | `LEVEL CAP` |
| `SCREEN` | `ASPECT`, `ZOOM`, `AUTO ZOOM IN`, `LOOK AROUND`, `HUD`, `BATTLE BUTTONS`, `DISPLAY OPTIONS`, `LAYOUT FOR`, `COMPANION VIEW`, `VIEW`, `SIDE BARS`, `COMPANION BACKGROUND`, `THEME`, `DARK MODE`, `FPS / CPU` | `COMPANION VIEW` (PC fan games) adds `BATTLE WINGS`, `WINGS` and `FULL SCREEN`; `OVERWORLD` and its `DETAILS`; `BATTLE`, `BATTLE DETAILS` and `CARD PLACES` |
| `SCREEN` > `DISPLAY OPTIONS` | `SHADER`, `PRESET`, `COLORS`, `FILTER`, `GRID`, `UNLIT SCREEN`, `DIM COMPANION`, `BACKGROUND`, `UI SIZE`, `MENU SCALE`, `WING ROOM`, `WING LOOK`, `STRETCH`, `REDUCE MOTION` | `LOOK`, `FULLSCREEN`, `ORIENTATION`, `GAME TOUCH` |
| `COMPANION` | `BATTLE INFO`, `BATTLE HINTS`, `BATTLE VIEW`, `ONE-TAP MOVES`, `BATTLE STYLE`, `FOE IVS`, `BATTLE FOCUS`, `TAB BAR`, `HOME TAB` | `SECOND SCREEN` (the companion on a phone's browser) |
| `CONTROLS` | `GAME BUTTONS`, `HOTKEYS`, `QUICK MENU` (`STYLE`, `OPEN`, `ACTIONS`) | `RUMBLE`; `CONTROL HINTS` (the controls under a PC fan game's picture, on at first); `GAME BUTTONS` > `BUTTON LAYOUT` and `BUTTON PROMPTS`; `HOTKEYS` sets which button opens the quick menu, the companion and the HUD cursor |
| `APP` | `LANGUAGE`, `TIPS`, `DATA PACKS` | `POWER PROFILE`, `EDIT PROFILES`, `THIS GAME ONLY`, `RESUME GAMES`, `RECAP ON START`, `CHECK FOR UPDATES`, `DISCORD STATUS`, `WEEKLY CHALLENGES` |

Under the list are `CLOSE GAME` and `RESTART GAME`. Pages open with A and close
with B. A DS game's companion keeps its own `SETTINGS` (the gear tab), which has
`DS LAYOUT`, `LOOK`, `DS WING SIDE`, `TOUCH WINDOW`, `CHEATS`, `DS RESOLUTION`,
`SECOND SCREEN`, `AUTOSAVE` and `SHINY ODDS`.

`ZOOM`, under `ASPECT` when it isn't `ORIGINAL`, shows how far you're zoomed
in as a share of the closest step. Tap it to pick a step from a list instead of
pressing `SELECT` + Up or Down until you reach it.

Zoom works in every game `EXPAND` supports ([Screen](screen.md) lists them). A
FireRed or Emerald hack that isn't on that list zooms too when it kept the
original game's code: Ropeaway checks the ROM when the game starts, the same
way the Android app does. A game it can't check says `This game doesn't zoom`.

Zoomed out in a GBA game, `MENU ON THE SIDE` (under `AUTO ZOOM IN`, on at
first) moves the game's START menu from the middle of the screen to its right
edge, bigger, and the view stays zoomed out while it's open. With `AUTO ZOOM IN`
off, every box the game draws over the map moves, twice as big, even with
`MENU ON THE SIDE` off: menus like the PC's or a shop's and `YES` / `NO` go to
the side of the screen the game drew them on, and the text box goes along the
bottom. With `AUTO ZOOM IN` on, a box that doesn't pull the view in (some hacks'
conversations) moves the same way. With the `HUD` on, the text box sits right
above its bar and a menu starts right below its minimap, a little smaller if it
needs to be. At 1x only a box the `HUD` covers moves. Turn `MENU ON THE SIDE` off to keep the START menu where the game
draws it.

`WILD ENCOUNTERS`, `AUTO-RUN` and `RUN INDOORS` work in every Game Boy Advance
game whose quick menu has them, and read `N/A` in the others. Give `RUN TOGGLE`
a button in `HOTKEYS` to turn `AUTO-RUN` on and off with one press.

`SKIP ANIMATIONS` (`OFF` at first) turns on the game's own `BATTLE SCENE: OFF`
option for you, so moves land without their animations and battles go by
quicker. It works in Ruby, Sapphire, FireRed, LeafGreen and Emerald, and reads
`N/A` in other games. Turn it off and the battle scene comes back on. Since it's
the game's own option, saving in the game keeps it in your save, and you can
change it any time in the game's `OPTIONS`.

`CHEATS` opens the game's cheats: the `BUILT IN` ones, your codes, and
`ADD FROM CLIPBOARD` and `IMPORT FILE` to add more. Cheat files go in
`DATA\cheats`, or drag one onto the window. See [Cheats](cheats.md#on-windows-and-linux).

`QUICK HATCH` (`OFF` until you turn it on) saves you the walk an Egg needs.
With it on, an Egg in your party gets a `HATCH` button on its summary. Pick it
and confirm: the companion closes, and the next step you take on the field
plays the game's own hatching, with its nickname question, and adds the new
Pokemon to your Pokedex. It works on the field with no menu, text or battle
open, and an Egg higher in your party that's already about to hatch goes first,
so `HATCH` tells you to hatch that one before this one. **Save in the game** to
keep it. `QUICK HATCH` works in Emerald and reads `N/A` in other games.

`UNCAUGHT ALERT` (`OFF` until you turn it on) helps you fill your Pokedex. With
it on, when a wild Pokemon you haven't caught yet shows up, a line on the game
screen names it, as the battle's menu comes up. It says so once a battle, names
both in a double battle, and stays quiet in a trainer's battle, where you can't
catch anything. The game isn't stopped. It goes by your Pokedex's caught marks,
the same ones as the HUD's `WILD` button, so one you've only seen still counts.
It works in the GBA and Game Boy games whose Pokedex the companion reads, and
reads `N/A` elsewhere.

### LEVEL UP ALL

`LEVEL UP ALL` brings every Pokemon in your party and PC up to one level. It's
in `GAMEPLAY` in Monomyth v1.0 and v1.1, and it works from the field: finish any
battle, menu or text box first.

First pick whose Pokemon go up: `PARTY AND PC`, `PARTY ONLY` or `PC ONLY`. A
choice with nobody to raise reads `N/A`. Then pick how high to go:

- `HIGHEST`: the level of your strongest Pokemon, party and PC alike.
- `NEXT BOSS`: the level of the strongest Pokemon on the next team you haven't
  beaten. Once every boss is beaten it reads `N/A`.
- `PICK A LEVEL`: any level up to the higher of those two, with `-10`, `-1`,
  `+1` and `+10`, then `DONE`. It starts at the top, and with `LEVEL CAP` on it
  stops at the cap.

Last, pick what happens to new moves. `SKIP THEM ALL` leaves every Pokemon's
moves as they are. `ASK FOR EACH` asks about each new move a Pokemon with four
moves could learn and fills an empty move slot without asking: pick a move to
forget, `DON'T LEARN IT` or `SKIP THE REST`.

A Pokemon that evolves by reaching a level evolves on the way up, without the
animation, and one still using its species name takes the new one. Evolutions
that need an item, a trade or friendship stay yours to do, and a held item that
stops evolutions still stops this one. Eggs, and Pokemon already at that level or
above it, don't change.

The change is in your running game until you save, so **save in the game** to
keep it. If you change your mind, restart the game before saving. Once you've
used it, achievements pause until you open another game.

`WILD PIN` (`ON` at first) puts a `PIN` button on the wild rows of `GUIDE` >
`HERE`: `GRASS / CAVE`, `SURFING`, `ROCK SMASH` and the three rods. Pin one and
the next wild Pokemon you meet that way on this map is that one, at a level
from its own range there. A pinned fishing row works with any rod. The pin is
for one encounter: it goes when a wild battle starts, when you leave the map,
or when you tap `UNPIN`. A trainer battle leaves it in place. The game still
makes the Pokemon itself, and your save is never changed. `PIN` is greyed in a
battle and while the `NUZLOCKE` tracker is on, which says why under the first
heading. Achievements pause while a pin is in and through the battle it ends
at. The `HUD`'s `WILD` button wears a red pin while one is in. `WILD PIN`
works in FireRed, LeafGreen and Emerald (English) and Monomyth, and reads
`N/A` in other games. Turn it `OFF` to hide every `PIN`.

The `MISSIONS` tab (under `MORE`) shows a game's own [mission log](missions.md):
Unbound's Mission Log with its story line, the quest menu of Lazarus and Super
Mariomon, and Odyssey's side quests (its tab says `QUESTS`). Click a mission to
open it, and the button in the title picks which ones the list shows. It only
reads the game.

The `HUNT` tab (under `MORE`) counts a [shiny hunt](shiny-hunt.md) for you in
Game Boy Color and GBA games: wild encounters, resets or hatched eggs, with your
odds and play time. While a shiny is out, `LOAD STATE` and `RESTART GAME` wait a
few seconds, so a slip can't lose it. Each game's hunts are kept in the `hunts`
folder beside your saves.

`SPOILERS` (`SETTINGS`, `COMPANION`) plays a game [without spoilers](spoilers.md):
on `HIDE`, Pokémon you haven't seen, moves still to come and the bosses past the
next stay "???" until you click them open. A new save asks you once. Each game's
choice is kept in the `spoilers` folder beside your saves.

A feature new in this version carries a green `NEW` beside its row for a week
after you first run a version that has it.

## Discord and Steam status

With the Discord app open on the same computer, your Discord friends see what you're playing.
`SETTINGS` > `APP` > `DISCORD STATUS` picks how much they see:

- `GAME` (the start): the game's name and how long you've played this time.
- `DETAILS`: the same, plus where you are, your badges and the partner at the front of your party, such as
  `ROUTE 104 · 3 badges · EMBERPUP Lv18`. It changes as you play, at most every 15 seconds.
- `OFF`: nothing. Ropeaway doesn't talk to Discord at all.

It needs nothing set up and no sign in: Ropeaway talks to the Discord app on your computer, never to the internet.
Start Discord before or after the game, either way works; Ropeaway looks for it every 20 seconds. Discord's own
`Settings` > `Activity Privacy` > `Share your detected activities with others` has to be on. A build that reads
`NOT IN THIS BUILD` beside `DISCORD STATUS` wasn't made with a Discord app to show the status under.

Steam can't show more than a name for a game it didn't sell, so your Steam friends see `Playing` and the name of the
Steam shortcut. Add each game with `ADD TO STEAM` (see [Steam and Big Picture](launchers.md#steam-and-big-picture)) and
start it from Steam, and they see the game's own name. A game started from Ropeaway's own list shows nothing in Steam.

## Shaders and colours

These rows in the companion's `SETTINGS` change how the game looks:

- **`SHADER`**: `OFF` draws the game's pixels as they are. `SHARP` keeps every
  pixel the same size and its edges crisp when the game doesn't fit the screen
  at a whole number scale. `xBRZ` smooths the edges of the pixel art, for a
  cleaner picture on a big, sharp screen. It smooths the creatures on the
  panels beside the game too, drawn at your screen's full resolution, so on a
  4K screen they're round and clean instead of large squares. `PRESET` draws
  the game through a RetroArch shader preset of your choice (see below).
- **`PRESET`**: under `SHADER` `PRESET`, the preset the game is drawn with. Tap
  it to pick a `.slangp` file from `DATA\shaders`; folders open as you go. Any
  RetroArch slang preset works: download the libretro slang shaders
  (https://github.com/libretro/slang-shaders) and copy the folders you want,
  such as `handheld` (LCD grids and the handhelds' colours) or `crt`, into
  `DATA\shaders`. Presets run on your graphics card and need OpenGL 3.3, which
  almost every computer has. If one doesn't load, a notice says so and the game
  is drawn `SHARP`; the log says why. `COLORS`, `FILTER` and `BRIGHTNESS` still
  apply under a preset, and `LOOK` keeps a preset per game. A DS game's
  `SETTINGS` uses the preset picked here, or the game's own under `LOOK`.
- **`COLORS`**: `ORIGINAL` shows the game's colours as it sends them.
  `HANDHELD` gives the softer colours of the handheld's own screen. `OLED` takes
  a little glare off on an OLED screen, and the panels around the game go true
  black, which an OLED doesn't light at all. `BACKLIT` shows the brighter,
  cleaner colours of the backlit GBA SP. `VBA` gives the soft, slightly warm
  colours the old PC emulators showed. `HANDHELD`, `BACKLIT` and `VBA` come from
  the community's colour shaders made for RetroArch.
- **`FILTER`**: the same screen effects as on Android, lined up with the game's
  own pixels. `LCD` draws a grid between them, `LCD PAPER` a softer grid over
  slightly duller colours on a paper grain, `SCANLINES` dark lines between the
  rows, and `CRT` an old TV's glowing rows and colour stripes. `SUBPIXEL` is the
  fine mask over the whole window that was the desktop's only `LCD` before; a
  setting from then keeps it. `OFF` is the default. The effects need the game
  drawn at least two or three times its size to show.
- **`GRID`**: how strong the lines of `LCD` and `LCD PAPER` are: `SOFT`,
  `MEDIUM` (the default) or `STRONG`. It only shows under those two.
- **`UNLIT SCREEN`**: the first GBA's screen, which had no light behind it.
  White shows the screen's dull grey green backing instead of glowing, and dark
  pixels cast a soft shadow down and to the right, as on Android. `OFF` is the
  default. Any `FILTER` draws over it. Game Boy and GBA games only.
- **`LOOK`**: `USUAL` (the default) gives every game the same look. Pick
  `THIS GAME` while a game runs and its `SHADER`, `COLORS`, `FILTER`, `GRID` and
  `BRIGHTNESS` become its own: change them and only this game changes, so a
  Game Boy game can keep `LCD` while your GBA games stay `SHARP`. Your other
  settings stay shared (or stay this game's own under `THIS GAME ONLY`). Pick
  `USUAL` again to give the game back your usual look; what it had of its own is
  forgotten. A DS game's `SETTINGS` (the gear tab) has the same `LOOK` row for its
  `SHADER` and `COLORS`. Each game's look is kept in `DATA\game-looks`.
- **Sound effects**: the game plays through your computer's normal sound output,
  so any equalizer or effects you have set up there (Windows' sound
  enhancements, Equalizer APO, EasyEffects on Linux) already apply. That's why
  there's no `AUDIO EFFECTS` switch here.
- **`BRIGHTNESS`**: lifts the game's darker colours, 80% to 150%. `110%` is the
  default; `100%` is the game's own picture. `BRIGHTNESS`, `FILTER` and `GRID`
  are for Game Boy and GBA games: a DS or 3DS game starts without them, whatever
  the last game used (a DS game has its own look in its `SET` tab).
- **`UI SIZE`**: how large the menus, the HUD, the panels beside the game and
  the companion are drawn. `MEDIUM` is the default; `SMALL` fits more on the
  screen, and `LARGE` is the old, bigger size, easier to read from a distance.
  A DS game's companion follows it too.
- **`MENU SCALE`**: how large the home screen, its menus and Settings are
  drawn, from `90%` to `150%`. `100%` is the default. At a big scale the top
  bar stays the size that fits the window. The Android app has the same
  setting.
- **`WING ROOM`**: how the width is shared between the game and the panels
  beside it. `AUTO` (the default) gives the panels the most room whenever the
  game still fills most of the screen's height (a Game Boy game, or a taller
  16:10 screen), and otherwise uses `BALANCED`. `BALANCED` keeps the game large
  with roomy panels; `GAME FIRST` makes the game as large as it goes, and `WINGS FIRST` gives the
  panels more room for a slightly smaller game. The game always keeps its shape.
  The DS layouts with panels beside the top screen (`WINGS`, `TOUCH IN WING`,
  `TOUCH PIECES`) follow it as well: `GAME FIRST` fills the height and
  `WINGS FIRST` takes a size off the top screen for wider panels. On a large
  screen such as 2560 x 1600, `AUTO` keeps the DS panels as roomy as on a
  1920 x 1200 one, so your party's names fit. A 3DS game's `TOUCH IN WING`
  follows it too: `GAME FIRST` (and `AUTO` on most screens) shows the top
  screen as large as in `WINGS`, with a small touch screen in its wing. In a DS
  game, the first `ZOOM` step starts from the room `AUTO` picked for the window,
  so on a roomy screen it goes one step, to `BALANCED`.
- **`STRETCH`**: off by default. On, the game grows a little past its own shape
  (at most 5%) to fill the gaps round it.
- **`WING LOOK`**: how large the panels beside the game are drawn. `COMPACT`
  draws them a size smaller so more fits, `COMFY` (the default) as worked out
  for the window, and `BIG` a size larger, easier to read from the couch, where
  the window has room for it.
- **`DIM COMPANION`**: the companion and the panels beside the game are drawn
  a little darker, so the game stands out.
- **`BACKGROUND`**: `BLACK` makes everything round the game true black and
  draws the panels beside it as near black cards with a faint edge. `DARK` is
  the same a shade lighter. `THEME` keeps the theme's own colours. `BLUR`
  puts a soft, blurred copy of the game behind the panels, which turn a little
  see-through. With
  `COLORS` `OLED` it starts on `BLACK`, with `DARK MODE` on `DARK`, and in DS games it always starts
  on `BLACK`: most of the window is room round the screens there. Panels that stay still for a minute dim
  a little more, and move by a pixel every few minutes, so nothing burns in.
- **`REDUCE MOTION`**: the party cards beside the game slide in when your team
  changes, and their HP bars glide to the new value. A Pokemon that levels up
  gets a gold glow round its card, a new badge's dot pops, your money counts
  up or down to the new sum, and the bars fade from old words to new ones.
  Turn this on and all of it changes at once instead.
- **`BEZEL STYLE`**: where the screen has room above and below the game (a
  16:9 screen with the wings has just enough), a bar sits in each. Its text is
  sized to the bar. `BLACK` is near black with light text (the default with a
  `BLACK` or `DARK` background, so with `OLED` and `DARK MODE`), `GLOW` is a
  soft, faint glow of the game's own colours, `THEME` the theme's window.
- **`LAYOUT`** (in `SETTINGS` > `SCREEN`, beside `DISPLAY OPTIONS`): picks what the bars and the right wing show, in order.
  `TOP BAR`, `BOTTOM BAR` and `RIGHT WING` each open a list: pick a row to turn
  it on or off, move it up or down, or move it to the top, and `RESET TO
  DEFAULT` puts the list back. Your choice is kept for every game.
  - The top bar starts on the place, the clock, the battery (only while the
    device runs on its battery), your badges (`BADGES 3/8`), the play time,
    your money, `NEXT LEADER` and `LEVEL CAP`.
  - The bottom bar starts on `CAUGHT AND SEEN`, `ZOOM` (as a share of the
    game's picture, shown for 3 seconds after you zoom), `GAME SPEED` (only
    when the game doesn't run at its normal speed), the keep-away spray's
    steps (only while one works) and `AREA ENCOUNTER`. With a `NUZLOCKE` run
    on, that last one says whether this area's encounter is used or free;
    without one, how many of its wild kinds you have caught.
  - Other items you can turn on: `LAST SAVED` (it warns you after half an
    hour without a save), `LEAD POKEMON` (its HP and the EXP to its next
    level), `CAUGHT HERE`, `NUZLOCKE DEATHS` and `BUTTON HINTS` (they fade when
    you leave the controls alone).
  - When a bar runs out of room, the place is cut short first, then the play
    time goes, then the money. `NEXT LEADER` and `LEVEL CAP` always stay. The
    two bars never show the same thing.
  - The right wing starts on `MAP`, `NEXT BOSS` (the leader's name and the
    type most of their team shares, then each of their team with its level
    and types), `HERE`, `QUICK BAG`, `TIP OR WEAKNESSES` (the guide's next
    tip for this area, or your party's shared weaknesses when there is no
    tip) and `STATE BUTTONS`. You can add `ITEMS HERE`, `TMS HERE`,
    `READY TO EVOLVE`, `NUZLOCKE`, `CAUGHT / SEEN`, `BADGES`, `PLAY TIME`,
    `MONEY` and more. What doesn't fit is dropped from the bottom of the
    list. `MAP` always sits at the top and `STATE BUTTONS` at the foot.
  - `PARTY TYPES` (on) puts each party card's types on it in the left wing.
  - `IN A BATTLE` has lists of its own: `BATTLE TOP BAR`, `BATTLE BOTTOM BAR`
    and `BATTLE RIGHT WING`. Until you change it, the battle's top bar is the
    same as the walking one, and its bottom bar shows `FOE` (its name and
    level), `BEST MATCHUP` (how your best move does against it) and, for a
    wild one, `CATCH CHANCE`.
  - The battle's right wing starts on `FOE AND YOU` (both cards; the foe's has
    its ability, held item, stat changes, a star if it's shiny and whether you
    have caught one), `MOVES`, `SPEED` (who moves first), `FOE IVS` (only with
    `FOE IVS` on), `SWITCH TO` (the party member that does best against the
    foe, with a green rim round its card in the left wing), `FOE TEAM` (a
    trainer's other ones) and `CATCH` (a wild one's chance of being caught with
    a x1, x1.5 and x2 ball, from its HP and status right now).
  - Each move shows its PP, whether it's physical, special or status, what it
    does to the foe, how much of the foe's HP it takes (`31-37%`, the lowest
    and highest roll), `KO` when even the lowest roll finishes it and `KO?`
    when only the highest might, and its power and accuracy. The damage is an
    estimate from both sides' stats, levels and stat changes; critical hits,
    abilities, held items and weather aren't counted. A hack that changed its
    moves shows its own numbers. When the wing runs short, the power and
    accuracy line goes first, then `SWITCH TO`, `FOE TEAM`, `SPEED`, `CATCH` and
    `FOE IVS`; the moves shrink to a line each (their damage, or their verdict)
    before they go. The companion's `BATTLE` tab shows the same damage on its
    move cards and the `CATCH` line above them. DS games (Platinum, HeartGold,
    SoulSilver and the Unova games, and the hacks whose moves can be read) show
    the same damage too, worked out their own generation's way.

  Anything your game doesn't tell the app is left out.
- **Wings**: the party fills the left wing top to bottom, a card a Pokemon with
  its level, status, HP and a thin blue EXP bar to its next level (an outlined
  card with a ball for each place still free). A long name gets the room the
  level would take, so it's cut only when it's wider than the card. The right
  wing shows the map round you and, under it, your badges as eight dots, play
  time, the next boss, how many kinds you have caught and seen, your money,
  then `HERE`, `QUICK BAG` and the `SAVE STATE` and `CLOSE GAME` buttons. Whatever the bars above and
  below the game already show is left out of the wing, so nothing is said
  twice. When something happens (a level up, a new area, a save, the spray
  wearing off), a short note shows at the top of the right wing for a couple
  of seconds and fades away.

DS games have the same rows in the companion's `SETTINGS` (the gear tab).

### Overlay: a frame around the game

`SETTINGS` > `SCREEN` > `OVERLAY` draws a frame around a Game Boy or GBA game, in
the room the window leaves, as the Android app does (see
[Screen and display](screen.md#overlay-a-frame-around-the-game)). Pick one:

- `NONE`: no frame (what you had before).
- `STICKER`: the look's sage with a soft dot grid, and a cream card with an ink
  outline round the screen.
- `BEZEL`: a plain dark surround.

The two built-in frames are drawn at the game's own pixel size, with the game at
a whole-number scale inside, so they stay crisp.

You can also bring your own RetroArch overlays. Pick `ADD AN OVERLAY` and choose a
RetroArch `.cfg` (its PNG pictures must be beside it) or a single PNG, or drop
one on the window while the page is open. Unzip a pack first. The game goes where
the `.cfg` says, or into the see-through part of the PNG; a PNG with no
see-through part goes behind the game. A pack with landscape and portrait
pictures uses the one closest to the window's shape. Your overlays are kept in
the data folder's `overlays` folder and listed under `YOUR OVERLAYS`: pick one to
wear it, or press `X` on it to remove it.

The frame isn't drawn while `EXPAND` is in use or while the companion's panels
sit beside the game (the game has no room of its own there), and it takes the
place of `SIDE BARS` and the bars above and below the game while it's on.

## Mystery Dungeon

Pokémon Mystery Dungeon: Red Rescue Team (the US and European carts) and, on
the DS, Explorers of Sky, Time and Darkness get a companion of their own: `TEAM`, `DUNGEON`, `ITEMS` and `JOBS`, in the game's
window colours, with each member's face rebuilt from your game file (Red
Rescue Team only). The
`DUNGEON` tab maps the floor as your team has seen it. `STATES` and `CHEEVOS`
wait under `MORE`. Your game's `INFO` says `TEAM, DUNGEON, JOBS and ITEMS`
under what the companion reads. [Mystery Dungeon games](mystery-dungeon.md)
has each tab.

## AUTO: hacks the companion doesn't know

A FireRed or Emerald hack that Ropeaway doesn't know by name can still get a
companion. When you start it, Ropeaway looks through the hack's own code for
the parts of the original game it still keeps, and finds where your party, its
names and your bag are kept. If it finds them for certain, the companion shows
`PARTY` and `BAG` (with `STATES` and the program's other tabs), the tab bar says
`AUTO` beside them, and the game's name in
`SETTINGS` ends in `(AUTO)`, so you know it was read this way. In the game
list its tile says `PARTLY`, and `COMPANION` in its options (press `X` on it)
says `AUTO: PARTY and BAG, found in the hack itself`.

Nothing is guessed. If the hack rebuilt or moved what the companion needs, it
gets nothing found that way, and you see the usual notice instead of your
party. If the bag can't be read for certain, you get `PARTY` alone. The battle,
map, `DEX` and `GUIDE` need more than this finds, so they stay off for these
hacks, and so does the HUD over the field: press `X`, `C` or your `COMPANION`
hotkey to open the companion. What was found is kept for that ROM in your data folder
(`auto-companion`), so the next start doesn't look again. A hack Ropeaway knows
by name always uses its own data instead.

## Nintendo DS games

Nintendo DS games play on melonDS, in the same program and the same list as
your other games, so everything above still applies. Put your `.nds` files in
`DATA\roms` with the others, or start one straight away with
`Ropeaway.exe "D:\Games\My Game.nds"`. No BIOS or firmware files are needed.

A DS game starts with the DS set to its language: a French, German, Italian,
Spanish or Japanese cartridge in its own, and a European cartridge that holds
several languages (such as Mystery Dungeon: Explorers) in the language of your
menus (`LANGUAGE`), or English if that's one the DS doesn't have.

A DS game's save sits beside the game's file, named after it without the
`.nds` (`My Game.sav`), the way most DS emulators keep it, so a folder you sync
between devices keeps working. The file is the cartridge's own save memory, so
a save from another DS emulator works if you copy it there under that name.
Each time a DS game starts its save is first copied to `DATA\backups`. DS save
states go to `DATA\states` and never hold the save.

`DS LAYOUT` picks where the two DS screens go in the window. Change it in the
DS companion's `SETTINGS`, in the game list's `SETTINGS`, or hold
SELECT and press R2 for the next one or L2 for the one before. A tap on R3 (V on
a keyboard) also steps to the next one. The picker shows each layout as a small picture of the window, marked
the same way as the companion views (`TOUCH IN WING`, `WINGS` and
`TOUCH PIECES` are the ones added here):

- **`ONE SCREEN`** (the first choice): one picture, with no second screen
  beside it. The top screen fills the window. That holds from the title on:
  in the opening of HeartGold, SoulSilver and Platinum the game's touch
  buttons come into the picture (the topics, boy or girl, `YES` and `NO`, the
  ball to touch), and when you name yourself the question stands over the
  keyboard, in Black, White, Black 2 and White 2 too. Tap or click them, or
  use the D-pad and A; where the game itself takes only a touch, A and B press
  the buttons for you. A hack that redraws its opening gets the touch screen
  as soon as the game shows its touch mark. While you walk, `MENU AT THE EDGE`
  (see below) keeps the game's menu buttons in sight. In a battle in HeartGold,
  SoulSilver, Platinum, Diamond or Pearl, while you choose a command or a move, the battle
  stays in view and the foot of the picture splits in two: the game's question
  at the left, and its own buttons at the right (`FIGHT` across the top with
  `BAG`, `RUN` and `POKéMON` under it, or the four moves two by two). Move
  with the D-pad: the button you're on has a white outline and the others are
  darker. A picks it, B goes back, and you can click or tap any of them. In a
  double battle the buttons stand in a row along the foot instead, over the
  message box. In Black, White, Black 2 and White 2 the buttons stand on the
  battle's own text band, right of the question, in the game's colours, and
  the game's own cursor marks your choice. When the
  battle wants the touch screen for something else (the bag or
  your party), the two screens sit side by side until you're back. In Black,
  White and their sequels the X menu's buttons open in a panel at the right
  edge, over the world. In
  HeartGold and SoulSilver the X menu's panel sits at the right edge over the
  world, and the save question shows its message along the foot with `YES`
  and `NO` at the right, so you can answer without the touch screen. Their
  menus show what matters as one picture: the party and the dex's front page
  show the touch screen alone (the top screen only has art there), and the bag
  and the options show the touch screen with the top screen's strip over it
  (the item's description, or the frame you're trying). Pick a creature in
  the party and its strip (name and held item) sits over the choices. Each
  page comes in while the menu fades in. Platinum's dex shows
  both screens side by side, so you can reach its touch buttons. In
  Platinum (USA), when the game wants the touch screen for something else, the two
  screens sit side by side, with nothing dimmed. The controller stylus still
  brings the touch screen in over the game, and `SWAP SCREENS` still shows it
  alone. Other DS games can't say when they want the touch screen, so outside
  those battle buttons the touch screen sits small beside the picture, level
  with its foot, so it covers nothing (on a window with no room for it, you
  get `PICTURE IN PICTURE` there).

  `MENU AT THE EDGE` (on by default) stands a slim column of the game's own
  menu buttons at the right edge in HeartGold, SoulSilver, Black, White,
  Black 2, White 2 and the hacks built on them. Tap or click one and that page
  opens. The column is there while you're free to walk, and goes during
  conversations, battles, menus and cutscenes. In Black, White and their
  sequels it starts as one `X MENU` button, and shows all the buttons once
  you've opened the menu. Platinum's X menu is on the top screen, so it has no
  column. Turn it off in the DS menu's `SETTINGS`, or in `SETTINGS` >
  `BY CONSOLE` > `DS`.
- **`PICTURE IN PICTURE`**: the top screen fills the window and the touch
  screen sits small in its bottom right corner.
- **`TOUCH IN WING`**: the top screen in the middle at the largest whole size
  that leaves a wing on each side. The touch screen sits in one wing, level
  with the top screen's bottom, on a card of its own titled `TOUCH SCREEN`,
  and the companion fills the other: your party down that wing, and the
  right wing's map and facts above the touch screen. `DS WING SIDE` puts the touch screen on the `LEFT` or the
  `RIGHT` (the default). Tap or click that card and the touch screen grows
  over the game, as large as fits, while the game keeps running under it. Tap
  it there as you would on the DS; tap anywhere outside it, or press B, and it
  goes back into its wing. Neither of those two taps reaches the game. Set
  `TOUCH GROWS` (the game list's `SETTINGS`) to `BESIDE THE GAME` and the tap
  instead makes the top screen a little smaller and the touch screen larger
  beside it, so you see both with nothing dimmed; `OVER THE GAME` is the
  first choice. A
  window too narrow for the wings gets `PICTURE IN PICTURE`; a large screen
  such as 2560 x 1600 now keeps them.
- **`STACKED`**: the top screen over the touch screen, like the DS itself.
- **`SIDE BY SIDE`**: the two screens next to each other. In a window taller
  than it is wide they go `STACKED`.
- **`LARGE + SMALL`**: a large top screen with a small touch screen beside it.
- **`WINGS`**: `ONE SCREEN` with the companion beside it. The top screen sits
  in the middle at a whole size, your party fills one wing and the right wing
  the other (`DS WING SIDE` says which side the party is on). The touch
  screen floats in over the game when the game wants it, as in `ONE SCREEN`,
  or when you press R2. A window with no room for wings gets `ONE SCREEN`.
  The facts wing also shows `TIME`, the time of day the game goes by
  (`MORNING`, `DAY`, `NIGHT`, and `EVENING` in Platinum; the game's clock is
  your computer's). In HeartGold and SoulSilver the wings show your party and
  facts too, and once you carry the plant pots, `POT 1` to `POT 4` say what
  grows in each, how far along it is, the time left until its next step (or
  until ripe berries fall) and `DRY` when it needs water.
- **`TOUCH PIECES`**: the top screen in the middle and the touch screen taken
  apart, button by button, into the two wings. In HeartGold, SoulSilver,
  Platinum, Diamond and Pearl the battle's buttons each get a card of their own: FIGHT in one wing and the
  other three in the other; your moves, two to a wing; the bag's pockets; your
  party, three to a wing; with `BACK` or `CANCEL` as a button of its own under
  them. The buttons are drawn as large as both wings allow, so neither wing is
  crowded while the other sits empty. Tap a button as you would on the DS. A
  screen it doesn't know yet (and every other DS game) shows the touch screen
  cut down the middle instead, a half in each wing: a drag can cross from one
  half to the other, and `DS WING SIDE` set to `LEFT` swaps them. The
  companion's panels don't show here, since the wings hold the touch screen. A
  window too narrow for that gets `TOUCH IN WING`.

The right wing works like a GBA game's: the map round you with the place's
name, the next boss with each of its team's levels, the wild kinds of this
area (a shape until you've seen one, a green dot once you've caught it), a tip
for here, then your money, badges, dex, the time of day, the spray's steps and
the plant pots, as many as fit. At its foot, `COMPANION` opens the companion,
`SAVE STATE` saves a state at once, and `CLOSE GAME` opens the quick menu on
`LEAVE GAME` (press A to leave, B to stay). A tap or click anywhere else on
either wing opens the companion too.

The companion's panels in the wings read Platinum (USA), Renegade Platinum,
HeartGold, SoulSilver, Origin HeartGold, HeartFelt Gold, Black, White, Black 2 and White 2; in other DS games
they say so. While they show, the HUD leaves out its party row.

`TOUCH WINDOW` puts the touch screen in a window of its own, for a second
monitor or a handheld with two screens. Turn it on in the game list's
`SETTINGS` (next to `DS LAYOUT`) or in a DS game's companion settings. The first
time, the window opens on your other display if you have one, else beside the
game. Move it and size it as you like: it opens there again next time. The
game's window then shows the top screen alone, or with its wings in `WINGS`.
Click or tap the touch screen in its window, or hold SELECT and use the D-pad
as usual. Close that window to turn `TOUCH WINDOW` off. It is still an
experiment, so tell us how it works on your setup.

### DS resolution

The DS drew its 3D world at 256 by 192 pixels, so on a big screen its edges
look jagged. `DS RESOLUTION`, in a DS game's `SETTINGS` (the gear tab), draws
that 3D at `2x` to `8x` the pixels on your graphics card instead. Press A on
the row to step through the choices; `ORIGINAL`, the DS's own picture, is the
default. `4x` is about as sharp as a 1080p screen shows, and `6x` or `8x`
suit a 4K screen. Text, menus and anything the game draws flat keep their own
pixels.

- It needs OpenGL 3.2, which any graphics card of the last ten years has. On a
  PC without it the row shows `N/A` and the game stays at `ORIGINAL`.
- With `ASPECT` on `EXPAND`, the world past the screen's edges is drawn
  together with the screen in one go, just as sharp. Zoomed far out, it is
  drawn a little less sharp to keep things quick; it is small on screen then
  anyway.
- `SHADER` and `COLORS` work on the DS's own pixels, so the sharper picture is
  shown without them.
- If a game slows down, pick a lower choice.

SELECT and R3 together (C or Tab on a keyboard) swap the two screens: in `ONE SCREEN` you see the
touch screen alone, in `PICTURE IN PICTURE`, `LARGE + SMALL` and
`TOUCH IN WING` the touch screen becomes the large one, in `WINGS` it
floats in over the game, and in `TOUCH PIECES` it shows whole in the middle. `GUIDE / HOME` (Escape) opens the quick menu. To touch the touch
screen, click it with the mouse or tap it with your finger on a touch display,
wherever it shows; a drag works too. With a controller, push the right stick to
move the stylus pointer and press R3 to tap (see "Docked: playing on a TV or
monitor"), or on a keyboard hold Backspace, move the pointer with the arrow keys and press Z to tap. On a keyboard the DS's X and Y are S
and A.

With `ASPECT` on `EXPAND` (the default here), a DS game with a companion
(Platinum, HeartGold, SoulSilver, Black, White and their sequels, and the
games built on them) shows the
world past the top screen's edges, so the whole window between the wings is game. The middle is
the game's own picture, untouched; the rest is the game's own 3D drawn again
around it. A battle's background reaches the edges too. LT and RT zoom out and
back in on the overworld, the same steps as a Game Boy Advance game, and the
view pulls back in for a battle, a menu and (with `AUTO ZOOM IN`) a text box.
With `ASPECT` on `ORIGINAL`, or in a DS game without a companion, LT and RT
make the game larger or smaller against the wings instead.

The DS companion fills the window and wears the same theme and `DARK MODE` as
the Game Boy Advance companion; `UI SIZE` sets how large its text is.

The DS companion has the same tabs as on a handheld: `PARTY` with each
member's summary, `BAG` with its pockets, `DEX` with each entry's page, `MAP`
with `PLACES`, `GUIDE`, and in a battle `BATTLE`, which shows the foe and how
well each of your moves does against it. L and R move between the tabs and the
gear at the end opens `SETTINGS`: your trainer facts, then the DS rows (`SCREEN`,
`DS LAYOUT` and the rest).

It reads Platinum (USA) in full. It goes by the game code inside the file
(`CPUE`, revision 0 or 1), so a trimmed or re-dumped copy works too, and so does
Renegade Platinum, with its own creatures' types, moves, Fairy type, type
chart and machines read from its cart. Renegade Platinum's `GUIDE` has two
pages, read from its cart: `HERE` lists the wild creatures where you stand by
time of day, and `NEXT BOSS` shows the next gym leader or League member with
the hack's own team. `HERE` also lists the items lying or hidden where you
stand, ticked once you have picked them up. HeartGold and SoulSilver (USA) are read in full
too, with the party's icons in the HUD and the wings. So are Black, White,
Black 2 and White 2 (USA / Europe), with their own Town Map, Pokédex pages and
guide; they go by the game code too, so another dump of the same cart works.
Diamond and Pearl (USA) get `MAP` too: their own Town Map from the cart, with
you on it as you walk (indoors, on the door you went in by) and each town in
colour once you've arrived there.
Origin HeartGold gets `PARTY`, `BAG`, `MAP` and `DEX` with its own creatures,
moves, items, types and pictures, read from its cart, and `BATTLE` from its
own battle engine: your creature and the foe, their moves and types, and a
trainer's team. Its `GUIDE` has two pages, read from its cart: `HERE` lists the
wild creatures where you stand by time of day, and `NEXT BOSS` shows the next
gym leader or League member with the hack's own team, the Kanto leaders first
since the hack sends you there first. `HERE` also lists the items lying or
hidden where you stand, ticked once you have picked them up.
HeartFelt Gold gets `PARTY`, `BAG`, `MAP`, `DEX` and `BATTLE`, with its own creatures,
moves, items, types and icons read from its cart. `DEX` lists the whole
National Dex in order, with each creature's picture, stats, size, entry text,
evolutions, level-up moves and the TMs and HMs it fits. Its `GUIDE` has two
pages, read from its cart: `HERE` lists the wild creatures where you stand by
time of day, and `NEXT BOSS` shows the next gym leader or League member with
the hack's own team. `BATTLE` shows your creature and the foe, their moves and types,
and a trainer's team. EXPAND and auto battles work as in HeartGold. The hack is
still being made, so a newer build may read wrongly until the companion catches up.
Blaze Black reads its own types and moves from its cart, and its `GUIDE` too:
`HERE` lists the wild creatures where you stand by season and the items lying
around, `NEXT BOSS` shows the next gym leader, Elite Four member or N with the
hack's own team, `EVOLUTIONS` lists the evolutions that aren't a plain level-up,
and `WHERE IS` tells you where each TM, HM and evolution item lies. Volt White
has no `GUIDE` yet.
For other DS games you get the game alone, and `SETTINGS` tells you
which game and revision it found, and which ones the companion reads.

## Nintendo 3DS games

A build with 3DS games plays a few Nintendo 3DS games on Azahar, in the same
program and the same game list. The games play with both screens in the
layout you pick, with save states and fast forward. X, Y, Omega Ruby, Alpha
Sapphire, X Legacy and Y Legacy, and Rising Ruby and Sinking Sapphire have the companion's `PARTY` and `BAG` too
(see below). The other tabs, the HUD and the field camera come in the next
versions.

The games it plays are the US carts of Pokémon X and Y, Omega Ruby and Alpha
Sapphire (revision 2), Sun and Moon, Ultra Sun and Ultra Moon, X Legacy and
Y Legacy (1.0), Rising Ruby and Sinking Sapphire (2.1, built on Omega Ruby and
Alpha Sapphire 1.4), and Prismatic Moon (built on Ultra Moon 1.2). A US cart holds every language, and the game plays in the one
your save picked. The two Mystery Dungeon games, Gates to Infinity and Super
Mystery Dungeon (US carts), play too, without a companion.

What you need:

- Your own cart dumped as a `.3ds` or `.cci` file, **decrypted**. Ropeaway
  never comes with a game or a console's keys and doesn't use any, so an
  encrypted dump doesn't start: the game list says `Encrypted` beside it.
- The file unzipped, in `DATA\roms` or one of your game folders. A 3DS game is
  played where it is and never unpacked, so a zip of one isn't listed.
- A graphics card with OpenGL 4.3, which any PC from the last ten years has.
  Without it the game draws with the slower software renderer.

Click or tap the touch screen as you would with the stylus. The controls:

| 3DS | Controller | Keyboard |
| --- | --- | --- |
| Circle pad | Left stick | |
| D-pad | D-pad | Arrow keys |
| A, B, X, Y | Face buttons (`BUTTON LAYOUT` applies) | Z, X, S, A |
| L, R | LB, RB | Q, E |
| ZL, ZR | LT, RT | 1, 3 |
| START, SELECT | START, BACK | Enter, Backspace |

Escape or the Guide button closes the companion if it's open. Otherwise press it
twice within two seconds to close the game and go back to the game list (the
first press says so). K, or the `COMPANION` hotkey (`SETTINGS` > `HOTKEYS`),
opens the companion.
`F11` and Alt+Enter still switch to full screen.

### Where the screens go

The 3DS has its own eight layouts, kept in `DATA\n3ds-settings.ini`. Pick one
with `3DS LAYOUT` in the game list's `SETTINGS` (`3DS LAYOUT ON TV` while
docked), which shows each as a small picture of the window, or change it in the
game (below):

| Layout | What you see |
| --- | --- |
| `BOTH SCREENS` | Both screens as large as they fit, the touch screen under the top one, or beside it in a wide window. The first pick. |
| `ONE SCREEN` | The top screen alone. The touch screen comes in over it when you want it. When the window has room beside the top screen (the black bars on a TV), the touch screen also shows there, small and live, level with the game's bottom edge, so the area map, the creature finder or the player search stays in sight. Click it to bring the touch screen in over the game. For a larger one, pick `TOUCH IN WING`. In X, Y, Omega Ruby and Alpha Sapphire, while a battle waits on you, its buttons (`FIGHT`, `BAG`, `RUN`, `POKEMON`, then your moves, the Mega button (Omega Ruby and Alpha Sapphire) and back) line up along the bottom right of the picture, clear of your HP box, so nothing covers the foe. The command menu's buttons keep the places they have on the touch screen, the big `FIGHT` button over the other three, each cut along its own edge with a soft shadow, at the bottom right of the picture. The moves are cut the same way. Click one to press it, or use the buttons as usual. `BAG` and `POKEMON` bring the touch screen in for their pages, and it goes again when the battle menu is back. In X, Y, Omega Ruby and Alpha Sapphire the X menu stands in a column at the right of the picture: `POKEMON`, `POKEDEX`, `BAG`, your trainer card, `SAVE` and `OPTIONS`, with the close button under them. The game's red cursor shows round the option it is on, so the D-pad and A work as usual, or click one. Their pages (your party, the bag, a summary, the Pokedex, the map, your trainer card, the save question, and the full area map in Omega Ruby and Alpha Sapphire) show both screens side by side while they are up, so the bag's description sits beside its list, and the game comes back when you leave them. Press `SWAP SCREENS` during one to see the touch screen alone. In Ultra Sun and Ultra Moon the battle's buttons stand at the bottom right of the picture in the look you pick with `BATTLE BUTTON LOOK` (below): `FIGHT`, `POKEMON`, `BAG` and `RUN`, then your moves with the Z-Power or Mega button beside them, the four targets in a double battle, and yes or no. A gold edge shows where the game's cursor is. Click one to press it. Their X menu, which the game shows on the touch screen only, stands at the right of the picture too: its six options cut out with their names, `L` and `R` for its two pages (a green dot on the one with something new), back and `SAVE`. Move the game's cursor with the D-pad as usual (a gold ring shows where it is), press A to open an option or Y to save, or click one. The touch screen comes in for the page it opens and goes again when you are back in the X menu. Their pages that live on the touch screen alone (your party, the bag, the Pokedex, a summary, the ride list, the save question, the battle's bag and party, and the rest) show the touch screen instead of the top one while they are up, as large as it fits, and the game comes back when you leave them. Press `SWAP SCREENS` during one to see both screens side by side, as large as they fit, so a summary's stats sit beside its moves and the bag's description beside its list; they stay that way until you leave the page. Sun and Moon work the same way as Ultra Sun and Ultra Moon, with `SAVE` among their X menu's six options. The hacks built on these games get the same: X Legacy and Y Legacy as X and Y, Rising Ruby and Sinking Sapphire as Omega Ruby and Alpha Sapphire, Prismatic Moon as Ultra Moon. |
| `PICTURE IN PICTURE` | The top screen, with the touch screen small in its corner. |
| `LARGE + SMALL` | The top screen large, the touch screen small beside it. |
| `STACKED` | The touch screen under the top one, as on the 3DS. |
| `SIDE BY SIDE` | The two screens next to each other, the same height. |
| `TOUCH IN WING` | The top screen in the middle, with a wing on each side. The touch screen sits in the right wing, level with the top screen's bottom; the left wing shows your party, and the right wing your trainer's facts above the touch screen. Tap or click the touch screen there and it grows over the game, as large as fits; tap anywhere outside it, or press B, and it goes back into its wing. Neither of those two taps reaches the game. With `TOUCH GROWS` set to `BESIDE THE GAME` the top screen gets a little smaller and the touch screen grows beside it instead. A window too narrow for the wings gets `PICTURE IN PICTURE`. |
| `WINGS` | `ONE SCREEN` in the middle, your party in the left wing and your trainer's facts in the right. The touch screen comes in over everything when you want it. A window with no room for wings gets `ONE SCREEN`. It shows the same battle strip. |

`BATTLE BUTTON LOOK` (`SETTINGS` > `BY CONSOLE` > `3DS`) picks how the battle
buttons of Sun, Moon, Ultra Sun, Ultra Moon and Prismatic Moon look in
`ONE SCREEN` and `WINGS`. Press it to step through the three:

- `REDRAWN` (the first pick): slanted buttons in the game's colours, with an
  icon and large letters, `FIGHT` the biggest. Your moves are stacked, each with
  its name, type, PP and how well it works, as the game says it.
- `GAME ART`: the game's own buttons cut out along their edges, large, with a
  thick light rim.
- `LOW ROW`: the redrawn buttons in one row along the bottom, and your moves two
  by two, so more of the battle stays in view.

The targets, yes and no, a move's details and the Z-Power or Mega button keep the
game's own art in all three. A new look starts with the next game you open.

In `TOUCH IN WING` and `WINGS` the top screen stays centred: on a 1920 x 1080 or
1920 x 1200 screen both show it four times the 3DS's size (1600 x 960), and the
touch screen in `TOUCH IN WING`'s wing is 160 pixels across, ready to grow with a
tap. `WING ROOM` (`SETTINGS` > `SCREEN`) set to `BALANCED` or `WINGS FIRST`
gives `TOUCH IN WING` wider wings instead: the top screen three times the 3DS's
size and the touch screen 360 pixels across in its wing. `AUTO` takes the larger
top screen whenever it fills four fifths of the height. The party and
facts come from the companion, so they show in the games it reads (X, Y, Omega
Ruby, Alpha Sapphire, Sun, Moon, Ultra Sun, Ultra Moon and their hacks) and are
read again about once a second; in other games the wings stay empty.

To change it, tap R3 (V on a keyboard) for the next layout, or hold SELECT
(Backspace) and press RT or LT (Space or Tab) for the next or the one before.
The `DS LAYOUT` and `DS LAYOUT BACK` hotkeys do the same.

`SWAP SCREENS` (SELECT + R3, or C) trades the two screens' places: in
`ONE SCREEN` you then see the touch screen alone, in `PICTURE IN PICTURE`
and `LARGE + SMALL` the touch screen becomes the large one, in `TOUCH IN WING`
the touch screen moves to the middle and the top screen into the wing, and in
`WINGS` the touch screen comes in over the game. LT (Tab) brings the
touch screen in over the top one, and out again, in `ONE SCREEN` and
`PICTURE IN PICTURE`. Hold LT (Tab) instead for a quick look: the touch
screen stays in while you hold it and goes again when you let go. That suits
the screens X, Y, Omega Ruby and Alpha Sapphire keep on the touch screen
outside a battle, such as the area map, the creature finder or the player
search screen.

R2 fast forwards as it does in every game; give it `USUAL USE` in `HOTKEYS`
to have RT swap the screens instead.

### The controller stylus

Push the right stick and a pointer appears on the touch screen. In a layout
that hides the touch screen, it comes in over the top one while the pointer
shows. Press R3 to touch where it points, and hold R3 to drag. The pointer
fades three seconds after you last move it, and R3 changes the layout again.

When `DOCKED` is on (`SETTINGS` > `SCREEN`), a 3DS game keeps a layout of its
own for the TV, `ONE SCREEN` at first, so the top screen fills the TV and the
touch screen comes in with the pointer.

### Save states and fast forward

A 3DS game has one state slot, in `DATA\states`. Use the `SAVE STATE` and
`LOAD STATE` hotkeys, or F5 and F7 on a keyboard. A state never touches the
game's own save. When the game is reading its files, the state waits a moment
and then saves.

`RESUME GAMES` works for 3DS games too. Leave a 3DS game and its exact moment
is kept. With `ASK`, the next start asks `CONTINUE WHERE YOU LEFT OFF?`:
`CONTINUE` puts you back there, `START FROM SAVE` (or B) plays from your save.
With `INSTANT` you're back without a question. Your save is never changed. If
your save is newer (you played on another device, or swapped a save slot), or
your `AUTOSAVE` is further on, that one comes first instead. `NATIVE 3DS` keeps
no place.

L3 (the `FF TOGGLE` hotkey, K on a keyboard) turns fast forward on and off, at
your `FF SPEED`. `MUTE` silences the game.

### Looks

`SHADER`, `COLORS` and `PRESET` apply to 3DS games too. A game that keeps its
own look (`LOOK: THIS GAME`, set from a DS or GBA game with the same file name)
wears it.

A 3DS game keeps its save where the 3DS itself keeps it on its SD card, inside
`DATA\n3ds\sdmc\Nintendo 3DS\...\title\00040000\<game>\data\00000001\main`:

| Game | `<game>` |
| --- | --- |
| Pokémon X | `00055d00` |
| Pokémon Y | `00055e00` |
| Pokémon Omega Ruby | `0011c400` |
| Pokémon Alpha Sapphire | `0011c500` |
| Pokémon Sun | `00164800` |
| Pokémon Moon | `00175e00` |
| Pokémon Ultra Sun | `001b5000` |
| Pokémon Ultra Moon | `001b5100` |
| X Legacy | `0e4c3100` |
| Y Legacy | `0e4c3200` |
| Rising Ruby | `0ff5c400` |
| Sinking Sapphire | `0ff5c500` |
| Prismatic Moon | `0ff5b100` |
| Gates to Infinity | `000ba800` |
| Super Mystery Dungeon | `00174600` |

To bring a save from your console or another emulator, close the game and put
its `main` file there (make the folders if they aren't there yet). The format
file beside the folder is written for you on the next start, so the game never
mistakes your save for an empty one. Before every start the save is copied to
`DATA\n3ds\backups`, one folder per game; the newest 10 different copies are
kept.

### The companion in 3DS games

In X, Y, Omega Ruby, Alpha Sapphire, X Legacy, Y Legacy, Rising Ruby, Sinking
Sapphire, Sun, Moon, Ultra Sun, Ultra Moon and Prismatic Moon, press `C` or your `COMPANION` hotkey to open the companion over the game. The game waits while
it shows. It has two tabs for now:

- **`PARTY`**: your team with levels and HP. Press A on one for its summary:
  its types, what it's weak to and resists, its stats and its moves.
- **`BAG`**: everything in your bag, pocket by pocket. In Sun and Moon your
  crystals show with the key items.

In Ultra Sun and Ultra Moon the party has no pictures yet, and the settings
tab doesn't show where you are yet.

`L` and `R` switch tabs, and B, Escape or the Guide button closes it. The
names come from your own cart, in the language your save uses, so they read as
they do in your game. The settings tab shows your game, trainer name and where
you are.

The Mystery Dungeon games keep their saves in the same place, but under their
own file names, and Ropeaway doesn't know their format file. To bring one of
their saves over, copy the whole `00000001` folder together with the
`00000001.metadata` file beside it. A save without that file isn't started, so
it's never mistaken for an empty one.

The first start of a game takes a little longer, and the first minutes can
stutter now and then while its pictures are prepared for your graphics card.
That goes away as you play.

## Playing a 3DS game as native code

Ropeaway can play the 3DS Pokemon games X, Y, Omega Ruby, Alpha Sapphire, Sun, Moon, Ultra Sun and Ultra Moon as
native code instead of on its 3DS emulator. Each game is built once from your own decrypted dump into a program
library, and then runs as fast as a PC game, even on a slow computer. This is the same idea FullDex uses for its 3DS
games, but it's built into Ropeaway, so you don't need FullDex. It uses
[Zakuro](https://github.com/fearkov/zakuro) and [3dsrecomp](https://github.com/fearkov/3dsrecomp) by fearkov, which
come with Ropeaway when it's built with them.

To set it up for a game:

1. Select the game and press `X` for its `OPTIONS`, then `PLAYER`.
2. Pick `NATIVE 3DS`. From now on `PLAY` starts this game as native code. Pick `ROPEAWAY` to play it on the emulator
   again.

The first time you press `PLAY`, Ropeaway asks before it builds the game. The build takes 10 to 20 minutes and needs
about 1.5 GB of free space while it runs, which is freed again at the end. A screen shows how far it has got, and
`B` stops it. The build needs a C compiler. If your computer already has `gcc` or `clang`, that one is used. If not,
Ropeaway offers to download Zig (a free compiler, about 90 MB) once from ziglang.org, checks it, and keeps it in
`DATA\native3ds\zig`. If the build fails, its last line is shown, and the whole output is in `DATA\native3ds\build.log`. The built game is kept in
`DATA\native3ds\recompiled`, so it's only built once.

What happens when you press `PLAY` after that:

- Ropeaway backs up your save, then copies it into the native player's save folder (`DATA\native3ds\zakuro`).
- X, Alpha Sapphire and Ultra Moon play inside the Ropeaway window, just like a 3DS game on the emulator: every
  `3DS LAYOUT`, `FULL SCREEN`, the `ONE SCREEN` battle buttons, your controller map, the hotkeys, the pause menu, fast forward and
  states all work. The companion reads your party, your trainer, where you are and your bag from the running game, on
  its own screen and in the wings, as it does on the emulator. Their states are kept apart from the emulator's, since
  one can't load the other's. Their `NATIVE 3DS` row in `PLAYER` says `IN THIS WINDOW`, and carries a green `NEW` for
  a week.
- The other games open in their own window, and Ropeaway waits in the background. The game's own menu is on `Esc`.
  They will move into the Ropeaway window one at a time, as each is checked.
- When you stop the game, Ropeaway takes the save back. If the game saved, your old save is backed up and the new one
  becomes this game's save, so you can switch between `NATIVE 3DS` and `ROPEAWAY` whenever you like. Backups go in
  `DATA\native3ds\backups`, the newest 10 of each.
- If your save changed in Ropeaway meanwhile, or the game's save came back blank, neither is replaced, and the native
  one is kept in the backups.

If something goes wrong, the game's log is in `DATA\native3ds\zakuro.log`. Hacks of these games that keep the game's
code as it is play too.

The game built here is for your PC. To play X on an Android phone or handheld, build it once more for the phone with
the `3dsrecomp.exe` beside `Ropeaway.exe` and copy it over: see
[Playing X as native code](library.md#playing-x-as-native-code).

## Playing a game in FullDex

[FullDex](https://github.com/mamesj/fulldex) by mamesj is a separate free program that plays DS, GBA and six 3DS
games on one wide screen. Its 3DS games (X, Y, Omega Ruby, Alpha Sapphire, Ultra Sun and Ultra Moon) are built into
native code from your dump, so they run at 60 fps. You can start a game in FullDex straight from your Ropeaway game
list. Ropeaway doesn't come with FullDex: download it from FullDex's own releases page and unzip it anywhere.

To set it up for a game:

1. Select the game and press `X` for its `OPTIONS`, then `PLAYER`.
2. Pick `FULLDEX FOLDER` and choose the folder you unzipped FullDex into (it has `Pokemon Fulldex.exe` in it).
3. Pick `FULLDEX`. From now on `PLAY` starts this game in FullDex. Pick `ROPEAWAY` to play it here again.

GBA, Game Boy and Game Boy Color games always play in Ropeaway.

`FULLDEX` only shows for the DS games FullDex plays and their hacks, and for the six 3DS games
above from a decrypted `.3ds` or `.cci` dump. For the 3DS games, use the full FullDex download, which has a `3ds`
folder beside the program.

What happens when you press `PLAY`:

- Ropeaway backs up your save, then copies it into FullDex's `saves` folder under FullDex's own name for that game.
  If FullDex already has a newer save of its own (you played it in FullDex by itself), that one is left in place.
- FullDex starts with the game, and Ropeaway waits in the background. The first time you play a 3DS game, FullDex
  builds it from your dump, which takes 5 to 15 minutes.
- When you quit FullDex, Ropeaway comes back. If FullDex saved, your old save is backed up and FullDex's save becomes
  this game's save. Backups go in `DATA\fulldex\backups`, the newest 10 of each.
- If your save changed in Ropeaway while FullDex was running, neither save is replaced. FullDex's is kept in the
  backups folder so you can choose.

- If FullDex starts a new save of its own under another name, it never replaces yours. It goes in the backups
  folder, and Ropeaway remembers the name so your save goes over under it next time.
- A save that came back blank (nothing written in it) is never copied over yours.

For a hack, Ropeaway works out the name FullDex uses from the file's name. A `.cci` dump is handed to
FullDex as a `.3ds` link in `DATA\fulldex\links`, which takes no extra space when `DATA` is on the same drive as the
dump. On another drive, rename the dump to `.3ds`.

While a game plays in FullDex, you get FullDex's own companion and menus, not Ropeaway's wings, cards or hotkeys.
Some decrypted dumps are missing a flag that FullDex needs, and FullDex sets it by changing one byte in the file.
Ropeaway asks you first when a dump is like that.

## When something goes wrong

Started from a command prompt, the program prints what it's doing there.
Opened with a double click, it writes the same to `DATA\pokedaisy.log`. Look
there first, and include it if you report a problem.

### Setup doctor

`SETTINGS` > `APP` > `SETUP DOCTOR` checks your setup on one page, in the look
you picked. `Overview` says in a line what it found; down the left, a group
with something to look at has a dot beside its name. Each row has one too:
green is all right, amber is worth a look, red is a problem.

- `Games`: your game folders (a drive that isn't plugged in shows up here),
  the games found by console, how many the companion knows, `Play only` games
  it plays without a companion, encrypted 3DS carts, files it can't read and
  games without box art.
- `Saves and folders`: whether the data folder and, with saves beside the
  games, each game folder can be written, and the free space.
- `Controls`, `Screen`, `Consoles` and `App`: your controller (and pads SDL has
  no map for), the graphics and display, what each console needs (no BIOS,
  firmware or keys: they're built in) and whether an update is out.

Pick a row ending in `Fix`, `Add`, `List`, `Fetch` or `Update` to do that: open
`GAME FOLDERS`, list the games, look for the missing box art, get the update.
The line at the bottom says what a row means while it's picked. `L` and `R`
jump a group. `Copy report for Discord` puts the whole check on the clipboard
and saves it as `DATA\setup-report.txt`: file names, folders and SHA-1s only,
your home folder written as `~`, never a game or a save. Paste it when you ask
for help. `Report a bug` opens the page below.

### Report a bug

`SETTINGS` > `APP` > `REPORT A BUG` gets a bug report ready for you. It holds:

- the version, your system, the SDL version and the window size;
- the game you're playing, or the last one you played: its file, size, folder
  and SHA-1;
- what `SETUP DOCTOR` found, with every row that isn't all right;
- the settings you changed from the defaults;
- your last 40 steps in the app since it started: pages opened, rows picked,
  games started and closed, settings changed and messages shown, each with the
  time since the start.

`Copy report` puts it on the clipboard and saves it as `DATA\bug-report.txt`.
`Copy and open a bug page` does the same and opens a new bug on Ropeaway's
GitHub page in your browser: paste the report there, then say what happened and
what you expected. `See the report` shows every line before you send it. Like
the setup report, it has file names, folders and SHA-1s only, your home folder
written as `~`, never a game or a save. The steps are kept in memory only and
start again each time you open Ropeaway, so report a bug before you close it.

### Crash reports

`SETTINGS` > `APP` > `CRASH REPORTS` is off until you turn it on. While it's
on, if Ropeaway ever closes by itself, it writes `DATA\crash.txt` first: the
version and your system, what went wrong and where in the program, the game
that was running (its file name) and your last steps. Nothing is sent. The next
time you open Ropeaway, `Ropeaway closed by itself` offers `Copy and open a bug
page` (the report on the clipboard and a new bug on Ropeaway's GitHub page),
`See the report` and `Not now`. It's offered once; after that the last crash is
kept as `DATA\crash-last.txt`, and `REPORT A BUG` adds it to its report.

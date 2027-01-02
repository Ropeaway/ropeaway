---
title: Your game library
summary: Add games, sort and favorite them, set covers, and use each game's menu for saves, info, cheats and more.
section: start
order: 4
keywords: [systems on home, hide android apps, hide a console, only gba games, show only, which systems, home screen mode, home app, default launcher, android home screen, all apps, app drawer, geforce now, gfn, cloud, cloud games, pinned shortcut, game shortcuts, pc games, my pc, artemis, moonlight, apollo, vibepollo, sunshine, streaming, stream from pc, add pc games, android games, android apps, installed games, play store games, apps on home, steam like, switch, switch games, nintendo switch, peanuts native, nsp, xci, nsz, xcz, nup, fan game, fan games, rpg maker, game.ini, skipped, unzip it, not a us cart, fulldex, play in fulldex, home, shelves, sticker, handheld, night trail, look, save slots, shortcut, home screen, launcher icon, search, find a game, filter, support, donate, donation, tip, patreon, ko-fi, kofi, buy me a coffee, games list, add rom, import, folder, folders, multiple folders, several folders, add folder, zip, 7z, archive, cover, box art, artwork, icon, steamgriddb, rename, delete, hide, favourite, star, sort, grid, list view, frontend, es-de, esde, export to es-de, update es-de, keep it updated, gamelist, es-de covers, es-de names, iisu, cocoon, launcher, filter, tabs, recently played, history, hacks, game boy, gbc, gba, console, platform, built on, base game, fakemon, new creatures, release, beta, demo, play status, clear all, patch, patching, bps, apply patch, base rom, checksum, crc32, rom hack patch, tools, toolbox, rail, bottom bar, where is settings]
---

The library is the first thing you see when you open Ropeaway: every game you've added, in the order you pick. Tap a game to play it.

Each time you open Ropeaway, its logo pops in inside a rope ring that draws itself (red over the top, white round the bottom) for about a second and a half. Tap the screen or press any button to skip it. With Android's animations turned off it shows the finished picture for a moment instead.

The first time you play a big game, like a DS game or one in a `.zip`, Ropeaway reads it through before it starts, which can take a few seconds. The library dims and a little red and white ball rocks in the middle until the game opens; nothing else can be tapped meanwhile.

![The library in list view: GAMES, TOOLS and SETTINGS down the left, the header's sort, search, view, add, refresh and help buttons, a row of coloured quick views (ALL, FAVORITES, RECENT, GB, GBC, GBA, DS, HACKS) and the games under them](shots/library-list.png "The library in list view")

The buttons in the header, from left to right:

| Button | What it does |
| --- | --- |
| Sort | Picks the order of your games (see [Sorting](#sorting-and-favorites)). |
| Search | Finds a game by its name or file name (see [Searching](#searching)). |
| List / grid | Switches between a list (one game per row, with its file path) and a grid of covers. |
| `+` | Adds games: `ADD A ROM FILE`, `ADD A ROMS FOLDER`, `MANAGE ROMS FOLDERS` or `PATCH A ROM` (see [Adding games](#adding-games)). |
| Refresh | Looks through your ROMs folders again and tells you what it found. |
| `?` | Opens this manual. |

The game you have open says `PLAYING`, and a small save icon next to a name means it has a save file.

## Home

With one of Ropeaway's own looks (`STICKER`, `HANDHELD` or `NIGHT TRAIL`, in [Theme](screen.md#theme)) the library opens on `HOME`, the same screen as on Windows. The game you're on fills a large card: its cover, when you last played it, its tags (such as `Romhack`, `Hard` and `Realmon`) and, from the built-in game info that covers every supported game, its region, who made it and a few lines about it. Under that are its three save slots and one row of buttons:

| Button | What it does |
| --- | --- |
| `Play` | Starts the game on the slot that's picked. Tap a slot card to play it, upload a save file into it or move it to another slot. |
| `Edit save` | Opens the save editor. |
| `Box art` | Finds another cover for the game. |
| `Back up` | Copies the save into its backups now. |

Below the card are shelves of covers: `Keep playing` (played this week), `Favorites`, then one shelf a group (a console by default). Tap a cover to show it in the card, tap it again to play, and hold it for the game's menu. Each shelf ends in `Show all`, also on the right of its title: it opens that shelf's games in `Grid` or `List` (whichever you used last), scrolled to its group. The `View` switch under the top bar (`Shelves`, `Grid`, `List`) changes the view, and Ropeaway remembers the one you pick. `Tools` opens the tools (patch a ROM, link play, the save editor, trading saves and fan games). On a phone held upright the card shows the picked slot only, with `Next slot` to move to the next one, and the buttons sit under `Play`.

![HOME in the STICKER look: the card with the game's tags, three save slots and the Play, Edit save, Box art and Back up buttons, over the Keep playing shelf](shots/rope-home.png "HOME in the STICKER look")

### Grid and List

`Grid` shows every game as a cover with its name, its console and its first tag. The quick views (`All`, `Favorites`, `Recent`, each console, `Hacks`) run down the left, or along the top on a phone. Tap a cover to pick it, tap it again to play, and hold it for the game's menu.

`List` puts one game a row, with a small cover, its tags and its console. On a wider screen the game you picked fills a card beside the list, with its save slots and the same `Play`, `Edit save`, `Box art` and `Back up` buttons as `HOME`. The buttons stay along the card's foot; on a short screen the words and slots above them scroll. With the games grouped, the name of the group you're in stays above the list, and the game you picked always scrolls fully into sight. On a phone held upright, tap a game to pick it and tap it again to play.

### Sort and group

Beside the `View` switch are `Sort`, `Group` and `Filter`. `Sort` and `Group` open the `Sort and group` card:

| Row | What it does |
| --- | --- |
| `Sort by` | `Name`, `Recently played`, `Platform` (oldest console first), `Play order` (the play order in use: the built-in one, or one you made in `PLAY ORDERS`), `Difficulty`, `Date added` or `Release` (the year an original came out). |
| `Order` | Either way round, such as `A to Z` or `Z to A`. Games with nothing to sort by always come last. |
| `Group by` | `None`, `Platform`, `Type` (`Original`, `Romhack`, `Fan game`), `Region`, `Status` (the play status you gave each game: `New`, `Up next`, `Playing`, `On hold`, `Done`, `Dropped`), `Built on` (the game a romhack is made from, such as `FireRed` or `Emerald`), `Fakemon`, `Generation` (an original's) or `Phase` (its phase in the play order). |

`Filter` opens its own `Filter` card, a row for each thing you can narrow the list by. Each choice shows how many games it would leave with the rest of your picks, and a row only shows when your games differ in it.

| Row | Its choices |
| --- | --- |
| `Play status` | `New`, `Up next`, `Playing`, `On hold`, `Done`, `Dropped`. |
| `Fakemon` | `No Fakemon` (only the official creatures), `Some Fakemon` (new ones added) or `All Fakemon` (all new). Pick both `Some` and `All` to see every game with new creatures. |
| `Built on` | The game a romhack is made from, the most common first. |
| `Release` | `Complete`, `Beta` or `Demo`. |
| `Console` | `Game Boy` up to `PC fan games`. |
| `Type` | `Original`, `Romhack` or `Fan game`. A copy of an original game stays `Original` when it is a collection's repack (trimmed, or patched to save without the cart's chip) or its file name carries a revision such as `Rev 1` or `v1.1`. |
| `Region` | Where the game is set: `Kanto`, `Hoenn` and so on, or `New regions`. |
| `Difficulty` | `Vanilla`, `Harder` or `Hardcore`. |
| `Companion` | How much the second screen reads: `Full`, `Partly`, `Play only` and so on. |
| `Features` | The game's own tags, such as `QoL`, `New story`, `Open world` or `Nuzlocke-friendly`. |

Picks in one row add up (`Harder` and `Hardcore` shows both), and picks in different rows narrow each other (`Built on: Emerald` and `Fakemon: Some Fakemon` shows only Emerald hacks with new creatures). In `Features` a game needs every tag you pick. `Clear all` at the foot drops every pick, and the `Filter` button says what's on (`Filter: Done`, or `Filter: 3 on`).

In `Grid` and `List` each group has a header with its name and how many games it holds. The header stays at the top while you scroll through its group; tap it to fold the group away, and again to open it. `Shelves`, `Grid` and `List` each keep their own choice.

### The Play order and Originals tabs

Two tabs on Home's category row show your games in a set way, on both apps.

`Play order` holds every game of yours in the play order in use (`Story climb`, or one you made in `PLAY ORDERS`), a shelf a phase. Each phase sits on a band of its own colour, warmer as the order climbs to its finale, with its name, how many of its games are `Done`, and why those games come at that point. Every cover is numbered with its place in the order. The tab opens on the game you're playing in the order (or the first one not done), and the card says where it is (`Game 6 of 29`) and which game comes next. `Order` above the shelves picks another play order, and the tab follows it at once. `Filter` works here as everywhere else.

`Originals` holds the official games. `Look` above the shelves picks one of three ways to see them, kept until you change it:

| Look | What it shows |
| --- | --- |
| `Plain` | Your originals, in your own `Sort` and `Group` choice. |
| `By generation` | A shelf a generation, oldest first, each game tagged with how many of your hacks are built on it (`3 hacks built on it`). |
| `Complete` | `By generation`, plus the main series games you don't have yet, faded and tagged `Not in your folder`, so you can see what's missing. One release of the same games is enough: a pair counts once. |

Picking a `Sort by` or `Group by` choice in `By generation` or `Complete` goes back to `Plain` with that choice.

Games the companion can't read yet still show in the library, tagged `Play only`: you can play them, but the second screen has nothing to show for them. `SUPPORTED ONLY` in `SETTINGS` hides them.

Game names are shown whole, on a second line where they need one, and without a leading "Pokemon" (`Pokemon - Emerald` shows as `Emerald`), or the words a build adds at its end (`Ash Gray Fork Bug Fix` shows as `Ash Gray`; its version is still on its info). Your files keep their names, and `Rename` in a game's menu gives it any name you like.

## Games, tools and settings

Down the left edge of the library are three buttons: `GAMES`, `TOOLS` and `SETTINGS`. On a phone held upright they sit in a bar along the bottom edge instead. They stay on screen whichever one is open, and the page beside them changes.

- `GAMES` is your library, the games and the quick views over them.
- `TOOLS` shows, in the games' place, what Ropeaway can do with your games besides playing them. Tap one to open it. Its header has only the help button, since sorting and adding are for your games.
- `SETTINGS` shows Settings in the same place, under the library's header. Tap `SETTINGS` again on one of its pages to go back to the first one, and `BACK` from there takes you to your games.

| Tool | What it does |
| --- | --- |
| `PATCH A ROM` | Turns a `.bps`, `.ups`, `.ips` or `.xdelta` patch into a game (see [Patch a ROM hack](#patch-a-rom-hack)). |
| `PLAY ORDERS` | Makes your own play order with a few questions and any AI chat, and keeps as many orders as you like (see [Make your own play order](#make-your-own-play-order)). |
| `IMPORT SAVES` | Brings in saves other emulators made (RetroArch, DraStic, Pizza Boy, My Boy and more) for the games in your library (see [Import saves from other emulators](saves.md#import-saves-from-other-emulators)). |
| `LINK PLAY` | Runs two to four GBA games joined as if by a link cable, to trade and battle between them (see [Link play](link-play.md)). |
| `SAVE EDITOR` | Opens a game's save: rearrange the PC, change the bag, money and moves (see [Save editor and save trades](save-trade.md)). |
| `TRADE SAVES` | Trades Pokémon between two of your games' save files (see [Save editor and save trades](save-trade.md)). |
| `COLLECTION` | Lists every Pokémon in all your saves in one place, to find one by name, game or shininess (see [Collection](save-trade.md#collection)). |

A green dot on `TOOLS` means one of them is new. `BACK` on the tools takes you back to your games.

![TOOLS open: a card for each tool, with its icon, its name and a line on what it does](shots/library-tools.png "The tools")

## Make your own play order

`Sort by` > `Play order` puts your games in the order to play them in. Ropeaway comes with one, `Story climb`: it starts with the games closest to the originals and climbs through bigger stories, better looks and harder fights, with the biggest custom regions saved for last. `TOOLS` > `PLAY ORDERS` lets you make your own and pick which one the library follows.

1. Pick `MAKE A PLAY ORDER`. Ropeaway asks a few questions, one at a time: do you want the best games first or saved for last, how you feel about new, made-up creatures, whether you play in phases, how hard, how long, whether to finish one region before the next, and more. Each question shows the built-in order's answer, and `NO PREFERENCE` skips it. `B` goes back a question. At the end you can type anything else you want it to know.
2. Ropeaway writes a prompt with your answers and a line about every game in your library. `COPY THE PROMPT` (or `SEND IT TO AN AI APP` on a phone, or `SAVE IT AS A FILE` on Windows) and paste it into any AI chat you like.
3. Copy the chat's whole answer and pick `PASTE THE ANSWER`, or save it as a `.txt` file and pick `OPEN THE ANSWER FILE`. You don't need to tidy it: Ropeaway finds the play order in the answer, and lists any game it named that isn't in your library as `NOT IN YOUR GAMES`, so you know what to get.
4. Give it a name, then `USE IT NOW` or `SEE IT FIRST`.

If you have your own Claude key, `CLAUDE KEY` lets you set it once and `ASK CLAUDE NOW` builds the order straight away, without copying anything. The key stays on your device, and the answer is a play order like any other.

Each order you keep is listed under `YOUR PLAY ORDERS`. Pick one to:

| Choice | What it does |
| --- | --- |
| `USE THIS ORDER` | The library's `Play order` sort follows it. |
| `SEE THE ORDER` | Shows it phase by phase, with why each game sits where it does, and the games it left out. |
| `REPLACE WITH THE CLIPBOARD`, `REPLACE WITH A FILE` | Puts a new answer in its place, keeping its name. |
| `RENAME`, `MAKE A COPY`, `DELETE` | What they say. Deleting the order in use goes back to `Story climb`. |

`Story climb` itself can't be changed, but `SAVE A COPY TO CHANGE` gives you one that can. An order is a plain text file, so you can share it with a friend and they can open it with `OPEN A FILE`.

## Quick views

The row of coloured buttons under the header narrows the library down to one kind of game. Tap one to see only those games; the open one is filled with its colour. The number on each says how many games it holds.

| View | What it shows |
| --- | --- |
| `ALL` | Every game. |
| `PLAY ORDER` | The games in the play order in use, a shelf a phase (see [The Play order and Originals tabs](#the-play-order-and-originals-tabs)). |
| `FAVORITES` | The games you starred (see [Sorting and favorites](#sorting-and-favorites)). |
| `RECENT` | Every game you've played, the one you played last first, whatever the sort order. |
| `GB` | Game Boy games, like Red, Blue and Yellow. |
| `GBC` | Game Boy Color games, like Crystal, and the ones that also play on a Game Boy, like Gold and Silver. |
| `GBA` | Game Boy Advance games. |
| `DS` | Nintendo DS games. |
| `3DS` | Nintendo 3DS games, a beta (see [3DS games on Android](n3ds-android.md)). |
| `HACKS` | ROM hacks. |
| `FAN GAMES` | RPG Maker fan games found in your ROMs folders (see [Fan games and 3DS carts in your folders](#fan-games-and-3ds-carts-in-your-folders)). |
| `ORIGINALS` | The official games, in one of three looks (see [The Play order and Originals tabs](#the-play-order-and-originals-tabs)). |

`PLAY ORDER` and `ORIGINALS`, like the console views, only show while your library has such a game. The console views and `HACKS` use the same colours as the covers of games without art (see [Cover art](#cover-art)), and each one only shows while your library has such a game. A hack is in `HACKS` and in its console's view too, so a FireRed hack shows under `GBA` as well.

![The GBC quick view open: its button filled in yellow stripes, and only the Game Boy Color games listed](shots/library-views.png "A quick view")

The library remembers the view you picked, also after you close the app. A view that has nothing yet tells you how to fill it.

## Adding games

There are three ways to get games into the library. Use whichever suits you; they mix fine. A ROM hack that comes as a patch is made into a game with [Patch a ROM hack](#patch-a-rom-hack).

### Link your ROMs folders

The easiest way if you already keep your games in folders. Link them in first-time setup, with `+` > `ADD A ROMS FOLDER` in the library, or in Settings > `FOLDERS` > `ROMS FOLDERS` with `ADD FOLDER`.

- You can link as many folders as you like. Linking just the ones with your games (say `ROMs/gba`, `ROMs/gbc` and `ROMs/nds`) is quicker to look through than one big folder that holds every system's games.
- Every supported game in them shows up in the library, and so do the fan games and 3DS carts in them (see [Fan games and 3DS carts in your folders](#fan-games-and-3ds-carts-in-your-folders)).
- Games are played right where they are. Nothing is copied, so they take no extra space.
- The folders are checked for new games every time you come back to the library. `RESCAN` (in `ROMS FOLDERS`) or the refresh button checks them now.
- `+` > `MANAGE ROMS FOLDERS` opens the list of linked folders, with how many games each one has. `REMOVE` takes a folder's games out of the library. Your files stay where they are.
- A folder inside one you already linked is already covered, so it isn't added twice. Link a folder that holds ones you linked before, and it takes their place.

Games in a linked folder are your own files, so the library never deletes them. Their menu has `HIDE` instead of `DELETE`.

### Fan games and 3DS carts in your folders

The library looks for two more kinds of game in your linked folders. Their cards
carry a `New` tag for the first week.

- **Fan games.** An RPG Maker fan game for PC, in a folder of its own up to two
  folders down (a `Game.ini`, or its `Data` folder or `.rgssad`, as `TOOLS` >
  `FAN GAMES` > `Play from a folder` finds them), gets a tile tagged `Fan game`
  and its own `FAN GAMES` quick view. Its name comes from its `Game.ini`, and
  its title screen or icon is its cover until you set one. Tap it to play it
  where it is on the fan-game player (see [PC fan games](pc-fan-games.md#on-android-beta)).
  Nothing in its folder is copied or changed. The first time, the app may ask
  for All files access. Its menu has `FAVORITE`, `RENAME`, `SET COVER` and
  `HIDE`.
- **3DS carts that can't play here.** A `.3ds` or `.cci` that isn't a game
  Ropeaway plays, needs Android 10, needs the 3DS player, or sits inside a zip
  still gets a tile, tagged with why (`Europe cart`, `Needs Android 10`,
  `No 3DS player`, `Unzip it`, and so on). Tap it and one sentence explains.
  See [Carts that don't play here](n3ds-android.md#carts-that-dont-play-here).

After an update, the library checks your 3DS carts and zips again once, so a
cart an older version passed over shows up without you doing anything.

### Import with +

Tap `+` in the header, pick `ADD A ROM FILE` and pick a game file. Ropeaway copies it into its own games folder and adds it to the library. If the file is zipped, it's unpacked as it's imported.

If the companion can't read the game, you're told it's `NOT SUPPORTED` and asked whether to add it anyway: the game still plays, only the companion won't show its party, map, items or battles.

### Copy files into the app's folder

Games copied straight into `Android/data/com.ropeaway.app/files/roms/` on the device (with a file manager or from a computer) show up too. Tap refresh in the library after copying.

### Patch a ROM hack

Most ROM hacks come as a patch: a file that turns a game you already have into the hack. Newer hacks use `.bps`, older ones `.ips` and some `.ups`, and DS hacks mostly `.xdelta`. Ropeaway applies all four for you.

1. Tap `+` and pick `PATCH A ROM` (it's also under `TOOLS`), then pick the patch file. Picking a patch with `ADD A ROM FILE`, or opening one with Ropeaway from a file manager, does the same.
2. Ropeaway reads the patch and looks through your library for the game it was made for. A `.bps` or `.ups` patch names that game by its checksum (CRC32, a fingerprint of every byte), so it finds the right file whatever it's called, zipped ones too. You don't pick it yourself. An `.ips` or `.xdelta` patch names no game, so you pick it: see [IPS patches](#ips-patches) and [xdelta patches](#xdelta-patches) below.
3. When it's found, you see the patch, the game it goes on and where the patched game will be saved. Tap `APPLY PATCH` and a bar shows how far along it is.
4. When it's done, you're told where the new game is. If the companion can read it, it's in your library right away and `PLAY` starts it.

Your original game is never changed: the patched game is a new file, named after the patch (`My Hack.bps` or `My Hack.ips` makes `My Hack.gba`). It goes with your other games of its kind: a linked folder called `gba`, `gb`, `gbc` or `nds`, else the folder the original game is in, else Ropeaway's own games folder. If a file with that name is already there, the new one gets a number (`My Hack (2).gba`); the same patched game made before is just kept.

If you see `BASE ROM NOT FOUND`, none of your games has the checksum the patch wants. The message says which game it is when Ropeaway knows it (an exact version, such as the first or second release of FireRed). Add that game to your library or a ROMs folder, then try again. Most hacks want a clean, unmodified US FireRed or Emerald: a game that was already patched, or another language or version, has a different checksum.

On Windows and Linux, pick `SETTINGS` > `LIBRARY` > `PATCH A ROM` in the game list and find the `.bps`, `.ups`, `.ips` or `.xdelta` file, or drop it on the game list's window. It looks through your game folders for the game the patch is for (for an `.ips` or `.xdelta`, `PICK ITS GAME` lists the games it fits, as below), shows you the patch, the game and where the new game goes, and `APPLY PATCH` makes it. The new game is picked in your list when it's done. Every patched game goes in the list, and its tag says how much the companion can do with it.

If the companion doesn't support the patched game, you're told so and it stays out of the library, but the file is still saved. `ASK FOR SUPPORT` asks for the game to be added. If it was saved in Ropeaway's own games folder, Settings > `HIDDEN GAMES` can still show it in the library.

### Its name, box art and newer versions

The details step shows `NAME`: what the new game file will be called. Ropeaway fills it in the way your other games are named, `Pokemon - <title>`, with no version, date or region in it. The title is the one Ropeaway knows for that hack when the patch's name (or its own notes, or the file name an `.xdelta` keeps) matches a game it has info for, and otherwise the patch's file name, tidied the way the game list tidies names. Pick `NAME` (on Android, tap its box) to type your own. If a game of that name is already there, the new one gets " 2" after its name. When the patch's name says which version it is (`v1.2`, `1.2.0`, `Beta 3`), `VERSION` shows it.

Once it's made, the new game's box art is looked for straight away if `BOX ART DOWNLOAD` is on, and a GBA hack with no art anywhere gets a cover made from its own game, as other hacks do. Nothing already in your art folders is replaced.

Ropeaway remembers which patch made each game, its version and which game it went on (in `patched.ini`, in its data folder on Windows and Linux and in the app's own files on Android). When the game info Ropeaway has (built in, or from a data pack) knows a newer version of that hack, its card on the game list (`HOME` on both apps) says `NEW VERSION` and the number. Ropeaway never downloads hacks or points you to them: get the new patch from the hack's own page, and patch a clean copy of the base game again.

### Which version you have, and newer ones

Ropeaway knows which version of a game you have even when its file name doesn't say. It recognises the file itself: each release of a hack has its own fingerprint, and Ropeaway keeps a list of the releases it knows. For a fan game it looks at the game's own files (and a `version.txt`, when the game has one). The version shows on the game's card on `HOME` and under `VERSION` in its options.

When the game info Ropeaway has (built in, or from a data pack) knows a newer release than the one you have, the card says `NEW VERSION` and the number, and a short notice names the games with one when the list loads. A release Ropeaway doesn't know yet shows no version and never a `NEW VERSION`. As above, Ropeaway never downloads anything: update the game from its own page. Your save stays beside it.

### IPS patches

An `.ips` patch only says which bytes to change, not which game it's for. So instead of looking for the game, Ropeaway lists your games the patch fits under `PICK ITS GAME`: games big enough for where the patch writes, and not so small that it would have to grow them more than twice over. When a game in the list is a clean copy Ropeaway knows (a US FireRed, Emerald and the like), its name shows beside it and it comes first. Pick the one the hack's page says to use.

The details step then shows `CHECK`: the known game's name when its checksum matched, or `Can't be checked: IPS names no game` when it didn't. Ropeaway can't tell whether an `.ips` went on the right game, so if the patched game doesn't start or looks wrong, patch a clean copy of the game the hack asks for. `NO GAME FITS` means none of your games is a size the patch can go on.

IPS32 patches (for games past 16 MB) work the same way.

### xdelta patches

DS hacks, and some GBA ones, come as `.xdelta` (also called VCDIFF). Like an `.ips`, it doesn't say which game it's for by checksum, so `PICK ITS GAME` lists your games big enough for it. Most xdelta patches keep the name of the file they were made from: the list says so ("This xdelta patch was made from ..."), and the details step shows it as `MADE FROM`, with the file it makes as `MAKES`. Pick the game with that name, or the one the hack's page asks for.

The patch carries a checksum for each part of the game it makes, so a wrong pick is still caught: `CHECK` says `Each part has a checksum`, and if one doesn't match, patching stops with "The checksums don't match: your game is likely another version of it". That usually means another region or revision: find the exact version the hack names. A patch made without checksums shows `Can't be checked: no checksums`.

A DS game can be hundreds of megabytes, so Ropeaway reads your game and writes the new one a piece at a time, and a bar shows how far along it is. Press `B` on Windows and Linux, or tap `CANCEL` on Android, to stop: nothing is saved, and your game is untouched either way.

Many xdelta patches are compressed a second time inside: xdelta3 does it by default with LZMA, and some patches use its DJW instead. Ropeaway unpacks both as it patches, so these work like any other xdelta patch and you don't need to do anything first. Only a patch packed a rarer way (xdelta3's FGK, or its own code table) is refused, with "This patch is compressed in a way Ropeaway can't read yet", before anything is written. If the hack offers another download, such as a `.bps`, use that one.

### File types

- `.gba` files, and Game Boy / Game Boy Color `.gb` and `.gbc`.
- Nintendo 3DS carts, `.3ds` or `.cci`, decrypted, a beta (see [3DS games on Android](n3ds-android.md)). They are never zipped: a zipped one is listed with `Unzip it`.
- RPG Maker fan games, each in its own folder, in a linked folder (see [Fan games and 3DS carts in your folders](#fan-games-and-3ds-carts-in-your-folders)).
- Zipped games, `.zip` or `.7z`. In your ROMs folder they stay zipped: Ropeaway reads the game out of the archive when you play it. A zipped game's save is named after the game inside the archive, the way RetroArch does it.

## Game names

Ropeaway recognizes the games it supports and shows their proper names ("Pokémon FireRed", "Pokémon Unbound") whatever the file is called. Other games show their file name, tidied up: dump tags like `(USA, Europe)` and numbering are dropped.

To call a game something else, use `RENAME` in its menu. It only changes what the library shows; the file keeps its name, so its save is still found.

Prefer your own file names? Set `GAME NAMES` to `FILE NAME` in Settings, in the `LIBRARY` group.

## Searching

Tap the search button in the header and start typing. The games behind the window follow what you type, by the name the library shows or by the file name. Case and accents don't matter, and the words can come in any order, so `red fire` finds FireRed.

Tap `DONE` to go through what's left, and the search stays on top of the list. Tap `CLEAR` there or press BACK to see all your games again.

## Sorting and favorites

Tap the sort button and pick under `SORT BY`:

- `NAME`: A to Z.
- `LAST PLAYED`: the game you played most recently first. Games launched from a frontend count too.
- `DATE ADDED`: the newest arrivals first.

Favorites always come first, whatever the order. To make a game a favorite, open its menu and tap `FAVORITE` at the top; it gets a gold star next to its name. `UNFAVORITE` takes it off.

A game that appeared in the last 24 hours wears a green `NEW` tag. Games that were already in your library when you set Ropeaway up (or when you linked a folder) don't get one, so the tag only marks real arrivals.

## Play status

Each game has a play status: `NEW`, `UP NEXT`, `PLAYING`, `ON HOLD`, `DONE` or `DROPPED`. Every game starts as `NEW`. Pick `STATUS` in the game's menu to change it. Home's cards show every status but `NEW` as a tag.

Two changes happen by themselves:

- A game that is `NEW`, `UP NEXT` or `ON HOLD` becomes `PLAYING` after an hour of real play since its status was set, with at least 3 Pokémon caught where the companion reads the Pokédex. Only time with a button pressed in the last two minutes counts, so a game left idle on its title or menu stops counting.
- A game becomes `DONE` when you enter the Hall of Fame while playing it, unless you set it to `DROPPED`.

`DONE` and `DROPPED` never change by themselves. Picking a status yourself starts its hour again.

The status is kept in a small file, `ropeaway-status.txt`, in the folder that holds the game (for a fan game, the folder that holds its folder). When that folder is synced between devices, for example with Syncthing, the status follows the game to every device that opens it, Windows, Linux and Android alike. If two devices change it at once, the newest change wins. Ropeaway also keeps a copy in its own data, so a folder you can't write to still works on that device.

## The game menu

Long-press a game, in the list or the grid, to open its menu. In list view, the three dots at the end of a row open it too. With a controller, press **X** on a game. The menu is a list in your look: move with the D-pad, press A to pick an entry and B to close it. When it closes, the outline is back on the game you were on. Every window it opens wears your look too: the game's info, Patch a ROM, the update and What's new windows, and the first-time notes on EXPAND and battle styles. This is the same on Windows, where the game's menu and Patch a ROM (dropping a patch on the window) open in your look as well.

![A game's menu open over the library: UNFAVORITE, INFO, RENAME, REPLACE COVER, SET COVER, IMPORT SAVE, RESTORE BACKUP, SAVE FOLDER, CHEATS, HIDE and DELETE](shots/library-menu.png "A game's menu")

| Entry | What it does |
| --- | --- |
| `FAVORITE` / `UNFAVORITE` | Pins the game to the top of the library with a gold star, or takes it off. |
| `STATUS` | Where you are with the game: `NEW`, `UP NEXT`, `PLAYING`, `ON HOLD`, `DONE` or `DROPPED` (see [Play status](#play-status)). |
| `INFO` | Everything about the game, its save and its save states (see [Game info](#game-info)). |
| `RENAME` | Changes the name the library shows. |
| `REPLACE COVER` | Opens the cover picker (see [Cover art](#cover-art)). |
| `SET COVER` | Uses an image from your device as the cover. |
| `RESET COVER` | Goes back to the automatic cover. Only shows after you picked one yourself. |
| `LINK PLAY` | Runs this GBA game with up to three others, joined as if by a link cable. See [Link play](link-play.md). |
| `SAVE EDITOR` | Opens the game's save: rearrange the PC, change the bag and moves, or trade with another game's save. See [Save editor and save trades](save-trade.md). |
| `IMPORT SAVE` | Brings in this game's save from another emulator, or any save file you pick. Your current save is kept as a dated copy. |
| `RESTORE BACKUP` | Brings back one of the automatic save backups. |
| `SAVE FOLDER` | Gives this game its own save folder, such as another emulator's. |
| `DEFAULT SAVE FOLDER` | Goes back to the usual save folders. Only shows after you set a `SAVE FOLDER`. |
| `PLAY IN FULLDEX` / `PLAY IN ROPEAWAY` | DS and 3DS games FullDex knows: a tap on the game opens your own FullDex app instead of playing here, or puts it back here. See [Playing in FullDex](#playing-in-fulldex). |
| `FULLDEX SAVES FOLDER` | Tells Ropeaway where FullDex keeps its saves, so your save goes over and comes back. Only shows for DS games, after `PLAY IN FULLDEX`. |
| `PLAYER: NATIVE 3DS` | 3DS X only, in an app built with NATIVE 3DS: picks the game you built on a PC, so a tap on X plays it as native code. See [Playing X as native code](#playing-x-as-native-code). A 3DS game's menu only has `FAVORITE`, `RENAME`, `SET COVER`, this and `HIDE`. |
| `CHEATS` | Opens the game's cheat codes in Settings. See [Cheats](cheats.md). |
| `ADD TO HOME` | Puts a shortcut to the game on your device's home screen. A tap on it starts the game straight away. |
| `HIDE` | Takes the game off the library without touching any files. |
| `DELETE` | Deletes the game file. Saves and save states are kept. Only for imported games, never your linked folder's. |

`IMPORT SAVE`, `RESTORE BACKUP` and `SAVE FOLDER` are explained in [Saves, backups and save states](saves.md#import-saves-from-other-emulators).

With the device held upright, or if the menu doesn't fit the screen's height, it spreads over two columns.

## Pick which systems show

If you only want some of your games on Home, open Settings > `LIBRARY` > `SYSTEMS ON HOME`. Each system has its own switch:

- `CONSOLES`: Game Boy, Game Boy Color, Game Boy Advance, DS, 3DS, Nintendo Switch and fan games.
- `APPS AND STREAMING`, on Android only: your Android games, the games on your PC and your GeForce NOW games.

Turn off all three under `APPS AND STREAMING` to keep Home to your console games. A system you turn off leaves Home completely: its games, its tab, and its results in search. Your files, saves, covers and play time stay as they are, and `SHOW ALL` brings everything back. To narrow Home for a moment instead, use `Filter`.

On Windows and Linux the page has the consoles Ropeaway plays there and PC fan games. Each app keeps its own choice.

## Android games on Home

On Android, the games installed on your device show on Home beside your ROMs, each with its own cover and an `ANDROID` tab. Ropeaway lists the apps that Android marks as games, and adds new ones and takes away removed ones each time you open it. Nothing is read over the internet for this, so Home opens as fast as before.

Tap one to play. It opens in its own app, and when you leave it you're back in Ropeaway. The time you spend in it counts toward the game's `PLAY STATUS`. Its menu has `FAVORITE`, `STATUS`, `RENAME`, `SET COVER` and `HIDE`, like your other games. To leave them off Home, turn off Settings > `LIBRARY` > `ANDROID GAMES`.

## Games on your PC, streamed with Artemis

On Android, the games on your PC can be tiles on Home too, with a `MY PC` tab. Pressing `PLAY` on one hands it to [Artemis](https://github.com/ClassicOldSong/moonlight-android), which wakes your PC and streams that game. When you leave it you're back in Ropeaway, and the time counts toward its `PLAY STATUS`.

What you need:

- Artemis installed on this device, with your PC added and opened in it at least once.
- Apollo, Vibepollo or Sunshine on your PC, with each game added there as its own app.

To add them, open `TOOLS` > `ADD PC GAMES`. Type your PC's name as Artemis shows it, then the games, one a line, named exactly as your PC's app list names them. `SAVE` makes a tile for each, and a game you take off the list loses its tile. Open the list again any time to change it. Each tile starts with a plain card: use `Box art` on its card to pick a cover.

## Ropeaway as your home screen

On Android, Ropeaway can be your home screen, so pressing the home button brings you to your games. Turn on Settings > `LIBRARY` > `HOME SCREEN MODE`, and Android's page for picking a home app opens: pick Ropeaway there. A game you start from it gets its own place in Recents, so the home button always comes back to Home.

While Ropeaway is your home screen, a game shortcut that another app makes lands on Home as a tile. That's how you get your GeForce NOW games one by one: a shortcut maker app for GeForce NOW (or the GeForce NOW app itself) offers to add a game to your home screen, and you press `Add`. Those games get a `CLOUD` tab. Shortcuts from Artemis join `MY PC`, and the rest join `ANDROID`. Pressing `PLAY` opens the game in its app, and the time counts toward its `PLAY STATUS`.

To reach your other apps, open `TOOLS` > `ALL APPS`. Its first row, `ANDROID SETTINGS`, is always there, so you can switch back to another home screen from Android's settings at any time. Turning `HOME SCREEN MODE` off does it too.

## Switch games

On Android, Switch games show on Home like your other games, with a `SWITCH` tab. Ropeaway plays them with a free add-on that turns your own Switch dump into a game that runs natively on your device. The add-on is a light version of [Peanuts Native](https://github.com/igawa6/peanuts-native). It never includes or downloads keys, firmware or games.

What you need:

- An Android 13 device with a Snapdragon GPU. 12 GB of memory is best.
- Your own `prod.keys` and firmware, added in the add-on once.
- The game in one of your linked folders, as `.nsp`, `.xci`, `.nsz`, `.xcz` or `.nup`. Ropeaway knows it by the title id in its file name, or else by its name. Updates and DLC files are left off Home: the add-on finds them beside the game.
- The exact update the game's card asks for.

The first time you tap a Switch game, Ropeaway offers the add-on. Pick `INSTALL`, and Android asks once to install it. It adds no icon. The add-on then asks for access to your files, your keys and your firmware. It already knows the folder the game is in.

After that, tap the game. A game that isn't built yet opens on its own page, where you build it once (5 to 40 minutes). A built game starts at once, and when you stop it you're back in Ropeaway.

If you already have Peanuts Native, your games keep opening there until you install the add-on: `GET SWITCH ADD-ON` in a Switch game's menu. Without the add-on, a game you haven't built yet has to be built in Peanuts Native first.

On a device with two screens, seven of these games also have a companion for the second one: its pages show your party, map and more while you play. You don't download it yourself. The add-on puts it in as the last step of the build and keeps it up to date. The game's card in Ropeaway says whether it has one. If you built the game without it, open the game's page in the add-on and tap `Install` under `Companion`.

Your saves, mods and cheats for these games stay in the app that plays them. Time spent there counts toward the game's `PLAY STATUS` when you come back.

## Playing in FullDex

[FullDex](https://github.com/mamesj/fulldex) is a separate free app that plays some DS and 3DS games its own way. The menus of those games offer `PLAY IN FULLDEX`. After that, a tap on a DS game opens it in FullDex. GBA, Game Boy and Game Boy Color games always play in Ropeaway. `PLAY IN ROPEAWAY` in the same menu puts it back. Ropeaway never includes FullDex: if it isn't installed, its download page opens.

To take your save along:

1. In FullDex, open Settings, then Saves Folder, and pick a folder in your device's storage.
2. In Ropeaway, open the game's menu, tap `FULLDEX SAVES FOLDER` and pick the same folder.

Before FullDex starts, your save is copied into that folder under FullDex's name for the game. When you come back from FullDex, the save it wrote comes back into the game. Both saves are backed up first, every time. Nothing is copied when:

- FullDex's save is newer than yours. It's kept, and you're told.
- Both saves changed while FullDex was open. Neither is written, and FullDex's is kept in the backups.
- The file FullDex left is empty.

3DS games work differently, because FullDex only starts them from its own list. This covers X, Y, Omega Ruby, Alpha Sapphire, Ultra Sun and Ultra Moon:

1. Put your `.3ds` file in FullDex's ROMs folder. If yours ends in `.cci`, put a copy ending in `.3ds` there.
2. Tap the game in Ropeaway. FullDex opens.
3. Pick the game in FullDex's 3DS Beta tab.

A 3DS game's save in FullDex stays in FullDex. Ropeaway doesn't copy it over or back, so the two saves are separate.

## Playing X as native code

The app can play the 3DS game X as native code, the way the Windows program's `PLAYER: NATIVE 3DS` does. Your own
decrypted dump of X is built once, on a PC, into a library for your phone, and then runs on
[Zakuro](https://github.com/fearkov/zakuro) by fearkov inside the app. This is new and hasn't been tried on a phone
yet, and it's only in an app built with NATIVE 3DS. In an app that also plays
[3DS games on Azahar](n3ds-android.md), X plays on Azahar until you pick its built game. In builds with neither, 3DS
games don't show up at all.

Your phone has no C compiler, so the build happens on a PC with Windows:

1. Install the Android NDK on the PC (Android Studio's SDK Manager has it, under SDK Tools).
2. Open a command prompt in the folder of the Ropeaway Windows program of the same version as the app. It comes
   with `3dsrecomp.exe`, the builder.
3. Tell it to build for a phone, with the NDK's compiler. First type
   `set CC=C:\Android\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin\clang.exe --target=aarch64-linux-android26 -fPIC -fvisibility=hidden`
   with your own NDK folder in place of `C:\Android\ndk\28.2.13676358` (a folder with no spaces in its path), then
   `3dsrecomp.exe build "Pokemon - X.cci" built` with your dump's own name.

   This takes about 10 minutes and about 1.5 GB of free space. It leaves `0004000000055D00.dll` in the `built`
   folder. The name says `.dll`, but it's the phone's library, about 240 MB.
4. Copy that file to your phone, anywhere you like.

Then on the phone:

1. Put your X dump (`.3ds` or `.cci`) in one of your linked ROMs folders (see [Adding games](#adding-games)). It shows
   up in the library as a Play only game.
2. Open X's menu, tap `PLAYER: NATIVE 3DS` and pick the file you copied. The app keeps its own copy, so you can delete
   the one you copied. A file built for a PC is turned down.
3. Tap X to play.

The top screen is on the game's screen. On a handheld with two screens the touch screen is on the bottom one, and on a
phone with one screen it's under the top screen. Touch it with your finger. The buttons follow `GAME BUTTONS`' DS map
in Settings, the left stick is the circle pad, `L2` and `R2` are `ZL` and `ZR`, and `BACK` ends the game.

Your save goes over and comes back the same way as on Windows. Before the game starts, your save (in your usual saves
folder, as `Pokemon - X.sav`, the same bytes as an emulator's `main` save file) is backed up and copied into
Zakuro's own folder. When you leave the game and it saved, your old save is backed up and the new one becomes X's
save. If your save changed meanwhile, or the game's save came back blank, neither is replaced and the native one is
kept in the backups. The backups are kept in the app's own files, the newest 10 of each.

Not here yet: the companion, save states, fast forward, the `3DS LAYOUT` choices and the other 3DS games. If the game
won't start, its log is in the app's files (`native3ds/zakuro.log`).

## Hidden games

`HIDE` is for games you want out of the way, like a hack you've finished or a duplicate. The game disappears from the library, but its name, cover and saves are all kept.

To bring one back, open Settings > `HIDDEN GAMES` and tap the game (`SHOW`), or tap `SHOW ALL`.

## Cover art

Covers come from two free services, and you need your own free key for each one you want to use. Add them in first-time setup or in Settings > `COVER ART`:

- `RetroAchievements WEB API KEY`: square box art for every game that has an achievement set. This is tried first.
- `SteamGridDB API KEY`: icons for FireRed, Emerald and the supported hacks, used where RetroAchievements has no art.

Tap `GET KEY` next to either one to open the page where your key is, copy it, paste it in the box and tap `SAVE`. Ropeaway fetches a cover for each game once and keeps it on the device. `REPLACE ALL` fetches fresh covers for every game, replacing the ones you have (including ones you picked yourself). `CLEAR` removes the keys.

Your own box art counts too: put a picture in a `boxart` folder beside your games, named the same as the game file (`Pokemon - Emerald.gba` gets `boxart/Pokemon - Emerald.png`; `.jpg` and `.webp` work too), the same folder the Windows app uses. Names are matched as on Windows: case, the é and a leading `Pokemon` word don't matter, so `Pokémon Emerald.png` works too, and so does the name the library shows for the game. Numbered extras such as `Pokemon - Emerald 1.png` are left alone. Your picture comes first: it takes the place of any cover found online, and the library picks it up each time it opens, with no need to press Refresh. A game you added to the app itself (not from a linked folder) finds its picture in the `boxart` folders of your linked folders. Change the main picture in the folder and the cover follows. A cover you picked yourself stays.

Covers are tall in every view (shelves, grid, list and the game's own card), the shape of SteamGridDB's 600 x 900 art, so a full tall cover shows whole and is never cut. A square box or a wide picture is shown whole too, on the game's colour. A picture you pick yourself is kept as it is, not cut to a shape.

A game with no cover shows what kind of game it is instead, in pixel letters on its own colour: `GB` (grey) for a Game Boy game, `GBC` (yellow) for a Game Boy Color only one, `GBA` (purple) for a Game Boy Advance game, `NDS` (teal) for a DS game, or `HACK` (red) for a ROM hack.

### Pick another cover

Don't like the cover a game got? Open its menu and tap `REPLACE COVER`. The picker shows every icon it found for the game; tap one to use it. If the game isn't found under its name, type another name in the search box and tap `SEARCH`. You need a key saved for the picker to find anything.

![The REPLACE COVER picker: a search box above a grid of cover icons, each with its uploader's name](shots/library-cover-picker.png "Picking a cover")

To use your own image instead, tap `SET COVER` in the menu and pick a picture from your device.

## The dual-screen launcher

On a device with two screens, the library is made for buttons. It's the same library: `GAMES`, `TOOLS` and `SETTINGS` down the left (see [Games, tools and settings](#games-tools-and-settings)), the [quick views](#quick-views) at the top, then the open view's games as a list or a grid (the view button in the header switches), each row with where its file is.

The D-pad moves a cursor through it: up and down a row, left and right along a row of the grid. Up from the top of the list reaches the quick views: left and right open the next view, and down, A or B go back to the games. Up once more reaches the header's buttons (sort, view, import and the rest); A presses one, down or B goes back. Left from the header's first button, the first quick view or the grid's first column reaches `GAMES`, `TOOLS` and `SETTINGS`: up and down pick one, A opens it, right or B goes back. On `TOOLS` the D-pad moves between the tools, A opens one, and B or `BACK` returns to your games. L and R jump a page. A small legend in the corner reminds you of the rest:

- **A** opens the game.
- **B** opens the game's menu (the same entries as a long press). Whatever an entry opens, like `INFO`, B takes you back to the menu.
- **Y** opens Settings.

On a screen held upright the legend floats just above the bar of `GAMES`, `TOOLS` and `SETTINGS`, so it never covers them.

With the touch screen, a tap on a game opens it straight away, and a long press opens its menu.

Prefer the library without the cursor and legend? Turn off `DUAL-SCREEN LAUNCHER` in Settings, in the `LIBRARY` group.

## Game info

`INFO` in a game's menu shows what Ropeaway knows about it, in sections:

- **GAME**: its name, which game it was recognized as, whether the companion supports it (`SECOND SCREEN`), what works in it (`WORKS`), when you last played it and where its cover came from.
- **ROM**: the file, its folder, where it came from, its size and the game code from its header.
- **SAVE FILE**: where the save is (or where it will be, before the game's first save) and how many backups there are.
- **SAVE STATES**: how many of the 10 slots are used, the newest one and the resume state.
- **RetroAchievements**: whether the game has an achievement set, and how many you've earned if you're signed in.

`WORKS` lists the game features found in the ROM itself: `EXPAND`, `AUTO-RUN`, `INSTANT TEXT`, `REUSABLE TMS` and `DAY AND NIGHT`, or `None`. It shows `…` while the file is read. On Windows and Linux the same list is the `WORKS` row of a game's menu.

For a game the companion doesn't support, `ASK FOR SUPPORT` opens a game request on the Ropeaway website with the file's name, size and fingerprint filled in. The ROM itself is never sent.

## Supported, partly supported and not supported

Every game plays, but the companion only reads the games it knows. The library tags the rest:

- `NOT SUPPORTED`: the game plays, and the companion shows a notice instead of its tabs.
- `PARTIALLY SUPPORTED`: a ROM Ropeaway matched to a game it knows. The party, bag, map and battles work, and whatever didn't match is switched off. A FireRed or Emerald hack whose party and bag the companion found in the hack's own code (AUTO, see [Supported games](supported-games.md#auto-hacks-nothing-else-matches)) is tagged this way too, with just `PARTY` and `BAG`.

From a linked folder, the library lists the supported games plus any unsupported hacks of FireRed, LeafGreen, Emerald, Ruby or Sapphire (tagged), so you can try them. When Ropeaway can't tell which game a ROM is built on, `INFO` has `PICK A GAME` to tell it, and `FORGET MATCH` to undo a match. [Supported games](supported-games.md) has the full list and explains how matching works.

Turn on `SUPPORTED ONLY` in Settings, in the `LIBRARY` group, to leave games the companion can't read out of the library.

## Supporting Ropeaway

Ropeaway is free, has no ads and is made by one person. After you've played for a good while, the library asks once whether you'd like to support it, with `BUY ME A COFFEE`, `PATREON` and `KO-FI`. Pick one and your browser opens that page. `REMIND ME LATER` (or BACK) asks again a few hours of play later, and `NO THANKS` means it never asks again. Picking a site counts as an answer too.

To know when to ask, Ropeaway counts how long your games have been running. That count stays on your device and is never sent anywhere.

## Using a D-pad or controller

The library works without touching the screen. Move with the D-pad; the selected game or button gets an orange outline. Press up from the top row of games to reach the quick views, and up again for the header's buttons.

On Home, with a controller attached, a line along the bottom of the screen lists its buttons:

- **A** opens the game (the first press picks it, the next one plays it).
- **X** opens the game's menu.
- **Y** opens Settings.
- **START** opens the search.
- **SELECT** or **RT** (the right trigger) switches the view: Shelves, Grid, then List. **LT** goes back one view.
- **L** and **R** open the previous or next category (All, a console, Hacks and the rest).
- **B** goes back.

Every list and question that opens over Home (a game's menu, sort, save slots, Rename, Search) wears your look, and the D-pad, A and B work in all of them.

## Launching from a frontend

If you use a frontend like **ES-DE**, **iiSU** or **Cocoon** to browse all your games, it can start your games straight in Ropeaway, skipping the library. When you leave the game (hold `BACK`, or the exit hotkey), you're back in the frontend.

Cocoon already knows Ropeaway for GBA, Game Boy, Game Boy Color and DS games, zipped ones too. If it isn't offered, or Cocoon says `Incompatible Player` for a zipped game, refresh Cocoon's platforms (in its settings, under Library & Data) and pick Ropeaway as the player.

In other frontends, add Ropeaway as a custom or standalone emulator for each system with these values:

| Field | Value |
| --- | --- |
| Package | `com.ropeaway.app` |
| Activity | `com.pokedaisy.app.LaunchActivity` |
| Action | `android.intent.action.VIEW` |
| Data | the ROM (the frontend's ROM placeholder) |

A few things to know:

- With All files access allowed, the game is played from where the frontend keeps it. Otherwise it's copied into Ropeaway's games folder once and reused after that.
- Saves are found by the ROM's file name in your save folders, as usual. To share saves with the frontend's emulator, add its save folder in Settings > `FOLDERS` (see [Saves, backups and save states](saves.md#where-your-saves-live)).
- Starting another game from the frontend while one is open switches to it; the open one is suspended first.

### Name every game in ES-DE

ES-DE names your games from their file names and its scraper, which knows few ROM hacks. Ropeaway knows each hack from its file, so it can give ES-DE the right name, a short description, the author, the release year and the cover Home shows.

1. Close ES-DE.
2. On Home, open `TOOLS` and pick `EXPORT TO ES-DE`, then `EXPORT`.
3. Start ES-DE again.

A few things to know:

- Ropeaway needs All files access to reach ES-DE's folder, and finds it on your device or SD card by itself.
- Only games inside ES-DE's ROMs folder are named, since ES-DE lists only those. The box at the end says how many were left out.
- Ropeaway fills in only what ES-DE doesn't have yet, or what an earlier export wrote. A name or description you or ES-DE's scraper set is kept. A cover is added only where ES-DE has none.
- Each game list ES-DE keeps is backed up beside itself before it changes (`gamelist.xml.ropeaway-backup-...`, the newest three).
- If ES-DE has no setup files of its own yet, the export also adds the two from the ES-DE guide, so Ropeaway becomes ES-DE's player for Game Boy, Game Boy Color, GBA and DS games. If it has its own, they're left alone: add Ropeaway to them by hand.
- Your ROM folders are never changed.

To keep ES-DE up to date without pressing anything, pick `KEEP IT UPDATED` in the box at the end of an export, or turn on Settings > `FOLDERS` > `UPDATE ES-DE`. Ropeaway then sends new games, names and covers to ES-DE each time it checks your folders (when it starts, and when you refresh). ES-DE shows them the next time it starts.

There are step-by-step guides for [ES-DE](https://github.com/otherwurld/ropeaway/blob/main/docs/es-de/README.md) and [iiSU](https://github.com/otherwurld/ropeaway/blob/main/docs/iisu/README.md). For ES-DE there are two ready files to copy, which make Ropeaway the player for Game Boy, Game Boy Color, GBA and DS games, and Peanuts Native the player for Switch games.

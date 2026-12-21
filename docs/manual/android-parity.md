---
title: Desktop and Android compared
summary: What the Windows and Linux version shares with the Android app, what it does its own way, what only it has, and what it doesn't have yet.
section: help
order: 92
keywords: [android, desktop, windows, linux, parity, compare, comparison, differences, missing, not yet, same as android, feature list, what works]
---

The Windows and Linux version runs the same companion as the Android app, so
most of what you know from a phone or handheld is here. This page lists what
carries over, what works its own way on a PC, and what isn't in the desktop
version yet. It describes the latest desktop release; the list of changes is in
the fork's README.

## The same as on Android

- **The games**: Game Boy, Game Boy Color, GBA and Nintendo DS, the retail
  games and the ROM hacks the companion knows.
- **The DS hacks' guide**: the `GUIDE` of Sacred Gold, Storm Silver, the two
  Redux builds, Moon Black 2, Boundless Black 2, Renegade Platinum and Origin HeartGold (`HERE`,
  `NEXT BOSS`, `EVOLUTIONS` and `WHERE IS`), and HeartFelt Gold's (`HERE`,
  `NEXT BOSS` and `EVOLUTIONS`), read from your cart.
- **The companion's tabs**: `PARTY`, `BAG`, `MAP`, `GUIDE`, the Pokedex,
  `BATTLE` (with `INFO`, `SUGGESTIONS`, `ONE-TAP MOVES`, `FOE IVS`' `STATS`, `BATTLE INFO`, `BATTLE VIEW` and `BATTLE FOCUS`), the `TRAINER CARD`,
  `BOXES`, `STATES` and `SETTINGS`, with `TAB BAR` and `MORE`. A GBA game's
  Pokedex page shows each Pokemon's `EGG GROUP` beside its `ABILITY`, and on a
  big enough window its `HIDDEN` ability, `GENDER` ratio, `CATCH RATE` and stat
  `TOTAL`, as on Android.
- **The field**: `ASPECT` `EXPAND` with zoom, `AUTO ZOOM IN` and `LOOK AROUND`, the `HUD`, and
  the `QUICK MENU` with PC, FLY, `FLASH`, the keep-away spray, `BIKE`, `ROD`, `WILD ENCOUNTERS`,
  states, `REWIND`, fast forward, `SLOW`, `SCREENSHOT`, the companion and its
  `PARTY`, `BAG`, `MAP` and `GUIDE` tabs, and `OPEN` (`PRESS` or `HOLD`).
- **Speed**: `FF`, `FF SPEED`, `GAME SPEED`, `REWIND`, `FF MODE`, and `SCENE SPEEDS`
  in Game Boy and GBA games.
- **Gameplay**: `WILD ENCOUNTERS`, `AUTO-RUN`, `RUN INDOORS`, `INSTANT TEXT`,
  `REUSABLE TMS`, `TRADE EVOS`, `QUICK HATCH` (Emerald), `LEVEL UP ALL` (Monomyth v1.0 and v1.1), `SKIP ANIMATIONS`, `SLOW SPEED`, `RUMBLE`, `WILD PIN`, `UNCAUGHT ALERT`, `SHINY ODDS`, `NUZLOCKE` (with its tab), playing
  [without spoilers](spoilers.md) (`SPOILERS`), and
  `CHEATS` in GBA and DS games, with the `BUILT IN` cheats and imported cheat files.
- **Battles**: the `BATTLE` tab's buttons press the game's own menus, and
  [`BATTLE BUTTONS`](battle.md#on-one-screen-battle-buttons) put `FIGHT`,
  `POKéMON` and `RUN` over the game on your turn.
- **Achievements**: the achievements tab (`CHEEVOS` on the desktop) in Game
  Boy, GBA and DS games (see [Windows](windows.md#retroachievements)).
- **Sound**: `GAME VOLUME`, `MUTE GAME` and `CLICK SOUND`.
- **Library**: `HIDDEN GAMES`, in `SETTINGS` > `LIBRARY` on the desktop.
- **DS wings**: the time of day and Berry Pots in HeartGold and SoulSilver, and
  the `DEX` tab in Modern Emerald.
- **Look**: `THEME`, `DARK MODE` and `VIEW` (`RETRO` or `MODERN`; see
  [Windows](windows.md#view)).
- **DS resolution**: `DS RESOLUTION`, a DS game's 3D drawn at `2x` to `8x`
  (see [Windows](windows.md#ds-resolution)).
- **Mystery Dungeon**: Red Rescue Team's own companion, its `TEAM`,
  `DUNGEON`, `ITEMS` and `JOBS` tabs with the faces from your game file (see
  [Mystery Dungeon games](mystery-dungeon.md)).
- **Language**: `LANGUAGE`, with the companion's menus in French, German,
  Italian, Spanish and both Portuguese choices (see
  [Windows](windows.md#language)).
- **Saves**: a backup of your save each time a game starts, `RESUME GAMES`, and
  states that never hold the save.
- **Tips**: `TIPS`, the cards about features you haven't tried yet, with the
  same timing (see [Windows](windows.md#tips)). The FLY card and the DS
  triggers card aren't in the desktop version yet.
- **Power profiles**: `POWER PROFILE` (`AUTO`, `PLUGGED`, `BATTERY`, `DOCKED`)
  and `EDIT PROFILES` in `SETTINGS` > `APP`, with the same profiles, the same
  notice when `AUTO` switches and the leaf by the battery (see
  [Windows](windows.md#power-profiles) and
  [the companion](companion.md#power-profiles)). On Android, `DOCKED` means a
  TV or monitor plugged in or cast to, `SHADERS`' `SIMPLE` turns `SMOOTHING`
  off, and `REDRAW`'s `HALF` has the companion read the game half as often.

- **Docked**: `DOCKED` (`AUTO`, `ON`, `OFF`) in `SETTINGS` > `SCREEN`, with
  `DS LAYOUT ON TV`, `3DS LAYOUT ON TV`, `UI SIZE ON TV` and the controller
  stylus on the right stick (see
  [Windows](windows.md#docked-playing-on-a-tv-or-monitor) and
  [Devices](devices.md#docked-playing-on-a-tv-with-a-controller)). On Android,
  a TV is a second screen: a docked DS game plays whole on the TV and your
  phone keeps the companion, and the stylus only shows while you're docked.

## Done the desktop's way

- **One screen, many views**: instead of a second screen, `OVERWORLD` says
  what shows while you walk (the game alone, its details over it, or the
  details in wings), `BATTLE` what shows in a battle (the battle's details in
  wings, four cards you can drag over the full screen game, or as on the
  field), `COMPANION OPENS AS` where the open companion goes (a side panel, a
  window or the whole screen), and `DS LAYOUT` places a DS game's two screens.
  PC fan games keep `COMPANION VIEW`. Android has the same views on a phone or tablet held sideways (see
  [Devices](devices.md)).
- **Controls**: any controller, several at once, a keyboard and the mouse.
  `BUTTON LAYOUT` and `HOTKEYS` take the place of the touch controls, and the
  back paddles and extra buttons can each get a job.
- **Shaders**: `UNLIT SCREEN` as on Android, and for Android's `SMOOTHING`
  the desktop's `SHARP`, `xBRZ` and the `PRESET` shaders (xBR, ScaleFX); the `HANDHELD` colours (Android's `GBA COLORS`)
  and `OLED`, `FILTER` (`LCD`, `LCD PAPER`, `SCANLINES`, `CRT`, plus the
  desktop's `SUBPIXEL`) with `GRID`, `BRIGHTNESS`,
  and black backgrounds made for OLED screens.
- **Fast forward music**: `FF MUSIC`'s `STEADY` works in GBA games. Each song is
  recorded the first time the game plays it, rather than all at once in the
  background, and Game Boy and DS games play `SPED-UP` instead.
- **Save editing**: `EDIT SAVE` in a game's options (Android's `SAVE EDITOR`) changes money, the bag and
  your Pokemon in the GBA games and English HeartGold, SoulSilver and Platinum, with a
  backup first, with the same pages on both: `TRAINER`, `ADD ANY ITEM`, a Pokemon's
  sections with `PRESETS`, `PASTE SET`, `QUICK SET`, `LEGALITY` and `BALL`, `MAKE AN EGG`,
  `COPY IT`, `MAKE THE OTHER STARTERS` and the `CHANGES` list before saving. It opens the 3DS games' saves too (X to Ultra Moon), on both. Moving Pokemon between the party and the boxes and trading
  between two saves (TRADE SAVES) work too, in the GBA games. `COLLECTION`
  lists every Pokemon in all your saves, in `SETTINGS` > `LIBRARY` (see
  [Windows](windows.md#collection)); its `GRID` and `CARDS` views and `PAL PARK`
  aren't in the desktop version yet.
- **Updates**: the program updates itself from this version's releases.
- **Cheat codes**: with no keyboard on the companion, you copy a code and pick
  `ADD FROM CLIPBOARD`, and cheat files come from the `cheats` folder or are
  dropped on the window (see [Cheats](cheats.md#on-windows-and-linux)).
- **Fan games**: an RPG Maker fan game's companion (party, battle, `BAG`, `DEX`
  and `GUIDE`) sits in the wings beside the game on Windows. On Android, on the
  `mkxp-z` player, it's a panel that slides over the game (see
  [The companion on Android](pc-fan-games.md#the-companion-on-android)).

## Only on the desktop

- **Companion tabs**: `HOME` (with `HOME TAB`), the [shiny hunt](shiny-hunt.md)
  counter (its `HUNT` tab and the `HUD`'s count), the [mission log](missions.md)
  (its `MISSIONS` tab: Unbound, Lazarus, Super Mariomon, Odyssey), and
  `HALL OF FAME`, `JOURNEY` and `WEEKLY CHALLENGES`.
- **My look**: your own pictures for `APP BACKGROUND`, `COMPANION BACKGROUND`
  and the `SIDE BARS` beside the game, your own themes (`CREATE A THEME`,
  `ADD A THEME`; see [Windows](windows.md#my-themes)) and your own fonts
  (`ADD A FONT`, `FONT TYPE`; see [Windows](windows.md#my-fonts)).
- **Customize**: `CUSTOMIZE`, the walk through the look one page at a time,
  each choice shown as you move to it, with `SEE BEFORE`, `ALL SET` and
  `UNDO ALL` (see [Windows](windows.md#customize)).
- **Looks**: RetroArch shader presets, `SUBPIXEL` and `OLED` colours.
- **Games**: the companion in more DS ROM hacks, in French, Italian, Spanish
  and other language carts, the Explorers games' whole Mystery Dungeon
  companion, and `NATIVE 3DS`.
- **More**: `THIS GAME ONLY` (settings per game),
  ten state slots with pictures, `TV SAFE AREA` and `--docked`, `ORIENTATION` for a screen mounted another way,
  and the quick menu's `ACTIONS`
  page (on Android the actions are listed on the `QUICK MENU` page itself),
  and `SECOND SCREEN` (the companion's panels on a phone's browser, see
  [Second screen](windows.md#second-screen-the-companion-on-your-phone)).

## Not in the desktop version yet

- 3DS games' `DEX`, `MAP`, `GUIDE` and `BATTLE` tabs, which aren't in the
  Android app either (see [Windows](windows.md#nintendo-3ds-games)).
- The rest of the `MAKEOVER` group: `PLAYER LOOK`, `RIVAL LOOK`, `TEXT LOOK` and `FOLLOWER`. `DAY AND NIGHT` is in.
- `OVERLAY` frames and touch control skins.
- `BATTLE STYLE`, the look of the battle buttons.
- Covers and videos from ScreenScraper, and crash reports.
- The co-op partners and joined battles (the desktop has `LINK PLAY`).
- `COLLECTION`'s `GRID` and `CARDS` views and `PAL PARK`.
- Japanese and Korean menus (their letters aren't in the
  desktop's fonts yet).
- `DS RESOLUTION` together with `EXPAND` (the wider view is drawn at
  `ORIGINAL`), and `SHADER` and `COLORS` on the sharper picture.
- The item descriptions in Red Rescue Team's `ITEMS`.

If something you use on Android matters to you on a PC, ask for it on the
fork's issues page.

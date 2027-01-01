# Ropeaway

> [!IMPORTANT]
> **Credit to Lidor Itzhari** and PokeDaisy's contributors for [PokeDaisy](https://pokedaisy.com), which Ropeaway
> started from as a fork: the companion engine, the game data and many of the features are their work. Ropeaway stays
> under the GNU GPL v3 with Lidor's copyright and credit notices kept as they are ([LICENSE](LICENSE), [NOTICE](NOTICE)).
> Ropeaway takes good ideas and code from many projects; [docs/CREDITS.md](docs/CREDITS.md) credits every one, part by
> part.

**Ropeaway plays the Pokemon games you own, and keeps a live companion beside the game**: your party, your bag, the
battle you're in, the map, your Pokedex and a spoiler-free guide. It plays Game Boy, Game Boy Color, Game Boy Advance
and Nintendo DS games, Nintendo 3DS games on Windows, and RPG Maker fan games, originals and ROM hacks alike.

It is free, open source and made for handhelds first: Windows handhelds (OneXPlayer, ROG Ally, Legion Go, ...), Android
phones, tablets and handhelds, and any PC or TV with a controller.

<p>
  <img src="docs/images/desktop/game-list.png" alt="The game list: a grid of games with their system and whether each is an original or a ROM hack" width="49%">
  <img src="docs/images/desktop/companion-view.png" alt="COMPANION VIEW: six ways to place the companion around the game, each drawn as a small picture" width="49%">
  <img src="docs/images/desktop/ds-layout.png" alt="DS LAYOUT: six ways to place a DS game's two screens" width="49%">
  <img src="docs/images/desktop/settings.png" alt="SETTINGS, grouped like the Android app's" width="49%">
</p>

**Contents:** [Platforms](#platforms) · [Features](#features) · [Game support](#game-support) ·
[What Android needs](#what-android-needs) · [What Windows needs](#what-windows-and-linux-need) ·
[Install and update](#install-and-update) · [Credits](#credits-and-license) · [Building](#building) ·
[How Ropeaway differs from PokeDaisy](#how-ropeaway-differs-from-pokedaisy)

> [!NOTE]
> Ropeaway comes with no games and no console keys. You play your own dumps of carts you own, and your own copies of
> fan games. ropeaway.com is coming; until then this page is Ropeaway's home.

## Platforms

| | Windows | Linux | Android |
| --- | --- | --- | --- |
| **State** | Beta, the main platform | Built with every release, not tested yet | Beta |
| **Game Boy / Color** | ✅ | ✅ | ✅ |
| **Game Boy Advance** | ✅ | ✅ | ✅ |
| **Nintendo DS** | ✅ (melonDS) | ✅ (melonDS) | ✅ (melonDS) |
| **Nintendo 3DS** | ✅ (Azahar, a few games) | Built in, untested | ▶ beta (Azahar, in the release APK; the party and trainer in `WINGS`), not yet checked on a device |
| **RPG Maker fan games** | ✅ with the companion's wings | ❌ | Beta: they play, with the companion's wings beside the game, full screen, or a panel |
| **Switch** | ❌ | ❌ | ❌ |
| **Release** | `ropeaway-v` pre-releases | Same zip set | `android-v` releases, dev APKs between them |

Windows and Android share one version number and are released together once both have what applies to them.
Every release's notes carry this table in words, as "What plays where" (`scripts/release_support.py`), so a change to
what plays where updates this table in the same PR.

## Features

**The companion**, beside the game or over it, follows your game as you play:

- **PARTY** and **summaries**: levels, HP, types, stats, moves, what each one is weak to.
- **BAG**: every pocket, read live.
- **BATTLE**: your foe's team, move matchups, and on most games buttons that pick a move or a switch in one press.
- **MAP** with where you are, **DEX** with what you've seen and caught, and the **GUIDE**: wild creatures and items
  `HERE`, `WHERE IS` for any item, the `NEXT BOSS`'s team, without spoiling what's ahead (`SPOILERS`).
- ROM hacks read their own names, types and moves from the game itself where they changed them.

**Playing, on both:**

- Fast forward, rewind, save states, cheats (built in or imported), `INSTANT TEXT`, `WILD ENCOUNTERS` on or off,
  reusable TMs and other per-game tweaks where the game allows them.
- Shiny hunt counter, Nuzlocke tracking, the mission log, RetroAchievements, and playing without spoilers.
- On one screen, the companion sits beside the game or slides over it, and DS games pick how their two screens share it.

**On Windows:**

- Made for handhelds and TVs: a controller runs everything, `DOCKED` mode for a TV, a right stick stylus for DS and 3DS.
  `COMPANION VIEW` puts the companion in wings, a side panel, a window or a drawer; `DS LAYOUT` and `3DS LAYOUT` place
  both screens (stacked, side by side, picture in picture, the touch screen in a wing, ...).
- Saves: a backup before anything writes a save, `SAVE SLOTS` (three saves a game), `EDIT SAVE`, ten state slots,
  instant resume, `SWITCH GAME` and a `WHERE WAS I` recap.
- Looks: `APP THEME` (Ropeaway's own `STICKER`, `HANDHELD` and `NIGHT TRAIL`, plus classic ones), box art grid,
  `MY LOOK` (your own pictures, themes and fonts), RetroArch shader presets, `SHARP` / `xBRZ`, `OLED` colours.
- Every screen shape: checked at 16:9 and 16:10 (Steam Deck too), up to 4K.
- Launchers: Steam shortcuts and art, Playnite, LaunchBox; Discord status; Hall of Fame, journey and weekly challenges.
- PC fan games (Reborn, Tectonic, Insurgence, ...) full screen with the wings, zoom, fast forward and controller
  support for games that only read the keyboard.

**On Android:**

- Dual screen handhelds (AYN Thor, Retroid Pocket Duo) and one screen phones, tablets and foldables.
- Touch controls that hide when a controller is connected.
- `FAN GAMES` (beta): RPG Maker fan games on mkxp-z or Susanoo inside the app.

The manual explains every feature: [Windows](docs/manual/windows.md), [Linux](docs/manual/linux.md) and the
[Android app](docs/manual/welcome.md). [android-parity.md](docs/manual/android-parity.md) compares the two.

## Game support

Each game gets a tag for how much of the companion follows it. The same tags show in the game list.

| Tag | Means |
| --- | --- |
| ✅ `FULL` | Every companion tab follows the game: PARTY, BAG, DEX, MAP, GUIDE and, in a battle, BATTLE. |
| ◐ `PARTLY` | The game runs and the companion follows it, but a tab is missing or thinner. The row says what. |
| ▶ `PLAY ONLY` | The game runs, but the companion doesn't follow it yet. |
| ❌ | It doesn't run on that platform. |

Any other Game Boy, Game Boy Color, Game Boy Advance or DS game still plays, as `PLAY ONLY`. `PARTLY` and `PLAY ONLY`
are steps on the way to `FULL`, not where a game stops.

**How sure each row is.** The Windows / Linux tag comes from what the code reads for that exact version. The last column
says how far it was checked: **Real save** means against a save from a real playthrough, **Run on copy** means the
game was started and read on a copy, and **Not yet** means it hasn't been run on the desktop yet, so treat its tag as
expected, not proven. The Android column comes from [PokeDaisy's own table](https://gitlab.com/pokedaisy/pokedaisy#supported-games)
for its app: Ropeaway's Android app is built from the same companion and game data, but most games haven't been
checked on it yet.

Support is for the exact version listed (a ROM hack's build is told apart by its SHA-1).
[desktop-game-support.md](docs/manual/desktop-game-support.md) goes through every tab, game by game, and
[supported-games.md](docs/manual/supported-games.md) explains how a ROM is recognised.

### At a glance

| Kind of game | Windows / Linux | Android |
| --- | --- | --- |
| Main series, Game Boy and Color (Red to Crystal) | ✅ Red, Blue, Yellow, Crystal; ◐ Gold, Silver and the French, Italian, Spanish carts | ✅ / ◐ English, German, French, Italian and Spanish carts; ▶ the Game Boy hacks |
| Main series, Game Boy Advance (Ruby to Emerald) | ✅ English carts; ◐ other languages (no GUIDE on Japanese carts) | ✅ |
| Main series, DS (Platinum, HeartGold, SoulSilver, Black, White, Black 2, White 2) | ✅ every language (Japanese and Korean names blank) | ✅ / ◐ |
| Diamond and Pearl (DS) | ◐ party, bag, dex, battle, guide, map, trainer, place | ◐ party, bag, dex, battle, guide, map, trainer, place |
| Main series, 3DS (X to Ultra Moon) | ◐ party and bag (Linux untested) | ▶ beta: plays on Azahar in the release APK, with the eight `3DS LAYOUT`s, the party and trainer in `WINGS`, `SAVE EDITOR` and a companion panel with the party and bag, not yet checked on a device |
| Mystery Dungeon | ✅ Red Rescue Team, Explorers; ▶ the two 3DS games | ✅ Red Rescue Team; ◐ Explorers |
| GBA ROM hacks (81 builds) | 31 ✅, 50 ◐ | 81 ✅ / ◐ |
| DS ROM hacks (8) | 6 ✅, 2 ◐ | ✅ Renegade Platinum, Sacred Gold / Storm Silver, the Redux builds, Moon Black 2; ◐ Origin HeartGold, HeartFelt Gold, Blaze Black / Volt White, Boundless Black 2; ▶ the rest |
| RPG Maker fan games | Windows: ◐ 17 tested games, ▶ Phoenix Rising; Linux: ❌ | Beta: checked game by game (see below); most go from the title into a new game or a save, with the companion |
| Switch | ❌ | ❌ |

### Main series games

#### Game Boy and Game Boy Color

| Game | Version | Windows / Linux | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| Red / Blue | USA/Europe | ✅ FULL | ✅ | Not yet |
| Yellow | USA/Europe | ✅ FULL | ✅ | Not yet |
| Yellow | DE / FR / IT / ES | ✅ FULL | ✅ | Not yet |
| Red / Blue | DE / FR / IT / ES | ◐ PARTLY: no DEX pages | ◐ PARTLY: no trainer card, no PC boxes | Not yet |
| Gold / Silver | USA/Europe | ✅ FULL | ✅ | Not yet |
| Gold / Silver | DE (Goldene / Silberne Edition) | ◐ PARTLY: no GUIDE | ◐ | Not yet |
| Crystal | USA, USA/Europe rev 1, AU | ✅ FULL | ✅ | Not yet |
| Crystal | DE (Kristall) | ✅ FULL | ✅ | Not yet |
| Gold / Silver | FR / IT / ES | ◐ PARTLY: no GUIDE, no DEX pages | ◐ PARTLY: no GUIDE, no trainer card, no PC boxes | Not yet |
| Crystal | FR / IT / ES | ◐ PARTLY: no DEX pages | ◐ PARTLY: no trainer card, no PC boxes | Not yet |

#### Game Boy Advance

| Game | Version | Windows / Linux | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| FireRed | USA/Europe, rev 0 and 1 | ✅ FULL | ✅ | Real save |
| FireRed | ES / DE / FR / IT / JP | ◐ PARTLY: no GUIDE on the Japanese cart; no foe team in the DE / FR / IT / JP carts | ✅ | Not yet |
| LeafGreen | USA/Europe, rev 0 and 1 | ✅ FULL | ✅ | Not yet |
| LeafGreen | ES / DE / FR / IT / JP | ◐ PARTLY: no GUIDE on the Japanese cart; no foe team in the DE / FR / IT / JP carts | ✅ | Not yet |
| Emerald | USA/Europe | ✅ FULL | ✅ | Real save |
| Emerald | ES / DE / FR / IT / JP | ◐ PARTLY: no GUIDE on the Japanese cart | ✅ | Not yet |
| FireRed / Emerald, randomized | UPR ZX 4.6.1, USA/Europe | ✅ FULL | ✅ | Not yet |
| Ruby | USA, rev 0, 1 and 2 | ✅ FULL, with the battle's POKéMON switch and the TRAINER CARD | ✅ | Not yet |
| Ruby | ES/DE/FR/IT/JP, rev 0-1 | ◐ PARTLY: no GUIDE on the Japanese cart | ✅ | Not yet |
| Sapphire | USA, rev 0, 1 and 2 | ✅ FULL, with the battle's POKéMON switch and the TRAINER CARD | ✅ | Not yet |
| Sapphire | ES/DE/FR/IT/JP, rev 0-1 | ◐ PARTLY: no GUIDE on the Japanese cart | ✅ | Not yet |
| Emerald, MWisBest's RTC + RNG fix | 1.0 | ✅ FULL (read as Emerald) | ✅ | Not yet |
| Mystery Dungeon: Red Rescue Team | USA, Europe | ✅ FULL: its own TEAM, DUNGEON, ITEMS and JOBS tabs | ✅ | Not yet |

#### Nintendo DS

| Game | Version | Windows / Linux | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| Platinum | USA rev 0 / 1, Europe rev 10, FR/DE/ES rev 0 | ✅ FULL (every language) | ✅ | Real save |
| HeartGold | USA, EU, every language | ✅ FULL (every language; JP / KR names blank) | ✅ | Not yet |
| SoulSilver | USA, EU, every language | ✅ FULL (every language; JP / KR names blank) | ✅ | Real save |
| Black | USA/Europe, every language | ✅ FULL (every language; JP / KR names blank) | ✅ | Real save |
| White | USA/Europe, every language | ✅ FULL (every language; JP / KR names blank) | ✅ | Not yet |
| Black 2 | USA/Europe, every language | ✅ FULL (every language; JP / KR names blank) | ✅ | Not yet |
| White 2 | USA/Europe, every language | ✅ FULL (every language; JP / KR names blank) | ✅ | Real save |
| Diamond / Pearl | USA rev 5 | ◐ PARTLY: party, bag, dex, battle, guide, map, trainer, place; no FLY | ◐ PARTLY: party, bag, dex, battle, guide, map, trainer, place; no FLY | Not yet |
| Mystery Dungeon: Explorers of Sky / Time / Darkness | Sky USA; Time / Darkness USA and Europe | ◐ PARTLY: team, dungeon map, items and jobs (Sky); no faces | ◐ PARTLY: team with faces, dungeon map, items and jobs (Sky) | Not yet |

#### Nintendo 3DS

3DS games play on Azahar inside Ropeaway, from your own **decrypted** `.3ds` / `.cci` dump of a US cart (a US cart holds
every language). They have the companion's PARTY (with summaries) and BAG so far; DEX, MAP, GUIDE, BATTLE and the HUD
come later. The Linux zip has 3DS games too, untested. On Android the release APK plays them on Azahar as a beta,
with the desktop's eight `3DS LAYOUT`s, the party and trainer in `WINGS` and `SAVE EDITOR` for their saves and
the companion's PARTY and BAG in a panel (not yet checked on a device), and X plays as native code in an APK built with NATIVE 3DS (not in
the release).

| Game | Version | Windows | Linux | Android | Checked on desktop |
| --- | --- | --- | --- | :-: | --- |
| X / Y | USA | ◐ PARTLY: PARTY, BAG | Untested | ▶ | Not yet |
| Omega Ruby / Alpha Sapphire | USA rev 2 | ◐ PARTLY: PARTY, BAG | Untested | ▶ | Not yet |
| Sun / Moon | USA | ◐ PARTLY: PARTY, BAG | Untested | ▶ | Not yet |
| Ultra Sun / Ultra Moon | USA | ◐ PARTLY: PARTY (no pictures yet), BAG | Untested | ▶ | Real save (Ultra Moon); Ultra Sun not yet |
| Mystery Dungeon: Gates to Infinity | USA | ▶ PLAY ONLY | Untested | ▶ | Not yet |
| Mystery Dungeon: Super Mystery Dungeon | USA | ▶ PLAY ONLY | Untested | ▶ | Not yet |

### ROM hacks

#### Game Boy and Game Boy Color hacks

| Game | Version | Windows / Linux | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| PureRed / PureBlue | 2.7.6 | ◐ PARTLY: no GUIDE | ◐ | Not yet |
| Yellow Legacy | 1.0.10 | ✅ FULL | ✅ | Not yet |
| Red / Yellow Gen II Graphics | Red 2.0, Yellow 1.1 | ◐ PARTLY: no DEX pages, standard look | ▶ play only | Not yet |
| Brown | 6.1.2, 6.0.1 | ◐ PARTLY: no DEX, no GUIDE, no place names | ▶ play only | Not yet |
| Green, translated | LandaR 1.0 | ◐ PARTLY: no battle buttons, no GUIDE, no place names | ▶ play only | Not yet |
| Crystal Legacy | 1.3.1 | ✅ FULL | ✅ | Not yet |
| Crystal Clear | 2.5.11, 2.6.0 (4 builds) | ◐ PARTLY: no GUIDE | ◐ | Not yet |
| Prism | 0.95 build 254 | ◐ PARTLY: no GUIDE | ◐ | Not yet |
| Polished Crystal | 3.2.0-3.2.3 (16 builds) | ✅ FULL | ✅ | Not yet |

#### Game Boy Advance hacks

The Android column of the rows Ropeaway added follows the Windows tag: the app reads them with the same game data,
not checked on Android yet. The rows whose names come from your cart are read from it on Android too.

<details>
<summary>All 80 GBA ROM hack builds</summary>

| Game | Version | Windows / Linux | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| Unbound | 2.1.1.1 | ✅ FULL | ✅ | Run on copy |
| Unbound | 2.1.1.1 French | ✅ FULL | ✅ | Not yet |
| Unbound | 2.1.1.1 Italian (patch v7) | ✅ FULL | ✅ | Not yet |
| Unbound | 2.1.1.1 Spanish (v1.25, No ZA) | ✅ FULL | ✅ | Not yet |
| Radical Red | 4.1 | ✅ FULL | ✅ | Not yet |
| Gaia | 3.2 | ✅ FULL | ✅ | Real save |
| Odyssey | 4.1.1 | ✅ FULL | ✅ | Real save |
| Heart and Soul | 2.0.6 | ✅ FULL | ✅ | Run on copy |
| Amethyst | 1.3.0, 1.4.1, 1.4.3 | ✅ FULL | ✅ | Run on copy |
| Celia's Stupid Romhack | 1.1.4 | ✅ FULL | ✅ | Not yet |
| Orange Islands | Beta 5.7, an older beta | ✅ FULL | ✅ | Run on copy |
| Ultra Violet | 1.22 | ✅ FULL | ✅ | Not yet |
| FireRed Rocket Edition | the one release | ✅ FULL | ✅ | Run on copy |
| Ash Gray | 4.5.3, Fork Bug Fix 1.0 | ✅ FULL | ✅ | Real save |
| Ghost Grey | 1.0.1, 1.0.2, 1.0.4 | ✅ FULL | ✅ | Not yet |
| Let's Go | English (4 builds) | ✅ FULL | ✅ | Run on copy (Pikachu) |
| Sword and Shield Ultimate Plus | 1.2.1.2 + its 3 patches | ✅ FULL | ✅ | Not yet |
| GS Chronicles | 2.7.6 | ✅ FULL | ✅ | Not yet |
| Recharged Yellow | 1.8.0, 1.9.0, 1.9.4, 1.9.7 | ✅ FULL | ✅ | Not yet |
| Anime Version | 3.0.1 | ◐ PARTLY: no GUIDE, no MAP | ✅ | Run on copy |
| Emerald Legacy | 1.1.4 | ✅ FULL | ✅ | Not yet |
| Lazarus | 2.0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy |
| Emerald Seaglass | 3.0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy |
| Too Many Types 2 | 1.5.2 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy |
| Glazed | 9.2.0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Real save |
| Emerald Imperium | 1.3.1 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy |
| Quetzal | English Alpha 9 v0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Quetzal | Spanish Alpha 9 v0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Quetzal | Alpha 9 v1 (EN / ES) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Quetzal | Alpha 0.8.4 (EN / ES) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Moemon Quetzal | Alpha 0.8.4 Hotfix (EN/ES) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Super Mariomon | 1.2.1-1.3, 1.5.1, 1.5.2 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Recharged Emerald | 2.2.5, 2.2.8, Rebalanced | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Modern Emerald | 3.6 | ◐ PARTLY: GUIDE's HERE shows the original wild encounters, not the modern ones | ✅ | Run on copy |
| Elite Redux | 2.65.3b, 2.65.4.1b | ◐ PARTLY: GUIDE has wild creatures only | ✅ | Not yet |
| Team Rocket Dragonsden | 1.5 | ◐ PARTLY: party, bag, battle, DEX, GUIDE (HERE, WHERE IS, NEXT BOSS) | ◐ DEX and GUIDE seen; party, bag and battle not checked | Not yet |
| Team Rocket Dragonsden | 2026 3.0.9 (Spanish) | ◐ PARTLY: GUIDE has wild creatures only | ✅ | Not yet |
| Wishes of Tomorrow | 1.2.6 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ✅ | Real save |
| Wishes of Tomorrow | 1.3.2 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ◐ not run on a device yet | Run on copy |
| Petalburg Dynasty | 1.12.2 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ✅ | Run on copy |
| Petalburg Dynasty | 1.14.2 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ◐ not run on a device yet | Run on copy |
| Dreamstone Mysteries | the one release | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy |
| Monomyth | 1.0, 1.1, 1.2 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy (1.2: not yet) |
| Emerald Rogue | 2.2.1-EX | ◐ PARTLY: no GUIDE (none on Android either) | ✅ | Run on copy |
| SoulGold | 1.1.4, 1.2 (3), 1.2.1 (2) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy (1.2.1) |
| R.O.W.E. | 2.1.9.1 Experimental | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ◐ | Run on copy |
| Generation 3 Evolved | 1.0.17, 1.0.22, 1.0.26, 1.1.3, 1.1.7 | ◐ PARTLY: party, bag, battle; 1.1.3 and 1.1.7 also DEX, GUIDE (no NEXT BOSS) and one-press picks | ◐ | Not yet |
| Heart and Soul Legends | M9.16, M9.17f | ◐ PARTLY: party, bag, map; M9.17f also DEX and GUIDE (HERE, WHERE IS) | ◐ M9.17f: party, bag, map, DEX and GUIDE seen; M9.16 not checked | Not yet |
| Ceruleum | 1.1.1 (2 builds) | ◐ PARTLY: party, bag, battle, DEX and GUIDE (HERE, WHERE IS, NEXT BOSS) on the more common build | ◐ | Not yet |
| RecordKeepers | 1.2.1 | ◐ PARTLY: party, bag, no DEX or GUIDE | ◐ | Not yet |
| Oops All Eevees! | 1.3.2 | ◐ PARTLY: party, bag, battle, no DEX or GUIDE | ◐ | Not yet |
| Aesthetic Red | 1.1 Final | ◐ PARTLY: party, bag, battle, place names, DEX, GUIDE | ◐ | Not yet |
| Amethyst | 1.4.3 (its current download) | ✅ FULL | ✅ | Not yet |
| Heart and Soul | German patch | ◐ PARTLY: party, bag, battle, names from the cart, no DEX or GUIDE | ◐ | Not yet |
| Quetzal | Alpha 9 v1 (DE v0.17) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only (English names) | ◐ | Not yet |
| SoulGold | 1.2 German Alpha 1 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only (English names) | ◐ | Not yet |
| Team Rocket Dragonsden | 2026 3.1 (Spanish) | ◐ PARTLY: GUIDE has wild creatures only | ◐ | Not yet |
| Petalburg Dynasty | 1.11.1 | ◐ PARTLY: party, bag, battle, names from the cart, no DEX or GUIDE | ◐ | Not yet |
| Crestfall | 2.0.0, 2.1.0 | ◐ PARTLY: party, bag, battle, names from the cart; 2.1.0 also DEX and GUIDE (no PC boxes yet) | ◐ | Not yet |
| Super Emerald | expansion 1.18 build | ◐ PARTLY: party, bag, battle, dex, guide (HERE, WHERE IS, NEXT BOSS), names from the cart | ◐ | Not yet |
| Spirits of the Storm | expansion 1.13.1 build | ◐ PARTLY: party, bag, battle, dex, guide (HERE, WHERE IS), names from the cart, no NEXT BOSS | ◐ | Not yet |
| Liquid Crystal | the build in circulation | ✅ FULL: party, bag, battle, map, DEX, GUIDE, place names | ✅ | Not yet |
| Saiph | the build in circulation | ✅ FULL: party, bag, DEX, GUIDE (gyms only), battle, names, place names | ✅ | Not yet |
| Saiph 2 | the build in circulation | ◐ PARTLY: party, bag, DEX, GUIDE (HERE, WHERE IS; no NEXT BOSS), battle, names, place names | ◐ | Not yet |
| Sors | the build in circulation | ◐ PARTLY: party, bag, DEX, GUIDE (HERE, WHERE IS; no NEXT BOSS), battle, names, place names | ◐ | Not yet |
| Adventure Red Chapter | the build in circulation | ✅ FULL: party, bag, DEX, GUIDE, battle, names, place names | ✅ | Not yet |
| Team Rocket: Jessie & James | the build in circulation | ✅ FULL: party, bag, DEX, GUIDE, battle, names, place names | ✅ | Not yet |
| RiverTeal | the build in circulation | ◐ PARTLY: party, bag, battle, dex, guide (HERE, WHERE IS), card, place names, no NEXT BOSS (its badges aren't won in battle) | ◐ | Not yet |
| Emerald Extended Cut | the build in circulation | ✅ FULL: party, bag, DEX, GUIDE, battle, names, place names | ✅ | Not yet |
| Tourmaline | the build in circulation | ✅ FULL: party, bag, DEX, GUIDE, battle with one-press picks, names, place names, PC boxes | ✅ | Not yet |
| Mu Magma | the build in circulation | ✅ FULL: party, bag, DEX, GUIDE, battle with one-press picks, names, place names, PC boxes | ✅ | Not yet |
| Ruby Destiny | the build in circulation | ◐ PARTLY: party, bag, battle, dex, Ruby's names, GUIDE (HERE, WHERE IS; no NEXT BOSS) | ◐ not checked (a new game stopped in its intro) | Not yet |
| Light Platinum | the build in circulation | ◐ PARTLY: party, bag, battle, its own names, DEX, GUIDE (HERE, WHERE IS, NEXT BOSS) | ◐ bag, DEX, map and GUIDE seen; party and battle not checked | Not yet |
| Dreams | 1.5.3 | ✅ FULL: party, bag, DEX, GUIDE, battle, names, place names | ✅ | Not yet |
| Crown | Beta 1 v9 | ✅ FULL: party, bag, DEX, GUIDE, battle, place names | ✅ | Not yet |
| Investigations: Turnabout at Sea | the build in circulation | ◐ PARTLY: party, bag (with its EVIDENCE), battle, names, place names, DEX, GUIDE (HERE, WHERE IS, NEXT BOSS) | ◐ | Not yet |
| Emerald Wally Version | the build in circulation | ◐ PARTLY: Emerald's tabs, no GUIDE (its trainers are its own) | ◐ | Not yet |
| Mercury | DE Beta 28 | ◐ PARTLY: party, bag, battle, names from the cart, no DEX or GUIDE | ◐ | Not yet |
| Clover | 1.3.3 | ✅ FULL: party, bag, battle, DEX, GUIDE, place names | ✅ | Not yet |
| Phoenix Red | 2.0 | ◐ PARTLY: party, bag, battle, its own names, types (FAIRY) and place names from the cart; no DEX or GUIDE | ◐ | Not yet |
| Platinum Emerald | development preview (0.54.x) | ▶ PLAY ONLY: it changes every few days | ▶ | Not yet |
| Elysium | 2.5.0 Part A, Part B | ◐ PARTLY: party, bag, battle, place names; DEX and GUIDE (HERE, WHERE IS, NEXT BOSS) on Part A only | ◐ | Not yet |
| Crystal Advance Redux | 22-11-25, 6-12-26 | ✅ FULL on 6-12-26: party, bag, DEX, GUIDE, battle, place names (22-11-25: no DEX or GUIDE) | ✅ | Not yet |
| Rhythm | 1.4.0, 1.6.0, 1.7.0 | ◐ PARTLY: party, bag, battle, place names; 1.7.0 also DEX and GUIDE (✅ FULL) | ◐ | Not yet |
| Epsilon Emerald | 1.0.0, 1.0.3, 1.0.6 | ◐ PARTLY: party, bag, battle, place names; 1.0.6 also party icons, DEX and GUIDE (HERE, WHERE IS) | ◐ 1.0.6: bag, DEX, map and GUIDE seen; party and battle not checked | Not yet |

</details>

#### DS hacks

| Game | Version | Windows / Linux | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| Sacred Gold / Storm Silver | 1.05 (+ Sacred Gold Classic) | ✅ FULL: names, types, moves and GUIDE from the cart | ✅ names, types, moves and GUIDE from the cart | Not yet |
| Blaze Black / Volt White | Drayano's releases (IRBO / IRAO rev 0) | ◐ PARTLY: types and moves from the cart; Blaze Black's GUIDE from the cart, none for Volt White | ◐ types and moves from the cart; Blaze Black's GUIDE from the cart, none for Volt White | Run on copy |
| Blaze Black 2 / Volt White 2 Redux | 1.4.1 (+ Classic, EVless) | ✅ FULL: names, types, moves, Fairy's chart and GUIDE from the cart | ✅ names, types, moves, Fairy's chart and GUIDE from the cart | Not yet |
| Moon Black 2 | the build in circulation | ✅ FULL: names, types, moves, evolutions and GUIDE from the cart | ✅ names, types, moves, evolutions and GUIDE from the cart | Not yet |
| Boundless Black 2 | 1.1.0; also 1.0, 1.0.8, 1.0.9 (+ Definitive, Overworld), 1.0.10 and 1.1.0 Definitive, from PokeDaisy's table (not checked on a cart) | ✅ FULL: names, types, moves, Fairy's chart, DEX (1,025), its Town Map and GUIDE from the cart | ◐ party and bag with its own names, types, moves and places; DEX (1,025), its Town Map and GUIDE from the save and cart; BATTLE, ONE SCREEN and EXPAND as Black 2 | Run on copy (1.1.0) |
| Origin HeartGold | 4.0.3 English 1.0.0 | ✅ FULL: GUIDE from the cart | ◐ DEX and GUIDE from the cart seen; party, bag and map not checked | Run on copy |
| HeartFelt Gold | hg-engine release | ◐ PARTLY: GUIDE has HERE, NEXT BOSS and EVOLUTIONS | ◐ party, bag, DEX, MAP and GUIDE (HERE, NEXT BOSS, EVOLUTIONS) as on Windows; battle not checked | Run on copy |
| Renegade Platinum | 1.2.0, 1.3.0 (+ Classic) | ✅ FULL: GUIDE from the cart | ✅ GUIDE from the cart | Run on copy |

#### 3DS hacks (Windows and Linux)

| Game | Version | Windows | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| X / Y Legacy | 1.0 (patched from your own X or Y) | ◐ PARTLY: PARTY, BAG | ❌ | Not yet |
| Rising Ruby / Sinking Sapphire | 2.1 (on Omega Ruby / Alpha Sapphire 1.4) | ◐ PARTLY: PARTY, BAG | ❌ | Not yet |
| Prismatic Moon | on Ultra Moon 1.2 | ◐ PARTLY: PARTY, BAG | ❌ | Not yet |

### RPG Maker fan games

PC fan games made with RPG Maker XP, VX or VX Ace (most on Pokemon Essentials) play from their own folders.

- **On Windows** they play full screen with the wings beside them (party, where you are, the battle), and `BAG`, `DEX`
  and `GUIDE` in the game menu. They have no `MAP` (their maps are the game's own pictures), so the best tag is
  `PARTLY`. See [PC fan games](docs/manual/pc-fan-games.md).
- **On Android (beta)** they play inside the app on mkxp-z, with the Windows companion in a panel that slides over the
  game for Essentials games (party, battle, `BAG`, `DEX`, `GUIDE`), or on Susanoo (picked per game with a long press),
  which adds a side panel with party, bag, dex and money. They play from your own folder, and on mkxp-z a
  game saves in its own folder beside `Game.ini`, so a folder synced with your PC shares the save (Susanoo keeps its
  saves inside the app for now). Older Essentials games, written for the original RPG Maker XP player's Ruby 1.8
  (Awakening, Bushido, Empire, GS Vitro, Insurgence, Opalo, Realidea, Africanvs), play too: the app gets their
  scripts ready for its player as they start. Those were checked with the Android player and its scripts on a PC,
  and all eight on an Android emulator through a new game, a save and that save
  loaded back. The newer games were each started on an Android emulator (the
  phone build of the player, not yet on a phone): ✅ goes from its title into a new game or a save with the companion
  reading it. In the last sweep each of the 20 also loaded a save onto its map, walked, saved from its own menu and
  loaded that save back.

| Game | Built on | Windows | Android | Checked on Windows |
| --- | --- | --- | --- | --- |
| Reborn | Essentials (Reborn's own) | ◐ PARTLY: party, place, battle with the foe's card | ✅ a new game starts; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back | Run on copy |
| Rejuvenation | Essentials (Reborn's own) | ◐ PARTLY: party, place | ✅ a new game, a save and loading it back; its own `Updates` line reads `Up to date` (the app keeps it from patching the game) | Run on copy |
| Desolation | Essentials (Reborn's own) | ◐ PARTLY: party, place | ✅ a new game starts; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back | Run on copy |
| Tectonic | Essentials v19.1 | ◐ PARTLY: party, place, dex counts | ✅ a new game starts; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back | Run on copy |
| Fire Ash | Essentials v19.1 | ◐ PARTLY: party, place, battle, zoom | ✅ a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back; `BAG` and `GUIDE` fill in | Run on copy |
| Eon Guardians | Essentials v21.1 | ◐ PARTLY: party, place, battle | ✅ a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back (`A` opens its menu); before this fix nobody moved on the map | Run on copy |
| Indigo | Essentials v21.1 | ◐ PARTLY: party, place; starts in English | ✅ a new game starts, in English; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back; before this fix nobody moved on the map | Run on copy |
| Itinerant | Essentials v20.1 | ◐ PARTLY: party, place | ✅ a new game starts; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back | Run on copy |
| Floral Tempus | Essentials v20.1 | ◐ PARTLY: party, place | ✅ a new game starts; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back | Run on copy |
| Awakening | Essentials v17.2 | ◐ PARTLY: party, place; controller works | ◐ PARTLY: its language menu and title filling the screen, a new game onto its first map (the name typed on the phone's keyboard), a walk, the pause menu, a save, quitting and that save loaded back; `BAG`, `DEX` and `GUIDE` fill in, the party not yet seen (on an emulator, not yet a phone) | Run on copy |
| Empire | Essentials v17.2 | ◐ PARTLY: party, place | ◐ PARTLY: a new game, a walk over its first two maps, the pause menu, a save, quitting and that save loaded back; the place, `BAG`, `DEX` and `GUIDE` fill in, the party not yet seen (on an emulator, not yet a phone) | Run on copy |
| Bushido | Essentials v18.1 | ◐ PARTLY: party, place | ◐ PARTLY: a new game onto its first maps (the name typed on the phone's keyboard), a walk, the pause menu, a save and that save loaded back; the place, `GUIDE`, the battle and the party (the creatures its opening battle lends you) fill in (on an emulator, not yet a phone) | Run on copy |
| Insurgence | Original RPG Maker XP player (runs on a newer one) | ◐ PARTLY: party, place, zoom, `WIDE VIEW` | ✅ a new game, a save and that save loaded back; party and place fill in (on an emulator, not yet a phone) | Run on copy |
| GS Vitro | Essentials v16 | ◐ PARTLY: party, place (the companion panel fills on the handheld audit) | ◐ PARTLY: a new game, a walk over its first maps, the pause menu, a save and that save loaded back, filling the screen; the place, `BAG`, `DEX` and `GUIDE` fill in, the party not yet seen (on an emulator, not yet a phone) | Not yet |
| Opalo | Essentials v15/16 | ◐ PARTLY: party, place; starts in English | ◐ PARTLY: a new game, a save and that save loaded back, in English, filling the screen; the place fills in, the party not yet seen (on an emulator, not yet a phone) | Run on copy |
| Realidea | Essentials v15/16 | ◐ PARTLY: party, place; starts in English | ◐ PARTLY: a new game, a save and that save loaded back, in English, filling the screen; the place fills in, the party not yet seen (on an emulator, not yet a phone) | Run on copy |
| Africanvs | Essentials v15/16 | ◐ PARTLY: party, place; starts in English | ◐ PARTLY: its language menu (English picked), its title filling the screen, a new game onto its first map, a walk, the pause menu, a save, quitting and that save loaded back, all with a controller; the place fills in, the party not yet seen (on an emulator, not yet a phone) | Run on copy |
| Reminiscencia | Essentials v15/16 | ◐ PARTLY: party, place; starts in English | ✅ a new game starts, in English; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back | Run on copy |
| Keishou | Essentials | ◐ PARTLY: party, place | ✅ a new game, a save and that save loaded back; party, place, `BAG`, `DEX` and `GUIDE` fill in; a PC save needs `Keishou.rxdata` copied with it | Run on copy |
| Giovanni Origins | Essentials | ◐ PARTLY: party, place | ✅ a new game starts; a save loads onto its map, a walk, its menu, a save, quitting and that save loaded back | Run on copy |
| Phoenix Rising | Its own player | ▶ PLAY ONLY: zoom, xBRZ, clock and play time beside it | ❌ (not RPG Maker) | Run on copy |
| Willpower | Essentials v21.1 | ◐ PARTLY: party, place (as the other v21.1 games; not yet run) | ◐ not checked | Not yet |
| Hearth and Thorn | Essentials v21.1 | ◐ PARTLY: party, place (as the other v21.1 games; not yet run) | ◐ not checked | Not yet |

Another RPG Maker game with a `Game.ini` plays as well, untested. No companion data from a real playthrough of a fan
game exists yet, so treat the wings' tags as expected, not proven.

### What doesn't work yet

- **Switch games** don't play anywhere.
- **3DS games** play on Android in the release APK on Azahar (X as native code only in an APK built with NATIVE 3DS) but haven't been run on a phone there, haven't been tried on Linux, and need a decrypted dump on Windows (an encrypted one says `Encrypted`
  in the game list). Their DEX, MAP, GUIDE and BATTLE tabs aren't there yet.
- **Japanese and Korean DS carts** play, but names you gave (yours and your creatures') show blank in the companion.
- **GUIDE** is thin (wild creatures and the next boss only) on many GBA hacks; their rows say so.
- **The Android app** doesn't read the Game Boy hacks (Gen II Graphics, Brown, translated Green) yet; they play there without the companion.

## What Android needs

Ropeaway's Android app needs **Android 8.0 or newer on a 64-bit (arm64) device**. A 32-bit Android can't install it.

What's enough depends on the kind of game. These are rough guides from what each emulator needs, not measured on
Ropeaway yet: the only devices it has been tried on so far are a Pixel 10 Pro XL and a Legion Y700 (3rd gen), and
upstream PokeDaisy was built on the AYN Thor and Retroid Pocket Duo.

| Kind of game | Runs on | Comfortable on | Notes |
| --- | --- | --- | --- |
| Game Boy, Game Boy Color, GBA (mGBA) | Almost any arm64 phone | Any phone from the last five years | With under 3 GB of memory, or no CPU core faster than 2.3 GHz, the app turns on `LIGHT COMPANION` by itself to stay smooth. |
| Nintendo DS (melonDS) | A mid-range chip with fast big cores (Snapdragon 845 class and up) | Snapdragon 865 / 8 Gen 1 class and up, or a Dimensity 1200 class | DS is the heaviest thing the app runs. Higher `DS RESOLUTION` and fast forward need more. Handhelds with only little cores (RK3568 class) struggle. |
| RPG Maker fan games (mkxp-z / Susanoo) | A recent mid-range phone with 4 GB of memory | Snapdragon 8 Gen 1 class and up, 6 GB or more | The game's Ruby scripts run on one core, so one fast core matters most. Big Essentials games (Reborn, Rejuvenation) are the heaviest. Beta. |
| Nintendo 3DS (Azahar) | Android 10 and a flagship chip (Snapdragon 8 Gen 2 class and up), untested | | In the release APK, as a beta, not tried on a phone yet. An APK built with NATIVE 3DS plays X as native code. |

`FPS / CPU` (Settings, `SCREEN`) shows whether a game keeps up on your device. A device whose GPU is weak for its class
(the Pixel 10's is, for emulation) may need a lower `DS RESOLUTION`.

## What Windows and Linux need

- **Windows 10 or 11, 64-bit** (x86_64). Linux: a 64-bit x86 distribution with SDL2 (the Linux zip isn't tested yet).
- **GB, GBC, GBA and DS games**: any PC or Windows handheld from the last ten years. Shader presets need OpenGL 3.3.
- **3DS games**: a graphics card with OpenGL 4.3 (any PC from the last ten years) and a decent CPU; the first minutes of
  a game can stutter while its pictures are prepared for your graphics card.
- **PC fan games**: Windows, from the game's own folder (not Linux yet). The Android app plays them in beta, from
  `TOOLS` > `FAN GAMES`.

## Install and update

### Windows

1. Download `Ropeaway-<version>-windows-x86_64.zip` from the newest `ropeaway-v` release on the
   [Releases](https://github.com/otherwurld/ropeaway/releases) page. `SHA256SUMS.txt` has the checksums.
2. Unzip it somewhere you can write to (Documents, not `Program Files`). Keep `Ropeaway.exe` and `SDL2.dll` together.
3. Put your `.gb`, `.gbc`, `.gba`, `.nds` and `.3ds` files in `DATA\roms`, or add your own folders with `GAME FOLDERS`
   (a folder of RPG Maker fan games works too). Open `Ropeaway.exe`; the first start walks you through a few choices.

Updates come by themselves: each start looks for a newer release and offers `UPDATE NOW`, `LATER` or `SKIP THIS
VERSION`. An update replaces only the program, never your `DATA` folder (settings, saves, states). Turn the check off
with `SETTINGS` > `CHECK FOR UPDATES`. Desktop builds are a beta, so every release is marked pre-release.

When something goes wrong, `DATA\pokedaisy.log` is the file to attach to a report. The full guide is
[docs/manual/windows.md](docs/manual/windows.md).

### Linux

The same release has `Ropeaway-<version>-linux-x86_64.zip`. It is built with every release but hasn't been tested on
a real machine yet. See [docs/manual/linux.md](docs/manual/linux.md).

### Android

1. On the device, open the [Releases](https://github.com/otherwurld/ropeaway/releases) page and download
   `Ropeaway-<version>.apk` from the newest `android-v` release. Until the first one is out, test builds are on the
   `android-dev-` pre-releases (`Ropeaway-Dev-*.apk`, which installs beside the regular app).
2. Open the file and allow installs from your browser or file manager if Android asks.
3. Open Ropeaway and point it at your ROMs folder. RPG Maker fan games go in `TOOLS` > `FAN GAMES`.

Ropeaway installs beside PokeDaisy rather than over it (its app id is `com.ropeaway.app`). The app checks the
`android-v` releases for updates itself. The full guide is [docs/manual/install.md](docs/manual/install.md).

## OLED handhelds (OneXPlayer 3, Legion Go 2)

An OLED screen doesn't light black pixels at all, so Ropeaway can keep everything around the game dark:

- `SETTINGS` > `SCREEN` > `DISPLAY OPTIONS` > `COLORS` > `OLED`: a little less glare, and the panels round the game go
  true black. With `OLED` (and in every DS game) `BACKGROUND` starts on `BLACK`.
- The companion's wings become near black cards with a faint edge; `DIM COMPANION` darkens them further.
- Against burn in, wings that haven't changed for a minute dim, and they move by a pixel every few minutes.
- `BRIGHTNESS` (80% to 150%) brightens the game itself if the darker look is too dim in daylight.

## Credits and license

Credit to:

- **Lidor Itzhari and PokeDaisy's contributors** for [PokeDaisy](https://pokedaisy.com)
  ([gitlab.com/pokedaisy/pokedaisy](https://gitlab.com/pokedaisy/pokedaisy)): the companion engine, the game data and
  many features. PokeDaisy's own README is kept in [docs/pokedaisy-readme.md](docs/pokedaisy-readme.md); new PokeDaisy
  releases are ported by hand, and `.upstream-version` names the last one.
- **Jeffrey Pfau and the mGBA contributors** for mGBA, the Game Boy and GBA emulator.
- **The melonDS team** for melonDS, the DS emulator.
- **The Citra and Azahar Emulator Projects** for Azahar, the 3DS emulator.
- **rfandango** for Azahar RF, the second 3DS core on Android.
- **mkxp-z's authors, BookerRues9 and urioTV** for the fan-game players (mkxp-z, mkxp-z-android-reworked, Susanoo).
- **Sam Lantinga and the SDL contributors** for SDL2.
- **Every other project** listed, part by part, in [docs/CREDITS.md](docs/CREDITS.md).

The Windows and Linux program, its 3DS and fan-game support and its looks are Ropeaway's own work. Ropeaway is GNU GPL
v3 ([LICENSE](LICENSE)); [NOTICE](NOTICE) holds the license notices, and the attribution PokeDaisy's license asks to
keep:

> Based on PokeDaisy by Lidor Itzhari - https://pokedaisy.com

Pokemon is a trademark of Nintendo, Game Freak and The Pokemon Company. Ropeaway is a fan project, not affiliated with
or endorsed by any of them, and ships no games, game art or console keys.

## Building

```bash
git submodule update --init third_party/mgba third_party/melonds
cmake -S linux -B linux/build -DCMAKE_BUILD_TYPE=Release -DPOCKET_MELONDS=ON
cmake --build linux/build
ctest --test-dir linux/build
```

On Windows build in MSYS2's UCRT64 shell (gcc, cmake, ninja, SDL2) and package with
`python linux/windows/package.py --melonds linux/build/pokedaisy.exe OUT`. 3DS games need `-DPOCKET_AZAHAR=ON` and the
Azahar submodule. The Android app builds with Gradle (`make test-quick` for the everyday check). More in
[linux/README.md](linux/README.md) and [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## How Ropeaway differs from PokeDaisy

| Area | What Ropeaway adds |
| --- | --- |
| Name | The desktop program is **Ropeaway** (window title, menus, `--help`, the welcome screen, its user agent, `Ropeaway.exe`, `Ropeaway-<version>-*.zip`, its Steam tag, and the Ropeaway logo as the program's and the Android app's icon), and its About box sets the PokeDaisy credit in capitals. Releases are `ropeaway-vX.Y.Z` on [otherwurld/ropeaway](https://github.com/otherwurld/ropeaway/releases), starting at 0.1.0; one last `desktop-v` bridge release moves PokeDaisy-named installs over |
| Credits and notices | Credits read "credit to" whom for what: the README, [docs/CREDITS.md](docs/CREDITS.md), the desktop About card and Android's `LICENSES` page. The About card and `LICENSES` also show what is Ropeaway's own work, the copyright, the GNU GPL v3 with no warranty, where the source and the other licenses are, and PokeDaisy's required attribution with its address, as a small notice. Android's line under Settings shows only the version and the links |
| Android app | The Android app is **Ropeaway** too: app id `com.ropeaway.app` (it installs beside PokeDaisy, not over it), versions from 0.1.0 on `android-v` tags of otherwurld/ropeaway (its updater reads only those), the same version number as the Windows / Linux program, released together with it (the root `VERSION` file, `release-all.yml`), `Ropeaway-<version>.apk`, the About line `BASED ON POKEDAISY BY LIDOR ITZHARI`, and no support window (its sites were PokeDaisy's). The APK is arm64 only: a device running a 32-bit Android can't install it. The app looks for a new release when it starts (setup included) and again every half hour while it stays open. Its UPDATE AVAILABLE window shows the release notes as plain text: headings in capitals, bullets kept, and markdown marks and PR numbers taken out. Those notes are the version's own WHAT'S NEW lines and one "On Android" section, not the Windows / Linux commit list or the table of every platform. Every name you see in the app (setup, settings, dialogs, the manual) says Ropeaway; only the credit line names PokeDaisy |
| Fan games on Android | The library's TOOLS > `FAN GAMES` (beta) plays RPG Maker fan games (Pokemon Essentials) on the phone with mkxp-z: its own fan-game library, touch buttons and controllers, the game in its own process. The player's libraries are built by our own workflow from mkxp-z-android-reworked (no JoiPlay). A second player, [Susanoo](https://github.com/urioTV/susanoo), can be picked per game (long press): it shows the party, bag, dex and money of an Essentials game in a side panel and answers the battle menu from it. On mkxp-z an Essentials game runs the desktop's own companion script, and the app shows what it writes in a panel over the game in the look: the wings' party, place and battle (the foe's card, your moves tagged by the type chart), and `BAG`, `DEX` and `GUIDE`, opened with a round button beside the player's menu button (the same see-through look, faded over the picture; a small dot until it's first opened) or a controller's `SELECT` |
| Steady speed on 120 Hz screens | On Android a GBA or Game Boy game no longer races when a 120 Hz screen (the Retroid Pocket Duo's) drops to 60 and comes back, as `EXPAND` can make it do: the game goes back to its own speed at once. From PokeDaisy 1.7.3. |
| The bottom screen swaps by itself | On an Android device with two screens a DS or 3DS game's bottom screen shows the companion while you walk and the game's touch screen for battles, menus and whatever else needs it. L2, or a tab on its left edge, flips it by hand; `SWAP BY ITSELF` (`BY CONSOLE` > `DS` / `3DS`) turns it off. 3DS games had no companion there at all. |
| A second 3DS core on Android | On a device with a Snapdragon `BY CONSOLE` > `3DS` has `3DS CORE`: `AZAHAR`, or `AZAHAR RF`, an experimental version made for its Adreno graphics chip. The saves are the same on both and each keeps its own state. It comes in the app (PokeDaisy downloads it), and a device it can't start on goes back to `AZAHAR` by itself. |
| PC fan games on two screens | On an Android device with two screens a PC fan game's companion fills the second one (party, bag, dex, guide) and the game has the whole main screen; `SELECT` hands the controller to the companion and back. Both players (mkxp-z and Susanoo). |
| Switch companions on two screens | On a device with two screens a Switch game's card says whether it has a companion for the second one. Peanuts Native installs it with the game's build. |
| Sturdier 3DS games on Android | Battle names no longer stay blank, long sessions no longer run the graphics driver out of room, and closing a game, loading a state or turning the screen at a bad moment no longer closes the app. `GAME VOLUME` below 100 is as loud as in other games (it was nearly silent). From PokeDaisy 1.7.3. |
| 3DS resolution on Android | `SETTINGS` > `BY CONSOLE` > `3DS` has `3DS RESOLUTION`: `ORIGINAL` or `2x` to `6x`, `3x` to start with (it was always `2x`). A new pick shows in the next 3DS game you open. |
| Save slots, rearranged and uploaded | On Windows, Linux and Android a save slot can be moved to another slot (the two trade places, saves, names and all, nothing copied) and can take a save file you pick (`UPLOAD A SAVE FILE`, fixed on the way in like `IMPORT SAVE`, GBA, Game Boy and DS), even into an empty slot or one not in play. Home's button just says `Play` |
| Clear every cheat at once | `CHEATS` > `REMOVE` has a `REMOVE ALL` on Windows, Linux and Android, for GBA and DS games: it asks once, then takes out every code of that game, so a big imported list goes in three presses. The `BUILT IN` cheats and other games' codes stay. PokeDaisy 1.7.2 has the same button in its Android app. On Windows and Linux the line that says how an added or imported code went shows on the page again. |
| Update question in the app's look | On Windows and Linux the game list's update question (`UPDATE AVAILABLE`, the download, `UPDATE READY`) is a card in your app look over the library, not the old pixel box: the answers are buttons you can pick with the D-pad or click, and a rope runs along the card while the update downloads. |
| Resume 3DS games | `RESUME GAMES` now covers 3DS games on Windows and Linux too: leaving one keeps its exact moment (`DATA/states/<game>.resume.ss`), and the next start asks `CONTINUE` or `START FROM SAVE` (`ASK`) or drops you straight back (`INSTANT`). Your save is never touched; a save that is newer, or an `AUTOSAVE` that is further on, wins. `NATIVE 3DS` keeps no such place. Android's 3DS player already kept one. The idea follows [FullDex](https://github.com/mamesj/fulldex). |
| Repacks stay originals | The library no longer calls a copy of an original game a romhack because it isn't the cart byte for byte. On Android a collection's repack of FireRed or Emerald (trimmed, or patched to save without the cart's chip) is the original, as the companion already read it; on Windows and Linux a file named with a revision (`Rev 1`, `v1.1`) is too. PokeDaisy 1.7 made the same point |
| Play order and Originals tabs | Home's category row on Windows, Linux and Android has a `Play order` tab (your games in the play order in use, a shelf a phase on a band of its colour, covers numbered, each phase's progress and reason, opening on the game you're playing with what comes next, and `Order` to switch orders) and an `Originals` tab in three looks: `Plain`, `By generation` (oldest first, "N hacks built on it") and `Complete` (adds the main series games you don't have, faded). `Sort by` gains `Release`, `Group by` gains `Generation` and `Phase`. |
| ES-DE on Android | Home > `TOOLS` > `EXPORT TO ES-DE` writes every game's name (hacks too, known from their files), description, author, year and cover into ES-DE's own folder, filling only what ES-DE lacks, with a backup of each game list. `UPDATE ES-DE` (Settings > `FOLDERS`, or `KEEP IT UPDATED` after an export) does it by itself after every library scan. Where ES-DE has no setup files yet it adds Ropeaway as its player for Game Boy, Game Boy Color, GBA and DS. Ready setup files and a guide are in [docs/es-de](docs/es-de/README.md). |
| Android games on Home | On Android, the games installed on the device (the apps Android marks as games) are tiles on Home with their own covers and an `ANDROID` tab; tapping one opens it in its own app, and time there counts toward `PLAY STATUS`. They are found again each time Ropeaway opens, without the internet. Settings > `LIBRARY` > `ANDROID GAMES` turns them off. |
| PC games on Android | Home > `TOOLS` > `ADD PC GAMES` takes the PC's name and its games, one a line, and makes a tile for each with a `MY PC` tab; `PLAY` hands the game to Artemis by name (its shortcut screen wakes the PC and starts it on Apollo, Vibepollo or Sunshine), and the time counts toward `PLAY STATUS`. |
| Home screen mode | Settings > `LIBRARY` > `HOME SCREEN MODE` (Android) makes Ropeaway the home screen: game shortcuts other apps pin (GeForce NOW shortcut makers, Artemis) become Home tiles with a `CLOUD`, `MY PC` or `ANDROID` tab, games open in their own task, and `TOOLS` > `ALL APPS` lists every app with Android's settings first. |
| Systems on Home | Settings > `LIBRARY` > `SYSTEMS ON HOME` (both apps) picks which systems' games the library lists, a switch each: GB, GBC, GBA, DS, 3DS and PC fan games, and on Android Switch, Android games, games on your PC and GeForce NOW. A system turned off leaves every tab and search; no file is touched. |
| Switch games on Android | Home lists the Switch games Peanuts Native plays and hands each one to your own Peanuts Native app, which builds it once and plays it natively, then returns to Ropeaway. Its minutes count toward `PLAY STATUS`. |
| Play status | Every game has a status, `NEW`, `UP NEXT`, `PLAYING`, `ON HOLD`, `DONE` or `DROPPED`, picked from its menu (`STATUS`) on Windows, Linux and Android and shown as a tag on Home's cards. An hour of real play (idle time on a menu doesn't count) with 3 caught moves `NEW`, `UP NEXT` or `ON HOLD` to `PLAYING`; entering the Hall of Fame moves it to `DONE`. It's kept in `ropeaway-status.txt` beside the games, so a synced games folder carries it to every device (newest change wins, sync conflict copies merged). |
| What works in each game | A game's menu on Windows and Linux has a `WORKS` row under `COMPANION`, and Android's `INFO` a `WORKS` line: the game features found in the ROM itself (`EXPAND`, `AUTO-RUN`, `INSTANT TEXT`, `REUSABLE TMS`, `DAY AND NIGHT`). Inside a game, every setting that shows `N/A` says why on the line under it, on both apps. |
| Game info | Every supported game, hacks and PC fan games included, has a built-in entry (`gamedata/info/games.toml`, our own words): region, creator, version, starters, a few sentences, how hard, which creatures and tags. Home's card shows it on both apps, and the build fails when a supported game has none. A data pack can add or fix entries without a release (`info` entries, 0.4.12 on). |
| Game menu on Android | On Home in a Ropeaway look, a controller's `X` opens the game's menu (as on Windows) and a line along the foot lists the buttons (`Y` Settings, `START` Search, `SELECT` View, `L` / `R` Category). The menu, and the pick-lists, questions, Rename and Search over Home, are the look's cards (no more pixel PokeDaisy pop-ups), walked with the D-pad, `A` and `B`; the focus goes back to the game when they close |
| Fuller battle wings | `BATTLE WINGS` fills both wings (its text sized to the wing's width, so whole names fit on 16:10, 16:9 and Steam Deck screens too): the left one lists your whole party (name, level, kinds and HP, the one fighting framed), your fighter (HP, ability, item, stat changes) and both speeds as bars; the right one has the foe with what it's weak to, shrugs off and isn't hurt by, your moves and a catch bar. All six details start on. `SAME AS OVERWORLD` with `OVERWORLD` on `WINGS` now fills the wings the same way in a battle, and on Android a battle's wings use the finer text of the overworld's, so whole names and both kinds fit. Windows, Linux and Android |
| Battle boxes in GBA, Game Boy and DS games | With `BATTLE` on `FULL SCREEN CARDS`, a GBA or Game Boy battle no longer has four cards on its corners. While the game waits for you, a panel sits exactly over the game's own text box: `FIGHT`, `BAG`, `POKéMON` and `RUN` as four big buttons, then your moves as boxes tinted by their kind, each saying `Super effective`, `Effective`, `Not very effective` or `No effect` against the foe, with its PP and, on the one the game's cursor is on, the damage range. A small tag under the game's foe box shows the foe's kinds and a wild one's catch chance, and is there only while the foe and its box are fully on screen: not as they slide in, nor after a faint or a catch, nor over the bag. The panel follows a controller through the game's own cursor, goes away while the game talks, and `HIDE CARDS` leaves a clean screen. In HeartGold, SoulSilver and Platinum on Windows and Linux, the band along the bottom of one screen play shows the same boxes. With `BATTLE` on `BATTLE WINGS`, the wings' `MOVES` turns into the same buttons and tinted move boxes. Windows, Linux and Android |
| Companion views on Android | One screen held sideways, Android's `COMPANION VIEW` has the desktop's four views for GBA and Game Boy games, picked from drawn miniatures: `BATTLE WINGS` (a battle puts the party and the battle in wings beside the game), `GAME ONLY`, `WINGS` (party on the left, map or battle on the right, all the time, with a line of facts above and below the game) and `FULL SCREEN`, with `WING ROOM`; the game sits at a whole-number scale between the wings, and `DISPLAY LAYOUT` (R3) steps all four. The old window and full-screen switches move over to it |
| Layout per console and game | `LAYOUT FOR`, right above `COMPANION VIEW` on both apps, keeps the view at `GLOBAL`, a console's profile (GBA, GB/GBC, NDS, and FAN RPG on the desktop) or `THIS GAME`; the most specific one wins, and `FOLLOW ... AGAIN` lets a level go. On the desktop `COMPANION VIEW` leaves `THIS GAME ONLY` (a game's own view moves over once) |
| Ability texts | The DEX's `INFO` lists each ability with what it does, and battle `INFO` (and `BATTLE FOCUS`) says what the foe's ability does, on both apps: the game's own words read from your cart by ability id, so a hack that changed an ability shows its own text. PokeDaisy opens them in a pop-up on Android; Ropeaway puts them on the page, with no new button, on Windows, Linux and Android alike |
| Item icons in Ruby-based games | Ruby, Sapphire and their hacks (Light Platinum, Ruby Destiny) have no bag icons in the cart, so the bag, the field HUD and the quick menu showed bare counts. Both apps now borrow items 1 to 348's icons from a retail Emerald, FireRed or LeafGreen in your game list (the same items in every Gen 3 game), read from your own ROM, nothing bundled. On Android the search no longer stops at the first game with a FireRed or Emerald header (most hacks keep one), which left Light Platinum blank; both apps now try an untouched retail cart first, then any whose whole icon table reads. Crown, which points every item at one blank picture, borrows too, and Investigations: Turnabout at Sea and Super Emerald read their own icons again (their table sat 4 bytes off). |
| BAG's TMs and HMs | On both apps each TM and HM row names its move after the number (`TM24` and the move), and an open one shows the move's type, `PHYSICAL` / `SPECIAL` / `STATUS`, power, accuracy and PP, and `ABLE` / `NOT ABLE` / `LEARNED` for the party. Each game family keeps its own machine list (the GBA games' 58, the DS games' 100 and 101, Unbound's and Radical Red's own 128, a DS hack's from its cart), so a number teaches the right move per game; it used to show the move only in the original GBA games on Android, and no move on Windows and Linux |
| DS wings on Android | A DS game on one screen held sideways gets the desktop's two other `DS LAYOUT`s: `WINGS` (the game centred, your party in the left wing and your trainer's facts in the right, the touch screen floating in when wanted) and `TOUCH PIECES` (HeartGold, SoulSilver and Platinum's battle buttons lifted into the wings one by one, any other touch screen cut in two halves there). `TOUCH IN WING` shows the party and trainer in its wings too, `WING ROOM` sizes them, and R3 goes past layouts that would look the same on your screen |
| Nuzlocke level cap | The `NUZLOCKE` tab on both apps has a `LEVEL CAP` row: the next unbeaten boss and the top level on their team. When a team member is past it, the row turns orange and says how many are, and each one's level turns orange with how far over it is. It shows whether `SETTINGS` > `GAMEPLAY` > `LEVEL CAP` is on or not (that one still colours `PARTY`). The idea comes from FullDex |
| Faster game list | The desktop host keeps what it learns about each game (a ROM's header, an archive's game, a PC game's title) in `library-cache.txt` beside its settings, with the file's size and date, so opening the list again looks at far fewer files; a changed file is read again and the list itself is never cached. Switching category or sort no longer re-reads every game. On a controller `LT` / `RT` step the view back / on (Windows and Android; `SELECT` still goes on), while `LB` / `RB` change the category |
| Game names without build words | The list drops a build's words at the end of a name on both apps: `Ash Gray Fork Bug Fix` shows as `Ash Gray` (its version stays on its info, and `Rename` still sets any name) |
| Easier to read summary | A Pokémon's summary is easier to read on both apps: its type chips and move type tags are as big as the text beside them, words on pale types (Ground, Ice, Steel...) are dark instead of white, labels such as `HP`, `PWR` and `PP` are grey so the numbers stand out, and on Android the summary opened over the game sits on a nearly solid panel with the game dimmed behind it. |
| Clean font | `FONT TYPE` has a built-in `CLEAN` choice on both apps: the companion's words, the Pokémon summary included, in Atkinson Hyperlegible instead of the pixel font, for anyone who finds the pixel letters hard to read. On Android it's a new row under the screen settings; on Windows and Linux it's under `MY LOOK` and `CUSTOMIZE`. |
| Every window in the look | In a Ropeaway look the windows over Home and Settings are the look's cards on Android (game info, Patch a ROM, the update and What's new windows, the EXPAND and battle-style notes), and on Windows the game's menu, its pages and a dropped patch's Patch a ROM are too: no pixel PokeDaisy windows left there |
| Cover art on Android | Setup's cover art step gives each service its own card: what it's for, a full-width key box (hidden, with `Show` and `Paste`), `Get a free key`, and whether the key is saved; `Next` saves a typed key. The library also uses your own `boxart` folder beside your games (the picture named as the game file or the game, matched as on Windows), ahead of every cover found online, and picks it up on every scan without a Refresh. Covers are SteamGridDB's tall 2:3 in every view on both apps' home screen, and other art shows whole instead of cut |
| Menu scale | `MENU SCALE` (both apps, `90%` to `150%`): the home screen, menus and settings bigger or smaller; the top bar keeps to the screen and the game's card stacks when room runs out. A phone's home screen starts a tenth larger than before. |
| Data packs | `DATA PACKS` (both apps, on at first): a signed file of game data downloaded from the repository's `datapacks` branch, so a hack that only needs data works without a new release. Built-in data always wins; a new pack is used from the next start ([datapacks/README.md](datapacks/README.md)) |
| GBA hacks on Android | The Android app reads the GBA hacks Ropeaway added on the desktop (Saiph, Sors, Dreams, Crown, Liquid Crystal, Elysium, Rhythm, Ceruleum, Tourmaline, Crestfall and more, 54 builds) with the same game data, reading the names of the ones that keep them in the cart from your cart as Windows does (`RomText.kt`, a port of `pd_rom_text.c`): the desktop's list of them (`3ds/core/pd_game.c`) is turned into the app's (`DesktopHacksGen.kt`) by `make gamedata`, so the two can't drift apart. MWisBest's Emerald fix reads as Emerald. Their one-press picks work where the desktop's do (the battle cursors of their config) |
| Platforms | A Windows build of the desktop host (one zip for GBA, Game Boy and DS), Linux zips (DS too), self-updates and `ropeaway-vX.Y.Z` pre-releases |
| Nintendo DS | melonDS, `DS LAYOUT` (one screen, picture in picture, stacked, side by side, large + small, wings, touch pieces), `TOUCH WINDOW` (the touch screen in a window of its own, for a second monitor), touch by mouse, finger or controller, rewind, time of day and Berry Pots |
| Companion on one screen | `COMPANION VIEW`: `BATTLE WINGS`, `GAME ONLY`, `WINGS`, `FULL SCREEN` (battle cards in the look over a full-screen game), with redesigned wing cards; `COMPANION OPENS AS` (both apps): `SIDE PANEL, RIGHT` (the game moves aside and shrinks, nothing covers it), `SIDE PANEL, LEFT`, `OVERLAY`, `FULL SCREEN`, `SECOND SCREEN` (the companion on another display all the time, desktop) |
| Screen | `DOCKED` for a TV or monitor (its own DS layout and UI SIZE, `TV SAFE AREA`, a right stick stylus), `SHARP` / `xBRZ`, RetroArch `.slangp` shader presets (`SHADER` > `PRESET`), `HANDHELD` / `OLED` / `BACKLIT` / `VBA` colours, a per-game `LOOK`, `BRIGHTNESS`, black backgrounds and bezel bars, full screen, `ORIENTATION`, 4K and high DPI screens (crisp `SHARP` / `xBRZ` at 4K, `xBRZ` smoothing the wings' creatures at full resolution and the default on a 4K screen's first start, a window and UI that follow Windows' display scale), and `EXPAND` with zoom in more FireRed, Emerald and Ruby hacks than PokeDaisy has it in (Aesthetic Red, Saiph, Saiph 2, Sors, Rhythm 1.7.0, Team Rocket: Jessie & James, Crown, Crystal Advance Redux, Anime Version, Tourmaline, Emerald Extended Cut, Epsilon Emerald 1.0.6, Light Platinum, Ruby Destiny, Modern Emerald, Petalburg Dynasty, Dreamstone Mysteries, Mu Magma, Wishes of Tomorrow, Investigations, Crestfall, Generation 3 Evolved, Team Rocket Dragonsden 1.5, Heart and Soul Legends, Orange Islands, Adventure Red Chapter, Ceruleum, Spirits of the Storm, Super Emerald) |
| Screen rows only where they work | SETTINGS shows a display or layout row only for the games it works in, on both apps (`3ds/core/pd_screen_rows.h`, `ScreenRows.kt`, same ids). A game's own SETTINGS: no `GAME TOUCH` in a Game Boy or GBA game on Windows and Linux; on Android `ZOOM`, `AUTO ZOOM IN` and `LOOK AROUND` only while `EXPAND` is really in use, `OVERLAY` only where the frame is drawn, `SMOOTHING` not for a DS game drawn at `2x` and up, `WING ROOM` only while the wings can show. Android's library Settings shows the DS rows once the library has a DS game and `3DS LAYOUT` once it has a 3DS game. Hidden rows keep their values. Also fixed: a DS or 3DS game on Windows and Linux no longer starts with the last Game Boy or GBA game's `FILTER`, `GRID` and `BRIGHTNESS`; `WING ROOM` `AUTO` starts a DS game's `ZOOM` from the room it picked; the native 3DS player on Android honours `SINGLE SCREEN` |
| Richer side wings | `OVERWORLD`'s wings show each party member's full name, kinds, level and HP, and three new cards: `NEXT LEADER` (team and badges), `WEAK TO` (the party's weak spots) and `DEX` (caught and seen). `QUICK SET` picks a ready list of details (`EXPLORER`, `NUZLOCKE`, `COLLECTOR`, `MINIMAL`). A map-less game puts the cards in the map's place. Windows, Linux and Android (`pd_overworld.c`, `CompanionWingPanes.kt`) |
| DS games widen and get their battle band on their own | On Android, a DS game `EXPAND` knows (Black, White and the others) now opens in `EXPAND` when `ASPECT` follows `AUTO` and the screen is held sideways, as GBA games already did and the Windows program already does. A DS battle's band (`FIGHT`, `BAG`, `POKéMON`, `RUN` and the foe's card) shows with `FULL SCREEN CARDS` even when `BATTLE BUTTONS` is off. |
| START menu on the side | Zoomed out in a GBA game, the game's own START menu no longer floats in the middle of the screen: it moves to the screen's right edge, drawn bigger by whole pixels, and the map shows where it was. The view stays zoomed out while it's open. With `AUTO ZOOM IN` off, every box the game draws over the map moves the same way (PC and shop menus, `YES` / `NO`, the save card to their side's edge, the text box along the bottom). With `AUTO ZOOM IN` off that happens even with `MENU ON THE SIDE` off, and with it on, boxes the view doesn't pull in for (Light Platinum's Pokemon Center, its PC menu) move too. The boxes keep clear of the HUD: the text box right above its bar, a menu right below its minimap, a little smaller where it has to be (`pk_wide_side_hud`). `MENU ON THE SIDE` (on by default) in the `SCREEN` group, on Windows, Linux and Android (`pk_wide.c`, `pk_wide_side_menu`) |
| DS achievements tab | The desktop's DS companion has `CHEEVOS` (under `MORE`, or on the bar from `TAB BAR`), as Android's DS games and the desktop's GBA games do: the set, `FILTER` and `LEADERBOARDS` from RetroAchievements, driven with the D-pad (`companion_ui.cpp`'s `set_achievements`) |
| Skip animations and slow speed on Android | Android's `GAMEPLAY` gets `SKIP ANIMATIONS` (the game's own `BATTLE SCENE` kept `OFF` in FireRed, LeafGreen, Emerald, Ruby and Sapphire), and `SPEED OPTIONS` gets `SLOW SPEED` (0.75x, 0.5x or 0.25x) with a `SLOW TOGGLE` hotkey, as on Windows and Linux. |
| Rumble on Android | Android's `SETTINGS` > `CONTROLS` gets `RUMBLE` (off at first): controllers buzz as a battle starts and harder for a shiny foe, as on Windows and Linux; a handheld's built-in controls use the device's motor. |
| Modern Emerald's DEX on Android | Modern Emerald gets its `DEX` tab on Android too: its 215 Hoenn and 432 National with SEEN / OWN, and `EVOLVE` (in the game's own evolution numbers), `AREA` and `MOVES` on each entry, `MOVES` following the save's POKéMON MOVEPOOL setting, as on Windows and Linux. |
| LEVEL UP ALL on Android | Monomyth's `GAMEPLAY` gets `LEVEL UP ALL` on Android too: the party, the PC or both up to the highest level you own, the next boss's top level or a level you pick, with level evolutions on the way and `SKIP THEM ALL` / `ASK FOR EACH` for new moves, as on Windows and Linux (Monomyth 1.0, 1.1 and, on Android, 1.2). Achievements pause until another game opens. |
| SHINY ODDS in Gold, Silver and Crystal | `SHINY ODDS` works in the original Gold, Silver and Crystal (every language) on Windows, Linux and Android: a wild foe picked at the chosen odds gets the shiny hidden stats before its battle shows it, with its gender kept and its stats worked out again the game's way. The roaming legends and the letter Pokémon are left alone. |
| SHINY HUNT on Android | The companion gets the `HUNT` tab (under `MORE` until a hunt is going) and the `HUD`'s hunt count, as on Windows and Linux: `ENCOUNTERS`, `RESETS`, `EGGS` or `BY HAND`, with odds, play time, phases and earlier hunts per game. A shiny met ends the hunt, stops fast forward, and `LOAD STATE`, `SOFT RESET` and `RESTART GAME` wait a moment so a slip can't lose it. |
| MISSIONS on Android | The companion gets the `MISSIONS` tab (`QUESTS` in Odyssey), as on Windows and Linux: the game's own mission log or quest menu in Unbound, Lazarus, Super Mariomon and Odyssey, read from your save, its words from your ROM, with a filter and each mission's checklist or count. |
| HOME on Android | The companion gets the `HOME` tab, as on Windows and Linux, and opens on it: a status bar, your party, the map, your trainer numbers and a row of shortcuts on one page, with SETTINGS > `HOME TAB` to pick its cards and shortcuts. |
| Game Boy language carts on Android | Red and Blue in German, French, Italian and Spanish, and Gold, Silver and Crystal in French, Italian and Spanish get the companion on Android too: party, bag, dex and battle, with names in the cart's own language. They used to play only. |
| Black 2 hacks' own DEX on Android | Moon Black 2, the Redux builds and retail Black 2 / White 2 share a cart code, and Android kept the DEX pages, evolutions and icons of whichever one you played first. Each one now gets its own, read from its cart, as on Windows and Linux. |
| THIS GAME ONLY on Android | The companion's SETTINGS > APP gets `THIS GAME ONLY`, as on Windows and Linux: the running game keeps its own settings, and your other games keep your usual ones. |
| MY LOOK on Android | Settings gets `MY LOOK`, as on Windows and Linux: your own picture behind Home and Settings (`APP BACKGROUND`) and behind the companion (`COMPANION BACKGROUND`), and themes of your own (`CREATE A THEME`, `ADD A THEME` from a Windows theme file, `EXPORT`). Own fonts stay Windows-only for now. |
| CUSTOMIZE on Android | Settings gets `CUSTOMIZE`, as on Windows and Linux: `THEME`, `DARK MODE`, `FONT TYPE`, `MENU SCALE`, `APP BACKGROUND` and `COMPANION BACKGROUND` one page at a time, each pick shown at once, then `ALL SET` lists what changed with `KEEP IT` and `UNDO ALL`. `APP BACKGROUND` in `MY LOOK` can now hide your picture (`DEFAULT`) without removing it. |
| HALL OF FAME on Android | The companion gets the `FAME` tab (under `MORE`), as on Windows and Linux: each game's record keeps itself up to date (badges, `GUIDE` bosses, caught, play time, `DONE` percent, the team) and notes the day a save becomes champion, with a notice over the game. `EVERY GAME` lists the rest, newest first. Records use the desktop's file format; the champion picture is desktop only for now. |
| JOURNEY on Android | The companion gets the `JOURNEY` tab (under `MORE`), as on Windows and Linux: a timeline the save writes as you play, a line for each badge, `GUIDE` boss, new catch, shiny that joins the party, `NUZLOCKE` partner that falls and becoming champion, newest first, with chips that keep one kind. It uses the desktop's file format. |
| WEEKLY CHALLENGES on Android | The companion gets the `WEEKLY` tab (under `MORE`), as on Windows and Linux: the same weekly file, downloaded at most every six hours, each challenge with its rules, `START`, a bar, `DONE` or why it ended early with `TRY AGAIN`, counted from `JOURNEY`'s lines. `SETTINGS` > `APP` > `WEEKLY CHALLENGES` turns the tab and the download off. |
| COLORS on Android | `SHADERS` > `GBA COLORS` becomes `COLORS`, with the desktop's choices: `ORIGINAL`, `HANDHELD` (what `GBA COLORS` on was, kept), `OLED`, `BACKLIT` and `VBA`, the same colour maths as on Windows. RetroArch `PRESET` shaders and the old `SUBPIXEL` mask stay desktop only. |
| COLLECTION on Android | `TOOLS` > `COLLECTION`, as on the desktop: every party and PC Pokémon in the saves the save editor reads, in one list with `SEARCH`, a game pick, `SHINY ONLY` and `SORT`; `OPEN` opens that save in the editor on the Pokémon picked. Read only. |
| Hidden games page on the desktop | `SETTINGS` > `LIBRARY` > `HIDDEN GAMES` on Windows and Linux lists every game and folder hidden with `HIDE` / `HIDE FOLDER`, each with `SHOW`, and `SHOW ALL`, as Android's page does; the row counts them (`hidden_games_screen`) |
| DS wings' clock and plant pots on Android | Android's DS `WINGS` facts now show `CLOCK` (the game's time of day) and, in HeartGold and SoulSilver once you carry the plant pots, `POT 1` to `POT 4` with the berry, its stage, the time left and `DRY`, as the Windows and Linux wings do. |
| Unlit screen on the desktop | `UNLIT SCREEN` (off at first) under `FILTER` on Windows and Linux, as on Android: the first GBA's unlit screen, white as its grey green backing and dark pixels casting a soft shadow down and right. A mask made from each frame and multiplied over the game (`linux/unlit.c`), under any `FILTER`, for GB and GBA games |
| Click sound on the desktop | `CLICK SOUND` (on at first) in the companion's `SOUND` group on Windows and Linux, as on Android: companion buttons play the game's own menu click (SE_SELECT), rendered once per GBA ROM on FF MUSIC's second core into `DATA/sfx` (`ff_music.c`'s `render_click`, `click_sound.c`); a game without its own borrows the newest one. Not on the `BATTLE` tab's buttons, which press the game's |
| Battle style on the desktop | `BATTLE STYLE` (`GEN 4` at first) in the companion's `COMPANION` group on Windows and Linux, as on Android: `GEN 5` draws the `BATTLE` tab's controls as the fifth generation's touch screen (the ball with `FIGHT!` on its band, round `BAG` / `RUN` / `POKéMON` plates, move plates edged in their type's colour, the dark party screen), in the shared companion (`pd_ui_battle_gen5.c`), with the same taps. Game Boy games keep their own boxes. |
| Mute in one press | A speaker on the companion's tab bar (both apps, before the gear) and a `MUTE` tile in the quick menu (both apps, DS games on Windows and Linux too) flip `MUTE GAME` without opening Settings; Windows and Linux now have the `SOUND` group (`GAME VOLUME`, `MUTE GAME`) in the companion's Settings, and DS games there follow it |
| Another Repel when one wears off | When the HUD's `REPEL STEPS` count runs out and your bag has another, a card asks `USE ANOTHER ...?` once the game's own message closes, offering the same kind (or the weakest you hold). `A` or a tap on `USE ONE` uses it, `B` or `NOT NOW` skips it. Both apps, wherever the quick menu's `REPEL` works; turning off `REPEL STEPS` turns it off. The idea comes from FullDex |
| Heal from the bag | The companion BAG's healing items, status cures and PP items have `USE` with a party pick showing each Pokémon's HP and status, and `APPLY TO ALL` (one each on those that need it, the count said first); an item nobody needs is greyed out. Both apps, in FireRed, LeafGreen, Emerald and their hacks, and on the DS in Platinum, HeartGold and SoulSilver, outside battle |
| Quick menu FLASH and ROD on Windows and Linux | The desktop quick menu now has Android's `FLASH` (while a party member knows it, greyed out where it isn't dark; FireRed, LeafGreen, Ruby, Sapphire and Emerald) and `ROD` (the bag's best rod, wherever `BIKE` works) tiles, and lists every action in Android's order |
| Default hotkeys | Both apps start with L3 `COMPANION`, R3 the new `DISPLAY LAYOUT` (the next `COMPANION VIEW`, `DS LAYOUT` or 3DS layout; two screens on Android swap), L2 `ZOOM TOGGLE` (the touch screen in DS and 3DS games), R2 `FF TOGGLE`, and `SELECT` + the D-pad for zoom and FF speed. An install from before moves those buttons to them once; other hotkeys stay |
| Same hotkeys in every console | On Windows and Linux the hotkeys do the same jobs in GBA, DS and 3DS games: `SELECT` waits to see if you meant a combo (it no longer reaches a DS or 3DS game along with `SELECT` + R), `SELECT` + L2 / R2 step the layout, `SELECT` + R3 (C) swaps a DS or 3DS game's screens, `SELECT` + Right / Left change the fast forward speed there too, K opens the companion (both apps), and Guide or Escape in a 3DS game asks for a second press before it leaves |
| Companion by controller on Android | On one screen, `X` on the field (`GAME BUTTONS` > `TO COMPANION`) opens the companion over a GBA or Game Boy game with the buttons on it and closes it again, as the desktop's `X` does, beside the `L3` hotkey; with a controller connected a row along the companion's bottom names each button (`L R` tabs, `D-PAD` move, `A` pick, `B` back, `X` close) |
| Controls | Hot plugged controllers (several at once), `NINTENDO` / `XBOX` layouts, hotkeys for paddles and extra buttons, touch and mouse, rumble |
| Games and saves | `APP THEME` (Ropeaway's own `STICKER`, the default, `HANDHELD` and `NIGHT TRAIL`, offered by `GET STARTED`'s `PICK A LOOK`; the older themes are gone), a box art game grid, your own game folders with saves beside the games, ten state slots, instant resume, `SWITCH GAME` and a `WHERE WAS I` recap, per-game settings, `EDIT SAVE` |
| PC fan games | RPG Maker fan games (Reborn, Tectonic, Fire Ash, Insurgence, ...) played full screen on Windows with the wings beside them, `LT` / `RT` camera zoom, `WIDE VIEW` on the map, `L3` fast forward and instant text, `BUTTON LAYOUT` deciding the confirm button, the controller pressing the game's own keys in games that only read the keyboard, the controls shown under the picture (`CONTROL HINTS`), and the game put back (and given the controller again) after switching windows or a resolution change; Phoenix Rising (its own player) gets xBRZ from its real pixels, gliding zoom with right stick pan, the left stick as the D-pad, and the clock and play time beside it |
| Nintendo 3DS | X, Y, Omega Ruby, Alpha Sapphire, Sun, Moon, Ultra Sun and Ultra Moon (and the Mystery Dungeon games Gates to Infinity and Super Mystery Dungeon, with no companion) from your own decrypted carts on Azahar (X, Y, Omega Ruby, Alpha Sapphire, X / Y Legacy, Rising Ruby, Sinking Sapphire, Sun, Moon, Ultra Sun, Ultra Moon and Prismatic Moon with the companion's PARTY and BAG, named from the cart), both screens in eight 3DS layouts (TOUCH IN WING and WINGS keep the top screen centred with the party and trainer beside it; a `3DS LAYOUT` picker in Settings) with SWAP SCREENS, the touch screen under the mouse or the right stick's stylus, a DOCKED layout, save states, fast forward and SHADER / COLORS (a build with `POCKET_AZAHAR`; the rest of Android's companion and ZOOM still to come) |
| 3DS games on Android | The Android app plays the 3DS games the desktop does (X to Ultra Moon, the Legacy and Rising Ruby / Sinking Sapphire hacks, Prismatic Moon, the two Mystery Dungeon games) on Azahar, from your own decrypted `.3ds` / `.cci` carts: PokeDaisy 1.7's n3ds module, a beta in the release APK, not yet checked on a device (a player that can't start on a device says so on the 3DS card and touches nothing else). Both screens (a second display, or one screen laid out by its own `3DS LAYOUT`, `SINGLE SCREEN` included, as GBA and DS games honour it: the desktop's eight, `WINGS` with the party and trainer read from the game, `R3` for the next one), touch, `GAME BUTTONS`' DS map, the circle pad on the left stick, `SHADERS` (FILTER laid over both screens, SMOOTHING as Azahar's texture filter) and the `STATUS BAR` from the GBA and DS settings, a menu with a state, the save beside the game (handed to Azahar before the boot and taken back, backed up both ways), a `3DS` quick view in the library, and the companion panel (`COMPANION` in the game menu or the hotkey, where `COMPANION OPENS AS` says, the game running on under it: `PARTY` and `BAG` read from the game, the desktop 3DS companion's `GAME`, `TRAINER` and `PLACE` in its settings, `DEX`, `MAP` and `GUIDE` saying they aren't read yet) |
| Library finds fan games and 3DS carts (Android) | A fan game in a linked ROMs folder (up to two folders down, as `FAN GAMES` > `Play from a folder` finds them) gets its own tile in the main library, tagged `Fan game`, under a `FAN GAMES` quick view, with its `Game.ini` title and its own title screen or icon; a tap plays it where it is on the fan-game player, never copying it. A `.3ds` / `.cci` that can't play here is listed too, tagged with why (`Europe cart` and the like, `Needs Android 10`, `No 3DS player`, `Unzip it`, `Encrypted`), and a tap says why in one sentence. An update checks 3DS carts and zips cached by an older version again once (NEW tag) |
| Fan-game wings (Android) | A fan game with the companion on mkxp-z is laid out as on Windows: `Wings` (the default) puts the game between two wings, the party on the left and the place, quick info and the battle's foes on the right, sized by the desktop's rule (as tall as a phone's screen, a little smaller on a tablet); `Full screen` fills the screen on the map and brings the wings back in a battle; `Panel only` is the earlier panel alone. The companion's `VIEW` row and the `DISPLAY LAYOUT` hotkey (`R3`) pick them, kept for every game (NEW tag) |
| Fan games list keeps up (Android) | `FAN GAMES` rescans its folders every few seconds while the list is open, so a game copied in with a file manager or over USB shows up and a deleted one goes away without leaving the list; tapping a game whose folder is gone says so in a sentence instead of starting the player on a raw "Failed to set current directory" (NEW tag). The same goes for a fan game's tile in the main library |
| Fan-game companion before the first party (Android) | Early in an Essentials fan game, before the story gives you anyone (Empire, GS Vitro, Realidea, Opalo and others), the companion's `PARTY` page shows the place you're in with its wild ones and `No party yet`, and the left wing says `No party yet`, instead of `Waiting for the game` while the game already reports |
| Save sync | `SYNC FOLDER` (both apps: `SAVES` on the desktop, `FOLDERS` on Android): saves kept in a folder Syncthing or a cloud drive syncs, the same files on every device, sent when a game closes, a newer synced one offered (yours backed up first) when it starts |
| Second screen | `SECOND SCREEN` on the desktop: `PARTY`, `BAG`, `GUIDE` and the battle card on a phone or tablet's browser on the same network (a QR code to open it), in Game Boy, GBA and DS games, read only, no account |
| Light Platinum's Pokédex entries | Light Platinum gave its creatures new dex numbers but left each entry where its creature's old slot was, so the game's own dex page showed another creature's text, height and weight. Both apps now put the entries in the hack's order when the game starts, in memory only (the ROM file and your save never change), and the companion's `DEX` reads each creature's own entry. The 25 creatures the hack wrote no entry for get the game's "newly discovered" page |
| Follower and Pokémon looks by name | Android's `FOLLOWER` and `PLAYER LOOK` Pokémon pick the creature by its name in the game, not the hack's own dex number, so hacks that number their dex their own way (Light Platinum, Glazed, Amethyst, Too Many Types 2) or put other creatures in old slots (Let's Go, Elysium, Odyssey, Ceruleum) show the right one. When the lead has no sprite, `IF NO SPRITE` under `FOLLOWER` has the highest-level Pokémon that has one walk instead (the default) or nobody |
| Play | Level cap, low PP warning, power profiles (`PLUGGED`, `BATTERY`, `DOCKED`), `CHEATS` on the desktop |
| Games | A [game support](#game-support) table comparing Windows, Linux and Android, with what Android needs for each kind of game |
| Pinned game buttons | The companion's `SETTINGS` keeps `CLOSE GAME` and `RESTART GAME` pinned at the foot of the window on both apps, always in view, instead of at the end of the scrolling list |
| HUD panels beside the player (Android) | With the `DOCK` layout, the HUD's `WILD` and `BAG` panels open at the left edge above the bar, not in the middle, so a `WILD` list left up with `KEEP OPEN` never covers your character while you walk. |

Every change, one line each (a pull request that changes what the fork adds updates this list):

<details>
<summary>The full list</summary>

- **The companion in 3DS games on Android**: the game menu's `COMPANION` (and the `COMPANION` hotkey, or the tab on the
  screen's edge) opens the companion panel over a 3DS game or beside it, where `COMPANION OPENS AS` says, as in a GBA or
  DS game. The game keeps running under it. Its tabs are the companion's: `PARTY` and `BAG` (by pocket, with counts) are
  read from the game as the 3DS wings are, the gear shows the desktop 3DS companion's `GAME`, `TRAINER` and `PLACE`, and
  `DEX`, `MAP` and `GUIDE` say they aren't read in 3DS games yet. A solid side panel moves the screens into the room it
  leaves.
- **3DS games with no save yet start a new game on Android**: they said the save was corrupted at every start, because
  the app left Azahar an empty save folder with its format file, which the game reads as a formatted save with no file
  in it. With no save beside the game, the folder and its format file go too, so Azahar says the save isn't formatted
  and the game makes a new one, as on the desktop (Azahar's own copy is backed up first, as before).
- **3DS games in the Android release, as a beta**: the release APK now carries the 3DS player (Azahar, the n3ds
  module), not yet checked on a device. 3DS cards say `Beta`, and the game's card says so too. If the player can't
  load, can't set up or closes the app while a game starts, the 3DS card says `Didn't start` and PLAY explains once
  before trying again; the GBA, DS and companion parts are never touched.
- **SYNC FOLDER on the desktop**: `SETTINGS` > `SAVES` > `SYNC FOLDER` (off at first, NEW) keeps each GBA, Game Boy
  and DS game's save in a folder another program syncs (Syncthing, a cloud drive): closing a game copies it there as
  `<game>.sav` with a `<game>.json` note (its SHA-1, time, device and version), and starting one asks `USE SYNCED SAVE`,
  `KEEP THIS ONE` or `LATER` when the folder's copy is newer, or `TWO DIFFERENT SAVES` with both times when both changed
  since the last sync. Every save replaced is backed up first, nothing is merged, nothing is written while a game runs.
  `IMPORT SAVES`, `TRADE SAVES` and `SAVE BACKUPS` moved from `LIBRARY` into the new `SAVES` group with it.
- **SECOND SCREEN on the desktop**: the companion's `SETTINGS` > `COMPANION` > `SECOND SCREEN` (off at first, NEW)
  serves a page on the home network (plain HTTP on a free port, bound to the network's own address, at an address with
  a fresh random code) with `PARTY`, `BAG`, `GUIDE` and the battle card for a phone or tablet's browser; SETTINGS shows
  the address and a QR code. Read only, no outside service, stopped when the setting goes off or the game closes.
- **SYNC FOLDER on Android**: Settings > `FOLDERS` > `SYNC FOLDER` (off at first, NEW) keeps each GBA, Game Boy and
  DS game's save in a folder another app syncs (Syncthing, a cloud drive), with the same files as the desktop's
  (`<game>.sav` and a `<game>.json` note): leaving a game copies its save there, and starting one from the library asks
  `USE SYNCED SAVE`, `KEEP THIS ONE` or `LATER` when the folder's copy is newer, or `TWO DIFFERENT SAVES` with both
  times when both changed since the last sync. Every save replaced is backed up first and nothing is merged.
- **SECOND SCREEN in DS games**: a DS game's gear tab `SETTINGS` has `SECOND SCREEN` too (the same setting, NEW): the
  page shows the DS companion's `PARTY`, `BAG`, `GUIDE` (the next boss's team behind `SHOW`, what's wild here) and the
  battle card, with the address at the top of the list and its QR code beside it while the row is picked.
- **MAP for HeartFelt Gold on Android**: the Pokégear's Johto map with you on it and `PLACES`, as the desktop
  draws it. It used to say there was no region map for the area.
- **DEX back on Android for the hacks the desktop reads by their file** whose dex lives in the newer engine's species
  data (Heart and Soul Legends M9.17f, Generation 3 Evolved 1.1.3, Crestfall 2.1.0, Super Emerald and others): the
  check that the tables are really in the cart only knew the older layout, so it dropped their `DEX`.
- **Epsilon Emerald's BAG on Android** reads its packed bag the way the desktop does (its TMs too). It used to
  list one unknown item over and over.
- **The Android marks in the game tables** were checked on real games: HeartGold, SoulSilver, Renegade Platinum and
  Emerald Rogue are now ✅ on Android, Diamond and Pearl have the same tabs as Windows, and the original README's
  table shows HeartGold's and SoulSilver's battles.
- **Liquid Crystal's key items** read as the game shows them (GS BALL, RAINBOW WING, SEA PASS and five more): the hack
  gives item names a table of their own, which `scripts/gen_firered_hack_tables.py` now follows.
- **3DS games on Android** (an APK built with `-Ppokedaisy.n3ds=true`, untested on a device): the desktop's 3DS games
  play on Azahar from your own decrypted carts, both screens (a second display or `DS LAYOUT`'s), touch, controllers
  and the touch controls, a menu with `SAVE STATE` / `LOAD STATE`, the save beside the game handed to Azahar and back
  with backups, and a `3DS` quick view. From PokeDaisy 1.7's n3ds module; the companion comes next.
- **Light Platinum's DEX gets EVOLVE, MOVES and AREA on the desktop**, and both apps name all 511 of its moves:
  it keeps its own move tables past Ruby's 354 (Gen 4 and 5 moves among them), so a creature's moves, the battle
  panel and the party summary used to show nothing for those, and its older moves showed Ruby's power. Its evolution
  rows with leftover bytes are skipped.
- **Team Rocket Dragonsden 1.5's GUIDE gets NEXT BOSS and WHERE IS** (both apps): `NEXT BOSS` lists Kanto's eight
  badge battles, the POKéMON LEAGUE and Johto's eight leaders in the order of their teams' levels (its story isn't a
  badge run), `HERE` adds each place's items, gifts and people, and `WHERE IS` is built from its maps, all read from
  the cart. The 2026 Spanish edition keeps `HERE` alone.
- **AUTO on the desktop**: a FireRed or Emerald hack the companion doesn't know is scanned for the original game's
  code (`3ds/core/pd_autoscan.c`): where GetMonData and the party, bag and name tables are found for certain, it gets
  `PARTY` and `BAG` with its own names, titled `(AUTO)` and `PARTLY` in the game list (a NEW tag); nothing is guessed,
  and the result is kept per SHA-1 in `DATA/auto-companion`. The scan also finds gMain (SetMainCallback2's literal
  pool), so the desktop reads whether a battle is on and the frame counter for these hacks.
- **AUTO on Android**: the same scan runs in the app (through JNI, the shared `3ds/core` code) when best effort has no
  verified or picked match: `PARTY` and `BAG` with the hack's own names, `AUTO` on the tab bar, `PLAYS AS: AUTO` in
  `SETTINGS` (a NEW tag) and `PARTIALLY SUPPORTED` in the library; gMain gives the battle flag and SMART FF's menu
  watch. Kept per SHA-1 in the app's `auto-companion` folder. With no position to read, an AUTO game counts as
  started (PARTY and BAG stop waiting) once a party is in RAM, which CONTINUE loads from the save.
- **HeartFelt Gold's level-up moves on the desktop** read right: its 1.0.15 build keeps 41 moves a species, not 34,
  so `MOVES` in its `DEX` and the party summary's level-up list showed nothing, or another creature's list. Both
  builds now read right.
- **DEX for HeartFelt Gold on Android**, read from the cart as on the desktop: the National Dex's 1025 under their
  national numbers, seen and caught from the save, and each page (category, description, height, weight, stats,
  types, abilities, evolutions, level-up moves, TMs and HMs) with its front picture. It used to have no `DEX`.
- **The quick menu's wheel on Android**: `SETTINGS` > `QUICK MENU` > `OPEN` (`PRESS`, the default, or `HOLD`, as on
  the desktop; on the touch controls' `QUICK MENU` button `HOLD` is press, slide onto a tile and lift, and lifting off
  the tiles closes it), a release on a greyed out tile closes the menu with its reason, and the desktop's `REWIND`,
  `SLOW`, `SCREENSHOT` (saved to `Pictures/Ropeaway`), `PARTY`, `BAG`, `MAP` and `GUIDE` tiles with the same icons and
  defaults. The stick picks the same tile on the ring as on the desktop.
- **Team Rocket Dragonsden 1.5 gets a DEX** (both apps): its HOENN list and the National one to No. 955, seen and caught
  from the save, with each page's entry, stats, abilities, evolutions, level-up moves and where it lives, all read from
  the cart.
- **Light Platinum gets a DEX on the desktop** (the Android app already reads the same tables): its own regional
  list and numbers, seen and caught from the save, each page's entry, stats and abilities read from the cart (no
  `EVOLVE`, `MOVES` or `AREA` yet). Its pages show what the game's own POKéDEX shows, which still carries some of
  Ruby's entry texts.
- **Light Platinum names its places as the game does**: the place name shown over the game and in the companion was Ruby's (it said OLDALE TOWN in a new city); the 87 names of its own region are now read from the cart's own table, the one its code reads (both apps).
- **Ruby Destiny names its places as the game does** (Borora Town, Veronica Town...), not Hoenn's; a place whose name its cart doesn't hold cleanly shows none (both apps).
- **Clover's Descent** is named as the game names it (it showed a leftover FireRed name) (both apps).
- **Spirits of the Storm and Too Many Types 2 name their places as the game does**: Spirits of the Storm's names were read from an unused copy of its table, four places off; Too Many Types 2 shows the four places it renamed (both apps).
- **Heart and Soul Legends M9.17f** (both apps): the newer build is read (its party, bag and place names, its 176 new
  species named), with a `DEX` (its JOHTO list and the National one to No. 1080, seen and caught from the save) and a
  `GUIDE` (`HERE` with wild creatures, items and gifts, and `WHERE IS`), all read from the cart. No `NEXT BOSS` yet.
- **The quick menu as a wheel** (desktop, GBA and Game Boy games): on the ring the left stick picks the action it
  points at, past a dead zone of half its throw, with a rumble tick, as on Android (it used to step like the D-pad).
  `QUICK MENU` > `OPEN` (`PRESS`, the default, or `HOLD`: the menu shows while the button is held and the aimed action
  runs on release, a centred release closes it, and `FLY` or the spray list stays open). New actions `REWIND` (about
  five seconds back; greyed out with `REWIND is off`), `SLOW` (lit while slow motion is on), `SCREENSHOT`, `PARTY`,
  `BAG`, `MAP` and `GUIDE` (the companion at that tab), each with its own icon, and an `ACTIONS` page that turns each
  action on or off (the new ones start off apart from `REWIND`).
- **`POWER PROFILE`** (Android; `SETTINGS` > `APP` on both screens): the desktop's `PLUGGED`, `BATTERY` and `DOCKED`
  profiles come to the app with the same defaults and `EDIT PROFILES` page. `AUTO` reads Android's own signals as they
  change (the battery broadcast, Android's battery saver, a TV plugged in or cast to), names a switch over the game and
  shows a leaf by the battery while `BATTERY` is in use. `FF LIMIT` caps `FF SPEED`, `DS RESOLUTION LIMIT` caps `DS
  RESOLUTION` (its row says so), `SIMPLE` shaders turn `SMOOTHING` off, and `HALF` redraw has the companion read the
  game half as often (every 2 seconds, half a second in a battle).
- **`SAFETY NET`** (Android, GBA and Game Boy games): the desktop's automatic states before a `NEXT BOSS` battle, a
  legendary encounter or a shiny foe come to the app, with the same setting in `SETTINGS` > `GAMEPLAY`, the same
  triggers and limits, a `SAFETY NET` section under the slots in `STATES` (picture, label, time and `LOAD`, with
  `UNDO LOAD` behind it) and `SAFETY NET KEPT` over the game. Never during a co-op link or battle.
- **`AUTOSAVE`** (Android, GBA games): the desktop's state after each big moment comes to the app (`Autosave.kt`, a
  port of `linux/autosave.c`, rule for rule), with the same setting in `SETTINGS` > `GAMEPLAY`, `AUTOSAVED` over the
  game and the same `YOUR SAVE IS BEHIND` card at the start, by controller or touch. `RESTORE AUTOSAVE` boots it the
  way a resume state boots (the save backed up first, a save changed since wins); the in-game saves are counted in the
  core, as the desktop does. Never during a co-op link or battle.
- **`POWER PROFILE`** (desktop; `SETTINGS` > `APP`, in place of `BATTERY SAVER`): three profiles, `PLUGGED`, `BATTERY`
  and `DOCKED`, each with its own `FF LIMIT`, `DS RESOLUTION LIMIT`, `SHADERS` (`FULL` / `SIMPLE`) and `REDRAW`
  (`FULL` / `HALF`) on `EDIT PROFILES`. `AUTO` picks `DOCKED` on a TV (`--docked` too), else `BATTERY` on battery,
  else `PLUGGED`, says which (`AUTO, ON BATTERY`) and names the new one in a notice when it switches; a leaf shows by
  the battery on `HOME` and the game list while `BATTERY` is on. `BATTERY` is the old saver plus DS 3D at most 2x;
  `DOCKED` keeps full looks with fast forward at most 4x. The old setting moves over once (`ON` to `BATTERY`, `OFF` to
  `PLUGGED`). Android has them too.
- **The TRAINER CARD in Ruby and Sapphire** (both apps, the English carts, revisions 0, 1 and 2): the `CARD` tab
  draws the game's own card from your cart, front and back, the BATTLE TOWER line and the girl's card included, pixel for
  pixel as the game shows it (pokeruby's trainer_card.c). Other languages, the hacks built on them and a ROM only
  guessed to be Ruby or Sapphire keep no card.
- **The battle's POKéMON switch in Ruby and Sapphire** (both apps, the English carts, revisions 0, 1 and 2): tap a
  party slot in the battle's `POKéMON` pane and Ropeaway works the game's own party menu to send it in, as in Emerald.
  Their menu keeps its cursor in a sprite rather than where Emerald's does, so it is read there (pokeruby's symbols);
  if the menu isn't found, nothing is pressed.
- **`SAFETY NET`** (desktop, GBA and Game Boy games; `SETTINGS` > `GAMEPLAY`, on at first, off at first in a
  `NUZLOCKE` game): a state kept from a few seconds before a `NEXT BOSS` battle, a legendary encounter or a shiny foe,
  apart from the ten slots. It waits in memory while you walk and is written only when such a battle starts, with a
  picture and `SAFETY NET KEPT` over the game; one per battle, up to three per game (the oldest replaced), listed under
  the slots in `STATES` and loaded with `UNDO LOAD` behind it. Never during hardcore, link play or a co-op battle; DS
  and 3DS come later.
- **`AUTOSAVE`** (desktop, GBA, DS and 3DS games and PC fan games; `SETTINGS` > `GAMEPLAY` and a DS game's own `SETTINGS`, on at first): a state kept after each big moment (a
  badge, a trainer battle won, a new POKéDEX entry, a new area, the Hall of Fame, ten minutes of play without a save),
  once back on the field, with `AUTOSAVED` over the game (`linux/autosave.c`). When a game starts and its autosave is
  further on than the save (closed without saving, and not left properly since, which `CONTINUE` covers), a card
  shows the two side by side and asks `RESTORE AUTOSAVE` or `PLAY FROM SAVE`. Restoring loads the state; the save
  file is never written. DS games read their play time, badges, POKéDEX and place from the save in memory
  (`linux/dsperate/frontend.cpp`); 3DS games (Azahar) keep one after a new area, a new party Pokemon and ten minutes of
  play, from what their companion reads (`linux/n3ds/n3ds_frontend.cpp`), waiting out a battle the touch screen shows
  (in every layout) and a door's fade, with the save's own facts noted only once the save is loaded (never from the
  title screen). PC fan games (Windows, with the wings) have
  no states: the game's own save code writes `<save>.autosave` beside the save, once the player stands free on the map
  (`linux/pc_companion.rb`, `PokeDaisyAutosave`; the real save is never written there, and a game whose save code
  touches other files skips it), and the question comes before the game starts, where `RESTORE AUTOSAVE` backs the save
  up to `pokedaisy-backups` and then puts the autosave in its place. Never during hardcore or link play; Android comes
  next.
- **`COPY AS SHOWDOWN` and `COPY TEAM` on `PARTY`** (desktop and Android): a summary copies the Pokemon, or the whole party (Eggs
  left out), to the clipboard as Showdown text, with only what the game can be read for (`3ds/core/pd_showdown.c`,
  the same writer as `EDIT SAVE`'s `COPY AS SHOWDOWN`). The app's is a port of it, rule for rule
  (`companion/data/ShowdownExport.kt`), with the same words, teal buttons and a `COPIED` notice; DS games come later.
- **Switch games in Peanuts Native** (Android): the Switch games
  [Peanuts Native](https://github.com/igawa6/peanuts-native) plays join Home from the linked folders (`.nsp`, `.xci`,
  `.nsz`, `.xcz`, `.nup`, known by the title id in the name or by the name) with a `SWITCH` tab; a tap hands the game to
  your own Peanuts Native, which plays it natively and comes back when you stop. Nothing of it is bundled.
- **`PLAY IN FULLDEX`** (Android): a DS game's menu opens it in your own FullDex app instead; with
  `FULLDEX SAVES FOLDER` set, the save goes over and comes back, backed up both ways. A 3DS game's menu opens
  FullDex on its own list, and that game's saves stay in FullDex.
- **`PLAYER: FULLDEX`** (desktop, DS and 3DS games): a game's `OPTIONS` > `PLAYER` starts it in your own copy of
  [FullDex](https://github.com/mamesj/fulldex) (native 3DS at 60 fps, its own one screen) instead of in Ropeaway. The
  save is handed over before and taken back after, backed up both ways; FullDex is never bundled.
- **`PLAYER: NATIVE 3DS`** (desktop): X, Y, Omega Ruby, Alpha Sapphire, Sun, Moon, Ultra Sun and Ultra Moon play as
  native code instead of on Azahar: built once from your dump by [3dsrecomp](https://github.com/fearkov/3dsrecomp)
  and run by [Zakuro](https://github.com/fearkov/zakuro) (both MIT, built with `POCKET_ZAKURO`), with the save handed
  over and back like FullDex's.
 - **`NATIVE 3DS` inside the window** (Windows): X, Alpha Sapphire and Ultra Moon on `NATIVE 3DS` now play in Ropeaway's own window, through a small
  library of Zakuro's console (`ropeaway_native3ds`), with every `3DS LAYOUT`, `FULL SCREEN`, the `ONE SCREEN` battle
  strip, hotkeys, pause menu, fast forward and states as on Azahar, and the companion (`PARTY`, `BAG`, the wings)
  reading the running game through the library; the other games keep Zakuro's window, which is also the fallback when
  the library can't load.
- **`PLAYER: NATIVE 3DS` on Android** (an APK built with `-Ppokedaisy.native3ds=true`, not tried on a phone yet): X
  from a linked ROMs folder plays as native code in the app, on the same bridge built for arm64. The phone can't
  compile, so the game is built on a PC by the Windows program's `3dsrecomp.exe` with the Android NDK's clang and
  picked in X's menu; the top screen on the game's display, the touch screen on the second one (or under it), and the
  save handed over and back with backups as on the desktop.
- **`SETUP DOCTOR` on both apps** (`SETTINGS` > `APP`): one page that checks game folders and file access, where saves
  go, free space, controllers, graphics, games the companion doesn't know yet, box art and updates, with a status dot
  on each row and group, a fix where the app can make one, and `Copy report for Discord` (file names, folders and
  SHA-1s only, home as `~`).
- **`REPORT A BUG` on both apps** (`SETTINGS` > `APP`, and `SETUP DOCTOR`'s `Report a bug`): copies a bug report
  ready to paste (the version and system, the game with its SHA-1, `SETUP DOCTOR`'s flagged rows, the settings changed
  from the defaults on the desktop or set on Android, and the last 40 steps taken in the app) and can open a new bug
  on GitHub. `See the report` shows every line first; home is written as `~`, never a game, a save, a key or a sign-in.
- **`WHERE WAS I?` on Android**, as on the desktop: `SETTINGS` > `APP` > `RECAP ON START` (on at first) shows a card
  over the game after a break of an hour or more: place, play time, badges, party and the next boss.
- **`WILD PIN` on Android** (`SETTINGS` > `GAMEPLAY`, English FireRed rev 1, LeafGreen, Emerald, Monomyth v1.0 /
  v1.1): `PIN` on `GUIDE` > `HERE`'s and the HUD's wild rows makes your next encounter that way on the map the pinned
  one, as on the desktop (upstream PokeDaisy 1.7's `WildPin.kt`). Achievements pause until that battle is over.
- **`LEVEL CAP` and low `PP` colours on Android**, as on the desktop: `SETTINGS` > `GAMEPLAY` > `LEVEL CAP` (off at
  first) takes the next boss's top level as the cap, names it in `NEXT BOSS` and shows party levels past it in orange;
  a summary's `PP` is orange when low and red at 0.
- **`QUICK HATCH` on Android** (`SETTINGS` > `GAMEPLAY`, Emerald): an Egg's summary gets `HATCH`, and it hatches on your
  next step, the game's own way, as on the desktop (upstream PokeDaisy 1.7's `QuickHatch.kt`).
- **`SPOILERS` on Android** (`SETTINGS` > `COMPANION`, per game): on `HIDE` the Pokédex, `EVOLUTIONS`, `NEXT BOSS` and
  `HERE` keep to what the game has shown you, with `SHOW IT` to open an entry, as on the desktop (upstream PokeDaisy
  1.7's `Spoilers.kt`, without its first-start question).
- **Saves beside the game on Android** (`FOLDERS` > `GAME SAVES` > `SAVES GO`, and setup's `GAME SAVES` step): a new GBA,
  Game Boy or DS save goes next to its ROM with the same name by default, like the desktop host and most emulators, so
  every device on the same synced ROMs folder shares one save; `SAVES FOLDER` keeps them in one folder instead. Saves the
  app kept in its own folder move beside their game when it next starts (copied and read back, the old copy kept).
- **SAVE SLOTS follow a fan game's own save names**: a game with save slots of its own (Indigo's "Partida 1", Floral
  Tempus's "File A", Rejuvenation's `Game_2`, GS Vitro's slot, Fire Ash's and Tectonic's `Save Files` folders) is
  asked which file it saves to now, where only `Game.rxdata` was assumed; and a game folder holding data files of its
  own (Awakening's `PWT Lobby.rxdata`) still gets the saves it lacks copied over on the first play.
- **Older Essentials fan games play on Android**: games written for Ruby 1.8 (Awakening, Bushido, Empire, GS Vitro,
  Insurgence, Opalo, Realidea, Africanvs), which stopped at once on the app's Ruby 3.1 player, have their scripts
  mended as they start (1.8's syntax, its `proc`, its string bytes and library calls, the compatibility script their
  own Windows player runs), and save in the app's folder for the game when the game's own folder can't be written.
- **Older fan games fill the screen on Android**: an older Essentials game that never asks the player to change size
  (GS Vitro, Opalo, Realidea) was drawn small in a corner; the player now takes the game's own size before it starts,
  and a menu shown before the game proper (Awakening's language menu) fills the screen too.
- **Insurgence plays on Android**: its buttons reach the game (it asks Windows for every key, and the app now answers
  from the touch buttons and the controller), its biggest outdoor maps draw (their tile sheets are taller than the
  graphics chip takes, so the tiles are copied out one by one) and its flying maps are drawn flat, as on the desktop.
  No other game has to sit next to it.
- **Opalo starts a new game on Android**: it writes a small file of its own beside the game as a new game begins, and
  where the game's folder can't be written that stopped it with an error. Such a file now goes to the game's save
  folder in the app, and the game reads it back from there.
- **Bushido starts on more phones**: it closed a few seconds after starting, with no message, on a phone whose
  graphics chip takes pictures up to 8192 pixels a side (many do, and so does the Android emulator), because the game
  checks for 16384 and stops. The app now leaves that check out: the player draws bigger pictures a piece at a time.
- **Bushido's name screen takes the phone's keyboard on Android**: it reads each key from Windows, so the touch
  buttons could only type a "c" and had no Enter to finish the name. The phone's keyboard now opens there, and its
  Enter and delete keys work as a computer's do. Bushido also no longer says, each time it starts, that it couldn't
  install its fonts: the game's own fonts are used.
- **Awakening's name screen takes the phone's keyboard on Android** too, as Bushido's does: no Enter button has to be
  added to the touch controls to finish the name.
- **A fan game that stops with an error says why on Android** (NEW tag on `FAN GAMES`): when the game's own scripts end
  in an error nothing caught, a screen over the game shows the error's kind, its message and the first lines of where
  it happened, as the desktop's message box does, until `A`, a tap or Back closes the game. The same text goes to
  `<game>-error.log` beside the game's saves. Before, the game just closed (Bushido's "your GPU is too old" check
  looked like a silent exit).
- **A fan game that catches its own error says why on Android too**: Essentials games that report the error with their
  own handler (GS Vitro, Rejuvenation, Indigo, Itinerant) show their message, then the same error screen and
  `<game>-error.log`, and `A`, a tap or Back closes the game. Before, GS Vitro closed after its message with nothing
  saved by Ropeaway, and Rejuvenation sat on a frozen picture with nothing to press (on a PC it waits there for F12 to
  start again).
- **A controller plays every fan game on Android's mkxp-z player**: its buttons press the keys the desktop presses for
  that player (`A` Enter, `B` Esc, `X` Shift, `Y` the A key, `L` Q, `R` W, `START` the menu), and the D-pad (also when
  the controller sends it as a hat) and the left stick are the arrow keys. Before, no button reached the game, so a
  game like Fire Ash stayed on its title screen. An older game that names other keys for a button (Awakening's X, Y and
  Z, Empire's R, Opalo's A) takes the controller's button for it too.
- **`WIDE VIEW` for fan games on Android** (NEW tag on the menu's `Wide view`): on the mkxp-z player the menu's
  `View` part widens the game on the map to the shape of its room on the screen (between the wings, or the whole screen
  in `Full screen`), so more of the map shows left and right; menus, messages and battles keep the game's own 4:3. The
  player now fits its picture to each new size the game is given (a zoom step too), where it kept the box of the
  game's first size and the wider picture was squeezed into the 4:3 middle of the screen.
- **Fan games zoom on Android, as on Windows** (NEW tag on the menu's `Zoom in`): on the mkxp-z player a
  controller's `L2` / `R2`, two magnifying glass touch buttons (beside `L` and `R`, movable) or the menu's `View` part
  zoom the map through 67%, 80%, 100%, 133% and 200%. Messages, menus and battles stay at the game's own size, and the
  zoom is kept per game. On both, Reborn, Desolation and Rejuvenation (drawn with the player's own tiles, which reach
  only an RPG Maker XP screen) zoom out to 80% at most and widen only that far, so their maps no longer stop part way.
- **A fan game's own pause menu stays at the game's size while it's open**: in games whose menu doesn't tell the
  player it's open (Reminiscencia), or where a script clears that while it's up (GS Vitro), the zoom came back a second
  after the menu opened and the menu was drawn zoomed, off in a corner or cut off. On Windows and Android.
- **Smoother walking in big PC fan games**: the companion reads the bag and the dex for `BAG`, `DEX` and `GUIDE` when
  the game menu opens and every 15 seconds, not every 3 (Fire Ash stuttered about 100 ms each time).
- **Accented PC fan game titles read right**: a title saved in the old Windows code page (Floral Tempus, Keishou)
  shows its "é" in the game list, the game menu and the log, where it came out as a broken character. The Android fan
  player's own game list reads it right too.
- **Essentials v21 fan games move on the map on Android** (Eon Guardians, Indigo): the Android player gave the game
  its clock in millionths of a second where these games count in seconds, so every frame looked too long to move in,
  nobody walked and play time ran far too fast. The player now gives the clock in seconds, as on Windows; older
  Essentials games, which count in millionths, are left as they were.
- **No more twice-a-second hitch in Fire Ash**: the companion counts the dex's seen and caught again only when a new
  species is seen or caught (and every 30 seconds), not every half second (it took 40 to 80 ms each time).
- **`WIDE VIEW` fills the picture in older PC fan games**: a game whose scripts keep their own screen size (older
  Essentials, like Empire) is told the wider size too, so the map, the camera and fades cover the whole picture, where
  the right quarter stayed black and the player sat off center.
- **`WIDE VIEW` keeps the player centered in newer PC fan games**: a game that works out its camera's center once, at
  start (Essentials v20 and later, like Fire Ash and Eon Guardians), gets the center of the wider picture, where the
  player sat left of center and a black strip showed on the right.
- **`WIDE VIEW` draws the whole map in Essentials v21 fan games**: the map's tiles and viewports are made again at the
  wider size, where the map stopped at the game's own width and the rest of the picture stayed black (Eon Guardians).
- **`WIDE VIEW` keeps a scene's camera where the scene put it**: when the picture widens or narrows during a scene that
  has moved the camera away from the player, the same part of the map stays in the middle, where the camera jumped
  back to the player and a game could stop in its opening scene (Realidea).
- **`WIDE VIEW` widens a fan game's own full-screen layers too**: a layer the game keeps over the map at its own
  size (a camera zoom, the weather) now covers the wider picture, where part of the map stayed a still copy with a
  seam down the room (Rejuvenation).
- **`WIDE VIEW` widens fan games whose own resize does nothing**: where a game's scripts only note the new size, the
  player's own resize is called, so the map fills the picture where the game stayed 4:3 between black bars
  (Reminiscencia).
- **PC fan games show the map's name in the language you play in, from the first scene**: the map name comes from
  the game's own name for the map you're on, so a game played in English shows its English map names, where some
  showed the names the maps were made with (Africanvs, Opalo, Realidea, Reminiscencia). A new game's intro no longer
  turns the map name off for the rest of the session, and Bushido's maps have their names.
- **`FULL SCREEN` for PC fan games** on the desktop host: with `COMPANION VIEW` on `FULL SCREEN`, a fan game with the
  companion fills the whole screen on the map (`WIDE VIEW` in the screen's shape, so more map, not a stretched
  picture) and goes back between the wings for its menus and battles, which it draws at its own 4:3 shape.
- **PC fan games start when Ropeaway's data folder has an accented letter in its path** (a user name like José): the
  companion's scripts are given to the game by a plain path too (the short name, or a junction), where only the game's
  folder was before; Floral Tempus stayed on a black screen. A game's window a pixel off at 125% scaling is no longer
  moved back hundreds of times a minute.
- **PC fan games save in their own folder** on the desktop host: the companion answers `System.data_directory` (v19+)
  and `RTP.getSaveFolder` (older Essentials) with the game's folder, so a folder synced with a phone plays one save on
  both; the first play copies the saves from `AppData` / `Saved Games` over (kept there as they were) each only when the
  folder has no file of that name. Off with `POCKET_PC_GAME_SAVES=0`, and for a folder that can't be written.
- **Fan games from your own folder on Android** (FAN GAMES > `Play from a folder`): a folder of the player's own (a
  game, or a folder of games two levels deep, synced with a PC if they like) is played in place instead of copied into
  the app, and every mkxp-z game saves in its own folder (`System.data_directory` answered with the game's folder): SDL
  gave every game the app's one files/ folder, so two Essentials games wrote the same `Game.rxdata`.
- **Fan games on Android checked game by game**: the README's fan-game table and the manual mark each game. Text files
  a game reads are read the Windows way (line ends `CRLF` as `LF`), so games that load their scripts from a list of
  their own (Desolation, Reborn, Rejuvenation) start instead of stopping at once; a game keeps filling the screen when
  its scripts size a window of their own (Essentials' screen size option set `Graphics.fullscreen = false` and
  `Graphics.scale`, and mkxp-z drew the game in the bottom-left corner); games on Reborn's engine find their own
  `rbconfig` (it went on the load path only on Windows, Linux and macOS, and Reborn loads `rubygems` at start); a
  library built only for the desktop (Rejuvenation's Discord status, `gems/discord.so`) gets a stand-in that does
  nothing instead of stopping the game; and the companion gets its settings from a
  small script as well as from the environment, so it fills in where the player runs on a translated C library (an
  x86_64 tablet or emulator running the arm64 player).
- **Rejuvenation's `Updates` line no longer closes the game on Android**: the game's own updater reads `Up to date`
  without going online, and its download and install steps do nothing, so it can't unpack a patch over the game's own
  scripts and close the player (you had to start it again, with the game's folder changed). A preload answers for the
  game's `Updater`, only in Rejuvenation; the game's files are never changed. A newer copy of the game updates it.
- **The List view scrolls back to its first game with a controller**: with the games grouped, the group's name stays
  stuck at the top of the list and covers the row under it. Moving up with the D-pad scrolled each row only to the
  list's top edge, under that name, so the row you were on was hidden and the first game never came back into sight.
  A row you move to now scrolls on until it sits just under the group's name.
- **The List view's group name no longer covers a row, and its card keeps its buttons on Android**: with the games
  grouped, the name of the group being read sits in a strip of its own above the rows instead of lying over them, so
  the picked game (or any row) can't hide under it, and the picked game scrolls fully into view when it changes. The
  card beside the list keeps `Play`, `Edit save`, `Box art` and `Back up` along its foot and scrolls what's above
  them, where on a 16:9 screen or a tablet it used to cut the buttons off. The desktop already drew both this way.
- **The phone keyboard's Enter confirms in fan games on Android**: a game reads the keys once a frame, and the
  on-screen keyboard sends Enter's press and release together, so a game that asks for Enter (Keishou's name entry,
  "Press Enter to confirm") never saw it and a player with no hardware keyboard couldn't get past naming. Every key
  from a keyboard is now held down for at least 80 ms, a few frames, before it's let go.
- **Fan games with an accent in their settings start on Android** (Reminiscencia, Indigo, Eon Guardians): mkxp-z runs
  each `mkxp.json` it reads, and the game's title, through a character set guess, and for some guesses it crashed at
  once (a converter used without checking it opened), on phones as well as the emulator. The player is fixed
  (`fangame/player-patches`): text that is already UTF-8 is read as it is, and a guess it can't convert falls back to
  Windows-1252, so the game's own `mkxp.json` and its accented title are read as they are. The app writes its own
  settings in plain ASCII (`\u` escapes) as well.
  Scripts kept as loose `.rb` files under `Data/` (Reminiscencia's `Data/export`) are checked for Windows calls too, so
  such a game gets the `Win32API` stand-in.
- **`SAVE SLOTS` on Android**, as on the desktop: three saves a game from the library's long-press menu; a switch
  backs the save up, keeps it and its states in its slot (each copy read back), and puts the picked slot's save where
  the game reads it. An empty slot starts a new game.
- **`TOUCH IN WING` on Android** (`DS LAYOUT`, a DS game on one screen held sideways): the game centred with a wing
  each side and the touch screen in the right wing; a tap grows it over the game, or beside it with `TOUCH GROWS`
  `BESIDE THE GAME` (the game shrinks a little; a tap outside puts it back), as on the desktop host.
- **GUIDE for the DS hacks, from their carts**: Storm Silver, Sacred Gold and the two Black 2 / White 2 Redux builds get
  `HERE` (their own wild creatures, by season on the Redux builds, and their items), `NEXT BOSS` with the hacks' own
  teams, `EVOLUTIONS` and `WHERE IS`. Renegade Platinum and Origin HeartGold get `EVOLUTIONS` (every evolution that
  isn't a plain level-up, as the cart has it) and `WHERE IS` (where each TM, HM and evolution item lies) too, and
  HeartFelt Gold `EVOLUTIONS`.
- **GUIDE for Sacred Gold and Storm Silver on Android**, read from the cart the way the desktop reads it: `HERE` with
  their own wild creatures and the items on each map, `NEXT BOSS` with the hacks' own teams, `EVOLUTIONS` (the cart's
  evolutions) and `WHERE IS` (where each TM, HM and evolution item lies), with a NEW tag for a week. Storm Silver's
  wild creatures come from SoulSilver's own encounter file, the one the game uses.
- **GUIDE for Blaze Black 2 and Volt White 2 Redux on Android**, read from the cart as on the desktop: `HERE` with
  their own wild creatures by season (dark grass, rustling grass and rippling water too) and the items on each map,
  `NEXT BOSS` with their own teams in normal and challenge mode, `EVOLUTIONS` and `WHERE IS`. Each map's place is the
  cart's own.
- **GUIDE for Moon Black 2 on Android**, read from the cart the same way: its own wild creatures by season and items
  in `HERE`, its own teams in `NEXT BOSS`, its own `EVOLUTIONS` and `WHERE IS`.
- **GUIDE for Renegade Platinum on Android**, read from the cart as on the desktop: `HERE` with its own wild creatures
  by time of day and the items on each map, `NEXT BOSS` with its own teams, `EVOLUTIONS` and `WHERE IS`.
- **GUIDE for HeartFelt Gold on Android**, read from the cart as on the desktop: `HERE` with its own wild creatures by
  time of day, `NEXT BOSS` with its own teams and `EVOLUTIONS` with its own evolutions. Like the desktop, it lists no
  items yet.
- **GUIDE for Origin HeartGold on Android**, read from the cart as on the desktop: `HERE` with its own wild creatures by
  time of day and the items on each map, `NEXT BOSS` with its own teams in the order of their levels (Kanto's leaders
  first), `EVOLUTIONS` and `WHERE IS`.

- **Petalburg Dynasty 1.14.2 and Wishes of Tomorrow 1.3.2**, on Windows, Linux and Android: both hacks moved their data in
  their new versions, so an updated game had no companion. `PARTY`, `BAG`, `BATTLE`, `DEX`, `MAP`, `GUIDE`, the zoomed-out
  field and, on the desktop, `EDIT SAVE` read them now, and Wishes' randomizer is followed as before. The older versions
  keep working.
- **More of PokeDaisy's games on the desktop**: Emerald with MWisBest's RTC + RNG fix, Amethyst 1.4.3 as its download
  serves it now, the German Heart and Soul, Quetzal and SoulGold, Team Rocket Dragonsden 3.1, Petalburg Dynasty 1.11.1,
  Crestfall, Mercury, Clover, Elysium (both parts), Crystal Advance Redux, Rhythm and Epsilon Emerald get the companion on Windows and Linux. Where the app reads a hack's names from the cart, the
  desktop does too (`pd_rom_text.c`).
- **Elysium Part A gets a GUIDE** on the desktop: HERE's wild POKéMON, items and gifts and WHERE IS, read from its own
  wild tables and maps' scripts, and NEXT BOSS with each badge battle's team.
- **Clover gets a GUIDE** on Windows, Linux and Android: HERE's wild creatures, items and gifts and WHERE IS, read
  from its own wild tables and maps' scripts, and NEXT BOSS with its eight gym leaders' teams.
- **Super Emerald and Spirits of the Storm get the companion** on the desktop: party, bag, battle with the foe's team
  and place names, their names read from the cart, and Super Emerald's party icons in pokeemerald-expansion 1.18's
  compressed (`rlfast`) form. Both get a DEX too: every entry's page, picture, stats and abilities from the cart, the
  game's own seen / caught marks, and the Hoenn / National switch. Both get a GUIDE too: HERE's wild POKéMON, items
  and gifts and WHERE IS, read from their maps (`gen_guide_areas_emerald_rom.py super_emerald` /
  `spirits_of_the_storm`). Super Emerald's has NEXT BOSS too (its gyms' and League's teams from the cart, its packed
  team size read by `trainerSizeShift`); Spirits of the Storm's doesn't yet (its trainer list is reordered).
- **Epsilon Emerald 1.0.6** is read on Windows, Linux and Android: party icons in each creature's own colours, a DEX
  (every entry's page, picture, stats, abilities, evolutions and level-up moves from the cart) and a GUIDE with HERE
  and WHERE IS, read from its own wild tables and maps' scripts. Every Epsilon Emerald build now names Hoenn's places
  (they read Kanto's list before, so most places had no name).
- **NEXT BOSS's level-up moves** (for a trainer the game gives no moves) and EDIT SAVE's move list read the right
  learnset on hacks that keep it in their species records (Super Emerald, Spirits of the Storm, Petalburg Dynasty,
  Wishes of Tomorrow, Team Rocket Dragonsden 3): the desktop used to step 4 bytes per species instead of the record's size.
- **Liquid Crystal gets the companion** on the desktop: FireRed's RAM, its own names, types and Johto place names from
  `gen_firered_hack_tables.py` (`LiquidCrystalGen.kt`). Its MAP shows its own Kanto and Johto screens, read from the
  cart with each place where the game draws it. Its DEX reads its own entries, pictures and stats (one National
  list), and its GUIDE shows HERE's wild POKéMON, items and gifts and WHERE IS, read from its maps
  (`gen_guide_areas_rom.py`), with its items' flags read where the game keeps them (EWRAM from 0x0203D100).
- **Emerald Wally Version** reads as Emerald on the desktop (its names, stats and wild tables are Emerald's, unchanged),
  without the GUIDE, since its trainers' teams are its own.
- **Aesthetic Red gets a DEX** on the desktop: its 898 entries, pictures, stats and abilities read from the ROM
  (`gamedata/gen3/records/aesthetic_red.toml`). A dex with no regional list (here and in Sword and Shield) no longer
  shows a `(null)` toggle.
- **Ceruleum gets a DEX** on the desktop (the build sha1 1e27af00, the one most players have): its own dex order,
  entries, pictures, stats and abilities read from the ROM (`gamedata/gen3/records/expansion_hacks.toml`). That build
  gets a GUIDE too: HERE's wild POKéMON, items and gifts, WHERE IS, and NEXT BOSS with its gym leaders' and League's teams.
- **Investigations: Turnabout at Sea gets the companion** on the desktop: party, bag (its EVIDENCE pocket shows with the
  key items), battle with the foe's team and place names, its names read from the cart (a pokeemerald-expansion 1.18.0
  build, mapped in a new game played headless). It gets a DEX and a GUIDE too: HERE's wild POKéMON, items and gifts,
  WHERE IS, and NEXT BOSS with the gym leaders' and League's teams, all read from the cart.
- **Dreams and Crown get the companion** on the desktop: both run on FireRed's RAM. Dreams (CFRU) shows its own names,
  types, moves, items and icons; Crown keeps FireRed's names and DEX with its own place names (`gen_cfru_tables.py`).
- **Ruby Destiny and Light Platinum read as themselves** on the desktop, not as retail Ruby: their headers say Ruby,
  so they used to get Ruby's GUIDE, FLY spots and field items, which aren't theirs. Light Platinum shows its own names,
  types, moves and items (`gen_emerald_inplace_tables.py light_platinum`), and now a GUIDE: HERE's wild POKéMON,
  items and gifts (no hidden items yet), WHERE IS, and NEXT BOSS with its eight gym leaders and its champion. Ruby
  Destiny gets a GUIDE with HERE and WHERE IS (its own wild tables and maps; no NEXT BOSS).
- **Emerald Extended Cut gets the companion** on the desktop: party, bag, battle with the foe's team and place names (its
  Johto routes included). It is Emerald rebuilt with its tables moved, so its RAM and tables were found by matching its
  code to Emerald's and checked in a new game played headless.
- **Tourmaline gets the companion** on the desktop: party, bag, battle with the foe's team, place names and PC boxes,
  with its 1,300 creatures and FAIRY type named from the cart. Its RAM was found by matching its code to Emerald's and
  checked in a new game played headless up to the first battle. Its battle now takes one-press picks: tap a move or an
  action and the game picks it (checked headless by picking the second move). Its DEX reads the cart's own tables (944 in the National list, a
  386-long HOENN list) with EVOLVE and MOVES, and seen / caught from the save. Its GUIDE reads HERE's wild creatures,
  items and gifts, WHERE IS and NEXT BOSS (Emerald's gyms and League, with its own teams and badge flags) from the cart.
- **Generation 3 Evolved 1.1.3 gets the companion** on the desktop: party, bag, battle with the foe's team and place
  names. It was rebuilt on a newer engine, so its memory was mapped again in a new game played headless. Its battle now
  takes one-press picks (checked headless by picking the second move). Its DEX reads the cart's own tables (1,025 in the
  National list, a 214-long HOENN list) with EVOLVE (its newer evolution rows, with their conditions) and MOVES, and
  seen / caught from the save. Its GUIDE reads HERE's wild creatures, items and gifts and WHERE IS from the cart. It has
  no NEXT BOSS: the game renumbers its trainers and its trainer records carry no levels, so a team list would be wrong.
- **Generation 3 Evolved 1.1.7 gets the companion** too: party, bag with its item pictures and descriptions, battle with
  the foe's team, one-press picks, DEX and GUIDE, as on 1.1.3. It used to get only a basic party and bag with no item
  pictures. Its memory and tables moved again, so they were mapped in a new game played headless up to a wild battle.
- **Mu Magma gets the companion** on the desktop: party, bag, battle with the foe's team, place names and PC boxes, named
  from the cart. It is a pokeemerald-expansion 1.9 build with no reference build to match, so every address was found in
  a new game played headless up to the first battle. It now has one-press battle picks, a DEX (493 creatures, with
  EVOLVE and MOVES) and a GUIDE (HERE, WHERE IS and NEXT BOSS on Emerald's gyms and League, with its own teams), all
  read from the cart.
- **RiverTeal gets the companion** on the desktop: it is Emerald edited in place, so Emerald's reading with its own
  place names, items and move changes laid over (`gen_emerald_inplace_tables.py`). Its DEX is Emerald's; no GUIDE yet,
  and no FLY, field items or trade evolutions, which are Hoenn's.
- **Five more FireRed hacks get the companion** on the desktop: Saiph, Saiph 2, Sors, Adventure Red Chapter and Team
  Rocket: Jessie & James. Each runs on FireRed's RAM with its own names, types, moves, items, place names and icons read
  from the cart (`gen_cfru_tables.py`), with no DEX or GUIDE yet.
- **Newer builds of three hacks** read on the desktop: Crestfall 2.1.0 (its save pointers and tables moved; names
  still read from the cart), Crystal Advance Redux's 6-12-26 build (its own names again, since later creatures changed)
  and Rhythm 1.7.0 (1.6.0's tables).
- **Rhythm 1.7.0 gets a DEX and a GUIDE** on the desktop, read from the cart: 1,025 in the National list with EVOLVE
  and MOVES, seen / caught from where its engine keeps them, HERE's wild creatures, items and gifts, WHERE IS, and
  NEXT BOSS on its eight gyms and League (each leader, gym town and team as the game's own scripts give them). A new
  generator (`gen_guide_bosses_fr_rom.py`) reads a FireRed-based hack's gym and League bosses this way. Its champion
  isn't listed: the rival's teams it left behind are weaker than its League's, so the real one is someone else.
- **Dreams gets a DEX and a GUIDE** on the desktop, read from the cart the same way: its National list with EVOLVE and
  MOVES, HERE, WHERE IS, and NEXT BOSS on its eight badges (its Luna Boss holds the sixth), League and rival. The boss
  generator now passes over the old FireRed gym scripts a hack left behind, and never gives one leader two badges.
- **Saiph gets a DEX and a GUIDE** on the desktop, read from the cart: its National list (its later entries carry no
  height or weight in the game itself), EVOLVE and MOVES, HERE, WHERE IS, and NEXT BOSS on its eight gyms. Its League
  sets no flags the guide can follow, so NEXT BOSS ends there.
- **Saiph 2 gets a DEX and a GUIDE** on the desktop, read from the cart: its National list with EVOLVE and MOVES, HERE
  and WHERE IS. No NEXT BOSS: its gyms start their battles in a way of their own, so the guide can't tell its leaders.
- **Sors gets a DEX and a GUIDE** on the desktop, read from the cart: its list up to No. 912 (as far as its seen and
  caught marks go) with EVOLVE and MOVES, HERE and WHERE IS. No NEXT BOSS, as on Saiph 2: its gyms start their
  battles in a way of their own.
- **Team Rocket: Jessie & James gets a DEX and a GUIDE** on the desktop: FireRed's DEX (its tables are FireRed's), HERE
  and WHERE IS from its own wild table and maps, and NEXT BOSS on its seven gyms and its League, with the late teams
  it gives them.
- **Adventure Red Chapter gets a DEX and a GUIDE** on the desktop, read from the cart: its list to No. 1025 with MOVES
  (its evolution table is empty in the cart, so no EVOLVE), HERE, WHERE IS, and NEXT BOSS on the five badges its
  chapter gives, two of them won in a building rather than a gym.
- **Crown gets a GUIDE** on the desktop: HERE and WHERE IS from its own maps, and NEXT BOSS on the two gyms in the towns
  this beta reaches (the gyms past them are FireRed's, in towns it hasn't made its own yet).
- **Crestfall 2.1.0 gets a DEX and a GUIDE** on the desktop, read from the cart: its list to No. 1025, HERE, WHERE IS,
  and NEXT BOSS on its eight gyms, Elite Four and champion. Crestfall's place names (both versions) now show: they were
  read from the wrong spot and came out blank.
- **Emerald Extended Cut gets a DEX and a GUIDE** on the desktop, read from the cart: HERE, WHERE IS, and NEXT BOSS on
  its eight gyms (the eighth is the leader this version puts in Sootopolis) and the Elite Four.
- **RiverTeal gets a GUIDE** on the desktop: HERE and WHERE IS from its own maps. It has no NEXT BOSS, since its
  badges are handed out for the creatures you've caught rather than won in battle.
- **Liquid Crystal's GUIDE gets NEXT BOSS** on the desktop: Johto's eight gyms and the Elite Four, each with the first
  team you meet (not the rematch one).
- **Crystal Advance Redux's 6-12-26 build gets a DEX and a GUIDE** on the desktop, read from the cart: its list to
  No. 800 with EVOLVE and MOVES, HERE, WHERE IS, and NEXT BOSS on the seven Johto gyms the build reaches (each leader's
  first team, not the rematch one).
- **Party icons past the first 411 creatures** now show in the hacks whose names come from the cart (Crestfall,
  Petalburg Dynasty and the like): the icon table is read up to the egg's entry.
- **Blaze Black and Volt White read as themselves** on the desktop (not as Black / White): their own types and moves
  from the cart, and no GUIDE, since their wild creatures and trainers are their own. The library tag now says `PARTLY`
  for a hack whose GUIDE has only the wild creatures (and the next boss), not `FULL`.
- **Blaze Black's GUIDE**: both apps now read it from your cart, as they do the Redux builds': HERE with its own wild
  creatures by season and the items lying around, NEXT BOSS with its leaders', Elite Four's and N's own teams,
  EVOLUTIONS, and WHERE IS for its TMs, HMs and evolution items. Volt White still has no GUIDE.
- Desktop: a hack whose GUIDE has HERE and WHERE IS but no NEXT BOSS (RiverTeal, Saiph 2, Sors, Ruby Destiny and the
  like) now says so in the library's `PARTLY` line instead of "GUIDE has wild creatures only".

- **Windows build of the desktop host**: one portable zip that plays GBA, Game Boy and DS games, with an icon,
  a UTF-8 manifest and safe save / state writes on Windows.
- **Nintendo DS on melonDS** in the desktop host, with `DS LAYOUT` (six ways to place the two screens) and touch by
  mouse, finger or controller. `TOUCH WINDOW` (an experiment) puts the touch screen in a second window, for a
  second monitor or a two-screen handheld. In `TOUCH IN WING` a tap on the wing's touch screen pops it out large
  over the game; a tap outside or B puts it back. `TOUCH IN WING` and `WINGS` keep their wings on 2560 x 1600
  screens, roomy enough for the party's names, and EXPAND's picture stays between the wings. Fast forward in a DS game
  and in link play runs at `FF SPEED`, with its sound sped up when `FF MUSIC` is on.
- **DOCKED** on the desktop host (`SETTINGS` > `SCREEN`): `AUTO` turns it on for a TV or monitor with a controller
  (or `--docked` / `--handheld` from a launcher). DS games then keep a `DS LAYOUT` of their own (`WINGS` to begin
  with), and in every DS game the right stick moves a stylus pointer over the touch screen, floating it in where the
  layout hides it, with R3 to tap and drag. Docked, `UI SIZE` has its own pick for the TV (`LARGE` to begin with) and
  `TV SAFE AREA` keeps everything clear of a TV's cropped edges.
- **DOCKED** on Android (`SETTINGS` > `SCREEN` on both screens): `AUTO` turns it on when the game is on a TV or monitor
  (plugged in, a USB-C dock or cast to) and a controller is connected. A docked DS game then plays whole on the TV with
  `DS LAYOUT ON TV` (`WINGS` to begin with) while the phone keeps the companion, a 3DS game on a TV takes `3DS LAYOUT ON
  TV` (`ONE SCREEN`), `UI SIZE ON TV` (`LARGE` to begin with) sizes the wings, HUD and side panel, and the right stick
  moves a stylus pointer with R3 to tap and drag. R3 taps only while the pointer shows, so a stylus tap never switches
  the layout.
- **SWITCH GAME and instant resume** on the desktop host: `RESUME GAMES` is `ASK` (the old `ON`), `INSTANT` (straight
  back to the frame you left, no question) or `OFF`; the `GAME` menu's `SWITCH GAME` (also a `HOTKEYS` action) lists
  the six games played last and hops to one, keeping the game you leave exactly where it was.
- **Slow motion and TURBO RATE** on the desktop host: `SLOW HOLD` / `SLOW TOGGLE` hotkeys play at `SLOW SPEED`
  (0.75x, 0.5x, 0.25x, over fast forward), and `TURBO RATE` sets `TURBO A` / `TURBO B` to 8, 15 or 30 presses a
  second; both in `SPEED OPTIONS`, and kept per game with `THIS GAME ONLY`.
- **SKIP ANIMATIONS and RUN TOGGLE** on the desktop host: `GAMEPLAY` > `SKIP ANIMATIONS` keeps the game's own
  `BATTLE SCENE` off in the retail Gen 3 games (put back on when it's turned off), and the `RUN TOGGLE` hotkey flips
  `AUTO-RUN` with one press.
- **SAVE BACKUPS screen** on the desktop host: a game's options in the game list list its save backups, each
  checked (`OK` with play time and party for retail Gen 3 layouts, `DAMAGED`), and `RESTORE` one after backing up
  the save in use; a game that starts with a damaged GBA save says so.
- **SAVE SLOTS** on the desktop host: up to three saves of a game (GBA, Game Boy, DS, 3DS and PC fan games), each
  with its own states and CONTINUE point; a new game in an empty slot keeps the old save whole. Slots show badges,
  party, play time, place, next boss, caught count and HALL OF FAME; with two in use, a game asks WHICH SAVE? as it
  starts. The other slots wait in `DATA/save-slots/<game>/`, copied and checked byte for byte before a switch.
- **WHERE WAS I** on the desktop host: back at a GBA or Game Boy game after an hour or more, a card shows where you
  are, play time, badges, the party, the next boss against your top level and what's left to do here
  (`SETTINGS > APP > RECAP ON START`, on).
- **Per-game buttons and BUTTON PROMPTS** on the desktop host: a game's options in the game list give it its own
  `GAME BUTTONS` (kept in `DATA/game-controls/`), and `BUTTON PROMPTS` (`AUTO`, `LETTERS`, `SHAPES`) names the help
  bars' buttons as your controller prints them, shapes included, following `BUTTON LAYOUT` and `GAME BUTTONS`.
- **COMPANION OPENS AS** on the desktop host (Game Boy and GBA games): where the open companion goes, in every
  `COMPANION VIEW`, picked from drawn choices and kept per console and game by `LAYOUT FOR`: `SIDE PANEL, RIGHT`
  (the first choice: the companion takes a little under half the screen and the game shrinks to a whole size beside
  it), `SIDE PANEL, LEFT`, `OVERLAY` (the old `WINDOW`), `FULL SCREEN` and `SECOND SCREEN` (a borderless window on
  another display, there all the time; offered once one is found). `PANEL LOOK` makes the side panel `GLASS`. Left
  alone it's `AUTO`, from the same table as the Android app: a side panel, an overlay for a game the companion can't
  read, under the game in a window taller than wide. `WINDOW`, `SIDE PANEL`, `GLASS DRAWER` and `STEP BACK` moved
  there once and left `COMPANION VIEW`, where `WINDOW` is now `GAME ONLY`.
- **COMPANION OPENS AS** on Android too (one screen held sideways, Game Boy and GBA games and PC fan games): the
  same rows and words as the desktop host, without `SECOND SCREEN`. The side panel is now the first choice: it moves
  the game aside and shrinks it to a whole size, and takes your buttons while open (lock it with its tab to give them
  back). `OVERLAY` is the old `WINDOW`; `SIDE PANEL`, `GLASS DRAWER` and `STEP BACK` moved there once, and
  `COMPANION VIEW`'s `WINDOW` is now `GAME ONLY`.
- **OVERWORLD** on the desktop host: what shows while you walk, picked from drawn choices and kept per console and
  game by `LAYOUT FOR`: `GAME ONLY`, `SINGLE SCREEN WITH DETAILS` (the default, the HUD as before), `WINGS` (the game
  at its biggest whole size, the details in wings on both sides) and `BOTH SCREENS` (DS games). Its `DETAILS` page
  turns each detail on or off (`PARTY`, `MINIMAP`, `REPEL STEPS`, `WILD HERE`, `BAG`, `PC BOX`, and the new `MONEY`
  and `TRAINER CARD`, also in the HUD). The wings share the details by weight, the party heaviest; drag one to the
  other wing (or press Left or Right on its row) to keep it there, and `BALANCE ALL AUTOMATICALLY` lets them all go.
  Battles keep `COMPANION VIEW`'s look.
- **OVERWORLD** on Android too, with the same rows, words and ids as the desktop: the four looks, `DETAILS` and
  `BALANCE ALL AUTOMATICALLY`, kept per level by `LAYOUT FOR`. In `WINGS` a finger drags a detail to the other wing;
  on the `OVERWORLD DETAILS` page a tap steps a detail through off, shown and kept on the other wing. The HUD gains
  `MONEY` and `TRAINER CARD`. `WINGS` from `COMPANION VIEW` moves over once. **DS WING SIDE** comes over from the
  desktop: `TOUCH LEFT` turns `TOUCH IN WING`, `WINGS` and `TOUCH PIECES` round.
- **BATTLE** on the desktop host: what shows in a battle, kept per console and game by `LAYOUT FOR`:
  `BATTLE WINGS` (the default, now on DS games too in `DS LAYOUT` `WINGS`), `FULL SCREEN CARDS` or
  `SAME AS OVERWORLD`. `BATTLE DETAILS` picks the wings' details (`FOE`, `MOVES`, `YOUR SIDE`, `PARTY`, `CAUGHT`,
  `SPEED`; all on at first), shared by weight and dragged to the other wing as `OVERWORLD`'s, but
  kept apart. `FULL SCREEN CARDS` is the DS design on every console: the foe, your side, `FIGHT / BAG / PARTY / RUN`
  and your moves, four cards in six places; drag one to another place (a card there swaps with it), or step it on
  in `CARD PLACES`, and press the command and move cards' buttons. A DS game's battle with it plays in `ONE SCREEN`
  and its `DS LAYOUT` comes back after. The old two card design and the `WINDOW`, `GLASS DRAWER` and `STEP BACK`
  battle layouts are gone; `COMPANION VIEW` moved over once (`FULL SCREEN` to the cards, `BATTLE WINGS` and `WINGS`
  to the wings, the rest to `SAME AS OVERWORLD`) and stays only for PC fan games. `R3`'s tap switches `OVERWORLD`
  between `WINGS` and `SINGLE SCREEN WITH DETAILS`, or in a battle `BATTLE` between its wings and cards, and a hold
  opens that setting's picker.
- **BATTLE** on Android too, with the same rows, words and ids as the desktop: `BATTLE WINGS` with `BATTLE DETAILS`
  dragged between the wings, `FULL SCREEN CARDS` (the four DS style cards on GBA and Game Boy games too, dragged to
  any of six places, their buttons pressing the game's own) with `CARD PLACES`, and `SAME AS OVERWORLD`, kept per level
  by `LAYOUT FOR`. DS games get the battle wings in `DS LAYOUT` `WINGS`, and the cards in `ONE SCREEN`. The old two card
  design is gone; `COMPANION VIEW` moved over once and stays only for PC fan games. `R3`'s tap and hold work as on the
  desktop.
- **AUTO layout** on both apps: until you pick one, `OVERWORLD` and `BATTLE` follow `AUTO`, as `COMPANION OPENS AS`
  does, and their rows say `AUTO: ...` with the pick. `AUTO` goes by the game (GBA, Game Boy, DS, whether `EXPAND`
  and the companion know it) and the screen, shown on a new `AUTO LAYOUT` row: `PHONE SIDEWAYS`, `TABLET SIDEWAYS`,
  `UPRIGHT`, `TWO SCREENS` or `TV` (while `DOCKED` is on); on Windows and Linux the shapes read `WIDE WINDOW`, `WINDOW`
  and `TALL WINDOW`. It looks again as the screen
  changes. `FOLLOW AUTO AGAIN` at `GLOBAL` gives a look back to it; the old first choices (`SINGLE SCREEN WITH
  DETAILS`, `BATTLE WINGS`) at `GLOBAL` moved over to `AUTO` once.
- **AUTO for the screens** on both apps: `ASPECT`, `DS LAYOUT`, `3DS LAYOUT` and a fan game's view follow `AUTO` too
  until you pick one (`EXPAND` sideways, `ORIGINAL` with wings upright or where `EXPAND` doesn't know the game; DS
  `ONE SCREEN`, `TOUCH IN WING`, `STACKED` or `WINGS` and 3DS `WINGS`, `TOUCH IN WING`, `STACKED` or `ONE SCREEN` by
  the screen; fan games `FULL SCREEN` on a TV). `DS LAYOUT ON TV` and `3DS LAYOUT ON TV` stay their own picks and
  follow the TV column until set. `FOLLOW AUTO AGAIN` gives a row back; each old first choice moved over to `AUTO`
  once, a hand pick of the same value too.
- **COMPANION VIEW** on the desktop host: `BATTLE WINGS`, `GAME ONLY`, `WINGS` and `FULL SCREEN`: the game stays full screen in a battle and two cards in the look come up over its
  edges (or in the side bars when they're wide enough), the foe's (name, level, HP rope, kinds, a wild one's catch
  chance) and your moves' (`Strong`, `Weak` or `No effect` against it). `R3` puts them away for that battle.
  DS games in `FULL SCREEN` play in `ONE SCREEN` with the foe's card at the battle strip's left end and `Strong` /
  `Weak` tags on the strip's move buttons; `R3` peeks at the touch screen with a pointer the D-pad moves and A taps.
  `HIDE CARDS` (`SELECT` + L3) puts every card away for a clean screen; L3's `QUICK MENU` opens in DS games too.
- **FULL SCREEN** in Android's `COMPANION VIEW` (one screen, sideways): the companion as a window, and in a battle
  the look's foe card and moves card over the game's edges, as on the desktop host; a tap or `R3` puts them away,
  `HIDE CARDS` (`SELECT` + L3) every card. In a DS game the foe's card sits at the battle strip's left end.
- **Controllers**: hot plugging, several at once (a handheld's own controls and an Xbox pad together).
- **Shaders and colours** on the desktop host: `SHARP` and `xBRZ` scaling, `HANDHELD` and `OLED` colours,
  `BRIGHTNESS` (80% to 150%, 110% by default), `DIM COMPANION`, and `BACKGROUND` (`BLACK` by default with
  `OLED` and in every DS game, `DARK` with `DARK MODE`): true black round the game, the wings as near black cards with a faint edge (dark mode and themes
  reach them too), a thin grey gutter at the game's border, still wings dimmed after a minute and moved a pixel
  every few minutes against burn in. The wings fill the screen's height: the party as tall cards, the map round
  the player with badges, play time and money under it. Bezel bars above and below the game where there's room
  (`BEZEL STYLE` `BLACK` / `GLOW` / `THEME`, what they show picked in `LAYOUT`, the foe and matchups in a battle).
- **More in the bezel bars** on the desktop host: `NEXT BOSS AND CAP`, `CAUGHT HERE`, `LEAD POKEMON` (HP and EXP to
  go) and `LAST SAVED` (a warning after 30 minutes), the bottom bar starting on lead / next boss / money; an empty
  place borrows something neither bar shows, larger text, and the bars now show on 16:9 screens with the wings.
- **Redesigned wing cards** on the desktop host: rounded cards with a soft gradient and a type colour stripe,
  shiny star and held item marks, pixel headings (Silkscreen) and clear numbers (Atkinson Hyperlegible), HP
  bars that glide and cards that slide in when the party changes (`REDUCE MOTION` turns both off).
- **Wings that move**: a gold glow on a card that levels up, a popping new badge, money that counts to its new sum, bars that fade between words, and short notes over the right wing for a level up, a new area, a save or the spray wearing off (`REDUCE MOTION` stops the motion)
- **Battle wing**: the matchup wing lists the types the foe is weak to and, at its foot, the party Pokemon to switch to
- **Damage ranges and catch odds** on the desktop host: each move in the battle wing and the `BATTLE` tab shows the
  share of the foe's HP it takes (`31-37%`, `KO` / `KO?`), by Gen 3's damage formula, and a wild foe gets a `CATCH`
  line with its odds for a x1, x1.5 and x2 ball. DS games show the damage too, by Gen 4's and Gen 5's own steps, and
  so does the Android app's `BATTLE` > `INFO`, in GBA and DS games alike (the idea of showing it comes from FullDex).
- **UI SIZE, WING ROOM and STRETCH** on the desktop host: the menus, HUD, wings and companion are drawn a size
  smaller by default (`UI SIZE` `MEDIUM`; `LARGE` is the old size, `SMALL` smaller still), `WING ROOM` shares the
  width between the game and the wings (`AUTO` by default: `WINGS FIRST` while the game still fills 80% of the height, else
  `BALANCED`; or `GAME FIRST`, `BALANCED`, `WINGS FIRST`), `STRETCH` (off) lets
  the game lose up to 5% of its shape to fill the screen, and the zoom buttons turn `EXPAND` on themselves. The DS
  layouts with wings and the DS companion follow `WING ROOM` and `UI SIZE` too
- **Tap the HUD and zoom in WINGS** on the desktop host: the HUD's party slots, minimap, balls, `PC`, `BAG`, `WILD`
  and `COMPANION` answer a tap or click, the first click on the window counts, a tap on the party wing in a battle
  opens `PARTY`, and `SELECT` + Up / Down zoom the game's area in `WINGS`
- **Wing look and clicks** on the desktop host: `WING LOOK` (`COMPACT`, `COMFY`, `BIG`) sizes the wings, `BACKGROUND` `BLUR` puts a blurred copy of the game behind the cards, a click on a wing opens the companion on its page, the map wing shows this area's wild kinds as icons (the ones not caught yet faded), and a small card at the bottom of the left wing shows the buttons when no bar does
- **Narrow wings that read** on the desktop host: on a 1920 x 1080 handheld the party cards' HP numbers sit under
  the HP and EXP bars instead of over them, the level stays clear of the creature's icon, and the battle wing gives a
  long move name its own line (its PP moved down beside POW and ACC), shows the matchup as `2x` / `1/2x` rather than a
  cut word, splits the foe's ability and item by their lengths, and shortens SPEED and SWITCH TO before cutting them
- **Fuller wings** on the desktop host: an EXP bar under each HP bar, an outlined card with a ball for each free
  party place (seen on dark wings too), long names given the level's room before they're cut, badges as eight
  dots, the next boss and this area's catches under the map, nothing the bars already show said again, and bar
  text a size larger (a step smaller when three places wouldn't fit).
- **Game folders and saves beside games** on the desktop host: folders picked in the app (`GAME FOLDERS`,
  a folder browser that works with a controller) are listed with up to three levels of folders inside them (as upstream's 1.7.1 does), and their GBA / Game
  Boy saves sit next to the game (`SAVES BESIDE GAMES`, on), so an existing emulation folder works as it is.
- **Full screen** on the desktop host: `FULLSCREEN` (borderless) switched any time by F11, Alt+Enter, L3 + R3, the
  game menu or `SETTINGS`, remembered, and on by default the first time on a handheld's screen.
- **Button layout and hotkeys** on the desktop host: `BUTTON LAYOUT` `XBOX` (the default on a first start; an existing setup keeps its own) / `NINTENDO` picks which face button is
  A; R2 fast forwards while held, L2 steps the game speed and L3 opens the quick menu by default, as on Android (L2 / R2 stay the DS controls in a DS game);
  a tap on R3 switches WINGS / BATTLE WINGS (in a DS game it steps the DS layouts, skipping any that look the same
  on your screen), a hold picks a view; the triggers, sticks and extra
  buttons (GUIDE, SHARE, back paddles) can each be given a job in `HOTKEYS`: game menu, companion, fast forward,
  states, screenshot, full screen, DS layout, swap screens, zoom in / out. `HOTKEYS` lists every job by group
  (Speed, Zoom, Screen, Menus, States, Game) in two columns, `Controller` and `Keyboard`, each set on its own (`SELECT`
  + R, F1), set by pressing them, and adds `FF FASTER` / `FF SLOWER`, `ZOOM TOGGLE`, `LEAVE FULLSCREEN` and
  `QUICK MENU` (`DATA/hotkeys.ini`). The Android app's `HOTKEYS` page in the Ropeaway looks is the same page,
  with `FF FASTER` / `FF SLOWER`, `ZOOM TOGGLE`, `ZOOM IN` / `ZOOM OUT` and the same controller combos (`SELECT` +
  the D-pad, `SELECT` + R3). EXPAND's camera eases in for text,
  menus and battles and back out after, like the Android app's.
- **The companion's `HOTKEYS` in two columns** (Android, while you play): `SETTINGS` > `HOTKEYS` on the companion lists
  the hotkeys by group with a `CONTROLLER` and a `KEYBOARD` column, as the desktop's page; a row asks `SET CONTROLLER`
  / `SET KEYBOARD` or `CLEAR` for a column, and what you press replaces only that column (PokeDaisy's page has one
  value a hotkey, and new buttons replace the keyboard key too).
- **Touch and orientation** on the desktop host: touch and the mouse on the game list, menus and companion,
  `GAME TOUCH` (`DS SCREEN ONLY` / `OFF`) for the game itself, and `ORIENTATION` turning the whole picture and touch
  for a screen mounted upright or upside down.
- **Android's settings menus** on the desktop host: the companion's `SETTINGS` in the app's groups and order, and
  a picker for `COMPANION VIEW` and `DS LAYOUT` that draws every choice, from the companion or the game list.
- **LANGUAGE** on the desktop host (`SETTINGS` > `APP`, in the game list and the companion): the Android app's
  translations of the companion and the menus in French, German, Italian, Spanish and Brazil's and Portugal's
  Portuguese, and Japanese and Korean (their letters drawn from the app's PixelMplus and Galmuri, `3ds/tools/gen_font.py`;
  the lines the app's tables have in them, about 750 each). `AUTO` follows the game's language (a Japanese or Korean
  cart too), else the computer's. Rows only the desktop has stay in English for now.
- **Game grid with box art** on the desktop host: the game list is a grid of box art (libretro thumbnails, then
  SteamGridDB with your own key; your own picture wins), each game with its system, `ORIGINAL` / `ROM HACK` and its
  version; `GAME FOLDERS` and `SETTINGS` in a slim top bar; `CHOOSE BOX ART` (a picker over every cover found, see below) and
  `RENAME` from `X`, a right click or a long press; D-pad, mouse, wheel and touch.
  Tiles are box shaped (3:4) with the art filling them, long names wrap to up to three lines, `SYNC BOX ART` fetches
  every game's art with progress (`MISSING ONLY` or `ALL AGAIN`), an original under any file name gets its box from
  its header's game code, and a hack with no art of its own gets its base game's box with a name banner.
- **DS wings** on the desktop host: `TOUCH IN WING` puts the touch screen in one wing and the companion's party in
  the other; `WINGS` is `ONE SCREEN` with party and trainer panels in both wings and the touch screen floating in;
  `TOUCH PIECES` takes the touch screen apart into its buttons, each on a card in the wings, balanced between them
  (HeartGold / SoulSilver's and Platinum's battle menu, moves, bag and party; other screens and games get the screen's
  two halves).
- **One picture in `ONE SCREEN`** (DS, desktop host): in HeartGold / SoulSilver's and Platinum's battles the command
  and move buttons are lifted off the touch screen into a strip along the battle's foot (taps press them), and when
  Platinum wants the touch screen for anything else the two screens sit side by side instead of the touch screen
  floating over a dimmed game. A battle's bag or party shows both screens side by side too, the strip only appears in a
  battle, and HeartGold / SoulSilver's X menu panel and save YES / NO sit over the top screen. Menus are joined pages:
  HeartGold / SoulSilver's party and dex front page show the touch screen alone, the bag and options the touch screen
  with the top screen's description or frame strip over it, and Platinum's dex both screens. After FullDex's
  one-screen view.
- **3DS battle strip in `ONE SCREEN`** (desktop host): in X / Y and Omega Ruby / Alpha Sapphire, while a battle menu
  waits, its buttons (command menu, then the moves, Mega in ORAS, and back) are cut from the touch screen and laid along
  the bottom right of the top screen, clear of the player's HP box; a click presses them. The command menu is cut to
  shape (`strip_mask`, both apps): its buttons keep their touch-screen places in one cluster at the bottom right, each
  cut along its own edge with a soft shadow, instead of as boxes; the moves, Mega and back are cut the same way, in
  their row. Found by colour dots on the buttons themselves, so they show on every battle background, and not
  by game memory. X / Y's Mega button comes once its screen is measured. Ultra Sun and Ultra Moon
  take FullDex's one-screen battle buttons instead (ported from its Ultra Sun / Ultra Moon add-on): FIGHT beside
  POKEMON over BAG with RUN under them, the moves stacked at the bottom right with Z-Power or Mega beside them, the
  four targets in a 2 x 2 grid, the yes/no bars and a move's details, each cut out along its own outline.
- **Ultra Sun and Ultra Moon's touch-screen pages swap in on `ONE SCREEN`** (desktop host, on Azahar and NATIVE 3DS,
  `ONE SCREEN` and `WINGS`): the party, bag, Pokedex, summary, ride list, save question, the battle's bag and party
  and the X menu's other pages show the touch screen instead of the top one while they are up, and the game comes
  back when they close. Found on the touch screen (its back button, lit or dimmed, or the message box), not game
  memory; SWAP SCREENS shows the top screen during one.
- **SWAP SCREENS during an Ultra Sun / Ultra Moon touch-screen page shows both screens** (desktop host, Azahar and
  NATIVE 3DS, `ONE SCREEN` and `WINGS`): side by side, as large as they fit, so a summary's stats sit beside its moves
  and the bag's description beside its list, until the page closes (before, SWAP SCREENS showed the top screen alone).
- **Ultra Sun and Ultra Moon's X menu in `ONE SCREEN`** (desktop host, on Azahar and NATIVE 3DS): the menu the game
  keeps on the touch screen stands at the right of the top screen instead, ported from FullDex's add-on: the six
  options cut out of its background with their names white on a dark edge, L and R keys for the two pages (the other
  page's green "!" on its key), back and SAVE. A gold ring follows the game's cursor so a controller on a TV plays it
  with the D-pad, A and Y; a click presses an option. The page an option opens brings the touch screen in until the X
  menu is back. Found by the menu's own colours (Ultra Sun's yellow, Ultra Moon's blue), not game memory.
- **Sun and Moon in `ONE SCREEN`** (both apps, `ONE SCREEN` and `WINGS`): the same battle buttons, X menu at the right
  and touch-screen pages as Ultra Sun and Ultra Moon, with Sun and Moon's own art, outlines and colours (measured on
  Sun; Moon shares its screens but hasn't been played yet). `SAVE` is one of their X menu's options, not a bar.
- **BATTLE BUTTON LOOK** (both apps, `SETTINGS` > `BY CONSOLE` > `3DS`): three looks for the battle buttons of Sun,
  Moon, Ultra Sun, Ultra Moon and Prismatic Moon in `ONE SCREEN` and `WINGS`. `REDRAWN` (the default): slanted plates in
  the game's colours with icons and large letters, FIGHT the biggest, the moves stacked with their name, type, PP and
  effect lifted from the touch screen. `GAME ART`: the game's own pieces, a third larger with a thick rim. `LOW ROW`:
  the redrawn plates in one row along the bottom, the moves two by two. A gold edge follows the game's cursor on the
  commands too, and a Z-move's gold bar shows in its own move's place, not always the last (it read as the target
  picker before).
- **3DS battle strip, X menu and pages on Android** (`3DS LAYOUT` `ONE SCREEN` and `WINGS`): the desktop's strip
  for X / Y and Omega Ruby / Alpha Sapphire (`N3dsStrip.kt`, the same tables and placement as `n3ds_strip.h`): the
  battle buttons along the bottom right of the picture, the X menu in a column at its right edge, and the games'
  pages beside the game; and Ultra Sun / Ultra Moon's FullDex pieces (`N3dsUsum.kt`, the same reader, outlines and
  placement as `n3ds_usum.h` and its X menu): the battle buttons cut along their outlines at the bottom right, the X
  menu drawn at the right, and their pages with the touch screen alone. The touch screen is read about twelve times a
  second from Azahar's screenshot of it.
- **3DS hacks in `ONE SCREEN`** (both apps): X Legacy / Y Legacy take X / Y's battle strip, X menu and pages, Rising
  Ruby / Sinking Sapphire take Omega Ruby / Alpha Sapphire's, and Prismatic Moon takes Ultra Moon's FullDex pieces, by
  their own title ids (FullDex itself knows only the six originals).
- **X, Y, Omega Ruby and Alpha Sapphire's X menu and pages in `ONE SCREEN`** (desktop host, Azahar and NATIVE 3DS,
  `ONE SCREEN` and `WINGS`): the X menu the game keeps on the touch screen stands in a column at the right of the top screen, as FullDex lays it
  out: the six options cut from the touch screen with the game's red cursor round the one it is on, and the close
  button; a click presses one. The pages it opens (party, bag, summary, Pokedex, map, trainer card, save question)
  show both screens side by side while they are up, and SWAP SCREENS shows the touch screen alone. Found by the touch
  screen's colours (the menu's grey, the pages' bar along their foot: grey in X / Y, teal in ORAS), not game memory.
- **3DS `ONE SCREEN` side panel** (desktop host, Azahar and NATIVE 3DS): when the window has room beside the top
  screen (a 16:9 TV's bars), the touch screen shows there small and live, so Omega Ruby and Alpha Sapphire's DexNav
  and AreaNav, X and Y's PSS or the Rotom Dex map stay in sight; a click brings it in over the game.
- **Hold L2 (Tab) to peek at a 3DS game's touch screen** (desktop host): a tap still brings it in or out, but held it
  stays in only until you let go, for the screens X, Y, Omega Ruby and Alpha Sapphire keep on the touch screen outside
  a battle (PlayNav and its DexNav, the PSS, Amie) in `ONE SCREEN` on a TV.
- **Low PP warning** on the desktop host: a move's PP turns orange at a quarter left (2 where the full PP isn't known)
  and red at 0, in the summary, the party's move list and the battle's moves.
- **Team check** on Android and the desktop host: GUIDE > NEXT BOSS has a TEAM CHECK section under the next boss's team:
  LEAD WITH, and for each of the boss's creatures the party member that hits it hardest (BEST), the one it hits hardest
  (RISK) and NO ANSWER in orange when nothing hits it super effectively, by type chart and moves only.
- **Gold and Silver guide** on Android and the desktop host (USA / Europe copies): GUIDE has HERE (each version's own
  wild Pokémon by time of day, items, gifts and trades), NEXT BOSS from the first gym to the champion and beyond, and
  WHERE IS, read from data checked byte for byte against both carts.
- **Level cap** on the desktop host: SETTINGS > GAMEPLAY > LEVEL CAP takes the next unbeaten leader's top level as the
  cap, named under GUIDE > NEXT BOSS, and party levels past it show orange.
- **Save state slots** on the desktop host (GBA and Game Boy): ten per game in the companion's STATES tab, each with a
  picture and the time it was saved; the save / load hotkeys follow the picked slot, and slot 0 is the old single state.
- **Resume games** on the desktop host (GBA and Game Boy, like DS's AUTO-RESUME): leaving a game keeps a state, and
  the next start asks CONTINUE or START FROM SAVE (SETTINGS > APP > RESUME GAMES, on); the save file is never touched.
- **Rewind on the desktop host, DS too**: a `REWIND HOLD` hotkey (any HOTKEYS button, or R on a keyboard) rewinds
  while held; DS games keep a state a second for the last 20 s, never taking back the battery save.
- **Rumble** on the desktop host (SETTINGS > CONTROLS > RUMBLE, off): the controller buzzes as a battle starts,
  harder for a shiny foe, and with a rumble cartridge.
- **Per-game settings** on the desktop host (SETTINGS > APP > THIS GAME ONLY): a game keeps its own settings in
  `DATA/game-settings/`, while buttons, hotkeys, the window and the like stay program-wide.
- **Per-game looks** on the desktop host (SETTINGS > DISPLAY OPTIONS > LOOK > THIS GAME, and a DS game's SET tab):
  a game keeps its own SHADER, COLORS, FILTER, GRID and BRIGHTNESS in `DATA/game-looks/`, on top of the usual or
  THIS GAME ONLY settings. COLORS adds two community profiles (public domain, Pokefan531 and hunterk):
  `BACKLIT` (libretro's sp101-color, the GBA SP AGS-101) and `VBA` (libretro's vba-color).
- **Shader presets** on the desktop host (SETTINGS > DISPLAY OPTIONS > SHADER > PRESET): any RetroArch `.slangp`
  preset put in `DATA/shaders` (the libretro slang-shaders collection or any other) draws GBA, Game Boy and DS games,
  run by librashader on an OpenGL 3.3 context of its own whatever renderer draws the window; kept per game by LOOK.
  None are bundled. Without OpenGL 3.3, or when a preset doesn't load, the game is drawn SHARP with a notice.
- **Power profiles** on the desktop host (SETTINGS > APP > POWER PROFILE, once BATTERY SAVER): `PLUGGED`, `BATTERY`
  (fast forward capped at 3x, xBRZ and PRESET drawn as SHARP, the companion and game list redrawn half as often, DS 3D
  at most 2x) and `DOCKED` (fast forward at most 4x), each editable, `AUTO` picking by the dock and the battery.
- **DS time of day and Berry Pots** on the desktop host: the DS facts wing shows MORNING / DAY / (EVENING) / NIGHT,
  and HeartGold / SoulSilver get their party and facts wings with each Berry Pot's berry, stage, time left and DRY.
- **DS buttons as a GBA game's** on the desktop host: `HOTKEYS` now apply in DS games too, so by default LT / RT
  zoom (the game against the wings), L3 fast forwards (new on DS: three frames a turn, muted), R3 steps / picks the
  DS layout, `GUIDE / HOME` opens the quick menu and SELECT + R3 swaps the screens; `USUAL USE` on LT / RT gives
  back the DS's own L2 quick menu and R2 swap.
- **The companion follows the look** on the desktop host: `THEME` now starts on `THE LOOK'S`, so the companion inside a game wears `STICKER`, `HANDHELD` or `NIGHT TRAIL`'s colours as `APP THEME` is; PokeDaisy's colour and holiday themes are gone (a saved one follows the look). Your own themes from `MY LOOK` still work.
- **The companion wears the look** on the desktop host: with `THEME` on `THE LOOK'S`, the companion inside a GBA game (its tabs, `SETTINGS` and questions) is drawn in `STICKER`, `HANDHELD` or `NIGHT TRAIL`'s rounded cards, colours and font, as the game list's pages are, instead of the old pixel windows. A theme you pick in `THEME`, a font from `MY LOOK` and the Game Boy games' own windows still win.
- **STICKER frame instead of DAISY** on Android: the built-in `OVERLAY` frame is now `STICKER` (the look's sage, a cream card and an ink outline round the screen, no flower mark); a saved `DAISY` pick wears it.
- **DS companion in the app's look** on the desktop host: the DS companion, pause screen and toasts use the theme's
  backdrop, windows and tab colours (and `DARK MODE`) like the GBA companion, and fill the window at `UI SIZE`'s
  scale instead of a small fixed box.
- **The full DS companion** on the desktop host: DS games get the handheld core's companion (`PARTY` summaries, `BAG`
  pockets, `DEX` pages, `MAP` with `PLACES`, `GUIDE`, and `BATTLE` with the foe and your moves' verdicts) instead of
  a text list, with the desktop's DS rows under its `SETTINGS`; HeartGold and SoulSilver (USA) get it all too, on
  the app's HeartGold field read (`BATTLE`, auto battles, the HUD and wings with the party's icons).
- **FireRed rev 0's tables**: the USA/Europe 1.0 cart gets the `DEX` pages, the `GUIDE`'s trainers and wild
  Pokemon, and the foe's team in `BATTLE`, on the desktop, the 3DS port and Android alike.
- **LeafGreen rev 0's foe team**: the USA 1.0 cart shows the trainer's whole team in `BATTLE` (FireRed rev 0's
  battle RAM, which it shares), on every platform.
- **Foe teams in six hacks**: Gaia, Odyssey, Unbound, Heart and Soul, Radical Red and Celia's hack show the trainer's whole team in `BATTLE`,
  on the desktop, the 3DS port and Android alike.
- **ASPECT starts on EXPAND** on the desktop host (Android starts on `ORIGINAL`), so `AUTO ZOOM IN` and the zoom hotkeys work
  from the first game; `ORIGINAL` stays a choice, and a pick you made is kept.
- **The game grid** on the desktop host: whole covers (never cropped), a `FULL` / `PARTLY` / `PLAY ONLY` tag from
  the companion's own detection (`COMPANION` in a game's options says what's missing), `ROMHACK` on every hack's tile,
  SteamGridDB art only for the same name and in English (its escaped "Pok\u00e9mon" read as the word it is, spaces and
  "and" not counting, and a hack left on its base game's box looked for again once), and dialogs drawn over the dimmed art.
- **CHOOSE BOX ART picker** on the desktop host: a game's `CHOOSE BOX ART` option shows every cover as a grid, like
  SteamGridDB's own picker in Steam's Big Picture: the pictures in its box art folder first (its box art, then the
  alternates), libretro's cover and the base game's box, then every SteamGridDB grid for the game, a page at a time as
  you scroll, each tagged with its source and size. `SHAPE` shows box shaped covers or all of them, `SEARCH AGAIN`
  types another name and picks SteamGridDB's game from a list, `FROM URL` takes a copied or typed link and `FROM FILE`
  browses for a PNG or JPG. A pick is the game's own art: `SYNC BOX ART` never replaces it.
- **Box art folders** on the desktop host: a game's chosen art is a plain picture named after the game
  (`Pokemon Emerald.png`, any case, with or without the é or the "Pokemon "), in a `boxart` folder beside the ROMs
  (`BOX ART LOCATION` > `BESIDE GAMES`, made only when the first picture is saved) or in one folder of your own with a
  folder per console (`ONE FOLDER`). `Name 1.png`, `Name 2.png` and so on are alternates, yours or kept by the program:
  a new pick turns the old one into the next free alternate, nothing is ever overwritten, and picking an alternate
  swaps the names. Art picked in an older version is copied over once and left where it was.
  `A FOLDER PER CONSOLE` picks a box art folder for each console anywhere, a picture is matched by the game file's
  name without its extension (or the list's name), new art takes the file's name, and `NAMES THAT MATCH NO GAME`
  lists the pictures no game claims.
- **Black, White, Black 2 and White 2 on the desktop host**: the USA / Europe carts (any dump with their header) get the
  whole DS companion (`PARTY`, `BAG`, `DEX`, their own Town Map in `MAP`, `GUIDE`, `BATTLE`), the party and facts wings,
  the HUD and EXPAND, on the app's Gen 5 reader and field reads.
- **Origin HeartGold's type chart on Android** is found inside the game's own code, so other dumps of the same build
  read the right matchups instead of stray bytes.
- **Renegade Platinum on the desktop host**: its own names, species types, moves, Fairy type, type chart, TMs and icon
  palettes come from the cart, so `PARTY`, `BATTLE` and `DEX` show the hack's data; its `GUIDE` tab is hidden (as on
  Android), and so is Origin HeartGold's.
- **Origin HeartGold's `GUIDE` on the desktop host** (and on Android since the DS hacks' guide came over): `HERE` lists the wild
  creatures where you stand by time of day, read from the cart's own map headers and encounter tables, and the `DEX`
  page's where-to-find uses them too. `NEXT BOSS` shows the next gym leader or League member with the hack's own team,
  read from the cart's trainer data, in the order of their levels (Kanto's leaders first).
  `HERE` also lists the item balls and hidden items where you stand, from the cart's map events and scripts.
- **Renegade Platinum's `GUIDE` on the desktop host** (and on Android since the DS hacks' guide came over): `HERE` lists the wild
  creatures where you stand by time of day, from the cart's own map headers and encounter tables, and `NEXT BOSS` shows
  the next gym leader or League member with the hack's own team, read from the cart's trainer data.
  `HERE` also lists the item balls and hidden items where you stand, from the cart's map events and scripts.
- **Origin HeartGold's `BATTLE` on the desktop host**: its own battle engine's objects are read (as on Android): your
  creature and the foe with their stats, types and moves, and a trainer's team.
- **Origin HeartGold on the desktop host**: `PARTY`, `BAG`, `MAP` and `DEX` (Pokédex pages, pictures, learnsets,
  machines, evolutions) on its own save offsets, with its species, moves, items, Fairy type and type chart read from
  the cart. No `BATTLE` panes yet.
- **DS EXPAND** on the desktop host: Platinum, HeartGold and SoulSilver (and the games built on them) draw their world past
  the top screen's edges, Android's EXPAND (`pk_nds_wide.cpp`) on the desktop's melonDS, with the GBA's zoom steps and
  AUTO ZOOM IN.
- **The game list's header** on the desktop host: the app's daisy, redrawn as 16 x 16 pixel art, beside the PokeDaisy
  name, instead of "PokeDaisy Windows" / "PokeDaisy Linux" (the window title and SETTINGS' HOST row keep the platform).
- **DEX for expansion hacks** on the desktop host and the 3DS port: Heart and Soul, Wishes of Tomorrow, Dreamstone
  Mysteries and Lazarus (and any pokeemerald-expansion game whose gSpeciesInfo the ROM is seen to hold) get the `DEX` tab, read
  from the game's own species data (Lazarus, which zeroes the species it leaves out, is checked on another one); the game grid's support tag asks the same rule.
- **Monomyth's DEX** on the desktop host, from its own tables (its pages, smol pictures and region list), and **metric
  units** on the `DEX` page of every GBA game whose cart uses them (Monomyth, the European and Japanese carts), as in the app.
- **EGG GROUP on the DEX page** on the desktop host for the GBA games, read from each game's own base stats (Monomyth's
  packed into one byte), as the app shows them.
- **Amethyst 1.4.3's DEX** opens on the desktop host: the check that its tables are where we think now reads the first
  Pokemon's entry under the game's own number (No. 301 there) instead of assuming No. 1.
- **Modern Emerald's DEX tab** on the desktop host, and in the app too: its 215 Hoenn and 432 National, with SEEN / OWN
  from its own save layout, and `EVOLVE`, `AREA` and `MOVES` on each entry (`MOVES` follows the save's POKéMON MOVEPOOL
  setting, as the game does).
- **Emerald Seaglass's DEX tab** on the desktop host, in the game's own numbering (Hoenn first), read from its species data,
  with `EVOLVE`, `AREA` and `MOVES` on each entry (`MOVES` lists what the Pokemon can be taught instead of TMs and HMs).
- **HIDDEN ability, GENDER ratio, CATCH RATE and stat TOTAL on the DEX page** on the desktop host for the GBA
  games, on a window big enough for them (the 3DS page keeps its old lines), as the app shows them.
- **Monomyth's DEX sections and GUIDE** on the desktop host: `EVOLVE` (its own eight-row evolution table and methods),
  `AREA` and `MOVES`, and the guide's trainer teams and wild tables (its trainer parties sit behind a header of its own).
- **Amethyst 1.4.3**: its own config (PARTY, BAG, BATTLE with the foe's team, DEX, GUIDE, the PC) instead of 1.4.1's
  guessed one, which read the wrong ability names and foe teams; on the desktop, the 3DS port and Android alike.
- **Team Rocket Dragonsden 2026 (Spanish)** on the desktop host and the 3DS port: PARTY, BAG, BATTLE, MAP, DEX and GUIDE,
  from the app's own data for that build (it played with no companion before).
- **Modern Emerald 3.6** on the desktop host and the 3DS port: PARTY, BAG, BATTLE and MAP, as in the app, with its types
  and type chart following the settings the save picked (MODERN TYPES, FAIRY TYPE, TYPE CHART, the randomizer's types).
- **Let's Go's DEX** on the desktop host and the 3DS port, from the app's tables for it (its own numbering, Kanto first,
  and the seen / caught bits the game keeps outside its save blocks).
- **Petalburg Dynasty 1.12.2**: a new supported hack (pokeemerald-expansion 1.16.4, its sha1 only): PARTY, BAG, BATTLE
  with the foe's team and the battle buttons, MAP place names and the GUIDE's wild Pokemon on the desktop, the 3DS port
  and Android, and its DEX on all three.
- **R.O.W.E.'s GUIDE**: HERE lists the wild Pokémon of the place you're in, read from the game's own tables (a wider
  header than Emerald's, with day and night sets), on Android, the desktop host and the 3DS port. Its gyms come in any
  order, so there's no NEXT BOSS.
- **Petalburg Dynasty's Tera type**: BATTLE shows a Terastallized Pokémon's Tera type, and the verdicts and weaknesses
  that go with it, on Android, the desktop host and the 3DS port. A Stellar Tera keeps its own types.
- **FF MUSIC's STEADY on the desktop**: in GBA games, each song is recorded on its own on a second core the first time
  the game plays it, cut where the sound engine loops, and plays at its normal speed while the game races, as on
  Android. It's the default for new setups. Clips are WAVs in `ffmusic/` beside the saves, 1.5 GB at most; there's no
  background pass over every song.
- **SCENE SPEEDS on the desktop, and GAME SPEED that works there**: `SPEED OPTIONS` gets `BATTLE`, `TEXT`, `MENU`,
  `BIKE` and `SURF SPEED` in Game Boy and GBA games, as on Android (`MENU SPEED` where `EXPAND` reads the screen).
  `GAME SPEED` was shown on the desktop but never applied; it now sets the pace in between.
- **Finer GAME SPEED steps, sound at its own pitch** on the desktop host: `1.15x`, `1.25x`, `1.75x` and `2.5x` join
  `1x` to `4x` and the slow two, and the game's sound is time stretched to keep its pitch at any `GAME SPEED` or
  `SCENE SPEEDS` pace instead of rising or dropping with it. An older `settings.ini` keeps its pick.
- **GAME SPEED in HOME's settings on Android**, with `0.75x` and `1.25x` steps: set the normal pace of every game that has
  no pick of its own, without fast-forward; a game's own `GAME SPEED` still wins.
- **Settings rows that now do what they say** on the desktop host: `FF MODE` `SMART` drops fast-forward to 1x while a
  GBA battle waits on its menus and on a menu screen (where `EXPAND` reads it), `GAME VOLUME` and `MUTE GAME` set the
  game's sound, `AUTO-RUN` runs while you walk on the field, and the `STATES` tab's `UNDO SAVE` and `UNDO LOAD` put
  back the last save over a card or the game from before the last load. The manual no longer lists `CHEATS`, which
  the desktop doesn't have yet.
- **FF SPEED from 1.5x** on the desktop host: `1.5x`, `1.75x`, `2x` (still the default), `3x` up to `10x` and `MAX`,
  where it used to start at `2x`. The bottom bar writes the speed as `FF x1.75`. An older `settings.ini` keeps its pick.
- **TRADE EVOS on the desktop**: in the English FireRed (rev 1), LeafGreen and Emerald, a party Pokémon that would
  evolve by trading gets `EVOLVE` on its summary, and the game plays its own evolution, as on Android.
- **NUZLOCKE on the desktop**: the Android app's tracker and its tab (under `MORE`): one encounter per area, fainted
  Pokémon out for good, fixes by hand, `DUPES CLAUSE`, `WARNINGS` and `NEW RUN`, in the same GBA games. Each game's run
  is kept in `nuzlocke/` beside the saves, in the app's own format.
- **LAYOUT** on the desktop host (`SETTINGS` > `SCREEN` > `LAYOUT`, replacing `BEZEL BARS`): the top bar, the bottom
  bar and the right wing are each an ordered list you turn items on and off in and reorder. Defaults: top = place,
  clock, battery (on battery only), badges, play time, money, next leader, level cap; bottom = caught and seen, zoom %
  (3 s after a change), game speed (when not 1x), the spray's steps (while active), area encounter (Nuzlocke used /
  free, else caught here); right wing = map, next boss (its team with levels and type pills), here, quick bag, tip or
  party weaknesses, state buttons. A full bar shortens the place, then drops play time, then money; the wing drops
  from the bottom, the buttons staying. New wing sections: items here, TMs here, ready to evolve, Nuzlocke. Party
  cards get type pills (`PARTY TYPES`). Kept per user, not per game.
- **The desktop's WINGS polish**: the right wing lists this area's wild kinds (`HERE`: icon, levels, a tick once
  caught) and a `QUICK BAG` (balls, healing, repellents and the steps left on one), with `SAVE STATE` and
  `CLOSE GAME` buttons at its foot (the close asks first, `Cancel` picked). The bezel bars never say a thing twice
  (a filler included): the top one defaults to the place, the clock and the next boss with its cap, the bottom one
  to `BADGES n/8`, the play time and the money, and the zoom reads as a share of the picture (`ZOOM 75%`).
- **TRADE SAVES on the desktop**: a GBA game's options (or `SETTINGS` > `SAVES` > `TRADE SAVES`) trade or send
  a PC box Pokemon between two games' saves with the games' own rules (the islands link gate, the regional dex,
  trade evolutions), as the Android app does. `SAVE BOTH` backs up and checks both saves, and puts the first back
  if the second can't be written.
- **IMPORT SAVES on the desktop**: `SETTINGS` > `SAVES` > `IMPORT SAVES` (or a game's `IMPORT SAVE`) finds saves
  from RetroArch, mGBA, DeSmuME, melonDS, NO$GBA, Azahar and Citra in their usual folders, matches each to a game by
  name (3DS by title), says whether it is new, newer, older or the same as the game's own, and brings it in fixed:
  RetroArch's compressed saves unpacked, NO$GBA / Action Replay headers and DeSmuME's footer taken off, sizes evened
  out. The game's own save is backed up first and the new one read back; `IMPORT ALL NEW` fills every game with no
  save. The save a game already plays isn't listed as another emulator's (on Windows it was, as a `GAME FOLDER` row,
  when its path was spelled with `\` on one side and `/` on the other).
- **IMPORT SAVES on Android**: `TOOLS` > `IMPORT SAVES` (or a game's `IMPORT SAVE`, which replaces `LOAD SAVE`) finds
  saves from RetroArch, DraStic, Pizza Boy, My Boy, EmuDeck-style `Emulation/saves` and the game folders, matches each
  to a game by name, says whether it is new, newer, older or the same as the game's own, and brings it in fixed the
  desktop's way (RetroArch's compressed saves unpacked, NO$GBA / Action Replay headers and DeSmuME's footer taken off,
  sizes evened out). The old save is kept as a dated backup and the new one read back first.
- **PATCH A ROM on the desktop**: `SETTINGS` > `LIBRARY` > `PATCH A ROM` (or a `.bps` dropped on the game list)
  finds the game the patch is for in the game folders by its size and CRC32, shows what it will do, and writes the
  patched game beside the player's games of its kind, named after the patch, as the Android app does. The base game
  is never touched.
- **IPS and UPS patches** in PATCH A ROM, on both apps: `.ups` finds its game by size and CRC32 like `.bps`; `.ips`
  (and IPS32) names no game, so `PICK ITS GAME` lists the player's games it fits, a known clean base first, and the
  details say the base can't be checked. A patch dropped on the desktop window or opened with the Android app can be
  any of the three.
- **xdelta patches** in PATCH A ROM, on both apps: `.xdelta` / `.vcdiff` (VCDIFF with xdelta3's per-window checksums)
  for DS hacks. It names no game, so `PICK ITS GAME` lists the games it fits and the details show the file names the
  patch keeps (MADE FROM, MAKES). It streams: the base is read and the result written a window at a time, with a
  progress bar and a cancel that leaves nothing behind, so a big DS game patches on a phone. A wrong version is caught
  by the checksums.
- **Compressed xdelta patches** in PATCH A ROM, on both apps: a patch xdelta3 packed a second time, with LZMA (its
  default, which many `.xdelta` hacks have) or DJW, is unpacked a window at a time as it streams, its LZMA streams running on
  from window to window. Only FGK and custom code tables are still refused, with a plain reason.
- **Every game's version, and NEW VERSION for all of them** on both apps: `gamedata/info/builds.toml` lists which
  version each known build is (a ROM by its whole SHA-1, a PC fan game by the size of its scripts), so a game whose
  file name has no version still shows it (HOME's card, OPTIONS' `VERSION`; a fan game's `version.txt` too), and its
  card says `NEW VERSION x` when GAME INFO (built in, or a data pack's newer entry) knows a newer release; a short
  notice names the games with one when the list loads. Before, only games PATCH A ROM made could say NEW VERSION.
  The desktop's support cache keeps each ROM's hash (`rules 60`), Android's `rom-builds.tsv`.
- **Patched games arrive ready** on both apps: PATCH A ROM's details start with NAME (`Pokemon - <Title>`, the
  title from GAME INFO when the patch's name, BPS metadata or xdelta target file matches an entry, else the cleaned
  patch name; editable, a clash gets " 2") and VERSION; the new game's box art is looked for at once; and
  `patched.ini` (`DATA/` on the desktop, the app's own files on Android) remembers each patched game's patch,
  version and base, so its HOME card shows `NEW VERSION x`
  when GAME INFO (built in or a data pack) describes a newer one. Offline only.
- **DAY AND NIGHT on the desktop**: `SETTINGS` gets the app's `MAKEOVER` group with `DAY AND NIGHT`: the overworld
  outdoors follows the computer's clock (dawn, dusk and night tints), eased in and out, in every GBA game without a
  day and night of its own. Off at first.
- **TEXT LOOK on the desktop**: `MAKEOVER` gets the app's `TEXT LOOK` in FireRed, LeafGreen and Emerald: the other
  game's text box and letters, from your own copy of it (the game you start, or one in the game list), written into
  the running ROM in memory (`linux/text_look.c`, the app's `TextLook.kt`; `DATA/rom-art/look/text/`). Each game keeps
  its own pick (`rom-art/look/picks.txt`). The row shows once the other game's look is kept.
- **Japanese and Korean menus on the desktop**: `LANGUAGE` lists `日本語` and `한국어`. The companion's words come from
  the Android app's tables; the letters are the app's own Japanese and Korean pixel fonts, drawn on the same grid as
  the rest (also in the new looks' pages, where their fonts lack them).
- **OVERLAY on the desktop**: `SETTINGS` > `SCREEN` > `OVERLAY` frames a Game Boy or GBA game as the app does: the
  built-in `STICKER` and `BEZEL` (drawn at the game's pixel size, the game at a whole scale) or your own RetroArch
  `.cfg` / PNG, added from the page or dropped on the window and kept in `DATA/overlays/` (`linux/overlay.c`, the
  app's `Overlays.kt`). Not with `EXPAND` or beside the companion's panels.
- **CRASH REPORTS on the desktop**: `SETTINGS` > `APP` > `CRASH REPORTS` (off until turned on). A crash writes
  `DATA/crash.txt` (version, system, the crash and where, as module + offset, the game, the last steps) from a
  crash handler (`linux/crash_report.c`); nothing is sent. The next start offers `Copy and open a bug page`, and
  `REPORT A BUG` adds the last crash.
- **PLAYER LOOK on the desktop**: `MAKEOVER` gets the app's `PLAYER LOOK` and `RIVAL LOOK` in FireRed, LeafGreen,
  Emerald, Ruby and Sapphire: play as another game's hero, its sprites, trainer pictures and map head taken from your
  own copy of that game (the game you start, or one in the game list) and written into the running ROM in memory
  (`linux/player_look.c`, the app's `PlayerLook.kt`; `DATA/rom-art/look/<hero>/`). A tap on the row picks the next
  hero; `RIVAL LOOK` (on) dresses Emerald's and Ruby / Sapphire's rival as the same game's other hero. Each game keeps
  its own pick. The app's Pokémon picks aren't on the desktop yet.
- **FOLLOWER on the desktop**: `MAKEOVER` gets the app's `FOLLOWER` and `IF NO SPRITE`: your first Pokémon walks
  behind you on the map in a GBA game EXPAND knows, drawn over the game (`pk_wide.c`'s follower, shared with the app).
  Its sprites are kept from your own copy of a hack with following Pokémon (Heart and Soul, R.O.W.E., Recharged
  Yellow, Emerald Seaglass): the game you start, and the game list's other GBA files once each, on a thread of their
  own (`linux/mon_art.c`, the app's `MonArt.kt`; `DATA/rom-art/look/mon/`). Which creature it is goes by its name in
  the game, as the app's `FollowerSpecies.kt`. Off at first; `N/A` until a sprite is kept.
- **LOOK AROUND on the desktop**: with `EXPAND`, a controller's right stick moves the view as in the Android app:
  it stays where you leave it, glides back when you walk, looks ahead while you walk with it held, and comes back
  for a battle or a menu. `LOOK AROUND` in the `SCREEN` group turns it off.
- **BATTLE FOCUS on the desktop**: the `COMPANION` setting from the Android app. Battle `INFO` becomes one page about
  one Pokémon (ability, held item, stats with their stages, moves and matchups), turned between the foe and yours,
  with the team down the side. The GBA games' battlers now give their ability, item, stats and stat stages.
- **BATTLE INFO and BATTLE VIEW on the desktop**: the two `COMPANION` settings from the Android app. `BATTLE INFO` off
  leaves the `BATTLE` tab with only the battle buttons (no `INFO`, `SUGGESTIONS` or move ratings), and the battle wing
  keeps its map. `BATTLE VIEW` set to `INFO` opens the tab on `INFO`.
- **FOE IVS on the desktop**: the `COMPANION` setting from the Android app. Battle `INFO` gets `STATS`, your Pokémon and
  the foe side by side with each stat's IV and EV and the nature, in wild and trainer battles.
- **SHINY ODDS on the desktop**: `GAMEPLAY` gets `SHINY ODDS` (`NORMAL` down to `1 IN 1`, on both apps) in the same GBA
  games and hacks as on Android. A wild foe is made shiny as the game creates it, keeping its nature, gender and ability.
- **The libretro core's companion** takes no press the frame it opens, so a frontend that also reports the companion
  button as A no longer opens the row the cursor was left on.
- **SHINY ODDS in PC fan games**: the Windows game menu and the Android player's menu get `SHINY ODDS` (the same
  choices). The companion script makes a new wild Pokemon shiny through the game's own hook for it (Essentials v15 to
  v21, Reborn style games), keeping everything else the game rolled; no game file is changed.
- **SHINY ODDS in 3DS games on the desktop**: X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon, Ultra Sun / Ultra Moon
  and their hacks follow `SHINY ODDS` on Azahar. The count of shiny rolls a new Pokemon gets is set in the running
  code (found by pk3DS's pattern), so only Pokemon made from then on change; the game's files never do.
- **SHINY ODDS fixed on the desktop**: Windows and Linux read the player's ID a word off (mGBA's 32-bit read rounds
  down to a 4-byte boundary), so no foe ever matched it and raised odds did nothing. It reads the ID byte by byte now.
- **SHINY ODDS in Clover** (both apps): Clover keeps shininess as a stored bit of its own (inside the encrypted
  Pokemon record) rather than working it out from the personality, so raised odds set that bit, and the companion's SHINY
  mark reads it too (it used to go by the personality, which Clover ignores).
- **SHINY ODDS in five more expansion hacks** (both apps): Spirits of the Storm, Investigations, Mu Magma (its own 1 in
  1024), Heart & Soul and Dreamstone Mysteries (its own 1 in 256), after the same headless check. Ceruleum and these five
  are read with National Dex species numbers, so a rewritten Wurmple or Unown keeps its evolution and letter.
- **SHINY ODDS in Phoenix Red, Ceruleum and Modern Emerald** (both apps), after the same headless check; their own
  odds are about 1 in 257 (Phoenix Red) and 1 in 2048. On Windows and Linux, Modern Emerald also reads the player's ID at
  the right place now (its desktop config had no SaveBlock2 offsets, so SHINY ODDS never matched a foe there).
- **SHINY ODDS in Anime Version and Dreams** (both apps), each after the same headless check.
- **SHINY ODDS in six more FireRed hacks** (both apps): Adventure Red Chapter, Aesthetic Red, Saiph, Saiph 2, Sors and
  Team Rocket: Jessie & James, each after the same headless check (Adventure Red Chapter, Saiph and Team Rocket keep the
  game's own encrypted party boxes, so SHINY ODDS reads them that way).
- **SHINY ODDS in nine more GBA hacks** (both apps): Emerald Wally Version, Emerald Extended Cut, RiverTeal, Elysium
  (Parts A and B), Liquid Crystal, Let's Go, Rhythm and Crystal Advance Redux, each after the same headless
  check (RiverTeal's own odds are 1 in 256 and Crystal Advance Redux's about 1 in 257, so there only better choices act).
- **SHINY ODDS in the newer Amethyst build** (v1.4.3b, both apps), at its own 1 in 4096 check, after the same headless
  check.
- **SHINY ODDS in more hacks**: Light Platinum and the newer Orange Islands build, on both apps, each through the same
  headless check (most of Light Platinum's own creatures have no shiny colours of their own, so a shiny one there looks
  normal in battle and only the companion's SHINY mark tells).
- **SHINY ODDS in DS games, both apps**: Gen 4 and Gen 5 games and their hacks get `SHINY ODDS` too (the desktop's DS
  `SETTINGS` gear tab, Android's `GAMEPLAY`). The wild foe's own party is found in RAM during the encounter's flash and
  given a shiny personality that keeps its nature, gender and ability, before the battle copies it.
- **INSTANT TEXT and REUSABLE TMS on the desktop**: the two `GAMEPLAY` settings from the Android app, found in the
  ROM's own code the same way, so they fit the same GBA games and show `N/A` elsewhere.
- **DS double battles on the desktop**: Black, White, Black 2 and White 2 show the BATTLE tab in a double battle too,
  with the foe on the left and your Pokémon on the left, as a GBA double does. Before, the tab didn't appear at all.
- **DS triple and rotation battles on the desktop**: Black, White, Black 2 and White 2 show the BATTLE tab in these
  too. A triple shows the left pair as a double does; a rotation shows the Pokémon in front on each side, following
  every rotation. Before, the tab didn't appear in either.
- **Petalburg Dynasty's MAP picture** on the desktop host, the 3DS port and Android: the game keeps Emerald's own map,
  stored in the newer smol compression, and now shows it with each of its places where the game puts them. On the desktop
  and the 3DS port, Wishes of Tomorrow's map shows too: its pictures were too large for the smol reader before.
- **DS Platinum by its header** on the desktop host: any `CPUE` revision 0 or 1 cart gets the Platinum companion (rev 1 as on
  Android, rev 0 too here: its addresses are the same; a trimmed or re-dumped copy, Renegade Platinum), and another DS game's companion names the cart it found
  (game, region, revision, code) and the one it needs.
- **EDIT SAVE** on the desktop host: a game's menu changes its save file (money, coins, the bag, party and PC
  Pokemon: species, nickname, level, nature, ability, item, moves, IVs, EVs, shiny; heal) for the GBA games with
  the retail save layout and English HeartGold / SoulSilver / Platinum / Black / White / Black 2 / White 2 (and the hacks
  built on them, such as Blaze Black and Volt White 2 Redux), and hacks that keep things their own way (Gaia, Odyssey,
  Unbound, Radical Red, Wishes of Tomorrow, Petalburg Dynasty, Heart and Soul, R.O.W.E., Modern
  Emerald), only to values the game
  allows, with a backup first.
- **Updates**: the program checks this fork's releases and updates itself on Windows.
- **Releases**: a desktop release (`desktop-vX.Y.Z`) is cut automatically when `main` gets a `feat`, `fix` or `perf`
  change. Desktop builds are a beta: every one goes up as a GitHub pre-release until one is called stable, and the
  update check counts pre-releases.
- **Upstream mirroring**: a daily job opens a pull request bringing PokeDaisy's own changes in. PokeDaisy's repository
  has been offline since 2026-11-26, so its last state (1.6.2.1, 2026-11-24) came in by hand: the new games and the
  fixes in the shared companion, EXPAND and DS code (Monomyth 1.2, Unbound Italian, the German Gold, Silver, Crystal and
  Platinum, EXPAND on Red, Blue, Gold, Silver and the European Yellows, the European letters in the menus' font), not
  its own Windows host, which rebuilt the Linux host around libretro cores. PokeDaisy now lives on GitLab; its 1.7.0
  brought Generation 3 Evolved, Heart and Soul Legends, Ceruleum, RecordKeepers and Oops All Eevees to the desktop
  companion (the fork's Android app doesn't read them yet), Unbound Spanish, Platinum USA rev 0 and Europe rev 10,
  Monomyth 1.2's `HERE` items, Gaia's own move names and Gold / Silver / Crystal place names without stray hyphens.
- **More Game Boy carts on the desktop**: the German, French, Italian and Spanish Red and Blue, the French, Italian and
  Spanish Gold, Silver and Crystal, Red and Yellow Gen II Graphics, Brown 6.1.2 / 6.0.1 and the translated Green get a
  desktop companion, from PokeDaisy 1.7.0's list (the fork's Android app doesn't read them yet).
- **DS carts in every language on the desktop**: the Spanish, German, French, Italian, Japanese and Korean Platinum,
  HeartGold, SoulSilver, Black, White, Black 2 and White 2 (and Europe's Platinum, HeartGold and SoulSilver rev 10) get
  the DS companion, the US reader on each cart's own pointers (`linux/ds_ports.h`).
- **DS games start in the console's language on the desktop** (melonDS, as upstream's 1.7.1): a one-language cart in
  its own, a European multi-language cart (Mystery Dungeon: Explorers) in `LANGUAGE`'s (`linux/dsperate/ds_language.h`).
- **Sacred Gold and Storm Silver on the desktop**: Drayano's 1.05 builds are told apart from HeartGold and SoulSilver by
  their cart's layout and read their names, types and moves from the cart, as PokeDaisy 1.7.0 does. No `GUIDE`: their
  wild creatures and trainers are their own. The Android app does the same (PokeDaisy 1.7.1's SacredGold.kt): their types,
  moves, move kinds and wild encounter rates from the cart, their titles on the game list, and no retail `GUIDE`.
- **Blaze Black 2 and Volt White 2 Redux on the desktop**: told apart from Black 2 and White 2 by their cart, they read
  their names, types, moves and type chart (Fairy included) from the cart, as PokeDaisy 1.7.0 does. No `GUIDE`.
- **The Black / White hacks on Android**: Blaze Black 2 / Volt White 2 Redux, Moon Black 2 and Blaze Black / Volt White
  are told apart from the retail games by their carts (`Gen5Hack.kt`, the desktop's checks) and read their types, moves,
  move kinds and each season's wild encounter rates from the cart, the Redux builds their Fairy type chart too
  (PokeDaisy 1.7.1's Black2Redux.kt). Retail's `GUIDE` is hidden for them.
- **HeartFelt Gold on Android**: told apart from HeartGold by its grown ARM9 (the desktop's check), it reads its save on
  its own layout (the bigger bag moves everything after it), so the party shows creatures past 493 and the bag every
  pocket, and its types, moves, move kinds, Fairy type chart, party icons and wild encounter rates come from the cart
  (PokeDaisy 1.7.1's HeartfeltGold.kt). Its Pokédex grew, so `DEX` stays off; retail's `GUIDE` is hidden. It used to
  read as plain HeartGold.
- **Boundless Black 2 on Android**: its builds (1.0 to 1.1.0 and the Definitive and Overworld editions, told apart by
  their code's place, size and checksum, as on the desktop; 1.1.0 checked on a cart, the others PokeDaisy's offsets,
  not checked here) run on Black 2's reader with species to its 1,085: `PARTY` and `BAG` with its own names, types,
  moves, move kinds, Fairy's chart and places, read from the cart (PokeDaisy 1.7.1's BoundlessBlack2.kt). Its `DEX`
  lists the National Dex's 1,025 with their pages, pictures and icons, seen and caught from the save and from the
  hack's own Pokédex block in RAM; its `MAP` is its own Town Map, Unova and Johto side by side, with the places you've
  reached marked; its `GUIDE` has `HERE` by season, `NEXT BOSS` with its own teams, `EVOLUTIONS` (its new methods too)
  and `WHERE IS`, all read from the cart. Its battles are read as Black 2's, so `BATTLE`, `ONE SCREEN`'s battle
  buttons and X menu, and `EXPAND` work in it. It used to show "not supported", then only `PARTY` and `BAG`.
- **Moon Black 2 on the desktop**: told apart from Black 2 by its cart's layout, it reads its own names (the newer
  creatures it swaps in), types, moves and evolutions from the cart, and its `GUIDE` too: `HERE` by season, `NEXT BOSS`
  with its own teams, `EVOLUTIONS` and `WHERE IS`. It used to read as plain Black 2, with retail's names and guide.
- **Boundless Black 2 on the desktop**: its builds (1.0 to 1.1.0 and the Definitive and Overworld editions, told apart
  by their code's checksum) get `PARTY` and `BAG` with species to its 1,085, its own names, types, moves, Fairy's chart
  and places, read from the cart as PokeDaisy 1.7.0 does (1.1.0 checked on a cart; the others are PokeDaisy's
  offsets, not checked here). Its `DEX` lists the National Dex's 1,025 with their pages,
  pictures and icons, seen and caught from the save and from the hack's own Pokédex block in RAM; its `MAP` is its own
  Town Map, Unova and Johto side by side, with the places you've reached marked; its `GUIDE` has `HERE` by season,
  `NEXT BOSS` with its own teams, `EVOLUTIONS` (its new methods too) and `WHERE IS`, all read from the cart.
- **Boundless Black 2's forms** (both apps): a Pokémon in another form with data of its own (the regional ones, and
  retail's such as Rotom's) shows that form's picture, types and level-up moves in `PARTY` and in battle, as PokeDaisy
  1.7.2 does. `GUIDE` knows them too: `HERE` tells a wild form apart (its types on the desktop, its picture on Android)
  and `NEXT BOSS` gives its own types. It used to show the ordinary species' everywhere.
  The Pokédex, `AREA` and a shiny hunt still count it as its species.
- **Boundless Black 2's 512 KB saves come in at 1 MB** (both apps): melonDS gives the hack's game code 1 MB of save (it
  keeps its own blocks, the added species' Pokédex among them, in the second half), so a save another emulator cut to
  Black 2's 512 KB wouldn't open on the desktop. `IMPORT SAVE` now fills such a save out to 1 MB with blank flash, the
  game's own save backed up first as for any import; a save the game already has is never resized. The desktop's
  import also stops if the game's save changed while it ran, and `IMPORT ALL NEW` skips a game that got a save meanwhile.
- **HeartFelt Gold back on** on the desktop host (PokeDaisy 1.7.0 lists it): `PARTY`, `BAG`, `MAP`, `DEX`, `BATTLE`
  and a `GUIDE` with `HERE` and `NEXT BOSS`, from its own save offsets and the tables its cart holds, as before #139.
  Its library tag reads PARTLY again.
- **Mystery Dungeon: Explorers on the desktop**: Explorers of Sky (USA) and Time / Darkness (USA and Europe) get Red
  Rescue Team's companion tabs on the DS companion, `TEAM`, `DUNGEON` (the floor map as the team has seen it), `ITEMS`
  (the 50-slot bag) and `JOBS` (Sky's Job List, Bulletin Board and Outlaw Notice Board), read from upstream 1.7.0's
  addresses with each game's own names. No faces yet, and Time / Darkness's jobs aren't read yet.
- **Mystery Dungeon on Android**: Red Rescue Team (USA and Europe, by hash) and Explorers of Sky / Time / Darkness
  (rev 0) get the companion's `TEAM`, `DUNGEON`, `ITEMS` and `JOBS` (Red and Sky) tabs on Android too, with the faces
  and item descriptions rebuilt from the player's own cart. Earlier Android builds played these games with no companion.
- **Diamond and Pearl on the desktop**: the USA carts (rev 5) get the DS companion's `PARTY` and `BAG`, the trainer's
  facts and the place, from PokeDaisy 1.7.0's addresses (Platinum's reader on their own save). No `DEX`, `MAP` or `GUIDE`
  yet, as on PokeDaisy's Android app.
- **Diamond and Pearl on Android**: the USA carts (rev 5) get `PARTY` and `BAG` too, with the trainer's facts, the place
  from their own map headers and their own party and item icons from the cart (PokeDaisy 1.7.1's GEN4_DIAMOND_US on
  Platinum's reader). No `DEX`, `MAP` or `GUIDE` yet. They used to play only.
- **Diamond and Pearl's DEX**: both apps read their Pokédex from the save (pret/pokediamond's save chunk 7) and build its
  pages from the cart: Sinnoh's 151 in their order, each game's own entries, Pearl's own stats, and the pictures
  unscrambled the way these two carts store them.
- **Diamond and Pearl's battles**: both apps read them as Platinum's are read, found on Diamond in a real battle: the
  `BATTLE` tab (both sides, the foe's side, moves tagged Strong / Weak / No effect), BATTLE BUTTONS pressing the game's own
  touch-screen buttons, the battle strip with the game's bag and party floating in, and the Full screen battle cards.
  Their field (EXPAND, WILD ENCOUNTERS) still isn't read.
- **Diamond and Pearl's GUIDE**: both apps give them a `GUIDE` of their own, built from pret/pokediamond's data: HERE
  with each game's own wild Pokémon by the clock and the item balls lying around, NEXT BOSS in their gym order with
  every leader's, Elite Four member's and the champion's team, and TIPS, WHERE IS and STUCK? written for them (their
  HMs and key items come from other places than Platinum's). Their `MAP`, FLY and WILD ENCOUNTERS still don't show.
- **Diamond and Pearl's MAP**: both apps give them the `MAP` tab, their own Town Map drawn from the cart with you on
  it (live as you walk, the door you went in by when you're indoors), PLACES, and each town coloured once you've
  arrived there, as the game's own map does. Their map is Platinum's (pret/pokediamond's map, places and fly blocks
  checked against it). FLY and WILD ENCOUNTERS still don't show.
- **Game compatibility**: the README's [table](#game-compatibility) puts each game's Android and Windows / Linux
  support side by side, with how far it was tested on the desktop, the games only the desktop supports included.
- **Dark by default, with a LIGHT / DARK button** on the desktop host: the game list starts dark until you pick
  light, keeps your choice from the very first frame (an update no longer flashes it back to light), and a sun /
  moon button at the right end of its top bar switches it by controller, mouse or touch.
- **HeartFelt Gold switched off** on the desktop host (later turned back on, below): the hack is still being made, so
  its companion was off and the game played without one. Its reading code stayed.
- **PokeDaisy file names** on the desktop host (until Ropeaway 0.1.0, which renamed them): `PokeDaisy.exe`, `PokeDaisy-<version>-windows-x86_64.zip` and
  `PokeDaisy-<version>-linux-x86_64.zip` (its program `PokeDaisy`). Each release keeps a
  `pokedaisy-windows-x86_64.zip` copy so 1.18.1 and older still update themselves, and an updated install's
  `pokedaisy.exe` renames itself `PokeDaisy.exe` on its first start.
- **The DS right wing like a GBA game's**: `TOUCH IN WING` and `WINGS` show the map round you, the next boss's
  team, this area's wild kinds, a tip and your facts, with `COMPANION`, `SAVE STATE` and `CLOSE GAME` buttons at the
  foot; a tap on either wing opens the companion, and `TOUCH IN WING` puts the touch screen on a titled card.
- **DS party types in the wings**: `TOUCH IN WING` and `WINGS` show each DS party member's own types, read from
  the cart, where every one read `NORMAL` before.
- **The right wing's buttons take their own clicks**: `SAVE STATE` and `CLOSE GAME` read where the click or
  tap landed, not where the mouse went after it, so they no longer open the companion instead.
  A finger works the same on a touch screen (a OneXPlayer's, say): a tap on either button presses it, wherever the
  game sits in the window, instead of landing on the wing's edge and opening the companion.
- **Battle LAYOUT** on the desktop host: `BATTLE TOP BAR`, `BATTLE BOTTOM BAR` and `BATTLE RIGHT WING` lists, and a
  battle right wing in sections (the foe and you, moves with their kind, power and accuracy, speed, the foe's IVs,
  a switch pick marked in the party wing, the foe's team) that drops what doesn't fit.
- **RetroAchievements** on the desktop host (GB, GBC and GBA, softcore): sign in from `SETTINGS >
  RETROACHIEVEMENTS` (only the token is kept), unlocks pop up as you play, the game menu lists the set,
  and a save state keeps its achievement progress.
- **The ACHIEVEMENTS tab on the desktop host** (`CHEEVOS`, under `MORE`, with a `NEW` tag): the app's tab, the set
  grouped as the site groups it with trophies, descriptions, points and progress bars, `FILTER` (all, locked,
  unlocked), `LEADERBOARDS` with each board's top 10 and the entries round yours, the paused reason, and the app's
  messages (not signed in, offline with `TRY AGAIN`, the ROM's hash when the site doesn't know it). Signing in while
  a game runs looks it up at once.
- **FILTER** on the desktop host has Android's `LCD`, `LCD PAPER`, `SCANLINES` and `CRT` with `GRID`, drawn as a
  mask lined up with the game's pixels; the old window-wide LCD mask is now `SUBPIXEL` (an old setting keeps it).
  `HANDHELD` colours stand in for `GBA COLORS`, and the system's own sound effects for `AUDIO EFFECTS`.
- **LINK PLAY** on the desktop host: two to four GBA games side by side in one window on the app's own link cable
  (`pk_link.c`), from a GBA game's options or `SETTINGS` > `LIBRARY`. Saves go through the desktop's checked save
  with a backup first; a second copy of a game plays `<save> (link 2)`.
- **LINK PLAY > ONLINE** on the desktop host: one GBA game links with another player's over the internet, through
  the co-op relay (`server/coop-relay`) the Android app's co-op uses. One player hosts and reads out a room code, the
  other joins with it, and the host lets them in by trainer name and ID. The relay messages, encryption (Noise IK)
  and the joiner checks are the Android co-op link's, ported to C (`linux/coop_*.c`, `linux/link_online.c`); only
  the cable's 16-bit words cross over (`pk_link_net.c`), and the save is backed up before the link starts.
- **EDIT SAVE's COPY WHAT?**: `PRESETS` and `PASTE SET` first ask what to take from a set: all of it, `STATS ONLY`
  (nature, IVs, EVs) or any mix of nature, IVs, EVs, moves, held item and ability, so a Pokemon can keep its moves.
  They are the first two rows of a Pokemon's `SETS`.
- **EDIT SAVE's Pokemon screen in sections**: `SETS`, `BASICS`, `LEVEL`, `BATTLE STATS`, `MOVES` and `ORIGIN AND
  LEGALITY`, each row showing what's in it (species, ability and item; `ADAMANT, IVS 31x6, EVS 510`; the four moves;
  `LEGAL`), then `KEEP THESE CHANGES` and `MOVE IT`, in place of one list of 26 rows.
- **EDIT SAVE's MOVES** (GBA, DS and 3DS games, both apps): one page with the four moves beside what the Pokemon can
  learn, read from the player's own game: `NOW` (by level up, TM or HM, tutor and egg, each with its type, power and
  PP) and `LATER` with the level each needs. A game whose lists can't tell everything says what's missing. One message
  names every move that can't be used (not in this game, or learned later and when), with `KEEP THE REST` and
  `PICK ANOTHER`, in place of a refusal that named none. A GBA hack with more moves than retail no longer has its own
  moves refused, and a pasted set that ends without a line break keeps its last move.
  Where a hack gave a Pokemon's slot to another and left the old egg moves there, they're not listed as the new one's.
  A GBA hack's TMs and HMs are found in its own ROM, changed or moved ones and the 128 of the CFRU games included, and
  a grown Pokemon also has the moves and egg moves of what it evolved from. They used to show in few hacks.
- **EDIT SAVE's CONTEST STATS** (GBA, DS and 3DS games, both apps): the six contest stats on sliders, and
  `READY TO EVOLVE` for a Pokemon that evolves by Beauty: one press sets it to what the game's own evolution table asks
  for, so it evolves in the game at its next level up. It says what would stop that (its held item, level 100, no
  National Pokedex yet). Hacks whose saves don't keep these stats don't show it.
- **EDIT SAVE's BALL** (GBA and DS games): `ORIGIN AND LEGALITY` has a `BALL` row that changes the ball a Pokemon
  was caught in, from the balls that game has (HeartGold and SoulSilver's own balls kept where those games keep them).
  Fan games that number their balls their own way don't show it.
- **EDIT SAVE's new Pokemon** (GBA games): `COPY IT` copies a Pokemon into an empty slot with a personality of its
  own, an empty slot offers `MAKE AN EGG` (a Pokemon from the game's Pokedex with the nature, IVs, shiny and egg
  moves you pick, made as the day care makes one and hatching within 256 steps), and a starter's
  `MAKE THE OTHER STARTERS` makes the other two of its generation at the same EXP with the best natures.
- **EDIT SAVE goes by the last form** (GBA games): `PRESETS` lists the sets of what a Pokemon finally evolves into
  first (every last form's, named, when its line branches), then its own, and a later form's set keeps its species;
  `NATURE`, `QUICK EVS` and `QUICK SET`'s `PERFECT` go by the last form's sets and base stats, asking which form once
  when the line branches.
- **EDIT SAVE in the Android app**: a GBA or DS game's `SAVE EDITOR` is the desktop's `EDIT SAVE`, page for page,
  on the same engine (`linux/save_edit.c`, `legality.c`, `stat_tools.c` and `presets.c` built into the app):
  `TRAINER`, the bag with `ADD ANY ITEM`, `MAX ALL` and `ADD ALL`, a Pokemon's `SETS` / `BASICS` / `LEVEL` /
  `BATTLE STATS` / `MOVES` / `ORIGIN AND LEGALITY` (species, nature, IVs and EVs on sliders, `STATS`, `BALL`,
  `PRESETS` with Smogon's sets, `PASTE SET` from the clipboard, `QUICK SET`, `LEGALITY` with `FIX`), `MAKE AN EGG`,
  `COPY IT`, `MAKE THE OTHER STARTERS`, `PRESETS`' `GET SETS` / `IMPORT SETS`, `UNDO ALL` and the `CHANGES` list
  before `SAVE THESE CHANGES`. Each row is a touch target and a D-pad stop, a choice opens a sheet over the page, and
  `B` closes the sheet, then goes up a page. A Gen 3 save the engine doesn't read still opens in the older PC BOXES.
- **The Android save editor with a controller**: the D-pad goes into a sheet as it opens and back to the row that
  opened it, starts on a page's first row, and leaves a search box with `UP` / `DOWN` (it used to stay on the page
  behind the sheet). `IVs` and `EVs` show each stat's name and value in full, in every language, and on a narrow screen
  put them above the buttons.
- **EDIT SAVE for 3DS games** on the desktop host and in the Android app: X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon and Ultra Sun /
  Ultra Moon saves (and the hacks that keep their save): money, the bag's counts, party and all the PC boxes' Pokemon,
  with names read from the player's own cart in the save's language. Each changed block's CRC is written in the save's
  table again and every other byte stays; Sun on are signed again as the game signs them (an unchanged save re-signs
  byte for byte), and a Pokemon on a locked battle team is left alone. The backup goes beside the cart's save folder (on
  Android, with the game's other save backups). Android runs the desktop's own editor, so the checks are the same.
- **PC fan games' names** read like the rest of the list: "Pokémon" first and spelled the games' way, whatever the game's
  own title had ("Fire Ash", "Pokemon Africanvs" and "POKEMON DESOLATION" become "Pokémon Fire Ash", "Pokémon Africanvs"
  and "Pokémon Desolation"); a RENAME still wins.
- **Ropeaway's looks on Android**: `THEME` offers `STICKER`, `HANDHELD` and `NIGHT TRAIL` (the desktop's looks, with the
  same colours and bundled fonts), first time setup opens with `PICK A LOOK`, and with one of them the library opens on
  the same `HOME` as the desktop: the card with tags, game info, three save slots and `Play` / `Edit save` / `Box art` /
  `Back up`, over `Keep playing`, `Favorites` and one shelf a group, each ending in `Show all`. The game info is the same file on both apps.
  A row of category pills (`All`, each console, `Hacks`, `Favorites`...) sits over the shelves on both apps, as in
  `Grid` and `List`: pick one and the shelves show only that category (the desktop calls the PC fan games `RPG`).
- **Sort and group** on both apps: a `View` switch (`Shelves`, `Grid`, `List`) at the top of `HOME`, with `Sort`
  (`Name`, `Recently played`, `Platform`, `Play order`, `Difficulty`, `Date added`, either way round), `Group`
  (`Platform`, `Type`, `Region`, `Status`, with headers that stay on top and fold away) and `Filter` (only games with
  the picked tags), kept per view. Each shelf's `Show all` opens its games in `Grid` or `List`. Android lists real
  Pokemon carts the companion can't read yet, tagged `Play only` (PokeDaisy left them out).
- **UNCAUGHT ALERT** on both apps (`SETTINGS` > `GAMEPLAY`, off at first): when a wild Pokemon your Pokedex hasn't
  caught shows up, a line on the game screen names it, once a battle and never in a trainer's battle (both foes of a
  double battle). The game isn't stopped or changed. It goes by the same caught marks as the HUD's `WILD` badge, and
  the HUD's `WILD` list and the desktop's `GUIDE` > `HERE` now open with the line Android's `HERE` had: `3 of 7
  caught here.` The idea is PokeDaisy's (1.7.2); the code is Ropeaway's own.
- **Make your own play order** on both apps (`TOOLS` > `PLAY ORDERS` on Android, `SETTINGS` > `LIBRARY` >
  `PLAY ORDERS` on the desktop): a few questions (best first or last, made-up creatures, phases, difficulty, length...)
  turn into a prompt listing every game you have, for any AI chat; paste or open its answer and the `Play order` sort
  follows it. With your own Claude key it asks straight away. Keep as many orders as you like, pick the one in use,
  see it phase by phase, replace one from the clipboard or a file, rename, copy or delete it. The built-in order,
  `Story climb`, has six phases.
- **Filter rows** on both apps: `Filter` opens its own card with a row each for `Play status`, `Fakemon` (none, some,
  all new), `Built on` (the game a romhack is made from), `Release` (complete, beta, demo), `Console`, `Type`,
  `Region`, `Difficulty`, `Companion` and `Features`, each choice with how many games it leaves. Picks in a row add up,
  rows narrow each other, `Clear all` drops them; `Group by` gains `Built on` and `Fakemon`, and `Status` groups by
  the play status. Older filter picks carry over.
  The app opens with the desktop's launch splash (the logo inside a rope ring that draws itself; a tap or key skips it,
  and with Android's animations off it shows the finished picture for a moment).
  In a game, holding BACK (it left the game at once) opens the desktop's side sheet game menu in the look: `Resume`,
  `Party`, `Save state`, `Load state`, `Fast-forward` and `Back to games`, which asks first.
  `SETTINGS` is drawn in the look as on the desktop: the groups down the left, the picked group's settings on the right,
  `L` / `R` to jump a group (a row of group pills on a phone), and its pick-lists in the look too.
  `GAME BUTTONS`, `ALSO LOOK IN` and `SAVE STATES` are look pages too: a tap on a game button waits for the button in the look's card, a state file is tapped to delete it.
  Touch controls' `Edit layout` (drag a button to move it, `-` / `+` to size it, `Hide`, `Snap`, `Reset`) has its bar, questions and pick-list in the look too, in Settings and in a game.
  First time setup is drawn in the look too, as the desktop's `GET STARTED`: the step's title, a line saying which
  step it is, the choices in a card (the three looks as rows, not small pictures), `Back` and `Next` at the foot.
  Every step is, `GAME MEDIA` too (the ScreenScraper sign-in: username and password side by side, `Sign in`).
  `STICKER` is the default and only the three looks are offered: PokeDaisy's own white and grey theme, its colour
  themes (`CHERRY`, `RAINBOW`, ...) and its holiday themes are gone, and whoever wore one wears `STICKER` now.
- **APP THEME** on the desktop host (`SETTINGS` > `SCREEN`): how the app looks outside a game. `STICKER` is the
  default, and only Ropeaway's three looks are offered: the older `CLASSIC`, `SHOWCASE`, `CAROUSEL` and `RETRO` are
  gone (a saved one loads as `STICKER`). Each has a light and a dark side, and the menus wear its windows.
  A launch splash (the logo inside a rope ring that draws itself, red top and white bottom, in the APP THEME's
  colours; any input skips it, REDUCE MOTION holds it still) opens the game list. Ropeaway adds its own three looks from its logo: `STICKER` (cream and ink on sage, red focus),
  `HANDHELD` (purple shell round green screen windows) and `NIGHT TRAIL` (dim warm
  near black for a dark room, the same in light and dark). `GET STARTED` opens with `PICK A LOOK` to choose one. With one of them the game list opens on `HOME`, drawn at the screen's own resolution in the look's own font (Fredoka, Pixelify Sans or Outfit): the game you're on in a large card with its tags, save, rope meter, three save slots and one row of buttons (`Play`, `Edit save`, `Box art`, `Back up`), over shelves of box art (`Keep playing`, `Favorites`, one a console). A built-in game info list (`gamedata/info/games.toml`, our own words, works offline) adds a synopsis, the region and tags such as `Hard`, `Realmon` / `Fakemon` / `Mixed` and `New region` to the card for every supported game (171 entries: every supported game from the official carts to the PC fan games, plus the other official games and popular hacks; a build check fails when a supported game has none), names who made a romhack or fan game, and says how well this app supports it (`Full companion`, `Partial companion`, `Beta`, `Play only`, `Plays, untested` or `Not playable in Ropeaway`). The game menu becomes a side sheet in the same look: `Resume`, `Party`, `Save state` and `Load state` tiles (with the state's age), then `Switch game`, `Fast-forward`, `Full screen`, `Achievements`, `About Ropeaway` and `Back to games`, and its questions ask on a small card with `Cancel` picked. `SETTINGS` becomes two panes in the same look: the groups down the left, the picked group's settings with their values on the right, `L` / `R` to jump a group, and its pick-lists in the look too. On Android the pages `SHADERS`, `FIELD HUD`, `QUICK MENU`, `OVERLAY`, `ROMS FOLDER`, `GAME SAVES`, `SAVE BACKUPS`, `HIDDEN GAMES`, `COVER ART`, `ScreenScraper`, `RetroAchievements`, `CHEATS`, `LICENSES` and `TOUCH CONTROLS`, every Settings question, sign-in and key card, and the slider pop-up are drawn in the look too. `CUSTOMIZE`'s pages are drawn in the look too. `COMPANION VIEW` and `DS LAYOUT` pick from tiles drawn in the look (each layout's screen with the game as the bright box, `In use` on yours). `GET STARTED`'s pages are drawn the same way (the page's line under its title, the choices in a card that fits them).
  `LIBRARY VIEW` (`SETTINGS` > `SCREEN`, or `SELECT` on the game list) lays the games out as `SHELF`, `GRID` or `LIST`
  whatever the APP THEME, in the theme's colours. With one of Ropeaway's looks `GRID` and `LIST` are drawn in the look
  too: a grid of covers with the collections down the left, or a tight list of games with tags beside a card of the
  game you're on (its save slots and `Play` bar). The Android app draws `Grid` and `List` the same way, remembers the view, and puts its tools behind a `Tools` button. Both apps show game names whole (wrapping rather than cut) and drop a leading "Pokemon" from them. In the looks, `About`, `Achievements`, `Switch game` and the `Continue where you left off?` question are drawn in the look too. Every other menu outside a game is too, wherever it opens from (the game list, a game's menu or `SETTINGS`): `MY LOOK`, the pick-lists, the on-screen keyboard (field and keys in the look, taps and a real keyboard as before), the waits (patching, getting sets, looking for saves) and the button capture. Accented names keep their small letters (`Português`, `Français`).
- **BY CONSOLE** in `SETTINGS` on both apps: a page for `ALL GAMES`, `GAME BOY ADVANCE`, `GAME BOY AND COLOR`, `DS`
  and `3DS` (the desktop adds `PC FAN GAMES`), each with that console's companion layout (`COMPANION OPENS AS`,
  `OVERWORLD`, `BATTLE`), in place of the `LAYOUT FOR` row that stepped through the levels. The DS page holds
  `DS LAYOUT`, `DS RESOLUTION`, `TOUCH GROWS` and the rest only DS games have, the 3DS page `3DS LAYOUT` and
  `TOUCH GROWS`. The desktop's DS page gets `DS RESOLUTION` (before, only in a running DS game's menu) and its 3DS
  page a new `3DS RESOLUTION` (`ORIGINAL` to `10X`, before only `POCKET_N3DS_RESOLUTION`); `TOUCH GROWS` is set
  apart for DS and 3DS games there.
- **SHELF LOOK** on both apps (`SETTINGS` > `SCREEN` on the desktop, `SETTINGS` on Android): `COVERS` keeps `HOME`'s
  shelves of box art, `CARTRIDGES` stands each game on a plank as its console's cartridge (a tall cart for GB / GBC, a
  wide one for GBA, a small card for DS and 3DS, a disc for PC fan games) with its box art as the label. The rows are
  shorter, so more shelves fit; `Grid` and `List` are unchanged.
- **VIEW** on the desktop host (`SETTINGS` > `SCREEN`, in the game list and the companion): `RETRO` keeps the pixel
  windows, `MODERN` is upstream's VIEW MODERN for the companion: white cards with a hairline rim, larger corners and a
  soft shadow on a pale gradient page with two glows and a faint weave, no text shadows, light and dark. Game Boy games
  keep their windows; outside a game the `APP THEME` wins.
- **MY LOOK** on the desktop host (`SETTINGS` > `SCREEN`): your own pictures (PNG, JPEG, GIF's first frame, BMP)
  behind the game list (`APP BACKGROUND`), behind the companion (`COMPANION BACKGROUND`, or `SAME AS APP`) and in the
  room beside the game (`SIDE BARS`: `DEFAULT`, `BLACK` or `MY PICTURES` with a `LEFT BAR` and `RIGHT BAR`). Picked
  with the file browser or dropped on the window, checked by their bytes and sides before they're kept in
  `DATA/look`, cut to fill and a little darker in dark mode. `MY THEMES` (upstream's ThemeDraft / ThemeFiles): `CREATE A THEME`,
  `ADD A THEME` (a `.json` theme file, picked or dropped, checked before it's kept in `DATA/look/themes`) and an
  editor (`NAME`, `COLOR`, `WINDOW TINT`, `TEXT COLOR`, `SECOND COLOR`, `WEAR IT`, `EXPORT`, `DELETE THEME`); up to 7,
  listed in `THEME` after the app's own, the look worked out from the colour at run time. Android's page, glows and
  font fields are kept but not drawn. `MY FONTS` (upstream's CustomLook fonts / FontFileInfo): `ADD A FONT` (TTF or
  OTF, picked or dropped, checked before it's kept in `DATA/look/fonts`, at most 30) and `FONT TYPE` (`PIXEL` or one of
  yours), drawn as the app's 1-bit letters with its capitals at Pixel Operator's height; missing letters come from
  Pixel Operator.
- **DS RESOLUTION** on the desktop host (a DS game's `SETTINGS`, melonDS builds): the 3D drawn at `2x` to `8x` by
  melonDS's own desktop OpenGL renderer and compositor (OpenGL 3.2 core in a hidden window of its own, so the host's
  renderer backend doesn't matter), read back each frame; the 1x picture every reader uses is sampled from it.
  `ORIGINAL` by default, `N/A` without OpenGL 3.2. `SHADER` / `COLORS` step aside at `2x` and up.
- **DS RESOLUTION with EXPAND** on the desktop host: the app's GPU mode, ported. melonDS's OpenGL renderer draws
  EXPAND's list too and the app's own compositor shader (shared, `pk_nds_gl_shaders.h`) puts the screens and the
  wider window together at the scale, so EXPAND keeps `2x` to `8x` (before, it fell back to `ORIGINAL` and the row
  said `OFF WITH EXPAND`). A far zoom-out is put out at a lower scale, as on Android.
- **Mystery Dungeon: Red Rescue Team** on the desktop host (the US and European carts, by hash): upstream's own
  companion for it, ported to C. `TEAM` (faces rebuilt from the player's cart, HP, belly, IQ, held item, moves with
  PP), `DUNGEON` (the floor's name, the map as the team has seen it with the leader, partners and stairs, and a status
  window; the team name, rank points, savings and play time in town), `ITEMS` (money, savings, the toolbox) and `JOBS`
  (`JOB LIST`, `BULLETIN BOARD`, rewards worded as the game does), in the game's window colours; `STATES` and
  `CHEEVOS` under `MORE`. The European cart is no longer listed as not a game. Item descriptions aren't ported yet (the
  Explorers DS games came later, above); the 3DS port still shows it as not supported.
- **CUSTOMIZE** on the desktop host (`SETTINGS` > `SCREEN`, and setup's last page MAKE IT YOURS): upstream's
  CustomizeWizard as menu pages over the app itself: VIEW, THEME, DARK MODE, FONT TYPE (with ADD A FONT), UI SIZE, APP
  BACKGROUND, COMPANION BACKGROUND (with ADD A PICTURE) and APP THEME. The choice under the cursor is worn at once
  (COMPANION BACKGROUND's page wears the companion's picture), A keeps it, B goes back a page putting it back, Y is
  SEE BEFORE / SEE AFTER. ALL SET lists each change with its old value: KEEP IT or UNDO ALL. Upstream's IN A GAME,
  TAB BAR, HOME and BATTLE pages, SAVE AS A THEME and the after-update question aren't ported (the desktop has no
  such settings outside a game). NEW tags are a 64-bit set now.
- **Box art file names** on the desktop host: a picture named "Pokemon - Emerald.png" (a dash after "Pokemon") is that
  game's art too, as "Pokemon Emerald.png" and "Emerald.png" are; before, such files were skipped and the list fell
  back to old downloads in DATA.
- **ART STYLE** on the desktop host (`SETTINGS` > `LIBRARY`): the game list's tiles are SteamGridDB's tall 600 x 900
  shape by default (`TALL`), or the game's own box (`BOX`), always filled edge to edge with no black bars (art of
  another shape whole on a flat matte of its own average colour, darkened; no smeared blur). Every theme's tiles
  follow it, `CAROUSEL` too, so a library of mixed covers keeps one shape. With a SteamGridDB key, `TALL` looks for tall art first and keeps the
  box as an alternate; the BOX ART picker asks for the style's sizes, and a pick is kept per style.
- **Generated covers** on the desktop host: under `TALL`, a GBA game nobody has tall art for (SteamGridDB found none, or
  there's no key) gets a 600 x 900 cover made from the player's own ROM (`linux/cover_gen.c`): its title screen run
  headless in mGBA (logo cut out and xBRZ-smoothed, the screen blurred behind as the scene), the hero's trainer
  picture from the ROM's table (a hack's own hero), and the base game's box legend as official artwork (downloaded
  once from PokeAPI's sprites into DATA/boxart/official), with light, rays and sparkles. Saved as the game's box art,
  so a pick or the player's own picture replaces it. A square picture of the player's own doesn't stop `TALL` looking
  (it stays as an alternate); new art takes the name the player's pictures already use ("Pokemon - Emerald.jpg").
- **The game list's bar** keeps its buttons whole: when they leave no room (a big window at a large UI SIZE), the
  PokeDaisy name steps aside and only the daisy shows.
- **Every spelling of Pokemon** in a file, folder or PC game's title becomes "Pokémon <Title>": any case, the é composed,
  decomposed or garbled ("PokÃ©mon"), Poke'mon, a split "Poké mon", PKMN, "Pokemon-" / "_" / "." separators, a
  leading "The" or a trailing ", Pokemon", "Ver." words, and never twice. Japanese "Pocket Monsters" carts keep that name.
- **Title cards** on the desktop host's game list: a game with no art shows its name on a card in its console's colour,
  and a PC fan game's own title screen (mostly "PRESS ENTER") is never its cover; a cover older versions saved from
  it (byte for byte the game's title picture, never one you picked) is cleared so SteamGridDB can look again. A long
  name no longer runs off the foot of a tile whose tags take two lines.
- **COLLECTIONS** on the desktop host's game list: a row of tabs under the bar (ALL, GBA, GBC, GB, NDS, 3DS, PC, ROM
  HACKS, ORIGINALS, FAVORITES, each with its count, empty ones hidden), switched with LB / RB or a tap; FAVORITE /
  UNFAVORITE in a game's X options (DATA/favorites.txt).
- Desktop: 3DS games get their own 3DS tab in the game list, and a 3DS cart image (.3ds / .cci) counts as an original
  game (not ROM HACK) whatever its file is called; X / Y Legacy, Rising Ruby, Sinking Sapphire and Prismatic Moon stay hacks.
- Desktop: Rising Ruby and Sinking Sapphire 2.1 (built on Omega Ruby / Alpha Sapphire 1.4 under title ids of their own,
  000400000FF5C400 / 000400000FF5C500) boot with their own saves and get the ORAS companion's PARTY and BAG.
- Desktop: Prismatic Moon (built on Ultra Moon 1.2 under title id 000400000FF5B100) boots with its own save and gets the
  Ultra Moon companion's PARTY and BAG.
- Desktop: the 3DS Mystery Dungeon games (Gates to Infinity, Super Mystery Dungeon, US carts) boot; a save of theirs
  without its format file is refused instead of given the main series' format.
- Desktop: X / Y, Omega Ruby / Alpha Sapphire and X / Y Legacy have a companion (C or the COMPANION hotkey):
  PARTY (with summaries) and BAG, read from the game's memory, the names, types and moves from the player's own cart.
- Desktop: Sun / Moon have the 3DS companion too (Gen 7's text archives, u32 bag entries, BFLIM party icons;
  upstream's addresses from a Moon save).
- Desktop: Ultra Sun / Ultra Moon have the 3DS companion (PARTY and BAG, mapped on an Ultra Moon save; no party
  icons or PLACE yet).
- Desktop: every library tile is laid out alike (name in two lines at most, cut with "..."; system and kind on one
  row; version left and FULL / PARTLY / PLAY ONLY right on the last row), so the tags line up across a row
- Desktop: CHOOSE BOX ART marks only the picture in use as "Its box art now"; any other picture in the game's
  folder can be picked (the pick is kept in DATA for that ART STYLE, the folder's files aren't renamed)
- Desktop: a PC fan game's INFO shows its own program in PROGRAM (it showed the borrowed player's name inside the
  game's folder, a file that isn't there), plus RUNS ON for the other game's player it plays on
- Desktop: SAVE BACKUPS (SETTINGS > LIBRARY) sets how many backups each game's save keeps: 1, 3, 5, 10 (the old
  fixed count, still the default), 20 or 50
- Desktop: the companion's WILD ENCOUNTERS, AUTO-RUN and RUN INDOORS rows work wherever the quick menu's do (they
  read N/A on the desktop before)
- Desktop: DARK MODE gains AUTO (OFF, ON, AUTO in the companion's SETTINGS): it follows the system's light or dark
  theme (Windows' app theme, GNOME's color scheme) and changes with it; the library's moon or sun ends AUTO
- Desktop: ZOOM under ASPECT in the companion's SETTINGS shows the zoom step (a share of the closest) and picks one
  from a list
- Desktop: GAME BUTTONS (SETTINGS > CONTROLS) rebinds each game button on the controller and on the keyboard, one by one
  (press the new one; a button that had it swaps), with RESET CONTROLLER / RESET KEYBOARD. Kept in DATA/controls.ini;
  GB / GBA games and the menus (a DS game keeps its own). A side never changed still follows BUTTON LAYOUT.
- Desktop: HOTKEYS gains UNDO SAVE, UNDO LOAD, SLOT NEXT, SLOT PREV, FF HOLD (held), SPEED CYCLE (GAME SPEED's steps),
  SOFT RESET (A+B+SELECT+START for 12 frames), RESTART (a power-on reset) and MUTE, for GB / GBA games.
- Desktop: TURBO A and TURBO B in GAME BUTTONS (on no button until given one): held, A or B is pressed two refreshes in
  four (about 15 a second) in GB / GBA games.
- Desktop: ADD TO DESKTOP in a game's X options makes a desktop shortcut (Windows .lnk, Linux .desktop) that runs
  PokeDaisy with --data and the game's path, its icon the box art fitted to 256x256 (kept in DATA/shortcuts; a PC fan
  game with no art takes its .exe's icon). An existing file of that name is never replaced. A game started by its path
  is stamped in played.txt like one started from the list.
- Desktop: HIDE FOLDER in a game's X options hides every game in its folder and the folders inside it (a folder line
  in DATA/hidden.txt, so games added there later stay hidden too); INCLUDE FOLDER on any of them brings them back.
- Desktop: games in a .zip or .7z are listed and played: the first .gba / .gbc / .gb / .nds inside is unpacked once
  into DATA/unpacked/<archive>/ (written again only when the archive's file changes, checked by its CRC; nothing
  there is ever deleted) and that copy is the game. zlib, minizip and the LZMA SDK's 7z reader come from mGBA's tree.
- Desktop: SEARCH on the game list's bar (or START) narrows every tab to the games with the words typed in their
  name or file name, with the on-screen keyboard on a pad; on a keyboard "/" or CTRL+F filters as you type (ENTER
  keeps, ESC clears). B clears a search before it quits.
- Desktop: INFO and COPIES show a PC fan game's whole folder and the program (.exe) PLAY starts, so two installs of
  one game (say a game and its Definitive Edition, both titled alike) can be told apart.
- Desktop: INFO in a game's X options shows its names, console, kind, version, support, file, folder, size, save,
  added and last played dates, and COPIES: the other files that are the same game, each with its size and folder,
  with KEEP THIS ONE / HIDE THIS ONE / INCLUDE THIS ONE. HIDE keeps a file out of the list (DATA/hidden.txt, by
  path; nothing is deleted) and puts it in a HIDDEN tab, where INCLUDE brings it back.
- **SORT** on the desktop host's game list: a `SORT` button in the top bar orders the games by name (A-Z / Z-A),
  recently added (DATA/added.txt, first seen by the list; the file's time for games already there), recently played
  (DATA/played.txt, written by PLAY) or console (GB, GBC, GBA, DS, PC). Remembered in settings.ini.
- **RENAME edits in place** on the desktop host: it opens on the game's current name with a cursor at the end (LB / RB,
  a tap, or the keyboard's arrows, HOME and END move it; B / X delete before it, DELETE after it), `RESET NAME` goes
  back to the automatic name, and a renamed game keeps its box art (art stays filed under the automatic name).
- **EDIT SAVE's controller help**: a bar along the bottom of every editor screen shows what A, B, X, Y and the
  shoulders do there (LB / RB, or L / R under the NINTENDO button layout), and LB / RB jump by first letter in the
  species, move and item lists. In the APP THEME looks those buttons stay named along the foot (the sliders' left /
  right, LB / RB, Y and X; the lists' next letter) rather than the usual A Choose and B Back.
- **EDIT SAVE's IV and EV sliders**: left / right step a stat (held, it repeats), LB / RB by ten, Y to the most, X to 0,
  with the EV total and what's left of 510 shown and kept to; the pad's X is a backspace wherever you type.
- **EDIT SAVE's LEGALITY**: a LEGAL / CHECK / NOT LEGAL badge on every party and box Pokemon, and a LEGALITY page per
  Pokemon listing IVs over 31, EVs over 255 / 510, moves or items the game lacks, a met level over its own (each with
  FIX, plus FIX ALL), and as CHECK a move outside its level, TM, tutor and egg lists.
- **EDIT SAVE's STATS, QUICK EVS and suggested natures**: per stat its base, now (and before your changes), least and
  most with the nature's +/-, worked out live; nine EV roles with their spread and nature, the best fit for the base
  stats picked first; and the NATURE list opens with two or three natures from the Pokemon's sets or base stats,
  then all 25 with their +/-.
- **EDIT SAVE's QUICK SET**: level 50 / 100 in one press, PERFECT (31 IVs plus the best-fit role's EVs and nature), a
  Hidden Power type picker that moves each IV by one point at most, and COPY AS SHOWDOWN to the clipboard.
- **EDIT SAVE's bag**: a HOW MANY? stepper (left / right, LB / RB by ten, Y most, X least), MAX ALL per pocket, ADD ALL
  TMS and ADD ALL BERRIES (with how many didn't fit when the pocket fills), the items added last at the top of ADD AN
  ITEM, and each pocket's slots used.
- **EDIT SAVE's bag in FireRed / LeafGreen games**: their items go in the right pockets (Poke Balls had shown as TMs,
  key items as Poke Balls, TMs as berries), since FireRed numbers its pockets in its own bag's order.
- **EDIT SAVE's CHANGES**: SAVE CHANGES first lists every change against the save on disk (money, coins, each item
  stack, each Pokemon with what changed), and A on one puts just that one back.
- **EDIT SAVE's TRAINER** (GBA saves): play time, the eight badges one by one, and filling the regional or national
  Pokedex (badges and the Pokedex for the retail games only).
- **EDIT SAVE's DS bag sorts by pocket**: in Platinum, HeartGold and SoulSilver a pocket's `ADD AN ITEM` and its
  search list only that pocket's items, and `ADD ANY ITEM` puts each in its own pocket.
- **EDIT SAVE's bag** on the desktop host lists each pocket's items from the game's own item table to scroll through (`SEARCH BY NAME`
  narrows it), and `ADD ANY ITEM` puts an item in its own pocket, onto the stack you already carry.
- **EDIT SAVE's Pokemon** on the desktop host also sets a GBA Pokemon's EXP within its level, its friendship and each
  move's PP boosts (the most PP following them), each checked against what the game allows.
- **EDIT SAVE's MOVE IT** on the desktop host moves a GBA Pokemon (eggs too) to another party or PC box slot by the
  game's own rules (swap, join the party last with its stats worked out, close the party's gap, keep one that can
  battle, no mail into the PC), shows each Pokemon's OT and the game it came from, and UNDO ALL drops every change
  not saved yet, as Android's PC BOXES does.
- **EDIT SAVE's moves** on the desktop host list what the Pokemon can learn by its level first (level up, TM / HM, the
  tutors, its pre-evolutions), and a retail GBA game refuses a new move it couldn't learn, as the Android editor does.
  Egg moves count too, read from the game's own egg move table.
- **EDIT SAVE for Gaia, Odyssey, Unbound and Radical Red** on the desktop host: their saves (0xFF0 bytes a sector,
  Unbound's own signature, the bag and extra boxes past the usual blocks, CFRU's 58-byte boxes and 25 of them, plain
  party and box records) open for money, the bag, the party, every box, MOVE IT and play time. The editor works on
  them as retail's records and writes back only what changed, the game's way; TRADE SAVES stays with the games that
  keep retail's Pokemon. EDIT SAVE carries NEW on GBA games for its first week.
- **EDIT SAVE for Heart and Soul**: the same as Wishes and Petalburg below, with its party, money and coins 4 bytes on
  and its six pockets (MEDICINE its own) where its bag keeps them.
- **EDIT SAVE for Wishes of Tomorrow and Petalburg Dynasty** (pokeemerald-expansion builds) on the desktop host:
  their blocks' own sizes, the fields they pack into a record's high bits kept as they are (species, moves, PP, EXP),
  PP from their own move table and each item's pocket from their own item table. The ability isn't changed there and
  a nickname takes 9 letters (letters 11 and 12 live elsewhere).
- **EDIT SAVE's PRESETS** on the desktop host: `IMPORT SETS` copies battle sets (Showdown text, CSV, JSON, or a .zip /
  .rar of them) into `<data>/presets`; a Pokemon's `PRESETS` lists its sets for the game's generation and fills in moves,
  nature, EVs, IVs (Hidden Power's type through them), item and ability, naming what the game can't do. `PASTE SET`
  takes a set from the clipboard. No sets are bundled: the first `PRESETS` with none downloads Smogon's sets for
  generations 1 to 9 from the pkmn project's public lists into `<data>/presets/smogon`, and `GET SETS` refreshes them.
- **PC fan games** on Windows: an RPG Maker game's folder (Reborn, Tectonic, Fire Ash, Insurgence, Phoenix Rising,
  ...) is a tile in the game list tagged `PC`, `FAN GAME` and `PARTLY` or `PLAY ONLY`. It starts with its own player
  from a folder in `DATA\pc`, full screen at `WING ROOM`'s size, and saves where it always does. A script the player
  loads tells the wings about the party, the place and the battle (the foe's card), and the bars above and below the
  game show the badges, money, play time, dex counts, zoom, speed and what's wild. `LT` / `RT` zoom the game's camera,
  `L3` fast forwards, `INSTANT TEXT` is in the game menu, and older games that only read the keyboard get the
  controller too. Games made for the original RPG Maker XP player run on a newer player found beside them, with
  stand-ins for their helper DLLs; a game on its own player is drawn whole, full screen, through `SHADER` and `COLORS`.
  A game that lists another language before English starts in English (its language choice and a new
  adventure's options start there), without changing its files.
- **PC fan games' BAG, DEX and GUIDE**: the game menu of a fan game with wings has `BAG` (pocket by pocket, each
  item's own text), `DEX` (every species with `SEEN` / `CAUGHT`, unseen ones hidden, types and where each is wild)
  and `GUIDE` (every area's wild Pokemon from the game's data, the area you're in first). The companion script reads
  them from the game (Essentials v15 to v21 and Reborn style games) and writes `book.json` every few seconds while
  they change. The battle hook is checked again every few seconds, so a game whose scripts define the battle again
  after it loads (the foe's card stayed empty) is followed too.
- **The controller in mkxp-z fan games** (Fire Ash, Floral Tempus, Reborn, Tectonic, ...) goes through
  PokeDaisy: the game's player reads only the first controller Windows lists, which on some handhelds isn't the
  built in one (stuck on a CONTROLS screen, or `A` and `B` swapped), so the player sees no controller and
  PokeDaisy presses its keys for your buttons, by `BUTTON LAYOUT`. `START` opens the game's menu there too. The
  player's `F1` key binding window, which needs a mouse, can't open, and a 32-bit player (Bushido's) may use 4 GB, so
  it no longer runs out of memory as it starts on a big screen.
- **mkxp-z fan games run at their own speed**: PokeDaisy turns off the player's `vsync` and `syncToRefreshrate`
  (Eon Guardians turns them on), which stalled the game window over PokeDaisy's at about 7 frames a second
  and lost most presses. A quick tap on the controller now reaches a game that reads only the keyboard too: each
  press stays down at least 60 ms, and PokeDaisy checks the buttons every 8 ms while it presses the game's keys.
- **mkxp-z fan games get the controller handed straight to them**: PokeDaisy no longer presses keys
  for your buttons there, it writes the buttons held to a small file the companion reads at each of the game's input
  updates. Keys only landed while Windows kept the game's window in front and the player's own key bindings were
  untouched, so on some handhelds the pad did nothing. The run button was SHIFT, which Windows can latch (Sticky Keys
  after five quick presses, or a key-up lost while another window had the foreground), leaving the player running
  all the time; no key is pressed now.
- **No fan game gets pressed keys any more** (Reminiscencia, Rejuvenation and the rest): games that read only the
  keyboard get the same direct feed, and until the companion has loaded nothing is pressed at all, so no key is left
  held and nothing moves or picks by itself. The controller stays the game's whichever window Windows puts in front
  (a handheld's overlay used to take it away).
- **Buttons already held as a controller connects are left out until they let go**: some handhelds list a second
  device beside their own pad whose report leaves a button or a stick direction on for good, and PokeDaisy took it for
  a held button, so menus scrolled and picked by themselves. Any button or direction already on as a pad connects is
  ignored until it's released once; after that it works like any other.
- **Fan games start again after 1.65.6**, which stopped each one at a script error, and a game PokeDaisy has no
  companion for (Phoenix Rising) reads the controller itself instead of getting pressed keys.
- **The controller keeps working in games that set up their own input after the first screens** (Awakening
  stopped answering after its language choice): PokeDaisy notices and hooks the game's new input again.
- **Indigo is back in the library**: it was hidden for a day while its controller misbehaved; with no keys
  pressed for the controller any more it plays like the rest.
- **The controller answers at once in fan games on Windows handhelds**: PokeDaisy reads an Xbox style pad through
  XInput, which keeps working while the game's window is in front. Through raw input a tap reached PokeDaisy late
  and let go later, so menus lagged and moved 3 to 6 rows a press (Indigo, Reminiscencia, Reborn, Rejuvenation).
- **One job a button in fan games**: LT only zooms out, RT only zooms in and L3 only turns fast forward on and
  off, even when GAME BUTTONS gives one button two of them. HOTKEYS on other buttons (GUIDE, SHARE, paddles) open
  the game menu, toggle fast forward or zoom there, and the rest no longer fire later in a cartridge game. The
  manual lists what every button does.
- **One D-pad press moves a fan game's cursor one row** (Indigo's menus skipped two or three), and **a game that
  restarts itself** after one of its own options (Indigo's VSync: "Restart now?") is started again by PokeDaisy,
  with its wings and the controller, instead of stopping at "Windows cannot find 'Game.exe'".
- **Fan games no longer lag** (Indigo, Reborn, Rejuvenation, Reminiscencia...): PokeDaisy repaints its wings beside
  the game only when they change, about 15 times a second at most, instead of the whole screen at every refresh,
  which took the handheld's graphics from the game. The controller is still read every 8 ms.
- **No lag after each button press in fan games**: the file the controller's buttons go through is kept open
  for the whole play instead of rewritten and reopened at every press, which Windows' antivirus scanned each time.
- **The left stick moves you in Phoenix Rising**, as the D-pad does: the game reads the D-pad and buttons by
  itself but not the stick, so PokeDaisy presses the arrow keys for the stick alone, one direction at a time, and
  lets them go as the stick centres, the game leaves the front or the GAME MENU opens.
- **Indigo / Añil, Reminiscencia, Reborn and Rejuvenation read the controller a new way** (the other fan games
  are unchanged): in a game on old Essentials' keyboard input, PokeDaisy reports the pad's buttons where the game
  reads its keys (`Input.getstate`), so the game's own menus, triggers and repeat run as on a keyboard and no
  answer of Input's is wrapped; on mkxp-z's own input, the presses and releases are worked out once per update
  and holding a button repeats by the clock (0.4 s, then every 0.1 s), so a game running its input two or three
  times a frame no longer skips rows. In these four the map's zoom and WIDE VIEW return only after a second of
  quiet, and the wings' names and icons are asked of the game once each. Every fan game now writes frame time
  stats and slow steps to pokedaisy.log ("PC companion:" lines), and `POCKET_PC_INPUT=feed|source|native` picks
  the input path for a check (native shows the game's player the pad itself).
- **Fan game ZOOM holds still while you walk, and its percent is right**: the zoom only gives way to a message, a
  menu, a battle or an event that lasts two seconds, and comes back after a second of plain map, so walking no
  longer makes the picture go small and big. If a game's events still keep undoing it, PokeDaisy turns ZOOM off
  for that play and the bar says `ZOOM OFF`. The bar shows the zoom the game is really at (100% in a menu), it
  takes the hints' place for a few seconds after `LT` / `RT`, it shows in the top bar while the hints are up, and
  the battery reads `BATTERY 88%` (a bare percent there was taken for the zoom).
- **Naming yourself or a creature in a fan game works from the controller** (Reborn, Rejuvenation and any
  Essentials game that asks you to type): once you've pressed a controller button, a name screen that wants the
  keyboard opens as the game's own letter grid instead, for that entry only. Games with a second, cursor name screen
  (Essentials v17 to v21) get that one; Reborn and Rejuvenation get the grid built into their name screen. Your saved
  text entry option is never changed, and a keyboard-only player still types as before.
- **CHEATS on the desktop host** (GBA games), as on Android: the companion's `SETTINGS` > `CHEATS` page with the master
  switch, the `BUILT IN` cheats (`INFINITE HP`, `INFINITE PP`, `MAX MONEY`), your codes switched on and off live,
  `ADD FROM CLIPBOARD` (no keyboard needed, every line checked by mGBA first), `IMPORT FILE` from `DATA\cheats`
  (`.cht`, `.cheats`) or a file dropped on the window, and `REMOVE`. Turning a cheat off undoes it, and
  achievements pause while one is on. New features on the desktop carry a green `NEW` on their row for a week.
- **DS cheats on the desktop host**: Action Replay DS codes run by melonDS, from the DS companion's `SETTINGS` > `CHEATS`
  page (the master switch shared with GBA games, codes on and off, `ADD FROM CLIPBOARD`, an `IMPORT` row for each file
  in `DATA\cheats`, `usrcheat.dat` databases included, and `REMOVE`). Pressing A on a DS `SETTINGS` row no longer also
  opens a stray `DS LAYOUT` list.
- **HOME tab on the desktop host** (GBA and Game Boy games), as on Android: the first tab, which the companion opens
  on. A status bar (money, the computer's clock, a laptop's battery) over the party, the map and the trainer's badges,
  play time and dex, with shortcuts along the bottom; it fits itself to the companion's size and never scrolls.
  `SETTINGS` > `HOME TAB` shows or hides each card and picks the shortcuts. A `TAB BAR` saved before HOME gets HOME
  first (its fifth tab moves under `MORE`), and BACK from a tab HOME opened returns to HOME.
- **QUICK HATCH on the desktop host** (Emerald), as on Android: `SETTINGS` > `GAMEPLAY` > `QUICK HATCH` (off at
  first) gives an Egg in the party a `HATCH` button on its summary. After a confirm the companion closes and the next
  step on the field plays the game's own hatching (the Egg's cycles to 0 through the game's SetMonData, the daycare's
  step counter to 254). It refuses while an Egg higher in the party is already due, since that one would hatch first.
- **WILD PIN on the desktop host** (English FireRed rev 1, LeafGreen, Emerald, Monomyth v1.0 / v1.1), as on Android:
  `SETTINGS` > `GAMEPLAY` > `WILD PIN` (on at first) puts `PIN` on `GUIDE` > `HERE`'s grass, surfing, rock smash and
  rod rows. While pinned, that method's slot array on the map is written over the running ROM's copy (every slot the
  species at its own lowest and highest level there; all ten fishing slots, so any rod), guarded by the file's CRC32;
  the file's bytes go back when a wild battle starts (gBattleTypeFlags' TRAINER bit clear), on another map, or on
  `UNPIN`. Greyed in a battle or with the NUZLOCKE tracker on; achievements pause while one is in. The HUD's `WILD`
  button wears a red pin meanwhile.
- **SHINY HUNT on the desktop host** (Game Boy Color and GBA games), as on Android: a `HUNT` tab under `MORE` counts
  a hunt by `ENCOUNTERS`, `RESETS`, `EGGS` or `BY HAND`, with its odds, play time, phases and earlier hunts, and the
  HUD shows its count (a tap opens the tab, or counts one on a `BY HAND` hunt). A shiny met ends the hunt and stops
  fast forward, and `LOAD STATE` / `RESTART GAME` (companion, quick menu, menu and hotkeys) wait while it's out. Each
  game's hunts are kept in `hunts/<crc>.txt` beside the saves, in the app's own text format.
- **MISSIONS on the desktop host** (Unbound, Lazarus, Super Mariomon, Odyssey), as on Android: a `MISSIONS` tab under
  `MORE` (`QUESTS` in Odyssey) shows the game's own mission log, read from the ROM and the save: the story's line (the
  game's own GetStory run in a small Thumb interpreter, never in the game), each started mission with its state, text,
  what's left, reward line and checklist, and a filter. Rhythm's quests aren't there, as the desktop doesn't run it.
- **LEVEL UP ALL on the desktop host** (Monomyth v1.0 / v1.1), as on Android: `SETTINGS` > `GAMEPLAY` > `LEVEL UP ALL`
  raises the party, the PC or both to the highest level owned, the next unbeaten boss's strongest Pokémon or a level
  picked up to the higher of those (stopping at `LEVEL CAP`'s while it's on), on a free field, all or nothing: every
  record re-read first, every write put back if one fails. Level evolutions (and level + ATTACK vs DEFENSE) happen
  silently with the rename and Pokédex marks; `ASK FOR EACH` asks the moves one at a time. Achievements pause for the
  rest of the game once it's used. Not offered in v1.2, whose DEX tables the desktop doesn't read yet.
- **BATTLE BUTTONS on the desktop host**, as on Android's single screen: in a single battle of a game with battle
  input, `FIGHT` / `POKéMON` / `RUN` are drawn at the top right on the player's pick (beside a narrow game, inside it
  with the wings out) and clicked; `FIGHT` and `POKéMON` open the move and party lists (`BEST` / `OUT`, greyed rows part
  see-through over the game). The companion's `BATTLE` tab now drives the battle too, and closes after a pick so the
  game plays it. `SETTINGS` > `SCREEN` > `BATTLE BUTTONS` turns them off (saved as `nobattlebuttons`).
- **The FIGHT list fits a short game picture**: where four full move cards and `CANCEL` don't fit under the game's
  height, each card drops to one line (name and `PP`) and `CANCEL` shrinks, instead of the list running off the bottom
  and the cards' second lines spilling out (the companion's BATTLE tab's cards do the same).
- **SPOILERS on the desktop host**, as on Android: SETTINGS > COMPANION > SPOILERS (`SHOW` / `HIDE`, per game; a new
  save is asked once it's in the game, a save further on the first time the DEX or GUIDE opens). On `HIDE` the DEX's
  unseen entries are `-----` and shut (`SHOW IT`), EVOLVE's unseen names and MOVES' moves past the party's level are
  `???` (click to show), NEXT BOSS shows the next boss only with a count of the rest, HERE / WHERE IS gifts and trades
  and the wings' HERE icons keep unseen species back, BATTLE FOCUS and the wings leave out a foe's ability, item,
  stats and moves, unsent foes can't be opened, and HUNT's targets skip unseen wild species. Seen = the save's
  Pokédex, the species read in the party and battles, and what was clicked open; kept in `spoilers/<crc>.txt`.
- **SHARE CARD on the desktop host**: the `CARD` tab's `SAVE PICTURE` writes `shares/<game>-card-<time>.png`
  (1200x630): the game's own card front beside the party icons, the trainer's name, the game and `CHAMPION` once there
  is a Hall of Fame entry, on the frame `FRAME` picks (`DUSK`, `SUNSET`, `MEADOW`, `SLATE`). Upstream has no such button.
- **HALL OF FAME on the desktop host**: a `FAME` tab (under `MORE`) keeps a record per game in `fame/<crc>.txt`:
  badges, the GUIDE's bosses beaten, caught of the game's Pokédex, play time, a `DONE` percent (champion 30, bosses or
  badges 40, Pokédex 30) and the party. The first sample that reads the save as champion (the card's Hall of Fame entry,
  else the GUIDE's champion beaten) keeps the team, says so and saves the window as `fame/<crc>-champion.png` with a
  120x80 thumbnail for the tab. Upstream has no such tab.
- **JOURNEY on the desktop host**: a `JOURNEY` tab (under `MORE`) shows the save's timeline, newest first, kept in
  `journey/<crc>.txt`: badges counted as earned, GUIDE bosses beaten, each species new to the Pokédex (a jump of more
  than six at once is taken as another save), a shiny joining the party, NUZLOCKE partners fallen and the champion,
  each with its play time. Chips keep one kind. The first sample of a save only notes where it stands. Upstream has no
  such tab.
- **DISCORD STATUS on the desktop host** (`SETTINGS` > `APP`): Discord rich presence over the local Discord IPC pipe
  or socket, no network and no SDK. `GAME` (the default) shows the game and the session's start, `DETAILS` adds place,
  badges and the lead, `OFF` never opens the pipe. Updates go out at most every 15 seconds and a missing Discord is
  looked for every 20. The Discord application id comes from `-DPOCKET_DISCORD_APP_ID=` at build time or the
  `POCKET_DISCORD_APP_ID` environment variable; without one the row reads `NOT IN THIS BUILD`. Upstream has none.
- **WEEKLY CHALLENGES on the desktop host**: a `WEEKLY` tab (under `MORE`) shows this week's goals from
  `weekly.txt` of the public kinetic-hq/weekly-challenges repository, a copy of this repository's
  `challenges/weekly.txt` (downloaded in the background at most every six hours, kept in
  `challenges/weekly.txt` of the data folder; `SETTINGS` > `APP` > `WEEKLY CHALLENGES` turns it off). A goal counts
  JOURNEY lines (badges, new catches, GUIDE bosses, shinies) from START, with optional limits (a level cap, a party
  size, play hours); progress per game in `challenges/<crc>.txt`. No server and nothing sent. Upstream has none.
- **Launchers on the desktop host**: `--fullscreen` / `--windowed` (this start only, the saved FULLSCREEN stays),
  `--help`, unknown options ignored (never taken for a game), and full screen by itself when Steam's Big Picture or a
  Steam Deck's Game Mode starts it (`SteamTenfoot`, `SteamGamepadUI`, `SteamDeck`, gamescope). The manual's
  "Steam, Playnite and other launchers" page has setups for Steam, Steam ROM Manager (with the box art beside the
  games), a Steam Deck, Playnite, LaunchBox, the Xbox app and Winhanced.
- **ADD TO STEAM** in a game's options and **ADD ALL TO STEAM** in SETTINGS > LIBRARY: non-Steam shortcuts written
  straight into the signed-in player's `shortcuts.vdf` (read and written back whole; a backup first; nothing while
  Steam runs), each starting the game, tagged `PokeDaisy`, with the tall box art as the capsule and its icon, and with
  a SteamGridDB key the hero, logo and wide grid fetched in the background. The player's own Steam art stays.
- **COLLECTION on the desktop host** (on Android too, under `TOOLS`): `SETTINGS` > `LIBRARY` > `COLLECTION` reads every save the save
  editor can (GBA, and HeartGold / SoulSilver / Platinum with the DS build) and lists each party and box Pokémon in one
  list, with `SEARCH` (a name or a species), `GAME`, `SHINY ONLY` and `SORT` (`BY NUMBER` / `BY LEVEL` / `BY GAME`); the
  line under the list names its game and box. Picking one opens its save in the editor on it, or TRADE SAVES with its
  slot already picked (GBA PC Pokémon). Read only itself.
- **TIPS on the desktop host**, as on Android: `SETTINGS` > `APP` > `TIPS` (on at first) shows a TIP card at the top
  of the game now and then about a feature not tried yet (ZOOM, EXPAND, QUICK MENU, clicking the HUD, the PC, AUTO-RUN,
  WILD ENCOUNTERS, REUSABLE TMS) with the app's scheduler rules: 30 min of field play first, 5 min between cards, a calm
  field only, moments first (B held while walking, three wild battles in three minutes, a TM used up), never for a
  feature already used. NO THANKS / TRY IT are clicked; unanswered, the bar runs out and it may come back once an hour
  later. Kept in `tips.ini`. The FLY card (no region-map read yet) and the DS triggers card are left out.
- **RetroAchievements in DS games on the desktop host** (melonDS), as on Android: a DS cart's set is found by
  rcheevos' DS hash of the file and read over RA's DS map (main RAM, the ARM9's data TCM). Its lines show one after
  another at the top of the game, the pause menu's states keep the progress (`<state>.ra`), and achievements pause
  while a DS cheat is on. `SETTINGS` > `RETROACHIEVEMENTS` > `ACCOUNT` wears `NEW` for a week.

- **DS games in the Linux zip**: the desktop release builds the Linux host with melonDS too (`POCKET_MELONDS=ON`,
  its notices in `licenses/`), as the Windows zip, so a Steam Deck plays DS games.

- **Credits**: the game menu's `About` points to PokeDaisy's current home, pokedaisy.com, and
  [docs/CREDITS.md](docs/CREDITS.md) lists which parts of the program are Lidor's PokeDaisy and which are this fork's.

- **Nintendo 3DS games on the desktop host** (X, Y, Omega Ruby, Alpha Sapphire, Sun, Moon and the X / Y Legacy
  carts), on Azahar built in with `POCKET_AZAHAR`. Decrypted `.3ds` / `.cci` carts only (no console keys are ever
  bundled); both screens, the stylus by mouse, the circle pad on the left stick, and the save backed up before
  every start (the newest 10 kept). The companion and ZOOM come in later changes.

- **3DS layouts, states and fast forward**: six layouts of the 3DS's own (BOTH SCREENS, ONE SCREEN, PICTURE IN
  PICTURE, LARGE + SMALL, STACKED, SIDE BY SIDE) kept in `n3ds-settings.ini` with a DOCKED pick of their own, R3 /
  SELECT + RT / LT to step them, SWAP SCREENS, the touch screen brought in over the top one, the right stick's
  controller stylus, one state slot (`SAVE STATE` / `LOAD STATE`, F5 / F7), `FF TOGGLE` at `FF SPEED`, `MUTE`, and
  `SHADER` / `COLORS` / `PRESET` (a game's own look wins).
- **3DS wing layouts**: `TOUCH IN WING` and `WINGS` keep the 3DS's top screen centred (TOUCH IN WING sized by `WING ROOM`: 4x on
  1920 x 1080 / 1200 under `AUTO` or `GAME FIRST`), the companion's party and
  trainer facts in the wings (read again about once a second), the touch screen in the right wing (a tap grows it over the game, or
  beside it with `TOUCH GROWS` `BESIDE THE GAME` for DS and 3DS alike; a tap outside or B puts it back) or floated in on demand; `SETTINGS` > `3DS LAYOUT` (`3DS LAYOUT ON TV` while docked) picks any of the eight from drawings.
- **Deeper GBA hack guides**: GUIDE > HERE lists each area's items and people, and WHERE IS is built from them, for
  Lazarus, Monomyth 1.1, Emerald Seaglass, Glazed, Petalburg Dynasty, Wishes of Tomorrow, Too Many Types 2, SoulGold,
  Emerald Imperium, Dreamstone Mysteries and R.O.W.E., read from each player's own ROM
  (`scripts/gen_guide_areas_emerald_rom.py`). Aesthetic Red gets a GUIDE: its gyms' teams, FireRed's League, HERE and
  WHERE IS. Modern Emerald gets one too: Emerald's bosses, HERE and WHERE IS from its source.

</details>


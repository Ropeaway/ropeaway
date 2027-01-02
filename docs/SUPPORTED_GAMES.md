# Supported games

Every game [Ropeaway](../README.md) knows, and how much of the companion follows it on Windows, Linux and Android. This
list is for version 0.5.29. Its Windows tags follow the game tables the program itself uses.

**Contents:** [How to read it](#how-to-read-it) · [At a glance](#at-a-glance) · [Main series games](#main-series-games) ·
[ROM hacks](#rom-hacks) · [RPG Maker fan games](#rpg-maker-fan-games) ·
[Games that play without the companion](#games-that-play-without-the-companion) ·
[Switch games](#switch-games-android-only)

Ropeaway comes with no games. You play your own dumps of carts you own, ROM hacks you patch from them, and your own
copies of fan games.

## How to read it

Each game gets a tag for how much of the companion follows it. The game list shows the same tags.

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
[desktop-game-support.md](manual/desktop-game-support.md) goes through every tab, game by game, and
[supported-games.md](manual/supported-games.md) explains how a ROM is recognised.

What each game can *do* (EXPAND, one-press battle picks, FLY and the rest) is in [ROM_FEATURES.md](ROM_FEATURES.md).

## At a glance

| Kind of game | Windows / Linux | Android |
| --- | --- | --- |
| Main series, Game Boy and Color (Red to Crystal) | ✅ English carts, German Crystal, every Yellow; ◐ the other languages | ✅ / ◐ English, German, French, Italian and Spanish carts |
| Main series, Game Boy Advance (Ruby to Emerald) | ✅ English carts; ◐ other languages (no GUIDE on Japanese carts) | ✅ |
| Main series, DS (Platinum, HeartGold, SoulSilver, Black, White, Black 2, White 2) | ✅ every language (Japanese and Korean names blank) | ✅ / ◐ |
| Diamond and Pearl (DS) | ◐ party, bag, dex, battle, guide, map, trainer, place | ◐ party, bag, dex, battle, guide, map, trainer, place |
| Main series, 3DS (X to Ultra Moon) | ◐ party and bag (Linux untested) | ▶ beta: plays on Azahar in the release APK, with the eight `3DS LAYOUT`s, the party and trainer in `WINGS`, `SAVE EDITOR` and a companion panel with the party and bag, not yet checked on a device |
| Mystery Dungeon | ✅ Red Rescue Team; ◐ Explorers; ▶ the two 3DS games | ✅ Red Rescue Team; ◐ Explorers |
| Game Boy and Color ROM hacks (11) | 3 ✅, 8 ◐ | ✅ / ◐; ▶ the ones Windows reads by a guess, Gen II Graphics, Brown and translated Green |
| GBA ROM hacks (97 entries) | 52 ✅, 44 ◐, 1 ▶ | 56 ✅, 40 ◐, 1 ▶ |
| DS ROM hacks (9) | 6 ✅, 3 ◐ | ✅ Renegade Platinum, Sacred Gold / Storm Silver, the Redux builds, Moon Black 2; ◐ Origin HeartGold, HeartFelt Gold, Blaze Black / Volt White, Boundless Black 2, Flucient Platinum |
| RPG Maker fan games | Windows: ◐ 22 games, 19 of them run so far; ▶ Phoenix Rising; Linux: ❌ | Beta: checked game by game (see the table); most go from the title into a new game or a save, with the companion |
| Switch | ❌ | Through your own Peanuts Native app |

## Main series games

### Game Boy and Game Boy Color

The Windows game list tags every Game Boy and Game Boy Color game `PARTLY` for now, even the `FULL` ones below.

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

### Game Boy Advance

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

### Nintendo DS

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

### Nintendo 3DS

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
| Detective Pikachu | USA | ▶ PLAY ONLY | Untested | ▶ | Not yet |

## ROM hacks

### Game Boy and Game Boy Color hacks

| Game | Version | Windows / Linux | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| PureRed / PureBlue | 2.7.6 | ◐ PARTLY: no GUIDE | ◐ | Not yet |
| PureRed / PureBlue / PureGreen | 2.7.7 | ◐ PARTLY: read as 2.7.6 by a guess, no GUIDE | ▶ play only | Not yet |
| Yellow Legacy | 1.0.10 | ✅ FULL | ✅ | Not yet |
| Red / Yellow Gen II Graphics | Red 2.0, Yellow 1.1 | ◐ PARTLY: no DEX pages, standard look | ▶ play only | Not yet |
| Brown | 6.1.2, 6.0.1 | ◐ PARTLY: no DEX, no GUIDE, no place names | ▶ play only | Not yet |
| Green, translated | LandaR 1.0 | ◐ PARTLY: no battle buttons, no GUIDE, no place names | ▶ play only | Not yet |
| Crystal Legacy | 1.3.1 | ✅ FULL | ✅ | Not yet |
| Crystal Clear | 2.5.11, 2.6.0 (4 builds) | ◐ PARTLY: no GUIDE | ◐ | Not yet |
| Prism | 0.95 build 254 | ◐ PARTLY: no GUIDE | ◐ | Not yet |
| Polished Crystal | 3.2.0-3.2.3 (16 builds) | ✅ FULL | ✅ | Not yet |
| Yume Blue, Ambrosia | the builds in circulation | ◐ PARTLY: read by a guess from the game they are built on | ▶ play only | Not yet |

### Game Boy Advance hacks

Ropeaway's Android app reads these hacks with the same game data as Windows. Most of the rows Ropeaway added haven't
been checked on Android yet, so treat their Android tag as expected, not proven.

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
| Emerald Kaizo | 2.0 | ✅ FULL | ◐ not checked | Not yet |
| Lazarus | 2.0 | ✅ FULL | ✅ | Run on copy |
| Emerald Seaglass | 3.0 | ✅ FULL | ✅ | Run on copy |
| Too Many Types 2 | 1.5.2 | ✅ FULL | ✅ | Run on copy |
| Glazed | 9.2.0 | ✅ FULL | ✅ | Real save |
| Emerald Imperium | 1.3.1 | ✅ FULL | ✅ | Run on copy |
| Quetzal | English Alpha 9 v0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Quetzal | Spanish Alpha 9 v0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Quetzal | Alpha 9 v1 (EN / ES) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Quetzal | Alpha 0.8.4 (EN / ES) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Moemon Quetzal | Alpha 0.8.4 Hotfix (EN/ES) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Super Mariomon | 1.2.1-1.3, 1.5.1, 1.5.2 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Recharged Emerald | 2.2.5, 2.2.8, Rebalanced | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Not yet |
| Modern Emerald | 3.6 | ✅ FULL, but GUIDE's HERE shows the original wild encounters, not the modern ones | ✅ | Run on copy |
| Elite Redux | 2.65.3b, 2.65.4.1b | ◐ PARTLY: GUIDE has wild creatures only | ✅ | Not yet |
| Team Rocket Dragonsden | 1.5 | ✅ FULL: party, bag, battle, DEX, GUIDE | ◐ DEX and GUIDE seen; party, bag and battle not checked | Not yet |
| Team Rocket Dragonsden | 2026 3.0.9 (Spanish) | ◐ PARTLY: GUIDE has wild creatures only | ✅ | Not yet |
| Wishes of Tomorrow | 1.2.6 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ✅ | Real save |
| Wishes of Tomorrow | 1.3.2 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ◐ not run on a device yet | Run on copy |
| Petalburg Dynasty | 1.12.2 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ✅ | Run on copy |
| Petalburg Dynasty | 1.14.2 | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ◐ not run on a device yet | Run on copy |
| Dreamstone Mysteries | the one release | ✅ FULL | ✅ | Run on copy |
| Monomyth | 1.0 | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only | ✅ | Run on copy |
| Monomyth | 1.1 | ✅ FULL | ✅ | Run on copy |
| Monomyth | 1.2 | ◐ PARTLY: no DEX | ✅ | Not yet |
| Emerald Rogue | 2.2.1-EX | ◐ PARTLY: no GUIDE (none on Android either) | ✅ | Run on copy |
| Emerald Rogue | 2.2.1 Vanilla | ◐ PARTLY: read as 2.2.1-EX by a guess, no GUIDE | ◐ not checked | Not yet |
| SoulGold | 1.1.4, 1.2 (3), 1.2.1 (2) | ✅ FULL | ✅ | Run on copy (1.2.1) |
| R.O.W.E. | 2.1.9.1 Experimental | ◐ PARTLY: GUIDE has HERE and WHERE IS, no NEXT BOSS | ◐ | Run on copy |
| Generation 3 Evolved | 1.0.0, 1.0.17, 1.0.22, 1.0.26, 1.1.3, 1.1.7 | ◐ PARTLY: party, bag, battle; 1.1.3 and 1.1.7 also DEX, GUIDE (no NEXT BOSS) and one-press picks | ◐ | Not yet |
| Heart and Soul Legends | M8.1b, M9.16, M9.17f | ◐ PARTLY: party, bag, map; M9.17f also DEX and GUIDE (HERE, WHERE IS) | ◐ M9.17f: party, bag, map, DEX and GUIDE seen; M9.16 not checked | Not yet |
| Ceruleum | 1.1.1, the more common build | ✅ FULL: party, bag, battle, DEX, GUIDE | ◐ | Not yet |
| Ceruleum | 1.1.1, the other build | ◐ PARTLY: party, bag, battle, no DEX or GUIDE | ◐ | Not yet |
| RecordKeepers | 1.2.1 | ◐ PARTLY: party, bag, no DEX or GUIDE | ◐ | Not yet |
| Oops All Eevees! | 1.3.2 | ◐ PARTLY: party, bag, battle, no DEX or GUIDE | ◐ | Not yet |
| Aesthetic Red | 1.1 Final | ✅ FULL: party, bag, battle, place names, DEX, GUIDE | ◐ | Not yet |
| Amethyst | 1.4.3 (its current download) | ✅ FULL | ✅ | Not yet |
| Heart and Soul | German patch | ◐ PARTLY: party, bag, battle, names from the cart, no DEX or GUIDE | ◐ | Not yet |
| Quetzal | Alpha 9 v1 (DE v0.17) | ◐ PARTLY: GUIDE has NEXT BOSS and wild creatures only (English names) | ◐ | Not yet |
| SoulGold | 1.2 German Alpha 1 | ✅ FULL (English names) | ◐ | Not yet |
| Team Rocket Dragonsden | 2026 3.1 (Spanish) | ◐ PARTLY: GUIDE has wild creatures only | ◐ | Not yet |
| Petalburg Dynasty | 1.11.1 | ◐ PARTLY: party, bag, battle, names from the cart, no DEX or GUIDE | ◐ | Not yet |
| Crestfall | 2.0.0 | ◐ PARTLY: party, bag, battle, names from the cart, no DEX or GUIDE | ◐ | Not yet |
| Crestfall | 2.1.0 | ✅ FULL: party, bag, battle, DEX, GUIDE, names from the cart (no PC boxes yet) | ◐ | Not yet |
| Super Emerald | expansion 1.18 build | ✅ FULL: party, bag, battle, DEX, GUIDE, names from the cart | ◐ | Not yet |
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
| Light Platinum | the build in circulation | ✅ FULL: party, bag, battle, its own names, DEX, GUIDE | ◐ bag, DEX, map and GUIDE seen; party and battle not checked | Not yet |
| Dreams | 1.5.3 | ✅ FULL: party, bag, DEX, GUIDE, battle, names, place names | ✅ | Not yet |
| Crown | Beta 1 v9 | ✅ FULL: party, bag, DEX, GUIDE, battle, place names | ✅ | Not yet |
| Investigations: Turnabout at Sea | the build in circulation | ✅ FULL: party, bag (with its EVIDENCE), battle, names, place names, DEX, GUIDE | ◐ | Not yet |
| Emerald Wally Version | the build in circulation | ◐ PARTLY: Emerald's tabs, no GUIDE (its trainers are its own) | ◐ | Not yet |
| Altered Emerald | 4.1E | ◐ PARTLY: read as Emerald by a guessed layout, no GUIDE | ◐ | Not yet |
| Delta Emerald | 1.1.5 | ◐ PARTLY: read as Emerald by a guessed layout, no GUIDE | ◐ | Not yet |
| Royal Sapphire | 1.7 | ◐ PARTLY: read as Sapphire by a guessed layout, no GUIDE | ◐ | Not yet |
| Mercury | DE Beta 28 | ◐ PARTLY: party, bag, battle without the foe's team, names from the cart, no DEX or GUIDE | ◐ | Not yet |
| Clover | 1.3.3 | ✅ FULL: party, bag, battle, DEX, GUIDE, place names | ✅ | Not yet |
| Phoenix Red | 2.0 | ◐ PARTLY: party, bag, battle, its own names, types (FAIRY) and place names from the cart; no DEX or GUIDE | ◐ | Not yet |
| Platinum Emerald | development preview (0.54.x) | ▶ PLAY ONLY: it changes every few days | ▶ | Not yet |
| Elysium | 2.5.0 Part A | ✅ FULL: party, bag, battle, place names, DEX, GUIDE | ◐ | Not yet |
| Elysium | 2.5.0 Part B | ◐ PARTLY: party, bag, battle, place names, no DEX or GUIDE | ◐ | Not yet |
| Crystal Advance Redux | 6-12-26 | ✅ FULL: party, bag, DEX, GUIDE, battle, place names | ✅ | Not yet |
| Crystal Advance Redux | 22-11-25 | ◐ PARTLY: party, bag, battle, place names, no DEX or GUIDE | ◐ | Not yet |
| Rhythm | 1.4.0, 1.6.0 | ◐ PARTLY: party, bag, battle, place names, no DEX or GUIDE | ◐ | Not yet |
| Rhythm | 1.7.0 | ✅ FULL: party, bag, battle, place names, DEX, GUIDE | ◐ | Not yet |
| Epsilon Emerald | 1.0.0, 1.0.3, 1.0.6 | ◐ PARTLY: party, bag, battle, place names; 1.0.6 also party icons, DEX and GUIDE (HERE, WHERE IS) | ◐ 1.0.6: bag, DEX, map and GUIDE seen; party and battle not checked | Not yet |

### DS hacks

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
| Flucient Platinum | 1.0.6 | ◐ PARTLY: read as Platinum, so its few original creatures may show under the wrong names | ◐ the same | Not yet |

### 3DS hacks (Windows and Linux)

| Game | Version | Windows | Android | Checked on desktop |
| --- | --- | --- | :-: | --- |
| X / Y Legacy | 1.0 (patched from your own X or Y) | ◐ PARTLY: PARTY, BAG | ❌ | Not yet |
| Rising Ruby / Sinking Sapphire | 2.1 (on Omega Ruby / Alpha Sapphire 1.4) | ◐ PARTLY: PARTY, BAG | ❌ | Not yet |
| Prismatic Moon | on Ultra Moon 1.2 | ◐ PARTLY: PARTY, BAG | ❌ | Not yet |

## RPG Maker fan games

PC fan games made with RPG Maker XP, VX or VX Ace (most on Pokemon Essentials) play from their own folders.

- **On Windows** they play full screen with the wings beside them (party, where you are, the battle), and `BAG`, `DEX`
  and `GUIDE` in the game menu. They have no `MAP` (their maps are the game's own pictures), so the best tag is
  `PARTLY`. See [PC fan games](manual/pc-fan-games.md).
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
| Infinite Fusion, Uranium, Xenoverse, Sage | RPG Maker | Should play, untested | Should play, untested | Not yet |

Another RPG Maker game with a `Game.ini` plays as well, untested. No companion data from a real playthrough of a fan
game exists yet, so treat the wings' tags as expected, not proven.

## Games that play without the companion

These run as `PLAY ONLY`: nothing reads them yet, so you get the emulator's features and no companion tabs. A GBA hack
close enough to FireRed or Emerald may still get some tabs by [best effort](manual/supported-games.md#best-effort-for-games-ropeaway-doesnt-know).

- **Spin-offs:** Pinball, Pinball: Ruby & Sapphire, Puzzle Challenge, Trading Card Game, Trading Card Game 2, TCG Neo,
  Ranger, Ranger: Shadows of Almia, Ranger: Guardian Signs, Conquest.
- **GBA hacks:** Run & Bun, Inclement Emerald, FireRed Omega, Dark Rising, Snakewood, Vega, Scorched Silver.
- **DS hacks:** Timeless Diamond, Mythic Silver, Platinum Kaizo.

Any other Game Boy, Game Boy Color, Game Boy Advance or DS game plays the same way.

## Switch games (Android only)

Ropeaway doesn't run Switch games itself. On Android, Home lists the ones your own
[Peanuts Native](https://github.com/igawa6/peanuts-native) app plays and hands them to it. The
[manual](manual/library.md#switch-games-in-peanuts-native) says what you need.

- **With a companion for the second screen:** Brilliant Diamond, Shining Pearl, Legends: Arceus, Legends: Z-A, Mystery
  Dungeon: Rescue Team DX, Sword, Shield.
- **Without one:** Scarlet, Violet, Let's Go, Pikachu!, Let's Go, Eevee!, New Pokemon Snap.

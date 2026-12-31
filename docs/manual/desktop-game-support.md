---
title: Desktop game support
summary: Game by game, what the Windows and Linux companion reads for each game on the site's games table, and what it still misses next to the Android app.
section: help
order: 93
keywords: [desktop, windows, linux, pc, games table, support, supported, which games, compatibility, parity, missing, gap, not yet, party, bag, battle, map, dex, pokedex, guide, nds, ds, black, white, heartgold, soulsilver, platinum, renegade platinum, origin heartgold, modern emerald, dragonsden]
---

Every game on the site's games table plays on the Windows and Linux version. This
page says how much of the companion each one gets there: the six tabs the games
table lists, game by game, next to what the Android app does with the same game.
Use it to check your game before you move it to a PC. [Desktop and Android
compared](android-parity.md) covers the rest of the program (settings, controls,
link play), and [Supported games](supported-games.md) explains how the companion
recognises a ROM.

The aim is for every game here to reach `FULL`, so a game marked `PARTLY` or
`PLAY ONLY` is still being worked on. The games the maintainer plays come first.

## How to read it

Each row is one row of the games table, with the versions it covers. The desktop
knows a game by the same thing the app does: its game code and revision for the
original Game Boy Advance carts, and its SHA-1 for Game Boy games and ROM hacks
(the first eight characters are shown). A dump that isn't one of these plays,
but the companion shows a notice instead of your party.

- **works**: the tab is there and does what it does on Android, in every version
  in the row.
- **partly**: the tab is there with less in it, or only some versions in the row
  get it. The gap column says which.
- **no**: the tab isn't there on the desktop.

`BATTLE` reads `partly` on the desktop wherever it reads `partly` on Android: the
battle panes work but haven't been checked in every kind of battle. A missing
foe team is listed as a gap even then.

## The count

Of the 72 rows:

- **69** get the companion at the same level as on Android, every tab
  included. (Only 2 of them read `works` in all six columns; the rest have a
  `partly` the Android app has too.)
- **3** get a companion that falls short of Android's somewhere.
- **None** is left with no companion.

By tab:

| Area | works | partly | no |
| --- | --- | --- | --- |
| `PARTY` | 72 | 0 | 0 |
| `BAG` | 72 | 0 | 0 |
| `BATTLE` | 6 | 66 | 0 |
| `MAP` | 71 | 1 | 0 |
| `DEX` | 70 | 1 | 1 |
| `GUIDE` | 37 | 28 | 7 |

## Game by game

| Game | Versions / builds | PARTY | BAG | BATTLE | MAP | DEX | GUIDE | Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Red / Blue (GB) | USA/Europe; SHA-1 ea9bcae6, d7037c83 | works | works | partly | works | works | works | None. Battle panes as on Android (not checked in every battle) |
| PureRed / PureBlue (GB) | 2.7.6; SHA-1 2e94d09c, d419fe24 | works | works | partly | works | works | no | None (no guide on Android either) |
| Yellow (GB) | USA/Europe; SHA-1 cc7d0326 | works | works | partly | works | works | works | None |
| Yellow (GB) | German, French, Italian, Spanish; SHA-1 42f3714e, 0aceec0e, 05bb8e99, 1dc24203 | works | works | partly | works | works | works | None |
| Yellow Legacy (GB) | 1.0.10; SHA-1 2ac87de4 | works | works | partly | works | works | works | None |
| Gold / Silver (GBC) | USA/Europe; SHA-1 d8b8a360, 49b163f7; German (Goldene / Silberne Edition): 9254195d, 8ecc58d6 | works | works | partly | works | works | works (USA/Europe; not the German copies) | None. The guide is on Android too |
| Crystal (GBC) | USA, USA/Europe rev 1, Australia; SHA-1 f4cd194b, f2f52230, a0fc810f; German (Kristall): accb5842 | works | works | partly | works | works | works | None |
| Crystal Legacy (GBC) | 1.3.1; SHA-1 74a6727e | works | works | partly | works | works | works | None |
| Crystal Clear (GBC) | 2.5.11 and 2.6.0, each with a Color Filter build (4 builds) | works | works | partly | works | works | no | None (no guide on Android either) |
| Prism (GBC) | 0.95 build 254 Hotfix 5; SHA-1 75207669 | works | works | partly | works | works | no | None (no guide on Android either) |
| Polished Crystal (GBC) | 3.2.0 to 3.2.3, normal and Faithful (16 builds) | works | works | partly | works | works | works | None |
| FireRed | USA/Europe: BPRE rev 0 (SHA-1 41cb23d8) and rev 1 (dd5945db) | works | works | partly | works | works | works | None |
| FireRed | Spanish, German, French, Italian rev 0 (BPRS, BPRD, BPRF, BPRI); Japanese rev 0 and 1 (BPRJ) | works | works | partly | works | works | partly | No guide for the Japanese cart; no foe team in battle in the German, French, Italian and Japanese carts |
| LeafGreen | USA/Europe: BPGE rev 0 (SHA-1 574fa542) and rev 1 (7862c67b) | works | works | partly | works | works | works | None |
| LeafGreen | Spanish, German, French, Italian rev 0 (BPGS, BPGD, BPGF, BPGI); Japanese rev 0 and 1 (BPGJ) | works | works | partly | works | works | partly | No guide for the Japanese cart; no foe team in battle in the German, French, Italian and Japanese carts |
| Emerald | USA/Europe: BPEE (SHA-1 f3ae0881, and the common collection dump) | works | works | works | works | works | works | None |
| Emerald | Spanish, German, French, Italian, Japanese (BPES, BPED, BPEF, BPEI, BPEJ) | works | works | works | works | works | partly | No guide for the Japanese cart |
| FireRed / Emerald, randomized | Universal Pokemon Randomizer ZX 4.6.1 on USA/Europe FireRed or Emerald, any seed | works | works | works | works | works | partly | None (the guide is partly on Android too) |
| Ruby | USA: AXVE rev 0, 1 and 2 | works | works | partly | works | works | works | None. The battle's POKéMON switch and the trainer card work here too |
| Ruby | Spanish, German, French, Italian, Japanese rev 0 and 1 (AXVS, AXVD, AXVF, AXVI, AXVJ) | works | works | partly | works | works | partly | No guide for the Japanese cart |
| Sapphire | USA: AXPE rev 0, 1 and 2 | works | works | partly | works | works | works | None. The battle's POKéMON switch and the trainer card work here too |
| Sapphire | Spanish, German, French, Italian, Japanese rev 0 and 1 (AXPS, AXPD, AXPF, AXPI, AXPJ) | works | works | partly | works | works | partly | No guide for the Japanese cart |
| Platinum (DS) | USA rev 0 and 1 and Europe rev 10 (CPUE; rev 1 SHA-1 0862ec35); French, German and Spanish rev 0 (CPUF, CPUD, CPUS) | works | works | works | works | works | works | None: the full companion, as on Android |
| HeartGold (DS) | USA (IPKE rev 0, SHA-1 4fcded0e); Europe and every other language | works | works | partly | works | works | works | Japanese and Korean carts: names don't show |
| SoulSilver (DS) | USA (IPGE rev 0, SHA-1 f8dc38ea); Europe and every other language | works | works | partly | works | works | works | Same as HeartGold |
| Black (DS) | USA/Europe (IRBO, SHA-1 26ad0b99) and every language | works | works | partly | works | works | works | Japanese and Korean carts: names don't show |
| White (DS) | USA/Europe (IRAO, SHA-1 bc696a0d) and every language | works | works | partly | works | works | works | Same as Black |
| Black 2 (DS) | USA/Europe (IREO, SHA-1 e51e6dfb) and every language | works | works | partly | works | works | works | Same as Black |
| White 2 (DS) | USA/Europe (IRDO, SHA-1 b5d7490b) and every language | works | works | partly | works | works | works | Same as Black |
| Sacred Gold / Storm Silver (DS) | 1.05 and Sacred Gold Classic (IPKE / IPGE rev 0) | works | works | partly | works | works | works | None. Names, types and moves come from the cart, and so does the guide: `HERE` (with its items), `NEXT BOSS`, `EVOLUTIONS` and `WHERE IS`, on Android too |
| Blaze Black 2 / Volt White 2 Redux (DS) | 1.4.1 and its Classic and EVless builds (IREO / IRDO rev 0) | works | works | partly | works | works | works | None. Names, types, moves and the type chart (with Fairy) come from the cart, and so does the guide: `HERE` by season (with its items), `NEXT BOSS`, `EVOLUTIONS` and `WHERE IS`, on Android too |
| Moon Black 2 (DS) | the build in circulation (IREO rev 0) | works | works | partly | works | works | works | None. Names, types, moves and evolutions come from the cart, and so does the guide: `HERE` by season (with its items), `NEXT BOSS`, `EVOLUTIONS` and `WHERE IS`, on Android too |
| Boundless Black 2 (DS) | 1.1.0 (IMWE rev 0); 1.0, 1.0.8, 1.0.9, 1.0.10 and the Definitive and Overworld Encounters editions are recognised too, but haven't been tried | works | works | works | works | works | works | Names, types, moves and the type chart (with Fairy) come from the cart. `DEX` lists the National Dex's 1,025, `MAP` is its own Town Map with Johto beside Unova, and the guide has `HERE` by season (with its items), `NEXT BOSS`, `EVOLUTIONS` and `WHERE IS`. `BATTLE`, the battle's buttons in `ONE SCREEN` and `EXPAND` read it as Black 2. A regional or other form shows its own picture, types and moves in `PARTY` and in battle; `HERE` names its types and `NEXT BOSS` gives them |
| Diamond / Pearl (DS) | USA rev 5 (ADAE, APAE) | works | works | works | works | works | works | None. `PARTY`, `BAG`, `DEX`, `BATTLE`, `GUIDE`, `MAP`, the trainer and the place, as on Android |
| Mystery Dungeon: Explorers of Sky (DS) | USA (C2SE rev 0) | works | works | no | no | works | no | Its own tabs: `TEAM`, `DUNGEON`, `ITEMS` and `JOBS` (see [Mystery Dungeon games](mystery-dungeon.md)); no faces yet |
| Mystery Dungeon: Explorers of Time / Darkness (DS) | USA and Europe (YFTE, YFYE, YFTP, YFYP rev 0) | works | works | no | no | works | no | `TEAM`, `DUNGEON` and `ITEMS`; `JOBS` stays empty, and no faces yet |
| HeartFelt Gold (DS) | hg-engine release (IPKE rev 0, its ARM9 0x111EF8 bytes) | works | works | works | works | works | partly | Its guide has `HERE`, `NEXT BOSS` and `EVOLUTIONS`, read from its cart (Android reads its party, bag, tables, `DEX` and guide); the hack is still being made, so a newer build may read wrongly |
| Origin HeartGold (DS) | 4.0.3 English 1.0.0 (IPKJ rev 0) | works | works | partly | works | works | works | None. Its guide has `HERE` (with its items), `NEXT BOSS`, `EVOLUTIONS` and `WHERE IS`, read from its cart, on Android too |
| Renegade Platinum (DS) | 1.2.0, 1.3.0 and 1.3.0 Classic (CPUE rev 1) | works | works | works | works | works | works | None. Its guide has `HERE` (with its items), `NEXT BOSS`, `EVOLUTIONS` and `WHERE IS`, read from its cart, on Android too |
| Unbound | 2.1.1.1; SHA-1 b4776b82 | works | works | partly | works | works | works | None |
| Unbound | 2.1.1.1 French, Italian (patch v7) and Spanish (v1.25, No ZA); SHA-1 0ce2a880, 8114e0f8, e7573638 | works | works | partly | works | works | works | None |
| Radical Red | 4.1; SHA-1 964f951a | works | works | partly | works | works | works | None |
| Gaia | 3.2; SHA-1 d5b1e779 | works | works | partly | works | works | works | None |
| Odyssey | 4.1.1; SHA-1 8745ddbd | works | works | partly | works | works | works | None |
| Heart and Soul | 2.0.6; SHA-1 79ee6df0 | works | works | partly | works | works | works | None |
| Amethyst | 1.3.0 (SHA-1 00e70c03), 1.4.1 (91291aad), 1.4.3 (411e9023) | works | works | partly | works | works | works | None |
| Celia's Stupid Romhack | 1.1.4; SHA-1 3cbd5a2e | works | works | partly | works | works | works | None |
| Orange Islands | Beta 5.7 and an older beta; SHA-1 8bac897d, d2e3800e | works | works | partly | works | works | works | None |
| Ultra Violet | 1.22; SHA-1 3b6c51d8 | works | works | partly | works | works | works | None |
| FireRed Rocket Edition | The one release; SHA-1 033d0537 | works | works | partly | works | works | works | None |
| Ash Gray | 4.5.3 (SHA-1 1ee1557d), Fork Bug Fix 1.0 (92ed8214) | works | works | partly | works | works | works | None |
| Ghost Grey | 1.0.1, 1.0.2, 1.0.4; SHA-1 20dfaea1, 74337272, 0dafc011 | works | works | partly | works | works | works | None |
| Let's Go | English, both versions, each with a Translation Only build (4 builds) | works | works | partly | works | works | works | None (its `DEX` was checked on one of the two versions; the other builds read the app's own tables for them) |
| Sword and Shield Ultimate Plus | 1.2.1.2 and its 3 patches (4 builds) | works | works | partly | works | works | works | None |
| GS Chronicles | 2.7.6; SHA-1 25f8840e | works | works | partly | works | works | works | None |
| Recharged Yellow | 1.8.0, 1.9.0, 1.9.4, 1.9.7 | works | works | partly | works | works | works | None |
| Anime Version | 3.0.1; SHA-1 1c8aafda | works | works | partly | none | works | none | No region map or guide yet: its Orange Islands and Johto are its own |
| Emerald Legacy | 1.1.4; SHA-1 cbd71af6 | works | works | partly | works | works | works | None |
| Lazarus | 2.0; SHA-1 7dcdc7e2 | works | works | partly | works | works | works | None |
| Emerald Seaglass | 3.0; SHA-1 b9f4d332 | works | works | partly | works | works | works | None |
| Too Many Types 2 | 1.5.2; SHA-1 3fa8e61e | works | works | partly | works | works | works | None |
| Glazed | 9.2.0; SHA-1 e10105d8 | works | works | partly | works | works | works | None |
| Emerald Imperium | 1.3.1; SHA-1 1d20091c | works | works | partly | works | works | works | None |
| Quetzal | English Alpha 9 v0; SHA-1 d0658315 | works | works | partly | works | works | partly | None |
| Quetzal | Spanish Alpha 9 v0; SHA-1 fe346b5b | works | works | partly | works | works | partly | None |
| Quetzal | Alpha 9 v1, English and Spanish; SHA-1 c108cec7, ff008b70 | works | works | partly | works | works | partly | None |
| Quetzal | Alpha 0.8.4, English and Spanish; SHA-1 6806c714, b6542c7d | works | works | partly | works | works | partly | None |
| Moemon Quetzal | Alpha 0.8.4 Hotfix, English and Spanish; SHA-1 f1035f61, ae5d88bb | works | works | partly | works | works | partly | None |
| Super Mariomon | 1.2.1, 1.2.2, 1.3, 1.5.1, 1.5.2 | works | works | partly | works | works | partly | None |
| Recharged Emerald | 2.2.5, 2.2.8, Rebalanced 2.2.8 | works | works | partly | works | works | partly | None |
| Modern Emerald | 3.6 (BPEE, 32 MB, SHA-1 ab3bc012) | works | works | partly | works | works | works | `GUIDE`'s `HERE` shows the original wild encounters, not the modern ones. Its types follow the settings you picked when you started your game |
| Elite Redux | 2.65.3b (SHA-1 5b38a681), 2.65.4.1b (2f3e17e5) | works | works | partly | works | works | partly | None |
| Team Rocket Dragonsden | 1.5; SHA-1 40780347 | works | works | partly | partly | works | works | None |
| Team Rocket Dragonsden | 2026 3.0.9 Spanish (BPEE, 32 MB, SHA-1 0d8bdaee) | works | works | partly | works | works | partly | None (read from the app's own data for this build; not yet run on a PC) |
| Wishes of Tomorrow | 1.2.6; SHA-1 60182b93, and 1.3.2; SHA-1 4a0eb6af | works | works | partly | works | works | partly | `GUIDE` has `HERE` (with items and people) and `WHERE IS`, but no `NEXT BOSS`: its story doesn't give out badges in a fixed order |
| Petalburg Dynasty | 1.12.2; SHA-1 648c88a4, and 1.14.2; SHA-1 0870a6d8 | works | works | partly | works | works | partly | `GUIDE` has `HERE` (with items and people) and `WHERE IS`, but no `NEXT BOSS`: its story doesn't give out badges in a fixed order |
| Dreamstone Mysteries | The one release; SHA-1 20e91aec | works | works | partly | works | works | works | None |
| Monomyth | 1.0 (SHA-1 ae1c4be9), 1.1 (eb660caf), 1.2 (742e62ff) | works | works | partly | works | works | works | None. Its `DEX` has `EVOLVE`, `AREA` and `MOVES`, and its guide reads its trainers' teams and wild tables |
| Emerald Rogue | 2.2.1 EX; SHA-1 7600af1f | works | works | works | works | works | no | None (no `GUIDE` on Android either) |
| SoulGold | 1.1.4, 1.2 (3 builds), 1.2.1 (2 builds) | works | works | partly | works | works | works | None (its `DEX` was checked on a 1.2.1 cart; the other builds read the app's own tables for them) |
| R.O.W.E. | 2.1.9.1 Experimental; SHA-1 81bd0f4b | works | works | partly | works | partly | partly | `GUIDE` has `HERE` (with items and people) and `WHERE IS`, but no `NEXT BOSS`: its gyms come in any order and pick their teams as you go |

## Only on the desktop for now

These games had a companion on Windows and Linux before the Android app in this
fork had one, so they aren't counted above. The Android app now recognises every
GBA hack below too, reading the names from your game where the row says so. A build that follows another gets
what that one gets. The other hacks have no `GUIDE` yet, and a `DEX` only where
their row says so; the Game Boy carts say which tabs they get.

| Game | Versions / builds | What the companion reads |
| --- | --- | --- |
| Generation 3 Evolved | 1.0.17, 1.0.22, 1.0.26, 1.1.3, 1.1.7 | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names; on 1.1.3 and 1.1.7 also `DEX`, `GUIDE` (no next boss page) and one-press picks |
| Heart and Soul Legends | M9.16, M9.17f | `PARTY`, `BAG`, place names; M9.17f also `DEX` and `GUIDE` (`HERE`, `WHERE IS`, no next boss page) |
| Ceruleum | 1.1.1, both builds | `PARTY`, `BAG`, `DEX` and `GUIDE` (`HERE`, `WHERE IS`, `NEXT BOSS`) on the more common build, `BATTLE` with the foe's team, place names, `DEX`, `GUIDE` (`HERE`, `WHERE IS`, `NEXT BOSS`) |
| RecordKeepers | 1.2.1 | `PARTY`, `BAG`, place names |
| Oops All Eevees! | 1.3.2 | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names |
| Aesthetic Red | 1.1 Final | `PARTY`, `BAG`, `BATTLE` with the foe's team, `DEX`, `GUIDE` (`HERE` with items and people, `NEXT BOSS`, `WHERE IS`), place names (tables read from the ROM by `gen_cfru_tables.py`) |
| Emerald, MWisBest's RTC + RNG fix | 1.0 | Everything Emerald gets: it's read as Emerald |
| Amethyst | 1.4.3 as its download serves it now | Everything the other 1.4.3 build gets |
| Quetzal | Alpha 9 v1, German v0.17 | Everything the English v1 gets, its names in English |
| SoulGold | 1.2 German Alpha 1 | Everything 1.2 gets, its names in English |
| Team Rocket Dragonsden | 2026 3.1 (Spanish) | Everything 3.0.9 gets |
| Heart and Soul | German patch | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names, its names read from the game |
| Petalburg Dynasty | 1.11.1 | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names, its names read from the game |
| Crestfall | 2.0.0, 2.1.0 | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names, its names read from the game; 2.1.0 adds `DEX` and `GUIDE` |
| Super Emerald | expansion 1.18 build | `PARTY`, `BAG`, `DEX`, `GUIDE` (`HERE`, `WHERE IS` and `NEXT BOSS`), `BATTLE` with the foe's team, place names, its names read from the game |
| Liquid Crystal | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE`, `MAP` (its Kanto and Johto), `BATTLE` with the foe's team, place names |
| Saiph | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team, place names |
| Saiph 2 | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE` (no next boss page), `BATTLE` with the foe's team, place names |
| Sors | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE` (no next boss page), `BATTLE` with the foe's team, place names |
| Adventure Red Chapter | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team, place names |
| Team Rocket: Jessie & James | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team, place names |
| RiverTeal | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE` (`HERE` and `WHERE IS`), the trainer card, `BATTLE` with the foe's team, place names |
| Emerald Extended Cut | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team, place names |
| Tourmaline | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team and one-press picks, place names, PC boxes |
| Mu Magma | the build in circulation | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team and one-press picks, place names, PC boxes |
| Ruby Destiny | the build in circulation | `PARTY`, `BAG`, `DEX`, `BATTLE` with the foe's team, place names, `GUIDE` (`HERE`, `WHERE IS`) |
| Light Platinum | the build in circulation | `PARTY`, `BAG`, `BATTLE` with the foe's team, its own names, `DEX` with `EVOLVE`, `MOVES` and `AREA`, `GUIDE` (`HERE`, `WHERE IS`, `NEXT BOSS`) |
| Dreams | 1.5.3 | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team, place names |
| Crown | Beta 1 v9 | `PARTY`, `BAG`, `DEX`, `GUIDE`, `BATTLE` with the foe's team, place names |
| Phoenix Red | 2.0 | `PARTY`, `BAG`, `BATTLE` with the foe's team, its own names and types, place names; no `DEX` or `GUIDE` |
| Investigations: Turnabout at Sea | the build in circulation | `PARTY`, `BAG` (its evidence with the key items), `BATTLE` with the foe's team, place names |
| Emerald Wally Version | the build in circulation | `PARTY`, `DEX`, `MAP`, `BAG`, `BATTLE` as Emerald has them, no `GUIDE` |
| Spirits of the Storm | expansion 1.13.1 build | `PARTY`, `BAG`, `DEX`, `GUIDE` (`HERE` and `WHERE IS`), `BATTLE` with the foe's team, place names, its names read from the game |
| Mercury | DE Beta 28 | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names, its names read from the game |
| Clover | 1.3.3 | `PARTY`, `BAG`, `BATTLE` with the foe's team, `DEX`, `GUIDE`, place names |
| Elysium | 2.5.0 Part A and Part B | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names, `DEX` and `GUIDE` (`HERE`, `WHERE IS`, `NEXT BOSS`) on Part A |
| Crystal Advance Redux | 22-11-25, 6-12-26 | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names; the 6-12-26 build adds `DEX` and `GUIDE` |
| Rhythm | 1.4.0, 1.6.0, 1.7.0 | `PARTY`, `BAG`, `BATTLE` with the foe's team, place names; on 1.7.0 also `DEX` and `GUIDE` |
| Epsilon Emerald | 1.0.0, 1.0.3, 1.0.6 | `PARTY`, `BAG` (its own packed bag, TMs included), `BATTLE` with the foe's team, place names; 1.0.6 also party icons, `DEX` and `GUIDE` (`HERE`, `WHERE IS`) |
| Blaze Black / Volt White (DS) | Drayano's releases (Black or White's header, rev 0, the title padded with spaces) | `PARTY`, `BAG`, `BATTLE`, `MAP`, `DEX` with the cart's own types and moves; Blaze Black's `GUIDE` is read from the cart, and Volt White has none yet |
| Red / Blue (GB) | German, French, Italian, Spanish (8 carts) | `PARTY`, `BAG`, `BATTLE`, `MAP`, the `GUIDE`, `DEX` progress (no Pokédex pages), each cart's own names |
| Gold / Silver (GBC) | French, Italian, Spanish (6 carts) | `PARTY`, `BAG`, `BATTLE`, `MAP`, `DEX` progress (no Pokédex pages), each cart's own names |
| Crystal (GBC) | French, Italian, Spanish | `PARTY`, `BAG`, `BATTLE`, `MAP`, the `GUIDE`, `DEX` progress (no Pokédex pages), each cart's own names |
| Red / Yellow Gen II Graphics (GB) | Red 2.0, Yellow 1.1 | Red's or Yellow's companion, the `GUIDE` included, without the cart's own look or Pokédex pages |
| Brown (GB) | 6.1.2, 6.0.1 | `PARTY`, `BAG`, `BATTLE`, its own creatures, moves, items and types |
| Green, translated (GB) | LandaR's 1.0 | `PARTY`, `BAG`, `DEX` progress |

## PC fan games

PC fan games made with RPG Maker play on Windows only, from their own folders
([PC fan games](pc-fan-games.md)). They aren't on the site's games table and
aren't counted above. Their tags:

| Game | Tag | Wings |
| --- | --- | --- |
| Reborn, Tectonic, Fire Ash, Eon Guardians | `PARTLY` | Party, place, battle; `BAG`, `DEX`, `GUIDE` in the game menu |
| Awakening, Bushido, Desolation, Empire | `PARTLY` | Party, place, battle; `BAG`, `DEX`, `GUIDE` in the game menu |
| Insurgence | `PARTLY` | The same (on another game's newer player) |
| Indigo, Opalo, Realidea, Africanvs, Reminiscencia | `PARTLY` | The same; start in English |
| Rejuvenation, Floral Tempest, Itinerant | `PARTLY` | Party, place, battle; `BAG`, `DEX`, `GUIDE` in the game menu |

Fan games have no `MAP` (their maps are the game's own pictures), so they stay
`PARTLY`.
| Phoenix Rising | `PLAY ONLY` | None |

## What the gaps come from

- **The DS games.** Platinum (USA) has the whole companion, `BATTLE` and
  `GUIDE` included. HeartGold and SoulSilver (USA) have it too, and so do
  Black, White, Black 2 and White 2 (USA / Europe). Renegade Platinum reads
  its own types, moves, type chart and `GUIDE` from its cart. Origin HeartGold has
  `PARTY`, `BAG`, `MAP`, `DEX` and `BATTLE` from its own cart and its own
  battle engine, and a `GUIDE` read from its cart, as the app has.
  The other languages get the same companion, on each cart's own
  addresses. Sacred Gold, Storm Silver and the two Black 2 / White 2 Redux
  builds read their own names, types, moves and `GUIDE` from the cart. Boundless
  Black 2 does too, with its own `DEX` of 1,025 and its own Town Map. Diamond and Pearl (USA) show `PARTY`, `BAG`, `DEX`, `BATTLE`,
  your trainer's facts and where you are, with the battle strip and the Full screen battle cards in their battles,
  a `GUIDE` of their own and their own Town Map on `MAP`. The Mystery
  Dungeon Explorers games get their own tabs instead (your team, the floor,
  your bag and jobs); Explorers of Time and Darkness don't show jobs yet. On a Japanese or Korean cart, names you gave (yours and your
  creatures') don't show yet: the companion's font has no letters for them.
- **A missing `DEX` tab.** Heart and Soul, Wishes of Tomorrow, Dreamstone
  Mysteries, Lazarus, Monomyth, Petalburg Dynasty, Let's Go, Emerald Seaglass, Too Many Types 2, Emerald Imperium, SoulGold and Emerald Rogue now have their `DEX` on the desktop, read from
  each game's own data. The other games built the same way get it too once the
  desktop sees that data in the game.
- **No foe team in battle.** In the German, French, Italian and Japanese FireRed
  and LeafGreen carts, the battle panes show your side and the Pokémon you face,
  but not the rest of the foe's team.
- **No guide for the Japanese carts** of FireRed, LeafGreen, Ruby, Sapphire and
  Emerald.

If a gap here matters to you, ask for it on the fork's issues page and name the
game and version.

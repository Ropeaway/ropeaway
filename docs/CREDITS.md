# Credits: who wrote which part

**Based on PokeDaisy by Lidor Itzhari - https://pokedaisy.com**

This desktop program is a fork of [PokeDaisy](https://pokedaisy.com) (source:
[gitlab.com/pokedaisy/pokedaisy](https://gitlab.com/pokedaisy/pokedaisy)). It is free software under the GNU GPL v3
with the additional term in [NOTICE](../NOTICE). This page says, part by part, whose work each piece of the Windows
and Linux program is. A part listed under Lidor's work stays there while any of his code for it ships here; a part
this fork writes again from scratch moves to the fork's list.

## From PokeDaisy, by Lidor Itzhari and PokeDaisy's contributors

PokeDaisy's commits also come from Keegan Whitacre, Thwonp, KewaiiGamer and Sleqa.

- **The companion engine**: reading the party, bag, battles and the map from a running game, game and hack
  detection, the guide, the Pokedex and the map logic, the Game Boy companion (`3ds/core`).
- **Game support data**: every game's and ROM hack's configuration, text tables and guides, and the generators that
  build them (`gamedata/`, `scripts/`, the `*_gen` files in `3ds/core`).
- **The companion's screens**: party, bag, battle, map, Pokedex, guide and settings (`3ds/core/pd_ui_*`). This fork
  reworked the battle, map and settings screens.
- **DS companion views** (`linux/dsperate`, `linux/libretro-ds`).
- **Field features**: the HUD, the quick menu, FLY, wild encounters off, field items and Polished Crystal's field
  support (`linux/hud.c`, `quick_menu.c`, `fly.c`, `wild.c`, `field_items.c`, `gb_field.c`, `polished_*`).
- **The menus' translations**: the French, German, Italian, Spanish and Portuguese text of the app's menus
  (`3ds/tools/tr_app.txt`, from PokeDaisy 1.7.0's `companion/i18n`) and the lookup that uses them (`3ds/core/pd_tr.c`),
  with the translators' work in them.
- **The first desktop host**: `linux/main.c` began as PokeDaisy's SDL host (about 2,200 lines); this fork has since
  written most of it.

### Written by this fork, after PokeDaisy's Android features

These are this fork's C versions of features PokeDaisy's Android app has. Each was written from PokeDaisy's Kotlin
code, so each counts as Lidor's design and work too:

- CHEATS, SHINY HUNT, the NUZLOCKE tracker, the HOME tab, SPOILERS, WILD PIN, INSTANT TEXT and REUSABLE TMS, LEVEL UP
  ALL, FF MUSIC, the wide camera and day and night tints.
- The save editor's save formats (`linux/save_edit.c`, `linux/dsperate/save_edit_ds.cpp`) and the RetroAchievements
  memory maps (`linux/ra.c`).
- Names read from the cart (`3ds/core/pd_rom_text.c`): PokeDaisy 1.7.0's MappedExpansionText and MercuryRomText,
  with its tables' addresses for Crestfall, Petalburg Dynasty 1.11.1, the German Heart and Soul and Mercury.
- DS RESOLUTION (the setting, its choices and how it treats the 1x picture), from PokeDaisy's pk_nds_gl; the
  desktop draws it with melonDS's own OpenGL renderer.
- Mystery Dungeon: Red Rescue Team's companion (`3ds/core/pd_pmd.c`, `pd_ui_pmd.c`), from PokeDaisy 1.7.0's
  PmdReader, PmdArt and PMD tabs; its names (`pd_pmd_gen.c`) come from PokeDaisy's tables, which pret's pmd-red
  decompilation gives.
- Clover, Elysium, Crystal Advance Redux and Rhythm on the desktop: their configs (`gamedata/gen3/hacks/`) and name tables
  (`CloverGen.kt`, `ElysiumGen.kt`, `CrystalAdvanceReduxGen.kt`, the `*Rhythm*.kt` files) are PokeDaisy 1.7.0's.
- Epsilon Emerald on the desktop: its config, name tables (`EpsilonEmeraldGen.kt`) and packed-bag reader
  (`read_packed_bag`, a C port of `readPackedBag`) are PokeDaisy 1.7.0's.
- The European Red, Blue, Gold, Silver and Crystal carts, Red / Yellow Gen II Graphics, Brown and the translated Green
  on the desktop (`3ds/core/pd_gb.c`): their RAM, art addresses and name tables (the `Gen2Text*` and `*Brown` files)
  are PokeDaisy 1.7.0's Gen1Reader / Gen2Reader / Gen1Art / Gen2Art, ported to C.
- From PokeDaisy's 1.7.1 betas: game folders opened three levels down (its desktop game list), DS games started in
  the console's language through melonDS's firmware (`pk_nds_firmware_language`, here `linux/dsperate/ds_language.h`),
  and the save editor's empty bag slots written the game's way (`Gen3SaveData.kt`).

## Written by this fork (kinetic-hq/pokedaisy)

- The Windows and Linux program around the companion: the game list, box art and SteamGridDB, collections, search
  and rename, settings, hotkeys and button remapping, shortcuts, ZIP and 7z games, BPS patching.
- PC fan games: RPG Maker XP and VX games through mkxp-z, with the companion beside them and controller support.
- Screens and looks: shaders and xBRZ, bezels, backdrops, wing looks, screen fitting and layouts, DS layouts, touch
  pieces, the layout picker, DOCKED mode. `ONE SCREEN`'s battle strip and side-by-side spread follow the one-screen
  view of [FullDex](https://github.com/mamesj/fulldex) by mamesj (GPL-3.0); the idea only, none of its code.
- The save editor's presets, legality check and stat tools.
- The updater, the release pipeline and the Windows packaging.
- 3DS games on the desktop (Azahar), once merged.

## Emulators and libraries

mGBA, melonDS, DSperate, Azahar, rcheevos, xBRZ, zlib and the fonts are their own authors' work, under their own
licenses. [NOTICE](../NOTICE) lists each one, and the download carries their license texts in its `licenses`
folder.

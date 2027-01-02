# Credits

Ropeaway is built from good work all over the community, with a lot of its own on top. This page is the one list of
every project it takes code, data or ideas from: it gives credit to each one's makers for what they made, part by part.
A part credited to someone else stays there while any of their code for it ships here; a part Ropeaway writes again
from scratch moves to Ropeaway's own list. Whenever something new comes over from another project, it gets a line here
in the same change. [NOTICE](../NOTICE) holds every copyright line and license.

## Credit to Lidor Itzhari and PokeDaisy's contributors

Credit to Lidor Itzhari for [PokeDaisy](https://pokedaisy.com) (source:
[gitlab.com/pokedaisy/pokedaisy](https://gitlab.com/pokedaisy/pokedaisy)), which Ropeaway started from as a fork, and to
PokeDaisy's other contributors, Keegan Whitacre, Thwonp, KewaiiGamer and Sleqa among them, for:

- **The companion engine**: reading the party, bag, battles and the map from a running game, game and hack
  detection, the guide, the Pokedex and the map logic, the Game Boy companion (`3ds/core`).
- **Game support data**: every game's and ROM hack's configuration, text tables and guides, and the generators that
  build them (`gamedata/`, `scripts/`, the `*_gen` files in `3ds/core`).
- **The companion's screens**: party, bag, battle, map, Pokedex, guide and settings (`3ds/core/pd_ui_*`). Ropeaway
  reworked the battle, map and settings screens.
- **DS companion views** (`linux/dsperate`, `linux/libretro-ds`).
- **Field features**: the HUD, the quick menu, FLY, wild encounters off, field items and Polished Crystal's field
  support (`linux/hud.c`, `quick_menu.c`, `fly.c`, `wild.c`, `field_items.c`, `gb_field.c`, `polished_*`).
- **The menus' translations**: the French, German, Italian, Spanish and Portuguese text of the app's menus
  (`3ds/tools/tr_app.txt`, from PokeDaisy 1.7.0's `companion/i18n`) and the lookup that uses them (`3ds/core/pd_tr.c`),
  with the translators' work in them.
- **HEAL**: the whole party's heal comes from PokeDaisy 1.7.3 (GPL-3.0), adapted to both apps: the Game Boy Advance
  script and the checks of each game's own heal (`linux/field_items.c`), the Game Boy and DS party heals
  (`linux/gb_field.c`, `linux/dsperate/companion.cpp`, `PartyHeal.kt`) and the heart icon.
- **Saying why a setting is greyed out**: PokeDaisy's Android settings put a line under `PLAYER LOOK` and `FOLLOWER`
  saying what they need. Ropeaway gives every `N/A` setting such a line, on Android and the desktop
  (`NaReasons.kt`, `3ds/core/pd_ui_settings.c`), and the game card's `WORKS` row builds on its `COMPANION` support
  tag (`linux/game_works.c`, `GameWorks.kt`).
- **The first desktop host**: `linux/main.c` began as PokeDaisy's SDL host (about 2,200 lines); Ropeaway has since
  written most of it.
- **The idea of reporting a bug from the app**: PokeDaisy's "Report a problem" link
  ([pokedaisy.com/feedback](https://pokedaisy.com/feedback/#bug)) and its bug form. `REPORT A BUG` on both apps
  (`linux/bug_report.c`, `BugReport.kt`) is Ropeaway's own code, built on its `SETUP DOCTOR`.
- **MISSIONS on Android**: `Missions.kt`, `RomMissionText.kt`, `ThumbEval.kt`, `MissionsScreen.kt`, the mission tables in `gamedata/gen3/records/missions*.toml` and their translations come from PokeDaisy 1.7.2 (GPL-3.0), adapted to this app.
- **HOME on Android**: `HomeTab.kt` (cards, shortcuts and their defaults), `HomeLayout.kt` (the layout engine), the HOME TAB settings rows and their translations come from PokeDaisy 1.7.2 (GPL-3.0), adapted to this app; the HOME screen itself is this app's own.
- **Game Boy language carts on Android**: the German, French, Italian and Spanish Red / Blue and the French, Italian and Spanish Gold / Silver / Crystal configs, dex tables, art, music, field engines and text tables come from PokeDaisy 1.7.2 (GPL-3.0), adapted to this app.
- **SHINY ODDS down to 1 IN 1** (both apps and PC fan games), **the libretro core's companion taking no press the frame it
  opens**, and **melonDS's fault handler leaving a fault alone while no DS is running** (`melonds-pokedaisy.patch`'s
  ARMJIT_Memory.cpp hunks) come from PokeDaisy 1.7.2 (GPL-3.0), adapted to this app.
- **SHINY HUNT on Android**: `ShinyHunts.kt`, `HuntLog.kt`, `ShinyHunt.kt`, `HuntScreen.kt`, the HUD's hunt count, the HUNT tab's icon and their translations come from PokeDaisy 1.7.2 (GPL-3.0), adapted to this app.
- **LEVEL UP ALL on Android**: `LevelUpAll.kt`, `LevelUpAllFlow.kt`, their test and their translations come from
  the PokeDaisy 1.7.2 beta's (`shared/.../LevelUpAll.kt`, `shared-ui/.../LevelUpAllFlow.kt`), fitted to this app's settings and
  achievements.

PokeDaisy's license asks everyone who passes its code on to keep its attribution, word for word, in NOTICE, the README
and the program's credits (GNU GPL v3 section 7(b), set out in [NOTICE](../NOTICE)):

> Based on PokeDaisy by Lidor Itzhari - https://pokedaisy.com

### PokeDaisy 1.7's Android features brought to Ropeaway's Android app

Ropeaway's Android app began from PokeDaisy before 1.7. These come from PokeDaisy 1.7.0's own Kotlin
(`shared/`, `shared-ui/`), with their translations:

- The steady game speed on 120 Hz screens (`RefreshRateFilter`, `vsyncLock` and `RefreshAverage`'s quick restart in
  `EmulatorEngine.kt`, with their tests), from PokeDaisy 1.7.3.
- WILD PIN (`WildPin.kt`, `WildPins.kt`, `WildPinUi.kt`, the slots `GuideRom.kt` reads, its GUIDE and HUD buttons).
- QUICK HATCH (`QuickHatch.kt`, its summary button and setting).
- Ability texts read from the cart (`PokedexSource.abilityDescription` and its table finder, and the desktop's
  `pd_ability_text`, a port of it), from PokeDaisy 1.7.2-beta's `Pokedex.kt` (Lidor Itzhari's first reader and
  defiant91's by-id version with the expansion and header tables). Ropeaway shows the texts on the page rather than in
  PokeDaisy's pop-up.
- SPOILERS (`Spoilers.kt`: what counts as seen, the hidden Pokédex page and the GUIDE's hidden entries).
- Sacred Gold / Storm Silver on Android (`SacredGold.kt`, `NdsArt.readSacredGold`), from PokeDaisy 1.7.1's.
- HeartFelt Gold on Android (`HeartfeltGold.kt`, `GEN4_HEARTFELT_GOLD`, `NdsArt.readHeartfelt`), from PokeDaisy 1.7.1's.
- Diamond / Pearl on Android (`GEN4_DIAMOND_US`, `Gen4TablesDiamond.kt`, their icons in `NdsArt`), from PokeDaisy
  1.7.1's.
- Boundless Black 2 on Android (`Gen5Hack.kt`'s build check, `GEN5_BLACK2_BOUNDLESS`), from PokeDaisy 1.7.1's
  BoundlessBlack2.kt.
- Boundless Black 2's DEX, Town Map and later builds on the desktop (`companion.cpp`'s ds_boundless_builds and
  read_boundless, `map_art.cpp`'s ds_read_boundless and boundless_town_map, `dex_view.cpp`'s evolution methods), from
  PokeDaisy 1.7.1's BoundlessBlack2.kt (its build table, the dex block, the flag banks, the species tables),
  NdsArt.kt's boundlessFiles, boundlessTownMap and townMapWide, Gen5Reader.kt's Gen5ExtraDex and Gen4Dex.kt's
  boundlessEvoReqs.
- Boundless Black 2's DEX, Town Map, GUIDE and later builds on Android (`Gen5Hack.kt`'s `BOUNDLESS_BUILDS` and species
  tables, `gen5BoundlessConfig`, `Gen5ExtraDex` and `Gen5FlagBank`, `NdsArt`'s `boundlessFiles`, `boundlessTownMap`
  and `townMapWide`, `RegionMapModel`'s `boundlessTownMap`, `Gen4Dex.boundlessEvoReqs`), from PokeDaisy 1.7.1's
  BoundlessBlack2.kt (its build table, the dex block, the flag banks, the species and item icon tables), NdsArt.kt
  (boundlessFiles, boundlessTownMap, townMapWide, gen5TmMoves), Gen5Reader.kt (Gen5ExtraDex, Gen5FlagBank, the
  per-build configs), RegionMapModel.kt (boundlessTownMap) and Gen4Dex.kt (boundlessEvoReqs).
- Boundless Black 2's forms on both apps (`map_art.cpp`'s boundless_forms, `Gen5Hack.kt`'s `Form` and
  boundlessFormPictures, `NdsArt`'s boundlessForms, the battle's form byte), from PokeDaisy 1.7.2's boundless.cpp
  (read_forms), BoundlessBlack2.kt (Form, formPictures), NdsArt.kt (boundlessForms) and Gen5Reader.kt; the wild lists' and
  bosses' forms are this project's own.
- The Redux builds on Android (`Gen5Hack.kt`'s Redux check, `NdsArt.readGen5Hack`), from PokeDaisy 1.7.1's Black2Redux.kt
  and readRedux / hackTables.
- 3DS games on Android through Azahar: the n3ds module's front end (`n3ds/src/main/cpp/pk_n3ds_jni.cpp`, its
  `CMakeLists.txt`), `N3dsAndroidUtils.kt`, the native calls in `N3dsNative.kt`, the game screen and input of
  `N3dsSession.kt` and the Azahar patch's Android and Vulkan fixes (`third_party/patches/azahar-pokedaisy.patch`), from
  PokeDaisy 1.7.1's n3ds module and `app/.../n3ds/`, brought up to its 1.7.3 (the front end, `exports.map`, the whole
  Azahar patch, the volume's cube root and `N3dsBindTest.kt`). Ropeaway's own: `N3dsActivity.kt` (the game's screen and menu),
  the save handed to Azahar from beside the game and taken back (`N3dsSaves.kt`) and the library's 3DS games.
- Azahar RF as a second 3DS core (the n3dsrf module, `third_party/patches/azahar-rf-pokedaisy.patch`, `N3dsCore.kt`,
  the two cores' binding in `N3dsNative.kt`), from PokeDaisy 1.7.3. The core itself is
  [rfandango's Azahar RF](https://github.com/rfandango/azahar-rf) (GPL 3.0). Ropeaway's own: it comes in the APK, a state
  for each core, and the way back to Azahar when it can't start.
- What a 3DS game's screens show (`N3dsScene.kt`: the module names, addresses and rules), from PokeDaisy 1.7.3's
  `Gen6Reader.kt` and `N3dsSession.kt`. The bottom screen's swap that uses it is Ropeaway's own.
- The 3DS layouts on Android (`N3dsScreenLayout.kt`, `N3dsLayoutPicker.kt`), ported from the desktop's
  `linux/n3ds/n3ds_layout.h`, Ropeaway's own; the wings' party and trainer (`N3dsGen6.kt`, `N3dsIconTables.kt`), ported
  from the desktop's `linux/n3ds/gen6.cpp` and `gen6_icons.h`, which port PokeDaisy 1.7's Android `Gen6Reader.kt`,
  `Gen6Text.kt` and `N3dsLayout.kt`.

### Written for Ropeaway, after PokeDaisy's Android features

These are Ropeaway's C versions of features PokeDaisy's Android app has. Each was written from PokeDaisy's Kotlin
code, so each counts as Lidor's design and work too:

- CHEATS (its REMOVE ALL from PokeDaisy 1.7.2), SHINY HUNT, the NUZLOCKE tracker, the HOME tab, SPOILERS, WILD PIN, INSTANT TEXT and REUSABLE TMS, LEVEL UP
  ALL, FF MUSIC, the wide camera and day and night tints.
- The save editor's save formats (`linux/save_edit.c`, `linux/dsperate/save_edit_ds.cpp`) and the RetroAchievements
  memory maps (`linux/ra.c`).
- Names read from the cart (`3ds/core/pd_rom_text.c`, and its Android port `RomText.kt`): PokeDaisy 1.7.0's MappedExpansionText and MercuryRomText,
  with its tables' addresses for Crestfall, Petalburg Dynasty 1.11.1, the German Heart and Soul and Mercury.
- DS RESOLUTION (the setting, its choices and how it treats the 1x picture), from PokeDaisy's pk_nds_gl; the
  desktop draws it with melonDS's own OpenGL renderer.
- Mystery Dungeon: Red Rescue Team's companion (`3ds/core/pd_pmd.c`, `pd_ui_pmd.c`), from PokeDaisy 1.7.0's
  PmdReader, PmdArt and PMD tabs; its names (`pd_pmd_gen.c`) come from PokeDaisy's tables, which pret's pmd-red
  decompilation gives.
- Mystery Dungeon on Android (`PmdReader.kt`, `PmdArt.kt`, `PmdScreens.kt` and the `Pmd*Gen.kt` name tables): from
  PokeDaisy 1.7.1's own Kotlin, moved from okio to java.io.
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
- Keeping repacked copies of original games out of the library's romhacks (`GameTitles.repackTitle` on Android,
  `game_is_original`'s revisions on the desktop): PokeDaisy 1.7's idea that a repack is not a hack, written our own way.
- SHELF LOOK's `CARTRIDGES` (`linux/home_screen.c` `cart`, Android `HomeScreen.kt` `Cart`): the idea of showing a game
  as a drawn cartridge is PokeDaisy's (its launcher's cart for a game with no art and its tools' cartridge icons). The
  shapes, the plank and the shelf around them are drawn new for Ropeaway, with no console maker's marks.
- UNCAUGHT ALERT (`3ds/core/pd_uncaught.c`, Android's `UncaughtAlert.kt`): the idea is PokeDaisy 1.7.2's (a line on
  the game screen when a wild Pokemon the Pokedex hasn't caught shows up); the code is Ropeaway's own, built on the
  companion's caught marks that the HUD's `WILD` badge already used. The `caught here` line it adds to the HUD's `WILD`
  list follows Android's `GUIDE` > `HERE` line and the "caught here" count of
  [FullDex](https://github.com/mamesj/fulldex)'s DexNav by mamesj; the idea only, none of FullDex's code.

## Ropeaway's own work

- The Windows and Linux program around the companion: the game list, box art and SteamGridDB, collections, search
  and rename, settings, hotkeys and button remapping, shortcuts, ZIP and 7z games, BPS patching.
- PC fan games: RPG Maker XP and VX games through mkxp-z, with the companion beside them and controller support.
- Screens and looks: shaders and xBRZ, bezels, backdrops, wing looks, screen fitting and layouts, DS layouts, touch
  pieces, the layout picker, DOCKED mode. `ONE SCREEN`'s side-by-side spread follows the one-screen
  view of [FullDex](https://github.com/mamesj/fulldex) by mamesj (GPL-3.0); the idea only, none of its code. Its DS
  battle buttons and the Black / White X menu panel (`linux/dsperate/ds_band.h`) are ported from FullDex
  (`frontend/main.cpp`, `gen5strip.h`, `bw1.h`): the layout, the button cuts and how each is widened. Where the
  opening's touch buttons and the name keyboard stand (`linux/dsperate/ds_start.h`) follows FullDex's intro scenes
  (`frontend/main.cpp`). The
  `BATTLE` tab's damage ranges in DS games and on Android (`3ds/core/pd_battle_calc.c`, `DamageCalc.kt`) follow
  FullDex's damage ranges for Platinum and Black / White: the idea only, the math written from the games' own
  formulas. Ultra
  Sun and Ultra Moon's `ONE SCREEN` battle buttons (`linux/n3ds/n3ds_usum.h`) are ported from FullDex's Ultra Sun /
  Ultra Moon add-on (`tools/pc/usum-addon/usumfix.c`): its screen reader, button outlines and layout. Their
  `ONE SCREEN` X menu (`linux/n3ds/n3ds_usum_xmenu.h`) is ported from the same add-on's X menu: its background test,
  the options cut out of the menu's background with their labels white on a dark edge, the L and R keys with the other
  page's news, back and SAVE. The Android app's copy of both (`N3dsUsum.kt`, `N3dsUsumView.kt`) is the same port. Sun and
  Moon use the same reader and layout, with outlines and colours measured here. The redrawn buttons of
  `BATTLE BUTTON LOOK` (`linux/n3ds/n3ds_usum_look.h`, `N3dsUsumLook.kt`: plates, icons and letters) are drawn here.
  X / Y and Omega Ruby / Alpha Sapphire's `ONE SCREEN` X menu column and their pages beside the game
  (`linux/n3ds/n3ds_strip.h`, `N3dsStrip.kt`) follow FullDex's "Menus: Laid out" view for those games; the idea only,
  written here (FullDex's X / Y and ORAS layout code isn't published). Their command buttons cut along their own
  edges follow the same idea as FullDex's Ultra Sun / Ultra Moon pieces; the background-flood cut is written here.
- The NUZLOCKE tab's `LEVEL CAP` (the next boss's top level, and the team's Pokemon past it) follows the level cap
  idea in [FullDex](https://github.com/mamesj/fulldex) by mamesj (GPL-3.0); the idea only, written here, none of its
  code (`3ds/core/pd_ui_nuzlocke.c`, `NuzlockeScreen.kt`).
- `REPEL STEPS`' question when the count runs out (`linux/repel_ask.h`, `RepelAsk.kt`) follows FullDex's own prompt to
  use another one, by [FullDex](https://github.com/mamesj/fulldex) by mamesj (GPL-3.0); the idea only, none of its code.
- `PLAYER: FULLDEX` (`linux/fulldex.c`) starts the player's own [FullDex](https://github.com/mamesj/fulldex) by mamesj
  (GPL-3.0-or-later) as an outside player. Its lists of the games it plays and their save names, and its 3DS dump check,
  are rewritten from FullDex's `frontend/launcher.h`, `regional_profiles.h` and `n3ds.h`. `RESUME GAMES` for 3DS games
  (a game's exact moment kept as you leave it and offered back at its next start, `linux/n3ds/n3ds_frontend.cpp`)
  follows FullDex's player, which picks a 3DS game up where it was left; the idea only, none of its code. Android's `PLAY IN FULLDEX` (`FullDexPlayer.kt`) uses the same lists. Nothing of FullDex is bundled.
- `PLAYER: NATIVE 3DS` (`linux/native3ds.c`) builds and runs [Zakuro](https://github.com/fearkov/zakuro) and
  [3dsrecomp](https://github.com/fearkov/3dsrecomp) by fearkov (MIT), from their pinned submodules, as outside
  programs beside the host. FullDex's 3DS player is a build of the same approach (Pocket Native, a Zakuro fork).
  The bridge (`linux/native3ds/bridge/`, `linux/native3ds_bridge.c`) links Zakuro's console crates (`zakuro-core`,
  `zakuro-common` and what they need) into a library of ours with a C API, so the host runs the built game in its own
  window, with the 3DS layouts and the companion; its frame loop, input and screen reads follow Zakuro's own frontend
  (`crates/zakuro/src/lib.rs`).
  The Android app (`app/.../native3ds/`, an APK built with `-Ppokedaisy.native3ds=true`) loads the same bridge,
  built for arm64 with the NDK's clang, and runs a game 3dsrecomp built on a PC for the phone.
- Ruby and Sapphire's TRAINER CARD (`gamedata/gen3/records/ruby.toml`, `TrainerCardArt.kt`'s `RUBY`, `pd_card.c`'s
  `ruby_render`): its save offsets, layout and text engine follow pret's pokeruby decompilation (`src/trainer_card.c`,
  `src/text.c`, `src/menu.c`); the art itself is found in the player's own cart.
- The save editor's presets, legality check and stat tools.
- The updater, the release pipeline and the Windows packaging.
- 3DS games on the desktop (through Azahar, below).
- The name, the rope-and-cap logo and the new look.

## Credit to the emulators, libraries and data Ropeaway uses

Each is its own authors' work, under its own license. [NOTICE](../NOTICE) gives every copyright line and license,
and the download carries the license texts in its `licenses` folder.

- **Credit to Jeffrey Pfau and the mGBA contributors** for [mGBA](https://github.com/mgba-emu/mgba) (MPL 2.0): the Game
  Boy, Game Boy Color and GBA emulator, its rewind code (`pk_rewind.c`) and its LCD, scanline and GBA colour shaders.
- **Credit to the melonDS team** for [melonDS](https://github.com/melonDS-emu/melonDS) (GPL 3.0): the Nintendo DS
  emulator and its OpenGL renderer for DS RESOLUTION.
- **Credit to Leon Styhre and the ES-DE contributors** for [ES-DE](https://gitlab.com/es-de/emulationstation-de) (MIT):
  the Game Boy, Game Boy Color, GBA, DS and Switch system entries copied into `docs/es-de/custom_systems/es_systems.xml`.
- **Credit to the Citra and Azahar Emulator Projects** for [Azahar](https://github.com/azahar-emu/azahar) (GPL 2.0 or
  later): the Nintendo 3DS emulator, with the libraries its tree bundles.
- **Credit to Noxwell and DSperate's contributors** for [DSperate](https://github.com/beebono/DSperate) (GPL 3.0 or
  later), the Linux DS experiment, and **to Thwonp** for [dsperate-lr](https://github.com/thwonp/dsperate-lr), the
  NXRedux collection's DS core.
- **Credit to igawa6, moceure and the Peanuts Native contributors** for
  [Peanuts Native](https://github.com/igawa6/peanuts-native) (GPL 3.0 or later): Android Switch games are handed to the
  player's own copy of it (`SwitchGames.kt`, through its launcher entry in its `FRONTENDS.md`); nothing of it is
  bundled. Its list of games and the updates they need come from its README.
  The optional Switch add-on is a light fork of it, kept in a repository of its own.
- **Credit to RetroAchievements.org** for [rcheevos](https://github.com/RetroAchievements/rcheevos) (MIT): achievements.
- **Credit to Ronny Chan and the librashader contributors** for
  [librashader](https://github.com/SnowflakePowered/librashader) (MPL 2.0 or GPL 3.0): RetroArch shader presets.
- **Credit to Zenju** for xBRZ (GPL 3.0, through DOSBox-X's copy), and **to libretro's glsl-shaders authors**: xBR by
  Hyllian, ScaleFX by Sp00kyFox, the gba-color, nds-color, sp101-color and vba-color looks by hunterk, Pokefan531 and
  crashGG, LCD PAPER after jdgleaver's simpletex_lcd and Greg Hogan's zfast_lcd.
- **Credit to Sam Lantinga and the SDL contributors** for [SDL2](https://www.libsdl.org) (zlib): windows, sound and
  controllers.
- **Credit to BookerRues9** for [mkxp-z-android-reworked](https://github.com/BookerRues9/mkxp-z-android-reworked) (GPL
  3.0), after thehatkid's [mkxp-z-android](https://github.com/thehatkid/mkxp-z-android): the Android app's FAN GAMES player
  (`fangame/`: SDL's activity, the player, touch buttons, controller map, fan-game library, file manager), with
  [mkxp-z](https://github.com/mkxp-z/mkxp-z) (GPL 2.0 or later) and the libraries it's built with: Ruby, SDL2 and
  SDL_image, SDL_ttf, SDL_sound, OpenAL Soft, OpenSSL, PhysicsFS, pixman, Ogg, Vorbis, Theora, uchardet and libiconv
  (each under its own license, listed in the app's LICENSES).
- **Credit to urioTV** for [Susanoo](https://github.com/urioTV/susanoo) (GPL 3.0 or later), a Rust port of mkxp-z: FAN GAMES'
  second player on Android, its engine as its releases ship it for other apps (with mkxp-z's Ruby and the GeneralUser
  GS SoundFont by S. Christian Collins), its `EngineBridge.kt` unchanged, and our host screen after its reference one,
  reading its companion snapshot of Essentials games.
- **Credit to Jean-loup Gailly and Mark Adler** for zlib, **to Gilles Vollant** for minizip and **to Igor Pavlov** for the
  LZMA SDK's 7z reader: games kept in a .zip or .7z. The LZMA SDK's LZMA2 decoder
  also unpacks xdelta patches that xdelta3 compressed with LZMA on the desktop, and **XZ for Java** (0BSD) does it on
  Android.
- **Credit to Joshua MacDonald** for [xdelta3](https://github.com/jmacd/xdelta) (Apache 2.0): PATCH A ROM's DJW decoder
  (`linux/vcdiff_secondary.c`, `VcdiffSecondary.kt`) is adapted from its `xdelta3-djw.h`, and its LZMA-packed
  sections are read as `xdelta3-lzma.h` writes them.
- **Credit to Sean Barrett** for stb_image and stb_truetype (MIT or public domain): box art, MY LOOK pictures and fonts.
- **Credit to the fonts' designers**: Pixel Operator (Jayvee Enaguas), Atkinson Hyperlegible (Braille Institute), PixelMplus10 (itouhiro),
  Galmuri9 (Lee Minseo) and Silkscreen (Jason Kottke); Fredoka, Outfit and Pixelify Sans (their project authors, SIL
  OFL 1.1) for the new looks' HOME screen. PixelMplus10 and Galmuri9 also draw the desktop's Japanese and Korean menus
  (rasterized into `3ds/core/pd_font_gen.c` by `3ds/tools/gen_font.py`).
- **Credit to Bernstein, van Gastel, Janssen, Lange, Schwabe and Smetsers** for [TweetNaCl](https://tweetnacl.cr.yp.to)
  (public domain): the layout of the desktop's Ed25519 check (`3ds/core/pd_ed25519.c`), and **RFC 8032**'s reference code
  for the Android app's (`Ed25519.kt`), which DATA PACKS' signatures go through; and the X25519 of the desktop's
  LINK PLAY > ONLINE (`linux/coop_crypto.c`), which follows its `crypto_scalarmult`. The rest of that link (Noise IK,
  the relay's messages, room codes and the joiner checks) is a C port of the Android app's own co-op link.
- **Credit to PokeAPI's contributors** for [PokeAPI](https://pokeapi.co) (BSD 3-Clause): the National Dex species list.
- **Credit to the game decompilations' makers**, [pret](https://github.com/pret) (pokered, pokeyellow, pokegold, pokecrystal,
  pokeruby, pokeemerald, pokefirered, pokediamond, pokeplatinum, pokeheartgold, pmd-red), pokeemerald-expansion, Rangi42's
  polishedcrystal, Vortyne's pureRGB and cRz-Shadows' Legacy hacks: how the games store their text, pictures and
  data, which the readers follow.
- **Credit to the ROM hacks' own authors**, whose games the companion follows: each hack's support follows its own
  documentation and builds (the game list and [the manual](manual/supported-games.md) name each one).
- **Credit to Kaphotics and PKHeX's contributors** for [PKHeX](https://github.com/kwsch/PKHeX) (GPLv3), whose published
  map of the 3DS games' saves (the block table, where the bag, money, party, PC and battle teams sit, the pockets' sizes
  and Sun's packed bag slots) the 3DS save editor follows (`linux/n3ds/save_edit_3ds.cpp`), checked on players' own
  saves; and for its MemeCrypto, which the Sun / Moon signature (`linux/n3ds/memecrypto.cpp`) is rewritten from, with
  the save key PKHeX publishes. Credit to pk3DS (Kaphotics, GPLv3) for which text file holds the abilities' names, and
  for its shiny rate editor's byte pattern for the 3DS games' personality loop and its count load, which SHINY ODDS
  looks for in the running game and sets (`linux/n3ds/n3ds_shiny.h`).
- **Credit to Universal Pokemon Randomizer ZX** ([Ajarmar and contributors](https://github.com/Ajarmar/universal-pokemon-randomizer-zx),
  GPLv3) for where the DS and 3DS games keep their level-up, egg, TM and move tutor tables, and to PKHeX for the 3DS
  games' tutor and machine lists: EDIT SAVE's `MOVES` page reads the player's own game by them
  (`linux/learn_tables.cpp`).
- **Credit to other emulators for their save formats**: IMPORT SAVES reads RetroArch's RZIP saves (GPLv3, format only), NO$GBA's
  backup header, the Action Replay `.duc` header and DeSmuME's save footer (GPLv2, format only) by their published
  layouts; no code is taken from them.
- **Works with, not bundled**: [mkxp-z](https://github.com/mkxp-z/mkxp-z) runs the RPG Maker fan games you own,
  [SteamGridDB](https://www.steamgriddb.com) gives box art with your own key, and Steam, Playnite, LaunchBox and the
  Xbox app start games through their own launchers.

Ropeaway is not affiliated with or endorsed by Nintendo, The Pokémon Company, Game Freak or Creatures. Pokémon and
its names are their trademarks. Ropeaway plays only games you own and ships no game files.

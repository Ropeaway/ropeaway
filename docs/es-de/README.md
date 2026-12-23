# Launch Ropeaway from ES-DE

[ES-DE](https://es-de.org) can open a game straight in Ropeaway, with no library screen in between. Leaving the game
(hold BACK, or the exit hotkey) takes you back to ES-DE. ES-DE can also be your home screen and list your Android
games, so it can be the one place you start everything from.

## 1. Copy the two files

Copy both files from [`custom_systems/`](custom_systems/) into the `ES-DE/custom_systems/` folder on your device
(ES-DE made it when you set it up, next to `ES-DE/gamelists/`):

- [`es_find_rules.xml`](custom_systems/es_find_rules.xml) tells ES-DE where Ropeaway is (`com.ropeaway.app`), and
  Peanuts Native for Switch games.
- [`es_systems.xml`](custom_systems/es_systems.xml) adds **Ropeaway (Standalone)** to Game Boy, Game Boy Color, GBA
  and DS, as the first player, and **Peanuts Native (Standalone)** to Switch.

If you already have your own files there, copy only the `<emulator>` and `<system>` blocks you need into them.

Restart ES-DE. Ropeaway is now the player for those systems. Every player ES-DE already offered is still there.

## 2. Pick a different player for one game

Open a game's menu in ES-DE (hold SELECT, or the button your theme shows), choose **Edit this game's metadata**,
then **Alternative emulator**. Pick FullDex, melonDS or anything else for that game alone. To pick for a whole
system, use ES-DE's **Other settings > Alternative emulators**.

## What Ropeaway does with the ROM

A ROM it can read is played where it is (a `.zip` or `.7z` too). Anything else is copied into Ropeaway's games
folder once and reused. Saves are found by the ROM's file name in your save folders, as usual. 3DS games aren't
taken from ES-DE yet: leave them on Azahar.

## Notes

- The `<system>` blocks are copies of ES-DE's own (ES-DE is MIT licensed) with Ropeaway added. When a new ES-DE adds
  an emulator, delete that system from your `es_systems.xml` to get ES-DE's own list back.
- Hack names: ES-DE names games from their file names and its scraper, which knows few hacks. Give your files the
  hack's name (`Pokemon - Radical Red.gba`) or use `EXPORT TO ES-DE` in Ropeaway (Home > `TOOLS`), which fills them in for you.

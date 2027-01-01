---
title: Install and first setup
summary: Download the app, install it, go through the six setup steps and keep it up to date.
section: start
order: 2
keywords: [download, apk, sideload, 32-bit, armv7, older tablet, setup, first time, onboarding, permission, storage, update, upgrade, new version, unknown sources, wizard]
---

Ropeaway isn't on the Play Store. You install it from its GitHub page as an APK file, and the app then keeps itself up to date. The whole thing takes a few minutes.

## Download and install the APK

1. On the device, open the [latest release](https://github.com/otherwurld/ropeaway/releases) in a browser.
2. Under **Assets**, tap `Ropeaway-<version>.apk` to download it. The same file works on every device running a 64-bit Android, which is nearly every phone and tablet made since about 2017. A device running a 32-bit Android can't install it.
3. Open the downloaded file (from the browser's download notice, or your file manager's Downloads folder).
4. If Android says it isn't allowed to install apps from this source, tap through to its settings, allow it for your browser or file manager, and go back. Then tap **Install**.
5. Open Ropeaway.

> [!NOTE]
> Ropeaway comes with no games. You'll need your own ROMs, dumped from cartridges you own.

## First-time setup

The first time you open Ropeaway with an empty library, it walks you through five short steps, drawn in the look you pick in the first one. Each page has its title at the top, a line under it saying which step it is (`Step 2 of 5.`) and what it's for, and its choices in a card. Every step is optional. The button at the bottom right says `Skip` until you've chosen something, then `Next`, and `Done` on the last step. `Back` at the bottom left goes to the previous step.

Everything you pick here can be changed later in Settings, so don't overthink it.

### Step 1: pick a look

How Ropeaway looks outside a game, the same choice as on Windows: `Sticker` (cream, sage and ink), `Handheld` (a purple shell round a green screen) or `Night trail` (dim and warm, for the dark). Tap one and the page changes to it at once; the rest of setup wears it. The library then opens on `HOME` ([Your game library](library.md#home)). `THEME` in Settings changes it later.

![Setup's first step: PICK A LOOK, with rows for Sticker, Handheld and Night trail](shots/setup-look.png "Step 1: pick a look")

### Step 2: your ROMs folders

If you keep your games in folders (say `ROMs/gba` and `ROMs/nds`), point Ropeaway at them here. Tap `CHOOSE FOLDER` and pick a folder, then `ADD FOLDER` for each other one. Ropeaway looks through them (`LOOKING FOR GAMES…`), then lists what it found under `FOUND 3 GAMES` or similar. `REMOVE` beside a folder takes it off again.

Pick just the folders your games are in rather than one big folder of everything: there's less to look through, so it's quicker.

Games in these folders are played right where they are: nothing is copied. Every time you come back to the library, the folders are checked again for new games, so adding a game later is a matter of dropping it into one.

Skip this step if you'd rather add games one at a time with the `+` button in the library. [Your game library](library.md) explains both ways.

![Setup's second step: YOUR ROMS FOLDERS, with a tip to pick just the folders with your games and a CHOOSE FOLDER button](shots/setup-roms.png "Step 2: link your ROMs folders")

### Step 3: game saves

This decides where your save files go. Your choices:

- `BESIDE THE GAME` (the default): each save goes next to its ROM with the same name (`Pokemon Emerald.gba`, `Pokemon Emerald.sav`), so GBA saves end up in your GBA folder and DS saves in your DS folder. Every device that plays the same synced ROMs folder shares the same saves.
- `KEEP THEM IN ROPEAWAY`: saves go in the app's own folder.
- **A folder that already has saves in it.** Ropeaway lists any folder it finds with `.sav` or `.srm` files, with how many saves are in each: your ROMs folders (and a `saves` folder inside each), and RetroArch's save folders (such as `RetroArch/saves/mGBA` or `RetroArch/saves/gpSP`) on the device and an SD card.
- `CHOOSE ANOTHER FOLDER…` to pick any other folder.

If you already play these games in another emulator, pick its save folder and carry on with the same saves. A game finds its save by the ROM's file name, so `Pokemon Emerald.gba` uses `Pokemon Emerald.sav` (or `.srm`). [Saves, backups and save states](saves.md) has more on sharing saves.

![Setup's third step: GAME SAVES, with BESIDE THE GAME, KEEP THEM IN ROPEAWAY and a RetroArch save folder offered with its number of saves](shots/setup-saves.png "Step 3: pick where saves go")

### Step 4: game buttons

This page shows which of your device's buttons presses each GBA button. Check A and B first: some devices print them the other way round from what you'd expect. If anything's off, tap that GBA button's row and press the button you want for it, right there on the page. `CANCEL`, or `BACK`, leaves it as it was.

![Setup's fourth step: GAME BUTTONS, listing each GBA button with the device key bound to it](shots/setup-buttons.png "Step 4: check your buttons")

![The same step with GBA B waiting for a button: PRESS A BUTTON… on its row and CANCEL under it](shots/setup-buttons-capture.png "Tap a row and press the button you want")

### Step 5: cover art

The library looks much better with box art. Covers come from two free services, and each needs a key you get from your own free account. Each one has its own card, saying what it's for and whether its key is saved:

- **RetroAchievements**: real box art for the original games. Tap `Get a free key`, copy your **Web API key** from the page that opens (Settings, then Authentication), come back and tap `Paste` (or paste it into the `RetroAchievements key` box).
- **SteamGridDB**: art for ROM hacks and games RetroAchievements has none for. Tap `Get a free key`, make an API key (Preferences, then API), copy it and `Paste` it the same way.

Keys show as dots; `Show` lets you check one. A card says `Saved` once its key is stored, `Not saved` while a new one waits, and `Check key` when what you pasted doesn't look like a key. One key is enough. Tap `Save keys` and Ropeaway fetches covers for your games; `Next` saves a key you typed too, so it's never lost. Skip it now and add a key any time in Settings > `COVER ART`.

Box art you keep yourself in a `boxart` folder beside your games (the picture named the same as the game file, as on Windows) is used too, ahead of any cover found online.

![Setup's last step, Cover art: a card for RetroAchievements and one for SteamGridDB, each with its key box, Paste, Show and Get a free key](shots/setup-covers.png "Step 5: add cover art keys")

### Run setup again

Open Settings (`SETTINGS` in the library, down the left or along the bottom) and tap `RUN SETUP` at the bottom, in the `APP` group. Setup opens over the library; `BACK` on the first step takes you back to Settings.

## All files access

When you pick a folder (a ROMs folder, a saves folder, a game's own save folder), Android 11 and newer first ask you to allow Ropeaway **All files access**. The app needs it to open games and saves by their path, wherever they are on the device, so it can play games from your folder without copying them and write saves where another emulator will see them.

Android opens its own page for it: turn it on and come back. Setup picks up where you left off.

If you don't allow it, Ropeaway still works: import games with `+` and keep saves in its own folder.

> [!NOTE]
> Only folders on the device's own storage and SD card work. Cloud folders from a file picker (Google Drive and the like) can't be linked.

## After setup

A couple of one-time windows may show up in the library over the next few opens:

- `NEW: EXPAND` offers to turn on EXPAND, which draws the map past the game's edges so the whole top screen is the game. `TURN ON` or `NOT NOW`; it's in Settings > `ASPECT` either way. See [Screen, aspect and shaders](screen.md).
- `CRASH REPORTS?` asks, once, whether the app may send a report when it crashes. It's off unless you say yes, and you can change it any time in Settings > `CRASH REPORTS`.

Then pick a game and play. [Your game library](library.md) is the next page.

## Updates

Ropeaway checks for a new version every time you open it, even before you finish setup, and again every half hour or so while it stays open or when you come back to it. When there is one, it shows `UPDATE AVAILABLE` with what's new on Android: the same short lines `WHAT'S NEW` shows after the update, and what plays on your device. Windows and Linux notes are on the other release:

- `UPDATE` downloads the new APK and opens Android's installer. Tap **Update** there. If Android asks to allow installs from Ropeaway, allow it once and go back. Android always asks you to tap **Update** itself: no app can install without that tap.
- `RELEASE PAGE` opens the release on GitHub.
- `LATER` puts it off until the next check.

To check right away, open Settings and tap `VERSION`.

Updating keeps everything: your library, saves, states and settings.

The first time you open the library after an update, `WHAT'S NEW` shows the main changes in that version, once. `RELEASE PAGE` opens the full notes on GitHub and `OK` closes it.

![The UPDATE AVAILABLE window in the library, with release notes and LATER, RELEASE PAGE and UPDATE buttons](shots/library-update.png "An update offer")

To check right now, open Settings and tap `VERSION` (in the `APP` group). It shows the version you have, and tapping it looks for a newer one.

> [!TIP]
> If an update keeps downloading but never installs, check that Ropeaway is allowed to install apps (Android's settings, **Apps**, Ropeaway, **Install unknown apps**). [Troubleshooting](troubleshooting.md) has more.

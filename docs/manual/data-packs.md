---
title: Data packs
summary: New ROM hacks start working without an app update, from a small signed file of game data the app downloads.
section: help
order: 9.5
keywords: [data packs, game info, data pack, game data, new hack, unknown rom, not supported, update, signed, signature, offline, download]
---

Most new hacks don't need new code to work with the companion. They only need the app to know which ROM they are and where the game keeps your party in memory. `DATA PACKS` sends that game data to the app as a small file, so a hack can start working the day its data is added, without waiting for the next version of Ropeaway.

It works the same on Android, Windows and Linux.

## What it does

When you open a game the app doesn't know, it looks it up in the data pack by the ROM's fingerprint (its SHA-1). If the pack has it, the companion reads the game with the pack's data instead of saying `NOT SUPPORTED`. The game's name comes from the pack too.

Anything the app already knows always wins. A data pack only fills gaps; it never changes how a supported game is read.

A pack can also bring game info: the region, who made it and the few sentences Home's card shows about a game. That way a new hack gets its card filled in, and a wrong fact gets fixed, without waiting for an update. These words are the one thing a pack may change for a game the app already knows.

When a game moves into the app itself, its entry in the pack stops being used. Some entries say which version of Ropeaway they need, and an older version skips them.

## When a new pack arrives

The app checks for a newer pack in the background when it starts, at most every six hours. A new pack is used from the next time you start Ropeaway, so a game you're playing never changes under you. On Windows and Linux a message says `NEW GAME DATA DOWNLOADED: USED FROM THE NEXT START`.

`SETTINGS` > `APP` > `DATA PACKS` shows `ON` and how many games the pack in use adds, for example `ON, 2 GAMES`.

## Is it safe?

Each pack is signed. The app checks the signature against a key built into it, and drops any pack that doesn't match, has been changed, or is older than the one it already has. A pack is only data (names, numbers and fingerprints), never code, and it never holds a ROM or any part of one.

Downloading it sends nothing about you or your games: it's the same as opening a web page. Without a connection, the app keeps using the last pack it checked, or none at all.

## Turning it off

Open `SETTINGS` > `APP` and set `DATA PACKS` to `OFF`. From the next start, the app reads only what it has built in, and downloads nothing.

## Where it's kept

The pack is `pack.txt`, with its signature in `pack.sig`, in the `datapacks` folder inside your data folder on Windows and Linux, or inside the app's own files on Android. Deleting the folder is safe: the app downloads the pack again.

## Asking for a hack

If a hack you play says `NOT SUPPORTED`, ask for it on the [Discord](troubleshooting.md#how-do-i-report-a-bug-or-ask-for-a-game). A hack that only needs data can then arrive in a data pack, usually long before the next app version.

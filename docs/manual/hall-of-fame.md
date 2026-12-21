---
title: Hall of Fame
summary: The FAME tab keeps every game you've played in one place, with how far you got and the moment you became champion.
section: player
order: 6.6
keywords: [hall of fame, fame, champion, completion, percent, progress, badges, bosses, caught, play time, every game, all games, screenshot, picture, trophy]
---

The `FAME` tab is your Hall of Fame across every game you play on Windows, Linux and Android. Each game gets a record that keeps itself up to date while you play: its badges, the bosses you've beaten, how many Pokémon you've caught, your play time and how much of the game you've done.

When a save becomes champion, the app notices, says so, and takes a picture of the screen at that moment. The picture and the team you won with stay on that game's record. On Android the record keeps the day and the team, but no picture yet.

## Opening the FAME tab

`FAME` lives under `MORE`, left of the gear. You can also put it on the tab bar: open `SETTINGS` > `TAB BAR` and set `FAME` to `SHOWN`.

It opens on the game you're playing. Below that record, `EVERY GAME` lists all the games you've played, the most recent first, each with a bar for how much is done. Click or tap a game to see its record. The tab shows up once a game has a record.

## What a record shows

- **The picture**: the screen the moment you became champion. Until then the space says a picture will be taken.
- **`CHAMPION`** and the day it happened, or `ON THE WAY` before that.
- **`BADGES`**, **`BOSSES`** (the bosses in the game's `GUIDE`), **`CAUGHT`** (of the Pokédex your game holds) and **`PLAY TIME`**, for the games that keep each one.
- **`DONE`**: how much of the game you've done, as a percent.
- **The team**: your party as it is now, or the team you became champion with.

## How DONE is worked out

`DONE` adds up three parts: becoming champion counts for 30, the bosses beaten for 40 (the badges stand in where a game has no boss list) and the Pokédex for 30. A part your game doesn't keep is left out, and the others make up the whole.

## Where it's kept

Each game's record is a small text file in the `fame` folder inside your data folder (on Android, inside the app's own storage), named after the game file's checksum. The champion's picture is saved there too, at your screen's size, as `<checksum>-champion.png`.

If you start a new save in a game that was already champion, the record starts over with the new save once it has no badges and no bosses beaten.

> [!NOTE]
> Records start the first time you play a game with this version. A save that was already champion before then shows `CHAMPION` without a picture.

---
title: Journey
summary: The JOURNEY tab writes your save's story as you play, a line for each badge, boss, catch, shiny and fallen partner.
section: player
order: 6.7
keywords: [journey, timeline, log, history, diary, story, badges, bosses, catches, caught, first shiny, shiny, nuzlocke deaths, fallen, fainted, memorial, champion]
---

The `JOURNEY` tab is a timeline of your save that writes itself while you play on Windows, Linux and Android. Each time something happens, a line goes on it with the play time it happened at:

- **Badges**, counted as you earn them (`First badge`, `Second badge` and so on), with the place you were.
- **Bosses** from the game's `GUIDE` that aren't gym leaders, such as your rival.
- **Catches**: each Pokémon that's new to your Pokédex, and where you caught it.
- **Shinies**: a shiny that joins your party. The first one says so.
- **Fallen partners**: on a run with the [NUZLOCKE](nuzlocke.md) tracker on, each Pokémon that faints for good, with its level and where.
- **Becoming champion**, which also goes in your [Hall of Fame](hall-of-fame.md).

## Opening it

`JOURNEY` lives under `MORE`, left of the gear. You can also put it on the tab bar: open `SETTINGS` > `TAB BAR` and set `JOURNEY` to `SHOWN`.

The newest line is at the top. The chips along the top keep one kind: `BADGES` (with becoming champion), `BOSSES`, `CATCHES`, `SHINIES` or `FALLEN`. `ALL` shows everything again. A chip only shows once there's a line of its kind.

## How it starts

The first time you play a game with this version, the journey notes where your save already is and writes `Journey log started`. What you'd done before then isn't added as lines, so an old save doesn't fill up with catches all at once.

If you load a different save in the same game (one with fewer badges, say), the journey writes `Another save` and carries on from there.

## Where it's kept

Each game's journey is a text file in the `journey` folder inside your data folder (on Android, inside the app's own storage), named after the game file's checksum. It keeps the most recent 400 lines; when it's full, the oldest catches make room first.

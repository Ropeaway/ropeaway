---
title: Weekly challenges
summary: The WEEKLY tab brings a few small goals each week, checked against your own save as you play.
section: player
order: 6.8
keywords: [weekly challenges, challenges, weekly, goals, challenge, start, try again, badges, catches, bosses, shinies, level cap, small party, play time]
---

Each week the `WEEKLY` tab has a few small goals to play for on Windows, Linux and Android, such as earning a badge with three partners at most, or catching five kinds you haven't caught before. Your own save is what counts: the companion checks it as you play, the same way the [JOURNEY](journey.md) tab notices badges, bosses, catches and shinies.

## Taking one on

`WEEKLY` lives under `MORE`, left of the gear. Each challenge shows its rules, then a `START` button. Pick `START` when you're ready: only what happens from then on counts, so a save that's already far along starts at zero like everyone else.

A goal can be:

- **Badges**: earn this many.
- **New catches**: catch this many kinds that are new to your Pokédex.
- **Bosses**: beat this many of the game's `GUIDE` bosses.
- **Shinies**: get this many shinies into your party.

Some add a limit, and breaking it ends the challenge early:

- `NO PARTNER ABOVE LV` a level: none of your party may go past it.
- `PARTY OF` a number `AT MOST`: no more partners than that in your party. A catch that joins the party counts.
- `WITHIN` some `HOURS OF PLAY`: the save's own play time from `START`. In a game that doesn't show play time, there's no clock.

The bar fills as you go. When it's full the challenge says `DONE`, and a message tells you. One that ended early says why, in red, with `TRY AGAIN` to start it over from where you are now.

Each game keeps its own progress, so you can take the same challenge on in two games. A new week brings new challenges on Monday (midnight UTC), and last week's progress is set aside.

## Where they come from

The week's challenges are one small text file that the app downloads in the background when it starts, at most every six hours. Nothing about you or your save is sent: it's the same as opening a web page. Without a connection, you get the week it last downloaded, and the tab says `NO CHALLENGES YET` if it never has. Windows, Linux and Android download the same file, so the week's challenges match.

To switch it off, open `SETTINGS` > `APP` and set `WEEKLY CHALLENGES` to `OFF`. The tab goes away and nothing is downloaded.

## Where it's kept

The downloaded file is `weekly.txt` in the `challenges` folder inside your data folder (on Android, inside the app's own storage). Each game's progress is a text file beside it, named after the game file's checksum.

---
title: Save editor and save trades
summary: Rearrange a game's PC, change its bag and moves, or trade Pokémon between two of your games' saves, straight in the save files.
section: player
order: 8
keywords: [save editor, edit save, editor, pc boxes, boxes, trade saves, trade, trading, transfer, move pokemon between games, bag, money, coins, held item, moves, save file]
---

Ropeaway can open a game's save file while the game is closed: you can tidy its PC, change what it holds, or move Pokémon between two of your games, the way a trade would. It works with FireRed, LeafGreen, Emerald, Ruby and Sapphire saves (and ROM hacks that kept their save layout), in English and the other Western languages.

## Save editor

Tap `TOOLS` in the library, then `SAVE EDITOR`, and pick a game. Or open a game's menu in the library (long-press it) and pick `SAVE EDITOR` there. You see the game's boxes and your party, read from its save.

- Tap a Pokémon to see it. `MOVE` puts it in another slot, in any box.
- Tap its held item or a move to change it. You can only pick what the game itself allows: items the bag can hold, and moves that Pokémon could learn.
- `BAG` shows the bag, your money and your coins, which you can change the same way. Key items and HMs stay as the game gave them.
- `SAVE` writes your changes. `UNDO ALL` drops them.

## 3DS games

The save editor opens 3DS games' saves too: X, Y, Omega Ruby, Alpha Sapphire, Sun, Moon, Ultra Sun and Ultra Moon, and hacks that kept their save. The game file has to be a decrypted cart, as for playing it, because the names come from it, in your save's language.

Pick `SAVE EDITOR` in the game's menu in the library, or `EDIT SAVE` on its card.

- `MONEY` changes your money.
- `BAG` shows each pocket. Tap an item to change how many you have, or `REMOVE` to take it out. Key items, HMs and the Z pocket stay as they are, and a 3DS save can't be given an item it doesn't have yet.
- `PARTY` and `PC BOXES` list your Pokémon. Tap one to change its level, nature, ability, held item (one your bag holds), moves, IVs, EVs and whether it's shiny, then `KEEP THESE CHANGES`. Eggs, and a Pokémon on a battle team you locked in the game, stay as they are.
- `HEAL THE PARTY` restores its HP and PP.
- `SAVE CHANGES` writes the save, backed up first. Sun, Moon, Ultra Sun and Ultra Moon check their save's signature, so the editor signs it again the way the game does.

Close the game from its menu before you edit: while the game still holds its save, the editor says so and waits. Trades between saves are for the GBA games only.

## Trade between saves

Tap `TOOLS` in the library, then `TRADE SAVES`, and pick the game to trade from and then the one to trade with. `BACK` on the second pick lets you choose the first game again, and `BACK` from the trade takes you back to `TOOLS`. (In a game's `SAVE EDITOR`, `TRADE` starts a trade from that game, and `BACK` returns to its boxes.) The two games' boxes are side by side: pick a slot on each side, a Pokémon for a Pokémon, or one for an empty slot. `SAVE` writes both saves together.

On Windows and Linux, pick `TRADE SAVES` in a GBA game's options in the game list (press `X`, right click or hold a finger on the game) and then the game to trade with, or pick `SETTINGS` > `SAVES` > `TRADE SAVES` and choose both games. Each game's row picks a slot: a box, then a slot in it. `TRADE` swaps the two (it reads `SEND` when one slot is empty), `UNDO ALL` drops every trade you haven't saved, and `SAVE BOTH` writes both saves together. The line at the bottom says why a trade can't happen.

The games' own trade rules apply. FireRed and LeafGreen only trade with Ruby, Sapphire and Emerald after the island part of their story, and a game without its National Pokédex yet only takes Pokémon from its own regional one. A Pokémon that evolves when traded evolves when it arrives, as it would with a cable. If you'd rather trade inside the games themselves, see [Link play](link-play.md).

## Your saves stay safe

Each save is backed up before it's changed (see [Backups and RESTORE BACKUP](saves.md#backups-and-restore-backup)), and the change is only written if the file is still exactly what Ropeaway read. The game then starts from the new save rather than resuming, so an old resume can't put the old save back. A save state you made before the change still holds the old save, so don't load one afterwards.

> [!TIP]
> Close the game before you edit its save: the library has to be in front.

---
title: Bag
summary: Every pocket of your bag with icons and descriptions, favorite items, which Pokémon can use a TM, teaching a TM or HM, reusable TMs, and using an item from the bottom screen.
section: companion
order: 4
keywords: [apply to all, heal party, heal all, items, inventory, cube, pockets, tm, hm, reusable tm, infinite tm, technical machine, hidden machine, teach move, learn move, forget move, description, sort, use item, berries, key items, star, starred, pin, favourite]
---

The bag tab shows everything you're carrying, pocket by pocket, as the game has it right now. It's handy for a quick count before a long cave, or for reading what an item does without digging through the game's menus.

The tab's name follows the game: `BAG` in most games, `ITEM` in Red, Blue, Yellow, Yellow Legacy, PureRed and PureBlue, `PACK` in Gold, Silver, Crystal, Crystal Legacy, Crystal Clear and Prism, `CUBE` in Unbound, `INVENTORY` in R.O.W.E. and `POCKETS` in Super Mariomon. The HUD's bag uses the same name. The screen itself is drawn like that game's bag.

## Pockets and sorting

The pockets run down the left like folder tabs. `ALL` shows everything at once; the others are the game's own pockets (items, balls, TMs and HMs, berries, key items, and whatever extra pockets a hack adds). Only pockets with something in them get a tab.

Each row has the item's name and how many you have. TMs and HMs show the move they teach after their number, the way the game's TM case does. In Prism and Polished Crystal TMs never run out, so each one shows a count of 1. Polished Crystal's Medicine pocket shows with your items, and so do Dreamstone Mysteries' Medicine and Battle Items pockets and Monomyth's Medicine and held items pockets. Elite Redux keeps no counts at all (an item you have can be used again and again), so its rows show names only.

The button under the pockets changes the order. Each tap moves to the next: the game's own order, by name, by type, or by count (most first).

![The bag tab with its pocket tabs on the left and the item list on the right](shots/companion-bag.png "The bag tab")

## Item details

Tap an item to open its description at the bottom of the screen, with the item's icon. Tap another item to switch, or the same one to close it.

![SODA SPRAY selected in the bag, its icon and description in a box along the bottom](shots/companion-bag-item.png "An item's description")

Ruby and Sapphire have no item icons of their own, and neither have the hacks built on them, nor Crown, which blanks them. In those games the bag, the field shortcuts and the quick menu borrow the icons from an English, Spanish, German, French or Italian Emerald, or a FireRed or LeafGreen, in your game list, read from that ROM the first time you play. An untouched Emerald, FireRed or LeafGreen is picked first, so a hack that changed the pictures doesn't lend its own. Without one of those in your list, items show only their counts.

Descriptions are read from your own ROM, in your game's words and language. That means a hack's changed items describe themselves correctly. If an item has no text here, the game's description couldn't be found in that ROM. In Gold, Silver, Crystal, Crystal Legacy, Crystal Clear, Prism and Polished Crystal a TM shows the description of the move it teaches, as those games' own TM pocket does.

## Favorites

Some items you reach for all the time: your best healing item, the balls you throw most. Star them and they're always at hand.

Open an item's description and tap the star button in its bar (next to `USE`, where that shows). The item gets a gold star before its name and moves to the top of the bag's default order, ahead of everything else. Starred items keep the bag's own order among themselves, and the star shows whichever order you pick.

While you have at least one starred item in the bag, a `FAVORITES` tab appears under `ALL`, listing only those. Tap the star again to unstar an item. Unstar the last one and the tab goes away, taking you back to `ALL`.

Stars belong to the game you're playing: each ROM keeps its own set, so starring an item in one game doesn't touch your others.

## TMs: their moves and who can learn them

In the TMs and HMs pocket each row names the move after the machine's number (`TM24` and its move, say), so you don't have to remember which number teaches what. Pick one and the description box adds a line about that move: its type, whether it's `PHYSICAL`, `SPECIAL` or `STATUS`, its power, its accuracy and its PP. A move that always hits shows its accuracy as a dash, and a move with no fixed power shows a dash for power too.

The numbers follow your game, so a TM teaches the move it teaches in that game: the GBA games' 50 TMs and 8 HMs, Platinum's, HeartGold's and SoulSilver's 92 TMs, Black's and White's 95, and the TMs a hack changed where it changed them. Unbound and Radical Red each have their own 120 TMs and 8 HMs, and Origin HeartGold its own 130. If a fact about a hack's own move isn't known, that part of the line is left out rather than shown wrong.

The box also shows your whole party, each Pokémon's icon tagged:

- `ABLE`: it can learn this move.
- `NOT ABLE`: it can't.
- `LEARNED`: it already knows it.
- `BEST`: of the ones that can, the Pokémon it suits most.

Under the icons, a line names the best fit and, if its moves are full, which move it should forget for this one. The reasoning is the same as the `LEARN` page in a Pokémon's summary (see [Party and summaries](party.md)).

`BEST` and the forget suggestion follow `BATTLE HINTS` in SETTINGS: with hints off you still see who's `ABLE`, without the recommendation.

> [!NOTE]
> The moves, their facts and `ABLE` / `NOT ABLE` / `LEARNED` work in FireRed, LeafGreen, Ruby, Sapphire and Emerald (every language), Unbound, Radical Red, and the DS games: Diamond, Pearl, Platinum, HeartGold, SoulSilver, Black, White, Black 2, White 2 and their hacks the companion reads. `BEST` and the forget suggestion are for the original GBA games so far. On Windows and Linux the bag shows the same moves, facts and party line, without `BEST`.

## Teaching a TM or HM

In FireRed, LeafGreen and Emerald, `USE` on a TM or HM opens the game's own screen for it, as if you'd picked it from the game's bag: the screen fades and the game asks "Teach which POKéMON?" with each Pokémon marked `ABLE` or `NOT ABLE`. From there it's all the game: forgetting a move to make room, the tune when it's learned, and a TM leaving your bag (unless `REUSABLE TMS` is on). When you're done, you're back on the field where you were. With two screens, the companion stays up and tells you to pick the Pokémon on the game's screen; the companion window on one screen gets out of the way.

Like the other items, it only works while you're walking around, with no menu, conversation or battle open.

> [!NOTE]
> This works in FireRed, LeafGreen and Emerald, in every language Ropeaway supports, and in the hacks built on their code: Unbound, Radical Red, Gaia, Odyssey, Orange Islands, Ultra Violet, FireRed Rocket Edition, Ash Gray, Ghost Grey, Let's Go, Sword and Shield Ultimate Plus, GS Chronicles, Glazed, Emerald Kaizo, Emerald Legacy, Recharged Emerald and the randomized games. Each hack keeps its own TM rules (some never use a TM up). Ruby and Sapphire would drop you back in their own bag afterwards, so there, and in other games, teach the move from the game's own bag.

## Reusable TMs

Normally a TM is gone once it teaches a move, so you think twice before using a rare one. Turn on `REUSABLE TMS` in the companion's `SETTINGS`, `GAMEPLAY` group, and a TM stays in your bag after it teaches a move, just like an HM. It's `OFF` until you turn it on.

Everything else about TMs works as the game has it: which Pokémon can learn one, forgetting a move to make room, selling one at a shop. The change applies at once, no restart needed, and turning it off makes TMs single use again.

> [!NOTE]
> `REUSABLE TMS` works in FireRed, LeafGreen, Emerald, Ruby and Sapphire (every language and release Ropeaway supports), and in Emerald Kaizo, Emerald Legacy, Orange Islands, FireRed Rocket Edition, Ultra Violet and Celia's Stupid Romhack. In Radical Red, Unbound and SoulGold a TM already stays after use, so the setting shows `ON`, greyed out. Prism and Polished Crystal keep their TMs too, and Elite Redux keeps no counts at all. In other games it shows `N/A`. On Windows and Linux it's in the same place and works in the same games.

## Using an item from the companion

In many games you can use an item, or hand one to a Pokémon, without opening the game's bag. Rows you can do something with carry a small ball mark, and the line under the list says so. Open the item's description and its bar has the buttons that apply:

- `USE` on an item that keeps wild Pokémon away uses it on the spot, as if you'd picked it from the game's bag: one leaves your bag, and the game counts the steps down as usual. If the last one is still working, it says so and nothing is used.
- `USE` on a healing item, a status cure, a vitamin or an item that restores PP asks which Pokémon, and for some PP items which move. Each Pokémon shows its HP and any status. The ones it wouldn't help are dimmed, just as the game would say it won't have any effect.
- `GIVE` hands the item to a Pokémon to hold. If it was already holding something, that item goes back to your bag.

### Healing the whole party

The party pick for a healing item, a status cure or a PP item has an `APPLY TO ALL` button beside `CANCEL`. It uses one item on each Pokémon that needs it and skips the rest (full HP, no status, an egg). Before anything is used it says how many it will use and on whom, for example "This uses 3, one each on" and the names, with a `USE 3` button to go ahead. If the bag holds fewer than the Pokémon that need one, it says so and uses what you have, front of the party first. Afterwards the bag's count and the party tab update by themselves.

A healing item nobody in the party needs right now is greyed out in the list, and its `USE` is greyed too. It lights up again as soon as someone is hurt, poisoned or low on PP.

To take a held item back, open the Pokémon's summary on the party tab and tap `TAKE` (see [Party and summaries](party.md)).

It only works while you're walking around. If a menu, a conversation or a battle is open, it tells you so (close the game's menus first). Items that need the game's own screens, like the ones that raise a level or make a Pokémon evolve, and letters, aren't offered here.

> [!NOTE]
> This works in FireRed, LeafGreen, Ruby, Sapphire and Emerald (in every language Ropeaway supports, except the Japanese Ruby, Sapphire and Emerald), and in Unbound, Radical Red, Gaia, Odyssey, Amethyst, Orange Islands, Ultra Violet, FireRed Rocket Edition, Ash Gray, Ghost Grey, Let's Go, Sword and Shield Ultimate Plus, GS Chronicles, Glazed, Emerald Kaizo and Recharged Emerald. SoulGold has `USE` on the items that keep wild Pokémon away.
>
> On the DS, `USE` on healing items, status cures and PP items, `APPLY TO ALL` and the greyed rows work in Platinum, HeartGold and SoulSilver, on Android and on Windows and Linux. The change goes into the game's party the way the game keeps it, and checks it took before one leaves the bag. In other games, use items in the game as normal; the bag tab updates by itself.

## The PC from anywhere

In FireRed, LeafGreen, Emerald, Ruby and Sapphire, the bag tab has a `PC` button above the sort button (its small arrow means it opens the game's own screen, not a companion page). Tap it and the game's own PC opens right where you're standing, with the same menu a PC in a Pokémon Center gives you: the Pokémon storage, your own PC with your stored items and mailbox, and the game's other PCs as you unlock them. The Pokémon storage lets you take Pokémon out, put them away and move them between boxes (and, outside Ruby and Sapphire, move their items). Back out of it as usual and you're on the field again.

It works in every language. Most hacks that kept those games' code open the Pokémon storage alone, with no item storage: Glazed, Emerald Kaizo, Emerald Legacy, Gaia, Odyssey, Orange Islands, Ultra Violet, Ghost Grey, Let's Go and the CFRU hacks (Unbound, Radical Red, Amethyst, Sword and Shield Ultimate Plus). Heart and Soul, SoulGold, Lazarus, Emerald Imperium and Monomyth have the `PC` button too, but not the bag's `USE`, `GIVE` and `TAKE` yet (SoulGold's `USE` for the keep-away spray aside). So do Red, Blue, Yellow (in every language), PureRed, PureBlue and Crystal on the Game Boy: the PC there is the whole one from their Pokémon Centers, with its other choices too, like the PC that stores your items.

On the DS it works in Platinum, HeartGold, SoulSilver, Black, White, Black 2 and White 2, with the same whole PC as their Pokémon Centers.

Like `USE`, it only works while you're walking around: with a menu, a conversation or a battle open, it says so instead.

---
title: Screens and devices
summary: How Ropeaway uses two screens, one screen, a phone held upright or a folding phone, and the settings that move the game and companion around.
section: start
order: 3
keywords: [nds, nintendo ds, touch screen, stylus, platinum, heartgold, soulsilver, dual screen, two screens, thor, ayn, retroid, duo, anbernic, rg ds, single screen, pocket 6, phone, portrait, landscape, rotate, rotation, tablet, side panel, window, modal, popup, loading, slow loading, companion view, display, bottom screen, top screen, foldable, folding phone, fold, flip, galaxy z fold, pixel fold, hinge, tabletop, flex mode, book, half open, docked, dock, tv, television, couch, monitor, hdmi, usb-c dock, cast, controller, ui size on tv, ds layout on tv, 3ds layout on tv, stylus, pointer, right stick, r3]
---

Ropeaway works with two screens or one. With two, the game is on top and the companion below. With one, the companion slides in beside the game, and on a phone held upright it sits under it. This page covers each setup and the settings that go with it.

## Dual-screen handhelds

| Device | How it runs |
| --- | --- |
| AYN Thor | What Ropeaway was made on. The companion is laid out for its bottom screen. |
| Retroid Pocket Duo Lite | Its bottom screen is squarer (4:3), so a few screens rearrange to fit: the Pokémon summary puts its types beside the icon, and `STATES` uses flatter screenshots. |
| Retroid Pocket Duo | Should work the same way; not yet tried on real hardware. |
| Anbernic RG DS | Should work with `SWAP SCREENS` on (see below); not yet tried on real hardware. Its screens are small (640 by 480), so the companion's text is a size smaller there, and a few screens squeeze: a move's power and PP sit beside its name, and `DEX` puts height and weight on two lines. |

The game always opens on the device's main display, with the companion on the other one, even if you start it from the bottom screen.

Taps on the bottom screen go to the companion, and the device's `BACK` button works as the companion's back (tap it to close whatever's open there). Hold `BACK` to leave the game.

Rather use your buttons down there? Press `X` while you walk around and they move to the companion, like a DS game's menu, until you press `X` again. See [X takes your buttons to the companion](controls.md#x-takes-your-buttons-to-the-companion).

### SWAP SCREENS

Some devices treat their bottom screen as the main display, which would put the game below and the companion on top. `SWAP SCREENS` trades them, so the game moves to the other screen and the companion takes the main one.

You'll find it in the `SCREEN` group of Settings on the top screen and of the companion's `SETTINGS`. It only shows on a device with a second screen. Flipped from the companion, it swaps right away; flipped from the top-screen Settings, the game picks it up when you go back to it.

### On a TV

Casting your phone to a TV (Smart View, screen mirroring) or plugging one in gives your device a second screen. Ropeaway puts the game on the TV and keeps the companion on your phone, so you can play on the big screen with your party, bag and map in hand. Want it the other way round? Turn off `SWAP SCREENS`. A TV keeps its own choice, apart from a built-in second screen's.

### Docked: playing on a TV with a controller

`DOCKED` (in the `SCREEN` group of Settings on the top screen and of the companion's `SETTINGS`) is for playing on a TV or monitor with a controller in your hands. It starts on `AUTO`: docked when the game is on a TV or monitor (plugged in, through a USB-C dock, or cast to) and a controller is connected. Your device's own screens stay a handheld's, even with a controller connected. The row says what `AUTO` decided (`AUTO, ON A TV` or `AUTO, HANDHELD`). Set it to `ON` or `OFF` to decide yourself. Plug a TV or a controller in, or take it away, and the game follows.

While you're docked:

- A DS game plays whole on the TV, both of its screens placed by `DS LAYOUT ON TV`, while your phone keeps the companion. It starts on `AUTO`, which picks `WINGS`: the top screen as large as it goes, your party and the map beside it, and the touch screen only when the game wants it. The TV and the handheld each remember their own pick, and a short notice over the game names the layout when you dock or undock.
- A 3DS game played on a TV alone (an Android TV box, or your phone's desktop mode on a monitor) takes `3DS LAYOUT ON TV`, which starts on `AUTO`: `ONE SCREEN`.
- `UI SIZE ON TV` sizes the wings, the HUD and the side panel for the couch: `SMALL` (more on screen), `MEDIUM` (the usual) or `LARGE` (big text, from a distance), the first pick. It shows unless `DOCKED` is `OFF`, and the handheld's size stays as it is.

**The controller stylus.** In a DS or 3DS game while you're docked, push the right stick and a pointer appears on the touch screen, which floats in over the game if your layout hides it. Press R3 (the right stick) to tap where the pointer is; hold it and move the stick to drag. A small push moves the pointer slowly for small buttons, a full push crosses the screen in about a second. The pointer fades a few seconds after you last move it. While it shows, R3 taps; once it fades, R3 goes back to its `DISPLAY LAYOUT` job (a tap switches the layout, a hold opens its list), so a tap with the stylus never changes your layout.

### CLOSE COMPANION

Want the companion's screen for something else while you play, like a video or a chat app? At the foot of the companion's `SETTINGS`, under `CLOSE GAME` and `RESTART GAME` (always in view, no scrolling), tap `CLOSE COMPANION`. The game keeps running and the companion's screen is free for other apps. Press `BACK` on the game to bring the companion back.

With `SWAP SCREENS` on, the companion has the main screen, so that's the one you get back: the game stays on its screen, and you can keep playing it there, touch included, while you use another app on the main one. Your buttons go to whichever screen you touched last, so tap the game before you press a button for it.

Meanwhile the companion lives on the game's screen: tap `BACK`, the small button at the bottom of the right edge, or the HUD's `COMPANION` button and it opens over the game, filling that screen. `B`, `START` and the X close it again, as with the window on a one-screen handheld (see below). To put it back on the main screen, tap `OPEN COMPANION` at the bottom of its `SETTINGS`, where `CLOSE COMPANION` was.

> [!TIP]
> On the AYN Thor, set the Thor's own controller focus mode to Auto-Lock. Then the buttons follow whichever screen you touch: tap the game to play it, tap the other app to use it. With the focus locked to the top screen, the buttons keep going to the top screen's app even while you touch the game.

It's there on every two-screen device.

### SINGLE SCREEN

Rather play on one screen, so the other is free for good? Turn on `SINGLE SCREEN` (in the `SCREEN` group of Settings on the top screen and of the companion's `SETTINGS`; it only shows on a device with a second screen). The game stays on its screen, the second screen goes back to Android for any app you like, and the companion opens as a window over the game, the way it does on a one-screen handheld (see below). Tap `BACK` to open or close it.

Flipped from the companion, it switches right away and the window opens so you can see where it went. Turn it off and the companion goes back to the second screen. While it's on, `SWAP SCREENS` and `CLOSE COMPANION` step aside, and `COMPANION VIEW` and `BATTLE BUTTONS` show up, as on a one-screen device.

On an AYANEO handheld, Ropeaway also opens an empty window on the bottom screen when a game starts, so AYANEO's own panel steps aside for the companion. Your buttons stay with the game.

## DS games

A DS has two screens, and so does a dual-screen handheld, so a DS game uses both the way the DS does: its top screen on your top screen, its touch screen on the bottom one. Tap the bottom screen with your finger wherever the game wants the stylus.

The companion is still there:

- **On the bottom screen:** tap `COMPANION` in the bar under the touch screen and the companion takes the touch screen's place. The bar takes a little of its height, so its text is a size smaller there, as on a small screen. Tap `GAME SCREEN` in the same spot to bring the touch screen back. `BACK` with nothing left to go back from also returns to the touch screen. On a 4:3 bottom screen (the Retroid Pocket Duo's) the touch screen fills it, so a slim tab halfway down its left edge does the same job.
- **By itself:** with `SWAP BY ITSELF` on (it is to start with; `SETTINGS` > `BY CONSOLE` > `DS` or `3DS`, or the companion's `SETTINGS` in a DS game), the companion has the bottom screen while you walk around, and the touch screen comes back for battles, menus and anything else the game needs it for. Press L2 (your `TOUCH SCREEN` hotkey), the button or the tab to flip it yourself: in a battle that lasts until the battle ends, and while you walk it stays until you flip it back. Turn `SWAP BY ITSELF` off to only flip it by hand; Ropeaway then remembers which of the two you had. A few games can't tell Ropeaway what they show, and only flip by hand too.
- **Over the game:** tap `BACK` and the companion opens over the top screen, as on a one-screen handheld (see [The window](#the-window)).

`SWAP SCREENS` trades a DS game's two screens too: the top screen goes on your bottom screen, and the touch screen, with its `COMPANION` button, on the top one. The touch screen stays up whatever `CLOSE COMPANION` says. `REWIND` isn't available in DS games.

On a handheld or phone with one screen, a DS game shows both of its screens on it. Held upright, the touch screen sits under the game, where the companion would be. Its `COMPANION` button swaps it for the companion (and `GAME SCREEN` brings the touch screen back), the same switch as on a dual-screen device.

### DS layout: two screens on one

Held sideways, `DS LAYOUT` (in the `SCREEN` group of Settings and of the companion's `SETTINGS`) picks where the two screens go. Each choice has a little picture of how it looks:

- `ONE SCREEN` (the default): the game fills the screen, with `EXPAND` if `ASPECT` says so, and the touch screen floats in over it whenever the game wants it: when you press X for the game's menu (some games show it as a panel, below), in a battle's bag, party and questions (the party after one of yours faints too, the one you switch to after a trainer's Pokémon faints, picking a move to forget for a new one, and the naming screen after a catch), when you name yourself and your rival at the start of a new game, and whenever the top screen goes blank while the touch screen has something (like the title's `CONTINUE`). The game dims behind it, like a pop up on a web page, and keeps running. When the game brings it up (outside a battle), the picture behind it stays as it was when it came, until it goes, so nothing jumps around behind it as the game moves between its pages. When the game is done with the touch screen, it goes away by itself. When the game goes from one screen to the next (into a menu screen and back out), both screens keep the picture you tapped on, shaded a little with three dots bouncing on it, while the game runs at full speed behind it with its sound off (with fast forward on, at fast forward's speed, music and all). The next screen fades in over it once it's ready, so you never sit through the game's fades and the black between them. Your taps and buttons wait until then. Leaving a menu screen with its own back or quit button brings you back to the X menu, as B does. Tap the dim beside it to close it: the game gets B, its own way back (not in a battle). The first page of the party, the Pokédex and the options floats in alone the same way, over the field you came from. Pages with something to say on both screens (a Pokémon's summary, the Pokédex list, the bag, the Pokégear and the rest) show side by side over it instead, edge to edge. A battle gets the game's buttons on the top screen (see [Battle](battle.md#on-one-screen-battle-buttons)). In HeartGold, SoulSilver, Black, White, Black 2, White 2 and their hacks, the X menu doesn't float the whole touch screen in: its buttons are a panel at the right edge, with the world still showing beside them. Tap one, or use the D-pad and A. While the on-screen buttons are up (no controller), the touch screen floats in clear of them instead. The opening of a new game plays on one picture too: in HeartGold, SoulSilver and Platinum the game's touch buttons (the topics, boy or girl, `YES` and `NO`, the ball to touch) come into the picture, and when you name yourself the question stands over the keyboard, in Black, White, Black 2 and White 2 as well. Tap them, or use the D-pad and A; where the game itself takes only a touch, A and B press the buttons for you. A hack that redraws its opening gets the touch screen floating in once the game shows its touch mark.
- `MENU AT THE EDGE` (`BY CONSOLE` > `DS`, on by default) goes with `ONE SCREEN`: while you walk, a slim column at the right edge keeps the game's own menu buttons in sight in HeartGold, SoulSilver, Black, White, Black 2, White 2 and the hacks built on them. Tap one and that page opens. It goes during conversations, battles, menus and cutscenes, and while the on-screen buttons are up, which stand there too. In Black, White and their sequels it starts as one `X MENU` button, and shows all the buttons once you've opened the menu. Platinum's X menu is on the top screen, so it has no column.
- `SIDE BY SIDE`: both screens at the same size, next to each other like an open DS.
- `LARGE + SMALL`: the game large, the touch screen small beside it, level with its bottom edge. The HUD moves its buttons to the bottom left and your party under the minimap, in two columns.
- `PICTURE IN PICTURE`: the game fills the screen, the touch screen small in its bottom right corner, framed in white. The HUD moves its buttons to the bottom left and your party under the minimap, to keep the corner clear. When the game wants it, it floats in large instead.
- `STACKED`: the game above its touch screen, as you hold a DS.
- `TOUCH IN WING`: the game in the middle of the screen, as large as it can be while leaving a wing on each side, and the touch screen in the right wing, level with the game's bottom edge. Tap the touch screen to grow it. With `TOUCH GROWS` on `OVER THE GAME` (the default) it floats in large over the game, as in `ONE SCREEN`; close it with its X. With `BESIDE THE GAME`, the game shrinks a little and moves left so the touch screen can sit large beside it; tap anywhere outside the touch screen to put it back. `TOUCH GROWS` shows under `DS LAYOUT` in Settings while `TOUCH IN WING` is picked. The left wing shows your party (each one's icon, name, level and HP), and the room above the touch screen your trainer's facts: where you are, your money, badges, how many you've caught and the time played. Tap either one to open the companion.
- `WINGS`: the game alone in the middle at a whole-number size, your party in the left wing and your trainer's facts in the right. The facts include `CLOCK`, the time of day the game goes by (`MORNING`, `DAY`, `NIGHT`, and `EVENING` in Platinum; the game's clock is your device's). In HeartGold and SoulSilver, once you carry the plant pots, `POT 1` to `POT 4` say what grows in each, how far along it is, the time left until its next step (or until ripe berries fall) and `DRY` when it needs water. Windows and Linux show the same. The touch screen floats in over the game whenever the game wants it, as in `ONE SCREEN`. A screen too narrow for wings gets `ONE SCREEN`.
- `TOUCH PIECES`: the game in the middle, and the touch screen in the wings instead of under it. In HeartGold, SoulSilver and Platinum, a battle's buttons are lifted out one by one and set in the wings, as large as they fit: `FIGHT` on the left and the bag, your party and `RUN` on the right, then your four moves two a side with `CANCEL`, then the bag's pockets and your party's six slots with `BACK`. Tap one to press it. Any other touch screen (and every screen in other games) shows cut in two, its left half in the left wing and its right half in the right, both level with the game's bottom edge; a stroke can cross from one half to the other. A screen too narrow for the halves gets `TOUCH IN WING`.

`WING ROOM` (under `DS LAYOUT` in Settings while `WINGS` or `TOUCH PIECES` is picked, the same setting as the companion's wings) trades the game's size against the wings' width: `GAME FIRST`, `BALANCED`, `WINGS FIRST` or `AUTO` (the default).

`DS WING SIDE` (under `DS LAYOUT` while `TOUCH IN WING`, `WINGS` or `TOUCH PIECES` is picked) turns those layouts round: on `TOUCH LEFT` the touch screen sits in the left wing, your party in the right one in `WINGS`, and the touch screen's halves swap wings in `TOUCH PIECES` (a half still answers for its own side of the touch screen). `TOUCH RIGHT` is the default. The Windows program has the same row.

To switch layouts while you play, press R3 (the `DISPLAY LAYOUT` hotkey, see [Hotkeys](controls.md#hotkeys)): each press steps to the next one (in a battle on one screen it switches `BATTLE` instead, see [Battles](#battles)), going past any that would look the same as one before it on your screen (`WINGS` with no room for wings, for one). Wherever the screens leave room, the game itself fills it, blurred, never black bars, also where `EXPAND` has nothing to draw past the game (the title, a menu screen). Tap the touch screen with your finger in any layout.

To bring up the touch screen yourself in `ONE SCREEN`, `PICTURE IN PICTURE`, `WINGS` or `TOUCH IN WING`, tap `TOUCH` on the [HUD](hud.md), or press L2 (the `TOUCH SCREEN` hotkey, T on a keyboard). Close it with its X, the same button again, or `BACK`. Taps beside the window still reach your touch controls.

HeartGold and SoulSilver (the USA releases), Platinum, Black, White, Black 2 and White 2 are the games Ropeaway follows this closely so far, each its own way:

- **Platinum** opens its X menu, its party and its options on the top screen, so those stay on the game alone. The bag, the trainer card and the Pokédex show side by side, and a battle's bag, party and questions float in, as do the party after one of yours faints, picking a move to forget and the naming screen after a catch.
- **Black, White, Black 2 and White 2** put their X menu on the touch screen, so it floats in when you press X, and so does its save question. The party, the trainer card and the options float in alone; the bag (the item you pick shows on the top screen) and the Pokédex show side by side. A battle's bag, party and questions float in, as does the party after one of yours faints.

In Diamond and Pearl, `ONE SCREEN` keeps the touch screen small beside the game while you walk, so the X menu is always in sight, and a battle fills the screen with the game's buttons on it. Another DS game whose touch screen the app doesn't follow keeps it small beside the game too, or in the corner where there's no room.

In Origin HeartGold, `ONE SCREEN` floats the touch screen in for its X menu, its options and its battles: its battle system is its own, so its battle buttons aren't on the top screen. Whenever a battle waits for you (your moves, your party), its touch screen floats in and you tap the game's own buttons on it. While the battle plays, the game fills the screen again. The companion's `BATTLE` tab still shows the matchups.

## Single-screen handhelds

On a handheld with one screen, like the Retroid Pocket 6, the companion shares the game's screen. In a Game Boy, GBA or DS game, two settings in the `SCREEN` group of Settings and of the companion's `SETTINGS` say how: `OVERWORLD` picks what shows while you walk (see [The overworld](#the-overworld)) and `BATTLE` what shows in a battle (see [Battles](#battles)). PC fan games keep the older `COMPANION VIEW` setting (`BATTLE WINGS`, `GAME ONLY`, `WINGS`, `FULL SCREEN`), picked from a list with a small picture of each view.

With wings, the game sits at a whole-number size between them, so its pixels stay even. The wings' text sizes itself to how wide they are, so whole names fit whatever your screen's shape: a 16:10 or 16:9 screen, or a Steam Deck's, draws it finer than a tablet's wider wings. In `BATTLE WINGS` they ease in as a battle starts and back out as it ends. While the wings are up, the `HUD` stays off the game: your party is in the left wing already. The wings need the screen held sideways: hold a phone or tablet upright and the companion docks under the game instead, in every view. `WING ROOM`, with `OVERWORLD` on `WINGS` or `BATTLE` on `BATTLE WINGS`, sets how wide the wings are: `GAME FIRST` keeps the game as big as it gets, `BALANCED` gives the wings more room, `WINGS FIRST` the most, and `AUTO` (the default) picks `WINGS FIRST` where the game still fills most of the screen's height (a Game Boy game) and `BALANCED` elsewhere. With `ASPECT` set to `STRETCH`, the game may stretch a little, at most a twentieth, to fill the room between the wings.

Flipped from the companion, it switches right away. A tap on R3 (`DISPLAY LAYOUT` in `HOTKEYS`) switches `OVERWORLD` between `WINGS` and `SINGLE SCREEN WITH DETAILS` (from any other look: `WINGS`), and in a battle `BATTLE` between `BATTLE WINGS` and `FULL SCREEN CARDS` (from `SAME AS OVERWORLD`: `BATTLE WINGS`). Hold R3 for a moment to pick from that setting's whole list instead. The new look's name shows on the game for a moment.

### How the companion opens

`COMPANION OPENS AS`, right under `COMPANION VIEW`, picks where the companion goes when you open it, in every view. Its picker draws each choice as a small picture of the screen:

- `SIDE PANEL, RIGHT` (the first choice): the companion slides in from the right and takes a little under half the screen, and the game moves left and shrinks to the largest whole size that fits beside it, so nothing covers the game. Your buttons work the panel while it's open. Tap the tab on its edge to lock it: the panel then stays beside the game, and your buttons go back to the game.
- `SIDE PANEL, LEFT`: the same on the left side.
- `OVERLAY`: a window in the middle, over the dimmed game (what `WINDOW` used to do). The game keeps its size.
- `FULL SCREEN`: the companion takes the whole screen while it's open.

With `SIDE PANEL, RIGHT` or `SIDE PANEL, LEFT` in use, `PANEL LOOK` picks `SOLID` (the game moves aside) or `GLASS` (the panel is see-through over the game, which keeps its size).

When you've never picked one, `COMPANION OPENS AS` says `AUTO: ...` with the choice the app makes for this screen: `SIDE PANEL, RIGHT`, or `OVERLAY` for a game the companion can't read. Hold a phone or tablet upright and the companion goes under the game, whatever you pick. Each console's page under `BY CONSOLE` keeps its own `COMPANION OPENS AS` (see below), and `FOLLOW AUTO AGAIN` gives `GLOBAL`'s choice back to `AUTO`. PC fan games open their panel the same way, from `GLOBAL`'s choice.

If you used `WINDOW`, `SIDE PANEL`, `GLASS DRAWER` or `STEP BACK` before, the app moved it over once: `COMPANION VIEW` became `GAME ONLY`, and `COMPANION OPENS AS` became `OVERLAY` (from `WINDOW`) or `SIDE PANEL, RIGHT` (the others, with `PANEL LOOK` on `GLASS` for `GLASS DRAWER`). The Windows program has the same rows, plus `SECOND SCREEN` for another display.

Rather not see the small button at the bottom of the screen's right edge? Turn off `COMPANION BUTTON`, right under `COMPANION VIEW`. `BACK` and the HUD's `COMPANION` button still open the companion.

### A view per console or per game

Settings has a `BY CONSOLE` group with a page for each kind of game: `ALL GAMES`, `GAME BOY ADVANCE`, `GAME BOY AND COLOR`, `DS` and `3DS` (the Windows program adds `PC FAN GAMES`). Each page holds the companion's layout for those games (`COMPANION OPENS AS`, `OVERWORLD`, `BATTLE` and their details), and the DS and 3DS pages also hold the rows only those games have:

- `DS`: `SWAP BY ITSELF` (two screens), `DS RESOLUTION`, `DS CPU BOOST`, `DS LAYOUT` (and `ON TV`), `TOUCH GROWS`, `MENU AT THE EDGE`. On Windows also `DS WING SIDE`, `TOUCH WINDOW` and `GAME TOUCH`.
- `3DS`: `3DS RESOLUTION` (`ORIGINAL` to `6x` on Android, to `10X` on Windows), `3DS CORE` (Android devices with a Snapdragon), `SWAP BY ITSELF` (two screens), `3DS LAYOUT` (and `ON TV`), `BATTLE BUTTON LOOK`, `TOUCH GROWS`.

What you pick on `ALL GAMES` is for every game. What you pick on a console's page is for that console's games only, and wins over `ALL GAMES`. A game can have its own too: that one is in the companion's `SETTINGS` (`LAYOUT FOR`, `THIS GAME`) while the game runs. The most specific one wins: the game's, then its console's, then `ALL GAMES`.

Under each row, `SET AT` says where the choice in use comes from. `FOLLOW GLOBAL AGAIN` on a console's page lets go of that console's own choice, so `ALL GAMES` decides again. The companion opens at the level the view in use comes from. `DISPLAY LAYOUT` keeps the view it steps to at that same level. A new resolution starts with the next game you open.

### The overworld

`OVERWORLD`, in the `SCREEN` group of Settings and of the companion's `SETTINGS`, picks what shows while you walk around, out of a battle:

- `GAME ONLY`: the game alone, nothing over it.
- `SINGLE SCREEN WITH DETAILS` (the first choice): the game with the HUD's details in its corners, as before.
- `WINGS`: the game at the largest whole size that leaves room on both sides, with the details in the wings beside it. Held upright there are no wings, so you get the details over the game instead.
- `BOTH SCREENS`: offered for DS games, which show both of their screens.

`DETAILS`, under it, opens `OVERWORLD DETAILS`: `PARTY`, `MINIMAP`, the steps left on the spray, `WILD HERE`, `BAG`, `PC BOX`, `MONEY`, `TRAINER CARD` (your badges and play time), `NEXT LEADER` (the next leader, the level cap, the top level on their team, and your badges; tap `SHOW TEAM` to see the team), `WEAK TO` (the kinds your party is weak to) and `DEX` (how many kinds you have caught and seen). `NEXT LEADER` and `WEAK TO` are on to begin with. `QUICK SET`, at the top of the page, steps through ready lists of details to start from: `EXPLORER`, `NUZLOCKE`, `COLLECTOR` and `MINIMAL` (it says `MINE` once you change a detail yourself). In the wings, the party shows each one's full name, kinds, level and HP, `WILD HERE` shows the creatures as pictures with the ones you have faded, and `BAG` counts each pocket. Each row says `OFF` or the wing the detail is on. The same details show in the HUD's corners and in the wings, and the HUD's own part switches change them too: turning the `HUD` off is `GAME ONLY`, and back on is `SINGLE SCREEN WITH DETAILS`. Where the bar under the game shows your money, badges and play time, `MONEY` and `TRAINER CARD` don't repeat them in a wing.

With `WINGS`, the details share the two wings so that neither side is much fuller than the other: the party counts the most, then the minimap, then the wild ones here. To move a detail, drag it with your finger toward the game, to the other wing. It then stays there (its row says `KEPT`), and the others only move as little as they need to keep the sides even. On the `OVERWORLD DETAILS` page a tap steps a detail from `OFF` to shown, then kept on the other wing, then `OFF` again, so a controller works it too. `BALANCE ALL AUTOMATICALLY`, there while a detail is kept, lets every detail go back to wherever the balance puts it.

A battle shows the way `BATTLE` says (below). `BY CONSOLE` keeps `OVERWORLD`, its details and where each one is kept per console, and a game's companion keeps one per game (see [A view per console or per game](#a-view-per-console-or-per-game)). If you used the `WINGS` view before, the app moved it over once: `OVERWORLD` starts on `WINGS`, or `GAME ONLY` if your `HUD` was off; otherwise it follows `AUTO` (see [AUTO layout](#auto-layout)). The Windows program has the same rows.

### Battles

`BATTLE`, just under `OVERWORLD`, picks what shows in a battle. Tap it to pick from a list that says what each one does:

- `BATTLE WINGS`: the game shrinks to the largest whole size that leaves room on both sides, with the battle's details in the wings beside it. DS games get them too, in `DS LAYOUT` `WINGS` (one screen beside the wings); a DS layout that shows both screens shows the cards instead, and in `ONE SCREEN` the game's own battle buttons sit on the picture.
- `FULL SCREEN CARDS`: the game fills the screen and four cards sit over it, as in a DS game.
- `SAME AS OVERWORLD`: a battle looks just like the field, as `OVERWORLD` says. With `OVERWORLD` on `WINGS`, the wings stay and fill with the battle's details, as in `BATTLE WINGS`.

`BATTLE DETAILS`, under `BATTLE WINGS`, picks the wings' details: `FOE` (its name, level, HP, kinds and what it's weak to, shrugs off or isn't hurt by), `MOVES` (how each of your moves does against it), `YOUR SIDE` (your own fighter with its HP, ability, item and stat changes), `PARTY` (your whole party in a list, each with its name, level, kinds and HP, the one fighting framed), `CAUGHT` (whether you have its kind, with your chance to catch a wild one as a bar) and `SPEED` (your speed and the foe's as two bars, and who moves first). All six are on to begin with: `PARTY`, `YOUR SIDE` and `SPEED` go on the left, `FOE`, `MOVES` and `CAUGHT` on the right. If you turned some off before, `YOUR SIDE` and `SPEED` come on once. Drag one with your finger to the other wing to keep it there, or tap its row on the `BATTLE DETAILS` page to step it from `OFF` to shown, then kept on the other wing, then `OFF` again. `BALANCE ALL AUTOMATICALLY` lets them all go. These are kept apart from `OVERWORLD DETAILS`.

In the wings, `MOVES` shows each move as a box tinted by its kind (a plain kind is white), saying `SUPER EFFECTIVE`, `EFFECTIVE`, `NOT VERY EFFECTIVE` or `NO EFFECT` against the foe. In a GBA or Game Boy game whose battle menu the app can press (the same games that get `BATTLE BUTTONS`), `MOVES` works the game's battle menu too: while the game asks what to do it shows `YOUR TURN` with `FIGHT`, `BAG`, `POKEMON` and `RUN` as four big buttons, and while it asks for a move a tap on a move box picks it and `BACK` goes back. A red ring marks where the game's cursor is, so a controller works it as well. `RUN` is grey in a trainer battle.

In a GBA game, `FULL SCREEN CARDS` covers nothing of the fight. While the game waits for you, a panel sits exactly over the game's own text box at the bottom, where its own menu is: "What will (your fighter) do?" with the foe's kinds, and `FIGHT`, `BAG`, `POKéMON` and `RUN` as four big buttons (`RUN` says it's off in a trainer battle). After `FIGHT`, your moves show as boxes tinted by their kind (a plain move is white, an electric one yellow, a fighting one brown), each with how it does against the foe (`Super effective`, `Effective`, `Not very effective` or `No effect`) and its PP, plus `Back`. The box the game's cursor is on has a white ring and also shows the damage range, so you can steer with the D-pad as usual and the panel follows; a tap presses a button straight away. A move that does no damage has no word. While the game talks, the panel goes away. A small tag under the game's foe box shows the foe's kinds and, for a wild one, your chance to catch it. It comes once the foe is fully on screen and goes when the foe does (it faints, you catch it, or you open the bag). `HIDE CARDS` (`SELECT` + L3) gives you a clean screen with only the game. The white ring shows in games whose menu cursor the app knows; in the others, taps still work. Game Boy and DS games keep the cards below for now.

Game Boy games get the same panel over their own text box (the bottom of the screen), on both apps, wherever the app can press the game's battle menu; the foe's tag sits under the game's foe box at the top left. Where it can't, `FULL SCREEN CARDS` shows four cards in Game Boy games: the foe's (its name, level, an HP rope, its kinds and, for a wild one, your chance to catch it), your side's (your fighter's name, level and HP), `FIGHT / BAG / PARTY / RUN`, and your moves, each tagged `Strong`, `Weak` or `No effect` against the foe. Tap a button on the command or move card to press it in the game (`RUN` is greyed in a trainer battle). The cards start with the foe top left, your side top right, the commands bottom left and the moves bottom right. Drag a card to any of six places (the top or bottom of the screen, on the left, in the middle or on the right): a card already there swaps places with it. `CARD PLACES`, under `FULL SCREEN CARDS`, lists where each card is; tap one to step it to the next place, and `PUT THE CARDS BACK` puts them where they started. A double battle shows no cards (the companion's `BATTLE` tab has both sides). `HIDE CARDS` in `HOTKEYS` (`SELECT` + L3 out of the box) puts them away until you press it again, and the cards go away while the companion is open.

With `FULL SCREEN CARDS`, a DS game's battle plays in `ONE SCREEN`, whatever `DS LAYOUT` says, and your `DS LAYOUT` comes back when the battle ends. The battle's buttons sit in a band along the bottom, over the game's message box, and the foe's card sits at the band's left end, so nothing covers the foe. In HeartGold, SoulSilver and Platinum the band shows the same battle boxes as a GBA game: `FIGHT`, `BAG`, `POKéMON` and `RUN` as four big buttons, then your moves tinted by kind with `Super effective` and the rest, each with its damage range and PP, and `Back`. A tap presses the game's own button under it. The band comes with `FULL SCREEN CARDS` even when `BATTLE BUTTONS` is off.

`BATTLE`, its details and its card places are kept per console and per game the same way as `OVERWORLD`. In the game list's Settings, a tap on `BATTLE` steps to the next look. If you used `COMPANION VIEW` before, the app moved it over once: `FULL SCREEN` became `FULL SCREEN CARDS`, `BATTLE WINGS` and `WINGS` became `BATTLE WINGS`, and every other view became `SAME AS OVERWORLD`. The old two card design is gone. The Windows program has the same rows.

### AUTO layout

Until you pick a look, `OVERWORLD` and `BATTLE` follow `AUTO`, as `COMPANION OPENS AS` does. Their rows say `AUTO: ...` with what the app picks for this game on this screen, and the `AUTO LAYOUT` row above them says what kind of screen it sees: `PHONE SIDEWAYS`, `TABLET SIDEWAYS`, `UPRIGHT`, `TWO SCREENS` or `TV` (while `DOCKED` says you're playing on a TV). `AUTO` looks again whenever the screen changes, so turning the device, plugging in a controller or a display, or turning `SINGLE SCREEN` on or off can change its pick at once.

| Game | Held sideways | Upright | Two screens | TV |
| --- | --- | --- | --- | --- |
| GBA | `SINGLE SCREEN WITH DETAILS` with `EXPAND`, `WINGS` without it; `BATTLE WINGS` | `SINGLE SCREEN WITH DETAILS`, `SAME AS OVERWORLD` | `SINGLE SCREEN WITH DETAILS`, `BATTLE WINGS` | as sideways, with `FULL SCREEN CARDS` |
| Game Boy | `WINGS`, `BATTLE WINGS` | `SINGLE SCREEN WITH DETAILS`, `SAME AS OVERWORLD` | `WINGS`, `BATTLE WINGS` | `WINGS`, `BATTLE WINGS` |
| DS | on a phone `BOTH SCREENS` and `FULL SCREEN CARDS`; on a tablet `SINGLE SCREEN WITH DETAILS` and `BATTLE WINGS` | `BOTH SCREENS`, `SAME AS OVERWORLD` | `BOTH SCREENS`, `BATTLE WINGS` | `WINGS`, `BATTLE WINGS` |

In a game the companion can't read, `AUTO` picks `GAME ONLY` and `SAME AS OVERWORLD`. Pick a look and it's yours: `AUTO` stops changing it. `FOLLOW AUTO AGAIN`, at `GLOBAL`, gives the choice back to `AUTO`. A console's profile or a game with its own look keeps it whatever `AUTO` picks. If `OVERWORLD` was on `SINGLE SCREEN WITH DETAILS` or `BATTLE` on `BATTLE WINGS` (the old first choices) at `GLOBAL`, the app moved them over to `AUTO` once; any other look you had stays.

### Screens that follow AUTO

`ASPECT`, `DS LAYOUT`, `3DS LAYOUT` and a fan game's view follow `AUTO` too, until you pick one. Held sideways, `ASPECT` follows `AUTO` to `EXPAND` in every GBA and DS game `EXPAND` knows, and to `ORIGINAL` upright. Their rows say `AUTO: ...` with the pick, and a short line under the row says why when `AUTO` had to go around something the game lacks, such as `No EXPAND for this game`. `FOLLOW AUTO AGAIN` under a row you picked gives it back.

| Setting | Held sideways | Upright | Two screens | TV |
| --- | --- | --- | --- | --- |
| `ASPECT` | `EXPAND`, or `ORIGINAL` (with `WINGS`) in a game `EXPAND` doesn't know | `ORIGINAL` | as sideways | as sideways |
| `DS LAYOUT` | on a phone `TOUCH IN WING`; on a tablet `ONE SCREEN` | `STACKED` | `ONE SCREEN`, the touch screen on the other screen | `WINGS` |
| `3DS LAYOUT` | on a phone `TOUCH IN WING`; on a tablet `WINGS` | `STACKED` | `ONE SCREEN` | `ONE SCREEN` |
| Fan game view | `WINGS` | `FULL SCREEN` | `FULL SCREEN` | `FULL SCREEN` |

A DS game whose touch screen the companion doesn't follow gets `LARGE + SMALL` or `PICTURE IN PICTURE` instead of `ONE SCREEN`, and `TOUCH IN WING` on a TV. A game the companion can't read gets no wings: `LARGE + SMALL` or `ONE SCREEN` for a DS game, `BOTH SCREENS` for a 3DS game, `PANEL ONLY` for a fan game. `DS LAYOUT ON TV` and `3DS LAYOUT ON TV` are still your own picks for the TV; until you pick one, they follow the TV column.

If `DS LAYOUT` was on `ONE SCREEN`, `3DS LAYOUT` on `BOTH SCREENS`, `ASPECT` on `ORIGINAL` or a fan game's view on `WINGS` (the old first choices), the app moved it over to `AUTO` once, even if you had picked it yourself. Any other choice you had stays.

On a tall screen, about 2.5 inches high or more like the Retroid Pocket 6, the companion's text is a little smaller in the window, so more fits on each page. On a tablet the window stops at about a handheld's size, and so do the HUD's map and a Pokémon's summary, so the game still shows around them.

### The window

- **Open it:** tap `BACK`, or tap the small button at the bottom of the screen's right edge.
- **Use your buttons:** while the window is open, your controls work the companion instead of the game. The D-pad moves the cursor and `A` picks what it's on, the way the game's own menus work. `L` and `R` move between the tabs, and `B` goes back. When there's nothing left to go back from, `B` closes the window. `START` closes it from anywhere. Your buttons follow your `GAME BUTTONS` settings, so if you moved `A` and `B`, the window follows.
- **Close it:** press `B` or `BACK` until it closes, press `START`, tap the X at its top right, or tap anywhere outside it.

In the bag, moving the cursor shows each item's description, and `A` on the item goes to its `USE` and `GIVE` buttons. In a battle, the window's `BATTLE` tab shows `INFO` and `SUGGESTIONS` only, without the battle buttons: close the window and pick your move in the game's own menu. `FLY` on the map closes the window, so you see the flight.

On the `MAP`, the D-pad moves the map's own cursor from place to place and names each one, like the game's Town Map. Go past the map's edge toward its buttons to reach `PLACES`, `FLY` and the rest. In `GUIDE`, moving down the page list shows each page, and `A` on an entry shows its hint, then its answer. Pages with nothing to pick, like a Pokédex entry's `MOVES`, scroll with the D-pad once the cursor is on them. On the `CARD`, `A` flips it.

The game keeps running behind the window, dimmed. It just doesn't get your button presses until you close the window, and then they go straight back to the game. A button you're still holding as the window closes doesn't count in the game until you let go of it.

Small `L` and `R` keys at both ends of the tab bar remind you which buttons change tabs. You can tap them too.

### The side panel

- **Open it:** tap `BACK`, or tap the small button at the bottom of the screen's right edge. The panel slides in over the game.
- **Close it:** with the panel open, `BACK` works as the companion's back. Once there's nothing left to go back from, the next `BACK` closes the panel. There's also a close tab right outside the panel's bottom-left corner.
- **Lock it beside the game:** tap the padlock tab on the panel's left edge. The game moves over to make room, and both stay on screen as you play. Tap the padlock again and the panel goes back to sliding over the game. A locked panel stays open when you press `BACK` with nothing to go back from, and it comes back the next time you start a game.
- **Resize it:** drag the padlock tab sideways. The panel starts at half the screen, which shows the game at exactly 4x on a 1080p screen. While you drag, it snaps when the game lands close to a whole-number size, so the pixels stay even.

While the panel is locked, the open and close tabs turn see-through so they don't get in the way. The touch controls stay on the game's side whenever the panel is open.

Hold `BACK` to leave the game, as always.

> [!TIP]
> On a controller, an unbound **HOME** or guide button works like a `BACK` tap, so you can open and close the companion without reaching for the screen.

## Phones held upright

Hold a phone upright and the game sits across the top of the screen, with the companion docked below it and the touch controls under that. It's open until you hide it: there's nothing to slide in. In a DS game the touch screen takes the companion's place, between the top screen and the buttons.

- **Change its height:** drag the grip on the companion's top edge up or down. It snaps to the default size (the shape of the Thor's bottom screen) and to the largest size (everything under the game).
- **Step through sizes:** tap the grip to go from small, to the default, to everything under the game, then to hidden, and round again.
- **Hide it:** with the companion hidden, the game has the screen to itself and only the grip stays, along the bottom. Tap it, drag it, or press the `COMPANION` hotkey to bring the companion back.
- **Touch controls:** they get the space at the bottom of the screen, under the companion. With the companion `AT BOTTOM` (below) they go in the gap between the game and the companion when there's room, and lie over the game when there isn't. The phone held upright has its own layout, and `POSITION` on the `TOUCH CONTROLS` page puts the buttons at the top, middle or bottom of their space; see [Touch controls](controls.md#touch-controls).

The `COMPANION` setting (on the `DISPLAY OPTIONS` page of the `SCREEN` group, on single-screen devices) picks where the companion sits on a phone held upright:

- `UNDER GAME` (the default): right under the game, with the touch controls at the bottom of the screen.
- `AT BOTTOM`: along the bottom of the screen, with the touch controls in any gap above it.

With `ASPECT` set to `EXPAND`, the game fills everything above the companion, so both would look the same. There `UNDER GAME` gives the touch controls a strip of their own along the bottom of the screen, under the companion, so they don't lie over the game. When the touch controls aren't showing (you're using a controller), the setting is greyed out.

![The library on a phone held upright](shots/phone-library.png "The library on a phone")

## Folding phones

On a folding phone, Ropeaway uses the fold the way a two-screen handheld uses its two screens. It switches as soon as you fold or unfold, mid-game.

- **Half open like a laptop** (the fold across the screen, the bottom half resting on a table): the game is on the top half and the companion fills the bottom half. In a DS game the touch screen takes the bottom half, like on a DS, with its `COMPANION` switch to bring the companion up. With no controller, the touch controls sit on the top half, beside the game.
- **Half open like a book** (the fold down the middle): the game is on the left page and the companion on the right. `BACK` goes back inside the companion, and the companion stays open.
- **Fully open or closed:** the usual layouts for one screen, sideways or upright, as above.

The `FOLD LAYOUT` setting (in the `SCREEN` group, on both screens) turns this on or off. It's on to start with, and it only shows up once your phone has reported a fold. Off, a half open phone gets the same layout as a flat one.

## Rotating the device

On a device with one screen, Ropeaway follows the way you hold it. Turn it sideways and you get the window or the side panel; turn it upright and you get the docked companion. It switches as you rotate, mid-game.

With a second screen, Ropeaway stays in landscape.

## Where things are on each screen

- **Top screen (or your only screen):** the library, Settings, the manual and the game itself.
- **Companion:** the game's tabs and its own `SETTINGS`, which holds the options you're likely to change mid-game. Things that need typing, like a RetroAchievements sign-in or cheat codes, live in the top-screen Settings, since the bottom screen can't host a keyboard well.

[The companion](companion.md) explains the tabs, and the [settings reference](settings-reference.md) lists which setting is on which screen.

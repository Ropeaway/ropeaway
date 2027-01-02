---
title: Screen, aspect and shaders
summary: Change how the game sits on the top screen and how it looks, from widescreen EXPAND to LCD and CRT filters, frames, themes and dark mode.
section: player
order: 3
keywords: [colors, colours, oled, backlit, gba sp, vba, handheld colors, gba colors, customize, customise, personalize, make it yours, walkthrough, all set, undo all, keep it, crt filter, filter, filters, ds resolution, internal resolution, upscaling, hd, sharper 3d, jagged, lag, slow device, input delay, light companion, widescreen, fullscreen, 16:9, 3:2, ratio, bezel, border, frame, crt, lcd, scanlines, xbrz, scalefx, upscale, unlit, backlight, pixel transparency, night, appearance, framerate, fps, performance, graphics, look, theme, themes, colour scheme, color scheme, skin, sticker, handheld, night trail]
---

The top screen is wider than a GBA, so there's a choice to make about the space around the game. You can keep the GBA's own shape, stretch it, or let Ropeaway draw more of the world into the gaps. On top of that you can run the picture through a filter, put a frame around it and give the app's windows a theme or a dark look.

Everything on this page is in the `SCREEN` group of Settings, on both screens: the top screen's Settings (from the library) and the companion's `SETTINGS` tab. `STATUS BAR`, `SHADERS`, `OVERLAY` and `LIGHT COMPANION` are on its `DISPLAY OPTIONS` page. A change made on the companion shows on the game straight away.

## Rows only where they work

Settings shows a screen row only where it does something, so a row you see always changes the game in front of you. A row that is hidden keeps its value and comes back when it applies again.

In a game's own companion `SETTINGS`:

- `ZOOM`, `AUTO ZOOM IN`, `MENU ON THE SIDE` and `LOOK AROUND` show only while `EXPAND` is really in use (`MENU ON THE SIDE` in GBA games). On a game `EXPAND` doesn't know, the game plays as `ORIGINAL` and these rows stay hidden.
- `OVERLAY` shows only where the frame is drawn: not on a phone held upright, not with `EXPAND` in use, and not on a DS game's layouts, which draw the game's own backdrop round it.
- `SMOOTHING` isn't offered for a DS game drawn at `2x` and up (see [DS resolution](#ds-resolution-sharper-3d)).
- `WING ROOM` shows while the wings can be beside the game: one screen held sideways, a Game Boy or GBA game, no fold or skin. A DS game shows it with a `DS LAYOUT` that has wings.
- `DS RESOLUTION`, `DS CPU BOOST` and `DS LAYOUT` are only in DS games.

The top screen's Settings has no game running, so it looks at your library instead. The DS rows (`DS RESOLUTION`, `DS CPU BOOST`, `DS LAYOUT`, `TOUCH GROWS`, `MENU AT THE EDGE`) show once the library has a DS game, and `3DS LAYOUT` once it has a 3DS game. A library that is empty, or that holds a zip, shows them all.

On Windows and Linux, a Game Boy or GBA game's companion has no `GAME TOUCH` (only DS games use it). See [Windows](windows.md).

## Aspect: how the game fills the screen

`ASPECT` has three choices:

| Choice | What you get |
| --- | --- |
| `ORIGINAL` | The GBA's 3:2 picture, as big as it fits, with bars at the sides. This is the default on Android. |
| `STRETCH` | The game stretched sideways to fill the screen. No bars, but everything looks a bit wider than it should. |
| `EXPAND` | The map drawn past the GBA's edges, so the whole screen is game with square pixels and nothing stretched. Only in the games that support it. On Windows and Linux this is the default, so `AUTO ZOOM IN` works from the start; pick `ORIGINAL` to go back to the GBA's own picture. |

On the top screen, `ASPECT` opens a preview: each choice is drawn as a little top screen, using your newest save state picture when there is one. Tap the one you want. On the companion it's a pick-list, and the game changes as soon as you pick.

![The ASPECT picker in Settings, showing ORIGINAL, STRETCH and EXPAND side by side as small pictures of the top screen](shots/settings-aspect.png "Pick by looking: each choice is drawn the way the top screen will show it")

## EXPAND: more of the map

With `EXPAND` you see more of the route around you instead of black bars. The strips beside the game aren't stretched or made up: they're rebuilt every frame from the game's own map, tiles and characters, so people walk in from the edges, water moves and the lighting matches. On a phone held upright the extra map goes above and below the game instead.

A few things worth knowing:

- **Battles are wide too.** The battle scenery carries on past the edges, and Pokémon, trainers and health boxes slide in from off screen. Some hacks only draw their battle scenes as wide as the screen; there the scene is mirrored out from its edges so it still flows on. The dark band behind the text and the battle menu runs right across.
- **Weather and caves work.** Fog, ash and rain reach the screen's edges, and a dark cave stays dark around your light.
- **Menus and the title screen** can't be extended, so there the strips glow softly with the colours at the game's edges, and fade back into the map when you return to it.
- **Supported games:** FireRed, LeafGreen, Emerald, Ruby and Sapphire (every language and revision), plus Unbound, Radical Red, Lazarus, SoulGold, Heart and Soul, Gaia, Odyssey, Amethyst 1.3.0, Glazed, Seaglass, Emerald Imperium, Emerald Legacy, Emerald Rogue, Too Many Types 2, Recharged Yellow, Super Mariomon, Ultra Violet, FireRed Rocket Edition, Ash Gray, Ghost Grey, Let's Go, Elite Redux, Monomyth, Sword and Shield Ultimate Plus, GS Chronicles, Celia's hack, Aesthetic Red, Saiph, Saiph 2, Sors, Rhythm 1.7.0, Team Rocket: Jessie & James, Crown, Crystal Advance Redux, Dreams, Liquid Crystal, Anime Version, Emerald Wally Version, RiverTeal, Tourmaline, Emerald Extended Cut, Epsilon Emerald 1.0.6, Light Platinum, Ruby Destiny, the current Amethyst, Modern Emerald, Petalburg Dynasty, Dreamstone Mysteries, Mu Magma, Wishes of Tomorrow, Investigations, Crestfall, Generation 3 Evolved, Team Rocket Dragonsden, Heart and Soul Legends, Orange Islands, Adventure Red Chapter, Ceruleum, Spirits of the Storm and Super Emerald.
- **DS games:** Platinum, HeartGold, SoulSilver, Black, White, Black 2, White 2 and Origin HeartGold. Their 3D world goes on past the screen, and so do their battles: the whole battle scene of Black, White and their sequels, sky, ground and all, and the others' battle backgrounds with the health boxes carried to the edges.
- **On the Game Boy:** Yellow (the English cart), Yellow Legacy, Crystal, Crystal Legacy and Crystal Clear have it too. The town or route goes on past the small screen, with the people standing in it, and zoom and looking around work the same way. People in the next town or route show up in the strips before you cross over. Text boxes, the start menu, the save prompt and the options screen keep the map around them. Battles and the other menu screens aren't widened: the strips there are plain, in the colours along the screen's sides (white in most of them, Yellow's trainer card too; black beside a screen whose top part is black).

`EXPAND` is tagged `BETA` in Settings: it works in every game listed above, but it isn't perfect yet, and now and then you may spot something at the edges that the game itself doesn't show. If you do, [tell us](https://pokedaisy.com/feedback/) where it happened.

In a game that doesn't support it yet, `EXPAND` shows as `ORIGINAL` and the companion's pick-list tags it `NOT YET`. You can leave it on: it kicks in for every game that has it.

> [!NOTE]
> On plorpOS, where Ropeaway runs as a core, the picture is sized to the screen instead: see [Linux handhelds](linux.md#the-picture-in-the-launcher).

> [!TIP]
> The first time you start a game that supports it, Ropeaway may ask whether to turn `EXPAND` on (`TURN ON` or `NOT NOW`). Either answer is fine, and you can change it any time under `ASPECT`.

### Zoom and looking around

With `EXPAND` on, the `ZOOM` hotkey steps the view out so you see further around you. On a controller, `SELECT` + Up and `SELECT` + Down zoom in and out and L2 (or `SELECT` + R3) jumps between your zoom and 1x; on a keyboard `C` steps it. You can move these to any button under `HOTKEYS` (see [Controls](controls.md)). No controller? Pick the zoom from a list in the companion's Settings: `ZOOM`, in the `SCREEN` group, while a game is running. Battles, conversations and menus ease back in by themselves, so text is never tiny. Each game keeps the zoom you picked: open it again and, once you're back on the field, the view eases out to it. If you'd rather keep your zoom through conversations and signs, turn `AUTO ZOOM IN` off in Settings; battles and the game's menu screens, like the party, the bag or the Pokédex, still ease in.

Zoomed out in a GBA game, the game's START menu would sit small in the middle of the screen, because the game draws it at the edge of its own, smaller picture. With `MENU ON THE SIDE` on (the default), it moves to the right edge of your screen instead, drawn bigger, and you see the map where it was. The view stays zoomed out while the menu is open. Turn it off in Settings, in the `SCREEN` group under `AUTO ZOOM IN`, to keep the menu where the game puts it.

With `AUTO ZOOM IN` off, so the view stays out through conversations, every box moves the same way, whether `MENU ON THE SIDE` is on or off. That's every box the game draws over the map, not only the START menu. Each one is drawn twice as big where it fits: menus to choose from (a PC's, a shop's) and `YES` / `NO` go to the edge on the side the game drew them, at about the same height, and the text box goes along the bottom of the screen. The save screen's card, a place name and a found item's message move the same way. The map shows where each box was, and the cursor moves with its menu. With the `HUD` on, the boxes keep clear of it: the text box sits right above the shortcuts along the bottom, and a menu under the minimap starts right below it, drawn a little smaller if it needs to be. At 1x a box stays where the game draws it unless the `HUD` covers it: then the text box moves up above the shortcuts, and a menu moves beside the minimap. With `AUTO ZOOM IN` on, a conversation that doesn't pull the view in (some hacks lock the game in their own way) moves its boxes too, so a text box never sits in the middle of the screen.

The **right stick** looks around (turn off `LOOK AROUND` in the `SCREEN` group if you'd rather it didn't). Push it and the view moves; let go and it stays put until you walk, then glides back to you. Hold it while you walk and the camera looks ahead in that direction, keeping your character on screen.

On Windows and Linux the right stick of any controller looks around the same way, in Game Boy and GBA games with `ASPECT` on `EXPAND` or `ZOOM OUT`. `LOOK AROUND` sits under `ASPECT` in the `SCREEN` group. A battle or a menu brings the view back to you.

## DS resolution: sharper 3D

The DS games (Platinum, HeartGold and SoulSilver) draw their world in 3D, and the DS drew it small: 256 by 192 pixels, so on a big screen the edges look jagged. `DS RESOLUTION` draws that 3D at more pixels instead.

| Choice | What you get |
| --- | --- |
| `ORIGINAL` | The DS's own picture, pixel for pixel. This is the default. |
| `2x` to `8x` | The 3D drawn that many times sharper by your device's graphics chip. `4x` is about as sharp as a 1080p screen can show; `6x` and `8x` go past it, which smooths the edges even more. |

Text, menus and anything the game draws flat keep their own pixels, so they look the same at every choice.

With `2x` or more and `ASPECT` on `EXPAND`, the world past the screen's edges is drawn together with the screen in one go, just as sharp, and the strips stay smooth as you walk. Zoomed far out, the 3D is drawn a little less sharp to keep things quick; it's small on screen then anyway.

A few things worth knowing:

- **It works the graphics chip harder.** If a game slows down or your device runs warm, pick a lower choice.
- **Not every device can do it.** It needs a fairly recent graphics chip (OpenGL ES 3.2, which most handhelds of the last few years have). On a device without one the row shows `N/A` and the game uses `ORIGINAL`.
- **Some shaders step aside.** `SMOOTHING` and `UNLIT SCREEN` work on the DS's own pixels, so they're off at `2x` and up. `FILTER` and `COLORS` still apply.

On Windows and Linux, `DS RESOLUTION` is in a DS game's own `SETTINGS` (the gear tab); see [Windows](windows.md#ds-resolution).
- On the companion, the row only shows while a DS game is running, and a change shows on the game straight away.

## DS CPU boost: fewer slowdowns

The DS games sometimes can't finish a frame in time and hold the last picture a little longer: walking in HeartGold and SoulSilver stutters every few steps, more so with a Pokémon following you. That happens on a real DS too. `DS CPU BOOST` (on by default) runs the DS's processor twice as fast, so the game finishes its frames and walking stays smooth. The game itself doesn't speed up: it still waits for each frame as it always does.

The overworld in these games runs at 30 frames a second on a DS as well, so that's as smooth as walking gets; the boost removes the hiccups on top of it.

It costs your device more work. If a DS game runs slower with it on, or your device runs warm, turn it off. On the companion, the row only shows while a DS game is running.

## Status bar

`STATUS BAR` adds a thin strip with the game's name, where you are, your money, the time and the battery. It's handy when the game is full screen and you can't see the device's own clock.

| Choice | Where it goes |
| --- | --- |
| `OFF` | No bar (the default). |
| `GAME` | Across the top of the game, exactly as wide as it. The game shrinks a little to make room. |
| `COMPANION` | Over the companion's tabs on the bottom screen, so the game keeps its full size. |

The clock follows your device's 12 or 24 hour setting. Money shows for the games where Ropeaway can read it.

![The status bar above the game, showing the game's name, the current town, money, the time and battery](shots/status-bar.png)

## Shaders

`SHADERS` opens a page of effects for how the game is drawn. They stack: you can have smoothing, the GBA's colours, the unlit screen and a filter all at once.

![The SHADERS page with FILTER, GRID, SMOOTHING, COLORS, UNLIT SCREEN and ON COMPANION rows](shots/settings-shaders.png)

### Filter

`FILTER` changes on every tap, so you can tap through them and watch the game change (from the companion it's instant; from the top screen the game picks it up when you go back to it).

| Filter | Look |
| --- | --- |
| `NONE` | Clean pixels (the default). |
| `LCD` | The GBA's fine pixel grid. |
| `LCD PAPER` | A softer grid over a faint paper texture, like an unlit handheld screen. |
| `SCANLINES` | Dark lines between the rows, like an old TV. |
| `CRT` | Soft glowing beams and a colour mask, like a tube TV up close. |

`GRID` sets how strong the grid is for `LCD` and `LCD PAPER`: `SOFT`, `MEDIUM` (the default) or `STRONG`. It's greyed out for the other filters.

### Smoothing

`SMOOTHING` rounds off the blocky edges of the pixel art before any filter is drawn. It's for people who like a cleaner, painted look over sharp pixels. Tap to step through:

- `OFF`: the original pixels (the default).
- `xBRZ`: sharp, the cleanest edges.
- `xBR`: rounder and softer.
- `SCALEFX`: the most even outlines.

Smoothing only applies to the game, never to the companion. On devices whose graphics chip can't run it, the row shows `N/A`.

### Colors

The GBA's own screen was darker and less saturated than a modern one, and the games' colours were picked for it. `COLORS` changes how the game's colours come out, the same choices as on Windows. Tap to step through:

- `ORIGINAL`: the colours as the game sends them (the default).
- `HANDHELD`: the way the GBA's own screen showed them back then. This was `GBA COLORS` before; if you had it on, you have `HANDHELD`.
- `OLED`: a little less saturation and peak white, so the bright colours don't glare on an OLED screen. Black stays black.
- `BACKLIT`: the brighter, cleaner colours of the backlit GBA SP.
- `VBA`: the soft, slightly warm colours the old PC emulators showed.

`COLORS` works with any filter. `HANDHELD`, `BACKLIT` and `VBA` come from the community's colour shaders made for RetroArch.

### UNLIT SCREEN

The first GBA had no light behind its screen. Light from the room went in through the screen and bounced off a dull grey green backing, so white parts of the picture showed that backing instead of glowing, and dark pixels cast a faint shadow onto it, down and to the right. `UNLIT SCREEN` draws the game that way. It's softer on the eyes than bright white, and it pairs well with `GBA COLORS` and the `LCD` filter. Off by default.

On Windows and Linux, `UNLIT SCREEN` is under `FILTER` in the companion's `SETTINGS` and in `SETTINGS` > `DISPLAY OPTIONS`, for Game Boy and GBA games. Any `FILTER` draws over it, and it works under every `SHADER`, a preset too.

### On the companion too

`ON COMPANION` (on by default) puts the same `FILTER` and `COLORS` `HANDHELD` (not the other colours, nor `UNLIT SCREEN`) over the companion screen and the status bar, so both screens match. The grid is sized to the game's pixels, so the lines line up with the top screen's. This needs Android 13 or newer; on older devices the companion keeps its plain look. A DS game's touch screen is part of the game, so it gets `FILTER` and `GBA COLORS` either way (Android 13 and newer).

## Overlay: a frame around the game

`OVERLAY` draws a frame around the game, filling the space a 3:2 picture leaves. Ropeaway has two of its own:

- `STICKER`: the look's sage with a soft dot grid, and a cream card with a thick ink outline round the screen. If you had PokeDaisy's old blue `DAISY` frame on, you get this one.
- `BEZEL`: a plain dark surround.

They're drawn at the game's own pixel size and the game is shown at a whole-number scale inside them, so everything stays crisp (the game is a little smaller than without a frame).

![The game inside the STICKER frame: a sage border with a soft dot pattern and a cream card with an ink outline round the screen](shots/overlay-sticker.png)

### Your own RetroArch overlays

If you already use overlays in RetroArch, you can bring them over. On the top screen, open Settings > `OVERLAY` and tap `IMPORT FILE`. You can pick:

- a RetroArch overlay `.cfg` together with its PNG image,
- a `.zip` with overlays in it,
- or any PNG with a see-through hole where the screen goes.

Ropeaway finds where the game goes from the `.cfg`, or from the see-through part of the PNG. A PNG with no hole is used as a background behind the game. If a `.cfg` arrives without its picture, it asks you to `PICK THE IMAGE`. A pack with both landscape and portrait versions uses whichever fits the screen.

Imported overlays are listed under `IMPORTED`. Tap one to use it, or use `REMOVE` to delete them. Once imported, you can pick them from the companion's `OVERLAY` list too.

![The OVERLAY page: NONE, DAISY and BEZEL under BUILT-IN, an IMPORTED list, and the IMPORT FILE button](shots/settings-overlay.png)

> [!NOTE]
> Ropeaway doesn't ship or link any third-party overlays. Most console borders carry the console maker's logo, so bring the ones you already have.

Overlays are switched off on a phone held upright, where the game sits across the top. With `STRETCH`, the game fills the overlay's screen area.

## Dark mode

`DARK MODE` turns the app's white and grey windows into dark slate ones with light text, on both screens at once. Nice at night or in a dim room. Each tap on the row moves to the next choice, so you see each one right away:

- `OFF`: the light windows (the default).
- `ON`: always dark.
- `AUTO`: follows your device's dark theme setting.

The game's own art stays as it is: party slots, the map, the trainer card and battle buttons keep the game's colours. Backgrounds dim behind them.

## Menu scale

`MENU SCALE` makes the home screen, the menus and Settings bigger or smaller, from `90%` to `150%`. `100%` is the usual size, and on a phone that is already a little larger than it used to be. The change shows at once. When a big scale leaves too little room, the game's card stacks its cover over its name and its buttons in two rows, so nothing is cut off. The Windows and Linux program has the same setting, under `SCREEN` > `DISPLAY OPTIONS`.

## Font type

`FONT TYPE` sets the letters the companion uses. `PIXEL` is the usual pixel font. `CLEAN` is a smooth font made to be easy to read: pick it if the summary, the moves or the type chips are hard to make out. It covers the companion and a Pokémon's summary opened over the game, and the change shows at once. On Windows and Linux the same choice is `CLEAN` under `MY LOOK` > `FONT TYPE`.

## Shelf look

`SHELF LOOK` picks how Home's shelves show your games. `COVERS` (the default) shows each game's box art. `CARTRIDGES` stands each game on a wooden plank as its console's cartridge, with its box art as the label: a tall cart for Game Boy games, a wide one for Game Boy Advance games, a small card for DS and 3DS games and a disc for PC fan games. `Grid` and `List` stay as they are. The Windows and Linux program has the same setting, under `SCREEN`.

## Theme

`THEME` gives the whole app a colour scheme: the library, Settings, setup and the companion while you play, on both screens at once. It works like `DARK MODE`: the windows take the theme's colour, the values in the lists take its accent, and the backdrop behind them gets its own colours. You can pick it in the top screen's Settings or in the companion's SETTINGS, under SCREEN, and use it with `DARK MODE` on or off.

- `STICKER` (the default), `HANDHELD` and `NIGHT TRAIL`: Ropeaway's own looks, the same as on Windows. `STICKER` is cream cards with thick ink outlines on sage, `HANDHELD` a purple shell around a green screen, and `NIGHT TRAIL` dim and warm for a dark room. With one of them the library opens on `HOME` (see [Your game library](library.md#home)). First time setup asks you to pick one in `PICK A LOOK`.
The older colour and holiday themes are gone; if you wore one, you wear `STICKER` now. Ropeaway will add its own.

The game's own art stays as it is: party slots, the map, the trainer card and type colours keep the game's look. Behind them, the game's backdrop takes a soft wash of the theme's colour.

![The THEME pick-list in Settings with the three looks](shots/settings-theme.png)

## My look

`MY LOOK` (in Settings, under `THEME`) puts your own pictures and themes in Ropeaway, as on Windows:

- **`APP BACKGROUND`**: a picture behind Home, its menus and Settings. `CHOOSE A PICTURE` picks one from your device; `REMOVE PICTURE` takes it away. `DEFAULT` hides it and `PICTURE` shows it again, so you can keep a picture without wearing it.
- **`COMPANION BACKGROUND`**: a picture behind the companion's tabs while you play. `DEFAULT` is the game's own backdrop, `PICTURE` one you chose for it, and `SAME AS APP` the app's picture there too.

PNG, JPEG, GIF and BMP pictures work, from 16 pixels a side up to 8192, and up to 40 MB. The app keeps its own copy, so the file you picked can move or go. Each picture fills its place, cut to its shape from the middle, and in `DARK MODE` it shows a little darker so the windows over it stay easy to read.

`MY THEMES` makes themes of your own, which then sit in the `THEME` list after the three looks:

- **`CREATE A THEME`** starts one named `MY THEME` in the colour of the theme you're wearing, wears it, and opens it.
- **`ADD A THEME`** takes a theme file someone shared (a `.json` file of up to 16 KB), checks it, keeps it and wears it. Files from the Windows version work here too.
- Each theme of yours has a row (`WORN` on the one you're wearing). Open it for `COLOR`, `WINDOW TINT` (how much the windows take the colour), `WEAR IT`, `EXPORT` (saves its file to share it or take it to Windows) and `DELETE THEME`.

You can keep 7 themes of your own. Home and the other Ropeaway pages keep the look you made the theme from; the windows and the companion take its colour. `MY FONTS` has `FONT TYPE` (see [Font type](#font-type)); your own font files aren't on Android yet.

## Customize

`CUSTOMIZE` (in Settings, under `THEME`) walks you through how Ropeaway looks, one question a page, as on Windows. Each page shows its choices with `ON` beside the one you have, and every pick shows at once, so you see it before you go on. `NEXT` moves to the next page, and B steps back.

1. `THEME`: the three looks and any themes of your own.
2. `DARK MODE`.
3. `FONT TYPE`: the pixel letters or `CLEAN`.
4. `MENU SCALE`: how big Home and the menus are.
5. `APP BACKGROUND`: none, your picture, or a new one.
6. `COMPANION BACKGROUND`: the game's own, your picture, or the app's.

The last page, `ALL SET`, lists what you changed, each with what it was. `KEEP IT` keeps it all; `UNDO ALL` puts everything back as it was when you started.

![CUSTOMIZE's first page and ALL SET](shots/android-customize.png)

## FPS / CPU

`FPS / CPU` shows a small readout in the game's top-left corner: how many frames the game ran in the last second and how much of the CPU Ropeaway is using. It should read about 60 at normal speed.

Tap the readout to open a longer panel with frame times, late frames, the screen's refresh and pacing, audio underruns, battery temperature, thermal state and memory. It's useful when a game feels choppy; see [Troubleshooting](troubleshooting.md#the-game-feels-choppy-or-the-device-runs-hot).

## Light companion for slow devices

On a slower handheld, the companion can keep the device so busy that your button presses reach the game late: you press a button and nothing happens for a moment, often right after `FIGHT` while the companion draws your moves. `LIGHT COMPANION` makes the companion easier on the device:

- it redraws only when something it shows has changed, and at most twice a second (a battle's menu changing still shows at once);
- its animations are off: the bouncing party icons, the blinking map cursor, sliding tabs and the battle buttons' fade;
- `ON COMPANION` under `SHADERS` is off, so no filter is drawn over the companion.

`AUTO`, the default, turns it on by itself on a device that looks slow, and on any device once your buttons have come late a few times, which it remembers from then on. The line under the setting says what `AUTO` decided. `ON` and `OFF` choose for yourself.

## Other screen settings

- `SWAP SCREENS` (devices with two screens) puts the game on the second screen and the companion on the main one, for devices whose main display is the bottom one. See [Devices](devices.md).
- `COMPANION` (single-screen devices held upright) puts the companion `AT BOTTOM` of the screen or `UNDER GAME`. See [Devices](devices.md).

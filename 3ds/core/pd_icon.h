// The party menu's Pokémon icons, read from the player's ROM like the app's
// DecompIconSource: gMonIconTable[species] -> 4bpp tiles (32x64, two frames;
// the first is used), gMonIconPaletteIndices[species] -> one of
// gMonIconPaletteTable's 16-colour palettes. Nothing bundled.
#ifndef PD_ICON_H
#define PD_ICON_H

#include <stdbool.h>

#include "pd_canvas.h"
#include "pd_game.h"

#define PD_ICON 32

// Borrowed icon pixels, 0xFF000000 transparent. Use before the next icon lookup.
const uint32_t* pd_mon_icon_pixels(const struct pd_game* g, int species, bool shiny);

// Draws species' icon with its top-left at (x, y); faded = a fainted Pokémon
// (35% over what's behind it, like the app's FOE TEAM). False, drawing
// nothing, when the game's icon tables aren't known or don't decode.
bool pd_draw_mon_icon(struct pd_canvas* c, const struct pd_game* g, int species, int x, int y, bool faded);
// The same, `scale` canvas pixels a pixel (PD_ICON * scale square).
// In its shiny colours when shiny (the app's DecompIconSource.getShiny); the normal icon where the ROM has none.
bool pd_draw_mon_icon_shiny(struct pd_canvas* c, const struct pd_game* g, int species, bool shiny, int x, int y, int scale,
                            bool faded);
bool pd_draw_mon_icon_scaled(struct pd_canvas* c, const struct pd_game* g, int species, int x, int y, int scale,
                             bool faded);

// A host that draws the icons itself, sharper (the desktop's wings at 4K, smoothed with xBRZ): while pd_icon_marks is
// set, a Pokemon icon drawn at scale 1 is noted there, with its pixels (0xFF000000 clear) and what was under it, and
// left out of the canvas. The host draws it over the canvas afterwards, then puts back on top of it whatever the canvas
// drew over the icon later (the held item mark): the pixels in the icon's square that differ from `under`. Once
// pd_icon_mark_cap marks are taken, icons draw into the canvas as usual.
struct pd_icon_mark {
    int x, y;                             // canvas pixels, the icon's top-left
    int cx0, cy0, cx1, cy1;               // the canvas's clip when it was drawn
    bool faded;                           // 35% over what's behind it
    uint32_t px[PD_ICON * PD_ICON];       // the icon, CLEAR (0xFF000000) where see-through
    uint32_t under[PD_ICON * PD_ICON];    // the canvas under it before (0xFF000000 outside the canvas)
};
extern struct pd_icon_mark* pd_icon_marks;
extern int pd_icon_mark_cap, pd_icon_mark_count;

// An item's bag icon (24x24, from the ROM's item icon table) with its top-left at (x, y); faded = dimmed (45%).
#define PD_ITEM_ICON 24
bool pd_draw_item_icon(struct pd_canvas* c, const struct pd_game* g, int item, int x, int y, bool faded);
// Ruby and Sapphire (and their hacks, such as Light Platinum) have no bag icons: items 1..PD_BORROWED_ITEMS, the same in
// every Gen 3 game, are drawn from a retail Emerald / FireRed / LeafGreen [rom] the player has instead. Decodes them
// once (the ROM can be freed after); returns how many, 0 if [rom] isn't one pd_retail_item_icon_table knows.
#define PD_BORROWED_ITEMS 348
int pd_item_icons_borrow(const uint8_t* rom, size_t size);
bool pd_item_icons_borrowed(void);
// Whether [g] is a game with no bag icons of its own: Ruby / Sapphire by game code (any language), or a cart whose
// table sits at its retail address with every item pointing at one picture (pd_item_icons_blanked: Crown).
bool pd_item_icons_need_borrow(const struct pd_game* g);
bool pd_item_icons_blanked(const uint8_t* rom, size_t size);
// A plain Poke Ball, 20x20 (pd_ui_party.c), for a game without item icons.
void pd_draw_party_ball(struct pd_canvas* c, int x, int y);

#endif

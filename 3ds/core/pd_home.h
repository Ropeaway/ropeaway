// Where everything on the HOME tab goes: the app's HomeLayouts (HomeLayout.kt), ported. Pure, so linux/test_home.c can
// check every companion size. Units are the canvas's pixels of the tab's own room (under HOME's status bar). The shape
// follows the room, never a device:
// - COMPACT: a short room: the party a column of six small slots, the map beside it, small cards one line each, the
//   shortcuts icons alone.
// - STANDARD: the party on the left, the map top right, small cards under it.
// - WIDE: past PD_HOME_WIDE_ASPECT: party, map, a column of small cards.
// - TALL: taller than wide: the map across the top, the party under it, the small cards two to a row.
// Small cards follow the player's order, each at the biggest form that fits (BOX, else LINE); what doesn't fit is
// left out (dropped), never cut. Nothing scrolls.
#ifndef PD_HOME_H
#define PD_HOME_H

#include <stdbool.h>

enum pd_home_shape { PD_HOME_COMPACT, PD_HOME_STANDARD, PD_HOME_WIDE, PD_HOME_TALL };
enum pd_home_form { PD_HOME_BOX, PD_HOME_LINE };

// A place on the tab; w 0 = not placed.
struct pd_home_box { float x, y, w, h; };

// A small card where it went: its PD_HOME_CARD_* bit, its box and form.
struct pd_home_placed {
    int card;
    struct pd_home_box box;
    int form;
};

struct pd_home_layout {
    int shape;
    struct pd_home_box party, map, shortcuts;
    int partyColumns;  // the party's grid: columns of slots (rows = 6 / columns, rounded up)
    bool partyMini;    // each slot one row: icon, level, HP (no name)
    struct pd_home_placed cards[3];
    int cardCount;
    int shortcutCount; // how many of the shortcuts fit ...
    bool shortcutLabels; // ... whether their names show ...
    float shortcutTileW; // ... and each tile's width (they share the tab's whole width)
    int dropped;       // PD_HOME_CARD_* bits of the cards left out
};

// The text's line heights: the main text's and the secondary text's.
struct pd_home_text { float line, small; };

#define PD_HOME_GAP 4.0f
#define PD_HOME_EDGE 0.0f
#define PD_HOME_FRAME 6.0f // a window's frame and padding, each side
#define PD_HOME_WIDE_ASPECT 1.7f
#define PD_HOME_WIDE_MIN_W 520.0f
#define PD_HOME_COMPACT_MAX_H 230.0f
#define PD_HOME_ICON 24.0f
#define PD_HOME_SLOT_MIN_W 84.0f
#define PD_HOME_MINI_SLOT_MIN_H 16.0f
#define PD_HOME_MAP_MIN_W 64.0f
#define PD_HOME_MAP_MIN_H 48.0f
#define PD_HOME_CARD_MIN_W 96.0f
#define PD_HOME_TILE_MIN_W 44.0f
#define PD_HOME_TILE_MIN_W_ICON 26.0f
#define PD_HOME_TILE_ICON 16.0f
#define PD_HOME_SLOT_GAP 3.0f

// A named slot's height: the name over the level and HP bar, beside the icon.
float pd_home_slot_height(struct pd_home_text t);
// A card's height as a form (a MAP among the small cards is its name's line).
float pd_home_card_height(int card, int form, struct pd_home_text t);
float pd_home_shortcut_height(bool labels, struct pd_home_text t);
// A slot's height in a party box with that many columns.
float pd_home_slot_height_in(struct pd_home_box box, int columns);

// The layout for a tab w x h big. shortRoom = a short companion; cards = the PD_HOME_CARD_* bits that have something
// to show; shortcuts = how many shortcuts there are; mapPicture false = the game has no map to draw, so MAP is the
// place's name, one line among the small cards.
void pd_home_layout(float w, float h, bool shortRoom, int cards, int shortcuts, struct pd_home_text t, bool mapPicture,
                    struct pd_home_layout* out);

#endif

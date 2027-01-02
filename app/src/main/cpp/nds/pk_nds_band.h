// ONE SCREEN's battle band and X menu panel for a DS game, made by the desktop's own code (linux/dsperate/ds_band.h, laid
// out as FullDex's one-screen view), so the Android app shows the same buttons in the same places. A band goes to the app
// as a list of numbers (companion/ui/DsBand.kt reads it):
//   the places that take a press: how many, then for each its box in the window and its button on the touch screen
//     (x, y, w, h, x, y, w, h; a place that isn't there has w 0);
//   the panel under the buttons: x, y, w, h, colour, 1 with a border;
//   the pictures: how many, then for each the place it shows (-1: only a picture), x, y, w, h, its own w and h, its
//     PK_NDS_BAND_* bits, its outline's colour, and its pixels (ARGB).
#pragma once
#include <cstdint>
#include <vector>

struct PkNdsFieldGame;
struct DsPieceGame;

enum { PK_NDS_BAND_COMMANDS = 1, PK_NDS_BAND_MOVES = 2, PK_NDS_BAND_MENU = 3, PK_NDS_BAND_EDGE = 4 };
// What a game's touch screen has for the picture before the overworld (linux/dsperate/ds_start.h).
enum { PK_NDS_START_NONE = 0, PK_NDS_START_CHOICE = 4, PK_NDS_START_NAME = 5 };
enum { PK_NDS_BAND_SHADED = 1, PK_NDS_BAND_RING = 2, PK_NDS_BAND_BRACKETS = 4, PK_NDS_BAND_CARD = 8 };

// What a game's bands are cut from: Gen 4's battle buttons, HeartGold / SoulSilver's X menu, or Gen 5's of both.
struct PkNdsBandGame {
    const DsPieceGame* battle = nullptr;
    const DsPieceGame* menu = nullptr;
    const DsPieceGame* start = nullptr;   // the intro's choices
    bool gen5 = false, sequel = false, names = false;   // names: its name keyboard is known
    bool any() const { return battle || menu || gen5; }
};
PkNdsBandGame pk_nds_band_game(const PkNdsFieldGame* field, const PkNdsFieldGame* battleField, const char code[4]);

struct PkNdsBandAsk {
    int what = 0;                 // PK_NDS_BAND_COMMANDS / MOVES / MENU
    int x = 0, y = 0, w = 0, h = 0;   // the top screen in the window
    int windowW = 0;              // the window's width
    int right = 0;                // the picture's right edge (the window's with EXPAND)
    int chosen = -1;              // the place the controller is on (Gen 5's cursor is the game's own)
};

// Where the battle's message ends on the top screen (ARGB): all Gen 5's band takes from it.
int pk_nds_band_message_end(const uint32_t* top);
// The X menu's buttons are on the touch screen now (ARGB pixels).
bool pk_nds_band_menu_drawn(const PkNdsBandGame& game, const uint32_t* touch);
// The band for ask, from both screens (ARGB); empty when its buttons aren't on the touch screen.
void pk_nds_band_make(const PkNdsBandGame& game, const PkNdsBandAsk& ask, const uint32_t* top, const uint32_t* touch,
    std::vector<int32_t>& out);

// ONE SCREEN from the title on, and MENU AT THE EDGE: what runs from frame to frame (linux/dsperate/ds_start.h). One game
// at a time, on the emu thread.
struct PkNdsBandFrame {
    bool before = false;       // the field isn't there yet: the title, the main menu, the intro
    bool battle = false;
    bool xmenu = false;        // Gen 5's X menu runs
    bool asked = false;        // the game wants its touch screen (a name asked for from the field)
    bool field = false;        // the overworld is on screen
};
void pk_nds_band_reset(void);
// After a frame, from both screens (ARGB). Whether the touch screen is what there is to see, before the overworld.
bool pk_nds_band_frame(const PkNdsBandGame& game, const PkNdsBandFrame& now, const uint32_t* top, const uint32_t* touch);
// The frame needs its screens' pixels (pk_nds_band_frame does nothing with them otherwise).
bool pk_nds_band_looks(const PkNdsBandGame& game, const PkNdsBandFrame& now);
// PK_NDS_START_*: what the last frame had.
int pk_nds_band_start(void);
// Before a frame: the game's keys (changed), and true with a touch at (x, y) to make.
bool pk_nds_band_keys(const PkNdsBandGame& game, uint32_t& keys, int& x, int& y);
// The edge column: 0 the game has none, 1 it has one, 2 a press is on its way through Gen 5's menu. press >= 0: that button.
int pk_nds_band_edge(const PkNdsBandGame& game, int press);
// Changes whenever the column would look different with the same touch screen.
int pk_nds_band_edge_look(void);

/* The QUICK MENU (the Y button): the app's QuickMenu.kt in its default RING style and GLASS look, drawn into
 * a canvas whose see-through pixels carry their alpha (the host lays it over the game). GPL-3.0. */
#ifndef POCKET_QUICK_MENU_H
#define POCKET_QUICK_MENU_H
#include "pd_canvas.h"
#include "pd_game.h"
#include <stdbool.h>

/* In pd_ui.h's enum pd_quick_action order (QUICK MENU > ACTIONS keeps a bit each): new ones go on the end. */
enum quick_action { QUICK_PC, QUICK_FLY, QUICK_REPEL, QUICK_BIKE, QUICK_WILD, QUICK_SAVE_STATE, QUICK_LOAD_STATE, QUICK_FF, QUICK_COMPANION, QUICK_HUD,
                    QUICK_REWIND, QUICK_SLOW, QUICK_SCREENSHOT, QUICK_PARTY, QUICK_BAG, QUICK_MAP, QUICK_GUIDE, QUICK_MUTE,
                    QUICK_FLASH, QUICK_ROD, QUICK_HEAL, QUICK_COUNT };
/* QUICK_HUD: the HUD cursor (the libretro core, which has no hotkey of its own to reach it). QUICK_REWIND: about five
 * seconds back. QUICK_SLOW: SLOW SPEED on or off. QUICK_SCREENSHOT: as the hotkey. QUICK_PARTY .. QUICK_GUIDE: the
 * companion at that tab. QUICK_FLASH: the field move (flash.h), QUICK_ROD: the bag's best rod, as SELECT uses it.
 * QUICK_HEAL: the whole party healed, asked first (field_items.h's heal_party). */

struct quick_item {
  enum quick_action action;
  bool off;          // WILD ENCOUNTERS switched off: an OFF tag (QuickTile's)
  bool lit;          // FF / SLOW running, MUTE on
  const char *why;   // why it can't run now (dimmed), or NULL
  int species;       // FLY's icon: the Pokémon that would carry the player (0 = none)
  int item;          // REPEL's / BIKE's / ROD's icon: the bag's own item (0 = none)
  const char *label; // in place of the action's name (BIKE's GET OFF while riding), or NULL
};

/* What a canvas pixel holds where nothing was drawn (fully see-through). */
#define QUICK_CLEAR 0x00FF00FFu

/* Draws the ring (n tiles, sel highlighted) and the middle's hint over QUICK_CLEAR; returns false if it
 * doesn't fit the canvas. No tiles at all: a line saying where to pick some. */
bool quick_draw(struct pd_canvas *c, const struct pd_game *g, const struct quick_item *items, int n, int sel);
/* FLY's places / REPEL's kinds (QuickMenu.kt's PickList): a titled list over QUICK_CLEAR, row sel highlighted,
 * scrolled to keep it in view. */
void quick_list_draw(struct pd_canvas *c, const char *title, const char *const *rows, int n, int sel);
/* The tile a D-pad press (dx, dy: -1 / 0 / 1) moves to from sel: the nearest one that way round the ring. */
int quick_step(int n, int sel, int dx, int dy, int w, int h);
/* RING (default) or GRID layout for the next draw / step (settings.quickGrid). */
void quick_set_grid(bool grid);

/* How far out the left stick has to be before it aims (QuickMenuState.AIM_DEAD), of its full throw. */
#define QUICK_AIM_DEAD 0.5f
/* The left stick on the RING (QuickMenuState.aim): x right, y down, each -1..1. The tile that way, round the ring as a
 * w x h canvas lays it out (the first at the top, clockwise; an oval spaces them unevenly, so by where each one sits);
 * -1 inside the dead zone. */
int quick_aim(int n, float x, float y, int w, int h);

/* OPEN (settings.quickHold): PRESS opens and closes the menu on the button's press; HOLD shows it while the button is
 * held and runs the aimed tile as it's let go. The button's state, the stick and the D-pad go in; what to do comes
 * out. The host runs the tile, and opens its list (FLY's places, REPEL's kinds) as A would. */
struct quick_wheel {
  bool open;     // the menu is up
  bool held;     // HOLD: opened by the button, which is still down
  bool aimed;    // HOLD: the stick or the D-pad picked sel since it opened (letting go runs it)
  bool stickOut; // the stick is past the dead zone (it aims, the D-pad's steps from it are ignored)
  bool listing;  // a list is up (FLY's places, REPEL's kinds): letting go leaves it for A and B
  int sel;       // the highlighted tile
};
enum quick_do {
  QUICK_DO_NOTHING,
  QUICK_DO_OPEN,  // it opened
  QUICK_DO_CLOSE, // it closed with nothing run
  QUICK_DO_RUN,   // run tile sel (open stays true when that tile opens a list)
};
/* The quick menu button went down (down) or up (!down). selList: tile sel opens a list rather than running, so HOLD's
 * release leaves the menu up on it. */
enum quick_do quick_wheel_button(struct quick_wheel *q, bool hold, bool down, bool selList);
/* The left stick this frame (x right, y down, -1..1) on n tiles: aims on the RING. True = sel changed. */
bool quick_wheel_stick(struct quick_wheel *q, float x, float y, int n, int w, int h);
/* A D-pad press (dx, dy) on n tiles: steps as quick_step does and counts as an aim. True = sel changed. */
bool quick_wheel_step(struct quick_wheel *q, int n, int dx, int dy, int w, int h);

/* Which actions show (QUICK MENU > ACTIONS): hidden is settings.quickHidden. The host still leaves out the ones the
 * game can't do. */
bool quick_action_shown(int hidden, enum quick_action a);
/* The tiles to show, in ACTIONS' order (pd_ui.h's PD_QUICK_ORDER): the ones this game offers (has[a], its tile in
 * all[a]) that the player keeps. Returns how many went into out. */
int quick_pick(const struct quick_item all[QUICK_COUNT], const bool has[QUICK_COUNT], int hidden,
               struct quick_item out[QUICK_COUNT]);

/* The tile (quick_draw) or list row (quick_list_draw) the last draw put under (x, y), canvas pixels; -1 = none. */
int quick_hit(int x, int y);
int quick_list_hit(int x, int y);
const char *quick_label(enum quick_action a);
/* Pixel art shared with the HUD's buttons, a character a pixel ('.' clear), NULL-terminated. */
extern const char *const quick_icon_pc[], *const quick_icon_grass[], *const quick_icon_companion[];
extern const char *const quick_icon_repel[], *const quick_icon_heal[];
/* quick_icon_heal's colours, for its K, P, H and W. */
extern const uint32_t quick_heal_colors[4];
/* After drawing: every pixel opaque but the clear ones and the glass's own alpha. */
void quick_finish(struct pd_canvas *c);
#endif

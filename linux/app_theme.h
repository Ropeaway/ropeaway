/* GPL-3.0, see ../NOTICE. APP THEME: how the desktop app itself looks, outside a game. CLASSIC is the grid of tiles
 * the app always had; the others bring their own layout for the game list (game_grid.h) and their own windows for the
 * app's menus (SETTINGS and its pickers):
 *  - SHOWCASE: a couch console's full-screen home. Dark first, the picked game's name large over a glow in its
 *    system's colour, one row of covers that slides sideways, a white focus.
 *  - CAROUSEL: a handheld console's home, drawn our own way. One row of square tiles with a teal ring round the
 *    picked one, its name under the row, the clock at the top and the buttons as rounded icon keys at the foot.
 *  - RETRO: a 16-bit menu. Blue windows with a white rim (cream paper in light mode), the games as a list with an
 *    arrow cursor beside the picked game's art, faint scanlines over it all.
 * Every theme has a light and a dark side: DARK MODE still picks. Names and art are the app's own (no console
 * maker's look, marks or sounds). STICKER, HANDHELD and NIGHT TRAIL are Ropeaway's own: GET STARTED offers them
 * first. */
#ifndef POCKET_APP_THEME_H
#define POCKET_APP_THEME_H
#include <stdbool.h>
#include <stdint.h>

enum {
  APP_THEME_CLASSIC,
  APP_THEME_SHOWCASE,
  APP_THEME_CAROUSEL,
  APP_THEME_RETRO,
  // Ropeaway's own looks (the redesign's three directions), each drawn in one of the layouts above:
  APP_THEME_STICKER,  // cream and sage, thick ink rims, a red focus: SHOWCASE's big name over a row of covers
  APP_THEME_HANDHELD, // a purple shell round LCD-green windows with dark ink: RETRO's list beside the art
  APP_THEME_NIGHT,    // NIGHT TRAIL: a dim warm near-black, soft tan text, an amber focus, for a dark room
  APP_THEMES
};
/* The game list's shape: CLASSIC's grid, a sideways row (SHOWCASE, CAROUSEL) or a list beside the art (RETRO). */
enum { APP_LAYOUT_GRID, APP_LAYOUT_SHELF, APP_LAYOUT_LIST };

struct app_palette {
  uint32_t page, pageLow; // the page: a fade from the top colour to the bottom one
  uint32_t tile, tileEdge; // a button's or a tile's fill and rim
  uint32_t window, windowLow, rim, rimInner; // RETRO's windows: a fade, a light rim and a dark line inside it
  uint32_t text, muted;
  uint32_t accent, onAccent; // the focus's fill and the text on it
  uint32_t ring;             // the ring round a focused tile
};

struct app_theme {
  int id;
  const char *name;
  int layout;     // APP_LAYOUT_*
  bool clock;     // the time (and the battery, where there is one) at the top
  bool scanlines; // every other canvas row a little darker
  bool barBelow;  // the bar's buttons sit along the foot as icon keys (else across the top)
  struct app_palette pal[2]; // light, dark
  int style; // the APP_THEME_* whose drawing (tabs, rims, windows) it borrows: its own id for the first four
};

extern const struct app_theme app_themes[APP_THEMES];
/* The theme for an id (CLASSIC for one out of range). */
const struct app_theme *app_theme_get(int id);
const char *app_theme_name(int id);
/* The app's menus in the theme's windows: call after pd_look_apply(NULL, ...) (the library's look). CLASSIC leaves
 * THEME's windows as they are. */
void app_theme_menus(int id);
#endif

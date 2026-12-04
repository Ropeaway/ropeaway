/* GPL-3.0, see ../NOTICE. What the grid (game_grid.c) and APP THEME's other layouts (game_grid_themed.c) share. */
#ifndef POCKET_GAME_GRID_PARTS_H
#define POCKET_GAME_GRID_PARTS_H
#include <stdbool.h>
#include <stdint.h>

#include "game_grid.h"

const char *game_grid_system_name(int sys);
uint32_t game_grid_system_color(int sys);
/* A name in at most `most` lines of width w (the break that makes the longest line shortest); starts[] / ends[] index
 * name. Returns the lines. */
int game_grid_wrap(const char *name, int w, int most, int starts[3], int ends[3]);
/* The app's daisy, 16 x 16 at (x, y); its width. */
int game_grid_logo(struct pd_canvas *c, int x, int y);
/* DARK MODE's switch, 12 x 12: a moon or a sun. */
void game_grid_icon(struct pd_canvas *c, int x, int y, bool moon, uint32_t ink);

void game_grid_themed_draw(struct game_grid *g, struct pd_canvas *c);
void game_grid_themed_move(struct game_grid *g, int dx, int dy);
void game_grid_themed_scroll(struct game_grid *g, int d);
int game_grid_themed_tile_at(const struct game_grid *g, int x, int y);
#endif

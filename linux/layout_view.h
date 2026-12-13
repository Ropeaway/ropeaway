/* GPL-3.0, see ../NOTICE. LAYOUT's picker (COMPANION VIEW, DS LAYOUT) in the three new looks: the layouts as tiles on
 * the UI kit, each a small drawing of where the game, the companion and the panels go, its name under it, inside the
 * card of a settings_view page drawn bare. The pixel picker's (pd_layout_pick.h) boxes, marks and taps. */
#ifndef POCKET_LAYOUT_VIEW_H
#define POCKET_LAYOUT_VIEW_H
#include <SDL.h>

#include "pd_layout_pick.h"
#include "ui_kit.h"

struct layout_view {
  const struct pd_layout_option *options;
  int count, current, selected, pressed; // pressed: the tile a finger is on, -1 none
  void (*cased)(char *s, bool words);    // the names in sentence case (NULL: as written)
  int scroll;                            // the first row shown, kept so the selected one shows
  int cols;                              // after a draw: tiles a row (the D-pad's UP / DOWN step this many)
  int tiles[PD_LAYOUT_OPTIONS][4];       // after a draw: each tile's place (x, y, w, h; w = 0 not shown), for taps
};

/* The tiles inside BODY (a bare settings_view's card) on a window OW x OH. */
void layout_view_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body, struct layout_view *v);
/* Tiles a row for a body this wide (before the first draw). */
int layout_view_columns(float bodyW, float em);
#endif

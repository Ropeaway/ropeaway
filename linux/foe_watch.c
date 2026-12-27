// Whether a battle's foe is on screen: see foe_watch.h. GPL-3.0, see ../NOTICE.
#include "foe_watch.h"

#include <stdlib.h>
#include <string.h>

#define OAM 0x07000000u
#define OBJ_PALETTES 0x05000200u
#define SETTLE 18 // reads the box stays put before the tag comes: the slide in is over and the new foe's kinds are read
#define AWAY 60   // reads the foe may be missing under its box: a hit's blink, or a move's animation that redraws it
#define NO_BOX 30 // reads of an open menu with no box ever seen: this game draws its battle another way

struct view {
  bool box, foe;
  int x, y, light;
};

static void look_gba(pd_read_fn read, void *ctx, struct view *v) {
  uint8_t oam[1024];
  if (!read(ctx, OAM, oam, sizeof oam))
    return;
  int bx[128], by[128], bank[128], n = 0;
  for (int k = 0; k < 128; k++) {
    unsigned a0 = oam[k * 8] | oam[k * 8 + 1] << 8, a1 = oam[k * 8 + 2] | oam[k * 8 + 3] << 8;
    unsigned mode = a0 >> 8 & 3, shape = a0 >> 14;
    if (mode == 2 || a1 >> 14 != 3) // switched off, or not one of the largest sprites
      continue;
    int x = (int)(a1 & 511), y = (int)(a0 & 255);
    if (x >= 240)
      x -= 512;
    if (y >= 160)
      y -= 256;
    if (shape == 1 && mode == 0) { // 64x32
      bx[n] = x;
      by[n] = y;
      bank[n++] = oam[k * 8 + 5] >> 4;
    } else if (shape == 0) { // 64x64, twice the room when double size
      int half = mode == 3 ? 64 : 32, cx = x + half, cy = y + half;
      if (cx >= 120 && cx <= 232 && cy >= 0 && cy <= 80) // your own HP box is 64x64 too, lower down
        v->foe = true;
    }
  }
  for (int l = 0; l < n && !v->box; l++)
    for (int r = 0; r < n; r++)
      if (r != l && bx[r] == bx[l] + 64 && by[r] == by[l] && bx[l] >= -8 && bx[l] <= 40 && by[l] >= -4 && by[l] <= 32) {
        v->box = true;
        v->x = bx[l];
        v->y = by[l];
        uint8_t pal[32];
        if (read(ctx, OBJ_PALETTES + (uint32_t)bank[l] * 32, pal, sizeof pal))
          for (int c = 1; c < 16; c++) {
            int p = pal[c * 2] | pal[c * 2 + 1] << 8, sum = (p & 31) + (p >> 5 & 31) + (p >> 10 & 31);
            if (sum > v->light)
              v->light = sum;
          }
        break;
      }
}

static bool bar_tile(uint8_t t) { return t >= 0x62 && t <= 0x6d; }

static void look_gb(pd_read_fn read, void *ctx, uint32_t map, struct view *v) {
  uint8_t row[2][20];
  if (!map || !read(ctx, map + 40, row, sizeof row))
    return;
  // "HP:" (two tiles) then the bar, from the 2nd to the 4th column; the party screen's bars are further right.
  for (int x = 1; x <= 3 && !v->box; x++) {
    uint8_t a = row[0][x], b = row[0][x + 1];
    v->box = (a == 0x71 && b == 0x62) || (a == 0x60 && b == 0x61) || (a == 0x63 && b == 0x64);
    for (int k = 2; k < 8 && v->box; k++)
      v->box = bar_tile(row[0][x + k]);
  }
  v->foe = row[1][15] != 0x7f; // the middle of the foe's picture isn't blank
}

bool foe_watch_step(struct foe_watch *w, pd_read_fn read, void *ctx, uint32_t tile_map, bool menu) {
  struct view v = {0};
  if (tile_map == FOE_WATCH_GBA)
    look_gba(read, ctx, &v);
  else
    look_gb(read, ctx, tile_map, &v);
  w->menu = menu ? w->menu + 1 : 0;
  bool elsewhere = !w->known && w->menu >= NO_BOX; // a battle drawn another way: while its menu is open
  if (!v.box) {
    w->settled = w->away = 0;
    return elsewhere;
  }
  if (abs(v.x - w->x) > 2 || abs(v.y - w->y) > 2)
    w->settled = 0; // still sliding
  w->x = v.x;
  w->y = v.y;
  if (!w->settled && !v.foe)
    return elsewhere; // the box alone, with no foe yet
  if (w->settled < SETTLE) {
    w->light = v.light;
    if (++w->settled < SETTLE)
      return false;
    w->known = true;
  }
  w->away = v.foe ? 0 : w->away + 1;
  return w->away < AWAY && v.light * 4 >= w->light * 3;
}

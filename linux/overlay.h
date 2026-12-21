/* GPL-3.0, see ../NOTICE. OVERLAY on the desktop (SETTINGS > SCREEN > OVERLAY), the Android app's overlay/Overlays.kt:
 * a frame drawn around a GB / GBA game in the room the window leaves. Two built-in frames of the app's own (STICKER,
 * BEZEL: drawn at the game's pixel size) and the player's own RetroArch overlays: a .cfg naming PNGs (the game shown
 * through the viewport it gives, else the PNG's see-through window) or a bare PNG, kept under DATA/overlays/. None are
 * bundled: console borders carry the console maker's marks, so players bring their own. Not with EXPAND or beside the
 * companion's panels (the game has no room of its own there), as in the app.
 *
 * This file is the model (the .cfg, the window, where things go, the built-in frames' pixels, the store); main.c draws. */
#ifndef POCKET_OVERLAY_H
#define POCKET_OVERLAY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OVERLAY_LAYERS 16
#define OVERLAY_MAX 64

/* A rectangle in 0..1 of an overlay image, from its top-left (RetroArch's overlayN_viewport). */
struct overlay_vp {
  float x, y, w, h;
};
struct overlay_layer {
  char image[260];
  bool hasViewport;
  struct overlay_vp viewport;
  int w, h; // the PNG's size (overlay_list), 0 unknown
};
/* "x,y,w,h", each in 0..1 and inside the image. */
bool overlay_vp_parse(const char *s, struct overlay_vp *out);
/* A RetroArch .cfg's overlays (their images as written, '\' as '/'); how many (at most MAX). */
int overlay_cfg_parse(const char *text, struct overlay_layer *out, int max);

/* The see-through window of an ARGB image (alpha in the top byte): the clear region round the centre, if it's big and
 * square enough to be a screen. */
bool overlay_window_find(const uint32_t *argb, int w, int h, struct overlay_vp *out);

struct overlay_box {
  float x, y, w, h;
};
/* Where an IMG_W x IMG_H overlay (with its WINDOW, or NULL: a background) and a GAME_W x GAME_H game go on a VIEW_W x
 * VIEW_H view: the overlay fitted (filling the view when their shapes nearly match) or at exactly SCALE view pixels a
 * pixel (built-in frames), the game fitted in the window (filling it when within a few percent, or with STRETCH).
 * GAME's edges land on whole pixels. Returns whether the overlay goes over the game (it has a window). */
bool overlay_layout(int viewW, int viewH, int imgW, int imgH, const struct overlay_vp *window, int gameW, int gameH,
                    bool stretch, int scale, struct overlay_box *overlay, struct overlay_box *game);

enum overlay_style { OVERLAY_STICKER, OVERLAY_BEZEL };
/* A built-in frame: ARGB pixels (malloc'd) W x H, shown at SCALE view pixels each, the game in WINDOW. */
struct overlay_frame {
  uint32_t *argb;
  int w, h, scale;
  struct overlay_vp window;
};
bool overlay_builtin(int style, int viewW, int viewH, int gameW, int gameH, struct overlay_frame *out);

/* The player's overlays under ROOT/overlays: a folder each (a .cfg with its images) or a loose PNG. */
struct overlay_entry {
  char id[96];    // the folder's or the PNG's name
  char name[96];  // shown ("pokedaisy_name" in our own .cfg, else the id)
  int layers;
  struct overlay_layer layer[OVERLAY_LAYERS]; // images as paths under ROOT/overlays
};
int overlay_list(const char *root, struct overlay_entry *out, int max);
bool overlay_get(const char *root, const char *id, struct overlay_entry *out);
/* Copies a .cfg (with the images it names, from beside it) or a PNG into ROOT/overlays; its id into ID. False: not
 * one, or its images aren't there (WHY says so). */
bool overlay_import(const char *root, const char *path, char *id, size_t idSize, char *why, size_t whySize);
bool overlay_remove(const char *root, const char *id);

/* The setting's value ("" none, "STICKER", "BEZEL", "user:<id>") as shown. */
const char *overlay_label(const char *root, const char *key, char *buf, size_t size);
#endif

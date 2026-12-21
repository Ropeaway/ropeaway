/* GPL-3.0, see ../NOTICE. OVERLAY's model (overlay.h): the RetroArch .cfg, the see-through window, where the frame and
 * the game go, the built-in frames and the store. PD_OVERLAY_SHOTS=<dir> also writes what each looks like at 1920x1200
 * round a drawn stand-in for a game (no game frames here). */
#include "overlay.h"
#include "../3ds/desktop/pd_png.h"
#include "pocket_os.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failures;
#define CHECK(c)                                                                                                       \
  do {                                                                                                                 \
    if (!(c)) {                                                                                                        \
      fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c);                                                          \
      failures++;                                                                                                      \
    }                                                                                                                  \
  } while (0)
static bool near(float a, float b) { return fabsf(a - b) < 0.002f; }

/* A stand-in for a game's picture: grass, a path, trees and a small walker (RGB). */
static void game_picture(uint32_t *px, int w, int h) {
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      uint32_t c = ((x / 8 + y / 8) & 1) ? 0x78C850 : 0x70C048;
      if (x > w / 2 - 14 && x < w / 2 + 14)
        c = ((x + y) / 4 & 1) ? 0xE8D8A0 : 0xE0D098;
      int tx = x % 48, ty = y % 40;
      if (tx >= 4 && tx < 24 && ty >= 2 && ty < 22 && (x < w / 2 - 20 || x > w / 2 + 20))
        c = (tx - 14) * (tx - 14) + (ty - 10) * (ty - 10) < 90 ? 0x206830 : c;
      if (tx >= 12 && tx < 16 && ty >= 20 && ty < 28 && (x < w / 2 - 20 || x > w / 2 + 20))
        c = 0x805828;
      int mx = x - w / 2, my = y - h / 2;
      if (mx >= -5 && mx < 5 && my >= -8 && my < 8)
        c = my < -3 ? 0xE04040 : my < 3 ? 0xF8D0A8 : 0x3050C8;
      px[y * w + x] = c;
    }
}
static uint32_t blend(uint32_t under, uint32_t argb) {
  unsigned a = argb >> 24;
  if (a == 255)
    return argb & 0xFFFFFF;
  if (!a)
    return under;
  uint32_t out = 0;
  for (int s = 0; s < 24; s += 8) {
    unsigned u = under >> s & 255, o = argb >> s & 255;
    out |= ((o * a + u * (255 - a)) / 255) << s;
  }
  return out;
}
static void draw_scaled(uint32_t *view, int vw, int vh, const uint32_t *src, int sw, int sh, struct overlay_box b,
                        bool argb) {
  for (int y = (int)b.y < 0 ? 0 : (int)b.y; y < vh && y < (int)(b.y + b.h); y++)
    for (int x = (int)b.x < 0 ? 0 : (int)b.x; x < vw && x < (int)(b.x + b.w); x++) {
      int sx = (int)((x - b.x) * sw / b.w), sy = (int)((y - b.y) * sh / b.h);
      if (sx >= sw)
        sx = sw - 1;
      if (sy >= sh)
        sy = sh - 1;
      uint32_t c = src[sy * sw + sx];
      view[y * vw + x] = argb ? blend(view[y * vw + x], c) : c;
    }
}
static void shot(const char *dir, const char *name, int style, int gw, int gh) {
  enum { VW = 1920, VH = 1200 };
  uint32_t *view = calloc(VW * VH, 4), *game = malloc((size_t)gw * gh * 4);
  game_picture(game, gw, gh);
  struct overlay_box ob, gb;
  if (style < 0) {
    // NONE: the game at the largest whole scale on black, as the desktop draws it today.
    int s = VW / gw < VH / gh ? VW / gw : VH / gh;
    gb = (struct overlay_box){(float)((VW - gw * s) / 2), (float)((VH - gh * s) / 2), (float)(gw * s), (float)(gh * s)};
    draw_scaled(view, VW, VH, game, gw, gh, gb, false);
  } else {
    struct overlay_frame f;
    CHECK(overlay_builtin(style, VW, VH, gw, gh, &f));
    CHECK(overlay_layout(VW, VH, f.w, f.h, &f.window, gw, gh, false, f.scale, &ob, &gb));
    draw_scaled(view, VW, VH, game, gw, gh, gb, false);
    draw_scaled(view, VW, VH, f.argb, f.w, f.h, ob, true);
    free(f.argb);
  }
  char path[600];
  snprintf(path, sizeof path, "%s/%s.png", dir, name);
  CHECK(pd_png_write(path, VW, VH, view));
  free(view);
  free(game);
}

int main(void) {
  // The .cfg: count, images with '\' as '/', viewports in 0..1.
  const char *cfg = "overlays = 2\noverlay0_overlay = \"art\\land.png\"\noverlay0_viewport = \"0.1,0.2,0.5,0.6\"\n"
                    "overlay1_overlay = port.png\n";
  struct overlay_layer l[4];
  int n = overlay_cfg_parse(cfg, l, 4);
  CHECK(n == 2);
  CHECK(n == 2 && !strcmp(l[0].image, "art/land.png"));
  CHECK(n == 2 && l[0].hasViewport && near(l[0].viewport.x, 0.1f) && near(l[0].viewport.h, 0.6f));
  CHECK(n == 2 && !strcmp(l[1].image, "port.png") && !l[1].hasViewport);
  struct overlay_vp vp;
  CHECK(!overlay_vp_parse("0.5,0.5,0.6,0.2", &vp)); // runs off the right edge
  CHECK(!overlay_vp_parse("nope", &vp));

  // The window: a 100x80 picture with a clear 60x40 middle.
  uint32_t img[100 * 80];
  for (int i = 0; i < 100 * 80; i++)
    img[i] = 0xFF202020u;
  for (int y = 20; y < 60; y++)
    for (int x = 20; x < 80; x++)
      img[y * 100 + x] = 0;
  CHECK(overlay_window_find(img, 100, 80, &vp));
  CHECK(near(vp.x, 0.2f) && near(vp.y, 0.25f) && near(vp.w, 0.6f) && near(vp.h, 0.5f));
  for (int i = 0; i < 100 * 80; i++)
    img[i] = 0xFF202020u;
  CHECK(!overlay_window_find(img, 100, 80, &vp)); // no window: a background

  // Built-in frames: a whole scale, the game exactly at that scale and centred.
  for (int style = OVERLAY_STICKER; style <= OVERLAY_BEZEL; style++) {
    struct overlay_frame f;
    struct overlay_box ob, gb;
    CHECK(overlay_builtin(style, 1920, 1200, 240, 160, &f));
    CHECK(f.scale == 7);
    CHECK(overlay_layout(1920, 1200, f.w, f.h, &f.window, 240, 160, false, f.scale, &ob, &gb));
    CHECK(near(gb.w, 240 * 7) && near(gb.h, 160 * 7));
    CHECK(fabsf(gb.x + gb.w / 2 - 960) <= 4 && fabsf(gb.y + gb.h / 2 - 600) <= 4);
    CHECK(ob.x <= 0 && ob.y <= 0 && ob.x + ob.w >= 1920 && ob.y + ob.h >= 1200);
    // The game's own rectangle is see-through, the frame round it isn't.
    int gx = (int)lroundf(f.window.x * f.w), gy = (int)lroundf(f.window.y * f.h);
    CHECK(f.argb[(gy + 5) * f.w + gx + 5] >> 24 == 0);
    CHECK(f.argb[2 * f.w + 2] >> 24 == 255);
    free(f.argb);
  }
  // A background (no window): the game fitted to the view, under the picture.
  struct overlay_box ob, gb;
  CHECK(!overlay_layout(1920, 1080, 1920, 1080, NULL, 160, 144, false, 0, &ob, &gb));
  CHECK(near(gb.h, 1080) && near(gb.w, 1200));
  // A window close to the game's shape is filled; a far one keeps the game's shape inside it.
  struct overlay_vp w = {0.25f, 0.25f, 0.5f, 0.5f};
  CHECK(overlay_layout(1600, 1066, 1600, 1066, &w, 240, 160, false, 0, &ob, &gb));
  CHECK(near(gb.w, 800) && near(gb.h, 533));
  struct overlay_vp tall = {0.25f, 0.1f, 0.5f, 0.8f};
  CHECK(overlay_layout(1000, 1000, 1000, 1000, &tall, 240, 160, false, 0, &ob, &gb));
  CHECK(near(gb.w, 500) && fabsf(gb.h - 333) < 1.5f);

  // The store: import a PNG and a .cfg (its picture beside it), list, label, remove; refuse a missing picture.
  char root[600];
  snprintf(root, sizeof root, "%s/overlay-test-XXXXXX", pocket_temp_root());
  CHECK(pocket_mkdtemp(root) != NULL);
  char src[700], png[760], cfgPath[760], why[200], id[96];
  snprintf(src, sizeof src, "%s/src", root);
  pocket_mkdir(src);
  uint32_t px[16 * 12] = {0};
  snprintf(png, sizeof png, "%s/My_Frame.png", src);
  CHECK(pd_png_write(png, 16, 12, px));
  CHECK(overlay_import(root, png, id, sizeof id, why, sizeof why));
  CHECK(!strcmp(id, "my-frame"));
  snprintf(cfgPath, sizeof cfgPath, "%s/handheld.cfg", src);
  FILE *f = fopen(cfgPath, "w");
  fputs("overlays = 1\noverlay0_overlay = My_Frame.png\noverlay0_viewport = 0.1,0.1,0.8,0.8\n", f);
  fclose(f);
  CHECK(overlay_import(root, cfgPath, id, sizeof id, why, sizeof why));
  CHECK(!strcmp(id, "handheld"));
  f = fopen(cfgPath, "w");
  fputs("overlays = 1\noverlay0_overlay = gone.png\n", f);
  fclose(f);
  CHECK(!overlay_import(root, cfgPath, id, sizeof id, why, sizeof why));
  CHECK(strstr(why, "gone.png") != NULL);
  CHECK(!overlay_import(root, "/tmp/nothing.zip", id, sizeof id, why, sizeof why));
  static struct overlay_entry list[OVERLAY_MAX];
  n = overlay_list(root, list, OVERLAY_MAX);
  CHECK(n == 2);
  CHECK(n == 2 && list[0].layers == 1 && list[0].layer[0].hasViewport && near(list[0].layer[0].viewport.w, 0.8f));
  char label[96];
  CHECK(!strcmp(overlay_label(root, "user:handheld", label, sizeof label), "HANDHELD"));
  CHECK(!strcmp(overlay_label(root, "user:../etc", label, sizeof label), "NONE"));
  CHECK(!strcmp(overlay_label(root, "", label, sizeof label), "NONE"));
  CHECK(!strcmp(overlay_label(root, "BEZEL", label, sizeof label), "BEZEL"));
  CHECK(overlay_remove(root, "handheld"));
  CHECK(overlay_list(root, list, OVERLAY_MAX) == 1);
  CHECK(!overlay_remove(root, "../src"));

  const char *dir = getenv("PD_OVERLAY_SHOTS");
  if (dir && *dir) {
    shot(dir, "gba-none", -1, 240, 160);
    shot(dir, "gba-sticker", OVERLAY_STICKER, 240, 160);
    shot(dir, "gba-bezel", OVERLAY_BEZEL, 240, 160);
    shot(dir, "gb-sticker", OVERLAY_STICKER, 160, 144);
  }
  if (failures)
    fprintf(stderr, "%d failures\n", failures);
  else
    printf("overlay: ok\n");
  return failures ? 1 : 0;
}

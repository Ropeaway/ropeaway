/* GPL-3.0, see ../NOTICE. MY LOOK's pictures (my_look.h) and the core's side of them (pd_ui.h, pd_style.h): a
 * picture is checked before it's kept, one file a slot, decoded and drawn cropped to fill, and the settings that show
 * them skip a picture that isn't there. */
#include "my_look.h"
#include "pd_canvas.h"
#include "pd_settings.h"
#include "pd_style.h"
#include "pd_ui.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void put16(FILE *f, unsigned v) {
  fputc(v & 0xFF, f);
  fputc(v >> 8 & 0xFF, f);
}
static void put32(FILE *f, unsigned v) {
  put16(f, v & 0xFFFF);
  put16(f, v >> 16);
}

/* A 24-bit BMP W x H: its left half RGB LEFT, its right half RIGHT. */
static void write_bmp(const char *path, int w, int h, uint32_t left, uint32_t right) {
  FILE *f = fopen(path, "wb");
  assert(f);
  int row = (w * 3 + 3) & ~3;
  fputc('B', f);
  fputc('M', f);
  put32(f, 54 + (unsigned)(row * h));
  put32(f, 0);
  put32(f, 54);
  put32(f, 40);
  put32(f, (unsigned)w);
  put32(f, (unsigned)h);
  put16(f, 1);
  put16(f, 24);
  put32(f, 0);
  put32(f, (unsigned)(row * h));
  put32(f, 2835);
  put32(f, 2835);
  put32(f, 0);
  put32(f, 0);
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      uint32_t c = x < w / 2 ? left : right;
      fputc(c & 0xFF, f);
      fputc(c >> 8 & 0xFF, f);
      fputc(c >> 16 & 0xFF, f);
    }
    for (int p = w * 3; p < row; p++)
      fputc(0, f);
  }
  fclose(f);
}

static void write_text(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  assert(f);
  fputs(text, f);
  fclose(f);
}

static bool exists_in(const char *root, const char *name) {
  char path[1200];
  snprintf(path, sizeof path, "%s/look/%s", root, name);
  return pocket_exists(path);
}

static void test_store(void) {
  char root[160];
  snprintf(root, sizeof root, "%s/pd-mylook-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(root));
  char src[1100], bad[1100], tiny[1100], other[1100];
  snprintf(src, sizeof src, "%s/photo.png", root); // a BMP named .png: the kind goes by its bytes
  snprintf(bad, sizeof bad, "%s/notes.png", root);
  snprintf(tiny, sizeof tiny, "%s/tiny.bmp", root);
  snprintf(other, sizeof other, "%s/other.bmp", root);
  write_bmp(src, 40, 20, 0xFF0000, 0x0000FF);
  write_text(bad, "not a picture at all, only words in a file");
  write_bmp(tiny, 8, 8, 0x00FF00, 0x00FF00);
  write_bmp(other, 20, 40, 0x00FF00, 0x00FF00);
  my_look_forget();
  assert(my_look_pictures(root) == 0);
  assert(my_look_get(root, PD_LOOK_SLOT_APP) == NULL);

  // Turned away, with the reason, and nothing kept.
  char err[96] = "";
  assert(!my_look_add(root, PD_LOOK_SLOT_APP, bad, err, sizeof err));
  assert(strstr(err, "Not a picture"));
  assert(!my_look_add(root, PD_LOOK_SLOT_APP, tiny, err, sizeof err));
  assert(strstr(err, "too small"));
  assert(!my_look_add(root, PD_LOOK_SLOT_APP, "/nonexistent/x.png", err, sizeof err));
  assert(!my_look_add(root, PD_LOOK_SLOTS, src, err, sizeof err));
  assert(my_look_pictures(root) == 0);

  // Kept under the slot's name, by its kind.
  assert(my_look_add(root, PD_LOOK_SLOT_APP, src, err, sizeof err));
  assert(exists_in(root, "app-background.bmp"));
  assert(my_look_pictures(root) == 1u << PD_LOOK_SLOT_APP);
  const struct pd_picture *p = my_look_get(root, PD_LOOK_SLOT_APP);
  assert(p && p->w == 40 && p->h == 20 && p->px);
  assert(p->px[0] == 0xFF0000 && p->px[39] == 0x0000FF && p->px[19 * 40 + 5] == 0xFF0000);
  unsigned gen = p->gen;
  assert(my_look_get(root, PD_LOOK_SLOT_APP) == p && p->gen == gen); // decoded once

  // A picture of another kind kept before goes: one file a slot.
  char stale[1200];
  snprintf(stale, sizeof stale, "%s/look/bar-left.png", root);
  write_text(stale, "an old picture of another kind");
  my_look_forget();
  assert(my_look_pictures(root) == (1u << PD_LOOK_SLOT_APP | 1u << PD_LOOK_SLOT_LEFT_BAR));
  assert(my_look_get(root, PD_LOOK_SLOT_LEFT_BAR) == NULL); // can't be read: none shows
  assert(my_look_add(root, PD_LOOK_SLOT_LEFT_BAR, other, err, sizeof err));
  assert(exists_in(root, "bar-left.bmp") && !exists_in(root, "bar-left.png"));
  p = my_look_get(root, PD_LOOK_SLOT_LEFT_BAR);
  assert(p && p->w == 20 && p->h == 40 && p->px[0] == 0x00FF00);

  // Read from the folder again the same.
  my_look_forget();
  assert(my_look_pictures(root) == (1u << PD_LOOK_SLOT_APP | 1u << PD_LOOK_SLOT_LEFT_BAR));
  p = my_look_get(root, PD_LOOK_SLOT_APP);
  assert(p && p->w == 40 && p->gen != gen); // a new decode, a new gen

  // What the settings put where.
  struct pd_settings st;
  pd_settings_defaults(&st);
  assert(!my_look_app(root, &st) && !my_look_companion(root, &st));
  assert(!my_look_bar(root, &st, false));
  st.appBackground = PD_LOOK_BG_PICTURE;
  st.companionBackground = PD_LOOK_BG_SAME_AS_APP;
  st.sideBars = PD_SIDE_BARS_PICTURES;
  assert(my_look_app(root, &st) == my_look_get(root, PD_LOOK_SLOT_APP));
  assert(my_look_companion(root, &st) == my_look_get(root, PD_LOOK_SLOT_APP));
  assert(my_look_bar(root, &st, false) && !my_look_bar(root, &st, true));
  st.companionBackground = PD_LOOK_BG_PICTURE; // none kept for the companion
  assert(!my_look_companion(root, &st));

  // Removed: the file goes, and nothing shows.
  assert(my_look_remove(root, PD_LOOK_SLOT_APP));
  assert(!exists_in(root, "app-background.bmp"));
  assert(!my_look_remove(root, PD_LOOK_SLOT_APP));
  assert(my_look_pictures(root) == 1u << PD_LOOK_SLOT_LEFT_BAR);
  assert(!my_look_app(root, &st));
  assert(my_look_remove(root, PD_LOOK_SLOT_LEFT_BAR));
  my_look_forget();

  char look[1100];
  snprintf(look, sizeof look, "%s/look", root);
  remove(src), remove(bad), remove(tiny), remove(other);
  rmdir(look);
  assert(rmdir(root) == 0); // nothing left behind (no .part)
}

/* Cropped to fill: a wide picture on a square canvas shows its middle; dark mode lays the night over it. */
static void test_fill(void) {
  uint32_t src[4 * 2] = {0x111111, 0xFF0000, 0x00FF00, 0x222222, 0x111111, 0xFF0000, 0x00FF00, 0x222222};
  struct pd_picture pic = {4, 2, src, 1};
  uint32_t px[4 * 4];
  struct pd_canvas c;
  pd_canvas_init(&c, 4, 4, px);
  pd_picture_fill(&c, &pic, 0);
  assert(px[0] == 0xFF0000 && px[1] == 0xFF0000 && px[2] == 0x00FF00 && px[3] == 0x00FF00);
  assert(px[15] == 0x00FF00);
  pd_picture_fill(&c, &pic, 255);
  assert(px[0] == 0x0E1220);
  // The clip is kept.
  pd_canvas_init(&c, 4, 4, px);
  memset(px, 0, sizeof px);
  pd_clip(&c, 0, 0, 2, 4);
  pd_picture_fill(&c, &pic, 0);
  assert(px[0] == 0xFF0000 && px[3] == 0);
  pd_unclip(&c);
  // pd_backdrop shows the look's picture when there is one.
  memset(px, 0, sizeof px);
  pd_look_picture = &pic;
  pd_backdrop(&c);
  assert(px[0] == 0xFF0000);
  pd_look_picture = NULL;
}

/* The settings' rows step past a picture that isn't kept, and the values survive a save. */
static void test_settings(void) {
  unsigned none = 0, app = 1u << PD_LOOK_SLOT_APP, comp = 1u << PD_LOOK_SLOT_COMPANION;
  unsigned bar = 1u << PD_LOOK_SLOT_RIGHT_BAR;
  assert(pd_look_bg_next(PD_LOOK_BG_DEFAULT, none) == PD_LOOK_BG_DEFAULT);
  assert(pd_look_bg_next(PD_LOOK_BG_DEFAULT, comp) == PD_LOOK_BG_PICTURE);
  assert(pd_look_bg_next(PD_LOOK_BG_PICTURE, comp) == PD_LOOK_BG_DEFAULT);
  assert(pd_look_bg_next(PD_LOOK_BG_DEFAULT, app) == PD_LOOK_BG_SAME_AS_APP);
  assert(pd_look_bg_next(PD_LOOK_BG_PICTURE, app | comp) == PD_LOOK_BG_SAME_AS_APP);
  assert(pd_side_bars_next(PD_SIDE_BARS_DEFAULT, none) == PD_SIDE_BARS_BLACK);
  assert(pd_side_bars_next(PD_SIDE_BARS_BLACK, none) == PD_SIDE_BARS_DEFAULT);
  assert(pd_side_bars_next(PD_SIDE_BARS_BLACK, bar) == PD_SIDE_BARS_PICTURES);
  assert(pd_side_bars_next(PD_SIDE_BARS_PICTURES, bar) == PD_SIDE_BARS_DEFAULT);
  assert(!strcmp(pd_look_bg_name(PD_LOOK_BG_SAME_AS_APP), "SAME AS APP"));
  assert(!strcmp(pd_side_bars_name(PD_SIDE_BARS_PICTURES), "MY PICTURES"));

  char dir[160];
  snprintf(dir, sizeof dir, "%s/pd-mylookset-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(dir));
  char ini[1100];
  snprintf(ini, sizeof ini, "%s/settings.ini", dir);
  struct pd_settings st, back;
  pd_settings_defaults(&st);
  assert(st.appBackground == PD_LOOK_BG_DEFAULT && st.sideBars == PD_SIDE_BARS_DEFAULT);
  st.appBackground = PD_LOOK_BG_PICTURE;
  st.companionBackground = PD_LOOK_BG_SAME_AS_APP;
  st.sideBars = PD_SIDE_BARS_BLACK;
  assert(pd_settings_save(&st, ini));
  assert(pd_settings_load(&back, ini));
  assert(back.appBackground == PD_LOOK_BG_PICTURE && back.companionBackground == PD_LOOK_BG_SAME_AS_APP &&
         back.sideBars == PD_SIDE_BARS_BLACK);
  // Out of range: the default. (APP BACKGROUND has no SAME AS APP.)
  write_text(ini, "appbg=2\ncompanionbg=9\nsidebars=-1\n");
  assert(pd_settings_load(&back, ini));
  assert(back.appBackground == PD_LOOK_BG_DEFAULT && back.companionBackground == PD_LOOK_BG_DEFAULT &&
         back.sideBars == PD_SIDE_BARS_DEFAULT);
  remove(ini);
  rmdir(dir);
}

int main(void) {
  test_store();
  test_fill();
  test_settings();
  puts("my look: ok");
  return 0;
}

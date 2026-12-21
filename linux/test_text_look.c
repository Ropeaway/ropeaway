// SPDX-License-Identifier: GPL-3.0-or-later
// TEXT LOOK (text_look.h, the app's TextLook.kt): Emerald's box cut into FireRed's 18 slots, the frame's colours into
// the box palette nearest the tiles, the font and its widths into every copy, all as non-overlapping blocks with the
// CRC of the bytes under them; the art kept and loaded back; the per-game pick; MAKEOVER's row with its NEW tag.
// The graphics are made up (the scan's fingerprints need the real ones), so the scan is filled in by hand.
// PD_TEXT_LOOK_SHOTS=<dir> writes SETTINGS as PNGs to look at.
#include "text_look.h"
#include "pd_game.h"
#include "pd_new.h"
#include "pd_romart.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "pocket_os.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t pixels[320 * 240];
static int hit_id(const struct pd_ui *ui, int id) {
  for (int i = 0; i < ui->hitCount; i++)
    if (ui->hits[i].id == id)
      return i;
  return -1;
}
static void shot(const struct pd_canvas *c, const char *name) {
  const char *dir = getenv("PD_TEXT_LOOK_SHOTS");
  if (!dir || !*dir)
    return;
  char path[512];
  snprintf(path, sizeof path, "%s/%s.png", dir, name);
  static uint32_t out[320 * 240];
  for (int i = 0; i < c->w * c->h; i++)
    out[i] = c->px[i] | 0xFF000000u;
  pd_png_write(path, c->w, c->h, out);
}

int main(void) {
  assert(text_style_of_code("BPRE") == TEXT_FIRERED && text_style_of_code("BPGE") == TEXT_FIRERED);
  assert(text_style_of_code("BPEE") == TEXT_EMERALD && text_style_of_code("AXVE") < 0);
  assert(text_part_size(TEXT_FIRERED, TEXT_BOX) == 576 && text_part_size(TEXT_EMERALD, TEXT_BOX) == 448);

  // A made-up FireRed: its box at 0x1000, its palette at 0x2000 and again far off, the font twice, the widths once.
  size_t size = 0x100000;
  uint8_t *rom = malloc(size);
  assert(rom);
  for (size_t i = 0; i < size; i++)
    rom[i] = (uint8_t)(i * 31 + 7);
  struct text_scan scan;
  memset(&scan, 0, sizeof scan);
  scan.rom = rom;
  scan.size = size;
  scan.free = size;
  scan.hits[TEXT_FIRERED][TEXT_BOX][0] = 0x1000;
  scan.count[TEXT_FIRERED][TEXT_BOX] = 1;
  scan.hits[TEXT_FIRERED][TEXT_BOX_PAL][0] = 0x80000;
  scan.hits[TEXT_FIRERED][TEXT_BOX_PAL][1] = 0x2000;
  scan.count[TEXT_FIRERED][TEXT_BOX_PAL] = 2;
  scan.hits[TEXT_FIRERED][TEXT_FONT][0] = 0x10000;
  scan.hits[TEXT_FIRERED][TEXT_FONT][1] = 0x40000;
  scan.count[TEXT_FIRERED][TEXT_FONT] = 2;
  scan.hits[TEXT_FIRERED][TEXT_FONT_WIDTHS][0] = 0x60000;
  scan.count[TEXT_FIRERED][TEXT_FONT_WIDTHS] = 1;

  // Emerald's art: tile t filled with t + 1, its frame colours 0xEE, its font 0x5A, its widths 0x06.
  struct text_art art;
  memset(&art, 0, sizeof art);
  for (int p = 0; p < TEXT_PARTS; p++)
    art.part[p] = malloc(text_part_size(TEXT_EMERALD, p));
  for (int t = 0; t < 14; t++)
    memset(art.part[TEXT_BOX] + t * 32, t + 1, 32);
  memset(art.part[TEXT_BOX_PAL], 0xEE, 32);
  memset(art.part[TEXT_FONT], 0x5A, 32768);
  memset(art.part[TEXT_FONT_WIDTHS], 0x06, 512);

  struct look_patch patch;
  assert(!text_look_build(&scan, TEXT_FIRERED, TEXT_FIRERED, &art, &patch)); // its own look: nothing
  assert(text_look_build(&scan, TEXT_FIRERED, TEXT_EMERALD, &art, &patch));
  assert(patch.count == 5); // box, palette, two fonts, widths
  static const int FROM[18] = {1, 3, 4, 5, 6, 7, 9, -1, 9, 10, 7, 9, 9, 10, -1, -1, -1, -1};
  for (int k = 0; k < patch.count; k++) {
    const struct look_block *b = &patch.blocks[k];
    assert(b->crc == pd_crc32(rom + b->off, b->size));
    if (b->off == 0x1000) {
      assert(b->size == 576);
      for (int slot = 0; slot < 18; slot++)
        for (int i = 0; i < 32; i++)
          assert(b->data[slot * 32 + i] == (FROM[slot] < 0 ? rom[0x1000 + slot * 32 + i] : FROM[slot] + 1));
    } else if (b->off == 0x2000) { // the copy nearest the tiles
      assert(b->size == 32 && !memcmp(b->data, rom + 0x2000, 20));
      for (int i = 20; i < 32; i++)
        assert(b->data[i] == 0xEE);
    } else if (b->off == 0x10000 || b->off == 0x40000) {
      assert(b->size == 32768 && b->data[0] == 0x5A && b->data[32767] == 0x5A);
    } else {
      assert(b->off == 0x60000 && b->size == 512 && b->data[100] == 6);
    }
  }
  look_patch_free(&patch);
  // No font kept: the box alone.
  free(art.part[TEXT_FONT]);
  art.part[TEXT_FONT] = NULL;
  assert(text_look_build(&scan, TEXT_FIRERED, TEXT_EMERALD, &art, &patch) && patch.count == 2);
  look_patch_free(&patch);
  text_art_free(&art);
  free(rom);

  // Kept art comes back only whole (the box and its palette at least, each the right size).
  const char *root = "text_look_test_data";
  pocket_mkdir(root);
  assert(!text_art_load(root, TEXT_EMERALD, &art));

  // The pick, per game.
  look_pick_set(root, 0x1234ABCD, "text", "EMERALD");
  look_pick_set(root, 0x0BADF00D, "text", "FIRERED");
  char v[32];
  look_pick_get(root, 0x1234ABCD, "text", v, sizeof v);
  assert(!strcmp(v, "EMERALD"));
  look_pick_set(root, 0x1234ABCD, "text", "");
  look_pick_get(root, 0x1234ABCD, "text", v, sizeof v);
  assert(!*v);
  look_pick_get(root, 0x0BADF00D, "text", v, sizeof v);
  assert(!strcmp(v, "FIRERED"));

  // MAKEOVER's row: TEXT LOOK with its NEW tag flips OFF / EMERALD.
  static uint8_t gba[0x1000000];
  memcpy(gba + 0xAC, "BPRE", 4);
  struct pd_game g;
  pd_game_detect(&g, gba, sizeof gba);
  struct pd_settings st;
  pd_settings_defaults(&st);
  assert(!st.textLook);
  struct pd_ui ui;
  pd_ui_init(&ui, &st);
  struct pd_host_info host = {.batteryPct = -1};
  host.fullSettings = host.androidMenus = true;
  host.hasDayNight = host.dayNightFits = true;
  struct pd_canvas c;
  pd_canvas_init(&c, 320, 240, pixels);
  static struct pd_snapshot s;
  s.valid = true;
  s.hour = -1;
  ui.tab = PD_TAB_SETTINGS;
  pd_ui_draw(&ui, &c, &g, &s, &host);
  assert(hit_id(&ui, HIT_SETTING + SETTING_TEXT_LOOK) < 0);
  shot(&c, "text-look-before");
  host.hasTextLook = true;
  host.textLookName = "EMERALD";
  host.newWide = 1ull << (PD_NEW_TEXT_LOOK - PD_NEW_FIRST_WIDE);
  pd_ui_draw(&ui, &c, &g, &s, &host);
  shot(&c, "text-look-off");
  int k = hit_id(&ui, HIT_SETTING + SETTING_TEXT_LOOK);
  assert(k >= 0);
  struct pd_hit h = ui.hits[k];
  pd_ui_touch(&ui, h.x + h.w / 2, h.y + h.h / 2, true);
  pd_ui_touch(&ui, h.x + h.w / 2, h.y + h.h / 2, false);
  assert(st.textLook);
  pd_ui_draw(&ui, &c, &g, &s, &host);
  shot(&c, "text-look-on");
  assert(!strcmp(pd_new_key(PD_NEW_TEXT_LOOK), "textlook"));
  puts("text look ok");
  return 0;
}

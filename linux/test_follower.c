// SPDX-License-Identifier: GPL-3.0-or-later
// FOLLOWER (follower.h, mon_art.h; the app's FollowerSpecies.kt and MonArt.kt): which creature a party Pokémon is (by
// its name in the game, over a hack's own dex numbers), who walks behind the player (the lead, or with IF NO SPRITE the
// highest level one with a sprite), sprites kept from a made-up ROM laid out as Emerald Seaglass's (a 32x32 one, a
// 64x64 one cropped, a 64x64 one too big to crop left out), and MAKEOVER's rows (N/A until sprites are kept).
// PD_FOLLOWER_SHOTS=<dir> writes SETTINGS as PNGs to look at.
#include "follower.h"
#include "mon_art.h"
#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "pocket_os.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *rom;
#define ROM_SIZE 0xA00000
static uint32_t at = 0x940000; // where the made-up ROM's data goes

static void w16(uint32_t o, int v) { rom[o] = (uint8_t)v, rom[o + 1] = (uint8_t)(v >> 8); }
static void w32(uint32_t o, uint32_t v) {
  for (int i = 0; i < 4; i++)
    rom[o + i] = (uint8_t)(v >> (8 * i));
}
static uint32_t put(const void *d, size_t n) {
  uint32_t o = at;
  memcpy(rom + o, d, n);
  at = (at + (uint32_t)n + 3) & ~3u;
  return o;
}
/* LZ77 with literals only: the BIOS format any decoder reads. */
static uint32_t put_lz(const uint8_t *d, size_t n) {
  uint32_t o = at;
  rom[at++] = 0x10;
  rom[at++] = (uint8_t)n, rom[at++] = (uint8_t)(n >> 8), rom[at++] = (uint8_t)(n >> 16);
  for (size_t i = 0; i < n; i += 8) {
    rom[at++] = 0;
    for (size_t k = i; k < i + 8 && k < n; k++)
      rom[at++] = d[k];
  }
  at = (at + 3) & ~3u;
  return o;
}
#define PTR(o) (0x08000000u + (o))

/* Species N's record (Seaglass: gSpeciesInfo 0x8F0780, stride 0xD0, overworld data inline at +0xA4). */
static void mon(int n, int w, const uint8_t *frames, const uint8_t *owPal) {
  uint32_t rec = 0x8F0780 + (uint32_t)n * 0xD0, ow = rec + 0xA4;
  w16(ow, 0xFFFF);
  w16(ow + 6, 512);
  w16(ow + 8, w);
  w16(ow + 10, w);
  uint32_t sheet = put_lz(frames, (size_t)(6 * w * w / 2));
  uint32_t images[2] = {PTR(sheet), 0x200};
  w32(ow + 0x1C, PTR(put(images, sizeof images)));
  w32(rec + 0xC8, PTR(put(owPal, 32)));
  static uint8_t pic[MON_ART_PIC * 2];
  memset(pic, n, sizeof pic);
  w32(rec + 0x58, PTR(put_lz(pic, sizeof pic)));
  w32(rec + 0x60, PTR(put_lz(pic, MON_ART_PIC)));
  uint8_t pal[32];
  memset(pal, 0x22, sizeof pal);
  w32(rec + 0x68, PTR(put(pal, 32)));
}

static uint32_t pixels[320 * 240];
static int hit_id(const struct pd_ui *ui, int id) {
  for (int i = 0; i < ui->hitCount; i++)
    if (ui->hits[i].id == id)
      return i;
  return -1;
}
static void tap(struct pd_ui *ui, int id) {
  int k = hit_id(ui, id);
  assert(k >= 0);
  struct pd_hit h = ui->hits[k];
  pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, true);
  pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, false);
}
static void shot(const struct pd_canvas *c, const char *name) {
  const char *dir = getenv("PD_FOLLOWER_SHOTS");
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
  // Names, loosely.
  char k[32];
  follower_key("Nidoran\xE2\x99\x80", k, sizeof k);
  assert(!strcmp(k, "NIDORANF"));
  follower_key("Mr. Mime", k, sizeof k);
  assert(!strcmp(k, "MRMIME"));
  // The name wins over a hack's table; a form keeps the table's; a creature that isn't real gets none.
  assert(follower_national(25, "PIKACHU", true) == 25);
  assert(follower_national(188, "POOCHYENA", true) == 261);
  assert(follower_national(201, "UNOWN B", true) == 201);
  assert(follower_national(128, "TAUROS-X", true) == 128);
  assert(follower_national(150, "GLITTERPUP", true) == 0);
  assert(follower_national(150, "GLITTERPUP", false) == 150);
  static const char *const english[] = {"BULBASAUR", "IVYSAUR", "PIKACHU"};
  assert(!follower_english(english, 3));
  {
    const char *all[400];
    static char names[400][16];
    for (int i = 0; i < 400; i++) {
      snprintf(names[i], sizeof names[i], "%s", i < 160 ? (const char *[]){"BULBASAUR", "PIKACHU"}[0] : "X");
      all[i] = names[i];
    }
    assert(!follower_english(all, 400)); // the same name many times counts once
  }
  // Who walks: the lead with a sprite, else (HIGHEST LEVEL) the highest with one, else nobody.
  static bool have[MON_ART_LAST + 1];
  have[25] = have[6] = true;
  int nat[] = {150, 25, 6}, lvl[] = {50, 12, 30};
  assert(follower_pick(nat, lvl, 3, true, have, MON_ART_LAST + 1) == 6);
  assert(follower_pick(nat, lvl, 3, false, have, MON_ART_LAST + 1) == 0);
  nat[0] = 25;
  assert(follower_pick(nat, lvl, 3, false, have, MON_ART_LAST + 1) == 25);
  assert(follower_pick(nat, lvl, 0, true, have, MON_ART_LAST + 1) == 0);

  // A made-up Seaglass: PIKACHU 32x32, CHARIZARD 64x64 drawn in the bottom middle, SQUIRTLE 64x64 drawn all over.
  rom = calloc(1, ROM_SIZE);
  assert(rom);
  static uint8_t f32[MON_ART_FRAMES], f64[6 * 2048], big[6 * 2048], owPal[32];
  for (int i = 0; i < MON_ART_FRAMES; i++)
    f32[i] = (uint8_t)(i * 7 + 1);
  for (int f = 0; f < 6; f++)
    for (int ty = 4; ty < 8; ty++)
      for (int tx = 2; tx < 6; tx++)
        memset(f64 + f * 2048 + (ty * 8 + tx) * 32, f + 1, 32);
  memset(big, 0x11, sizeof big);
  for (int i = 0; i < 32; i++)
    owPal[i] = (uint8_t)(i + 0x40);
  mon(25, 32, f32, owPal);
  mon(6, 64, f64, owPal);
  mon(7, 64, big, owPal);
  assert(mon_art_source_of(rom, 0x100000) < 0);
  assert(mon_art_source_of(rom, ROM_SIZE) == MON_ART_SEAGLASS);

  const char *root = "follower_test_data";
  pocket_mkdir(root);
  for (int n = 1; n <= MON_ART_LAST; n++) { // a run before this one's
    char p[128];
    snprintf(p, sizeof p, "%s/rom-art/look/mon/SGL/%d.bin", root, n);
    pocket_remove(p);
  }
  assert(mon_art_keep(root, rom, ROM_SIZE) == 2);
  assert(mon_art_keep(root, rom, ROM_SIZE) == 0); // once
  static bool got[MON_ART_LAST + 1];
  assert(mon_art_available(root, got) == 2 && got[25] && got[6] && !got[7]);
  assert(mon_art_sources(root) == 1u << MON_ART_SEAGLASS);
  static uint8_t frames[MON_ART_FRAMES], pal[32];
  assert(mon_art_load(root, 25, frames, pal) && !memcmp(frames, f32, MON_ART_FRAMES) && !memcmp(pal, owPal, 32));
  assert(mon_art_load(root, 6, frames, pal));
  for (int f = 0; f < 6; f++)
    for (int t = 0; t < 16; t++)
      for (int b = 0; b < 32; b++)
        assert(frames[f * 512 + t * 32 + b] == f + 1);
  assert(!mon_art_load(root, 7, frames, pal) && !mon_art_load(root, 0, frames, pal));
  free(rom);

  // MAKEOVER's rows: N/A with no sprites kept; then FOLLOWER (NEW) and, while it's on, IF NO SPRITE.
  static uint8_t gba[0x1000000];
  memcpy(gba + 0xAC, "BPEE", 4);
  struct pd_game g;
  pd_game_detect(&g, gba, sizeof gba);
  struct pd_settings st;
  pd_settings_defaults(&st);
  assert(!st.follower && st.followerHighest);
  struct pd_ui ui;
  pd_ui_init(&ui, &st);
  struct pd_host_info host = {.batteryPct = -1};
  host.fullSettings = host.androidMenus = true; // the desktop's SETTINGS
  host.hasFollower = true;
  host.hasDayNight = host.dayNightFits = true;
  struct pd_canvas c;
  pd_canvas_init(&c, 320, 240, pixels);
  static struct pd_snapshot s;
  s.valid = true;
  s.hour = -1;
  ui.tab = PD_TAB_SETTINGS;
  pd_ui_draw(&ui, &c, &g, &s, &host);
  assert(hit_id(&ui, HIT_SETTING + SETTING_FOLLOWER) < 0);
  shot(&c, "follower-na");
  host.followerReady = true;
  host.newWide = 1ull << (PD_NEW_FOLLOWER - PD_NEW_FIRST_WIDE);
  pd_ui_draw(&ui, &c, &g, &s, &host);
  assert(hit_id(&ui, HIT_SETTING + SETTING_FOLLOWER_HIGHEST) < 0);
  shot(&c, "follower-off");
  tap(&ui, HIT_SETTING + SETTING_FOLLOWER);
  assert(st.follower);
  pd_ui_draw(&ui, &c, &g, &s, &host);
  shot(&c, "follower-on");
  tap(&ui, HIT_SETTING + SETTING_FOLLOWER_HIGHEST);
  assert(!st.followerHighest);
  pd_ui_draw(&ui, &c, &g, &s, &host);
  assert(!strcmp(pd_new_key(PD_NEW_FOLLOWER), "follower"));
  {
    const char *path = "follower_test.ini";
    assert(pd_settings_save(&st, path));
    struct pd_settings back;
    pd_settings_defaults(&back);
    assert(pd_settings_load(&back, path) && back.follower && !back.followerHighest);
    remove(path);
  }
  puts("follower ok");
  return 0;
}

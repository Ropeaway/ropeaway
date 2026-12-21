// SPDX-License-Identifier: GPL-3.0-or-later
// PLAYER LOOK (player_look.h, the app's PlayerLook.kt): frames widened and narrowed, all-literal LZ77 that decodes,
// every hero's sheets made the size of every other game's (the frame tables), the worn palette keeping the shared
// colours, a made-up Emerald dressed as a made-up Red (palettes by tag, sheets in place, the front picture moved to the
// tail with its pointer), the kept heroes loaded back whole, and MAKEOVER's PLAYER LOOK / RIVAL LOOK rows. The graphics
// are made up (the scan's fingerprints need the real ones), so the scan is filled in by hand.
// PD_PLAYER_LOOK_SHOTS=<dir> writes SETTINGS as PNGs to look at.
#include "player_look.c" // its helpers are static

#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>

static uint32_t pixels[320 * 240];
static int hit_id(const struct pd_ui *ui, int id) {
  for (int i = 0; i < ui->hitCount; i++)
    if (ui->hits[i].id == id)
      return i;
  return -1;
}
static void shot(const struct pd_canvas *c, const char *name) {
  const char *dir = getenv("PD_PLAYER_LOOK_SHOTS");
  if (!dir || !*dir)
    return;
  char path[512];
  snprintf(path, sizeof path, "%s/%s.png", dir, name);
  static uint32_t out[320 * 240];
  for (int i = 0; i < c->w * c->h; i++)
    out[i] = c->px[i] | 0xFF000000u;
  pd_png_write(path, c->w, c->h, out);
}
static void tap(struct pd_ui *ui, int id) {
  int k = hit_id(ui, id);
  assert(k >= 0);
  struct pd_hit h = ui->hits[k];
  pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, true);
  pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, false);
}

/* HERO's graphics made up: each byte its part number and the hero's, the overworld palette 15 different colours. */
static void fake_art(int hero, struct hero_art *a) {
  memset(a, 0, sizeof *a);
  for (int p = 0; p < LOOK_PARTS; p++) {
    uint32_t size = part_size(hero, p);
    if (!size)
      continue;
    a->part[p] = malloc(size);
    for (uint32_t i = 0; i < size; i++)
      a->part[p][i] = (uint8_t)(((i * 7 + (uint32_t)p) % 15 + 1) | ((i * 3 + (uint32_t)hero) % 15 + 1) << 4);
  }
  for (int i = 0; i < 16; i++) {
    int c = i * 2 | (31 - i) << 5 | (i + 9) << 10;
    a->part[PART_OW_PAL][i * 2] = (uint8_t)c;
    a->part[PART_OW_PAL][i * 2 + 1] = (uint8_t)(c >> 8);
  }
}

int main(void) {
  assert(player_look_engine("BPRE") == ENGINE_FIRERED && player_look_engine("BPGE") == ENGINE_FIRERED);
  assert(player_look_engine("BPEE") == ENGINE_EMERALD && player_look_engine("AXVE") == ENGINE_RUBY &&
         player_look_engine("AXPE") == ENGINE_RUBY && player_look_engine("BPEX") == ENGINE_EMERALD);
  assert(player_look_engine("AGBJ") < 0);
  assert(player_look_self(ENGINE_EMERALD, true) == LOOK_MAY && player_look_self(ENGINE_FIRERED, false) == LOOK_RED);
  assert(counterpart(LOOK_GOLD) == LOOK_KRIS && counterpart(LOOK_RS_MAY) == LOOK_RS_BRENDAN);
  assert(player_look_has_rival(ENGINE_EMERALD) && player_look_has_rival(ENGINE_RUBY) &&
         !player_look_has_rival(ENGINE_FIRERED));
  assert(player_look_by_key("RS_MAY") == LOOK_RS_MAY && player_look_by_key("NOBODY") < 0);
  // Every hero has a fingerprint for its palette and its walk.
  for (int h = 0; h < LOOK_HEROES; h++)
    assert(sig_of(h, PART_OW_PAL) && sig_of(h, PART_FRONT) && sig_of(h, PART_BACK));

  // Widen then narrow is the frame again; the literal stream decodes to its data.
  uint8_t f[256], wide[512], back[256];
  for (int i = 0; i < 256; i++)
    f[i] = (uint8_t)(i * 13 + 5);
  widen(f, wide);
  narrow(wide, back);
  assert(!memcmp(f, back, 256));
  for (int i = 0; i < 4; i++) // the blank column on the left of every tile row
    for (int k = 0; k < 32; k++)
      assert(wide[i * 128 + k] == 0);
  uint32_t len;
  uint8_t *lz = lz_literal(f, 250, &len);
  uint8_t un[256];
  assert(lz && len % 4 == 0 && pd_lz77(lz, len, un, 250) == 250 && !memcmp(un, f, 250));
  free(lz);

  // Every game's sheets made from every other hero's are the size its own are (the frame tables line up).
  int checked = 0;
  for (int me = LOOK_RED; me <= LOOK_RS_MAY; me++)
    for (int look = 0; look < LOOK_HEROES; look++) {
      if (look == me)
        continue;
      struct hero_art art;
      fake_art(look, &art);
      uint8_t under[32];
      memset(under, 0x11, sizeof under);
      for (int p = 0; p < LOOK_PARTS; p++) {
        const struct pd_blob_sig *sig = sig_of(me, p);
        if (!PART_W[p] || !sig)
          continue;
        struct frames fr = sheet(p, me, look, &art, under);
        if (!fr.d) {
          fprintf(stderr, "no frames: %s's %s as %s\n", HEROES[me].key, PART_FILES[p], HEROES[look].key);
          assert(0);
        }
        // FireRed's heroes have three Dive frames to Emerald's four, as in the app: that sheet stays the game's own.
        bool fits = (uint32_t)(fr.n * fr.fb) == sig->size;
        if (!fits)
          fprintf(stderr, "%s's %s as %s: %d bytes, not %u\n", HEROES[me].key, PART_FILES[p], HEROES[look].key,
                  fr.n * fr.fb, (unsigned)sig->size);
        assert(fits || (p == PART_EM_UNDERWATER && HEROES[look].engine == ENGINE_FIRERED));
        free(fr.d);
        checked++;
      }
      hero_art_free(&art);
    }
  printf("%d sheets line up\n", checked);

  // A made-up Emerald with Brendan's graphics at their places, the tables pointing at them, its tail empty.
  size_t size = 0x200000;
  uint8_t *rom = malloc(size);
  assert(rom);
  for (size_t i = 0; i < size; i++)
    rom[i] = i >= 0x1C0000 ? 0xFF : (uint8_t)(i * 31 + 7);
  static struct player_scan s;
  memset(&s, 0, sizeof s);
  s.rom = rom;
  s.size = size;
  s.free = 0x1C0000;
  struct hero_art mine;
  fake_art(LOOK_BRENDAN, &mine);
  uint32_t at[LOOK_PARTS] = {0};
  struct look_ref refs[16];
  int nr = 0;
  uint32_t table = 0x180000;
  for (int p = 0; p < LOOK_PARTS; p++) {
    const struct pd_blob_sig *sig = sig_of(LOOK_BRENDAN, p);
    if (!sig)
      continue;
    at[p] = 0x10000 + (uint32_t)p * 0x4000;
    s.hits[LOOK_BRENDAN][p][0] = at[p];
    s.count[LOOK_BRENDAN][p] = 1;
    s.data[LOOK_BRENDAN][p] = mine.part[p];
    mine.part[p] = NULL;
    if (!sig->lz)
      memcpy(rom + at[p], s.data[LOOK_BRENDAN][p], sig->size);
  }
  hero_art_free(&mine);
  // {ptr, tag} palette entries, the front picture's {ptr, 0x800, tag}, its palette's and the back palette's.
  struct {
    int part;
    unsigned h0, h1;
  } tables[] = {{PART_OW_PAL, 0x1100, 0}, {PART_OW_REFLECTION_PAL, 0x1101, 0}, {PART_FRONT, 0x800, 0x47},
                {PART_FRONT_PAL, 0x47, 0},  {PART_BACK_PAL, 0, 0},             {PART_MAP_HEAD, 0, 0}};
  for (size_t i = 0; i < sizeof tables / sizeof tables[0]; i++) {
    uint32_t w = table + (uint32_t)i * 8;
    put32(rom + w, 0x08000000u + at[tables[i].part]);
    rom[w + 4] = (uint8_t)tables[i].h0;
    rom[w + 5] = (uint8_t)(tables[i].h0 >> 8);
    rom[w + 6] = (uint8_t)tables[i].h1;
    rom[w + 7] = (uint8_t)(tables[i].h1 >> 8);
    refs[nr++] = (struct look_ref){at[tables[i].part], w, (uint16_t)tables[i].h0, (uint16_t)tables[i].h1};
  }
  qsort(refs, (size_t)nr, sizeof refs[0], cmp_ref);
  s.refs = refs;
  s.refCount = nr;
  assert(player_look_scan_has(&s, LOOK_BRENDAN) && !player_look_scan_has(&s, LOOK_MAY));

  static struct hero_art known[LOOK_HEROES];
  fake_art(LOOK_RED, &known[LOOK_RED]);
  struct player_patch patch;
  assert(!player_look_build(&s, LOOK_BRENDAN, LOOK_BRENDAN, known, false, &patch)); // its own: nothing to build
  assert(!player_look_build(&s, LOOK_MAY, LOOK_RED, known, false, &patch));         // May's graphics aren't here
  assert(player_look_build(&s, LOOK_BRENDAN, LOOK_RED, known, true, &patch)); // no rival here: the player alone
  assert(patch.blocks.count > 0 && patch.hasPlayerPal);
  struct worn w;
  assert(wear(&s, LOOK_BRENDAN, LOOK_RED, &known[LOOK_RED], &w));
  for (int k = 0; k < 5; k++) // the shared slots keep Emerald's own colours
    assert(colour(w.pal, SHARED_EMERALD[k]) == colour(s.data[LOOK_BRENDAN][PART_OW_PAL], SHARED_EMERALD[k]));
  assert(!memcmp(patch.playerPal, w.pal, 32));
  // What the patch leaves in the ROM.
  uint8_t *out = malloc(size);
  memcpy(out, rom, size);
  for (int k = 0; k < patch.blocks.count; k++) {
    const struct look_block *b = &patch.blocks.blocks[k];
    assert(b->crc == pd_crc32(rom + b->off, b->size));
    memcpy(out + b->off, b->data, b->size);
  }
  assert(!memcmp(out + at[PART_OW_PAL], w.pal, 32) && !memcmp(out + at[PART_OW_REFLECTION_PAL], w.refl, 32));
  // The walk: Red's first nine frames in the worn palette's slots.
  uint8_t frame[256];
  memcpy(frame, known[LOOK_RED].part[PART_FR_NORMAL], 256);
  remap(frame, 256, w.map);
  assert(!memcmp(out + at[PART_EM_WALKING], frame, 256));
  // The front picture: moved into the tail, its table entry pointing there.
  uint32_t ptr = u32(out + table + 2 * 8) - 0x08000000u;
  assert(ptr >= 0x1C0000 && ptr % 4 == 0);
  static uint8_t pic[2048];
  assert(pd_lz77(out + ptr, size - ptr, pic, 2048) == 2048 && !memcmp(pic, known[LOOK_RED].part[PART_FRONT], 2048));
  // The front palette's entry moved too, the back palette's to another stream.
  uint32_t fp = u32(out + table + 3 * 8) - 0x08000000u, bp = u32(out + table + 4 * 8) - 0x08000000u;
  assert(fp >= 0x1C0000 && bp >= 0x1C0000 && fp != bp && fp != ptr);
  // Palettes a state may hold: Red's worn palette is the one the slot ends up with.
  assert(patch.palCount >= 1 && !memcmp(patch.pals[0].to, w.pal, 32));
  player_patch_free(&patch);
  // The game's own: no blocks, Red's palette (if a state loaded it) back to Brendan's.
  assert(player_look_build(&s, LOOK_BRENDAN, -1, known, false, &patch) && patch.blocks.count == 0);
  assert(patch.palCount >= 1 && !memcmp(patch.pals[0].to, s.data[LOOK_BRENDAN][PART_OW_PAL], 32) && patch.pals[0].n == 1 &&
         !memcmp(patch.pals[0].from, w.pal, 32));
  player_patch_free(&patch);
  free(out);
  for (int p = 0; p < LOOK_PARTS; p++)
    free(s.data[LOOK_BRENDAN][p]);
  free(rom);

  // A hero comes back only whole.
  const char *root = "player_look_test_data";
  pocket_mkdir(root);
  struct hero_art loaded;
  assert(!hero_art_load(root, LOOK_LEAF, &loaded));
  hero_art_free(&known[LOOK_RED]);

  // MAKEOVER's rows: PLAYER LOOK (N/A until another game's heroes are kept), a tap for the next hero, RIVAL LOOK.
  static uint8_t gba[0x1000000];
  memcpy(gba + 0xAC, "BPEE", 4);
  struct pd_game g;
  pd_game_detect(&g, gba, sizeof gba);
  struct pd_settings st;
  pd_settings_defaults(&st);
  assert(st.rivalLook && !st.playerLook);
  struct pd_ui ui;
  pd_ui_init(&ui, &st);
  struct pd_host_info host = {.batteryPct = -1};
  host.fullSettings = host.androidMenus = true;
  host.hasDayNight = host.dayNightFits = true;
  struct pd_canvas c;
  pd_canvas_init(&c, 320, 240, pixels);
  static struct pd_snapshot snap;
  snap.valid = true;
  snap.hour = -1;
  ui.tab = PD_TAB_SETTINGS;
  pd_ui_draw(&ui, &c, &g, &snap, &host);
  assert(hit_id(&ui, HIT_SETTING + SETTING_PLAYER_LOOK) < 0);
  shot(&c, "player-look-before");
  host.hasPlayerLook = host.hasRivalLook = true;
  host.newWide = 1ull << (PD_NEW_PLAYER_LOOK - PD_NEW_FIRST_WIDE);
  pd_ui_draw(&ui, &c, &g, &snap, &host);
  assert(hit_id(&ui, HIT_SETTING + SETTING_PLAYER_LOOK) < 0); // N/A: nothing kept yet
  shot(&c, "player-look-na");
  host.playerLookCount = 2;
  host.playerLookNames[0] = "RED (FIRERED)";
  host.playerLookNames[1] = "MAY (SAPPHIRE)";
  pd_ui_draw(&ui, &c, &g, &snap, &host);
  assert(hit_id(&ui, HIT_SETTING + SETTING_RIVAL_LOOK) < 0); // N/A until a look is picked
  shot(&c, "player-look-off");
  tap(&ui, HIT_SETTING + SETTING_PLAYER_LOOK);
  assert(st.playerLook == 1);
  pd_ui_draw(&ui, &c, &g, &snap, &host);
  shot(&c, "player-look-red");
  tap(&ui, HIT_SETTING + SETTING_RIVAL_LOOK);
  assert(!st.rivalLook);
  pd_ui_draw(&ui, &c, &g, &snap, &host);
  shot(&c, "player-look-rival-off");
  assert(!strcmp(pd_new_key(PD_NEW_PLAYER_LOOK), "playerlook"));
  puts("player look ok");
  return 0;
}

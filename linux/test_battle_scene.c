/* SKIP ANIMATIONS (battle_scene.c) on a made-up RAM: the bit found through SaveBlock2's pointer (and in place
 * for Ruby / Sapphire), only it changed, and nothing done to a game it doesn't know or to options that aren't. */
#include "battle_scene.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t ram[0x40000]; /* EWRAM, 0x02000000 on */
static bool rd(void *ctx, uint32_t a, void *out, size_t n) {
  (void)ctx;
  if (a < 0x02000000 || a + n > 0x02000000 + sizeof ram)
    return false;
  memcpy(out, ram + (a - 0x02000000), n);
  return true;
}
static int writes;
static bool wr(void *ctx, uint32_t a, uint8_t v) {
  (void)ctx;
  if (a < 0x02000000 || a >= 0x02000000 + sizeof ram)
    return false;
  ram[a - 0x02000000] = v;
  writes++;
  return true;
}

int main(void) {
  struct pd_config cfg = {0};
  cfg.saveBlock2Ptr = 0x02000010; /* the pointer */
  struct pd_game g = {.guide = PD_GUIDE_EMERALD, .cfg = &cfg};
  assert(battle_scene_fits(&g));
  assert(battle_scene_off(&g, rd, NULL) == -1); /* the pointer is 0: not set up yet */
  uint32_t sb2 = 0x02024000;
  memcpy(ram + 0x10, &sb2, 4);
  uint8_t *o = ram + (sb2 - 0x02000000) + 0x13;
  o[0] = 0;                 /* button mode NORMAL */
  o[1] = 2 | (3 << 3);      /* text FAST, frame 3 */
  o[2] = 0x01 | 0x08;       /* sound STEREO, region map zoom: battle scene ON */
  assert(battle_scene_off(&g, rd, NULL) == 0);
  assert(battle_scene_set(&g, rd, wr, NULL, true) && writes == 1);
  assert(battle_scene_off(&g, rd, NULL) == 1 && o[2] == (0x01 | 0x08 | 0x04) && o[1] == (2 | (3 << 3)));
  assert(battle_scene_set(&g, rd, wr, NULL, true) && writes == 1); /* already off: no write */
  assert(battle_scene_set(&g, rd, wr, NULL, false) && o[2] == (0x01 | 0x08) && writes == 2);
  o[0] = 7; /* not options (a hack's block, garbage): left alone */
  assert(battle_scene_off(&g, rd, NULL) == -1 && !battle_scene_set(&g, rd, wr, NULL, true) && writes == 2);
  o[0] = 1;
  /* Ruby / Sapphire: the block in place. */
  struct pd_config rs = {0};
  rs.saveBlock2Ptr = sb2;
  rs.staticSaveBlocks = true;
  struct pd_game ruby = {.guide = PD_GUIDE_RUBY, .cfg = &rs};
  assert(battle_scene_off(&ruby, rd, NULL) == 0 && battle_scene_set(&ruby, rd, wr, NULL, true) && o[2] & 0x04);
  /* A hack (or a game with no config) isn't touched. */
  struct pd_game hack = {.guide = PD_GUIDE_UNBOUND, .cfg = &cfg};
  assert(!battle_scene_fits(&hack) && battle_scene_off(&hack, rd, NULL) == -1);
  struct pd_game none = {.guide = PD_GUIDE_EMERALD, .cfg = NULL};
  assert(!battle_scene_fits(&none));
  puts("battle scene ok");
  return 0;
}

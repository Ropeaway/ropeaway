/* SKIP ANIMATIONS (battle_scene.h). GPL-3.0, see ../NOTICE. */
#include "battle_scene.h"

#define OPTIONS_OFF 0x13 /* optionsButtonMode; the bitfield word follows at 0x14 */
#define SCENE_BYTE 0x15  /* the word's high byte: optionsBattleSceneOff is its bit 2 (the word's bit 10) */
#define SCENE_BIT 0x04

bool battle_scene_fits(const struct pd_game *g) {
  if (!g || !g->cfg || !g->cfg->saveBlock2Ptr)
    return false;
  switch (g->guide) {
  case PD_GUIDE_FIRERED:
  case PD_GUIDE_LEAFGREEN:
  case PD_GUIDE_EMERALD:
  case PD_GUIDE_RUBY:
  case PD_GUIDE_SAPPHIRE:
    return true;
  default:
    return false;
  }
}

/* SaveBlock2's address (the pointer read, or the block itself in Ruby / Sapphire), 0 when not in RAM. */
static uint32_t block(const struct pd_config *cfg, pd_read_fn read, void *ctx) {
  uint32_t at = cfg->saveBlock2Ptr;
  if (!cfg->staticSaveBlocks) {
    uint8_t p[4];
    if (!read(ctx, at, p, 4))
      return 0;
    at = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
  }
  return at >= 0x02000000 && at < 0x04000000 ? at : 0;
}

/* The three option bytes, checked: button mode 0..2, text speed 0..2, window frame 0..19. */
static uint32_t options(const struct pd_game *g, pd_read_fn read, void *ctx, uint8_t o[3]) {
  if (!battle_scene_fits(g))
    return 0;
  uint32_t sb2 = block(g->cfg, read, ctx);
  if (!sb2 || !read(ctx, sb2 + OPTIONS_OFF, o, 3))
    return 0;
  if (o[0] > 2 || (o[1] & 7) > 2 || (o[1] >> 3) > 19)
    return 0;
  return sb2;
}

int battle_scene_off(const struct pd_game *g, pd_read_fn read, void *ctx) {
  uint8_t o[3];
  if (!options(g, read, ctx, o))
    return -1;
  return (o[2] & SCENE_BIT) ? 1 : 0;
}

bool battle_scene_set(const struct pd_game *g, pd_read_fn read, battle_scene_write_fn write, void *ctx, bool off) {
  uint8_t o[3];
  uint32_t sb2 = options(g, read, ctx, o);
  if (!sb2)
    return false;
  uint8_t v = off ? (uint8_t)(o[2] | SCENE_BIT) : (uint8_t)(o[2] & ~SCENE_BIT);
  return v == o[2] || write(ctx, sb2 + SCENE_BYTE, v);
}

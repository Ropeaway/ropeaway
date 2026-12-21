/* GPL-3.0. PLAYER LOOK and RIVAL LOOK (SETTINGS > MAKEOVER), the Android app's PlayerLook.kt: play one game as another
 * game's hero (Red in Emerald, May in FireRed), with the sprites taken from the player's own ROM of that other game.
 * Nothing is bundled. Any FireRed / LeafGreen / Emerald / Ruby / Sapphire ROM seen leaves its heroes' graphics, decoded,
 * in DATA/rom-art/look/<hero>/<part>.bin (the app's layout); a hero is offered once all of them are there.
 *
 * Dressing up is a ROM patch in memory (the file and the save are untouched): the player's own sheets written over in
 * place frame by frame (the two games' frames matched up by their animations), the overworld palettes in place, and
 * the compressed pictures (front picture, trainer palettes, FireRed's map head) in the ROM's empty tail with the
 * game's pointers to them moved there. RIVAL LOOK dresses Emerald's and Ruby / Sapphire's rival (the other gender's
 * hero) as the look's counterpart too. Palettes a game already loaded are swapped (pk_cheats_repalette). */
#ifndef POCKET_PLAYER_LOOK_H
#define POCKET_PLAYER_LOOK_H

#include "text_look.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum look_engine { ENGINE_FIRERED, ENGINE_EMERALD, ENGINE_RUBY, ENGINE_HEART_AND_SOUL };

enum look_hero {
  LOOK_RED,
  LOOK_LEAF,
  LOOK_BRENDAN,
  LOOK_MAY,
  LOOK_RS_BRENDAN,
  LOOK_RS_MAY,
  LOOK_GOLD, // Heart and Soul's: worn only
  LOOK_KRIS,
  LOOK_HEROES
};

enum look_part {
  PART_FR_NORMAL,
  PART_FR_SURF_RUN,
  PART_FR_BIKE,
  PART_FR_ITEM,
  PART_FR_FISH,
  PART_FR_VS_SEEKER_BIKE,
  PART_EM_WALKING,
  PART_EM_RUNNING,
  PART_EM_MACH_BIKE,
  PART_EM_ACRO_BIKE,
  PART_EM_SURFING,
  PART_EM_FIELD_MOVE,
  PART_EM_FISHING,
  PART_EM_UNDERWATER,
  PART_EM_WATERING,
  PART_EM_DECORATING,
  PART_RS_NORMAL,
  PART_OW_PAL,
  PART_OW_REFLECTION_PAL,
  PART_UNDERWATER_PAL,
  PART_BACK,
  PART_BACK_PAL,
  PART_FRONT,
  PART_FRONT_PAL,
  PART_MAP_HEAD,
  PART_MAP_HEAD_PAL,
  LOOK_PARTS
};

/* A hero's graphics as kept (NULL where missing). */
struct hero_art {
  uint8_t *part[LOOK_PARTS];
};

struct look_ref {
  uint32_t target, at;
  uint16_t half0, half1;
};

#define PLAYER_LOOK_HITS 16

/* A ROM's hero graphics: every copy of each, the 4-byte-aligned words pointing at them (with the two halfwords after:
 * a palette table's tag, a picture's size) and where the ROM's empty tail starts. Free with player_look_scan_free. */
struct player_scan {
  const uint8_t *rom;
  size_t size, free;
  uint32_t hits[LOOK_HEROES][LOOK_PARTS][PLAYER_LOOK_HITS];
  int count[LOOK_HEROES][LOOK_PARTS];
  uint8_t *data[LOOK_HEROES][LOOK_PARTS]; // each graphic decoded (its first copy), NULL where missing
  struct look_ref *refs; // sorted by target
  int refCount;
};

/* A palette the game has loaded already, swapped: any of FROM (N of 32 bytes) becomes TO. */
struct look_pal {
  uint8_t *from;
  int n;
  uint8_t to[32];
};

struct player_patch {
  struct look_patch blocks;
  struct look_pal pals[4];
  int palCount;
  uint8_t playerPal[32]; // the overworld palette the player's sprite wears (pk_look_refresh)
  bool hasPlayerPal;
};

/* The sprite set a header's game code has (BPR / BPG FireRed, BPE Emerald, AXV / AXP Ruby / Sapphire), or -1. */
int player_look_engine(const char *code);
/* The game's hero by gender. */
int player_look_self(int engine, bool female);
/* The hero's name as the games write it, and its game ("RED", "FIRERED"). */
const char *player_look_name(int hero);
const char *player_look_game(int hero);
/* "RED" etc. back to the hero, or -1. */
int player_look_by_key(const char *key);
const char *player_look_key(int hero);
/* Whether a game of ENGINE has the other gender's hero walking about (the rival): Emerald and Ruby / Sapphire. */
bool player_look_has_rival(int engine);

void player_look_scan(const uint8_t *rom, size_t size, struct player_scan *out);
void player_look_scan_free(struct player_scan *s);
/* Whether every graphic of HERO is in the scanned ROM. */
bool player_look_scan_has(const struct player_scan *s, int hero);

/* Keeps every whole hero SCAN has under ROOT (once each); returns how many were newly kept. */
int hero_art_keep(const char *root, const struct player_scan *scan);
bool hero_art_load(const char *root, int hero, struct hero_art *out);
void hero_art_free(struct hero_art *a);

/* The patch dressing the player of SCAN's game (ME, their own hero) as LOOK (KNOWN[LOOK]; KNOWN holds every kept
 * hero, NULL parts where not). RIVAL: the rival wears LOOK's counterpart too, where it's kept. LOOK -1: the game's
 * own (no blocks, only the palettes another look may have left put back). False when nothing can be built. */
bool player_look_build(const struct player_scan *scan, int me, int look, const struct hero_art known[LOOK_HEROES],
                       bool rival, struct player_patch *out);
void player_patch_free(struct player_patch *p);

#endif

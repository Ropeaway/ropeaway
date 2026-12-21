/* GPL-3.0. TEXT LOOK (SETTINGS > MAKEOVER), the Android app's TextLook.kt: one game's dialogue box and letters in
 * another (FireRed's blue and white box and font in Emerald, Emerald's teal box and font in FireRed / LeafGreen), taken
 * from the player's own ROM of that game and written into the running ROM in memory as blocks (the file and the save
 * are untouched). Kept decoded in DATA/rom-art/look/text/<style>/<part>.bin, the app's layout.
 *
 * The two boxes are the same window drawn from different tile sets: Emerald's 14 tiles are re-cut into FireRed's 18
 * slots; FireRed's need FireRed's layout, so in Emerald its 13 tiles go in as they are and the game's two frame routines
 * are moved to a copy of the app's drawing code (scripts/text_look_dialogue.s) in the ROM's empty end. The fonts share
 * one format and go in whole, wherever the host keeps its own, only where both are English's. */
#ifndef POCKET_TEXT_LOOK_H
#define POCKET_TEXT_LOOK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum text_style { TEXT_FIRERED, TEXT_EMERALD, TEXT_STYLES };
enum text_part { TEXT_BOX, TEXT_BOX_PAL, TEXT_FONT, TEXT_FONT_WIDTHS, TEXT_PARTS };

#define TEXT_LOOK_HITS 8

/* A ROM's text graphics: every copy of each part of each style (ROM offsets), and where its empty (0xFF) end starts. */
struct text_scan {
  const uint8_t *rom;
  size_t size, free;
  uint32_t hits[TEXT_STYLES][TEXT_PARTS][TEXT_LOOK_HITS];
  int count[TEXT_STYLES][TEXT_PARTS];
};

/* One block of a patch: DATA over the ROM from OFF; CRC is the CRC32 of the file's bytes there. */
struct look_block {
  uint32_t off, crc, size;
  uint8_t *data;
};
struct look_patch {
  struct look_block *blocks;
  int count;
};

/* A style's parts as kept: NULL where missing. Free with text_art_free. */
struct text_art {
  uint8_t *part[TEXT_PARTS];
};

/* The style a header's game code has (BPR / BPG: FireRed, BPE: Emerald), or -1. */
int text_style_of_code(const char *code);
const char *text_style_name(int style);
size_t text_part_size(int style, int part);

void text_look_scan(const uint8_t *rom, size_t size, struct text_scan *out);
/* Keeps what SCAN found of each style (once) under ROOT: a bit per style kept now. */
unsigned text_art_keep(const char *root, const struct text_scan *scan);
/* STYLE's kept parts (the box and its palette at least). */
bool text_art_load(const char *root, int style, struct text_art *out);
void text_art_free(struct text_art *art);

/* The blocks putting STYLE's look (ART) into the ROM SCAN was made from, a game of HOST's style: the box where both
 * have theirs, the font where both are the same language's. False (no blocks) when nothing fits. */
bool text_look_build(const struct text_scan *scan, int host, int style, const struct text_art *art,
                     struct look_patch *out);
void look_patch_free(struct look_patch *p);

/* Writes into a ROM, gathered then merged (look_merge) into blocks that don't overlap: a later write wins. */
struct look_writes {
  struct {
    uint32_t at, size;
    uint8_t *data;
  } * w;
  int n, cap;
};
void look_writes_add(struct look_writes *ws, uint32_t at, const uint8_t *data, uint32_t size);
void look_writes_free(struct look_writes *ws);
bool look_merge(const uint8_t *rom, size_t size, const struct look_writes *ws, struct look_patch *out);

/* The per-game pick (DATA/rom-art/look/picks.txt, a line "<crc> <key> <value>" each): VALUE ("" when none). */
void look_pick_get(const char *root, uint32_t crc, const char *key, char *value, size_t size);
bool look_pick_set(const char *root, uint32_t crc, const char *key, const char *value);

#endif

/* GPL-3.0. FOLLOWER's Pokémon art (the Android app's MonArt.kt): each species' overworld sprite (a following Pokémon's:
 * 32x32, two frames each facing south, north and west) and its battle pictures, taken from the player's own ROM of a
 * hack with following Pokémon (Heart and Soul, R.O.W.E., Recharged Yellow, Emerald Seaglass) and kept decoded in
 * DATA/rom-art/look/mon/<source>/<national dex number>.bin, the app's format; nothing is bundled. Only the first 386.
 * A 64x64 sprite whose drawing fits the bottom middle 32x32 of its frames is kept cropped to that. With more than one
 * of those ROMs, a Pokémon comes from the first source (in the order below) that has it. */
#ifndef POCKET_MON_ART_H
#define POCKET_MON_ART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MON_ART_LAST 386
#define MON_ART_FRAMES (6 * 512)
#define MON_ART_PIC 0x800
#define MON_ART_SIZE (MON_ART_FRAMES + 32 + MON_ART_PIC * 2 + 32)

enum mon_art_source { MON_ART_HEART_AND_SOUL, MON_ART_ROWE, MON_ART_RECHARGED_YELLOW, MON_ART_SEAGLASS, MON_ART_SOURCES };

/* The folder name of each source (the picker's short tag in the app). */
const char *mon_art_tag(enum mon_art_source s);

/* Which source ROM is (-1: none of them). */
int mon_art_source_of(const uint8_t *rom, size_t size);

/* Keeps every species of ROM (one of the sources') not kept yet under ROOT (DATA): how many were kept. */
int mon_art_keep(const char *root, const uint8_t *rom, size_t size);

/* NATIONAL's frames (MON_ART_FRAMES bytes) and overworld palette (32) from the first source that has it. */
bool mon_art_load(const char *root, int national, uint8_t *frames, uint8_t *pal);

/* The national numbers kept, from any source: have[n] for 1..MON_ART_LAST. How many. */
int mon_art_available(const char *root, bool have[MON_ART_LAST + 1]);

/* Bit s set when source s has something kept. */
unsigned mon_art_sources(const char *root);

#endif

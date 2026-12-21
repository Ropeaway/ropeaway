#pragma once
/* MY LOOK's own fonts (upstream's CustomLook fonts / FontFileInfo / AppFonts.custom): TrueType and OpenType files the
 * player added, kept in DATA/look/fonts/<name>.<ttf|otf> (the kind by the file's bytes), at most MY_FONTS_MAX. FONT
 * TYPE wears one: its letters are drawn as the app's 1-bit 16-pixel ones (pd_font_app), sized so its capitals stand
 * as tall as Pixel Operator's (9 pixels) on the same baseline; a letter it lacks comes from Pixel Operator. A file is
 * checked before it's kept and again before it's worn (its tables, its outlines' offsets, composite glyphs that
 * don't loop), so a damaged one is turned away rather than read. Pure apart from the files: test_my_fonts.c checks it. */
#include <stdbool.h>
#include <stddef.h>

#include "pd_font.h"

#define MY_FONT_BYTES (10 * 1024 * 1024) // LookLimits.FONT_BYTES
#define MY_FONTS_MAX 30                  // LookLimits.MAX_FONTS
#define MY_FONT_NAME 24                  // a font's name in the lists, at most this many letters
#define MY_FONT_CAP 9                    // its capitals' height in pixels: Pixel Operator's
#define MY_FONT_BASELINE 13              // the row under the capitals in a 16-pixel cell

struct my_font {
  char file[64];                  // its file's name under DATA/look/fonts
  char name[MY_FONT_NAME + 1];    // in the lists: the file's name in capitals, no extension, '_' and '-' as spaces
};

/* Why BYTES aren't a font the app can draw with ("That font file is damaged"), or NULL. */
const char *my_font_problem(const unsigned char *bytes, size_t size);
/* ".ttf" / ".otf" by the first bytes, else NULL. */
const char *my_font_kind(const unsigned char *bytes, size_t size);
/* The font's letters for each codepoint Pixel Operator has (pd_font_glyphs) that the font has too, into OUT (room for
 * pd_font_glyph_count); their count. 0 when it can't be read. */
int my_font_glyphs(const unsigned char *bytes, size_t size, struct pd_glyph *out);
/* "my-font_2.ttf" -> "MY FONT 2". */
void my_font_name(const char *file, char *out, size_t size);

/* FONT TYPE's CLEAN: the program's own Atkinson Hyperlegible, easier to read than the pixel letters. Kept in settings as
 * this file name; my_fonts_find and my_fonts_wear know it like a font added. */
#define MY_FONT_CLEAN "*clean"

/* The fonts kept (read from the folder again), by name. */
int my_fonts_load(const char *root);
int my_fonts_count(void);
const struct my_font *my_fonts_at(int i);
const struct my_font *my_fonts_find(const char *file);
/* ADD A FONT: the font at PATH kept (the same name again replaces it); its file name in FILE. False with the reason. */
bool my_fonts_add(const char *root, const char *path, char *file, size_t fileSize, char *err, size_t errSize);
bool my_fonts_remove(const char *root, const char *file);
/* FONT TYPE: FILE's letters as the app's ("" or NULL: Pixel Operator alone). False, and Pixel Operator, when it isn't
 * kept or can't be read. Read again only when FILE changes. */
bool my_fonts_wear(const char *root, const char *file);
/* One of the program's own fonts (B, N bytes) worn the same way, under KEY (read again only when KEY changes); the
 * companion's letters in the APP THEME's face (companion_skin.h). my_fonts_wear takes it off. my_fonts_worn: "". */
bool my_fonts_wear_bytes(const char *key, const unsigned char *b, size_t n);
/* The font worn ("" = none). */
const char *my_fonts_worn(void);

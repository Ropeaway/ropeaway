#pragma once
/* MY LOOK's own themes (upstream's ThemeDraft / ThemeFiles): kept as DATA/look/themes/theme-<id>.json, ids from
 * PD_FIRST_MY_THEME, in docs/manual/windows.md's format (only "name" and "color" needed):
 *   { "name": "MIDNIGHT", "color": "#3D6FE0", "tint": 0.5, "textColor": "#203040", "secondColor": "#E05A3D" }
 * A file is checked before it's kept (size, JSON, a name and a colour, every colour a #RRGGBB). The core draws them
 * (pd_my_themes.c); fields the desktop doesn't draw yet (page, darkPage, glows, the font) are kept as they came, so an
 * EXPORT gives them back. Pure apart from the files, so test_my_themes.c checks it. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pd_style.h"

#define MY_THEME_FILE_BYTES (16 * 1024) // LookLimits.THEME_CHARS

struct my_theme {
  struct pd_theme_spec spec;
  bool darkPage, hasPage;
  uint32_t page;
  int glowCount;
  uint32_t glows[5];
  char fontFile[64];
};

/* TEXT as a theme (its id left as it is); false with the reason in ERR ("The theme has no color"). */
bool my_theme_parse(const char *text, struct my_theme *t, char *err, size_t errSize);
/* T as a theme file's text (what EXPORT writes and the folder keeps). */
void my_theme_json(const struct my_theme *t, char *out, size_t size);
/* A theme's name as kept: capitals, no '|', at most PD_MY_THEME_NAME letters; false when nothing's left. */
bool my_theme_clean_name(const char *raw, char *out, size_t size);
/* "#RRGGBB" / "#AARRGGBB" (the # optional) as 0xRRGGBB. */
bool my_theme_color(const char *s, uint32_t *rgb);

/* The folder's themes, read again and handed to the core (pd_my_themes_set). Their count. */
int my_themes_load(const char *root);
int my_themes_count(void);
const struct my_theme *my_themes_at(int i);
const struct my_theme *my_themes_find(int id);
/* CREATE A THEME: a new one ("MY THEME", numbered) in COLOR; its id, or -1 with the reason. */
int my_themes_create(const char *root, uint32_t color, char *err, size_t errSize);
/* ADD A THEME: the theme file at PATH kept as a new theme (a name already taken gets a number); its id, or -1. */
int my_themes_add_file(const char *root, const char *path, char *err, size_t errSize);
/* Saves T (an edit: its name made free of the others'). */
bool my_themes_save(const char *root, const struct my_theme *t);
bool my_themes_delete(const char *root, int id);
/* EXPORT: T's file written into DIR as <NAME>.json; the path in OUT. */
bool my_themes_export(const struct my_theme *t, const char *dir, char *out, size_t size);

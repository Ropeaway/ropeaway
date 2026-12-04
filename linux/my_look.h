#pragma once
/* MY LOOK's pictures (upstream's CustomLook / LookLimits): the player's own pictures behind the game list
 * (APP BACKGROUND), behind the companion (COMPANION BACKGROUND) and beside the game (SIDE BARS' LEFT BAR / RIGHT BAR).
 * Kept in DATA/look/ as <base>.<kind> (app-background.png, bar-left.jpg...), one file a slot, under the names the
 * app uses. A picked file is checked first (its kind by its bytes, never its name; its size; its sides), and only a
 * picture that passes is kept. A GIF shows its first frame. Pure apart from the files, so test_my_look.c checks it. */
#include <stdbool.h>
#include <stddef.h>

#include "pd_ui.h"
#include "pd_style.h"

#define MY_LOOK_PICTURE_BYTES (40 * 1024 * 1024) // a picture as picked
#define MY_LOOK_MIN_SIDE 16                       // its sides: at least this
#define MY_LOOK_MAX_SIDE 8192                     // ... and at most this
#define MY_LOOK_MAX_PIXELS (40L * 1000 * 1000)    // ... and this many pixels in all
#define MY_LOOK_KEPT_SIDE 2048                    // shown from a copy at most this long a side

/* The slot's file name without its kind ("app-background") and its row's name ("APP BACKGROUND"). */
const char *my_look_base(int slot);
const char *my_look_label(int slot);

/* Keeps the picture at [source] as [slot]'s (any other kind kept for it before goes). False with the reason in
 * [err] ("That picture is too big (40 MB at most)"), and nothing changed. */
bool my_look_add(const char *root, int slot, const char *source, char *err, size_t errSize);
/* Removes [slot]'s picture; true if there was one. */
bool my_look_remove(const char *root, int slot);
/* 1 << each slot with a picture kept. Read from the folder the first time, then kept up to date by add / remove. */
unsigned my_look_pictures(const char *root);
/* [slot]'s picture, decoded (and scaled down to MY_LOOK_KEPT_SIDE) the first time it's asked for; NULL: none, or
 * it can't be read. Its gen changes when the picture does. */
const struct pd_picture *my_look_get(const char *root, int slot);

/* What the settings put where: the picture behind the game list, behind the companion, and SIDE BARS' two (NULL
 * where the look's own shows). */
const struct pd_picture *my_look_app(const char *root, const struct pd_settings *st);
const struct pd_picture *my_look_companion(const char *root, const struct pd_settings *st);
const struct pd_picture *my_look_bar(const char *root, const struct pd_settings *st, bool right);

/* Forgets every decoded picture (the next ask reads the folder again). */
void my_look_forget(void);

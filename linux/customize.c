#include "customize.h"

#include <stdio.h>
#include <string.h>

#include "app_theme.h"
#include "my_fonts.h"
#include "pd_menu.h"
#include "pd_settings.h"
#include "pd_style.h"
#include "pd_tr.h"

static const char *const SIZES[3] = {"SMALL", "MEDIUM", "LARGE"};
static const char *const DARKS[3] = {"OFF", "ON", "AUTO"};

void customize_take(struct customize_look *look, const struct pd_settings *st) {
  memset(look, 0, sizeof *look);
  look->viewModern = st->viewModern;
  look->theme = st->theme;
  look->darkMode = st->darkMode;
  look->darkAuto = st->darkAuto;
  snprintf(look->font, sizeof look->font, "%s", st->font);
  look->uiSize = st->uiSize;
  look->uiSizeDocked = st->uiSizeDocked;
  look->appBackground = st->appBackground;
  look->companionBackground = st->companionBackground;
  look->appTheme = st->appTheme;
}

void customize_put(const struct customize_look *look, struct pd_settings *st) {
  st->viewModern = look->viewModern;
  st->theme = look->theme;
  st->darkMode = look->darkMode;
  st->darkAuto = look->darkAuto;
  snprintf(st->font, sizeof st->font, "%s", look->font);
  st->uiSize = look->uiSize;
  st->uiSizeDocked = look->uiSizeDocked;
  st->appBackground = look->appBackground;
  st->companionBackground = look->companionBackground;
  st->appTheme = look->appTheme;
}

/* DARK MODE as its three choices: 0 OFF, 1 ON, 2 AUTO. */
static int dark_choice(bool mode, bool automatic) { return automatic ? 2 : mode ? 1 : 0; }

bool customize_same(const struct customize_look *a, const struct customize_look *b) {
  return a->viewModern == b->viewModern && a->theme == b->theme &&
         dark_choice(a->darkMode, a->darkAuto) == dark_choice(b->darkMode, b->darkAuto) && !strcmp(a->font, b->font) &&
         a->uiSize == b->uiSize && a->uiSizeDocked == b->uiSizeDocked && a->appBackground == b->appBackground &&
         a->companionBackground == b->companionBackground && a->appTheme == b->appTheme;
}

const char *customize_title(int step, bool docked) {
  switch (step) {
  case CUSTOMIZE_VIEW: return "VIEW";
  case CUSTOMIZE_THEME: return "THEME";
  case CUSTOMIZE_DARK: return "DARK MODE";
  case CUSTOMIZE_FONT: return "FONT TYPE";
  case CUSTOMIZE_SIZE: return docked ? "UI SIZE ON TV" : "UI SIZE";
  case CUSTOMIZE_APP_BG: return "APP BACKGROUND";
  case CUSTOMIZE_COMPANION_BG: return "COMPANION BACKGROUND";
  case CUSTOMIZE_APP_THEME: return "APP THEME";
  }
  return "";
}

const char *customize_line(int step, const struct pd_settings *st) {
  switch (step) {
  case CUSTOMIZE_VIEW: return "The whole app's look: pixel art, or smooth and round like the newer games.";
  case CUSTOMIZE_THEME:
    // MODERN's cards keep their own colours (pd_look_apply): the theme shows in RETRO, and on APP THEME's windows.
    if (st->viewModern)
      return "MODERN keeps its own colors: a theme shows in the RETRO view.";
    return "The companion wears the APP THEME's colors, or a theme of your own (MY LOOK, CREATE A THEME).";
  case CUSTOMIZE_DARK: return "A theme colors the app and the companion. DARK MODE dims them for the night.";
  case CUSTOMIZE_FONT: return "The letters everywhere in the app. Your own: ADD A FONT (TTF or OTF).";
  case CUSTOMIZE_SIZE: return "How big the menus, the companion and their letters are.";
  case CUSTOMIZE_APP_BG: return "A picture of your own behind the game list and SETTINGS.";
  case CUSTOMIZE_COMPANION_BG: return "A picture of your own behind the companion, shown here as it will be there.";
  case CUSTOMIZE_APP_THEME: return "How the app looks outside a game: the game list's layout and the menus' windows.";
  }
  return "";
}

static int add(struct customize_choice *out, int n, int value, const char *text) {
  if (n >= CUSTOMIZE_CHOICES)
    return n;
  snprintf(out[n].text, sizeof out[n].text, "%s", text);
  out[n].value = value;
  return n + 1;
}

int customize_choices(int step, const struct pd_settings *st, bool docked, unsigned pictures,
                      struct customize_choice *out, int *now) {
  int n = 0, at = 0;
  switch (step) {
  case CUSTOMIZE_VIEW:
    n = add(out, n, 0, "RETRO\tTHE PIXEL LOOK");
    n = add(out, n, 1, "MODERN\tA SMOOTH, MODERN ONE");
    at = st->viewModern ? 1 : 0;
    break;
  case CUSTOMIZE_THEME:
    // THEME: the look's own colours (STICKER, HANDHELD or NIGHT TRAIL, as APP THEME is) or one of the player's.
    n = add(out, n, PD_THEME_FOLLOWS_LOOK, "THE LOOK'S\tCOLOURS OF THE APP THEME");
    for (int i = pd_theme_count; i < pd_theme_total(); i++) {
      const struct pd_theme *t = pd_theme_at(i);
      if (t->id == st->theme)
        at = n;
      n = add(out, n, t->id, t->label);
    }
    break;
  case CUSTOMIZE_DARK:
    n = add(out, n, 0, "OFF\tLIGHT");
    n = add(out, n, 1, "ON\tDARK");
    if (pd_settings_system_dark)
      n = add(out, n, 2, "AUTO\tAS THE SYSTEM IS");
    at = dark_choice(st->darkMode, st->darkAuto && pd_settings_system_dark);
    break;
  case CUSTOMIZE_FONT: {
    n = add(out, n, -1, "PIXEL\tTHE APP'S OWN");
    if (!strcmp(st->font, MY_FONT_CLEAN))
      at = n;
    n = add(out, n, -2, "CLEAN\tEASIER TO READ");
    const struct my_font *worn = my_fonts_find(st->font);
    for (int i = 0; i < my_fonts_count(); i++) {
      if (my_fonts_at(i) == worn)
        at = n;
      n = add(out, n, i, my_fonts_at(i)->name);
    }
    if (my_fonts_count() < MY_FONTS_MAX)
      n = add(out, n, CUSTOMIZE_ADD, "ADD A FONT");
    break;
  }
  case CUSTOMIZE_SIZE:
    n = add(out, n, 0, "SMALL\tMORE ON SCREEN");
    n = add(out, n, 1, "MEDIUM\tTHE USUAL");
    n = add(out, n, 2, "LARGE\tBIG TEXT, FROM A DISTANCE");
    at = docked ? st->uiSizeDocked : st->uiSize;
    if (at < 0 || at > 2)
      at = docked ? 2 : 1;
    break;
  case CUSTOMIZE_APP_BG:
  case CUSTOMIZE_COMPANION_BG: {
    // As MY LOOK offers them: MY PICTURE once there's one, SAME AS APP once the app has one; a choice that isn't
    // there any more reads as DEFAULT.
    bool app = pictures & 1u << PD_LOOK_SLOT_APP, comp = pictures & 1u << PD_LOOK_SLOT_COMPANION;
    bool companion = step == CUSTOMIZE_COMPANION_BG, own = companion ? comp : app;
    int cur = companion ? st->companionBackground : st->appBackground;
    n = add(out, n, PD_LOOK_BG_DEFAULT, pd_look_bg_name(PD_LOOK_BG_DEFAULT));
    if (own) {
      if (cur == PD_LOOK_BG_PICTURE)
        at = n;
      n = add(out, n, PD_LOOK_BG_PICTURE, pd_look_bg_name(PD_LOOK_BG_PICTURE));
    }
    if (companion && app) {
      if (cur == PD_LOOK_BG_SAME_AS_APP)
        at = n;
      n = add(out, n, PD_LOOK_BG_SAME_AS_APP, pd_look_bg_name(PD_LOOK_BG_SAME_AS_APP));
    }
    n = add(out, n, CUSTOMIZE_ADD, own ? "CHOOSE A PICTURE" : "ADD A PICTURE");
    break;
  }
  case CUSTOMIZE_APP_THEME:
    // Only Ropeaway's own looks (the old CLASSIC, SHOWCASE, CAROUSEL and RETRO are no longer offered, 2026-12-12).
    n = add(out, n, APP_THEME_STICKER, "STICKER\tCREAM, SAGE AND INK");
    n = add(out, n, APP_THEME_HANDHELD, "HANDHELD\tPURPLE SHELL, GREEN SCREEN");
    n = add(out, n, APP_THEME_NIGHT, "NIGHT TRAIL\tDIM AND WARM, FOR THE DARK");
    at = 0;
    for (int i = 0; i < n; i++)
      if (out[i].value == st->appTheme)
        at = i;
    break;
  }
  if (now)
    *now = at < n ? at : 0;
  return n;
}

void customize_choose(int step, struct pd_settings *st, bool docked, int value) {
  if (value == CUSTOMIZE_ADD)
    return;
  switch (step) {
  case CUSTOMIZE_VIEW: st->viewModern = value == 1; break;
  case CUSTOMIZE_THEME: st->theme = value; break;
  case CUSTOMIZE_DARK:
    st->darkAuto = value == 2;
    if (value != 2)
      st->darkMode = value == 1;
    else
      pd_settings_follow_system(st);
    break;
  case CUSTOMIZE_FONT: {
    const struct my_font *f = value >= 0 ? my_fonts_at(value) : NULL;
    snprintf(st->font, sizeof st->font, "%s", value == -2 ? MY_FONT_CLEAN : f ? f->file : "");
    break;
  }
  case CUSTOMIZE_SIZE:
    if (docked)
      st->uiSizeDocked = value;
    else
      st->uiSize = value;
    break;
  case CUSTOMIZE_APP_BG: st->appBackground = value; break;
  case CUSTOMIZE_COMPANION_BG: st->companionBackground = value; break;
  case CUSTOMIZE_APP_THEME: st->appTheme = value; break;
  }
}

void customize_put_step(int step, const struct customize_look *look, struct pd_settings *st, bool docked) {
  switch (step) {
  case CUSTOMIZE_VIEW: st->viewModern = look->viewModern; break;
  case CUSTOMIZE_THEME: st->theme = look->theme; break;
  case CUSTOMIZE_DARK:
    st->darkMode = look->darkMode;
    st->darkAuto = look->darkAuto;
    break;
  case CUSTOMIZE_FONT: snprintf(st->font, sizeof st->font, "%s", look->font); break;
  case CUSTOMIZE_SIZE:
    if (docked)
      st->uiSizeDocked = look->uiSizeDocked;
    else
      st->uiSize = look->uiSize;
    break;
  case CUSTOMIZE_APP_BG: st->appBackground = look->appBackground; break;
  case CUSTOMIZE_COMPANION_BG: st->companionBackground = look->companionBackground; break;
  case CUSTOMIZE_APP_THEME: st->appTheme = look->appTheme; break;
  }
}

static const char *theme_name(int id) {
  const struct pd_theme *t = id >= PD_FIRST_MY_THEME ? pd_theme_find(id) : NULL;
  return t ? t->label : "THE LOOK'S";
}
static const char *font_name(const char *file) {
  if (!*file)
    return "PIXEL";
  const struct my_font *f = my_fonts_find(file);
  return f ? f->name : file; // a font removed since: its file's name
}
static const char *size_name(int size, int fallback) { return SIZES[size >= 0 && size < 3 ? size : fallback]; }

static int change(char rows[][CUSTOMIZE_ROW], int n, int max, const char *label, const char *now, const char *was) {
  if (n >= max)
    return n;
  char before[CUSTOMIZE_ROW];
  PD_TRF1(before, "WAS {0}", pd_tr(was));
  if (snprintf(rows[n], CUSTOMIZE_ROW, "%s\t" PD_MENU_MUTED "%s, %s", label, pd_tr(now), before) >= CUSTOMIZE_ROW)
    rows[n][CUSTOMIZE_ROW - 1] = 0; // a long name cut (the row is cut to the window anyway)
  return n + 1;
}

int customize_changes(const struct customize_look *a, const struct customize_look *b, bool docked,
                      char rows[][CUSTOMIZE_ROW], int max) {
  int n = 0;
  if (a->viewModern != b->viewModern)
    n = change(rows, n, max, "VIEW", b->viewModern ? "MODERN" : "RETRO", a->viewModern ? "MODERN" : "RETRO");
  if (a->theme != b->theme)
    n = change(rows, n, max, "THEME", theme_name(b->theme), theme_name(a->theme));
  int da = dark_choice(a->darkMode, a->darkAuto), db = dark_choice(b->darkMode, b->darkAuto);
  if (da != db)
    n = change(rows, n, max, "DARK MODE", DARKS[db], DARKS[da]);
  if (strcmp(a->font, b->font))
    n = change(rows, n, max, "FONT TYPE", font_name(b->font), font_name(a->font));
  if (docked ? a->uiSizeDocked != b->uiSizeDocked : a->uiSize != b->uiSize)
    n = change(rows, n, max, docked ? "UI SIZE ON TV" : "UI SIZE",
               docked ? size_name(b->uiSizeDocked, 2) : size_name(b->uiSize, 1),
               docked ? size_name(a->uiSizeDocked, 2) : size_name(a->uiSize, 1));
  if (a->appBackground != b->appBackground)
    n = change(rows, n, max, "APP BACKGROUND", pd_look_bg_name(b->appBackground), pd_look_bg_name(a->appBackground));
  if (a->companionBackground != b->companionBackground)
    n = change(rows, n, max, "COMPANION BACKGROUND", pd_look_bg_name(b->companionBackground),
               pd_look_bg_name(a->companionBackground));
  if (a->appTheme != b->appTheme)
    n = change(rows, n, max, "APP THEME", app_theme_name(b->appTheme), app_theme_name(a->appTheme));
  return n;
}

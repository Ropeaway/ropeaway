/* GPL-3.0, see ../NOTICE. CUSTOMIZE (customize.h): each step offers what its row offers (THEME's list, MY LOOK's
 * fonts and pictures), a choice is worn in the settings and a step's B puts only that step back, ALL SET names each
 * change with what it was, and UNDO ALL puts every one back. Also the NEW tags past 32 (CUSTOMIZE's is the 33rd). */
#include "app_theme.h"
#include "customize.h"
#include "my_fonts.h"
#include "pd_menu.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_style.h"
#include "pd_ui.h"

#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int systemDark = 1;
static int system_dark(void) { return systemDark; }

static int find(const struct customize_choice *c, int n, const char *text) {
  for (int i = 0; i < n; i++)
    if (!strncmp(c[i].text, text, strlen(text)))
      return i;
  return -1;
}

static void test_take_put(void) {
  struct pd_settings st;
  pd_settings_defaults(&st);
  struct customize_look start;
  customize_take(&start, &st);
  struct pd_settings was = st;
  st.viewModern = !st.viewModern;
  st.theme = pd_theme_at(1)->id;
  st.darkMode = true;
  snprintf(st.font, sizeof st.font, "mine.ttf");
  st.uiSize = 2;
  st.appBackground = PD_LOOK_BG_PICTURE;
  st.companionBackground = PD_LOOK_BG_SAME_AS_APP;
  st.appTheme = APP_THEME_RETRO;
  struct customize_look now;
  customize_take(&now, &st);
  assert(!customize_same(&start, &now));
  customize_put(&start, &st);
  assert(st.viewModern == was.viewModern && st.theme == was.theme && st.darkMode == was.darkMode);
  assert(!strcmp(st.font, was.font) && st.uiSize == was.uiSize && st.appTheme == was.appTheme);
  assert(st.appBackground == was.appBackground && st.companionBackground == was.companionBackground);
  customize_take(&now, &st);
  assert(customize_same(&start, &now));
}

static void test_choices(void) {
  struct pd_settings st;
  pd_settings_defaults(&st);
  struct customize_choice c[CUSTOMIZE_CHOICES];
  int now = -1;
  // VIEW: RETRO, MODERN; the one on is the cursor's.
  st.viewModern = true;
  assert(customize_choices(CUSTOMIZE_VIEW, &st, false, 0, c, &now) == 2 && now == 1);
  customize_choose(CUSTOMIZE_VIEW, &st, false, c[0].value);
  assert(!st.viewModern);
  // THEME: the look's own colours, then the player's themes (none here). PokeDaisy's colour themes are gone.
  int n = customize_choices(CUSTOMIZE_THEME, &st, false, 0, c, &now);
  assert(n == 1 + pd_my_theme_count() && c[0].value == PD_THEME_FOLLOWS_LOOK && now == 0);
  st.theme = 8; // an old POKeDAISY theme id: the companion wears the look's
  assert(customize_choices(CUSTOMIZE_THEME, &st, false, 0, c, &now) == n && now == 0);
  // The companion follows APP THEME: STICKER, HANDHELD, NIGHT TRAIL.
  assert(pd_theme_worn(8, APP_THEME_STICKER)->id == 30 && pd_theme_worn(0, APP_THEME_HANDHELD)->id == 31);
  assert(pd_theme_worn(0, APP_THEME_NIGHT)->id == 32 && pd_theme_worn(32, APP_THEME_STICKER)->id == 32);
  pd_settings_defaults(&st);
  assert(st.theme == PD_THEME_FOLLOWS_LOOK);
  // The line says when MODERN hides the theme.
  st.viewModern = true;
  assert(strstr(customize_line(CUSTOMIZE_THEME, &st), "MODERN"));
  st.viewModern = false;
  assert(!strstr(customize_line(CUSTOMIZE_THEME, &st), "MODERN"));
  // DARK MODE: AUTO only where the system's can be read; AUTO takes the system's.
  pd_settings_system_dark = NULL;
  assert(customize_choices(CUSTOMIZE_DARK, &st, false, 0, c, &now) == 2);
  pd_settings_system_dark = system_dark;
  assert(customize_choices(CUSTOMIZE_DARK, &st, false, 0, c, &now) == 3 && find(c, 3, "AUTO") == 2);
  st.darkMode = false;
  customize_choose(CUSTOMIZE_DARK, &st, false, 2);
  assert(st.darkAuto && st.darkMode);
  assert(customize_choices(CUSTOMIZE_DARK, &st, false, 0, c, &now) == 3 && now == 2);
  customize_choose(CUSTOMIZE_DARK, &st, false, 0);
  assert(!st.darkAuto && !st.darkMode);
  // UI SIZE: the TV's own while DOCKED.
  st.uiSize = 0;
  st.uiSizeDocked = 2;
  assert(customize_choices(CUSTOMIZE_SIZE, &st, false, 0, c, &now) == 3 && now == 0);
  assert(customize_choices(CUSTOMIZE_SIZE, &st, true, 0, c, &now) == 3 && now == 2);
  assert(!strcmp(customize_title(CUSTOMIZE_SIZE, true), "UI SIZE ON TV"));
  customize_choose(CUSTOMIZE_SIZE, &st, true, 1);
  assert(st.uiSizeDocked == 1 && st.uiSize == 0);
  // The backgrounds: MY PICTURE once there's one, SAME AS APP once the app has one, the file row last.
  assert(customize_choices(CUSTOMIZE_APP_BG, &st, false, 0, c, &now) == 2);
  assert(c[1].value == CUSTOMIZE_ADD && find(c, 2, "ADD A PICTURE") == 1);
  unsigned app = 1u << PD_LOOK_SLOT_APP;
  st.appBackground = PD_LOOK_BG_PICTURE;
  assert(customize_choices(CUSTOMIZE_APP_BG, &st, false, app, c, &now) == 3 && now == 1);
  assert(c[1].value == PD_LOOK_BG_PICTURE && find(c, 3, "CHOOSE A PICTURE") == 2);
  st.companionBackground = PD_LOOK_BG_PICTURE; // its picture is gone: DEFAULT is the one on
  assert(customize_choices(CUSTOMIZE_COMPANION_BG, &st, false, app, c, &now) == 3 && now == 0);
  assert(c[1].value == PD_LOOK_BG_SAME_AS_APP && c[2].value == CUSTOMIZE_ADD);
  customize_choose(CUSTOMIZE_COMPANION_BG, &st, false, CUSTOMIZE_ADD); // the file row changes nothing by itself
  assert(st.companionBackground == PD_LOOK_BG_PICTURE);
  // APP THEME: Ropeaway's three looks only (the old four are no longer offered), the one worn picked.
  st.appTheme = APP_THEME_STICKER;
  assert(customize_choices(CUSTOMIZE_APP_THEME, &st, false, 0, c, &now) == 3);
  assert(c[0].value == APP_THEME_STICKER && c[1].value == APP_THEME_HANDHELD && c[2].value == APP_THEME_NIGHT && now == 0);
  customize_choose(CUSTOMIZE_APP_THEME, &st, false, APP_THEME_NIGHT);
  assert(st.appTheme == APP_THEME_NIGHT);
  assert(customize_choices(CUSTOMIZE_APP_THEME, &st, false, 0, c, &now) == 3 && now == 2);
  { // STICKER is the default, and a saved old look (CLASSIC here) loads as STICKER.
    struct pd_settings d;
    pd_settings_defaults(&d);
    assert(d.appTheme == APP_THEME_STICKER);
    FILE *f = fopen("linux-customize-classic.cfg", "w");
    assert(f);
    fputs("apptheme=0\n", f);
    fclose(f);
    d.appTheme = APP_THEME_RETRO;
    assert(pd_settings_load(&d, "linux-customize-classic.cfg") && d.appTheme == APP_THEME_STICKER);
    f = fopen("linux-customize-classic.cfg", "w");
    assert(f);
    fputs("apptheme=3\n", f); // RETRO
    fclose(f);
    d.appTheme = APP_THEME_NIGHT;
    assert(pd_settings_load(&d, "linux-customize-classic.cfg") && d.appTheme == APP_THEME_STICKER);
    remove("linux-customize-classic.cfg");
  }
  for (int s = 0; s < CUSTOMIZE_STEPS; s++)
    assert(*customize_title(s, false) && *customize_line(s, &st));
}

static void test_fonts(void) {
  char root[160];
  snprintf(root, sizeof root, "%s/pd-customize-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(root));
  my_fonts_load(root);
  struct pd_settings st;
  pd_settings_defaults(&st);
  struct customize_choice c[CUSTOMIZE_CHOICES];
  int now = -1;
  // None added: PIXEL, CLEAN (the program's own), then ADD A FONT.
  assert(customize_choices(CUSTOMIZE_FONT, &st, false, 0, c, &now) == 3 && now == 0);
  assert(c[2].value == CUSTOMIZE_ADD);
  customize_choose(CUSTOMIZE_FONT, &st, false, c[1].value);
  assert(!strcmp(st.font, MY_FONT_CLEAN));
  assert(customize_choices(CUSTOMIZE_FONT, &st, false, 0, c, &now) == 3 && now == 1);
  assert(my_fonts_wear(root, st.font) && !strcmp(my_fonts_worn(), MY_FONT_CLEAN));
  assert(!strcmp(my_fonts_find(st.font)->name, "CLEAN"));
  customize_choose(CUSTOMIZE_FONT, &st, false, c[0].value);
  assert(!*st.font);
  char file[64], err[96];
  assert(my_fonts_add(root, FONTS_DIR "/AtkinsonHyperlegible-Regular.ttf", file, sizeof file, err, sizeof err));
  assert(customize_choices(CUSTOMIZE_FONT, &st, false, 0, c, &now) == 4 && now == 0);
  customize_choose(CUSTOMIZE_FONT, &st, false, c[2].value);
  assert(!strcmp(st.font, file));
  assert(customize_choices(CUSTOMIZE_FONT, &st, false, 0, c, &now) == 4 && now == 2);
  customize_choose(CUSTOMIZE_FONT, &st, false, c[0].value);
  assert(!*st.font);
  // ALL SET names the font by its name.
  struct customize_look a, b;
  customize_take(&a, &st);
  customize_choose(CUSTOMIZE_FONT, &st, false, c[2].value);
  customize_take(&b, &st);
  char rows[CUSTOMIZE_STEPS][CUSTOMIZE_ROW];
  assert(customize_changes(&a, &b, false, rows, CUSTOMIZE_STEPS) == 1);
  char want[CUSTOMIZE_ROW];
  snprintf(want, sizeof want, "FONT TYPE\t" PD_MENU_MUTED "%s, WAS PIXEL", my_fonts_find(file)->name);
  assert(!strcmp(rows[0], want));
  my_fonts_remove(root, file);
  rmdir(root); // best effort: the fonts folder may stay
}

static void test_changes(void) {
  struct pd_settings st;
  pd_settings_defaults(&st);
  st.viewModern = false;
  st.darkAuto = false;
  st.darkMode = false;
  st.uiSize = 1;
  st.appTheme = APP_THEME_CLASSIC;
  struct customize_look a, b;
  customize_take(&a, &st);
  char rows[CUSTOMIZE_STEPS][CUSTOMIZE_ROW];
  assert(customize_changes(&a, &a, false, rows, CUSTOMIZE_STEPS) == 0);
  customize_choose(CUSTOMIZE_VIEW, &st, false, 1);
  customize_choose(CUSTOMIZE_DARK, &st, false, 1);
  customize_choose(CUSTOMIZE_SIZE, &st, false, 2);
  customize_choose(CUSTOMIZE_APP_THEME, &st, false, APP_THEME_RETRO);
  customize_take(&b, &st);
  int n = customize_changes(&a, &b, false, rows, CUSTOMIZE_STEPS);
  assert(n == 4);
  assert(!strcmp(rows[0], "VIEW\t" PD_MENU_MUTED "MODERN, WAS RETRO"));
  assert(!strcmp(rows[1], "DARK MODE\t" PD_MENU_MUTED "ON, WAS OFF"));
  assert(!strcmp(rows[2], "UI SIZE\t" PD_MENU_MUTED "LARGE, WAS MEDIUM"));
  assert(!strncmp(rows[3], "APP THEME\t" PD_MENU_MUTED, 11));
  // DOCKED: UI SIZE is the TV's, so the screen's own change isn't listed.
  assert(customize_changes(&a, &b, true, rows, CUSTOMIZE_STEPS) == 3);
  // B on a page puts back that page's setting alone.
  customize_put_step(CUSTOMIZE_DARK, &a, &st, false);
  assert(!st.darkMode && st.viewModern && st.uiSize == 2);
  customize_put_step(CUSTOMIZE_SIZE, &a, &st, false);
  assert(st.uiSize == 1 && st.viewModern);
  // UNDO ALL.
  customize_put(&a, &st);
  customize_take(&b, &st);
  assert(customize_same(&a, &b) && customize_changes(&a, &b, false, rows, CUSTOMIZE_STEPS) == 0);
}

static void test_new_tags(void) {
  // CUSTOMIZE's NEW is the 33rd bit: the tags are a long long's now.
  assert(PD_NEW_CUSTOMIZE >= 32);
  long long since[PD_NEW_COUNT] = {0};
  long long now = 2000000000LL;
  assert(pd_new_tags_at(since, now) >> PD_NEW_CUSTOMIZE & 1);
  since[PD_NEW_CUSTOMIZE] = now - 8LL * 24 * 60 * 60;
  assert(!(pd_new_tags_at(since, now) >> PD_NEW_CUSTOMIZE & 1));
  assert(pd_new_tags_at(since, now) >> PD_NEW_MY_LOOK & 1);
  assert(!strcmp(pd_new_key(PD_NEW_CUSTOMIZE), "customize"));
}

int main(void) {
  test_take_put();
  test_choices();
  test_fonts();
  test_changes();
  test_new_tags();
  puts("customize: ok");
  return 0;
}

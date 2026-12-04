#pragma once
/* CUSTOMIZE (upstream's CustomizeWizard): one walk through the look's settings, a question a page, each choice worn
 * while the cursor is on it and kept with A; ALL SET lists what changed (KEEP IT / UNDO ALL). The steps are the
 * game list's look settings the desktop has: VIEW, THEME, DARK MODE, FONT TYPE, UI SIZE, APP BACKGROUND, COMPANION
 * BACKGROUND and APP THEME (upstream's IN A GAME, TAB BAR, HOME and BATTLE steps have no setting here outside a game,
 * so they're left out). The choices come from the same lists as the rows that set them (pd_theme_at, my_fonts_at,
 * MY LOOK's pictures). Pure apart from my_fonts' list: test_customize.c checks it. */
#include <stdbool.h>

#include "pd_ui.h"

enum customize_step {
  CUSTOMIZE_VIEW,
  CUSTOMIZE_THEME,
  CUSTOMIZE_DARK,
  CUSTOMIZE_FONT,
  CUSTOMIZE_SIZE,
  CUSTOMIZE_APP_BG,
  CUSTOMIZE_COMPANION_BG,
  CUSTOMIZE_APP_THEME,
  CUSTOMIZE_STEPS
};

#define CUSTOMIZE_ADD (-1000) // a choice that adds a file (ADD A FONT, CHOOSE A PICTURE) rather than wears one
#define CUSTOMIZE_CHOICES 48
#define CUSTOMIZE_ROW 96

/* The settings the steps write: taken at the start, put back by UNDO ALL. */
struct customize_look {
  bool viewModern;
  int theme;
  bool darkMode, darkAuto;
  char font[64];
  int uiSize, uiSizeDocked;
  int appBackground, companionBackground;
  int appTheme;
};

struct customize_choice {
  char text[CUSTOMIZE_ROW]; // the row: "NAME" or "NAME\tWHAT IT IS"
  int value;                // what customize_choose takes (CUSTOMIZE_ADD: the file row)
};

void customize_take(struct customize_look *look, const struct pd_settings *st);
void customize_put(const struct customize_look *look, struct pd_settings *st);
bool customize_same(const struct customize_look *a, const struct customize_look *b);

/* The step's question ("VIEW", "UI SIZE ON TV" while DOCKED) and its line under the list. */
const char *customize_title(int step, bool docked);
const char *customize_line(int step, const struct pd_settings *st);
/* The step's choices into OUT (CUSTOMIZE_CHOICES), their count; *NOW the one worn. PICTURES: MY LOOK's pictures, a
 * bit per enum pd_look_slot. */
int customize_choices(int step, const struct pd_settings *st, bool docked, unsigned pictures,
                      struct customize_choice *out, int *now);
/* A choice's VALUE worn in ST (not saved). DARK MODE's AUTO sets darkAuto (the host follows the system after). */
void customize_choose(int step, struct pd_settings *st, bool docked, int value);
/* One step's settings from LOOK put back in ST (B on its page, SEE BEFORE). */
void customize_put_step(int step, const struct customize_look *look, struct pd_settings *st, bool docked);
/* ALL SET's rows: one per setting that differs, "VIEW\tMODERN, WAS RETRO" (in the words on screen); their count. */
int customize_changes(const struct customize_look *before, const struct customize_look *after, bool docked,
                      char rows[][CUSTOMIZE_ROW], int max);

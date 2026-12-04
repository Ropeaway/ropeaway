/* GPL-3.0, see ../NOTICE. APP THEME's looks (app_theme.h). */
#include "app_theme.h"

#include <string.h>

#include "pd_style.h"

/* Colours are the app's own picks: SHOWCASE's sky blue, CAROUSEL's teal and RETRO's gold cursor keep clear of any
 * console maker's colours. */
const struct app_theme app_themes[APP_THEMES] = {
    {APP_THEME_CLASSIC, "CLASSIC", APP_LAYOUT_GRID, false, false, false, false,
     {{0xE9ECF1, 0xE9ECF1, 0xFFFFFF, 0xD3D8E0, 0, 0, 0, 0, 0x1E2229, 0x6B7280, 0xFF8A1E, 0xFFFFFF, 0xFF8A1E},
      {0x111318, 0x111318, 0x1C1F26, 0x2A2E37, 0, 0, 0, 0, 0xF2F4F8, 0x8B93A1, 0xFF8A1E, 0xFFFFFF, 0xFF8A1E}}},
    {APP_THEME_SHOWCASE, "SHOWCASE", APP_LAYOUT_SHELF, true, false, false, false,
     {{0xF4F6FA, 0xD9E0EB, 0xFFFFFF, 0xC9D1DE, 0, 0, 0, 0, 0x121722, 0x5B6477, 0x121722, 0xFFFFFF, 0x121722},
      {0x0B0E14, 0x182031, 0x1C2330, 0x2C3546, 0, 0, 0, 0, 0xF3F5F9, 0x8A93A6, 0xFFFFFF, 0x0B0E14, 0xFFFFFF}}},
    {APP_THEME_CAROUSEL, "CAROUSEL", APP_LAYOUT_SHELF, true, false, true, true,
     {{0xEEF0F2, 0xEEF0F2, 0xFFFFFF, 0xD5D9DE, 0, 0, 0, 0, 0x23272E, 0x737A86, 0x0FA894, 0xFFFFFF, 0x0FA894},
      {0x2A2D33, 0x2A2D33, 0x363A42, 0x474C56, 0, 0, 0, 0, 0xF2F3F5, 0x9AA0AB, 0x2DD4BF, 0x0F2522, 0x2DD4BF}}},
    {APP_THEME_RETRO, "RETRO", APP_LAYOUT_LIST, false, true, false, false,
     {{0xE8DFC8, 0xD9CDB0, 0xF6F0DE, 0x2B2118, 0xF8F2E2, 0xEADFC4, 0xFFFBEE, 0xB8A888, 0x2B2118, 0x7A6A55, 0xB4442E,
       0xFFFBEE, 0xB4442E},
      {0x070B22, 0x0E1640, 0x1C2C80, 0x05081C, 0x24379A, 0x0F1A5E, 0xE8ECF8, 0x6A74A8, 0xFFFFFF, 0xA8B0D8, 0xFFD84A,
       0x0A0F2C, 0xFFD84A}}},
};

const struct app_theme *app_theme_get(int id) {
  return &app_themes[id > 0 && id < APP_THEMES ? id : 0];
}

const char *app_theme_name(int id) {
  return app_theme_get(id)->name;
}

/* The windows, made from POKéDAISY's own (whatever the companion's THEME is) with the theme's rims, fills and inks:
 * flat one-pixel rims for SHOWCASE and CAROUSEL, RETRO's bevelled rim with its shadowed text. */
struct ink {
  uint32_t rim, fill, listFill, selected, label, value, muted, group, shadow, valueShadow;
  uint32_t page[3];
};
static const struct ink INKS[APP_THEMES][2] = {
    [APP_THEME_SHOWCASE] = {{0xC9D1DE, 0xFFFFFF, 0xFFFFFF, 0xDCEFFC, 0x2A303C, 0x0284C7, 0x8A93A6, 0x0284C7, PD_NO_SHADOW,
                             PD_NO_SHADOW, {0xF4F6FA, 0xF4F6FA, 0xD9E0EB}},
                            {0x2C3546, 0x161C28, 0x11161F, 0x1E3A52, 0xD5DAE3, 0x38BDF8, 0x6B7486, 0x38BDF8, PD_NO_SHADOW,
                             PD_NO_SHADOW, {0x0B0E14, 0x0B0E14, 0x182031}}},
    [APP_THEME_CAROUSEL] = {{0xD5D9DE, 0xFFFFFF, 0xFFFFFF, 0xD7F5F0, 0x2B2F36, 0x0E9F8A, 0x8A909B, 0x0E9F8A, PD_NO_SHADOW,
                             PD_NO_SHADOW, {0xEEF0F2, 0xEEF0F2, 0xD5D9DE}},
                            {0x474C56, 0x363A42, 0x30333A, 0x1F4A46, 0xE6E8EB, 0x2DD4BF, 0x8A909B, 0x2DD4BF, PD_NO_SHADOW,
                             PD_NO_SHADOW, {0x2A2D33, 0x2A2D33, 0x1F2226}}},
    [APP_THEME_RETRO] = {{0, 0xF6F0DE, 0xF2EAD2, 0xE6D6B0, 0x2B2118, 0xB4442E, 0x8A7A62, 0x6A5236, 0xDCCFB2, 0xE8D4C0,
                          {0xE8DFC8, 0xE2D8BE, 0xCFC3A4}},
                         {0, 0x1C2C80, 0x182670, 0x2E46B0, 0xFFFFFF, 0xFFD84A, 0x9AA4D0, 0x8FD0FF, 0x080C30, 0x3A2A00,
                          {0x070B22, 0x0A1030, 0x0E1640}}},
};

void app_theme_menus(int id) {
  const struct app_theme *t = app_theme_get(id);
  if (t->id == APP_THEME_CLASSIC)
    return;
  int dark = pd_dark ? 1 : 0;
  static struct pd_look looks[APP_THEMES][2];
  struct pd_look *l = &looks[t->id][dark];
  const struct ink *k = &INKS[t->id][dark];
  *l = pd_themes[0].look[dark];
  if (t->id == APP_THEME_RETRO) {
    const struct app_palette *p = &t->pal[dark];
    struct pd_layer rim[3] = {{p->tileEdge, 1}, {p->rim, 2}, {p->rimInner, 1}};
    memcpy(l->title, rim, sizeof rim);
    memcpy(l->list, rim, sizeof rim);
    l->titleCount = l->listCount = 3;
  } else {
    struct pd_layer rim = {k->rim, 1};
    l->title[0] = l->list[0] = rim;
    l->titleCount = l->listCount = 1;
  }
  l->titleFill = k->fill;
  l->listFill = k->listFill;
  l->rowSelected = k->selected;
  l->titleText = l->label = k->label;
  l->titleShadow = l->labelShadow = l->mutedShadow = l->groupTitleShadow = k->shadow;
  l->value = k->value;
  l->valueShadow = k->valueShadow;
  l->muted = k->muted;
  l->groupTitleText = k->group;
  l->groupTitleFill = PD_NO_SHADOW;
  l->divider = k->rim ? k->rim : t->pal[dark].rimInner;
  l->onBackdrop = t->pal[dark].text;
  l->onBackdropShadow = t->id == APP_THEME_RETRO ? k->shadow : PD_NO_SHADOW;
  l->tabSelectedFill = t->pal[dark].accent;
  l->tabIdleFill = k->listFill;
  pd_cur = l;
  for (int i = 0; i < 3; i++)
    pd_backdrop_colors[i] = k->page[i];
}

/* GPL-3.0, see ../NOTICE. The companion in the APP THEME's look (companion_skin.h). */
#include "companion_skin.h"

#include "app_theme.h"
#include "pd_style.h"
#include "ui_kit.h"

static float luma(uint32_t c) {
  return (0.2126f * (c >> 16 & 0xFF) + 0.7152f * (c >> 8 & 0xFF) + 0.0722f * (c & 0xFF)) / 255;
}

/* A toward b by k (0..1). */
static uint32_t mix(uint32_t a, uint32_t b, float k) {
  uint32_t out = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    float x = (a >> sh & 0xFF) * (1 - k) + (b >> sh & 0xFF) * k;
    out |= (uint32_t)(x + 0.5f) << sh;
  }
  return out;
}

/* One side (light or dark) of a theme's windows, from the kit's look. The frames keep the pixel look's widths (3 for
 * a title, 7 for a list) so every page lands where it does in RETRO; the outer [rim] pixels are the look's outline. */
static void look_from(const struct uk_look *k, int rim, struct pd_look *l) {
  bool darkCard = luma(k->card) < 0.5f;
  *l = pd_modern_looks[darkCard ? 1 : 0]; // the flat, unshadowed text and the badges' colours
  uint32_t card = k->card;
  // The picked row: the settings page's (settings_view.c): NIGHT TRAIL's amber faintly over the card, STICKER's
  // green; HANDHELD's dark green would hide the ink, so a shade of it over the LCD green.
  uint32_t sel = k->theme == APP_THEME_NIGHT ? mix(card, k->accent, 0.28f)
                 : k->theme == APP_THEME_HANDHELD ? mix(card, k->sel, 0.22f)
                                                  : k->sel;
  l->title[0] = (struct pd_layer){k->edge, rim};
  l->title[1] = (struct pd_layer){card, 3 - rim};
  l->titleCount = 2;
  l->list[0] = (struct pd_layer){k->edge, rim};
  l->list[1] = (struct pd_layer){card, 7 - rim};
  l->listCount = 2;
  l->chip[0] = (struct pd_layer){k->edge, 1};
  l->chipCount = 1;
  l->titleFill = l->listFill = card;
  l->titleText = l->label = k->ink;
  l->rowSelected = l->featureFill = l->tabSelectedFill = sel;
  l->tabIdleFill = card;
  l->value = l->featureText = l->fieldMoveText = k->accent;
  l->muted = k->muted;
  l->groupTitleFill = PD_NO_SHADOW; // the section names as the settings page's: plain, in the accent
  l->groupTitleText = k->accent;
  l->frameDark = k->edge;
  l->frameLight = mix(card, k->edge, 0.25f);
  l->divider = mix(card, k->edge, 0.22f);
  l->imageWell = mix(card, k->edge, 0.08f);
  l->hintBar = k->accent;
  // Text straight on the page: the ink, or the card's colour on a dark page (as the settings page's page_ink).
  l->onBackdrop = luma(k->page) < 0.45f && luma(k->ink) < 0.45f ? card : k->ink;
  l->titleShadow = l->labelShadow = l->valueShadow = l->mutedShadow = l->featureShadow = l->fieldMoveShadow =
      l->groupTitleShadow = l->onBackdropShadow = l->hintShadow = PD_NO_SHADOW;
  l->scrim = 0;
}

const struct pd_skin *companion_skin(int appTheme) {
  if (!uk_look_is_new(appTheme))
    return NULL;
  static struct pd_skin skins[3];
  static bool made[3];
  int i = appTheme - APP_THEME_STICKER;
  struct pd_skin *s = &skins[i];
  if (!made[i]) {
    for (int dark = 0; dark < 2; dark++) {
      struct uk_look k;
      uk_look_for(appTheme, dark, &k);
      look_from(&k, appTheme == APP_THEME_STICKER ? 2 : 1, &s->look[dark]);
      s->page[dark][0] = k.page;
      s->page[dark][1] = k.pageLow;
      if (dark == 0) { // the shapes are the same on both sides
        s->radius = appTheme == APP_THEME_HANDHELD ? 4 : 7;
        bool hard = k.shadowX > 0 || k.shadowY > 0;
        s->shadow = hard ? k.shadow : PD_NO_SHADOW;
        s->shadowX = s->shadowY = hard ? 2 : 0;
      }
    }
    made[i] = true;
  }
  return s;
}

int companion_skin_face(int appTheme) {
  struct uk_look k;
  uk_look_for(appTheme, false, &k);
  return k.face;
}

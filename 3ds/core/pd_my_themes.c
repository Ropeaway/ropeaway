// MY LOOK's own themes (upstream's ThemeDraft.spec + themedStylePalette): a theme the player made or added, worked out
// from its colour at run time the way the app's own themes were (POKéDAISY's windows moved to its hue, the greys tinted).
#include "pd_style.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static struct pd_theme customs[PD_MY_THEMES];
static char names[PD_MY_THEMES][PD_MY_THEME_NAME + 1];
static int customCount;

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// NightColors.kt's hsl / rgb: hue 0-360, saturation and lightness 0-1.
static void hsl_of(uint32_t c, float* h, float* s, float* l) {
    float r = (c >> 16 & 0xFF) / 255.0f, g = (c >> 8 & 0xFF) / 255.0f, b = (c & 0xFF) / 255.0f;
    float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b)), d = mx - mn;
    *l = (mx + mn) / 2;
    if (d == 0) {
        *h = *s = 0;
        return;
    }
    *s = d / (1 - fabsf(2 * *l - 1));
    float hh;
    if (mx == r) hh = fmodf((g - b) / d, 6.0f);
    else if (mx == g) hh = (b - r) / d + 2;
    else hh = (r - g) / d + 4;
    if (hh < 0) hh += 6;
    *h = hh * 60;
}

uint32_t pd_hsl(float h, float s, float l) {
    h = fmodf(h, 360.0f);
    if (h < 0) h += 360;
    float c = (1 - fabsf(2 * l - 1)) * s, x = c * (1 - fabsf(fmodf(h / 60, 2.0f) - 1)), m = l - c / 2;
    float r, g, b;
    switch ((int) (h / 60) > 5 ? 5 : (int) (h / 60)) {
    case 0: r = c, g = x, b = 0; break;
    case 1: r = x, g = c, b = 0; break;
    case 2: r = 0, g = c, b = x; break;
    case 3: r = 0, g = x, b = c; break;
    case 4: r = x, g = 0, b = c; break;
    default: r = c, g = 0, b = x; break;
    }
    int R = (int) lroundf(clampf(r + m, 0, 1) * 255), G = (int) lroundf(clampf(g + m, 0, 1) * 255),
        B = (int) lroundf(clampf(b + m, 0, 1) * 255);
    return (uint32_t) (R << 16 | G << 8 | B);
}

float pd_hue_of(uint32_t c) {
    float h, s, l;
    hsl_of(c, &h, &s, &l);
    return h;
}

// Color.rehued: a colour of the style's own family (RETRO's blues, 195-250) moved to [to], calmer for greens / yellows.
static uint32_t rehued(uint32_t c, float to) {
    float h, s, l;
    hsl_of(c, &h, &s, &l);
    if (s < 0.04f || h < 195 || h > 250) return c;
    float calm = to >= 45 && to <= 175 ? 0.6f : 1;
    float s2 = s > 0.35f ? s * calm : s;
    float l2 = calm < 1 && s > 0.35f && l >= 0.45f && l <= 0.9f ? l - 0.06f : l;
    return pd_hsl(to, s2, l2);
}

// Color.themed: greys and whites take the hue by [wash]; colours over 0.5 saturation keep theirs.
static uint32_t themed(uint32_t c, float hue, float wash) {
    if (wash <= 0) return c;
    float h, s, l;
    hsl_of(c, &h, &s, &l);
    if (s > 0.5f) return c;
    if (s >= 0.08f && fabsf(fmodf(h - hue + 540, 360) - 180) < 4) return c;
    float l2 = l > 0.95f ? 0.95f + (l - 0.95f) * 0.4f : l;
    float edge = fabsf(2 * l2 - 1);
    float reach = (1 - edge * edge * edge) * (l2 < 0.5f ? 0.55f + 0.6f * l2 : 1);
    return pd_hsl(hue, fmaxf(s * 0.5f, wash * reach), l2);
}

static uint32_t paint(uint32_t c, float hue, float wash) {
    if (c == PD_NO_SHADOW) return c;
    return themed(rehued(c, hue), hue, wash);
}

static void paint_layers(struct pd_layer* l, int n, float hue, float wash) {
    for (int i = 0; i < n; i++) l[i].color = paint(l[i].color, hue, wash);
}

// Every colour of [look] in [hue]; the bands (title, section, tabs) in [band]'s.
static void paint_look(struct pd_look* look, float hue, float band, float wash) {
    paint_layers(look->title, look->titleCount, band, wash);
    paint_layers(look->list, look->listCount, hue, wash);
    paint_layers(look->chip, look->chipCount, band, wash);
    uint32_t* windows[] = {&look->listFill, &look->rowSelected, &look->label, &look->labelShadow, &look->value,
                           &look->valueShadow, &look->success, &look->featureFill, &look->featureText,
                           &look->featureShadow, &look->muted, &look->mutedShadow, &look->frameDark, &look->frameLight,
                           &look->onBackdrop, &look->onBackdropShadow, &look->tabIdleFill, &look->divider,
                           &look->badgeText, &look->newBadge, &look->favorite, &look->imageWell, &look->hintBar,
                           &look->hintShadow};
    for (size_t i = 0; i < sizeof windows / sizeof *windows; i++) *windows[i] = paint(*windows[i], hue, wash);
    uint32_t* bands[] = {&look->titleFill, &look->titleText, &look->titleShadow, &look->tabSelectedFill,
                         &look->groupTitleFill, &look->groupTitleText, &look->groupTitleShadow};
    for (size_t i = 0; i < sizeof bands / sizeof *bands; i++) *bands[i] = paint(*bands[i], band, wash);
}

// ThemeDraft's brighter / nightText.
static uint32_t brighter(uint32_t c) {
    float lum = (0.299f * (c >> 16 & 0xFF) + 0.587f * (c >> 8 & 0xFF) + 0.114f * (c & 0xFF)) / 255;
    return lum >= 0.6f ? c : pd_hsl(pd_hue_of(c), 1, 0.7f);
}

void pd_my_theme_build(const struct pd_theme_spec* t, struct pd_theme* out, const char* label) {
    const struct pd_theme* base = &pd_themes[0]; // POKéDAISY: the default, its windows the style's own blues
    float hue = pd_hue_of(t->color), wash = clampf(t->tint / 100.0f, 0, 1);
    float band = t->hasSecond ? pd_hue_of(t->second) : hue;
    memset(out, 0, sizeof *out);
    out->id = t->id;
    out->label = label;
    out->wash = t->noGameTint ? 0xFFFFFF : t->hasGameTint ? t->gameTint : pd_hsl(hue, 0.8f, 0.9f);
    for (int dark = 0; dark < 2; dark++) {
        struct pd_look* l = &out->look[dark];
        *l = base->look[dark];
        paint_look(l, hue, band, wash);
        l->value = dark ? (t->hasDarkColor ? t->darkColor : brighter(t->color)) : t->color;
        l->groupTitleText = l->value; // ThemeSpec.value: the values and the section titles
        uint32_t text = 0;
        bool hasText = false;
        if (dark && t->hasDarkText) text = t->darkText, hasText = true;
        else if (dark && t->hasText) text = pd_hsl(pd_hue_of(t->text), 0.35f, 0.84f), hasText = true;
        else if (!dark && t->hasText) text = t->text, hasText = true;
        if (hasText) l->label = l->titleText = text;
    }
}

void pd_my_themes_set(const struct pd_theme_spec* specs, int n) {
    customCount = 0;
    for (int i = 0; i < n && customCount < PD_MY_THEMES; i++) {
        if (specs[i].id < PD_FIRST_MY_THEME) continue;
        snprintf(names[customCount], sizeof names[customCount], "%s", specs[i].name);
        pd_my_theme_build(&specs[i], &customs[customCount], names[customCount]);
        customCount++;
    }
}

int pd_my_theme_count(void) { return customCount; }

int pd_theme_total(void) { return pd_theme_count + customCount; }

const struct pd_theme* pd_theme_at(int i) {
    if (i < 0) return NULL;
    if (i < pd_theme_count) return &pd_themes[i];
    i -= pd_theme_count;
    return i < customCount ? &customs[i] : NULL;
}

const struct pd_theme* pd_theme_worn(int theme, int appTheme) {
    const struct pd_theme* t = theme != PD_THEME_FOLLOWS_LOOK ? pd_theme_find(theme) : NULL;
    if (t) return t;
    // APP THEME 4, 5, 6 (linux/app_theme.h: STICKER, HANDHELD, NIGHT) wear themes 30, 31, 32.
    int k = appTheme >= 4 && appTheme <= 6 ? appTheme - 4 : 0;
    return k < pd_theme_count ? &pd_themes[k] : &pd_themes[0];
}

const struct pd_theme* pd_theme_find(int id) {
    for (int i = 0; i < pd_theme_total(); i++)
        if (pd_theme_at(i)->id == id) return pd_theme_at(i);
    return NULL;
}

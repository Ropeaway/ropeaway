#include "pd_style.h"
#include "pd_tr.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "pd_games.h"
#include "pd_gb.h"
#include "pd_icons_gen.h"
#include "pd_ui.h"

const struct pd_look* pd_cur = &pd_themes[0].look[0];
int pd_gb_look;
uint32_t pd_gb_ink = 0x181818, pd_gb_paper = 0xFFFFFF;
uint32_t pd_backdrop_colors[3] = { 0x4AADA5, 0x398C8C, 0x216B63 };

// NIGHT (theme/NightColors.kt): what a dark mode backdrop dims towards.
#define NIGHT 0x12141A

static uint32_t channels(uint32_t a, uint32_t b, int (*f)(int, int, int), int k) {
    uint32_t out = 0;
    for (int sh = 0; sh <= 16; sh += 8) out |= (uint32_t) f((int) (a >> sh & 0xFF), (int) (b >> sh & 0xFF), k) << sh;
    return out;
}

static int multiply(int a, int b, int k) {
    (void) k;
    return a * b / 255;
}

static int mix(int a, int b, int k) {
    return (a * (255 - k) + b * k) / 255;
}

bool pd_dark;
bool pd_modern;
const struct pd_skin* pd_skin;
bool pd_skinned;

#define NS PD_NO_SHADOW
// VIEW MODERN's windows: upstream's CompanionSkins.MODERN (window and text colours) with UiStyle.MODERN's palette for
// the section bands, the cursor row and the keys. The frames keep the pixel look's widths (a hairline, then the fill),
// so every layout lands where it does in RETRO.
const struct pd_look pd_modern_looks[2] = {
    {
        .title = { { 0xD5DCEA, 1 }, { 0xFFFFFF, 2 } }, .titleCount = 2,
        .list = { { 0xD5DCEA, 1 }, { 0xFFFFFF, 6 } }, .listCount = 2,
        .chip = { { 0xCCD5E6, 1 } }, .chipCount = 1,
        .fieldMove = { { 0x2F5BC8, 1 }, { 0x5585EE, 2 } }, .fieldMoveCount = 2,
        .titleFill = 0xFFFFFF, .titleText = 0x232B40, .titleShadow = NS,
        .listFill = 0xFFFFFF, .rowSelected = 0xE5EDFF,
        .label = 0x232B40, .labelShadow = NS, .value = 0x2F62D8, .valueShadow = NS, .success = 0x22A055,
        .fieldMoveText = 0x3D6FE0, .fieldMoveShadow = NS, .featureFill = 0xE5EDFF, .featureText = 0x2F62D8, .featureShadow = NS,
        .muted = 0x7A8399, .mutedShadow = NS, .frameDark = 0xC6CFDF, .frameLight = 0xE8EDF6,
        .onBackdrop = 0x232B40, .onBackdropShadow = NS, .tabSelectedFill = 0xDCE6FF, .tabIdleFill = 0xFFFFFF,
        .groupTitleFill = 0x5A86EA, .groupTitleText = 0xFFFFFF, .groupTitleShadow = NS,
        .divider = 0xE3E8F1, .badgeText = 0xFFFFFF, .newBadge = 0x2F9E44, .favorite = 0xE0A010, .imageWell = 0xF0F3F9,
        .hintBar = 0x3D6FE0, .hintShadow = NS, .scrim = 0,
    },
    {
        .title = { { 0x333D55, 1 }, { 0x222A3D, 2 } }, .titleCount = 2,
        .list = { { 0x333D55, 1 }, { 0x1C2333, 6 } }, .listCount = 2,
        .chip = { { 0x3A4560, 1 } }, .chipCount = 1,
        .fieldMove = { { 0x2A4FB0, 1 }, { 0x5585EE, 2 } }, .fieldMoveCount = 2,
        .titleFill = 0x222A3D, .titleText = 0xE8ECF5, .titleShadow = NS,
        .listFill = 0x1C2333, .rowSelected = 0x2B3A62,
        .label = 0xE8ECF5, .labelShadow = NS, .value = 0x8AAEFF, .valueShadow = NS, .success = 0x5FD68A,
        .fieldMoveText = 0x8AAEFF, .fieldMoveShadow = NS, .featureFill = 0x2B3A62, .featureText = 0x8AAEFF, .featureShadow = NS,
        .muted = 0x98A1B6, .mutedShadow = NS, .frameDark = 0x3A4560, .frameLight = 0x2A3348,
        .onBackdrop = 0xE8ECF5, .onBackdropShadow = NS, .tabSelectedFill = 0x2B3A62, .tabIdleFill = 0x222A3D,
        .groupTitleFill = 0x2F55B8, .groupTitleText = 0xFFFFFF, .groupTitleShadow = NS,
        .divider = 0x2E374C, .badgeText = 0xFFFFFF, .newBadge = 0x3FAF57, .favorite = 0xF2C24A, .imageWell = 0x232B3E,
        .hintBar = 0x2F55B8, .hintShadow = NS, .scrim = 140,
    },
};
#undef NS

// The page's colours (ModernBackdrop): the gradient's top and bottom, then the band the pixel look draws along the foot.
static const uint32_t MODERN_PAGE[2][3] = { { 0xF4F7FD, 0xE2E9F8, 0xD5DCEA }, { 0x151B2B, 0x0E1320, 0x333D55 } };
// VIEW MODERN's corners and the cards' shadow (CompanionSkins.MODERN's radiusScale 2.2 and dropShadow #2E1B2A55).
#define MODERN_RADIUS 7
#define MODERN_SHADOW 0x1B2A55
#define MODERN_SHADOW_ALPHA 46

// The wash and scrim over the game's backdrop right now.
static uint32_t backdropWash = 0xFFFFFF;
static int backdropScrim;

uint32_t pd_backdrop_tint(uint32_t c) {
    return channels(channels(c, backdropWash, multiply, 0), NIGHT, mix, backdropScrim);
}

void pd_look_apply(const struct pd_game* g, const struct pd_settings* s) {
    // LANGUAGE follows the same calls: the setting when given (a call without settings keeps the last), the game's letter.
    static int language = PD_LANG_AUTO;
    if (s) language = s->language;
    pd_tr_apply(language, g ? g->language : 0);
    int dark = s && s->darkMode ? 1 : 0;
    pd_dark = dark;
    const struct pd_theme* theme = s ? pd_theme_worn(s->theme, s->appTheme) : &pd_themes[0];
    const struct pd_game_entry* e = g ? g->entry : NULL;
    const struct pd_gb_config* gb = g && g->cfg ? g->cfg->gb : NULL;
    pd_gb_look = gb != NULL;
    if (gb) {
        // Gen 1's windows by cart (the app's isYellow / Red and Blue's Super Game Boy colours / PureRGB's), Gen 2's for the rest.
        int k = gb->gen == 2 ? PD_GB_LOOK_GEN2 : gb == &pd_gb_red || gb == &pd_gb_blue ? PD_GB_LOOK_RED :
            gb == &pd_gb_pure_red ? PD_GB_LOOK_PURE : PD_GB_LOOK_YELLOW;
        pd_cur = &pd_gb_looks[k][dark];
        pd_gb_ink = pd_cur->label;
        pd_gb_paper = pd_cur->listFill;
    } else {
        pd_cur = &theme->look[dark];
    }
    pd_modern = s && s->viewModern && !gb;
    if (pd_modern) pd_cur = &pd_modern_looks[dark];
    // The host's skin: in a game (not the library, which the host dresses itself), with THEME at THE LOOK'S.
    pd_skinned = pd_skin && g && s && !gb && (s->theme == PD_THEME_FOLLOWS_LOOK || !pd_theme_find(s->theme));
    if (pd_skinned) {
        pd_modern = true;
        pd_cur = &pd_skin->look[dark];
    }
    pd_party_cur = e ? e->party[dark] : pd_party_default[dark];
    pd_bag_cur = e ? e->bag[dark] : pd_bag_default[dark];
    static const uint32_t FIRERED[3] = { 0x4AADA5, 0x398C8C, 0x216B63 };
    static const uint32_t PLAIN[3] = { 0xFFFFFF, 0xFFFFFF, 0xFFFFFF };
    const uint32_t* base = gb ? PLAIN : e ? e->backdrop : FIRERED;
    int scrim = pd_cur->scrim;
    if (scrim && gb) scrim = 230; // Gen 1's white goes nearly black
    backdropWash = theme->wash;
    backdropScrim = scrim;
    for (int i = 0; i < 3; i++) {
        uint32_t c = base[i];
        if (!(gb)) c = channels(c, theme->wash, multiply, 0);
        pd_backdrop_colors[i] = channels(c, NIGHT, mix, scrim);
    }
    if (pd_skinned) {
        pd_backdrop_colors[0] = pd_skin->page[dark][0];
        pd_backdrop_colors[1] = pd_skin->page[dark][1];
        pd_backdrop_colors[2] = pd_cur->frameDark;
    } else if (pd_modern) {
        memcpy(pd_backdrop_colors, MODERN_PAGE[dark], sizeof(pd_backdrop_colors));
    }
}

// A card's soft shadow: its shape a few pixels down, faded out in three steps.
static void modern_shadow(struct pd_canvas* c, int x, int y, int w, int h) {
    for (int k = 3; k >= 1; k--)
        pd_blend_round_rect(c, x - k + 1, y + k, w + 2 * (k - 1), h, MODERN_RADIUS + k, MODERN_SHADOW,
                            MODERN_SHADOW_ALPHA / (k + 1));
}

// A card in the host's skin: its hard shadow, then its rims and fill at the skin's corners.
static int skin_box(struct pd_canvas* c, int x, int y, int w, int h, const struct pd_layer* layers, int n, uint32_t fill) {
    if (pd_skin->shadow != PD_NO_SHADOW)
        pd_round_rect(c, x + pd_skin->shadowX, y + pd_skin->shadowY, w, h, pd_skin->radius, pd_skin->shadow);
    return pd_layered_box(c, x, y, w, h, pd_skin->radius, layers, n, fill);
}

int pd_title_box(struct pd_canvas* c, int x, int y, int w, int h, uint32_t fill) {
    if (pd_skinned && pd_modern) return skin_box(c, x, y, w, h, pd_cur->title, pd_cur->titleCount, fill);
    if (pd_modern) {
        modern_shadow(c, x, y, w, h);
        return pd_layered_box(c, x, y, w, h, MODERN_RADIUS, pd_cur->title, pd_cur->titleCount, fill);
    }
    return pd_layered_box(c, x, y, w, h, 3, pd_cur->title, pd_cur->titleCount, fill);
}

int pd_list_box(struct pd_canvas* c, int x, int y, int w, int h) {
    if (pd_skinned && pd_modern) return skin_box(c, x, y, w, h, pd_cur->list, pd_cur->listCount, PD_LIST_FILL);
    if (pd_modern) {
        modern_shadow(c, x, y, w, h);
        return pd_layered_box(c, x, y, w, h, MODERN_RADIUS, pd_cur->list, pd_cur->listCount, PD_LIST_FILL);
    }
    return pd_layered_box(c, x, y, w, h, 3, pd_cur->list, pd_cur->listCount, PD_LIST_FILL);
}

void pd_modern_page(struct pd_canvas* c, bool dark) {
    const uint32_t* page = MODERN_PAGE[dark ? 1 : 0];
    int w = c->w, h = c->h, big = w > h ? w : h;
    // Two glows (radial, fading straight out to nothing at their radius) and the weave's lines, x + y on a gap.
    float ax = w * 0.12f, ay = h * 0.05f, ar = big * 0.55f, aa = dark ? 0.22f : 0.20f;
    float bx = w * 0.92f, by = h * 0.95f, br = big * 0.5f, ba = dark ? 0.14f : 0.16f;
    int gap = big / 38 > 12 ? big / 38 : 12;
    int weave = dark ? 9 : 13; // 3.5 % / 5 % of 255
    uint32_t weaveInk = dark ? 0xFFFFFF : 0x3D6FE0;
    for (int y = c->cy0; y < c->cy1; y++) {
        int t = h > 1 ? y * 255 / (h - 1) : 0;
        uint32_t base = channels(page[0], page[1], mix, t);
        uint32_t* row = c->px + y * w;
        for (int x = c->cx0; x < c->cx1; x++) {
            uint32_t p = base;
            if ((x + y) % gap == 0) p = channels(p, weaveInk, mix, weave);
            float da = sqrtf((x - ax) * (x - ax) + (y - ay) * (y - ay)) / ar;
            if (da < 1) p = channels(p, 0x5585EE, mix, (int) (aa * (1 - da) * 255));
            float db = sqrtf((x - bx) * (x - bx) + (y - by) * (y - by)) / br;
            if (db < 1) p = channels(p, 0xFF9474, mix, (int) (ba * (1 - db) * 255));
            row[x] = p;
        }
    }
}

const struct pd_picture* pd_look_picture;

// The scaled copy pd_picture_fill keeps: one, for the picture and size last drawn.
static struct {
    const uint32_t* src;
    unsigned gen;
    int w, h, scrim;
    uint32_t* px;
    size_t cap;
} lookScaled;

void pd_picture_fill(struct pd_canvas* c, const struct pd_picture* p, int scrim) {
    if (!p || !p->px || p->w <= 0 || p->h <= 0 || c->w <= 0 || c->h <= 0) return;
    if (scrim < 0) scrim = 0;
    if (scrim > 255) scrim = 255;
    size_t n = (size_t)c->w * (size_t)c->h;
    if (lookScaled.src != p->px || lookScaled.gen != p->gen || lookScaled.w != c->w || lookScaled.h != c->h ||
        lookScaled.scrim != scrim || !lookScaled.px) {
        if (lookScaled.cap < n) {
            uint32_t* grown = realloc(lookScaled.px, n * sizeof *grown);
            if (!grown) return;
            lookScaled.px = grown;
            lookScaled.cap = n;
        }
        // Cropped to fill: the picture's scale is the larger of the two, its middle on the canvas's middle. Each
        // canvas pixel is the mean of the picture's pixels under it (a box filter), so a big photo shrinks smoothly.
        double k = (double)c->w / p->w > (double)c->h / p->h ? (double)c->w / p->w : (double)c->h / p->h;
        double ox = (p->w * k - c->w) / 2, oy = (p->h * k - c->h) / 2;
        const uint32_t night = 0x0E1220;
        for (int y = 0; y < c->h; y++) {
            int sy0 = (int)((y + oy) / k), sy1 = (int)((y + 1 + oy) / k);
            if (sy0 >= p->h) sy0 = p->h - 1;
            if (sy1 <= sy0) sy1 = sy0 + 1;
            if (sy1 > p->h) sy1 = p->h;
            for (int x = 0; x < c->w; x++) {
                int sx0 = (int)((x + ox) / k), sx1 = (int)((x + 1 + ox) / k);
                if (sx0 >= p->w) sx0 = p->w - 1;
                if (sx1 <= sx0) sx1 = sx0 + 1;
                if (sx1 > p->w) sx1 = p->w;
                // At most a 6 x 6 sample of the box: a huge shrink stays quick.
                int stepY = (sy1 - sy0 + 5) / 6, stepX = (sx1 - sx0 + 5) / 6;
                unsigned r = 0, g = 0, b = 0, cnt = 0;
                for (int sy = sy0; sy < sy1; sy += stepY)
                    for (int sx = sx0; sx < sx1; sx += stepX) {
                        uint32_t v = p->px[(size_t)sy * (size_t)p->w + (size_t)sx];
                        r += v >> 16 & 0xFF, g += v >> 8 & 0xFF, b += v & 0xFF, cnt++;
                    }
                r /= cnt, g /= cnt, b /= cnt;
                if (scrim) {
                    r = (r * (255 - scrim) + (night >> 16 & 0xFF) * scrim) / 255;
                    g = (g * (255 - scrim) + (night >> 8 & 0xFF) * scrim) / 255;
                    b = (b * (255 - scrim) + (night & 0xFF) * scrim) / 255;
                }
                lookScaled.px[(size_t)y * (size_t)c->w + (size_t)x] = r << 16 | g << 8 | b;
            }
        }
        lookScaled.src = p->px;
        lookScaled.gen = p->gen;
        lookScaled.w = c->w;
        lookScaled.h = c->h;
        lookScaled.scrim = scrim;
    }
    int x0 = c->cx0 > 0 ? c->cx0 : 0, y0 = c->cy0 > 0 ? c->cy0 : 0;
    int x1 = c->cx1 < c->w ? c->cx1 : c->w, y1 = c->cy1 < c->h ? c->cy1 : c->h;
    for (int y = y0; y < y1; y++)
        if (x1 > x0) memcpy(&c->px[(size_t)y * (size_t)c->w + (size_t)x0], &lookScaled.px[(size_t)y * (size_t)c->w + (size_t)x0], (size_t)(x1 - x0) * 4);
}

bool pd_look_backdrop(struct pd_canvas* c) {
    if (!pd_look_picture) return false;
    // Dark mode: the picture at night, so the light windows and text over it don't glare (upstream's backdropScrim).
    pd_picture_fill(c, pd_look_picture, pd_dark ? 110 : 0);
    return true;
}

void pd_backdrop(struct pd_canvas* c) {
    if (pd_look_backdrop(c)) return;
    if (pd_skinned && pd_modern) {
        // The skin's page: a plain fade from its top colour to its bottom one, as the app's pages are.
        for (int y = c->cy0; y < c->cy1; y++)
            pd_fill(c, c->cx0, y, c->cx1 - c->cx0, 1, channels(PD_BACKDROP_A, PD_BACKDROP_B, mix, c->h > 1 ? y * 255 / (c->h - 1) : 0));
        return;
    }
    if (pd_modern) {
        pd_modern_page(c, pd_dark);
        return;
    }
    for (int y = 0; y < c->h; y += 8) pd_fill(c, 0, y, c->w, 8, pd_backdrop_colors[(y / 8) % 2]);
    pd_fill(c, 0, c->h - 4, c->w, 4, pd_backdrop_colors[2]);
}

void ui_art_at(struct pd_canvas* c, const struct pd_art* art, int x, int y, int scale) {
    int step = scale < 1 ? 2 : 1, px = scale < 1 ? 1 : scale;
    for (int r = 0; r < art->h; r += step) {
        for (int col = 0; art->rows[r][col]; col += step) {
            const char* k = strchr(art->keys, art->rows[r][col]);
            if (k && art->rows[r][col] != '.') pd_fill(c, x + col / step * px, y + r / step * px, px, px, art->colors[k - art->keys]);
        }
    }
}

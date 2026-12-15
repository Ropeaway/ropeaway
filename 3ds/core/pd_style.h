// The FireRed OPTION screen's look, shared by the companion and the ROM list:
// OptionColors (app/.../companion/ui/GbaMenu.kt) and the window boxes built
// from them.
#ifndef PD_STYLE_H
#define PD_STYLE_H

#include <stdint.h>

#include "pd_canvas.h"
#include "pd_font.h"

// OptionColors at this moment (a theme, dark mode, a Game Boy game's windows): pd_look_apply picks one.
struct pd_look {
    struct pd_layer title[4], list[6], chip[4], fieldMove[3];
    int titleCount, listCount, chipCount, fieldMoveCount;
    uint32_t titleFill, titleText, titleShadow, listFill, rowSelected, label, labelShadow, value, valueShadow, success;
    uint32_t fieldMoveText, fieldMoveShadow, featureFill, featureText, featureShadow, muted, mutedShadow, frameDark, frameLight;
    uint32_t onBackdrop, onBackdropShadow, tabSelectedFill, tabIdleFill, groupTitleFill, groupTitleText, groupTitleShadow;
    uint32_t divider, badgeText, newBadge, favorite, imageWell, hintBar, hintShadow;
    int scrim; // over a game's backdrop in dark mode: 0-255
};

struct pd_theme {
    int id;
    const char* label;
    uint32_t wash; // multiplied over a game's backdrop; 0xFFFFFF = none
    bool rainbow, seasonal;
    struct pd_look look[2]; // light, dark
};

extern const struct pd_theme pd_themes[];
extern const int pd_theme_count;

// MY LOOK's own themes (pd_my_themes.c): made in the app or added from a file, worked out from a colour at run time.
// Their ids start at PD_FIRST_MY_THEME; the host hands them over with pd_my_themes_set.
#define PD_MY_THEMES 7 // the THEME pick-list's 16 rows: THE LOOK'S, the 3 looks and these
#define PD_FIRST_MY_THEME 1000
#define PD_MY_THEME_NAME 20
struct pd_theme_spec {
    int id;
    char name[PD_MY_THEME_NAME + 1];
    uint32_t color;            // the values, and the hue the windows take
    int tint;                  // 0-100: how much the windows take it (50)
    bool hasDarkColor, hasText, hasDarkText, hasSecond, hasGameTint, noGameTint;
    uint32_t darkColor;        // values in DARK MODE (else a lighter color)
    uint32_t text, darkText;   // the windows' words
    uint32_t second;           // the bands and tabs
    uint32_t gameTint;         // over a game's backdrop (else a light color; noGameTint: none)
};
void pd_my_themes_set(const struct pd_theme_spec* specs, int n);
int pd_my_theme_count(void);
void pd_my_theme_build(const struct pd_theme_spec* t, struct pd_theme* out, const char* label);
// Every theme: the app's (pd_themes) then the player's. pd_theme_find: NULL when no theme has [id].
int pd_theme_total(void);
const struct pd_theme* pd_theme_at(int i);
const struct pd_theme* pd_theme_find(int id);
// The theme the companion wears. THEME 0 (the default) and any id no theme has (PokeDaisy's old colour themes, gone
// 2026-12-13) follow the APP THEME: STICKER, HANDHELD or NIGHT TRAIL's own colours. A player's own theme stays.
#define PD_THEME_FOLLOWS_LOOK 0
const struct pd_theme* pd_theme_worn(int theme, int appTheme);
// HSL (hue 0-360, saturation and lightness 0-1) to 0xRRGGBB, and a colour's hue.
uint32_t pd_hsl(float h, float s, float l);
float pd_hue_of(uint32_t c);
// The Game Boy games' own windows: Yellow, Red / Blue, PureRed / PureBlue, the Gen 2 games.
enum { PD_GB_LOOK_YELLOW, PD_GB_LOOK_RED, PD_GB_LOOK_PURE, PD_GB_LOOK_GEN2, PD_GB_LOOK_COUNT };
extern const struct pd_look pd_gb_looks[PD_GB_LOOK_COUNT][2];

extern const struct pd_look* pd_cur;
// VIEW MODERN (upstream's UiStyle.MODERN palette under CompanionSkins.MODERN): white cards with a hairline rim and a soft
// shadow on a pale page, larger corners, no text shadows. pd_look_apply sets pd_modern from settings.viewModern; a Game
// Boy game keeps its own windows.
extern bool pd_modern;
extern const struct pd_look pd_modern_looks[2]; // light, dark
extern bool pd_dark; // DARK MODE, as pd_look_apply last saw it
// A host's own windows for the companion (the desktop's APP THEME, linux/companion_skin.c). In a game, while THEME is
// THE LOOK'S, they take the place of the theme's pixel windows and of VIEW: rounded cards in the APP THEME's colours on
// its page. A THEME the player picks, and a Game Boy game's own windows, still win. NULL (the default): none.
struct pd_skin {
    struct pd_look look[2]; // light, dark
    uint32_t page[2][2];    // the page's top and bottom colours, light and dark
    int radius;             // the cards' corners
    uint32_t shadow;        // a hard shadow shadowX / shadowY down and right of each card; PD_NO_SHADOW: none
    int shadowX, shadowY;
};
extern const struct pd_skin* pd_skin; // the host sets it before pd_look_apply
extern bool pd_skinned;               // pd_look_apply put pd_skin on (pd_modern is on with it)
// The backdrop's stripes and band as they stand now (a game's own, the theme's wash, dark mode's scrim).
extern uint32_t pd_backdrop_colors[3];
// A colour of a game's own backdrop art under the same wash and scrim.
uint32_t pd_backdrop_tint(uint32_t rgb);

struct pd_game;
struct pd_settings;
// What the screens are drawn in: [g] may be NULL (the library).
void pd_look_apply(const struct pd_game* g, const struct pd_settings* s);

#define PD_TITLE_FILL (pd_cur->titleFill)
#define PD_TITLE_TEXT (pd_cur->titleText)
#define PD_TITLE_SHADOW (pd_cur->titleShadow)
#define PD_LIST_FILL (pd_cur->listFill)
#define PD_ROW_SELECTED (pd_cur->rowSelected)
#define PD_LABEL (pd_cur->label)
#define PD_LABEL_SHADOW (pd_cur->labelShadow)
#define PD_VALUE (pd_cur->value)
#define PD_VALUE_SHADOW (pd_cur->valueShadow)
#define PD_MUTED (pd_cur->muted)
#define PD_MUTED_SHADOW (pd_cur->mutedShadow)
#define PD_DIVIDER (pd_cur->divider)
// The NEW tag's pill and its letters (OptionColors.newBadge, badgeText).
#define PD_NEW_BADGE (pd_cur->newBadge)
#define PD_BADGE_TEXT (pd_cur->badgeText)
// Text straight on the backdrop.
#define PD_ON_BACKDROP (pd_cur->onBackdrop)
#define PD_ON_BACKDROP_SHADOW (pd_cur->onBackdropShadow)
// Dev's Game Boy look switches, kept for the code that asks: pd_gb_look is set while a Game Boy game's windows are on
// (pd_look_apply), and its ink / paper are that look's label and list fill.
extern int pd_gb_look;
// Hosts may select the dark window palette for a companion draw.
#define pd_dark_look pd_dark
#define PD_GB(a, b) (pd_gb_look ? (b) : (a))
extern uint32_t pd_gb_ink, pd_gb_paper;
#define PD_GB_INK pd_gb_ink
#define PD_GB_PAPER pd_gb_paper
// The backdrop's stripes and band, as pd_backdrop draws them.
#define PD_BACKDROP_A (pd_backdrop_colors[0])
#define PD_BACKDROP_B (pd_backdrop_colors[1])
#define PD_BACKDROP_BAND (pd_backdrop_colors[2])

// The white title window and the grey list window; each returns its frame's width.
int pd_title_box(struct pd_canvas* c, int x, int y, int w, int h, uint32_t fill);
int pd_list_box(struct pd_canvas* c, int x, int y, int w, int h);
void pd_backdrop(struct pd_canvas* c);
// VIEW MODERN's page (ModernLook.kt's ModernBackdrop): a soft vertical gradient, a blue glow top left, a coral one bottom
// right and a faint diagonal weave. pd_backdrop draws it while pd_modern is on.
void pd_modern_page(struct pd_canvas* c, bool dark);
// MY LOOK: a picture the player added (0xRRGGBB pixels, kept by the host; gen changes whenever its pixels do).
struct pd_picture {
    int w, h;
    const uint32_t* px;
    unsigned gen;
};
// The picture behind the screens as they're drawn now (the host sets it: the game list's APP BACKGROUND, a game's
// COMPANION BACKGROUND; NULL = the look's own backdrop). pd_backdrop draws it, cropped to fill, instead of the page.
extern const struct pd_picture* pd_look_picture;
// [p] cropped to fill the canvas (its middle kept), [scrim] 0..255 of night over it. Scaled once per size and kept.
void pd_picture_fill(struct pd_canvas* c, const struct pd_picture* p, int scrim);
// pd_look_picture drawn as pd_backdrop would (dark mode's scrim on it); false with none set.
bool pd_look_backdrop(struct pd_canvas* c);
// A coloured icon: 1 canvas pixel a pixel at scale 1, half size at 0 (every other pixel).
struct pd_art;
void ui_art_at(struct pd_canvas* c, const struct pd_art* art, int x, int y, int scale);
// Text centred in a row of height h at y (the cell is 16 px, caps at rows 4-12).
static inline int pd_text_y(int y, int h) {
    return y + (h - PD_FONT_HEIGHT) / 2 + 1;
}

#endif

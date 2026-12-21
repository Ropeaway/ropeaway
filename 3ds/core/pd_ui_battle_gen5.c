// SPDX-License-Identifier: GPL-3.0-or-later
// BATTLE STYLE > GEN 5 (the app's BattleControlsGen5.kt): BATTLE's touch controls laid out and coloured like the fifth
// generation's own battle touch screen, drawn here in our own pieces (nothing of the game's is bundled). The tab is
// the game's bottom screen: a ball, red over pale lilac, the dark band across it swelling into the FIGHT! lens, BAG /
// RUN / POKéMON as round plates rising from the bottom edge (BAG and POKéMON joined to the sides), the party's balls
// between. FIGHT grows the lens into the dark field of the four move plates, with the U-turn plate bottom right;
// POKéMON is the game's party screen; the game's own bag or party screen is the closed ball in the dark. Lengths are
// the game's pixels (struct g5): placed by the tab's width and height, sized by the smaller scale, every edge stepped
// in whole canvas pixels. Same hits as the GEN 4 controls (ui_battle_controls_act takes them).
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "pd_binput.h"
#include "pd_icon.h"
#include "pd_tables.h"
#include "pd_ui_internal.h"

// ---- Geometry: the game's bottom screen over the tab, 256 game pixels across and 176 down ----

struct g5 {
    int w, h;       // the tab
    float sx, sy;   // a game pixel across / down
    float s;        // the smaller: sizes what must keep its shape
    int d;          // one game pixel as whole canvas pixels: every step and line
};

static struct g5 g5_of(int w, int h) {
    struct g5 g = {w, h, w / 256.0f, h / 176.0f, 0, 1};
    g.s = g.sx < g.sy ? g.sx : g.sy;
    g.d = (int) lroundf(g.s);
    if (g.d < 1) g.d = 1;
    return g;
}

static int snap(const struct g5* g, float v) { return (int) lroundf(v / (float) g->d) * g->d; }
static int gx(const struct g5* g, float v) { return snap(g, v * g->sx); }
static int gy(const struct g5* g, float v) { return snap(g, v * g->sy); }
static int glen(const struct g5* g, float v) { return snap(g, v * g->s); }

// The band's middle (y 87.5 on the game's screen, less its 16-pixel status strip).
static float band_y(const struct g5* g) { return 71.5f * g->sy; }

// The lens's half height at u (0 = the middle, 1 = either side), in game pixels: the band's 9 rows out to a quarter in
// from the sides, a steep shoulder, then a long gentle rise to 26.5 in the middle.
static float lens_half(float u) {
    float dx = u * 128.0f;
    if (dx <= 4) return 26.5f;
    if (dx <= 64) return 26.5f - (dx - 4) / 8.0f;
    if (dx <= 80) return 19.0f - (dx - 64) / 16.0f * 10.0f;
    return 9.0f;
}
// The move plates' field (the lens grown): its top and bottom edge at u.
static float field_top(float u) { return -4.0f + 12.0f * u * u; }
static float field_bottom(float u) { return 135.0f - 22.0f * u * u; }

// ---- Colours (sampled from the game's frames) ----

#define RED 0xB20028
#define RED_RING 0xA20028
#define RED_RING_OUTER 0x920020
#define BAND_SHADE_HI 0x9A0020
#define BAND_SHADE 0x820018
#define BAND_EDGE 0x282020
#define BAND_FILL 0x413030
#define PALE 0xDBDBE3
#define PALE_LILAC 0xD3D3EB
#define PALE_LILAC_DEEP 0xCBC3EB
#define PALE_SHADE1 0x9A92AA
#define PALE_SHADE2 0xBABACB
#define PALE_SHADE3 0xCBCBE3
#define FIELD_FILL 0x514949
#define FIELD_EDGE 0x413838
#define FIELD_OUTLINE 0x181818
#define FIELD_SHADE 0x8A1830
#define FIELD_PALE1 0xC3C3CB
#define FIELD_PALE2 0xCBCBE3
#define FIGHT_RED 0xCB0038
#define LABEL_OUTLINE 0x202020
#define RIM_GREY 0x717171
#define RIM_PALE 0xCBCBCB
#define RIM_WHITE 0xFBFBFB
#define RIM_INNER 0x595959
#define PLATE_TEXT 0xFBFBFB
#define PLATE_SHADOW 0x717171
#define PLATE_MUTED 0xC3C3CB
#define EMPTY_RIM 0x828282
#define NIGHT 0x181818
#define BALL_OUTLINE 0x080808
#define BALL_TOP_RIM 0x300810
#define BALL_TOP 0x380810
#define BALL_BOTTOM_RIM 0x383838
#define BALL_BOTTOM 0x414141
#define MSG_BAND 0x202024
#define MSG_LINE 0xB20028
#define MSG_LINE_SHADOW 0x590010
#define MSG_SHADOW 0x515159
#define PARTY_RED 0x710018
#define PARTY_RED_DEEP 0x590010
#define PARTY_RED_DEEPER 0x490000
#define PARTY_BAND 0x281818
#define PARTY_BAND_EDGE 0x201010
#define PARTY_LILAC 0x797982
#define PARTY_LILAC_DEEP 0x616171
#define SLOT_OUTLINE 0x181818
#define EMPTY_SLOT_FACE 0x080808
#define STRIP 0xCBCBCB
#define STRIP_LINE 0x828282
#define BAR_FRAME 0x303030
#define HP_GREEN 0x18C320
#define HP_YELLOW 0xF3B300
#define HP_RED 0xFB3030
#define HP_LABEL 0x00FB49
#define HP_LABEL_SHADOW 0x183018
#define SLOT_TEXT 0xEBEBEB
#define SLOT_SHADOW 0x828282
#define MSG_BOX_FILL 0xFBFBFB
#define MSG_BOX_LINE 0x515151
#define MSG_BOX_TEXT 0x595151
#define MSG_BOX_SHADOW 0xA2A2AA
#define TAG_GOLD 0xE8B830
#define TAG_GREY 0x8890A0

static const uint32_t FACE[5] = {0x383838, 0x353535, 0x303030, 0x2A2A2A, 0x242424};
static const uint32_t GREEN_RIM[3] = {0x8AD318, 0x619A28, 0x385930};
static const uint32_t FAINT_RIM[3] = {0x8A8A8A, 0x616161, 0x383838};
static const uint32_t EMPTY_SLOT_RIM[3] = {0x304910, 0x203010, 0x101810};

// The words' two colours, top half and bottom half (the game's two-tone letters).
struct two_tone { uint32_t top, bottom; };
static const struct two_tone BAG_WORDS = {0xFBD25A, 0xFBB228}, RUN_WORDS = {0xA2DBFB, 0x28BAF3},
                             MON_WORDS = {0x71FB51, 0x51CB28}, INFO_WORDS = {0xE3CBFB, 0xB28AF3},
                             SUGGEST_WORDS = {0xFBEB8A, 0xFBC330};

static uint32_t mixc(uint32_t a, uint32_t b, float t) {
    uint32_t out = 0;
    for (int sh = 0; sh <= 16; sh += 8) {
        float x = (float) ((a >> sh) & 0xFF), y = (float) ((b >> sh) & 0xFF);
        out |= (uint32_t) lroundf(x + (y - x) * t) << sh;
    }
    return out;
}

// ---- Shapes, filled row by row (pixel art at any size, no smooth edge) ----

enum shape_kind { SHAPE_DISC, SHAPE_PLATE, SHAPE_SLOT, SHAPE_ROUND };
struct shape {
    enum shape_kind kind;
    float top, bottom;      // rows
    float cx, cy, r;        // DISC / ROUND
    int bar;                // DISC: -1 / +1 joined to the left / right edge from barTop down
    float barTop, w;        // DISC: where the bar starts, the canvas width
    float l, t, sw, sh, cut; // PLATE / SLOT
};

// Piecewise linear through (t, v) pairs.
static float profile(const float (*pts)[2], int n, float t) {
    if (t <= pts[0][0]) return pts[0][1];
    for (int i = 1; i < n; i++)
        if (t <= pts[i][0]) return pts[i - 1][1] + (pts[i][1] - pts[i - 1][1]) * (t - pts[i - 1][0]) / (pts[i][0] - pts[i - 1][0]);
    return pts[n - 1][1];
}
// The round plates: a 16-sided near circle with a short flat top - (depth from the top, half width), in radii.
static const float DISC[6][2] = {{0, 0.107f}, {0.32f, 0.72f}, {0.93f, 1}, {1.07f, 1}, {1.68f, 0.72f}, {2, 0.107f}};
// The move plates: a shallow roof, then the sides out to a point halfway down - (share of the height, of the half width).
static const float PLATE[5][2] = {{0, 0.143f}, {0.104f, 0.825f}, {0.5f, 1}, {0.896f, 0.825f}, {1, 0.143f}};

// A row's left / right edge at its middle y; false = nothing on that row.
static bool span(const struct shape* s, float y, float* l, float* r) {
    switch (s->kind) {
    case SHAPE_DISC: {
        float hw = profile(DISC, 6, (y - (s->cy - s->r)) / s->r) * s->r;
        *l = s->cx - hw;
        *r = s->cx + hw;
        if (y >= s->barTop) {
            if (s->bar < 0) *l = 0;
            if (s->bar > 0) *r = s->w;
        }
        return true;
    }
    case SHAPE_PLATE: {
        float hw = profile(PLATE, 5, (y - s->t) / s->sh) * s->sw / 2;
        *l = s->l + s->sw / 2 - hw;
        *r = s->l + s->sw / 2 + hw;
        return true;
    }
    case SHAPE_SLOT: {
        float k = fminf(y - s->t, s->t + s->sh - y), cut = fmaxf(s->cut - k, 0);
        *l = s->l + cut;
        *r = s->l + s->sw - cut;
        return true;
    }
    case SHAPE_ROUND: {
        float dy = (y - s->cy) / s->r;
        if (fabsf(dy) >= 1) return false;
        float hw = s->r * sqrtf(1 - dy * dy);
        *l = s->cx - hw;
        *r = s->cx + hw;
        return true;
    }
    }
    return false;
}

// Each pixel of the shape: fill colour, or (face) the plates' dotted charcoal.
struct paint {
    uint32_t color;
    bool face;              // FACE's bands from faceTop to faceBottom, dotted lighter every 5 game pixels
    float faceTop, faceBottom;
    int ox;                 // the dots' origin
    bool lit;               // held: lighter
};

static uint32_t face_px(const struct paint* p, int d, int x, int y) {
    float bh = (p->faceBottom - p->faceTop) / 5;
    int band = (int) ((y - p->faceTop) / bh);
    if (band < 0) band = 0;
    if (band > 4) band = 4;
    uint32_t base = FACE[band];
    int y0 = (int) lroundf(p->faceTop / d) * d + d;
    int lx = ((x - p->ox - d) % (5 * d) + 5 * d) % (5 * d), ly = ((y - y0) % (5 * d) + 5 * d) % (5 * d);
    bool dot = lx < 2 * d && ly < 2 * d;
    bool soft = (ly < 2 * d && (lx < 3 * d || lx >= 4 * d)) || (lx < 2 * d && (ly < 3 * d || ly >= 4 * d));
    uint32_t out = dot ? mixc(base, 0xFFFFFF, 0.07f) : soft ? mixc(base, 0xFFFFFF, 0.035f) : base;
    return p->lit ? mixc(out, 0xFFFFFF, 0.14f) : out;
}

static void fill_shape(struct pd_canvas* c, const struct shape* s, int d, const struct paint* p) {
    for (float y = s->top; y < s->bottom - 0.01f; y += d) {
        float y2 = fminf(y + d, s->bottom), l, r;
        if (!span(s, (y + y2) / 2, &l, &r)) continue;
        int ls = (int) lroundf(l / d) * d, rs = (int) lroundf(r / d) * d, iy = (int) lroundf(y), ih = (int) lroundf(y2) - iy;
        if (rs <= ls || ih <= 0) continue;
        if (!p->face) {
            pd_fill(c, ls, iy, rs - ls, ih, p->color);
            continue;
        }
        for (int yy = iy; yy < iy + ih; yy++)
            for (int xx = ls; xx < rs; xx++)
                if (xx >= c->cx0 && xx < c->cx1 && yy >= c->cy0 && yy < c->cy1) c->px[yy * c->w + xx] = face_px(p, d, xx, yy);
    }
}

static void fill_color(struct pd_canvas* c, const struct shape* s, int d, uint32_t color) {
    struct paint p = {.color = color};
    fill_shape(c, s, d, &p);
}

static void fill_face(struct pd_canvas* c, const struct shape* s, int d, float top, float bottom, int ox, bool lit) {
    struct paint p = {.face = true, .faceTop = top, .faceBottom = bottom, .ox = ox, .lit = lit};
    fill_shape(c, s, d, &p);
}

// ---- Words: the pixel font in pixel bold, outlined a font pixel all round, two-tone ----

// The width a label takes at font pixel k (spaced one font pixel wider for the bold copy).
static int label_w(const char* text, int k) { return pd_text_width(text) * k + 3 * k; }

// Centred on (cx, cy); shrinks a font pixel at a time to fit maxW. The caps stand at the cell's rows 4 to 12.
static void label(struct pd_canvas* c, int cx, int cy, int maxW, const char* text, struct two_tone col, int k) {
    while (k > 1 && maxW > 0 && label_w(text, k) > maxW) k--;
    int w = label_w(text, k), x = cx - w / 2 + k, y = cy - (8 * k + k / 2) - 0;
    for (int dx = -1; dx <= 2; dx++)
        for (int dy = -1; dy <= 1; dy++) {
            if (dx >= 0 && dx <= 1 && dy == 0) continue;
            pd_text_scaled(c, x + dx * k, y + dy * k, text, LABEL_OUTLINE, PD_NO_SHADOW, k);
        }
    int mid = y + 8 * k + k / 2;
    int cx0 = c->cx0, cy0 = c->cy0, cx1 = c->cx1, cy1 = c->cy1;
    for (int half = 0; half < 2; half++) {
        uint32_t ink = half ? col.bottom : col.top;
        if (half) {
            if (col.top == col.bottom) break;
            if (c->cy0 < mid) c->cy0 = mid;
        } else if (col.top != col.bottom && c->cy1 > mid) {
            c->cy1 = mid;
        }
        pd_text_scaled(c, x, y, text, ink, PD_NO_SHADOW, k);
        pd_text_scaled(c, x + k, y, text, ink, PD_NO_SHADOW, k);
        c->cx0 = cx0, c->cy0 = cy0, c->cx1 = cx1, c->cy1 = cy1;
    }
}

// ---- Backdrops ----

// One column of width d at x: the band / field's top and bottom edges at open (0 the lens, 1 the moves' field).
static void band_edges(const struct g5* g, int x, float open, float* t, float* b) {
    float u = fabsf(x + g->d / 2.0f - g->w / 2.0f) / (g->w / 2.0f);
    float lt = band_y(g) - lens_half(u) * g->sy, lb = band_y(g) + lens_half(u) * g->sy;
    float ft = field_top(u) * g->sy, fb = field_bottom(u) * g->sy;
    *t = (float) snap(g, lt + (ft - lt) * open);
    *b = (float) snap(g, lb + (fb - lb) * open);
}

static void band_layer(struct pd_canvas* c, const struct g5* g, float open, float inTop, float inBottom, uint32_t color) {
    for (int x = 0; x < g->w; x += g->d) {
        float t, b;
        band_edges(g, x, open, &t, &b);
        int top = (int) (t + inTop * g->d), bot = (int) (b - inBottom * g->d);
        if (bot > top) pd_fill(c, x, top, g->d, bot - top, color);
    }
}

// The ball: red above (two faint rings toward the top corners), pale lilac below, the dark band between swelling into
// FIGHT!'s lens; open grows the lens into the move plates' field.
static void ball_screen(struct pd_canvas* c, const struct g5* g, float open) {
    int w = g->w, h = g->h, d = g->d;
    pd_fill(c, 0, 0, w, h, RED);
    static const struct { float r; uint32_t color; } RINGS[2] = {{193, RED_RING}, {197, RED_RING_OUTER}};
    for (int k = 0; k < 2; k++) {
        float cx = w / 2.0f, cy = 176 * g->sy, rx = RINGS[k].r * g->sx, ry = RINGS[k].r * g->sy;
        for (int x = 0; x < w; x += d) {
            float u = (x + d / 2.0f - cx) / rx;
            if (fabsf(u) < 1) {
                int yb = snap(g, cy - ry * sqrtf(1 - u * u));
                if (yb > 0) pd_fill(c, x, 0, d, yb, RINGS[k].color);
            } else {
                pd_fill(c, x, 0, d, h / 2, RINGS[k].color);
            }
        }
    }
    int by = (int) band_y(g);
    pd_fill(c, 0, by, w, h - by, PALE);
    static const struct { float r; uint32_t color; } LILAC[2] = {{189, PALE_LILAC}, {192, PALE_LILAC_DEEP}};
    for (int k = 0; k < 2; k++) {
        float cx = w / 2.0f, cy = -30 * g->sy, rx = LILAC[k].r * g->sx, ry = LILAC[k].r * g->sy;
        for (int x = 0; x < w; x += d) {
            float u = (x + d / 2.0f - cx) / rx;
            int yb = fabsf(u) < 1 ? snap(g, cy + ry * sqrtf(1 - u * u)) : by;
            if (yb < by) yb = by;
            if (yb < h) pd_fill(c, x, yb, d, h - yb, LILAC[k].color);
        }
    }
    // Shade: red darkening onto the band above, the pale greying under it; then the band's layers inward.
    band_layer(c, g, open, -3, 0, mixc(BAND_SHADE_HI, FIELD_SHADE, open));
    band_layer(c, g, open, -2, 0, mixc(BAND_SHADE, FIELD_SHADE, open));
    band_layer(c, g, open, 0, -4, mixc(PALE_SHADE3, FIELD_PALE2, open));
    band_layer(c, g, open, 0, -3, mixc(PALE_SHADE2, FIELD_PALE2, open));
    band_layer(c, g, open, 0, -1, mixc(PALE_SHADE1, FIELD_PALE1, open));
    band_layer(c, g, open, 0, 0, mixc(0x000000, FIELD_OUTLINE, open));
    band_layer(c, g, open, 3, 3, mixc(BAND_EDGE, FIELD_EDGE, open));
    band_layer(c, g, open, 5, 5, mixc(BAND_FILL, FIELD_FILL, open));
}

// The battle's party screen: the ball again, darkened - deep red, a wide dark band, grey lilac under it.
static void party_screen(struct pd_canvas* c, const struct g5* g) {
    int w = g->w, h = g->h, d = g->d;
    int bandTop = snap(g, h * 0.34f), bandBottom = snap(g, h * 0.62f);
    pd_fill(c, 0, 0, w, h, PARTY_RED);
    pd_fill(c, 0, 0, w, 2 * d, PARTY_RED_DEEP);
    pd_fill(c, 0, bandTop - 5 * d, w, 3 * d, PARTY_RED_DEEP);
    pd_fill(c, 0, bandTop - 2 * d, w, 2 * d, PARTY_RED_DEEPER);
    pd_fill(c, 0, bandTop, w, bandBottom - bandTop, PARTY_BAND);
    pd_fill(c, 0, bandTop, w, 2 * d, PARTY_BAND_EDGE);
    pd_fill(c, 0, bandBottom - 2 * d, w, 2 * d, PARTY_BAND_EDGE);
    for (int y = bandBottom; y < h; y++)
        pd_fill(c, 0, y, w, 1, mixc(PARTY_LILAC, PARTY_LILAC_DEEP, (float) (y - bandBottom) / (float) (h - bandBottom)));
}

// The game's own bag or party screen is up: the dark screen and the ball shut, the gap between its halves open in the
// middle.
static void closed_ball(struct pd_canvas* c, const struct g5* g) {
    int d = g->d;
    pd_fill(c, 0, 0, g->w, g->h, NIGHT);
    float r = (float) glen(g, 70), cx = (float) snap(g, g->w / 2.0f), cy = (float) snap(g, g->h * 0.5f);
    struct shape ball = {.kind = SHAPE_ROUND, .cx = cx, .cy = cy};
    static const struct { float in; uint32_t color; int half; } DISCS[5] = {
        {0, BALL_OUTLINE, 0}, {1, BALL_TOP_RIM, -1}, {5, BALL_TOP, -1}, {1, BALL_BOTTOM_RIM, 1}, {5, BALL_BOTTOM, 1}};
    for (int i = 0; i < 5; i++) {
        ball.r = r - DISCS[i].in * d;
        ball.top = DISCS[i].half > 0 ? cy : cy - ball.r;
        ball.bottom = DISCS[i].half < 0 ? cy : cy + ball.r;
        fill_color(c, &ball, d, DISCS[i].color);
    }
    for (float x = cx - r; x < cx + r; x += d) {
        float u = fabsf(x + d / 2.0f - cx) / r, k = fmaxf(1 - u * u, 0);
        int half = snap(g, (1.5f + 7 * k * k) * g->s);
        pd_fill(c, (int) x, (int) cy - half - d, d, 2 * half + 2 * d, BALL_OUTLINE);
        pd_fill(c, (int) x, (int) cy - half, d, 2 * half, NIGHT);
    }
}

// ---- The plates ----

// Greyed: the plate mixed half way back to what was under it.
static uint32_t under[PD_UI_WIDTH * PD_UI_HEIGHT];
static void keep_under(const struct pd_canvas* c, int x, int y, int w, int h) {
    for (int yy = 0; yy < h; yy++)
        for (int xx = 0; xx < w; xx++) {
            int sx = x + xx, sy = y + yy;
            if (yy * w + xx < PD_UI_WIDTH * PD_UI_HEIGHT)
                under[yy * w + xx] = sx >= 0 && sx < c->w && sy >= 0 && sy < c->h ? c->px[sy * c->w + sx] : 0;
        }
}

// BAG, RUN, POKéMON and the way back: a round plate centred (cxDs, cyDs) on the game's screen, radius game pixels
// round; bar joins a side. Its words (or the U-turn) where the game's are.
static void disc(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, float cxDs, float cyDs, int bar,
                 float radius, const char* text, struct two_tone col, bool uturn, int id, bool enabled) {
    int d = g->d;
    float r = (float) glen(g, radius);
    float cx = bar < 0 ? (float) glen(g, cxDs) : bar > 0 ? (float) (g->w - glen(g, 256 - cxDs)) : (float) gx(g, cxDs);
    float top = (float) gy(g, cyDs - radius), cy = top + r, barTop = top + snap(g, 0.63f * r);
    int left = bar < 0 ? 0 : (int) (cx - r), right = bar > 0 ? g->w : (int) (cx + r);
    bool pressed = ui->pressedId == id && enabled;
    static const struct { uint32_t color; int n; } RIM[4] = {{RIM_GREY, 1}, {RIM_PALE, 1}, {RIM_WHITE, 3}, {RIM_INNER, 1}};
    struct shape s = {.kind = SHAPE_DISC, .cx = cx, .cy = cy, .bar = bar, .w = (float) g->w, .bottom = (float) g->h};
    float inset = 0;
    for (int i = 0; i < 4; i++) {
        s.r = r - inset;
        s.top = cy - s.r;
        s.barTop = barTop + inset;
        fill_color(c, &s, d, RIM[i].color);
        inset += RIM[i].n * d;
    }
    s.r = r - inset;
    s.top = cy - s.r;
    s.barTop = barTop + inset;
    fill_face(c, &s, d, top + inset, (float) g->h, 0, pressed);
    float labelY = top + (bar == 0 ? 0.76f : 0.92f) * r;
    if (uturn) {
        // The game's back arrow: K its outline, B its blue, L the lit edge, D the shade.
        static const char* const UTURN[12] = {
            "...K..........", "..KLK.........", ".KLBBK........", "KLBBBBK.......", "KKKBBKKK.KKKK.", "..KLBK...KLDK.",
            "..KLBK...KLDK.", "..KLBK...KLDK.", "..KLBBK.KLBDK.", "...KLBBKLBDK..", "....KLBBBDK...", ".....KKKKK....",
        };
        int k = (int) (d * 36.0f * radius / 38.0f / 14.0f);
        if (k < 1) k = 1;
        int ax = (int) cx - 7 * k, ay = (int) labelY - 6 * k;
        for (int row = 0; row < 12; row++)
            for (int col2 = 0; col2 < 14; col2++) {
                char ch = UTURN[row][col2];
                if (ch == '.') continue;
                uint32_t v = ch == 'K' ? 0x202020 : ch == 'B' ? 0x28BAF3 : ch == 'L' ? 0xA2DBFB : 0x3882AA;
                pd_fill(c, ax + col2 * k, ay + row * k, k, k, v);
            }
    } else if (text) {
        label(c, (int) cx, (int) labelY, (int) (r * 1.85f), pd_tr(text), col, d);
    }
    if (enabled) ui_add_hit(ui, left, (int) top, right - left, g->h - (int) top, id);
}

// INFO and SUGGESTIONS: small plates in the red corners above the band (ours; the game has its clock there).
static void small_plate(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, int l, int t, int w, int h,
                        const char* text, struct two_tone col, int id) {
    int d = g->d;
    bool pressed = ui->pressedId == id;
    static const struct { uint32_t color; int n; } RIM[3] = {{RIM_GREY, 1}, {RIM_WHITE, 2}, {RIM_INNER, 1}};
    struct shape s = {.kind = SHAPE_PLATE};
    float inset = 0;
    for (int i = 0; i < 4; i++) {
        s.l = l + inset, s.t = t + inset, s.sw = w - 2 * inset, s.sh = h - 2 * inset;
        s.top = s.t, s.bottom = s.t + s.sh;
        if (i == 3) {
            fill_face(c, &s, d, s.t, s.bottom, l, pressed);
        } else {
            fill_color(c, &s, d, RIM[i].color);
            inset += RIM[i].n * d;
        }
    }
    label(c, l + w / 2, t + h / 2, w - h, pd_tr(text), col, d);
    ui_add_hit(ui, l, t, w, h, id);
}

static void info_plates(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g) {
    int m = glen(g, 3), h = glen(g, 21);
    small_plate(ui, c, g, m, m, gx(g, 70), h, "INFO", INFO_WORDS, HIT_BATTLE_INFO);
    int sw = gx(g, 110);
    small_plate(ui, c, g, g->w - m - sw, m, sw, h, "SUGGESTIONS", SUGGEST_WORDS, HIT_BATTLE_SUGGEST);
}

// The party's balls in a row of six: a ball per member (greyed once fainted), a dot per empty slot - yours from the
// left (13 game pixels each), the foe's from the right in the red (7 each).
static void party_balls(struct pd_canvas* c, const struct g5* g, const struct pd_mon* mons, int count, float centreY, bool small) {
    static const char* const BIG[13] = {
        "....ooooo....", "..oorrrrroo..", ".orrrrrrrrro.", ".orrrrrrrrso.", "orrrrooorrsso", "osssowwwossso", "ooooowwwooooo",
        "owwwowwwowwso", "owwwwooowwwso", ".owwwwwwwwso.", ".owwwwwwwsso.", "..oowwwwsoo..", "....ooooo....",
    };
    static const char* const SMALL[7] = {"..ooo..", ".orrro.", "orrrrso", "ooowooo", "owwwwso", ".owwso.", "..ooo.."};
    const char* const* ball = small ? SMALL : BIG;
    int n = small ? 7 : 13, px = g->d;
    float cell = small ? 8 : 16, total = 6 * cell * g->s;
    int left = snap(g, g->w / 2.0f - total / 2 + (small ? 3 * g->s : 0));
    int top = snap(g, gy(g, centreY) - n * px / 2.0f);
    if (count > PD_PARTY_SIZE) count = PD_PARTY_SIZE;
    for (int slot = 0; slot < 6; slot++) {
        int i = small ? slot - (6 - count) : slot;
        int x0 = left + (int) lroundf(slot * cell * g->s / px) * px;
        if (i < 0 || i >= count) {
            int dot = small ? 2 : 4, o = (int) lroundf((n - dot) / 2.0f) * px;
            pd_fill(c, x0 + o, top + o, dot * px, dot * px, 0x595959);
            continue;
        }
        bool alive = mons[i].hp > 0 && !mons[i].egg;
        for (int row = 0; row < n; row++)
            for (int col = 0; col < n; col++) {
                char ch = ball[row][col];
                if (ch == '.') continue;
                uint32_t v = ch == 'o' ? 0x595959
                    : ch == 'r' ? (alive ? 0xFB6982 : 0x9A9AA2) : ch == 's' ? (alive ? 0xA26969 : 0x79797F) : (alive ? 0xEBE3F3 : 0xC3C3CB);
                pd_fill(c, x0 + col * px, top + row * px, px, px, v);
            }
    }
}

static void action_discs(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, bool enabled) {
    disc(ui, c, g, 39.5f, 154, -1, 38, "BAG", BAG_WORDS, false, HIT_BATTLE_BAG, enabled);
    disc(ui, c, g, 127.5f, 170, 0, 38, "RUN", RUN_WORDS, false, HIT_BATTLE_RUN, enabled);
    disc(ui, c, g, 215.5f, 154, 1, 38, "POKéMON", MON_WORDS, false, HIT_BATTLE_POKEMON, enabled);
}

static void back_disc(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, float radius, float cyDs, bool enabled) {
    disc(ui, c, g, 256 - 40.5f * radius / 38, cyDs, 1, radius, NULL, MON_WORDS, true, HIT_BATTLE_CANCEL, enabled);
}

// What a move does to the foe, as a chip (the GEN 4 controls' MultiplierChip).
static int mult_chip(struct pd_canvas* c, int x, int y, int pct) {
    char text[16];
    if (pct == 0) snprintf(text, sizeof text, "0x");
    else if (pct == 25) snprintf(text, sizeof text, "1/4x");
    else if (pct == 50) snprintf(text, sizeof text, "1/2x");
    else snprintf(text, sizeof text, "%dx", pct / 100);
    uint32_t fill = pct == 0 ? 0x585048 : pct > 100 ? 0x60D048 : pct < 100 ? 0xF04838 : 0x8890A0;
    int w = pd_text_width(text) + 6;
    pd_round_rect(c, x, y, w, 12, 2, fill);
    pd_text(c, x + 3, y - 2, text, pct == 0 ? 0xF2B8BD : 0xFFFFFF, PD_NO_SHADOW);
    return w;
}

// One move plate: black outline, its type's colour lit over the top half and a shade darker under it, the charcoal
// face; the name, the type and PP, then the power and, with BATTLE HINTS, the verdict.
static void move_plate(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, int l, int t, int w, int h, int move,
                       int pp, const struct pd_battle_mon* foe, int index, bool busy, bool hints) {
    int d = g->d, id = HIT_BATTLE_MOVE + index;
    bool usable = move && pp > 0 && !busy;
    if (move && !usable) keep_under(c, l, t, w, h);
    uint32_t type = move ? ui_type_color(pd_move_type(ui_game, move)) : EMPTY_RIM;
    struct shape s = {.kind = SHAPE_PLATE, .l = (float) l, .t = (float) t, .sw = (float) w, .sh = (float) h};
    s.top = s.t, s.bottom = s.t + s.sh;
    fill_color(c, &s, d, 0x000000);
    s.l += d, s.t += d, s.sw -= 2 * d, s.sh -= 2 * d;
    s.top = s.t, s.bottom = (float) (t + h / 2);
    fill_color(c, &s, d, type);
    s.top = (float) (t + h / 2), s.bottom = s.t + s.sh;
    fill_color(c, &s, d, mixc(type, 0, 0.22f));
    s.l = (float) (l + 4 * d), s.t = (float) (t + 3 * d), s.sw = (float) (w - 8 * d), s.sh = (float) (h - 6 * d);
    s.top = s.t, s.bottom = s.t + s.sh;
    fill_face(c, &s, d, s.top, s.bottom, l, ui->pressedId == id && usable);
    if (!move) {
        pd_text(c, l + (w - pd_text_width("-")) / 2, pd_text_y(t, h), "-", EMPTY_RIM, PD_NO_SHADOW);
        return;
    }
    char buf[40];
    int pad = w / 10, iw = w - 2 * pad;
    // Three lines (12 px of capitals each, 2 game pixels apart), centred in the plate.
    int lineH = 13, gap = 2 * d, block = 3 * lineH + 2 * gap, y = t + (h - block) / 2 - 3;
    const char* name = pd_move_name(ui_game, move, buf, sizeof buf);
    int nw = pd_text_width(name);
    if (nw > iw) nw = iw;
    pd_text_fit(c, l + (w - nw) / 2, y, iw, name, PLATE_TEXT, PLATE_SHADOW);
    y += lineH + gap;
    int mt = pd_move_type(ui_game, move);
    char ppText[16];
    snprintf(ppText, sizeof ppText, "PP %d", pp);
    char typeText[12];
    const char* tn = pd_type_name(ui_game, mt);
    int tl = 0;
    for (; tn[tl] && tl < 11; tl++) typeText[tl] = tn[tl] >= 'a' && tn[tl] <= 'z' ? (char) (tn[tl] - 32) : tn[tl];
    typeText[tl] = 0;
    int tagW = pd_text_width(typeText) + 6, rowW = tagW + 4 * d + pd_text_width(ppText);
    int x = l + (w - rowW) / 2;
    x += ui_type_badge(c, x, y + 3, mt) + 4 * d;
    pd_text(c, x, y, ppText, PLATE_TEXT, PLATE_SHADOW);
    y += lineH + gap;
    int power = pd_move_power(ui_game, move);
    char pw[24];
    if (power > 0) snprintf(pw, sizeof pw, "PWR %d", power);
    else snprintf(pw, sizeof pw, "PWR -");
    bool chip = hints && foe && foe->species && power > 0;
    int pct = chip ? pd_type_multiplier_pct(ui_game, mt, foe->type1, foe->type2) : 100;
    char chipText[16];
    snprintf(chipText, sizeof chipText, pct == 0 ? "0x" : pct == 25 ? "1/4x" : pct == 50 ? "1/2x" : "%dx", pct / 100);
    rowW = pd_text_width(pw) + (chip ? 3 * d + pd_text_width(chipText) + 6 : 0);
    x = l + (w - rowW) / 2;
    x += pd_text(c, x, y, pw, PLATE_MUTED, PLATE_SHADOW) + 3 * d;
    if (chip) mult_chip(c, x, y + 3, pct);
    if (!usable) ui_fade_rect(c, under, l, t, w, h, 128);
    else ui_add_hit(ui, l, t, w, h, id);
}

static void move_plates(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, const struct pd_snapshot* s,
                        bool busy, bool hints, float top, float height) {
    const struct pd_battle_mon* you = &s->battlers[PD_POS_PLAYER_LEFT];
    float gap = (float) glen(g, 1.5f), plateW = (g->w - 3 * gap) / 2, rowH = (gy(g, top + height) - gy(g, top)) / 2.0f;
    for (int i = 0; i < PD_NUM_MOVES; i++) {
        int l = snap(g, gap + (i % 2) * (plateW + gap)), t = snap(g, gy(g, top) + (i / 2) * rowH);
        move_plate(ui, c, g, l, t, snap(g, plateW), snap(g, rowH), you->moves[i], you->pp[i],
                   &s->battlers[PD_POS_OPPONENT_LEFT], i, busy, hints);
    }
}

// Not your turn: the game's message band along the bottom (dark, a red line along its top), the words in white.
static void message_band(struct pd_canvas* c, const struct g5* g, const char* text) {
    int d = g->d, bandH = glen(g, 30), y = g->h - bandH;
    pd_fill(c, 0, y, g->w, bandH, MSG_BAND);
    pd_fill(c, 0, y, g->w, d, MSG_LINE);
    pd_fill(c, 0, y + d, g->w, d, MSG_LINE_SHADOW);
    pd_text(c, glen(g, 8), pd_text_y(y, bandH), pd_tr(text), 0xFFFFFF, MSG_SHADOW);
}

// ---- The party screen ----

// One slot: a charcoal plate in a green rim (grey once fainted, dark when empty), the icon, the name, a pale strip with
// the HP bar, the level and HP under it; BEST / OUT on the rim's top right.
static void party_slot(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, const struct pd_game* game, int l,
                       int t, int w, int h, const struct pd_mon* m, int i, bool best, bool out, bool enabled) {
    int d = g->d, id = HIT_SLOT + i, cut = 5 * d;
    bool fainted = m && m->hp <= 0 && !m->egg;
    const uint32_t* rim = !m ? EMPTY_SLOT_RIM : fainted ? FAINT_RIM : GREEN_RIM;
    bool canPick = m && enabled && m->hp > 0 && !m->egg && m->personality && !out;
    struct shape s = {.kind = SHAPE_SLOT, .l = (float) l, .t = (float) t, .sw = (float) w, .sh = (float) h, .cut = (float) cut};
    s.top = s.t, s.bottom = s.t + s.sh;
    fill_color(c, &s, d, SLOT_OUTLINE);
    s.l += d, s.t += d, s.sw -= 2 * d, s.sh -= 2 * d;
    s.top = s.t, s.bottom = s.t + s.sh;
    fill_color(c, &s, d, rim[0]);
    s.top = (float) snap(g, t + h * 0.55f);
    fill_color(c, &s, d, rim[1]);
    s.l = (float) (l + 3 * d), s.t = (float) (t + 3 * d), s.sw = (float) (w - 6 * d), s.sh = (float) (h - 6 * d), s.cut = (float) (cut - d);
    s.top = s.t, s.bottom = s.t + s.sh;
    fill_color(c, &s, d, rim[2]);
    s.l = (float) (l + 4 * d), s.t = (float) (t + 4 * d), s.sw = (float) (w - 8 * d), s.sh = (float) (h - 8 * d), s.cut = (float) (cut - 2 * d);
    s.top = s.t, s.bottom = s.t + s.sh;
    if (!m) {
        fill_color(c, &s, d, EMPTY_SLOT_FACE);
        pd_fill(c, l + 5 * d, snap(g, t + h * 0.55f), w - 10 * d, 2 * d, EMPTY_SLOT_RIM[1]);
        return;
    }
    fill_face(c, &s, d, s.top, s.bottom, l, (ui->pressedId == id && canPick) || best);
    int sy = t + snap(g, h * 0.52f);
    pd_fill(c, l + 5 * d, sy, w - 10 * d, 7 * d, STRIP_LINE);
    pd_fill(c, l + 5 * d, sy + d, w - 10 * d, 5 * d, STRIP);
    int barL = l + snap(g, w * 0.46f), barR = l + w - 10 * d;
    if (!m->egg) {
        pd_fill(c, barL, sy + 2 * d, barR - barL, 3 * d, BAR_FRAME);
        float ratio = m->maxHp > 0 ? (float) m->hp / (float) m->maxHp : 0;
        uint32_t fill = ratio > 0.5f ? HP_GREEN : ratio > 0.2f ? HP_YELLOW : HP_RED;
        pd_fill(c, barL + d, sy + 3 * d, snap(g, (barR - barL - 2 * d) * ratio), d, fill);
        pd_text(c, barL - pd_text_width("HP") - 4 * d, sy - 5, "HP", HP_LABEL, HP_LABEL_SHADOW);
    }
    // The icon top left, the name beside it.
    int iconX = l + 2 * d, iconY = t + (sy - t - PD_ICON) / 2 + 1;
    if (iconY < t - 4) iconY = t - 4;
    if (m->egg || !pd_draw_mon_icon(c, game, m->species, iconX, iconY, fainted)) ui_ball(c, iconX + 10, iconY + 10, !fainted);
    const char* tag = best ? "BEST" : out ? "OUT" : NULL;
    int tagW = tag ? pd_text_width(pd_tr(tag)) + 8 : 0;
    int nx = iconX + PD_ICON + d, ny = t + (sy - t - PD_FONT_HEIGHT) / 2 + 1;
    pd_text_fit(c, nx, ny, l + w - 7 * d - nx - (tag ? tagW + 2 : 0), m->egg ? pd_tr("EGG") : m->nickname, SLOT_TEXT, SLOT_SHADOW);
    if (tag) {
        pd_round_rect(c, l + w - 7 * d - tagW, ny + 2, tagW, 12, 2, best ? TAG_GOLD : TAG_GREY);
        pd_text(c, l + w - 7 * d - tagW + 4, ny, pd_tr(tag), 0xFFFFFF, PD_NO_SHADOW);
    }
    if (!m->egg) {
        char lv[16], hp[24];
        snprintf(lv, sizeof lv, "Lv.%d", m->level);
        snprintf(hp, sizeof hp, "%d/%d", m->hp, m->maxHp);
        int ly = sy + 7 * d + (t + h - 4 * d - (sy + 7 * d) - PD_FONT_HEIGHT) / 2 + 1;
        pd_text(c, l + 7 * d, ly, lv, SLOT_TEXT, SLOT_SHADOW);
        pd_text_right(c, l + w - 7 * d, ly, hp, SLOT_TEXT, SLOT_SHADOW);
    }
    if (fainted) {
        for (int yy = t + 4 * d; yy < t + h - 4 * d; yy++)
            for (int xx = l + 4 * d; xx < l + w - 4 * d; xx++) pd_blend_px(c, xx, yy, 0x000000, 89);
    }
    if (canPick) ui_add_hit(ui, l, t, w, h, id);
}

static void party_picker(struct pd_ui* ui, struct pd_canvas* c, const struct g5* g, const struct pd_game* game,
                         const struct pd_snapshot* s, bool busy, bool hints) {
    party_screen(c, g);
    int d = g->d, gap = glen(g, 2), bottom = glen(g, 34);
    int slotW = snap(g, (g->w - 3 * gap) / 2.0f), slotH = snap(g, (g->h - bottom - 4 * gap) / 3.0f);
    int best = hints ? ui_recommended_switch(s) : -1, out = ui_out_slots(s);
    for (int i = 0; i < PD_PARTY_SIZE; i++) {
        int l = snap(g, gap + (i % 2) * (slotW + gap)), t = snap(g, gap + (i / 2) * (slotH + gap));
        party_slot(ui, c, g, game, l, t, slotW, slotH, i < s->partyCount ? &s->party[i] : NULL, i, i == best,
                   i < s->partyCount && (out >> i & 1), !busy);
    }
    // "Choose a POKéMON." in the game's white box, left of the U-turn.
    int boxH = glen(g, 24), boxL = glen(g, 6), boxR = g->w - glen(g, 70), boxT = g->h - glen(g, 5) - boxH;
    pd_fill(c, boxL, boxT, boxR - boxL, boxH, 0x000000);
    pd_fill(c, boxL + d, boxT + d, boxR - boxL - 2 * d, boxH - 2 * d, MSG_BOX_LINE);
    pd_fill(c, boxL + 2 * d, boxT + 2 * d, boxR - boxL - 4 * d, boxH - 4 * d, MSG_BOX_FILL);
    pd_text_fit(c, boxL + 6 * d, pd_text_y(boxT, boxH), boxR - boxL - 8 * d, pd_tr("Choose a POKéMON."), MSG_BOX_TEXT, MSG_BOX_SHADOW);
    back_disc(ui, c, g, 30, 170, !busy);
}

// ---- The tab ----

bool ui_battle_gen5_on(const struct pd_ui* ui, const struct pd_game* g) {
    // The Game Boy games keep their own text boxes, whichever look is picked.
    return ui->settings && ui->settings->battleStyle == PD_BATTLE_STYLE_GEN5 && !(g && g->cfg && g->cfg->gb);
}

void ui_battle_controls_gen5(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* game, const struct pd_snapshot* s,
                             bool busy, bool info, bool hints, bool canSwitch) {
    struct g5 g = g5_of(c->w, c->h);
    enum pd_battle_state state = s->battleState;
    bool enabled = !busy;
    bool picking = (state == PD_BATTLE_ACTION && ui->battleChoosingMon) || (state == PD_BATTLE_PARTY_OPEN && canSwitch);
    bool oneTap = ui->settings && ui->settings->oneTapMoves;
    if (picking) {
        party_picker(ui, c, &g, game, s, busy, hints);
    } else if (state == PD_BATTLE_MOVE || (state == PD_BATTLE_ACTION && ui->battleChoosingMove)) {
        ball_screen(c, &g, 1);
        move_plates(ui, c, &g, s, busy, hints, 5, 112);
        party_balls(c, &g, s->party, s->partyCount, 126, false);
        back_disc(ui, c, &g, 38, 154, enabled);
    } else if (state == PD_BATTLE_ACTION && oneTap) {
        // ONE-TAP MOVES: the moves on the open field, the round plates under them.
        ball_screen(c, &g, 1);
        move_plates(ui, c, &g, s, busy, hints, 3, 96);
        party_balls(c, &g, s->party, s->partyCount, 108, false);
        action_discs(ui, c, &g, enabled);
    } else if (state == PD_BATTLE_ACTION) {
        bool lit = ui->pressedId == HIT_BATTLE_FIGHT && enabled;
        ball_screen(c, &g, 0);
        if (lit) band_layer(c, &g, 0, 5, 5, mixc(BAND_FILL, 0xFFFFFF, 0.12f));
        if (s->isTrainer && s->foeCount > 0) party_balls(c, &g, s->foes, s->foeCount, 31, true);
        // FIGHT!: the lens itself is the button (its hit box the lens's middle).
        int fl = gx(&g, 48), ft = snap(&g, band_y(&g) - lens_half(0.5f) * g.sy);
        int fb = snap(&g, band_y(&g) + lens_half(0.5f) * g.sy);
        int k = (int) lroundf(g.s * 1.3f);
        char fight[24];
        snprintf(fight, sizeof fight, "%s!", pd_tr("FIGHT"));
        label(c, g.w / 2, (int) band_y(&g), g.w - 2 * fl, fight, (struct two_tone){FIGHT_RED, FIGHT_RED}, k < 1 ? 1 : k);
        if (enabled) ui_add_hit(ui, fl, ft, g.w - 2 * fl, fb - ft, HIT_BATTLE_FIGHT);
        party_balls(c, &g, s->party, s->partyCount, 119, false);
        action_discs(ui, c, &g, enabled);
        if (info) info_plates(ui, c, &g);
    } else {
        // The game's bag or party screen is up (or a target being confirmed): the ball shut, and the way back.
        closed_ball(c, &g);
        if (state == PD_BATTLE_TARGET) message_band(c, &g, "Confirming target...");
        else back_disc(ui, c, &g, 38, 154, enabled);
    }
}

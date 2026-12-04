// HOME's layout: the app's HomeLayouts (HomeLayout.kt), line for line where it can be.
#include "pd_home.h"

#include <math.h>
#include <string.h>

#include "pd_ui.h"

static float maxf(float a, float b) { return a > b ? a : b; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static struct pd_home_box box(float x, float y, float w, float h) {
    struct pd_home_box b = { x, y, w, h };
    return b;
}

float pd_home_slot_height(struct pd_home_text t) { return maxf(PD_HOME_ICON, t.small * 2 + 7) + 4; }

float pd_home_card_height(int card, int form, struct pd_home_text t) {
    if (card == PD_HOME_CARD_MAP) form = PD_HOME_LINE;
    if (form == PD_HOME_LINE) return 2 * PD_HOME_FRAME + t.small;
    // TRAINER: its heading and the play time, then the badges and the dex.
    return 2 * PD_HOME_FRAME + (card == PD_HOME_CARD_TRAINER ? t.small + 3 + 2 * (t.small + 2) : 0);
}

float pd_home_shortcut_height(bool labels, struct pd_home_text t) {
    return 2 * 4.0f + PD_HOME_TILE_ICON + (labels ? 3 + t.small : 0);
}

float pd_home_slot_height_in(struct pd_home_box b, int columns) {
    int rows = (6 + columns - 1) / columns;
    return (b.h - 2 * PD_HOME_FRAME - (rows - 1) * PD_HOME_SLOT_GAP) / rows;
}

// Small slots when a named one doesn't fit the box's rows.
static bool party_mini(struct pd_home_box b, int columns, struct pd_home_text t) {
    return pd_home_slot_height_in(b, columns) < pd_home_slot_height(t) - 4;
}

// The party's columns for a box w wide.
static int party_columns(float w, int most) {
    int best = 1;
    for (int n = 2; n <= most; n++)
        if ((w - 2 * PD_HOME_FRAME - (n - 1) * PD_HOME_SLOT_GAP) / n >= PD_HOME_SLOT_MIN_W) best = n;
    return best;
}

static void place(struct pd_home_layout* l, int card, struct pd_home_box b, int form) {
    if (l->cardCount >= 3) return;
    l->cards[l->cardCount].card = card;
    l->cards[l->cardCount].box = b;
    l->cards[l->cardCount].form = card == PD_HOME_CARD_MAP ? PD_HOME_LINE : form; // MAP among them is only its line
    l->cardCount++;
}

// Small cards stacked down col from its top (or up from its bottom), each a BOX while the stack leaves keep of the
// column, else a LINE, else left out. Returns the height they took.
static float stack(struct pd_home_layout* l, struct pd_home_box col, const int* smalls, int n, struct pd_home_text t,
                   float keep, bool fromBottom, bool lineOnly) {
    float used = 0;
    int placed = 0;
    for (int i = 0; i < n; i++) {
        int form = -1;
        for (int f = lineOnly ? PD_HOME_LINE : PD_HOME_BOX; f <= PD_HOME_LINE; f++)
            if (used + pd_home_card_height(smalls[i], f, t) + (placed ? PD_HOME_GAP : 0) <= col.h - keep) {
                form = f;
                break;
            }
        if (form < 0) continue;
        float ch = pd_home_card_height(smalls[i], form, t), top = placed ? PD_HOME_GAP : 0;
        float y = fromBottom ? col.y + col.h - used - top - ch : col.y + used + top;
        place(l, smalls[i], box(col.x, y, col.w, ch), form);
        placed++;
        used += top + ch;
    }
    return used;
}

static void set_party(struct pd_home_layout* l, struct pd_home_box b, int columns, bool mini) {
    l->party = b;
    l->partyColumns = columns;
    l->partyMini = mini;
}

static void compact(struct pd_home_layout* l, struct pd_home_box room, bool party, bool map, const int* smalls, int n,
                    struct pd_home_text t) {
    // The party a narrow column of six on the left; the rest of the width the map's, the small cards one line each
    // under it. Too short for six rows: two columns of three, wider.
    bool twoUp = (room.h - 2 * PD_HOME_FRAME - 5 * PD_HOME_SLOT_GAP) / 6 < PD_HOME_MINI_SLOT_MIN_H;
    float partyW = !party ? 0 : twoUp ? clampf(room.w * 0.5f, 120, 220) : clampf(room.w * 0.36f, 72, 128);
    struct pd_home_box right = party ? box(room.x + partyW + PD_HOME_GAP, room.y, room.w - partyW - PD_HOME_GAP, room.h) : room;
    float keep = map ? PD_HOME_MAP_MIN_H + PD_HOME_GAP : 0;
    float used = stack(l, right, smalls, n, t, keep, map, true);
    if (party) set_party(l, box(room.x, room.y, partyW, room.h), twoUp ? 2 : 1, true);
    if (map) l->map = box(right.x, right.y, right.w, right.h - used - (l->cardCount ? PD_HOME_GAP : 0));
}

static void columns(struct pd_home_layout* l, struct pd_home_box room, bool party, bool map, const int* smalls, int n,
                    struct pd_home_text t, bool wide) {
    if (wide && party && map) {
        // Party | map | a column of small cards.
        float partyW = floorf(room.w * 0.32f), sideW = n ? floorf(room.w * 0.28f) : 0;
        float mapW = room.w - partyW - sideW - PD_HOME_GAP - (sideW > 0 ? PD_HOME_GAP : 0);
        struct pd_home_box side = box(room.x + partyW + PD_HOME_GAP + mapW + PD_HOME_GAP, room.y, sideW, room.h);
        if (sideW > 0) stack(l, side, smalls, n, t, 0, false, false);
        struct pd_home_box pb = box(room.x, room.y, partyW, room.h);
        int cols = party_columns(partyW, 2);
        set_party(l, pb, cols, party_mini(pb, cols, t));
        l->map = box(room.x + partyW + PD_HOME_GAP, room.y, mapW, room.h);
        return;
    }
    float half = floorf((room.w - PD_HOME_GAP) / 2);
    struct pd_home_box left = box(room.x, room.y, half, room.h);
    struct pd_home_box right = box(room.x + half + PD_HOME_GAP, room.y, room.w - half - PD_HOME_GAP, room.h);
    if (party && map) {
        // The map keeps the top of the right half: at least MAP_MIN_H and two fifths of it.
        float keep = maxf(PD_HOME_MAP_MIN_H, room.h * 0.4f) + PD_HOME_GAP;
        float used = stack(l, right, smalls, n, t, keep, true, false);
        int cols = party_columns(left.w, 2);
        set_party(l, left, cols, party_mini(left, cols, t));
        l->map = box(right.x, right.y, right.w, right.h - used - (l->cardCount ? PD_HOME_GAP : 0));
    } else if (party || map) {
        stack(l, right, smalls, n, t, 0, false, false);
        // Alone, the big card takes the whole width when nothing else is on.
        struct pd_home_box big = n ? left : room;
        if (party) {
            int cols = party_columns(big.w, 3);
            set_party(l, big, cols, party_mini(big, cols, t));
        } else {
            l->map = big;
        }
    } else {
        // Small cards only: two columns of boxes.
        int a[3], b[3], na = 0, nb = 0;
        for (int i = 0; i < n; i++) {
            if (i % 2 == 0) a[na++] = smalls[i];
            else b[nb++] = smalls[i];
        }
        stack(l, left, a, na, t, 0, false, false);
        stack(l, right, b, nb, t, 0, false, false);
    }
}

static void tall(struct pd_home_layout* l, struct pd_home_box room, bool party, bool map, const int* smalls, int n,
                 struct pd_home_text t) {
    int cols = party ? party_columns(room.w, 3) : 1, rows = (6 + cols - 1) / cols;
    float partyH = party ? 2 * PD_HOME_FRAME + rows * pd_home_slot_height(t) + (rows - 1) * PD_HOME_SLOT_GAP : 0;
    // Small cards two to a row where two fit, in the player's order, under the party; the map takes what's left on top.
    bool pair = room.w >= 2 * PD_HOME_CARD_MIN_W + PD_HOME_GAP;
    float colW = pair ? floorf((room.w - PD_HOME_GAP) / 2) : room.w;
    float mapKeep = map ? maxf(PD_HOME_MAP_MIN_H, room.w * 0.4f) + PD_HOME_GAP : 0;
    float below = room.h - partyH - (party ? PD_HOME_GAP : 0) - mapKeep;
    int rowStart[3], rowLen[3], rowForm[3], rowCount = 0, next = 0;
    float used = 0;
    while (next < n) {
        int len = pair && next + 1 < n ? 2 : 1;
        float top = rowCount ? PD_HOME_GAP : 0;
        int form = -1;
        for (int f = PD_HOME_BOX; f <= PD_HOME_LINE && form < 0; f++) {
            float rh = 0;
            for (int k = 0; k < len; k++) rh = maxf(rh, pd_home_card_height(smalls[next + k], f, t));
            if (used + top + rh <= below) form = f;
        }
        if (form < 0) break;
        float rh = 0;
        for (int k = 0; k < len; k++) rh = maxf(rh, pd_home_card_height(smalls[next + k], form, t));
        rowStart[rowCount] = next;
        rowLen[rowCount] = len;
        rowForm[rowCount++] = form;
        used += top + rh;
        next += len;
    }
    // With a map: the party and the cards at the bottom, the map over them. Without: everything from the top.
    float cardsTop = map ? room.y + room.h - used : room.y + partyH + (party ? PD_HOME_GAP : 0);
    float y = cardsTop;
    for (int r = 0; r < rowCount; r++) {
        if (r) y += PD_HOME_GAP;
        float rh = 0;
        for (int k = 0; k < rowLen[r]; k++) rh = maxf(rh, pd_home_card_height(smalls[rowStart[r] + k], rowForm[r], t));
        for (int k = 0; k < rowLen[r]; k++)
            place(l, smalls[rowStart[r] + k], box(room.x + k * (colW + PD_HOME_GAP), y, rowLen[r] == 1 ? room.w : colW, rh),
                  rowForm[r]);
        y += rh;
    }
    struct pd_home_box pb = box(0, 0, 0, 0);
    if (party)
        pb = map ? box(room.x, cardsTop - (l->cardCount ? PD_HOME_GAP : 0) - partyH, room.w, partyH)
                 : box(room.x, room.y, room.w, partyH);
    if (party) set_party(l, pb, cols, party_mini(pb, cols, t));
    if (map) {
        float bottom = party ? pb.y : cardsTop - (l->cardCount ? PD_HOME_GAP : 0);
        l->map = box(room.x, room.y, room.w, bottom - PD_HOME_GAP - room.y);
    }
}

void pd_home_layout(float w, float h, bool shortRoom, int cards, int shortcuts, struct pd_home_text t, bool mapPicture,
                    struct pd_home_layout* out) {
    struct pd_home_layout* l = out;
    memset(l, 0, sizeof(*l));
    l->partyColumns = 1;
    l->shape = shortRoom || h < PD_HOME_COMPACT_MAX_H ? PD_HOME_COMPACT
             : w < h ? PD_HOME_TALL
             : w / h >= PD_HOME_WIDE_ASPECT && w >= PD_HOME_WIDE_MIN_W ? PD_HOME_WIDE
             : PD_HOME_STANDARD;
    bool labels = l->shape != PD_HOME_COMPACT;
    float tileMin = labels ? PD_HOME_TILE_MIN_W : PD_HOME_TILE_MIN_W_ICON;
    // The shortcuts share the tab's whole width, however many there are.
    int capacity = (int) floorf((w - 2 * PD_HOME_EDGE + PD_HOME_GAP) / (tileMin + PD_HOME_GAP));
    if (capacity > PD_HOME_MAX_SHORTCUTS) capacity = PD_HOME_MAX_SHORTCUTS;
    if (capacity < 1) capacity = 1;
    int count = shortcuts < capacity ? shortcuts : capacity;
    if (count < 0) count = 0;
    float stripH = count ? pd_home_shortcut_height(labels, t) : 0;
    if (count) l->shortcuts = box(PD_HOME_EDGE, h - PD_HOME_EDGE - stripH, w - 2 * PD_HOME_EDGE, stripH);
    l->shortcutCount = count;
    l->shortcutLabels = labels;
    l->shortcutTileW = count ? (w - 2 * PD_HOME_EDGE - (count - 1) * PD_HOME_GAP) / count : 0;
    // The cards' room: the tab, less its edge and the shortcuts.
    float bottom = count ? l->shortcuts.y - PD_HOME_GAP : h - PD_HOME_EDGE;
    struct pd_home_box room = box(PD_HOME_EDGE, PD_HOME_EDGE, w - 2 * PD_HOME_EDGE, bottom - PD_HOME_EDGE);
    bool party = cards & PD_HOME_CARD_PARTY, map = (cards & PD_HOME_CARD_MAP) && mapPicture;
    int smalls[2], n = 0;
    if ((cards & PD_HOME_CARD_MAP) && !mapPicture) smalls[n++] = PD_HOME_CARD_MAP;
    if (cards & PD_HOME_CARD_TRAINER) smalls[n++] = PD_HOME_CARD_TRAINER;
    switch (l->shape) {
    case PD_HOME_COMPACT: compact(l, room, party, map, smalls, n, t); break;
    case PD_HOME_STANDARD: columns(l, room, party, map, smalls, n, t, false); break;
    case PD_HOME_WIDE: columns(l, room, party, map, smalls, n, t, true); break;
    default: tall(l, room, party, map, smalls, n, t); break;
    }
    for (int i = 0; i < n; i++) {
        bool in = false;
        for (int k = 0; k < l->cardCount; k++) in |= l->cards[k].card == smalls[i];
        if (!in) l->dropped |= smalls[i];
    }
}

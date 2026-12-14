// HOME (the app's HomeScreen.kt): a status bar along the top (the game, where you are, money, the clock, the battery),
// the player's cards where pd_home_layout puts them for this room (PARTY, MAP, TRAINER) and the shortcuts along the
// bottom. A party slot opens that Pokemon's summary, a card or a shortcut its tab; BACK from there comes back to HOME.
#include <stdio.h>
#include <string.h>

#include "pd_card.h"
#include "pd_home.h"
#include "pd_icon.h"
#include "pd_map.h"
#include "pd_tables.h"
#include "pd_ui_internal.h"

// PixelIcons.home: the tab bar's chip.
static const char* const homeRows[] = {
    "0000000110000000", "0000001111000000", "0000011111100000", "0000111111110000",
    "0001111111111000", "0011111111111100", "0111111111111110", "1111111111111111",
    "0011111111111100", "0011111111111100", "0011110000111100", "0011110000111100",
    "0011110000111100", "0011110000111100", "0011110000111100", "0011110000111100",
};
const struct pd_mono PD_ICON_HOME = { 16, 16, homeRows };

// TabIcons.home: MORE's tile and HOME's own place among the shortcuts' art.
static const char* const homeArtRows[] = {
    "................", ".......kk.......", "......krrk......", ".....krrrrk.....",
    "....krrrrrrk....", "...krrrrrrrrk...", "..krrrrrrrrrrk..", ".kkkkkkkkkkkkkk.",
    "..kwwwwwwwwwwk..", "..kwuuwwwwuuwk..", "..kwuuwkkwuuwk..", "..kwwwkbbkwwwk..",
    "..kwwwkbbkwwwk..", "..kwwwkbbkwwwk..", "..kkkkkkkkkkkk..", "................",
};
static const uint32_t homeArtColors[] = { 0x303030, 0xE05048, 0xF8E8B8, 0x58A8F0, 0xA0683A };
const struct pd_art PD_TAB_HOME_ART = { 16, 16, homeArtRows, "krwub", homeArtColors };

#define STATUS_H 18
#define BADGE_GOLD 0xF8C030

// What the TRAINER card can say: -1 = the game doesn't give it.
struct trainer_facts {
    int badges, badgeCount; // bits, 8 or 16 places
    int hours, minutes;
    int caught, seen;
};

static struct trainer_facts trainer_facts(const struct pd_game* g, const struct pd_snapshot* s) {
    struct trainer_facts f = { -1, 8, -1, 0, -1, -1 };
    if (!s->valid) return f;
    if (g && g->cfg && g->cfg->badgeFlag > 0) {
        f.badges = 0;
        for (int i = 0; i < 8; i++) f.badges |= pd_flag(s, g->cfg->badgeFlag + i) << i;
    } else {
        struct pd_card_info info;
        if (s->cardOk && pd_card_info(g, s, &info)) f.badges = info.badges;
    }
    if (f.badges > 0xFF) f.badgeCount = 16;
    if (s->playHours || s->playMinutes) {
        f.hours = s->playHours;
        f.minutes = s->playMinutes;
    }
    if (s->dexOk && s->dexCount > 0) {
        f.caught = f.seen = 0;
        for (int i = 0; i < s->dexCount && i / 8 < PD_DEX_BYTES; i++) {
            f.seen += s->dexSeen[i / 8] >> (i % 8) & 1;
            f.caught += s->dexCaught[i / 8] >> (i % 8) & 1;
        }
    }
    return f;
}

static bool trainer_has(const struct trainer_facts* f) { return f->badges >= 0 || f->hours >= 0 || f->seen >= 0; }

// The shortcuts this game has, in the bar's order, at most PD_HOME_MAX_SHORTCUTS.
static int home_shortcuts(const struct pd_ui* ui, const struct pd_game* g, enum pd_tab out[PD_HOME_MAX_SHORTCUTS]) {
    int bits = PD_HOME_SHORTCUTS(ui->settings), n = 0;
    for (int i = 0; i < UI_BAR_CHOICES && n < PD_HOME_MAX_SHORTCUTS; i++) {
        enum pd_tab t = UI_BAR_CHOICE[i];
        if (t != PD_TAB_HOME && (bits >> t & 1) && ui_tab_available(ui, g, t)) out[n++] = t;
    }
    return n;
}

static void status_bar(struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                       const struct pd_host_info* host, const char* place, int y) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, y, w, STATUS_H, PD_TITLE_FILL);
    int ty = pd_text_y(y, STATUS_H), left = x + f + 4, right = x + w - f - 4;
    // From the right: the battery, the clock, money.
    if (host && host->batteryPct >= 0) {
        char pct[16];
        snprintf(pct, sizeof pct, "%d%%", host->batteryPct);
        int bx = right - 20;
        pd_fill(c, bx, y + 5, 18, 8, PD_TITLE_TEXT);
        pd_fill(c, bx + 18, y + 7, 2, 4, PD_TITLE_TEXT);
        pd_fill(c, bx + 1, y + 6, 16, 6, PD_TITLE_FILL);
        pd_fill(c, bx + 2, y + 7, 14 * host->batteryPct / 100, 4, PD_TITLE_TEXT);
        right = bx - 4 - pd_text_width(pct);
        pd_text(c, right, ty, pct, PD_TITLE_TEXT, PD_TITLE_SHADOW);
        right -= 8;
    }
    if (host && host->hasPower && host->powerActive == PD_PROFILE_BATTERY) { // POWER PROFILE: BATTERY, a leaf
        right -= 8;
        pd_leaf(c, right, y + 5, PD_TITLE_TEXT, PD_TITLE_FILL);
        right -= 8;
    }
    if (host && host->clock[0]) {
        right -= pd_text_width(host->clock);
        pd_text(c, right, ty, host->clock, PD_TITLE_TEXT, PD_TITLE_SHADOW);
        right -= 8;
    }
    if (s->valid && s->money >= 0) {
        char money[24];
        pd_ui_format_money(s->money, money, sizeof money);
        right -= pd_text_width(money);
        pd_text(c, right, ty, money, PD_VALUE, PD_VALUE_SHADOW);
        right -= 8;
    }
    char line[96];
    const char* name = g && g->title ? g->title : "";
    if (place && *place) snprintf(line, sizeof line, "%s  %s", name, place);
    else snprintf(line, sizeof line, "%s", name);
    if (right > left) pd_text_fit(c, left, ty, right - left, line, PD_TITLE_TEXT, PD_TITLE_SHADOW);
}

// A tappable window's pressed look: the white row colour over it, inside its frame.
static void pressed_fill(const struct pd_ui* ui, struct pd_canvas* c, int id, int x, int y, int w, int h, int f) {
    if (ui->pressedId == id) pd_fill(c, x + f, y + f, w - 2 * f, h - 2 * f, PD_ROW_SELECTED);
}

static void slot(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_mon* m, int i,
                 bool mini, int x, int y, int w, int h) {
    int id = HIT_HOME_SLOT + i;
    uint32_t fill = ui->pressedId == id ? PD_ROW_SELECTED : PD_TITLE_FILL;
    pd_fill(c, x, y, w, h, PD_DIVIDER);
    pd_fill(c, x + 1, y + 1, w - 2, h - 2, fill);
    if (!m) return; // an empty place, kept so the six line up
    ui_add_hit(ui, x, y, w, h, id);
    bool egg = m->egg || m->species == PD_SPECIES_EGG, fainted = !egg && m->hp == 0;
    char buf[32];
    const char* name = egg ? "EGG" : m->nickname[0] ? m->nickname : pd_species_name(g, m->species, buf, sizeof buf);
    // The icon's 32 x 32 frame, its picture about 24 across: it may spill past a short slot, like the game's.
    int iconX = x + 1 - 4, iconY = y + h / 2 - 18;
    pd_clip(c, x, y - 6 < 0 ? 0 : y - 6, w, h + 6);
    pd_draw_mon_icon_shiny(c, g, egg ? PD_SPECIES_EGG : m->species, m->shiny, iconX, iconY, 1, fainted);
    pd_unclip(c);
    int tx = x + 28, room = x + w - 4 - tx;
    if (room < 16) return;
    if (mini) {
        // One row: the level, then the HP bar to the slot's end.
        int ty = pd_text_y(y, h);
        if (egg) {
            pd_text_fit(c, tx, ty, room, name, PD_LABEL, PD_LABEL_SHADOW);
            return;
        }
        char lv[12];
        snprintf(lv, sizeof lv, "Lv%d", m->level);
        int lw = pd_text(c, tx, ty, lv, PD_LABEL, PD_LABEL_SHADOW);
        int barW = room - lw - 6 - 18;
        if (barW >= 12) ui_hp_bar(c, tx + lw + 6, y + (h - 7) / 2, barW, m->hp, m->maxHp);
        return;
    }
    // Beside the icon: the name, then the level and the HP bar, then the HP numbers where there's room.
    bool numbers = h >= 3 * 16 + 8;
    int lines = egg ? 1 : numbers ? 3 : 2, top = y + (h - lines * 16) / 2;
    pd_text_fit(c, tx, top, room, name, PD_LABEL, PD_LABEL_SHADOW);
    if (egg) return;
    char lv[12];
    snprintf(lv, sizeof lv, "Lv%d", m->level);
    int lw = pd_text(c, tx, top + 16, lv, PD_VALUE, PD_VALUE_SHADOW);
    int barW = room - lw - 6 - 18;
    if (barW >= 12) ui_hp_bar(c, tx + lw + 6, top + 16 + 6, barW, m->hp, m->maxHp);
    if (numbers) {
        char hp[16];
        snprintf(hp, sizeof hp, "%d/%d", m->hp, m->maxHp);
        pd_text_right(c, x + w - 4, top + 32, hp, PD_LABEL, PD_LABEL_SHADOW);
    }
    if (m->status) ui_status_badge(c, x + w - 4 - 26, y + 3, m->status);
}

static void party_card(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                       const struct pd_home_layout* l, int ox, int oy) {
    int x = ox + (int) l->party.x, y = oy + (int) l->party.y, w = (int) l->party.w, h = (int) l->party.h;
    int f = pd_list_box(c, x, y, w, h);
    int pad = (int) PD_HOME_FRAME - f, ix = x + f + pad, iy = y + f + pad, iw = w - 2 * (f + pad), ih = h - 2 * (f + pad);
    int cols = l->partyColumns, rows = (6 + cols - 1) / cols, gap = (int) PD_HOME_SLOT_GAP;
    int sw = (iw - (cols - 1) * gap) / cols, sh = (ih - (rows - 1) * gap) / rows;
    for (int i = 0; i < 6; i++) {
        int col = i % cols, row = i / cols;
        const struct pd_mon* m = s->valid && i < s->partyCount ? &s->party[i] : NULL;
        slot(ui, c, g, m, i, l->partyMini, ix + col * (sw + gap), iy + row * (sh + gap), sw, sh);
    }
}

static void map_card(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                     const char* place, const struct pd_home_layout* l, int ox, int oy) {
    int x = ox + (int) l->map.x, y = oy + (int) l->map.y, w = (int) l->map.w, h = (int) l->map.h;
    int f = pd_list_box(c, x, y, w, h);
    pressed_fill(ui, c, HIT_HOME_MAP, x, y, w, h, f);
    ui_add_hit(ui, x, y, w, h, HIT_HOME_MAP);
    int pad = (int) PD_HOME_FRAME - f, ix = x + f + pad, iy = y + f + pad, iw = w - 2 * (f + pad), ih = h - 2 * (f + pad);
    int nameH = *place ? 16 + 2 : 0;
    ui_map_window(c, g, s, ix, iy, iw, ih - nameH);
    if (*place) {
        int tw = pd_text_width(place);
        int tx = tw < iw ? ix + (iw - tw) / 2 : ix;
        pd_text_fit(c, tx, iy + ih - 16, iw, place, PD_LABEL, PD_LABEL_SHADOW);
    }
}

static void pips(struct pd_canvas* c, int x, int y, int w, int bits, int count) {
    int d = (w - (count - 1)) / count;
    if (d > 9) d = 9;
    if (d < 3) d = 3;
    int gap = count > 1 ? (w - count * d) / (count - 1) : 0;
    if (gap > d) gap = d;
    for (int i = 0; i < count; i++)
        pd_round_rect(c, x + i * (d + gap), y, d, d, d / 2, bits >> i & 1 ? BADGE_GOLD : PD_DIVIDER);
}

static void trainer_card(struct pd_ui* ui, struct pd_canvas* c, const struct pd_snapshot* s, const struct pd_home_placed* p,
                         const struct trainer_facts* tf, bool opens, int ox, int oy) {
    (void) s;
    int x = ox + (int) p->box.x, y = oy + (int) p->box.y, w = (int) p->box.w, h = (int) p->box.h;
    int f = pd_list_box(c, x, y, w, h);
    if (opens) {
        pressed_fill(ui, c, HIT_HOME_TRAINER, x, y, w, h, f);
        ui_add_hit(ui, x, y, w, h, HIT_HOME_TRAINER);
    }
    int pad = (int) PD_HOME_FRAME - f, ix = x + f + pad, iy = y + f + pad, iw = w - 2 * (f + pad);
    char time[16] = "", dex[24] = "";
    if (tf->hours >= 0) snprintf(time, sizeof time, "%d:%02d", tf->hours, tf->minutes);
    if (tf->seen >= 0) snprintf(dex, sizeof dex, "%d / %d", tf->caught, tf->seen);
    if (p->form == PD_HOME_LINE) {
        int ty = pd_text_y(y, h);
        if (tf->badges < 0 && tf->hours < 0 && tf->seen >= 0) { // no card facts: the POKeDEX's count
            pd_text(c, ix, ty, "POKéDEX", PD_LABEL, PD_LABEL_SHADOW);
            pd_text_right(c, ix + iw, ty, dex, PD_LABEL, PD_LABEL_SHADOW);
            return;
        }
        int tw = *time ? pd_text_width(time) + 6 : 0;
        if (*time) pd_text_right(c, ix + iw, ty, time, PD_LABEL, PD_LABEL_SHADOW);
        if (tf->badges >= 0) pips(c, ix, y + (h - 7) / 2, iw - tw, tf->badges, tf->badgeCount);
        return;
    }
    pd_text(c, ix, iy - 3, "TRAINER", PD_VALUE, PD_VALUE_SHADOW);
    if (*time) pd_text_right(c, ix + iw, iy - 3, time, PD_LABEL, PD_LABEL_SHADOW);
    int row = iy + 16 + 3;
    if (tf->badges >= 0) pips(c, ix, row + 4, iw, tf->badges, tf->badgeCount);
    row += 16 + 2;
    if (*dex) {
        pd_text(c, ix, row - 3, "POKéDEX", PD_LABEL, PD_LABEL_SHADOW);
        pd_text_right(c, ix + iw, row - 3, dex, PD_LABEL, PD_LABEL_SHADOW);
    }
}

// MAP with no picture for the game: the place's name on one line.
static void place_line(struct pd_ui* ui, struct pd_canvas* c, const struct pd_home_placed* p, const char* place, int ox, int oy) {
    int x = ox + (int) p->box.x, y = oy + (int) p->box.y, w = (int) p->box.w, h = (int) p->box.h;
    int f = pd_list_box(c, x, y, w, h);
    pressed_fill(ui, c, HIT_HOME_MAP, x, y, w, h, f);
    ui_add_hit(ui, x, y, w, h, HIT_HOME_MAP);
    int pad = (int) PD_HOME_FRAME - f;
    pd_text_fit(c, x + f + pad, pd_text_y(y, h), w - 2 * (f + pad), place, PD_LABEL, PD_LABEL_SHADOW);
}

static void shortcuts(struct pd_ui* ui, struct pd_canvas* c, const struct pd_home_layout* l, const enum pd_tab* tabs,
                      int ox, int oy) {
    int y = oy + (int) l->shortcuts.y, h = (int) l->shortcuts.h;
    for (int i = 0; i < l->shortcutCount; i++) {
        int x0 = ox + (int) (l->shortcuts.x + i * (l->shortcutTileW + PD_HOME_GAP));
        int x1 = ox + (int) (l->shortcuts.x + i * (l->shortcutTileW + PD_HOME_GAP) + l->shortcutTileW);
        int w = x1 - x0, id = HIT_HOME_SHORTCUT + (int) tabs[i];
        pd_title_box(c, x0, y, w, h, ui->pressedId == id ? PD_LIST_FILL : PD_TITLE_FILL);
        const struct pd_art* art = ui_tab_art(tabs[i]);
        int iy = l->shortcutLabels ? y + 4 : y + (h - 16) / 2;
        if (art) ui_art(c, art, x0 + (w - 16) / 2, iy, 1);
        if (l->shortcutLabels) {
            const char* label = ui_tab_label(tabs[i]);
            int tw = pd_text_width(label);
            pd_text_fit(c, tw < w - 6 ? x0 + (w - tw) / 2 : x0 + 3, y + h - 18, w - 6, label, PD_TITLE_TEXT, PD_TITLE_SHADOW);
        }
        ui_add_hit(ui, x0, y, w, h, id);
    }
}

void ui_home_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                 const struct pd_host_info* host) {
    const int cards = PD_HOME_CARDS_ALL & ~(ui->settings ? ui->settings->homeHidden : 0);
    const char* place = s->valid && s->posOk ? pd_mapsec_name(g, s->mapsec) : "";
    if (!place) place = "";
    struct trainer_facts tf = trainer_facts(g, s);
    bool mapPicture = pd_map_art(g) != NULL;
    // What the game has something for: a card with nothing to show isn't drawn, and its room goes to the others.
    int shown = cards & PD_HOME_CARD_PARTY;
    if ((cards & PD_HOME_CARD_MAP) && (mapPicture || *place)) shown |= PD_HOME_CARD_MAP;
    if ((cards & PD_HOME_CARD_TRAINER) && trainer_has(&tf)) shown |= PD_HOME_CARD_TRAINER;
    // The status bar says where you are only when the MAP card doesn't.
    status_bar(c, g, s, host, shown & PD_HOME_CARD_MAP ? NULL : place, CONTENT_Y);
    enum pd_tab tabs[PD_HOME_MAX_SHORTCUTS];
    int n = home_shortcuts(ui, g, tabs);
    int ox = MARGIN, oy = CONTENT_Y + STATUS_H + (int) PD_HOME_GAP;
    struct pd_home_text text = { 16, 16 };
    struct pd_home_layout l;
    pd_home_layout((float) (c->w - 2 * MARGIN), (float) (c->h - 2 - oy), false, shown, n, text, mapPicture, &l);
    ui->startId = -1;
    if (l.party.w > 0) party_card(ui, c, g, s, &l, ox, oy);
    if (l.map.w > 0) map_card(ui, c, g, s, place, &l, ox, oy);
    bool trainerOpens = ui_tab_available(ui, g, PD_TAB_CARD) || ui_tab_available(ui, g, PD_TAB_DEX);
    for (int i = 0; i < l.cardCount; i++) {
        if (l.cards[i].card == PD_HOME_CARD_TRAINER) trainer_card(ui, c, s, &l.cards[i], &tf, trainerOpens, ox, oy);
        else if (l.cards[i].card == PD_HOME_CARD_MAP) place_line(ui, c, &l.cards[i], place, ox, oy);
    }
    if (l.shortcutCount) shortcuts(ui, c, &l, tabs, ox, oy);
    if (s->valid && s->partyCount > 0 && l.party.w > 0) ui->startId = HIT_HOME_SLOT;
}

static void open_from_home(struct pd_ui* ui, enum pd_tab t) {
    ui->tab = t;
    ui->summarySlot = -1;
    ui->moreOpened = false;
    ui->homeOpened = true;
}

bool ui_home_act(struct pd_ui* ui, int id) {
    if (ui->tab != PD_TAB_HOME || ui->overlay != PD_OVERLAY_NONE) return false;
    if (id >= HIT_HOME_SLOT && id < HIT_HOME_SLOT + 6) {
        open_from_home(ui, PD_TAB_PARTY);
        ui->summarySlot = id - HIT_HOME_SLOT;
        return true;
    }
    if (id == HIT_HOME_MAP) {
        open_from_home(ui, PD_TAB_MAP);
        ui->mapPage = ui->mapSel = ui->mapDungeon = -1;
        return true;
    }
    if (id == HIT_HOME_TRAINER) {
        // CARD where the game has it, else DEX.
        if (ui_tab_available(ui, ui->drawnGame, PD_TAB_CARD)) open_from_home(ui, PD_TAB_CARD);
        else if (ui_tab_available(ui, ui->drawnGame, PD_TAB_DEX)) open_from_home(ui, PD_TAB_DEX);
        return true;
    }
    if (id >= HIT_HOME_SHORTCUT && id < HIT_HOME_SHORTCUT + PD_TAB_COUNT) {
        open_from_home(ui, (enum pd_tab) (id - HIT_HOME_SHORTCUT));
        return true;
    }
    return false;
}

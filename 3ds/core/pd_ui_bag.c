// BAG: one pocket at a time in the game's own pocket order, its items in a
// list a drag scrolls, and the tapped item's description - in each game's bag
// colours (FireRedBag / EmeraldBag in the app's ItemsScreen.kt).
#include <stdio.h>

#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "pd_games.h"
#include "pd_tr.h"
#include "pd_icon.h"
#include "pd_machines.h"
#include "pd_new.h"
#include "pd_tables.h"
#include "pd_ui_internal.h"

#define TAB_H 22
#define BAG_ROW 17
#define DESC_H 44
#define MACHINE_H 34 // a TM / HM's facts line and its party line under the description
#define FIRST_HM 339 // ITEM_HM01..ITEM_HM08: no quantity, like the game
#define LAST_HM 346
#define MAX_TABS (PD_POCKET_COUNT + 1)
#define MAX_ROWS (HIT_BAG_ROW_END - HIT_BAG_ROW)

// What one tab lists: ALL, then each pocket with something in it, in the
// game's own order (the app's ItemsScreen: empty pockets get no tab).
struct bag_row {
    struct pd_item item;
    char name[48]; // a TM / HM's move after its number ("TM24 THUNDERBOLT"), as the games' TM cases show it
    bool quantity;
    int order, pocket;
};

struct bag_view {
    int tabs, active, pockets[MAX_TABS]; // pockets[0] = ALL
    int count;
    struct bag_row rows[MAX_ROWS];
};

// The game's pockets folded into PD_POCKET_*, each once, in the order the game first lists it.
static int base_pockets(const struct pd_game* g, int out[PD_POCKET_COUNT]) {
    int n = 0;
    int total = g->cfg->bagCount < PD_BAG_POCKETS_MAX ? g->cfg->bagCount : PD_BAG_POCKETS_MAX;
    for (int i = 0; i < total; i++) {
        int pocket = g->cfg->bagOrder[i], seen = 0;
        for (int j = 0; j < n; j++) seen |= out[j] == pocket;
        if (!seen && n < PD_POCKET_COUNT) out[n++] = pocket;
    }
    return n;
}

static void add_row(struct bag_view* v, struct pd_item item, const char* name, const char* move, bool quantity, int pocket) {
    if (v->count >= MAX_ROWS) return;
    struct bag_row* r = &v->rows[v->count];
    *r = (struct bag_row){ .item = item, .quantity = quantity, .order = v->count, .pocket = pocket };
    if (move && *move) snprintf(r->name, sizeof r->name, "%s %s", name ? name : "", move);
    else snprintf(r->name, sizeof r->name, "%s", name ? name : "");
    v->count++;
}

// A GBA machine's move name in the game's case, into buf; NULL = not a machine here.
static const char* machine_move(const struct pd_game* g, int id, char* buf, size_t len) {
    struct pd_machine m;
    return pd_machine(g, id, &m) ? pd_move_name(g, m.move, buf, len) : NULL;
}

static void gather(struct pd_ui* ui, const struct pd_game* g, const struct pd_snapshot* s, struct bag_view* v) {
    v->tabs = 1;
    v->active = v->count = 0;
    const struct pd_bag_source* source = ui->bagSource;
    if (source) {
        unsigned occupied = 0;
        const int tabs = source->tabs < MAX_TABS ? source->tabs : MAX_TABS;
        for (int i = 0; i < source->count; i++) {
            struct pd_item item;
            int pocket;
            bool quantity;
            if (!source->item(source->ctx, i, &pocket, &item, &quantity) || pocket <= 0 || pocket >= tabs ||
                !item.id || !item.quantity) continue;
            occupied |= 1u << pocket;
            add_row(v, item, source->name(source->ctx, item.id),
                    source->machineMove ? source->machineMove(source->ctx, item.id) : NULL, quantity, pocket);
        }
        v->pockets[0] = 0;
        for (int pocket = 1; pocket < tabs; pocket++) {
            if (!(occupied & (1u << pocket))) continue;
            if (ui->bagPocket == pocket) v->active = v->tabs;
            v->pockets[v->tabs++] = pocket;
        }
        ui->bagPocketMask = occupied | 1u;
        if (ui->bagPocket && !v->active) {
            ui->bagPocket = 0;
            ui->bagSelected = -1;
            ui->bagDetails = false;
            ui->bagScroll = 0;
        }
        if (v->active) {
            int n = 0;
            for (int i = 0; i < v->count; i++)
                if (v->rows[i].pocket == ui->bagPocket) v->rows[n++] = v->rows[i];
            v->count = n;
        }
        return;
    }
    int order[PD_POCKET_COUNT];
    int n = base_pockets(g, order);
    v->pockets[0] = -1;
    for (int i = 0; i < n; i++) {
        if (s->bag[order[i]].count > 0) v->pockets[v->tabs++] = order[i];
    }
    if (ui->bagPocket < 0 || ui->bagPocket >= v->tabs) ui->bagPocket = 0;
    v->active = ui->bagPocket;
    for (int i = 0; i < n; i++) {
        int pocket = order[i];
        if (v->pockets[v->active] >= 0 && pocket != v->pockets[v->active]) continue;
        const struct pd_pocket_items* items = &s->bag[pocket];
        for (int j = 0; j < items->count && v->count < MAX_ROWS; j++) {
            const struct pd_item item = items->items[j];
            const bool quantity = pocket != PD_POCKET_KEY && !(item.id >= FIRST_HM && item.id <= LAST_HM);
            char move[32];
            add_row(v, item, pd_item_name(g, item.id), machine_move(g, item.id, move, sizeof move), quantity, pocket);
        }
    }
}

static int by_name(const void* a, const void* b) {
    const struct bag_row* left = a;
    const struct bag_row* right = b;
    const int cmp = strcasecmp(left->name, right->name);
    return cmp ? cmp : left->order - right->order;
}

static int by_count(const void* a, const void* b) {
    int d = ((const struct bag_row*) b)->item.quantity - ((const struct bag_row*) a)->item.quantity;
    return d ? d : by_name(a, b);
}

// The pocket tabs down the left, the open one joined to the list.
static void tabs(struct pd_ui* ui, struct pd_canvas* c, const struct pd_bag_palette* p, const struct bag_view* v,
                 int x, int w, int bottom, int joinX) {
    int visible = ui->shoulderTabs ? (bottom - CONTENT_Y + 3) / (TAB_H + 3) : v->tabs;
    if (visible < 1) return;
    int first = v->active >= visible ? v->active - visible + 1 : 0;
    for (int i = first; i < v->tabs; i++) {
        int y = CONTENT_Y + (i-first) * (TAB_H + 3);
        if (ui->shoulderTabs && y + TAB_H > bottom) break;
        bool open = i == v->active;
        uint32_t fill = open ? p->fill : p->panel[p->tabLayers].color;
        // The open tab carries its fill across the list frame.
        const bool joined = open && !ui->shoulderTabs;
        int f = pd_layered_box(c, x, y, joined ? joinX + 4 - x : w, TAB_H, 3, p->panel, p->tabLayers, fill);
        if (joined) pd_fill(c, x + w - f - 1, y + f, joinX + 5 - (x + w - f - 1), TAB_H - 2 * f, p->fill);
        const char* name = ui->bagSource ? ui->bagSource->pocketName(ui->bagSource->ctx,v->pockets[i]) : v->pockets[i] < 0 ? pd_tr("ALL") : pd_pocket_name(v->pockets[i]);
        int tx = x + f + 5, ty = pd_text_y(y, TAB_H);
        int tw = pd_text_fit(c, tx, ty, w - 2 * f - 8, name, open ? p->text : p->tabText,
                             open ? p->textShadow : p->tabTextShadow);
        // Under the letters, not through them: the tab's last rows.
        if (open) pd_fill(c, tx, y + TAB_H - f - 2, tw, 2, p->cursor);
        // A backend's bag keys its tabs by its own pocket ids (ui->bagPocket), the shared one by the tab's place.
        const int key = ui->bagSource ? v->pockets[i] : i;
        const int hitId = HIT_BAG_TAB + key;
        if (ui->pressedId == hitId) pd_fill(c, x + f, y + f, w - 2 * f, 1, p->cursor);
        // The D-pad cursor, on the tab it chose (not on the open one, until it is moved there).
        if (ui->bagTabs && ui->bagTabKey == key) {
            pd_fill(c, x, y, w, 2, PD_VALUE);
            pd_fill(c, x, y + TAB_H - 2, w, 2, PD_VALUE);
            pd_fill(c, x, y, 2, TAB_H, PD_VALUE);
            pd_fill(c, x + w - 2, y, 2, TAB_H, PD_VALUE);
        }
        ui_add_hit(ui, x, y, w, TAB_H, hitId);
    }
}

// A healing item no party Pokémon needs now (the host's answer; unknown greys nothing).
static bool greyed(const struct pd_host_info* host, int id) {
    return host && host->itemBenefit && host->itemAppliesToAll && host->itemAppliesToAll(id) && host->itemBenefit(id) == 0;
}

static void list(struct pd_ui* ui, struct pd_canvas* c, const struct pd_bag_palette* p,
                 const struct bag_view* v, int x, int y, int w, int h, const struct pd_host_info* host) {
    int f = pd_layered_box(c, x, y, w, h, 3, p->panel, p->panelLayers, p->fill);
    int ix = x + f, iy = y + f + 1, iw = w - 2 * f, ih = h - 2 * f - 2;
    ui_add_scroll_hit(ui, ix, iy, iw, ih, HIT_BAG_LIST);
    if (v->count == 0) {
        pd_text(c, ix + 14, pd_text_y(iy, BAG_ROW), pd_tr("The bag is empty."), p->text, p->textShadow);
        return;
    }
    int maxScroll = v->count * BAG_ROW - ih;
    if (maxScroll < 0) maxScroll = 0;
    // The selected row, and the row a host's D-pad cursor is on, come wholly into view when they change (a row cut at
    // the window's edge); after that the list scrolls freely (the D-pad walks on past the window).
    static int seenSel = -1, seenFocus = -1;
    if (ui->bagSelected >= 0 && (ui->bagSource || ui->bagSelected != seenSel))
        ui->bagScroll = ui_scroll_to(ui->bagScroll, ui->bagSelected * BAG_ROW, BAG_ROW, ih);
    if (ui->focusId != seenFocus && ui->focusId >= HIT_BAG_ROW && ui->focusId < HIT_BAG_ROW + v->count)
        ui->bagScroll = ui_scroll_to(ui->bagScroll, (ui->focusId - HIT_BAG_ROW) * BAG_ROW, BAG_ROW, ih);
    seenSel = ui->bagSelected;
    seenFocus = ui->focusId;
    if (ui->bagScroll > maxScroll) ui->bagScroll = maxScroll;
    if (ui->bagScroll < 0) ui->bagScroll = 0;

    pd_clip(c, ix, iy, iw, ih);
    for (int i = ui->bagScroll / BAG_ROW; i < v->count; i++) {
        int ry = iy + i * BAG_ROW - ui->bagScroll;
        if (ry >= iy + ih) break;
        const struct bag_row* row = &v->rows[i];
        const struct pd_item* it = &row->item;
        bool cursor = i == ui->bagSelected || ui->pressedId == HIT_BAG_ROW + i;
        if (cursor) pd_triangle(c, ix + 4, ry + 3, 6, PD_RIGHT, p->cursor);
        const char* name = row->name;
        char fallback[16];
        if (!*name) {
            snprintf(fallback, sizeof(fallback), pd_tr("ITEM %d"), it->id);
            name = fallback;
        }
        bool grey = greyed(host, it->id);
        uint32_t text = grey ? PD_MUTED : p->text, shadow = grey ? PD_MUTED_SHADOW : p->textShadow;
        pd_text_fit(c, ix + 14, pd_text_y(ry, BAG_ROW), iw - 64, name, text, shadow);
        if (row->quantity) {
            char qty[12];
            snprintf(qty, sizeof(qty), "× %d", it->quantity);
            pd_text_right(c, ix + iw - 10, pd_text_y(ry, BAG_ROW), qty, text, shadow);
        }
        if (p->hasDivider) pd_fill(c, ix + 4, ry + BAG_ROW - 1, iw - 8, 1, p->divider);
        // Rows cut off at the window's edge still take a tap on what shows.
        int top = ry < iy ? iy : ry;
        int bottom = ry + BAG_ROW > iy + ih ? iy + ih : ry + BAG_ROW;
        if(!ui->bagSource)ui_add_scroll_hit(ui, ix, top, iw, bottom - top, HIT_BAG_ROW + i);
    }
    pd_unclip(c);
    // A scroll bar when the list runs past the window.
    if (maxScroll > 0) {
        int total = v->count * BAG_ROW;
        int th = ih * ih / total;
        if (th < 8) th = 8;
        int ty = iy + (ih - th) * ui->bagScroll / maxScroll;
        pd_fill(c, ix + iw - 4, ty, 2, th, p->cursor);
    }
}

// A GBA machine's two lines under its description (ItemsScreen's MachineDetails): its move's facts, then who in the
// party can learn it, as the game's party screen says (ABLE / NOT ABLE / LEARNED); false = not a machine here. The
// party line is left empty where a species' machines aren't known.
static bool machine_lines(const struct pd_game* g, const struct pd_snapshot* s, int id, char* facts, int factsLen,
                          char* party, int partyLen) {
    struct pd_machine m;
    if (!g || !g->cfg || !pd_machine(g, id, &m)) return false;
    struct pd_move_facts f;
    pd_machine_facts(g, m.move, &f);
    pd_machine_facts_line(&f, f.type >= 0 ? pd_type_name(g, f.type) : NULL, facts, factsLen);
    party[0] = 0;
    if (!s) return true;
    int n = 0;
    for (int i = 0; i < s->partyCount && i < PD_PARTY_SIZE; i++) {
        const struct pd_mon* mon = &s->party[i];
        const char* fit;
        bool known = false;
        for (int k = 0; k < PD_NUM_MOVES; k++) known |= mon->moves[k] == m.move;
        if (mon->egg || mon->species == PD_SPECIES_EGG) fit = "NOT ABLE";
        else if (known) fit = "LEARNED";
        else {
            int fits = pd_machine_fits(g, mon->species, id, m.move);
            if (fits < 0) { party[0] = 0; return true; }
            fit = fits ? "ABLE" : "NOT ABLE";
        }
        char name[32];
        const char* who = mon->egg ? pd_tr("EGG") : mon->nickname[0] ? mon->nickname : pd_species_name(g, mon->species, name, sizeof name);
        if (n < partyLen) n += snprintf(party + n, (size_t) (partyLen - n), "%s%s %s", n ? "   " : "", who, pd_tr(fit));
    }
    return true;
}

// The picked item's description, a window along the bottom (ItemsScreen's), USE / GIVE at its right where they work.
// A machine's facts and party lines take its last two lines.
static void description(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_bag_palette* p,
                        const struct pd_host_info* host, const struct pd_snapshot* s, int id, int y) {
    int x = MARGIN, w = c->w - 2 * MARGIN, h = c->h - y - MARGIN;
    int f = pd_layered_box(c, x, y, w, h, 3, p->desc, p->descLayers, p->descFill);
    bool use = host && host->itemCanUse && host->itemCanUse(id), give = host && host->itemCanGive && host->itemCanGive(id);
    int bw = 44, room = use || give ? bw + 6 : 0;
    const char* text = ui->bagSource ? ui->bagSource->name(ui->bagSource->ctx, id) : pd_item_description(g, id);
    if (!*text) text = pd_item_name(g, id);
    int tx = x + f + 6, tw = w - 2 * (f + 6) - room;
    if (pd_draw_item_icon(c, g, id, x + f + 3, y + (h - PD_ITEM_ICON) / 2, false)) {
        tx += PD_ITEM_ICON + 2;
        tw -= PD_ITEM_ICON + 2;
    }
    char facts[96], party[192];
    const struct pd_bag_source* src = ui->bagSource;
    bool machine = src ? src->machineFacts && src->machineFacts(src->ctx, id, facts, sizeof facts)
                       : machine_lines(g, s, id, facts, sizeof facts, party, sizeof party);
    if (machine && src && !(src->machineParty && src->machineParty(src->ctx, id, party, sizeof party))) party[0] = 0;
    int textLines = (h - 2 * f) / 16 - (machine ? (party[0] ? 2 : 1) : 0);
    if (textLines < 1) textLines = 1;
    pd_text_wrap(c, tx, y + f + 1, tw, 16, textLines, text, p->descText, p->descTextShadow);
    if (machine) {
        int ly = y + h - f - 1 - (party[0] ? 32 : 16);
        pd_text_fit(c, tx, ly, tw, facts, p->descText, p->descTextShadow);
        if (host && host->newWide >> (PD_NEW_BAG_MACHINES - PD_NEW_FIRST_WIDE) & 1) {
            int nw = pd_text_width("NEW") + 8, fw = pd_text_width(facts), nx = tx + (fw < tw - nw - 6 ? fw + 6 : tw - nw);
            pd_round_rect(c, nx, ly + 1, nw, 14, 3, PD_NEW_BADGE);
            pd_text(c, nx + 4, ly - 1, "NEW", PD_BADGE_TEXT, PD_NO_SHADOW);
        }
        if (party[0]) pd_text_fit(c, tx, ly + 16, tw, party, p->descText, p->descTextShadow);
    }
    int bh = (h - 2 * f - 2) / 2, by = y + f + 1, bx = x + w - f - bw - 2;
    if (use && greyed(host, id)) {
        // No Pokémon needs it now: USE shows, faded, and takes no tap.
        pd_title_box(c, bx, by, bw, bh, PD_LIST_FILL);
        pd_text(c, bx + (bw - pd_text_width(pd_tr("USE"))) / 2, pd_text_y(by, bh), pd_tr("USE"), PD_MUTED, PD_MUTED_SHADOW);
    } else if (use) ui_button(ui, c, bx, by, bw, bh, "USE", HIT_BAG_USE);
    if (give) ui_button(ui, c, bx, use ? by + bh + 2 : by, bw, bh, "GIVE", HIT_BAG_GIVE);
}

// Who it goes to: the party's slots, dimmed where it can't (ItemPartyPicker), over the question and CANCEL.
// How many of [item] the bag holds.
static int bag_qty(const struct pd_snapshot* s, int item) {
    int n = 0;
    for (int p = 0; s->bagOk && p < PD_POCKET_COUNT; p++)
        for (int i = 0; i < s->bag[p].count && i < PD_POCKET_SLOTS; i++)
            if (s->bag[p].items[i].id == item) n += s->bag[p].items[i].quantity;
    return n;
}

// APPLY TO ALL's slots into ui->itemAll: the helped ones, in party order, at most as many as the bag holds. The
// return is how many need one.
static int apply_all_slots(struct pd_ui* ui, const struct pd_snapshot* s) {
    int have = bag_qty(s, ui->itemId), need = 0;
    ui->itemAllCount = 0;
    for (int i = 0; i < PD_PARTY_SIZE; i++) {
        bool ok = i < s->partyCount && ui->itemSlots[i].ok;
        need += ok;
        ui->itemAll[i] = ok && ui->itemAllCount < have;
        ui->itemAllCount += ui->itemAll[i];
    }
    return need;
}

static void item_picker(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                        const struct pd_host_info* host) {
    int barH = 26, y = c->h - barH - 2;
    struct pd_canvas top = *c;
    top.h = y;
    if (top.cy1 > y) top.cy1 = y;
    ui_item_grid(ui, &top, g, s);
    int x = MARGIN, w = c->w - 2 * MARGIN;
    char text[64];
    snprintf(text, sizeof(text), pd_tr(ui->itemGive ? "Give %s to which POKéMON?" : "Use %s on which POKéMON?"), pd_item_name(g, ui->itemId));
    bool all = !ui->itemGive && host && host->itemAppliesToAll && host->itemAppliesToAll(ui->itemId);
    int need = apply_all_slots(ui, s), allW = all ? 104 : 0;
    int f = pd_title_box(c, x, y, w, barH, PD_TITLE_FILL);
    pd_text_fit(c, x + f + 5, pd_text_y(y, barH), w - 84 - allW, text, PD_TITLE_TEXT, PD_TITLE_SHADOW);
    if (all && ui->itemAllCount > 0) {
        ui_button(ui, c, x + w - 68 - allW, y + 3, allW - 4, barH - 6, "APPLY TO ALL", HIT_ITEM_ALL);
        if (host->itemApplyAllNew) {
            // NEW: on the button's top right corner, as the Android picker has it.
            int nw = pd_text_width("NEW") + 8, nx = x + w - 72 - nw + 6, ny = y - 6;
            pd_round_rect(c, nx, ny, nw, 14, 3, PD_NEW_BADGE);
            pd_text(c, nx + 4, ny - 2, "NEW", PD_BADGE_TEXT, PD_NO_SHADOW);
        }
    }
    ui_button(ui, c, x + w - 68, y + 3, 62, barH - 6, "CANCEL", HIT_ITEM_CANCEL);
    if (ui->itemAskAll) {
        // Said first: how many it uses, and on whom.
        pd_dim(c, 0xA0);
        ui->hitCount = 0;
        char names[96] = "", line[200];
        for (int i = 0; i < PD_PARTY_SIZE; i++) {
            if (!ui->itemAll[i]) continue;
            if (*names) strncat(names, ", ", sizeof(names) - strlen(names) - 1);
            strncat(names, s->party[i].nickname, sizeof(names) - strlen(names) - 1);
        }
        const char* item = pd_item_name(g, ui->itemId);
        if (ui->itemAllCount < need)
            snprintf(line, sizeof line, pd_tr("The bag has %d %s for the %d POKéMON that need one. Use them on %s?"), ui->itemAllCount,
                     item, need, names);
        else if (ui->itemAllCount == 1)
            snprintf(line, sizeof line, pd_tr("Only %s needs it. Use 1 %s?"), names, item);
        else
            snprintf(line, sizeof line, pd_tr("This uses %d %s, one each on %s. Go ahead?"), ui->itemAllCount, item, names);
        int bx = x + 16, bw = w - 32, bh = 4 * 16 + 14, by = (c->h - bh - 34) / 2;
        int lf = pd_list_box(c, bx, by, bw, bh);
        pd_text_wrap(c, bx + lf + 6, by + lf + 4, bw - 2 * (lf + 6), 16, 4, line, PD_LABEL, PD_LABEL_SHADOW);
        char yes[16];
        snprintf(yes, sizeof yes, pd_tr("USE %d"), ui->itemAllCount);
        ui->startId = HIT_ITEM_ALL_NO;
        ui_button(ui, c, c->w / 2 - 96 - 6, by + bh + 6, 96, 24, yes, HIT_ITEM_ALL_YES);
        ui_button(ui, c, c->w / 2 + 6, by + bh + 6, 96, 24, "CANCEL", HIT_ITEM_ALL_NO);
        return;
    }
    if (ui->itemMoveSlot < 0) return;
    // A one-move PP item: which move, a list over the rest.
    pd_dim(c, 0xA0);
    const struct pd_mon* m = &s->party[ui->itemMoveSlot];
    int ly = 40, rowH = 26, lh = 4 * rowH + 8;
    int lf = pd_list_box(c, x + 30, ly, w - 60, lh);
    for (int i = 0; i < PD_NUM_MOVES; i++) {
        int ry = ly + lf + 2 + i * rowH;
        char buf[40];
        if (!m->moves[i]) continue;
        bool ok = ui->itemSlots[ui->itemMoveSlot].moves[i];
        pd_text(c, x + 40, pd_text_y(ry, rowH), pd_move_name(g, m->moves[i], buf, sizeof(buf)), ok ? PD_LABEL : PD_MUTED,
                ok ? PD_LABEL_SHADOW : PD_MUTED_SHADOW);
        snprintf(buf, sizeof(buf), "PP %d", m->pp[i]);
        pd_text_right(c, x + w - 40, pd_text_y(ry, rowH), buf, PD_VALUE, PD_VALUE_SHADOW);
        if (ok) ui_add_hit(ui, x + 30, ry, w - 60, rowH, HIT_ITEM_MOVE + i);
    }
}

int pd_ui_bag_tab_step(const int* keys, int count, int key, int dy) {
    if (count <= 0) return key;
    int at = 0;
    for (int i = 0; i < count; i++)
        if (keys[i] == key) at = i;
    at += dy > 0 ? 1 : dy < 0 ? -1 : 0;
    return keys[at < 0 ? 0 : at >= count ? count - 1 : at];
}

void pd_ui_bag_cycle_sort(struct pd_ui* ui) {
    ui->bagSort = (ui->bagSort + 1) % 3;
    ui->bagSelected = -1;
    ui->bagScroll = 0;
}

bool ui_bag_act(struct pd_ui* ui, int id, const struct pd_snapshot* s) {
    if (id == HIT_BAG_SORT) {
        pd_ui_bag_cycle_sort(ui);
        return true;
    }
    if (id == HIT_BAG_USE || id == HIT_BAG_GIVE) {
        ui->itemGive = id == HIT_BAG_GIVE;
        ui->itemAskAll = false;
        ui->itemId = ui->bagItemShown;
        ui->action = PD_ACTION_ITEM_PICK;
        return true;
    }
    if (id == HIT_ITEM_ALL) {
        if (ui->itemAllCount > 0) ui->itemAskAll = true;
        return true;
    }
    if (id == HIT_ITEM_ALL_YES || id == HIT_ITEM_ALL_NO) {
        ui->itemAskAll = false;
        if (id == HIT_ITEM_ALL_YES && ui->itemAllCount > 0) {
            ui->itemPicking = false;
            ui->action = PD_ACTION_ITEM_APPLY_ALL;
        }
        return true;
    }
    if (id == HIT_ITEM_CANCEL) {
        if (ui->itemMoveSlot >= 0) ui->itemMoveSlot = -1;
        else ui->itemPicking = false;
        return true;
    }
    if (id >= HIT_ITEM_SLOT && id < HIT_ITEM_SLOT + PD_PARTY_SIZE) {
        int slot = id - HIT_ITEM_SLOT;
        if (!ui->itemSlots[slot].ok) return true;
        bool anyMove = false;
        for (int i = 0; i < 4; i++) anyMove |= ui->itemSlots[slot].moves[i];
        if (anyMove) {
            ui->itemMoveSlot = slot;
            return true;
        }
        ui->itemSlot = slot;
        ui->itemMove = 0;
        ui->itemPicking = false;
        ui->action = PD_ACTION_ITEM_APPLY;
        return true;
    }
    if (id >= HIT_ITEM_MOVE && id < HIT_ITEM_MOVE + 4) {
        ui->itemSlot = ui->itemMoveSlot;
        ui->itemMove = id - HIT_ITEM_MOVE;
        ui->itemMoveSlot = -1;
        ui->itemPicking = false;
        ui->action = PD_ACTION_ITEM_APPLY;
        return true;
    }
    (void) s;
    return false;
}

void ui_bag_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                const struct pd_host_info* host) {
    if (ui->itemPicking) {
        item_picker(ui, c, g, s, host);
        return;
    }
    if (!s->bagOk) {
        ui_notice(c, "NO BAG YET", "The bag shows once the game", "has loaded a save.");
        return;
    }
    const struct pd_bag_palette* p = ui->bagPalette ? ui->bagPalette : pd_bag_cur;
    if (p->hasBackdrop) {
        for (int y = 0; y < c->h; y += 8) pd_fill(c, 0, y, c->w, 8, (y / 8) % 2 ? p->backdropB : p->backdropA);
    }
    static struct bag_view v;
    gather(ui, g, s, &v);
    ui->bagTabCount = v.tabs;
    if (ui->bagSort == 1) qsort(v.rows, (size_t) v.count, sizeof(v.rows[0]), by_name);
    else if (ui->bagSort == 2) qsort(v.rows, (size_t) v.count, sizeof(v.rows[0]), by_count);
    if (ui->bagSelected >= v.count) ui->bagSelected = -1;
    int tabW = c->w * 27 / 100, panelX = MARGIN + tabW - (ui->shoulderTabs ? 0 : 3);
    bool details = ui->bagSelected >= 0 && (!ui->bagSource || ui->bagDetails);
    int descH = DESC_H;
    if (details) {
        // A machine's description gets its facts and party lines too.
        const int id = v.rows[ui->bagSelected].item.id;
        const struct pd_bag_source* src = ui->bagSource;
        char facts[96];
        if (src ? src->machineFacts && src->machineFacts(src->ctx, id, facts, sizeof facts) : g && g->cfg && machine_move(g, id, facts, sizeof facts))
            descH += MACHINE_H;
    }
    int bottom = details ? c->h - MARGIN - descH - 4 : c->h - MARGIN;
    list(ui, c, p, &v, panelX, CONTENT_Y, c->w - MARGIN - panelX, bottom - CONTENT_Y, ui->bagSource ? ui->bagHost : host);
    const bool sort = !details && (ui->shoulderTabs || ui->bagSelected < 0);
    const int sortY = c->h - MARGIN - 22;
    int frame = 0;
    for (int i = 0; i < p->panelLayers; i++) frame += p->panel[i].width;
    tabs(ui, c, p, &v, MARGIN, tabW - 4, sort ? sortY - 3 : bottom, panelX + frame);
    if (sort) {
        // SORT: under the tabs, like the description bar's corner.
        static const char* const SORTS[3] = { "DEFAULT", "NAME", "COUNT" };
        int sy = sortY, sw = tabW - 4;
        pd_layered_box(c, MARGIN, sy, sw, 22, 3, p->desc, p->descLayers, p->descFill);
        const char* sortLabel = pd_tr(SORTS[ui->bagSort]);
        char hint[16];
        snprintf(hint, sizeof hint, pd_tr("SEL %s"), sortLabel);
        if (ui->shoulderTabs && pd_text_width(hint) <= sw - 8) sortLabel = hint;
        pd_text(c, MARGIN + (sw - pd_text_width(sortLabel)) / 2, pd_text_y(sy, 22), sortLabel, p->descText, p->descTextShadow);
        ui_add_hit(ui, MARGIN, sy, sw, 22, HIT_BAG_SORT);
    }
    if (details) {
        ui->bagItemShown = v.rows[ui->bagSelected].item.id;
        description(ui, c, g, p, ui->bagSource ? ui->bagHost : host, ui->bagSource ? NULL : s, ui->bagItemShown, bottom + 4);
    }
}

void pd_ui_bag_view(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s) {
    ui->hitCount = 0;
    if (!ui->keepBackdrop) pd_backdrop(c);
    ui_bag_tab(ui, c, g, s, NULL);
}

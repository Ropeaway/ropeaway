// STATES (StatesScreen.kt): the host's slots with their pictures, SAVE and LOAD on the one picked.
#include <stdio.h>

#include "pd_ui_internal.h"
#include "pd_settings.h"
#include "pd_tr.h"

#define TITLE_ROW 24
#define UNDO_ROW 22
#define CARDS 3

// The slot's picture: every [step]th pixel of the quarter-size frame, into w x h.
static void thumb(struct pd_canvas* c, const uint32_t* px, int x, int y, int w, int h) {
    for (int yy = 0; yy < h; yy++)
        for (int xx = 0; xx < w; xx++)
            pd_fill(c, x + xx, y + yy, 1, 1, px[(yy * PD_STATE_THUMB_H / h) * PD_STATE_THUMB_W + xx * PD_STATE_THUMB_W / w]);
}

// SAFETY NET's line for a kept state, in the player's language: BEFORE <boss>, LEGENDARY, SHINY <species>.
static const char* safety_label(const struct pd_safety_slot* s, char* buf, size_t n) {
    switch (s->kind) {
    case PD_SAFETY_BOSS: return pd_trf(buf, n, "BEFORE {0}", s->arg, NULL, NULL, NULL);
    case PD_SAFETY_LEGENDARY: return pd_tr("LEGENDARY");
    case PD_SAFETY_SHINY: return pd_trf(buf, n, "SHINY {0}", s->arg, NULL, NULL, NULL);
    default: return "";
    }
}

// SAFETY NET under the slots: its title (OFF beside it while the setting is off) and the kept states, newest first, a
// row each with its picture, its label and its time; a tap asks to load it.
static void safety_section(struct pd_ui* ui, struct pd_canvas* c, const struct pd_host_info* host, int x, int y, int w,
                           int h) {
    int f = pd_title_box(c, x, y, w, ROW_H, PD_TITLE_FILL);
    pd_text(c, x + f + 6, pd_text_y(y, ROW_H), pd_tr("SAFETY NET"), PD_TITLE_TEXT, PD_TITLE_SHADOW);
    if (ui->settings && !pd_settings_safety_net(ui->settings->safetyNet, host->safetyNetNuzlocke))
        pd_text_right(c, x + w - f - 6, pd_text_y(y, ROW_H), pd_tr("OFF"), PD_TITLE_TEXT, PD_TITLE_SHADOW);
    y += ROW_H + 2;
    h -= ROW_H + 2;
    int lf = pd_list_box(c, x, y, w, h);
    int ix = x + lf + 2, iw = w - 2 * (lf + 2), top = y + lf + 1, rows = h - 2 * lf - 2;
    int rh = rows / PD_SAFETY_SLOTS;
    for (int i = 0; i < PD_SAFETY_SLOTS; i++) {
        const struct pd_safety_slot* s = &host->safety[i];
        int ry = top + i * rh, tx = ix + 2;
        if (s->used) {
            int th = rh - 3;
            if (th >= 12) { // room for its picture
                int tw = th * 3 / 2;
                pd_fill(c, tx, ry + 1, tw, th, pd_cur->imageWell);
                if (s->thumb) thumb(c, s->thumb, tx + 1, ry + 2, tw - 2, th - 2);
                tx += tw + 6;
            }
            char buf[64];
            int ww = pd_text_width(s->when);
            pd_text_fit(c, tx, pd_text_y(ry, rh), ix + iw - ww - 8 - tx, safety_label(s, buf, sizeof(buf)), PD_LABEL,
                        PD_LABEL_SHADOW);
            pd_text_right(c, ix + iw - 2, pd_text_y(ry, rh), s->when, PD_MUTED, PD_MUTED_SHADOW);
            ui_add_hit(ui, ix, ry, iw, rh, HIT_STATE_SAFETY + i);
        } else {
            pd_text_fit(c, tx, pd_text_y(ry, rh), iw - 4, pd_tr("EMPTY"), PD_MUTED, PD_MUTED_SHADOW);
        }
        if (i < PD_SAFETY_SLOTS - 1) pd_fill(c, ix, ry + rh - 1, iw, 1, PD_MUTED);
    }
}

void ui_states_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_host_info* host) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, w, TITLE_ROW, PD_TITLE_FILL);
    pd_text(c, x + f + 6, pd_text_y(CONTENT_Y, TITLE_ROW), pd_tr("SAVE STATES"), PD_TITLE_TEXT, PD_TITLE_SHADOW);
    char name[16];
    snprintf(name, sizeof(name), pd_tr("SLOT %d"), host->slotSelected);
    pd_text_right(c, x + w - f - 6, pd_text_y(CONTENT_Y, TITLE_ROW), name, PD_TITLE_TEXT, PD_TITLE_SHADOW);

    int y = CONTENT_Y + TITLE_ROW + 3, half = (w - 4) / 2;
    if (host->undoSave) ui_button(ui, c, x, y, half, UNDO_ROW, "UNDO SAVE", HIT_STATE_UNDO_SAVE);
    else {
        pd_title_box(c, x, y, half, UNDO_ROW, PD_LIST_FILL);
        pd_text(c, x + (half - pd_text_width(pd_tr("UNDO SAVE"))) / 2, pd_text_y(y, UNDO_ROW), pd_tr("UNDO SAVE"), PD_MUTED, PD_MUTED_SHADOW);
    }
    if (host->undoLoad) ui_button(ui, c, x + half + 4, y, half, UNDO_ROW, "UNDO LOAD", HIT_STATE_UNDO_LOAD);
    else {
        pd_title_box(c, x + half + 4, y, half, UNDO_ROW, PD_LIST_FILL);
        pd_text(c, x + half + 4 + (half - pd_text_width(pd_tr("UNDO LOAD"))) / 2, pd_text_y(y, UNDO_ROW), pd_tr("UNDO LOAD"), PD_MUTED, PD_MUTED_SHADOW);
    }
    y += UNDO_ROW + 3;

    // Three cards, the picked one among them; a tap on a neighbour moves the row on.
    int first = host->slotSelected - 1;
    if (first > PD_STATE_SLOTS - CARDS) first = PD_STATE_SLOTS - CARDS;
    if (first < 0) first = 0;
    int cw = (w - 2 * 3) / CARDS, ch = c->h - y - 2;
    if (host->hasSafetyNet) { // SAFETY NET takes the bottom two fifths (a title and three rows at the least)
        int sh = ch * 2 / 5;
        if (sh < ROW_H + 2 + 3 * 15 + 6) sh = ROW_H + 2 + 3 * 15 + 6;
        ch -= sh + 3;
        safety_section(ui, c, host, x, y + ch + 3, w, sh);
    }
    for (int k = 0; k < CARDS; k++) {
        int i = first + k, cx = x + k * (cw + 3);
        const struct pd_state_slot* slot = &host->slots[i];
        bool sel = i == host->slotSelected;
        int lf = pd_list_box(c, cx, y, cw, ch);
        int ix = cx + lf + 2, iw = cw - 2 * (lf + 2), iy = y + lf + 1;
        if (sel) pd_fill(c, ix - 2, iy - 1, iw + 4, ch - 2 * lf + 2, PD_ROW_SELECTED);
        snprintf(name, sizeof(name), pd_tr("SLOT %d"), i);
        pd_text(c, ix + 2, iy - 1, name, PD_LABEL, PD_LABEL_SHADOW);
        if (sel) pd_triangle(c, ix + iw - 6, iy + 3, 4, PD_LEFT, PD_VALUE);
        // The picture as tall as the card has room for over its time and buttons (shorter with SAFETY NET below).
        int th = iw * 2 / 3, ty = iy + 16, room = y + ch - lf - 21 - 2 - 14 - ty;
        if (th > room) th = room;
        if (th >= 8) {
            int tw = th < iw * 2 / 3 ? th * 3 / 2 : iw;
            pd_fill(c, ix, ty, tw, th, pd_cur->imageWell);
            if (slot->thumb) thumb(c, slot->thumb, ix + 1, ty + 1, tw - 2, th - 2);
            ty += th + 2;
        }
        pd_text_fit(c, ix, ty, iw, slot->used ? slot->when : pd_tr("EMPTY"), PD_MUTED, PD_MUTED_SHADOW);
        // The picked card's hit stops above its buttons, so the D-pad steps down from the card onto SAVE / LOAD.
        int by = y + ch - lf - 21, bw = (iw - 2) / 2;
        ui_add_hit(ui, cx, y, cw, sel ? by - 2 - y : ch, HIT_STATE_SLOT + i);
        if (sel) {
            ui_button(ui, c, ix, by, bw, 19, "SAVE", HIT_STATE_SAVE);
            if (slot->used) ui_button(ui, c, ix + bw + 2, by, bw, 19, "LOAD", HIT_STATE_LOAD);
        }
    }
}

bool ui_states_act(struct pd_ui* ui, int id) {
    if (id >= HIT_STATE_SLOT && id < HIT_STATE_SLOT + PD_STATE_SLOTS) {
        ui->action = PD_ACTION_STATE_SLOT;
        ui->actionSlot = id - HIT_STATE_SLOT;
        return true;
    }
    if (id >= HIT_STATE_SAFETY && id < HIT_STATE_SAFETY + PD_SAFETY_SLOTS) {
        ui->actionSlot = id - HIT_STATE_SAFETY;
        ui->overlay = PD_OVERLAY_CONFIRM_SAFETY;
        return true;
    }
    if (id == HIT_STATE_UNDO_SAVE || id == HIT_STATE_UNDO_LOAD) {
        ui->action = id == HIT_STATE_UNDO_SAVE ? PD_ACTION_UNDO_SAVE : PD_ACTION_UNDO_LOAD;
        return true;
    }
    if (id == HIT_STATE_SAVE) {
        ui->overlay = PD_OVERLAY_CONFIRM_SAVE;
        return true;
    }
    if (id == HIT_STATE_LOAD) {
        ui->overlay = PD_OVERLAY_CONFIRM_LOAD;
        return true;
    }
    return false;
}

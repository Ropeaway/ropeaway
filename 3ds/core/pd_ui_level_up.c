// SPDX-License-Identifier: GPL-3.0-or-later
// LEVEL UP ALL's pop-ups (upstream 1.7.0's LevelUpAllFlow.kt): pick whose Pokemon, pick a target (or a level of the
// player's own), pick what new moves do, confirm, answer the moves, see what happened. The host reads the roster
// before the first (PD_ACTION_LEVEL_UP) and writes after the last answer (PD_ACTION_LEVEL_UP_APPLY).
#include <stdio.h>
#include <string.h>

#include "pd_tables.h"
#include "pd_ui_internal.h"

static const char* const SCOPES[PD_LVL_SCOPES] = { "PARTY AND PC", "PARTY ONLY", "PC ONLY" };

static const struct pd_lvl_tables* tables(const struct pd_ui* ui) {
    return pd_lvl_tables_for(ui->drawnGame);
}

// The Pokemon's name as the question says it: its nickname, else its species'.
static void mon_name(const struct pd_ui* ui, const struct pd_lvl_flow* f, const struct pd_lvl_plan* p, char* out,
                     size_t len) {
    pd_gen3_text(f->slots[p->slot].rec + 8, 10, out, len);
    bool blank = true;
    for (const char* q = out; *q && blank; q++) blank = *q == ' ';
    if (blank) pd_species_name(ui->drawnGame, p->species, out, len);
}

void ui_level_up_overlay(struct pd_ui* ui, struct pd_canvas* c) {
    struct pd_lvl_flow* f = ui->levelUp;
    if (!f) return;
    static char text[6][48];
    const char* options[6];
    switch (f->step) {
    case PD_LVL_STEP_WHO:
        for (int i = 0; i < PD_LVL_SCOPES; i++) {
            snprintf(text[i], sizeof text[i], f->lowest[i] ? "%s" : "%s (N/A)", SCOPES[i]);
            options[i] = text[i];
        }
        ui_pick_list(ui, c, "LEVEL UP ALL", options, PD_LVL_SCOPES, 0);
        break;
    case PD_LVL_STEP_TARGET: {
        int from, to;
        snprintf(text[0], sizeof text[0], "HIGHEST: LV %d", f->highest);
        if (f->bossLevel) snprintf(text[1], sizeof text[1], "NEXT BOSS: LV %d", f->bossLevel);
        else snprintf(text[1], sizeof text[1], "NEXT BOSS (N/A)");
        snprintf(text[2], sizeof text[2], pd_lvl_pickable(f, f->scope, &from, &to) ? "PICK A LEVEL" : "PICK A LEVEL (N/A)");
        for (int i = 0; i < 3; i++) options[i] = text[i];
        int y = ui_pick_list(ui, c, "LEVEL UP ALL", options, 3, 0);
        char note[80];
        if (f->bossLevel) snprintf(note, sizeof note, "NEXT: %.60s", f->bossName);
        else snprintf(note, sizeof note, "Every boss is beaten");
        pd_text_fit(c, MARGIN + 10, y + 4, c->w - 2 * MARGIN - 20, note, PD_VALUE, PD_VALUE_SHADOW);
        break;
    }
    case PD_LVL_STEP_PICK: {
        int from = 1, to = 100;
        pd_lvl_pickable(f, f->scope, &from, &to);
        int x = MARGIN, w = c->w - 2 * MARGIN, y = CONTENT_Y + 8;
        int tf = pd_title_box(c, x, y, w, 24, PD_TITLE_FILL);
        pd_text(c, x + tf + 6, pd_text_y(y, 24), "PICK A LEVEL", PD_TITLE_TEXT, PD_TITLE_SHADOW);
        y += 28;
        int h = 2 * 7 + 4 + 76;
        int lf = pd_list_box(c, x, y, w, h);
        char lv[16], range[40];
        snprintf(lv, sizeof lv, "LV %d", f->level);
        pd_text_scaled(c, (c->w - 2 * pd_text_width(lv)) / 2, y + lf + 4, lv, PD_VALUE, PD_VALUE_SHADOW, 2);
        snprintf(range, sizeof range, "LV %d TO %d", from, to);
        pd_text(c, (c->w - pd_text_width(range)) / 2, y + lf + 34, range, PD_MUTED, PD_MUTED_SHADOW);
        static const char* const STEPS[4] = { "-10", "-1", "+1", "+10" };
        int bw = (w - 2 * lf - 8 - 3 * 6) / 4;
        if (bw > 60) bw = 60;
        int bx = (c->w - (4 * bw + 3 * 6)) / 2, by = y + lf + 52;
        for (int i = 0; i < 4; i++) ui_button(ui, c, bx + i * (bw + 6), by, bw, 22, STEPS[i], HIT_LVL_STEP + i);
        y += h + 6;
        ui->startId = HIT_YES;
        ui_button(ui, c, c->w / 2 - 96 - 6, y, 96, 24, "DONE", HIT_YES);
        ui_button(ui, c, c->w / 2 + 6, y, 96, 24, "CANCEL", HIT_NO);
        break;
    }
    case PD_LVL_STEP_MOVES: {
        static const char* const MOVES[2] = { "SKIP THEM ALL", "ASK FOR EACH" };
        ui_pick_list(ui, c, "NEW MOVES", MOVES, 2, 0);
        break;
    }
    case PD_LVL_STEP_CONFIRM: {
        int evolving = 0;
        for (int i = 0; i < f->planCount; i++) evolving += f->plans[i].species != f->plans[i].oldSpecies;
        char msg[160], evolve[32] = "";
        if (evolving) snprintf(evolve, sizeof evolve, " %d WILL EVOLVE.", evolving);
        snprintf(msg, sizeof msg, "%d POKéMON GO UP TO LV %d.%s Save in the game to keep it.", f->planCount, f->level,
                 evolve);
        ui_confirm(ui, c, "LEVEL UP ALL", msg, "RAISE");
        break;
    }
    case PD_LVL_STEP_ASK: {
        if (f->qPlan >= f->planCount) break;
        const struct pd_lvl_plan* p = &f->plans[f->qPlan];
        char name[24], move[32], title[80];
        mon_name(ui, f, p, name, sizeof name);
        pd_move_name(ui->drawnGame, p->learnable[f->qNext], move, sizeof move);
        snprintf(title, sizeof title, "%s CAN LEARN %s", name, move);
        for (int i = 0; i < 4; i++) {
            pd_move_name(ui->drawnGame, p->moves[i], move, sizeof move);
            snprintf(text[i], sizeof text[i], "FORGET %s", move);
            options[i] = text[i];
        }
        options[4] = "DON'T LEARN IT";
        options[5] = "SKIP THE REST";
        ui_pick_list(ui, c, title, options, 6, 4);
        break;
    }
    case PD_LVL_STEP_NOTICE:
        ui_message_ok(ui, c, "LEVEL UP ALL", f->notice, "OK");
        break;
    default: break;
    }
}

static void close_flow(struct pd_ui* ui) {
    ui->levelUp->step = PD_LVL_STEP_NONE;
    ui->overlay = PD_OVERLAY_NONE;
}

static void notice(struct pd_lvl_flow* f, const char* text) {
    snprintf(f->notice, sizeof f->notice, "%s", text);
    f->step = PD_LVL_STEP_NOTICE;
}

// A target picked: nobody below it gets the notice, else on to the moves.
static void planned(struct pd_ui* ui, struct pd_lvl_flow* f, int level) {
    const struct pd_lvl_tables* t = tables(ui);
    if (!t) notice(f, "Something went wrong. Nothing was raised.");
    else if (!pd_lvl_plan_all(ui->drawnGame, t, f, level, f->scope)) notice(f, "Everyone is at that level already.");
    else f->step = PD_LVL_STEP_MOVES;
}

// The answers are in: the host writes them (its result comes back as the notice).
static void write(struct pd_ui* ui, struct pd_lvl_flow* f) {
    for (int i = 0; i < f->planCount; i++) {
        struct pd_lvl_plan* p = &f->plans[i];
        p->teach = memcmp(p->moves, p->known, sizeof p->moves) != 0;
    }
    f->step = PD_LVL_STEP_WRITE;
    // The pop-up goes first: a second tap on RAISE would write again.
    ui->overlay = PD_OVERLAY_NONE;
    ui->action = PD_ACTION_LEVEL_UP_APPLY;
}

// The next question, or the write when none are left.
static void next_step(struct pd_ui* ui, struct pd_lvl_flow* f) {
    const struct pd_lvl_tables* t = tables(ui);
    int plan, move;
    if (t && pd_lvl_question(ui->drawnGame, t, f, &plan, &move)) f->step = PD_LVL_STEP_ASK;
    else write(ui, f);
}

bool ui_level_up_act(struct pd_ui* ui, int id) {
    struct pd_lvl_flow* f = ui->levelUp;
    if (ui->overlay != PD_OVERLAY_LEVEL_UP || !f) return false;
    int i = id >= HIT_OPTION && id < HIT_OPTION + 16 ? id - HIT_OPTION : -1;
    if (id == HIT_SCRIM || id == HIT_NO) {
        close_flow(ui);
        return true;
    }
    switch (f->step) {
    case PD_LVL_STEP_WHO:
        if (i >= 0 && i < PD_LVL_SCOPES && f->lowest[i]) {
            f->scope = (enum pd_lvl_scope) i;
            f->step = PD_LVL_STEP_TARGET;
        }
        break;
    case PD_LVL_STEP_TARGET: {
        int from, to;
        if (i == 0) planned(ui, f, f->highest);
        else if (i == 1 && f->bossLevel) planned(ui, f, f->bossLevel);
        else if (i == 2 && pd_lvl_pickable(f, f->scope, &from, &to)) {
            f->level = to; // starts at the top: the highest it may go
            f->step = PD_LVL_STEP_PICK;
        }
        break;
    }
    case PD_LVL_STEP_PICK: {
        int from = 1, to = 100;
        pd_lvl_pickable(f, f->scope, &from, &to);
        static const int STEP[4] = { -10, -1, 1, 10 };
        if (id >= HIT_LVL_STEP && id < HIT_LVL_STEP + 4) {
            int l = f->level + STEP[id - HIT_LVL_STEP];
            f->level = l < from ? from : l > to ? to : l;
        } else if (id == HIT_YES) {
            planned(ui, f, f->level);
        }
        break;
    }
    case PD_LVL_STEP_MOVES:
        if (i == 0 || i == 1) {
            f->ask = i == 1;
            f->step = PD_LVL_STEP_CONFIRM;
        }
        break;
    case PD_LVL_STEP_CONFIRM:
        if (id == HIT_YES) {
            pd_lvl_ask_start(f);
            if (f->ask) next_step(ui, f);
            else write(ui, f);
        }
        break;
    case PD_LVL_STEP_ASK:
        if (i >= 0 && i < 4) pd_lvl_answer(f, i);
        else if (i == 4) pd_lvl_answer(f, -1);
        else if (i == 5) pd_lvl_skip_rest(f);
        else break;
        next_step(ui, f);
        break;
    case PD_LVL_STEP_NOTICE:
        if (id == HIT_YES) close_flow(ui);
        break;
    default: break;
    }
    return true;
}

// The BAG's TM / HM pocket (pd_machines.h): the app's Machines.kt for the GBA games, and the DS games' move facts.
#include "pd_machines.h"

#include <stdio.h>
#include <string.h>

#include "pd_dex_details.h"
#include "pd_game.h"
#include "pd_tables.h"
#include "pd_tr.h"

#define GEN3_TM01 289

static bool unbound(const struct pd_game* g) { return g && g->guide == PD_GUIDE_UNBOUND; }

// The game keeps retail's moves (FireRed / LeafGreen / Ruby / Sapphire / Emerald, any language): no hack names its own.
static bool retail_moves(const struct pd_game* g) {
    return g && (g->kind == PD_GAME_FIRERED || g->kind == PD_GAME_EMERALD) && g->cfg && !(g->cfg->text && g->cfg->text->moves);
}

static void set_label(struct pd_machine* out, bool hm, int n, int move) {
    snprintf(out->label, sizeof out->label, "%s%02u", hm ? "HM" : "TM", (unsigned) n % 1000u);
    out->move = move;
    out->hm = hm;
}

static int u16le(const uint8_t* p) { return p[0] | p[1] << 8; }

bool pd_machine(const struct pd_game* g, int item, struct pd_machine* out) {
    if (!g || !out) return false;
    if (unbound(g)) {
        for (int i = 0; i < pd_unbound_machine_items_count; i++) {
            if (pd_unbound_machine_items[i] != item) continue;
            const bool hm = i >= 120;
            set_label(out, hm, hm ? i - 119 : i + 1, pd_unbound_machine_moves[i]);
            return out->move > 0;
        }
        return false;
    }
    if (!retail_moves(g) || item < GEN3_TM01 || item >= GEN3_TM01 + 58) return false;
    const int i = item - GEN3_TM01;
    int move = 0;
    // A randomized ROM's own machines, where the dex tables say where they are; else retail's list.
    const uint8_t* rom = g->cfg->dexTmhmMoves ? pd_rom_at(g, g->cfg->dexTmhmMoves, 58 * 2) : NULL;
    if (rom) move = u16le(rom + 2 * i);
    else if (!g->randomized) move = pd_gen3_machine_moves[i];
    if (move <= 0) return false;
    set_label(out, i >= 50, i >= 50 ? i - 49 : i + 1, move);
    return true;
}

void pd_machine_facts(const struct pd_game* g, int move, struct pd_move_facts* out) {
    out->type = pd_move_type(g, move);
    out->power = pd_move_power(g, move);
    out->kind = pd_move_kind(g, move);
    out->accuracy = pd_move_accuracy(g, move);
    out->pp = pd_move_base_pp(g, move);
}

int pd_machine_fits(const struct pd_game* g, int species, int item, int move) {
    if (!g || species <= 0) return -1;
    if (unbound(g)) {
        for (int i = 0; i < pd_unbound_machine_items_count; i++) {
            if (pd_unbound_machine_items[i] != item) continue;
            const int at = 16 * species + i / 8;
            if (at >= pd_unbound_machine_learnsets_count) return -1;
            return pd_unbound_machine_learnsets[at] >> (i % 8) & 1;
        }
        return -1;
    }
    if (!pd_dex_has_details(g) || !g->cfg->dexTmhm || !g->cfg->dexTmhmMoves) return -1;
    uint16_t moves[PD_TM_MOVES_MAX];
    const int n = pd_dex_tm_moves(g, species, moves, PD_TM_MOVES_MAX);
    for (int i = 0; i < n; i++)
        if (moves[i] == move) return 1;
    return 0;
}

bool pd_ds_move_facts(bool gen5, int move, int* accuracy, int* pp, int* kind) {
    const uint32_t* t = gen5 ? pd_gen5_move_facts : pd_gen4_move_facts;
    const int n = gen5 ? pd_gen5_move_facts_count : pd_gen4_move_facts_count;
    if (move <= 0 || move >= n || (t[move] >> 16) == 3) return false;
    *accuracy = (int) (t[move] & 0xFF);
    *pp = (int) (t[move] >> 8 & 0xFF);
    *kind = (int) (t[move] >> 16);
    return true;
}

void pd_machine_facts_line(const struct pd_move_facts* f, const char* typeName, char* out, int len) {
    static const char* kinds[] = { "PHYSICAL", "SPECIAL", "STATUS" };
    int n = 0;
    out[0] = 0;
#define ADD(...) do { if (n < len) n += snprintf(out + n, (size_t) (len - n), __VA_ARGS__); } while (0)
    if (typeName && *typeName) ADD("%s", typeName);
    if (f->kind >= 0 && f->kind <= 2) ADD("%s%s", n ? "  " : "", pd_tr(kinds[f->kind]));
    if (f->power > 1) ADD("%s%s %d", n ? "  " : "", pd_tr("PWR"), f->power);
    else if (f->power == 1) ADD("%s%s %s", n ? "  " : "", pd_tr("PWR"), pd_tr("VAR"));
    else ADD("%s%s -", n ? "  " : "", pd_tr("PWR"));
    if (f->accuracy == 0) ADD("  %s -", pd_tr("ACC"));
    else if (f->accuracy > 0) ADD("  %s %d", pd_tr("ACC"), f->accuracy);
    if (f->pp > 0) ADD("  %s %d", pd_tr("PP"), f->pp);
#undef ADD
}

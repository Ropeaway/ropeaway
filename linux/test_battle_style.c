// SPDX-License-Identifier: GPL-3.0-or-later
// BATTLE STYLE (pd_ui_battle_gen5.c, the app's BattleControlsGen5.kt): the BATTLE tab's controls in GEN 5's look - the
// ball with FIGHT! on its band, BAG / RUN / POKéMON plates, the move plates, the party screen - with the same taps as
// GEN 4's, the setting kept in settings.ini, and Game Boy games keeping their own boxes.
// PD_BATTLE_STYLE_SHOTS=<dir> writes the companion as PNGs to look at.
#include "pd_binput.h"
#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t pixels[320 * 240];

static bool read_ram(void* ctx, uint32_t addr, void* out, size_t len) {
    (void) ctx;
    (void) addr;
    memset(out, 0, len);
    return true;
}
static bool write_ram(void* ctx, uint32_t addr, const void* data, size_t len) {
    (void) ctx;
    (void) addr;
    (void) data;
    (void) len;
    return true;
}

static int hit_id(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return i;
    return -1;
}
static void tap(struct pd_ui* ui, int id) {
    int k = hit_id(ui, id);
    assert(k >= 0);
    struct pd_hit h = ui->hits[k];
    pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, true);
    pd_ui_touch(ui, h.x + h.w / 2, h.y + h.h / 2, false);
}
static void shot(const struct pd_canvas* c, const char* name) {
    const char* dir = getenv("PD_BATTLE_STYLE_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    static uint32_t out[320 * 240];
    for (int i = 0; i < c->w * c->h; i++) out[i] = c->px[i] | 0xFF000000u;
    pd_png_write(path, c->w, c->h, out);
}

int main(void) {
    static uint8_t rom[0x1000000];
    memcpy(rom + 0xAC, "BPEE", 4);
    struct pd_game g;
    pd_game_detect(&g, rom, sizeof rom);
    static struct pd_binput b;
    pd_binput_init(&b, &g, read_ram, write_ram, NULL);

    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.battleStyle == PD_BATTLE_STYLE_GEN4); // GEN 4 at first, as the app's
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    ui.battleInput = &b;
    struct pd_host_info host = {.batteryPct = -1};
    struct pd_canvas c;
    pd_canvas_init(&c, 320, 240, pixels);

    static struct pd_snapshot s;
    s.valid = true;
    s.hour = -1;
    s.inBattle = true;
    s.battleState = PD_BATTLE_ACTION;
    s.partyCount = 4;
    s.party[0] = (struct pd_mon){.species = 280, .personality = 1, .level = 18, .hp = 41, .maxHp = 52};
    s.party[1] = (struct pd_mon){.species = 263, .personality = 2, .level = 15, .hp = 0, .maxHp = 40}; // fainted
    s.party[2] = (struct pd_mon){.species = 270, .personality = 3, .level = 16, .hp = 9, .maxHp = 44};
    s.party[3] = (struct pd_mon){.species = 304, .personality = 4, .level = 17, .hp = 47, .maxHp = 47};
    snprintf(s.party[0].nickname, sizeof s.party[0].nickname, "PIPSQUEAK");
    snprintf(s.party[1].nickname, sizeof s.party[1].nickname, "BRAMBLE");
    snprintf(s.party[2].nickname, sizeof s.party[2].nickname, "LOTUSKIN");
    snprintf(s.party[3].nickname, sizeof s.party[3].nickname, "ROCKLET");
    struct pd_battle_mon* you = &s.battlers[PD_POS_PLAYER_LEFT];
    you->species = 280;
    you->level = 18;
    you->hp = 41;
    you->maxHp = 52;
    you->moves[0] = 33, you->pp[0] = 35;
    you->moves[1] = 45, you->pp[1] = 0; // out of PP: can't be picked
    you->moves[2] = 93, you->pp[2] = 20;
    you->moves[3] = 104, you->pp[3] = 15;
    struct pd_battle_mon* foe = &s.battlers[PD_POS_OPPONENT_LEFT];
    foe->species = 261, foe->level = 14, foe->hp = 30, foe->maxHp = 38, foe->type1 = 17, foe->type2 = 17;
    ui.tab = PD_TAB_BATTLE;

    // GEN 4, as it was: the big FIGHT button.
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen4-actions");
    assert(hit_id(&ui, HIT_BATTLE_FIGHT) >= 0 && hit_id(&ui, HIT_BATTLE_BAG) >= 0);
    uint32_t gen4Corner = c.px[3 * c.w + c.w / 2];
    tap(&ui, HIT_BATTLE_FIGHT);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen4-moves");
    tap(&ui, HIT_BATTLE_CANCEL);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    tap(&ui, HIT_BATTLE_POKEMON);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen4-party");
    ui.battleChoosingMon = false;

    // GEN 5: the ball's red at the top, FIGHT! on the band's lens in the middle, BAG / POKéMON at the bottom corners
    // with RUN between, INFO and SUGGESTIONS in the top corners.
    st.battleStyle = PD_BATTLE_STYLE_GEN5;
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen5-actions");
    assert(c.px[3 * c.w + c.w / 2] != gen4Corner);
    int fight = hit_id(&ui, HIT_BATTLE_FIGHT), bag = hit_id(&ui, HIT_BATTLE_BAG), run = hit_id(&ui, HIT_BATTLE_RUN),
        mon = hit_id(&ui, HIT_BATTLE_POKEMON), info = hit_id(&ui, HIT_BATTLE_INFO), sugg = hit_id(&ui, HIT_BATTLE_SUGGEST);
    assert(fight >= 0 && bag >= 0 && run >= 0 && mon >= 0 && info >= 0 && sugg >= 0);
    int viewH = BAR_Y(&c) - 2;
    assert(ui.hits[fight].x > 0 && ui.hits[fight].x + ui.hits[fight].w < c.w);
    assert(ui.hits[fight].y > viewH / 4 && ui.hits[fight].y + ui.hits[fight].h < viewH * 3 / 4);
    assert(ui.hits[bag].x == 0 && ui.hits[mon].x + ui.hits[mon].w == c.w);
    assert(ui.hits[run].x > ui.hits[bag].x + ui.hits[bag].w / 2 && ui.hits[run].y > ui.hits[bag].y);
    assert(ui.hits[bag].y + ui.hits[bag].h <= viewH && ui.hits[info].y < 10 && ui.hits[sugg].x > c.w / 2);
    // A red pixel up top, a pale one under the band.
    uint32_t top = c.px[30 * c.w + c.w / 2] & 0xFFFFFF;
    assert(((top >> 16) & 0xFF) > 0x80 && ((top >> 8) & 0xFF) < 0x30);

    // FIGHT! opens the four move plates on the open field; the one without PP can't be picked; the U-turn goes back.
    tap(&ui, HIT_BATTLE_FIGHT);
    assert(ui.battleChoosingMove);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen5-moves");
    assert(hit_id(&ui, HIT_BATTLE_MOVE) >= 0 && hit_id(&ui, HIT_BATTLE_MOVE + 1) < 0);
    assert(hit_id(&ui, HIT_BATTLE_MOVE + 2) >= 0 && hit_id(&ui, HIT_BATTLE_MOVE + 3) >= 0);
    int m0 = hit_id(&ui, HIT_BATTLE_MOVE), m3 = hit_id(&ui, HIT_BATTLE_MOVE + 3);
    assert(ui.hits[m3].x > ui.hits[m0].x && ui.hits[m3].y > ui.hits[m0].y);
    assert(hit_id(&ui, HIT_BATTLE_CANCEL) >= 0 && hit_id(&ui, HIT_BATTLE_FIGHT) < 0);
    tap(&ui, HIT_BATTLE_CANCEL);
    assert(!ui.battleChoosingMove);

    // POKéMON: the dark party screen, six slots, the one out and the fainted one can't be sent in.
    pd_ui_draw(&ui, &c, &g, &s, &host);
    tap(&ui, HIT_BATTLE_POKEMON);
    assert(ui.battleChoosingMon);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen5-party");
    assert(hit_id(&ui, HIT_SLOT) < 0 && hit_id(&ui, HIT_SLOT + 1) < 0);
    assert(hit_id(&ui, HIT_SLOT + 2) >= 0 && hit_id(&ui, HIT_SLOT + 3) >= 0 && hit_id(&ui, HIT_SLOT + 4) < 0);
    tap(&ui, HIT_SLOT + 3);
    assert(pd_binput_busy(&b) || b.queueCount > 0);
    pd_binput_cancel(&b);
    ui.battleChoosingMon = false;

    // A trainer's balls in the red; ONE-TAP MOVES puts the plates on the field with the round plates under them.
    s.isTrainer = true;
    s.foeCount = 3;
    s.foes[0] = (struct pd_mon){.species = 261, .hp = 30, .maxHp = 38};
    s.foes[1] = (struct pd_mon){.species = 263, .hp = 0, .maxHp = 30};
    s.foes[2] = (struct pd_mon){.species = 285, .hp = 20, .maxHp = 30};
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen5-trainer");
    st.oneTapMoves = true;
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen5-onetap");
    assert(hit_id(&ui, HIT_BATTLE_MOVE) >= 0 && hit_id(&ui, HIT_BATTLE_BAG) >= 0 && hit_id(&ui, HIT_BATTLE_FIGHT) < 0);
    st.oneTapMoves = false;

    // The game's own bag: the ball shut in the dark, and the way back.
    s.battleState = PD_BATTLE_BAG_OPEN;
    pd_ui_draw(&ui, &c, &g, &s, &host);
    shot(&c, "gen5-bag");
    assert(hit_id(&ui, HIT_BATTLE_CANCEL) >= 0 && hit_id(&ui, HIT_BATTLE_FIGHT) < 0);
    s.battleState = PD_BATTLE_ACTION;

    // A pick greys the plates while it plays.
    pd_ui_draw(&ui, &c, &g, &s, &host);
    tap(&ui, HIT_BATTLE_FIGHT);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    tap(&ui, HIT_BATTLE_MOVE);
    assert(pd_binput_busy(&b));
    ui.battleChoosingMove = false;
    pd_ui_draw(&ui, &c, &g, &s, &host);
    assert(hit_id(&ui, HIT_BATTLE_FIGHT) < 0 && hit_id(&ui, HIT_BATTLE_BAG) < 0);
    pd_binput_cancel(&b);

    // The row in SETTINGS flips it, with its NEW tag; settings.ini keeps it.
    ui.tab = PD_TAB_SETTINGS;
    host.newWide = 1ull << (PD_NEW_BATTLE_STYLE - PD_NEW_FIRST_WIDE);
    pd_ui_draw(&ui, &c, &g, &s, &host);
    assert(strcmp(pd_new_key(PD_NEW_BATTLE_STYLE), "battlestyle") == 0);
    st.battleStyle = PD_BATTLE_STYLE_GEN4;
    {
        const char* path = "battle_style_test.ini";
        st.battleStyle = PD_BATTLE_STYLE_GEN5;
        assert(pd_settings_save(&st, path));
        struct pd_settings back;
        pd_settings_defaults(&back);
        assert(pd_settings_load(&back, path) && back.battleStyle == PD_BATTLE_STYLE_GEN5);
        remove(path);
    }

    // Game Boy games keep their own text boxes whichever look is picked.
    static uint8_t gb[0x8000];
    memcpy(gb + 0x134, "POKEMON YELLOW", 14);
    struct pd_game y;
    pd_game_detect(&y, gb, sizeof gb);
    if (y.cfg && y.cfg->gb) assert(!ui_battle_gen5_on(&ui, &y));
    assert(ui_battle_gen5_on(&ui, &g));
    puts("battle style ok");
    return 0;
}

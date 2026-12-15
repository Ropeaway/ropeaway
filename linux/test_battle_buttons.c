// SPDX-License-Identifier: GPL-3.0-or-later
// BATTLE BUTTONS (pd_ui_battle_buttons, the app's BattleButtons.kt): FIGHT / POKéMON / RUN over the game while a single
// battle waits for the player's pick, the move and party lists they open, and their taps reaching the battle input.
// PD_BB_SHOTS=<dir> writes the overlay over a stand-in picture as PNGs to look at.
#include "pd_binput.h"
#include "pd_game.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "quick_menu.h"
#include "../3ds/desktop/pd_png.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t pixels[480 * 320], picture[480 * 320];
static uint8_t ram[0x40000];

static bool read_ram(void* ctx, uint32_t addr, void* out, size_t len) {
    (void) ctx;
    (void) addr;
    memset(out, 0, len);
    return true;
}
static bool write_ram(void* ctx, uint32_t addr, const void* data, size_t len) {
    (void) ctx;
    if ((addr & 0xFF000000u) == 0x02000000u && (addr & 0x3FFFF) + len <= sizeof ram) memcpy(ram + (addr & 0x3FFFF), data, len);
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
static void draw(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s) {
    for (int i = 0; i < c->w * c->h; i++) c->px[i] = QUICK_CLEAR;
    pd_ui_battle_buttons(ui, c, g, s, QUICK_CLEAR);
    quick_finish(c);
}
// The overlay over a stand-in game picture (stripes), as the host's blend puts it.
static void shot(const struct pd_canvas* c, const char* name) {
    const char* dir = getenv("PD_BB_SHOTS");
    if (!dir || !*dir) return;
    for (int i = 0; i < c->w * c->h; i++) {
        uint32_t under = ((i / c->w) / 8 + (i % c->w) / 8) & 1 ? 0x7CB868 : 0x98D088, p = c->px[i], a = p >> 24;
        uint32_t out = 0;
        for (int sh = 0; sh <= 16; sh += 8)
            out |= ((((p >> sh) & 0xFF) * a + ((under >> sh) & 0xFF) * (255 - a)) / 255) << sh;
        picture[i] = out | 0xFF000000u;
    }
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    pd_png_write(path, c->w, c->h, picture);
}

int main(void) {
    static uint8_t rom[0x1000000];
    memcpy(rom + 0xAC, "BPEE", 4);
    struct pd_game g;
    pd_game_detect(&g, rom, sizeof rom);
    static struct pd_binput b;
    pd_binput_init(&b, &g, read_ram, write_ram, NULL);
    assert(pd_binput_available(&b));

    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(!st.battleButtonsOff); // on by default, as the app's
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_canvas c;
    pd_canvas_init(&c, 400, 240, pixels);

    static struct pd_snapshot s;
    s.valid = true;
    s.inBattle = true;
    s.battleState = PD_BATTLE_ACTION;
    s.partyCount = 3;
    s.party[0] = (struct pd_mon){.species = 280, .personality = 1, .level = 12, .hp = 30, .maxHp = 34};
    s.party[1] = (struct pd_mon){.species = 263, .personality = 2, .level = 9, .hp = 0, .maxHp = 28}; // fainted
    s.party[2] = (struct pd_mon){.species = 270, .personality = 3, .level = 10, .hp = 25, .maxHp = 30};
    snprintf(s.party[0].nickname, sizeof s.party[0].nickname, "PIPSQUEAK");
    snprintf(s.party[1].nickname, sizeof s.party[1].nickname, "BRAMBLE");
    snprintf(s.party[2].nickname, sizeof s.party[2].nickname, "LOTUSKIN");
    struct pd_battle_mon* you = &s.battlers[PD_POS_PLAYER_LEFT];
    you->species = 280;
    you->level = 12;
    you->hp = 30;
    you->maxHp = 34;
    you->moves[0] = 33;
    you->moves[1] = 45;
    you->pp[0] = 35;
    you->pp[1] = 0; // out of PP: can't be picked
    s.battlers[PD_POS_OPPONENT_LEFT].species = 261;
    s.battlers[PD_POS_OPPONENT_LEFT].level = 4;

    // No battle input: nothing shows, and nothing is drawn.
    assert(!pd_ui_battle_buttons_show(&ui, &s));
    draw(&ui, &c, &g, &s);
    assert(ui.hitCount == 0 && c.px[0] == 0 && c.px[c.w * c.h - 1] == 0);
    ui.battleInput = &b;
    assert(pd_ui_battle_buttons_show(&ui, &s));

    // The three buttons at the top right; the rest of the canvas shows the game.
    draw(&ui, &c, &g, &s);
    shot(&c, "buttons");
    int fight = hit_id(&ui, HIT_BATTLE_FIGHT), mon = hit_id(&ui, HIT_BATTLE_POKEMON), run = hit_id(&ui, HIT_BATTLE_RUN);
    assert(fight >= 0 && mon >= 0 && run >= 0 && ui.hitCount == 3);
    assert(ui.hits[fight].x + ui.hits[fight].w <= c.w && ui.hits[fight].x > c.w / 2 && ui.hits[fight].y < 10);
    assert(ui.hits[mon].y > ui.hits[fight].y && ui.hits[run].y > ui.hits[mon].y);
    assert(c.px[(c.h / 2) * c.w + c.w / 4] == 0 && c.px[(c.h - 1) * c.w] == 0);
    assert(c.px[(ui.hits[fight].y + 8) * c.w + ui.hits[fight].x + ui.hits[fight].w / 2] >> 24 == 0xFF);

    // FIGHT opens the moves down the right side: the one without PP can't be picked; CANCEL goes back.
    tap(&ui, HIT_BATTLE_FIGHT);
    assert(ui.battleChoosingMove && !pd_binput_busy(&b));
    draw(&ui, &c, &g, &s);
    shot(&c, "moves");
    assert(hit_id(&ui, HIT_BATTLE_MOVE) >= 0 && hit_id(&ui, HIT_BATTLE_MOVE + 1) < 0 && hit_id(&ui, HIT_BATTLE_MOVE + 2) < 0);
    assert(hit_id(&ui, HIT_BATTLE_CANCEL) >= 0 && hit_id(&ui, HIT_BATTLE_FIGHT) < 0);

    // A short window (the game's picture beside panels): all four moves and CANCEL stay on the canvas, none cut off.
    {
        static const int heights[] = {120, 136, 150, 170};
        for (size_t k = 0; k < sizeof heights / sizeof *heights; k++) {
            struct pd_canvas sc;
            pd_canvas_init(&sc, 400, heights[k], pixels);
            for (int i = 2; i < PD_NUM_MOVES; i++) you->moves[i] = 85 + i, you->pp[i] = 10;
            draw(&ui, &sc, &g, &s);
            char name[32];
            snprintf(name, sizeof name, "moves-%d", heights[k]);
            shot(&sc, name);
            int ids[] = {HIT_BATTLE_MOVE, HIT_BATTLE_MOVE + 2, HIT_BATTLE_MOVE + 3, HIT_BATTLE_CANCEL};
            for (int i = 0; i < 4; i++) {
                int h = hit_id(&ui, ids[i]);
                assert(h >= 0 && ui.hits[h].y >= 0 && ui.hits[h].y + ui.hits[h].h <= sc.h && ui.hits[h].h >= 16);
            }
            you->moves[2] = you->moves[3] = 0;
        }
        draw(&ui, &c, &g, &s);
    }
    tap(&ui, HIT_BATTLE_CANCEL);
    assert(!ui.battleChoosingMove);
    draw(&ui, &c, &g, &s);
    assert(hit_id(&ui, HIT_BATTLE_FIGHT) >= 0);

    // POKéMON opens the party: the one out and the fainted one can't be sent in.
    tap(&ui, HIT_BATTLE_POKEMON);
    assert(ui.battleChoosingMon);
    draw(&ui, &c, &g, &s);
    shot(&c, "party");
    assert(hit_id(&ui, HIT_SLOT + 1) < 0 && hit_id(&ui, HIT_SLOT + 2) >= 0);
    // A greyed row is part see-through over the game, never the host's clear colour mixed in.
    int k = hit_id(&ui, HIT_SLOT + 2);
    int greyY = ui.hits[k].y - 34 + 15, greyX = ui.hits[k].x + ui.hits[k].w / 2;
    uint32_t grey = c.px[greyY * c.w + greyX];
    assert(grey >> 24 > 0 && grey >> 24 < 0xFF);
    tap(&ui, HIT_SLOT + 2);
    assert(pd_binput_busy(&b) || b.queueCount > 0);
    pd_binput_cancel(&b);
    ui.battleChoosingMon = false;

    // A pick: FIGHT's first move queues the battle input's presses, and the buttons grey while it plays.
    draw(&ui, &c, &g, &s);
    tap(&ui, HIT_BATTLE_FIGHT);
    draw(&ui, &c, &g, &s);
    tap(&ui, HIT_BATTLE_MOVE);
    assert(pd_binput_busy(&b));
    ui.battleChoosingMove = false;
    draw(&ui, &c, &g, &s);
    shot(&c, "busy");
    assert(hit_id(&ui, HIT_BATTLE_FIGHT) < 0 && hit_id(&ui, HIT_BATTLE_RUN) < 0);
    pd_binput_cancel(&b);

    // A trainer can't be run from.
    s.isTrainer = true;
    draw(&ui, &c, &g, &s);
    shot(&c, "trainer");
    assert(hit_id(&ui, HIT_BATTLE_FIGHT) >= 0 && hit_id(&ui, HIT_BATTLE_RUN) < 0);
    s.isTrainer = false;

    // Only a single battle, only at the player's pick.
    s.isDouble = true;
    assert(!pd_ui_battle_buttons_show(&ui, &s));
    s.isDouble = false;
    s.battleState = PD_BATTLE_MOVE;
    assert(!pd_ui_battle_buttons_show(&ui, &s));
    s.battleState = PD_BATTLE_ACTION;
    s.inBattle = false;
    assert(!pd_ui_battle_buttons_show(&ui, &s));
    s.inBattle = true;

    // The smallest canvas the host gives them (a 240 by 160 game at 1x) still fits them.
    pd_canvas_init(&c, 240, 160, pixels);
    draw(&ui, &c, &g, &s);
    shot(&c, "small");
    run = hit_id(&ui, HIT_BATTLE_RUN);
    assert(run >= 0 && ui.hits[run].y + ui.hits[run].h <= c.h);
    tap(&ui, HIT_BATTLE_FIGHT);
    draw(&ui, &c, &g, &s);
    for (int i = 0; i < ui.hitCount; i++) assert(ui.hits[i].y + ui.hits[i].h <= c.h && ui.hits[i].x >= 0);

    // The setting: saved as "nobattlebuttons".
    st.battleButtonsOff = true;
    const char* path = "battle_buttons_test.ini";
    assert(pd_settings_save(&st, path));
    static char text[16384];
    FILE* f = fopen(path, "rb");
    assert(f);
    text[fread(text, 1, sizeof text - 1, f)] = 0;
    fclose(f);
    assert(strstr(text, "nobattlebuttons"));
    struct pd_settings back;
    pd_settings_defaults(&back);
    assert(pd_settings_load(&back, path));
    remove(path);
    assert(back.battleButtonsOff);
    puts("battle buttons ok");
    return 0;
}

// SPDX-License-Identifier: GPL-3.0-or-later
// The battle POKéMON switch on English Ruby / Sapphire (pd_binput, the app's BattleInputController.SpriteCursor): their
// party menu has no gPartyMenu, so the cursor is read from the sprite the menu task names. A simulated game: the battle
// waits in WaitForMonSelection, the menu task runs HandleBattlePartyMenu, and each DOWN / UP moves the sprite's slot.
#include "pd_binput.h"
#include "pd_game.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t ewram[0x40000], iwram[0x8000];

static uint8_t* at(uint32_t addr, size_t len) {
    if ((addr & 0xFF000000u) == 0x02000000u && (addr & 0xFFFFFF) + len <= sizeof ewram) return ewram + (addr & 0xFFFFFF);
    if ((addr & 0xFF000000u) == 0x03000000u && (addr & 0xFFFFFF) + len <= sizeof iwram) return iwram + (addr & 0xFFFFFF);
    return NULL;
}
static bool read_ram(void* ctx, uint32_t addr, void* out, size_t len) {
    (void) ctx;
    uint8_t* p = at(addr, len);
    if (p) memcpy(out, p, len);
    else memset(out, 0, len);
    return true;
}
static bool write_ram(void* ctx, uint32_t addr, const void* data, size_t len) {
    (void) ctx;
    (void) addr;
    (void) data;
    (void) len;
    assert(!"the switch never writes the game's memory");
    return false;
}
static void put(uint32_t addr, uint32_t v, size_t n) {
    uint8_t* p = at(addr, n);
    assert(p);
    for (size_t i = 0; i < n; i++) p[i] = (uint8_t) (v >> (8 * i));
}

#define TASK_ID 0x0201B260u  // ePartyMenu2.menuHandlerTaskId (gSharedMem + 0x1B260)
#define TASKS 0x03004B20u    // gTasks
#define SPRITES 0x02020004u  // gSprites
#define PARTY 0x03004360u    // gPlayerParty
#define TASK 3
#define SPRITE 9

static int slot;

// The game: the party menu task (its function, active, data[3] = sprite << 8) and the sprite's data[0] = the slot.
static void menu(const struct pd_config* cfg, uint32_t func, int sprite) {
    put(TASK_ID, TASK, 1);
    put(TASKS + TASK * 0x28, func | 1, 4);
    put(TASKS + TASK * 0x28 + 4, 1, 1);
    put(TASKS + TASK * 0x28 + 8 + 3 * 2, (uint32_t) sprite << 8 | 0x12, 2);
    put(cfg->battlerControllerFuncs, cfg->waitForMonSelection | 1, 4);
}

static int step(int s, int key) {
    static const int ring[] = {0, 1, 2, 3, 4, 5, 7};
    int i = 0;
    while (ring[i] != s) i++;
    if (key == PD_KEY_DOWN) return ring[(i + 1) % 7];
    if (key == PD_KEY_UP) return ring[(i + 6) % 7];
    return s;
}

// Runs the switch to `personality`; returns the keys pressed, in order, as letters (D, U, A, ...).
static void run(struct pd_binput* b, int frames, char* keys, size_t size) {
    uint32_t last = 0;
    size_t n = 0;
    int a = 0;
    keys[0] = 0;
    for (int f = 0; f < frames; f++) {
        put(SPRITES + SPRITE * 0x44 + 0x2E, (uint32_t) (uint16_t) slot, 2);
        bool excl;
        uint32_t now = pd_binput_tick(b, &excl), fresh = now & ~last;
        last = now;
        for (int k = 0; k < 10; k++) {
            if (!(fresh & 1u << k)) continue;
            char c = (1 << k) == PD_KEY_A ? 'A' : (1 << k) == PD_KEY_DOWN ? 'D' : (1 << k) == PD_KEY_UP ? 'U' : '?';
            if (n + 1 < size) keys[n++] = c, keys[n] = 0;
            slot = step(slot, 1 << k);
            if (c == 'A' && ++a == 2) put(b->cfg->battlerControllerFuncs, 0, 4); // SHIFT taken: the battle goes on
        }
    }
}

static void game(struct pd_game* g, const char* code, int revision) {
    static uint8_t rom[0x1000000];
    memset(rom, 0, 0x100);
    memcpy(rom + 0xAC, code, 4);
    rom[0xBC] = (uint8_t) revision;
    pd_game_detect(g, rom, sizeof rom);
    assert(g->cfg);
    memset(ewram, 0, sizeof ewram);
    memset(iwram, 0, sizeof iwram);
    const struct pd_config* cfg = g->cfg;
    assert(cfg->playerParty == PARTY && cfg->partyMenuTaskId == TASK_ID && cfg->tasks == TASKS && cfg->sprites == SPRITES);
    assert(!cfg->partyMenu);
    put(cfg->gMain + (cfg->inBattleOff ? cfg->inBattleOff : 0x439), 2, 1);
    for (int i = 0; i < 6; i++) put(PARTY + (uint32_t) (i * cfg->monStride), 0x1000u + (uint32_t) i, 4);
    slot = 0;
}

int main(void) {
    static const struct { const char* code; int rev; uint32_t func; } GAMES[] = {
        {"AXVE", 0, 0x08095118}, {"AXVE", 1, 0x08095138}, {"AXVE", 2, 0x08095138},
        {"AXPE", 0, 0x08095118}, {"AXPE", 1, 0x08095138}, {"AXPE", 2, 0x08095138},
    };
    char keys[64];
    for (size_t i = 0; i < sizeof GAMES / sizeof GAMES[0]; i++) {
        struct pd_game g;
        game(&g, GAMES[i].code, GAMES[i].rev);
        assert(g.cfg->partyMenuFunc == GAMES[i].func);
        static struct pd_binput b;
        pd_binput_init(&b, &g, read_ram, write_ram, NULL);
        assert(pd_binput_can_switch(&b));

        // Slot 3 from slot 0: DOWN three times, A on it, A on SHIFT.
        menu(g.cfg, GAMES[i].func, SPRITE);
        pd_binput_switch(&b, 0x1003);
        run(&b, 400, keys, sizeof keys);
        assert(!strcmp(keys, "DDDAA") && slot == 3);

        // The last slot: the shorter way, up through CANCEL (7).
        slot = 0;
        menu(g.cfg, GAMES[i].func, SPRITE);
        pd_binput_switch(&b, 0x1005);
        run(&b, 400, keys, sizeof keys);
        assert(!strcmp(keys, "UUAA") && slot == 5);

        // The menu still setting up (no cursor sprite yet): nothing is pressed until it's there.
        slot = 0;
        menu(g.cfg, GAMES[i].func, 0);
        pd_binput_switch(&b, 0x1002);
        run(&b, 60, keys, sizeof keys);
        assert(!keys[0]);
        put(TASKS + TASK * 0x28 + 8 + 3 * 2, SPRITE << 8, 2);
        run(&b, 300, keys, sizeof keys);
        assert(!strcmp(keys, "DDAA") && slot == 2);

        // Another revision's HandleBattlePartyMenu (or none): never trusted, nothing pressed, the switch gives up.
        slot = 0;
        menu(g.cfg, GAMES[i].func ^ (0x08095118 ^ 0x08095138), SPRITE);
        pd_binput_switch(&b, 0x1002);
        run(&b, 400, keys, sizeof keys);
        assert(!keys[0] && !pd_binput_busy(&b));
    }

    // Emerald keeps its gPartyMenu: no sprite cursor there.
    struct pd_game e;
    static uint8_t rom[0x1000000];
    memcpy(rom + 0xAC, "BPEE", 4);
    pd_game_detect(&e, rom, sizeof rom);
    assert(e.cfg && e.cfg->partyMenu && !e.cfg->partyMenuFunc);
    puts("rs switch: ok");
    return 0;
}

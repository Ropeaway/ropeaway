// SPDX-License-Identifier: GPL-3.0-or-later
// CHEATS (3ds/core/pd_cheats.c): cheat files in and out, codes checked by mGBA's own parser, Action Replay DS words,
// a cheat database read for one game, and BUILT IN over a made-up memory. The app's CheatsTest / UsrCheatTest /
// BuiltInCheatsTest cases, in C.
#include "pd_cheats.h"
#include "pd_game.h"
#include "pd_new.h"
#include "pd_settings.h"
#include "pd_ui_internal.h"
#include "../app/src/main/cpp/pk_cheats.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void test_mgba_file(void) {
    struct pd_cheats c;
    pd_cheats_init(&c, false);
    const char* text = "!GSAv1\n# MONEY\n82025838 FFFF\n!disabled\n# RARE CANDY\r\n0202bbb8 0044 0202bbba 0063\n"
                       "!reset\n# VBA\n02025838:FF\n";
    assert(pd_cheats_parse(&c, text, "X") == 3);
    assert(!strcmp(c.list[0].name, "MONEY") && !strcmp(c.list[0].directive, "GSAv1") && c.list[0].enabled);
    assert(!strcmp(c.list[1].name, "RARE CANDY") && !c.list[1].enabled);
    // An 8-digit part takes the 4-digit one after it, upper-cased.
    assert(!strcmp(c.list[1].lines, "0202BBB8 0044\n0202BBBA 0063"));
    assert(!strcmp(c.list[2].directive, "") && !strcmp(c.list[2].lines, "02025838:FF"));
    // Written back and read again: the same list.
    char* out = pd_cheats_write(&c, false);
    struct pd_cheats again;
    pd_cheats_init(&again, false);
    assert(pd_cheats_parse(&again, out, "X") == 3);
    for (int i = 0; i < 3; i++) {
        assert(!strcmp(again.list[i].name, c.list[i].name));
        assert(!strcmp(again.list[i].lines, c.list[i].lines));
        assert(!strcmp(again.list[i].directive, c.list[i].directive));
        assert(again.list[i].enabled == c.list[i].enabled);
    }
    free(out);
    // What the core gets: the enabled ones only.
    out = pd_cheats_write(&c, true);
    assert(strstr(out, "MONEY") && !strstr(out, "RARE CANDY") && strstr(out, "VBA"));
    free(out);
    pd_cheats_free(&again);
    pd_cheats_free(&c);
}

static void test_libretro_file(void) {
    struct pd_cheats c;
    pd_cheats_init(&c, false);
    const char* text = "cheats = 2\n\ncheat0_desc = \"Max money\"\ncheat0_code = \"82025838+FFFF\"\ncheat0_enable = true\n"
                       "cheat1_code = \"0202BBB80044\"\ncheat1_enable = false\n";
    assert(pd_cheats_parse(&c, text, "X") == 2);
    assert(!strcmp(c.list[0].name, "Max money") && !strcmp(c.list[0].lines, "82025838 FFFF") && c.list[0].enabled);
    assert(!strcmp(c.list[1].name, "CHEAT 2") && !strcmp(c.list[1].lines, "0202BBB8 0044") && !c.list[1].enabled);
    pd_cheats_free(&c);
}

static void test_bare_codes(void) {
    struct pd_cheats c;
    pd_cheats_init(&c, false);
    assert(pd_cheats_parse(&c, "82025838 FFFF\n", "MY CODE") == 1);
    assert(!strcmp(c.list[0].name, "MY CODE") && c.list[0].enabled);
    pd_cheats_free(&c);
    char* n = pd_cheats_normalize("  82025838ffff  \n 0202bbb8 0044 0202bbba 0063 ");
    assert(!strcmp(n, "82025838 FFFF\n0202BBB8 0044\n0202BBBA 0063"));
    free(n);
}

static void test_add_and_import_checked(void) {
    struct pd_cheats c;
    pd_cheats_init(&c, false);
    char bad[64];
    // A CodeBreaker code mGBA reads; a typed code starts on.
    assert(pd_cheats_add(&c, "MONEY", "82025838 FFFF", PD_CHEAT_AUTO, pk_cheats_check, bad, sizeof bad));
    assert(c.count == 1 && c.list[0].enabled);
    // A line that's no code: not added, the line named.
    assert(!pd_cheats_add(&c, "BROKEN", "HELLO THERE", PD_CHEAT_AUTO, pk_cheats_check, bad, sizeof bad));
    assert(c.count == 1 && !strcmp(bad, "HELLO THERE"));
    // A file: the good cheat comes in OFF, the bad one is counted, the one already there is a duplicate.
    const char* file = "# MONEY\n82025838 FFFF\n# GOOD\n32025838 0001\n# BAD\nNOT A CODE\n";
    struct pd_cheat_import r = pd_cheats_import(&c, (const uint8_t*) file, strlen(file), "FILE", pk_cheats_check);
    assert(r.added == 1 && r.badCheats == 1 && r.badLines == 1 && r.duplicates == 1);
    assert(c.count == 2 && !strcmp(c.list[1].name, "GOOD") && !c.list[1].enabled);
    pd_cheats_free(&c);
}

static void test_ds(void) {
    struct pd_cheats c;
    pd_cheats_init(&c, true);
    char bad[64];
    assert(pd_cheats_add(&c, "WALK", "94000130 FCFF0000\n12345678 9abcdef0", 0, NULL, bad, sizeof bad));
    assert(!pd_cheats_add(&c, "SHORT", "94000130 FCFF", 0, NULL, bad, sizeof bad) && !strcmp(bad, "94000130 FCFF"));
    assert(pd_cheats_add(&c, "OFF", "02000000 00000001", 0, NULL, bad, sizeof bad));
    c.list[1].enabled = false;
    uint32_t* words;
    int* lengths;
    assert(pd_cheats_ds_words(&c, &words, &lengths) == 1);
    assert(lengths[0] == 4 && words[0] == 0x94000130u && words[1] == 0xFCFF0000u && words[3] == 0x9ABCDEF0u);
    free(words);
    free(lengths);
    pd_cheats_free(&c);
}

static void put32(uint8_t* b, size_t at, uint32_t v) {
    b[at] = (uint8_t) v;
    b[at + 1] = (uint8_t) (v >> 8);
    b[at + 2] = (uint8_t) (v >> 16);
    b[at + 3] = (uint8_t) (v >> 24);
}

// A made-up cheat database with two games: ours (a folder of one cheat, then a cheat outside it) and another.
static void test_usrcheat(void) {
    uint8_t db[0x400] = {0};
    memcpy(db, "R4 CheatCode", 12);
    memcpy(db + 0x100, "AAAA", 4);
    put32(db, 0x108, 0x300);
    memcpy(db + 0x110, "IPKE", 4);
    put32(db, 0x118, 0x200);
    size_t at = 0x200;
    memcpy(db + at, "GAME", 5); // title, NUL, padded to 8
    at = 0x208;
    put32(db, at, 3); // folder + its cheat + one more
    at += 4 * 9;
    put32(db, at, 0x10000000u | 1); // a folder holding one cheat
    memcpy(db + at + 4, "Money", 6);
    db[at + 10] = 0; // empty note
    at = (at + 11 + 3) & ~(size_t) 3;
    size_t cheat = at;
    memcpy(db + at + 4, "Max", 4); // name "Max", empty note
    size_t data = (at + 4 + 4 + 1 + 3) & ~(size_t) 3;
    put32(db, data, 2);
    put32(db, data + 4, 0x94000130);
    put32(db, data + 8, 0xFCFF0000);
    put32(db, cheat, (uint32_t) ((data + 12 - cheat) / 4 - 1));
    at = data + 12;
    cheat = at;
    memcpy(db + at + 4, "Walk", 5);
    data = (at + 4 + 5 + 1 + 3) & ~(size_t) 3;
    put32(db, data, 2);
    put32(db, data + 4, 0x02000000);
    put32(db, data + 8, 0x00000001);
    put32(db, cheat, (uint32_t) ((data + 12 - cheat) / 4 - 1));
    struct pd_cheats c;
    pd_cheats_init(&c, true);
    assert(pd_usrcheat_looks_like(db, sizeof db));
    assert(pd_usrcheat_cheats_for(&c, db, sizeof db, "IPKE") == 2);
    assert(!strcmp(c.list[0].name, "Money: Max") && !strcmp(c.list[0].lines, "94000130 FCFF0000") && !c.list[0].enabled);
    assert(!strcmp(c.list[1].name, "Walk") && !strcmp(c.list[1].lines, "02000000 00000001"));
    pd_cheats_clear(&c);
    // Through IMPORT FILE: a DS game with its code takes only its own.
    memcpy(c.dsCode, "IPKE", 5);
    struct pd_cheat_import r = pd_cheats_import(&c, db, sizeof db, "usrcheat", NULL);
    assert(r.database && r.added == 2);
    pd_cheats_free(&c);
}

static void test_store(void) {
    // In the test's own folder (the build tree).
    char path[1024];
    pd_cheats_path(path, sizeof path, ".", 0x1234ABCDu);
    assert(strstr(path, "1234ABCD.cheats"));
    struct pd_cheats c;
    pd_cheats_init(&c, false);
    assert(!pd_cheats_load(&c, path) && c.count == 0);
    assert(pd_cheats_push(&c, "MONEY", "82025838 FFFF", "", true));
    c.builtIn = PD_BUILTIN_PP | PD_BUILTIN_MONEY;
    assert(pd_cheats_save(&c));
    struct pd_cheats back;
    pd_cheats_init(&back, false);
    assert(pd_cheats_load(&back, path) && back.count == 1 && back.builtIn == (PD_BUILTIN_PP | PD_BUILTIN_MONEY));
    // REMOVE ALL: the codes and their file go, the BUILT IN picks stay.
    assert(pd_cheats_push(&back, "Another", "82025840 0044", "", false));
    assert(pd_cheats_remove_all(&back) == 2 && back.count == 0 && back.builtIn == (PD_BUILTIN_PP | PD_BUILTIN_MONEY));
    struct pd_cheats after;
    pd_cheats_init(&after, false);
    assert(!pd_cheats_load(&after, path) && after.count == 0 && after.builtIn == (PD_BUILTIN_PP | PD_BUILTIN_MONEY));
    pd_cheats_free(&after);
    assert(pd_cheats_remove_all(&back) == 0); // none left: nothing to do, and no failure
    // A file that can't be changed: every code is still there.
    struct pd_cheats stuck;
    pd_cheats_init(&stuck, false);
    pd_cheats_push(&stuck, "Kept", "82025840 0044", "", true);
    assert(pd_cheats_remove_all(&stuck) == -1 && stuck.count == 1);
    pd_cheats_free(&stuck);
    // None left: the files go.
    back.builtIn = 0;
    assert(pd_cheats_save(&back));
    assert(access(path, F_OK) != 0);
    pd_cheats_free(&back);
    pd_cheats_free(&c);
}

// A made-up GBA memory for BUILT IN: EWRAM only.
static uint8_t ram[0x40000];
static bool mem_read(void* ctx, uint32_t a, void* out, size_t n) {
    (void) ctx;
    if (a < 0x02000000 || a + n > 0x02000000 + sizeof ram) return false;
    memcpy(out, ram + (a - 0x02000000), n);
    return true;
}
static bool mem_write(void* ctx, uint32_t a, const void* in, size_t n) {
    (void) ctx;
    if (a < 0x02000000 || a + n > 0x02000000 + sizeof ram) return false;
    memcpy(ram + (a - 0x02000000), in, n);
    return true;
}

static void test_builtin(void) {
    struct pd_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.battleMons = 0x02024000;
    cfg.saveBlock1Ptr = 0x02030000;
    cfg.saveBlock2Ptr = 0x02030004;
    cfg.encryptionKeyOff = 0xF20;
    cfg.moneyOff = 0x290;
    cfg.maxMoney = 999999;
    assert(pd_builtin_supported(&cfg) == (PD_BUILTIN_HP | PD_BUILTIN_PP | PD_BUILTIN_MONEY));
    const struct pd_battle_layout* l = &pd_battle_layout_vanilla;
    uint8_t* mon = ram + (cfg.battleMons - 0x02000000);
    mon[l->species] = 25;
    mon[l->hp] = 10;
    mon[l->maxHp] = 40;
    memset(mon + l->pp, 20, 4);
    // The save blocks and the key.
    uint32_t sb1 = 0x02031000, sb2 = 0x02032000, key = 0x5A5A1234;
    memcpy(ram + 0x30000, &sb1, 4);
    memcpy(ram + 0x30004, &sb2, 4);
    memcpy(ram + (sb2 - 0x02000000) + 0xF20, &key, 4);
    struct pd_builtin_session s;
    memset(&s, 0, sizeof s);
    unsigned on = PD_BUILTIN_HP | PD_BUILTIN_PP | PD_BUILTIN_MONEY;
    // First frame of the battle: HP full, PP noted as it came out, money at the most (XORed with the key).
    assert(pd_builtin_step(&s, &cfg, on, true, mem_read, mem_write, NULL) == 2);
    assert(mon[l->hp] == 40);
    uint32_t money;
    memcpy(&money, ram + (sb1 - 0x02000000) + 0x290, 4);
    assert((money ^ key) == 999999);
    // A move used: its PP back.
    mon[l->pp + 1] = 19;
    assert(pd_builtin_step(&s, &cfg, on, true, mem_read, mem_write, NULL) == 1 && mon[l->pp + 1] == 20);
    // Another Pokémon out (another species): its own PP kept from now on.
    mon[l->species] = 26;
    memset(mon + l->pp, 5, 4);
    assert(pd_builtin_step(&s, &cfg, PD_BUILTIN_PP, true, mem_read, mem_write, NULL) == 0 && mon[l->pp] == 5);
    // Out of battle: nothing touched.
    mon[l->hp] = 1;
    assert(pd_builtin_step(&s, &cfg, PD_BUILTIN_HP, false, mem_read, mem_write, NULL) == 0 && mon[l->hp] == 1);
}

// NEW tags: dated on the first launch, gone a week later, the date kept across launches.
static uint32_t pixels[480 * 360];
static bool has(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return true;
    return false;
}
static void tap(struct pd_ui* ui, int id) {
    for (int i = ui->hitCount - 1; i >= 0; i--)
        if (ui->hits[i].id == id) {
            struct pd_hit h = ui->hits[i];
            pd_ui_touch(ui, h.x + 1, h.y + 1, true);
            pd_ui_touch(ui, h.x + 1, h.y + 1, false);
            return;
        }
    assert(!"no such hit");
}

// SETTINGS > CHEATS > REMOVE > REMOVE ALL: only while removing, asked first, CANCEL keeps every code.
static void test_remove_all_page(void) {
    uint8_t h[0xC0] = {0};
    memcpy(h + 0xAC, "BPEE", 4);
    struct pd_game g;
    pd_game_detect(&g, h, 0x1000000);
    struct pd_cheats c;
    pd_cheats_init(&c, false);
    pd_cheats_push(&c, "Walk Through Walls", "82025838 FFFF", "", true);
    pd_cheats_push(&c, "Max Items", "82025840 0044", "", false);
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_snapshot snap = {0};
    struct pd_host_info host = {.hasCheats = true, .fullSettings = true, .androidMenus = true, .batteryPct = -1, .newWide = ~0ull};
    struct pd_canvas cv;
    pd_canvas_init(&cv, 480, 360, pixels);
    ui.cheats = &c;
    ui.tab = PD_TAB_SETTINGS;
    ui.settingsPage = PAGE_CHEATS;
    const int remove = HIT_SETTING + SETTING_CHEAT_REMOVE, all = HIT_SETTING + SETTING_CHEAT_REMOVE_ALL;
    pd_ui_draw(&ui, &cv, &g, &snap, &host);
    assert(has(&ui, remove) && !has(&ui, all));
    tap(&ui, remove);
    pd_ui_draw(&ui, &cv, &g, &snap, &host);
    tap(&ui, all);
    assert(ui.overlay == PD_OVERLAY_CHEATS_CLEAR && pd_ui_take_action(&ui) == PD_ACTION_NONE);
    pd_ui_draw(&ui, &cv, &g, &snap, &host);
    assert(ui.startId == HIT_NO); // CANCEL picked first
    tap(&ui, HIT_NO);
    assert(ui.overlay == PD_OVERLAY_NONE && ui.cheatRemoving && c.count == 2 && pd_ui_take_action(&ui) == PD_ACTION_NONE);
    pd_ui_draw(&ui, &cv, &g, &snap, &host);
    tap(&ui, all);
    pd_ui_draw(&ui, &cv, &g, &snap, &host);
    tap(&ui, HIT_YES);
    assert(ui.overlay == PD_OVERLAY_NONE && !ui.cheatRemoving && pd_ui_take_action(&ui) == PD_ACTION_CHEATS_CLEAR);
    // The host empties the list: nothing left to remove.
    pd_cheats_clear(&c);
    pd_ui_draw(&ui, &cv, &g, &snap, &host);
    assert(!has(&ui, remove) && !has(&ui, all));
    pd_cheats_free(&c);
}

static void test_new_tags(void) {
    const char* path = "test_cheats_new.ini";
    remove(path);
    const long long day = 24 * 60 * 60, t0 = 1800000000;
    assert(pd_new_tags(path, t0) & (1u << PD_NEW_CHEATS));
    assert(pd_new_tags(path, t0 + 6 * day) & (1u << PD_NEW_CHEATS));
    assert(!(pd_new_tags(path, t0 + 7 * day) & (1u << PD_NEW_CHEATS)));
    FILE* f = fopen(path, "r");
    char line[64] = "";
    assert(f && fgets(line, sizeof line, f));
    fclose(f);
    assert(!strcmp(line, "cheats=1800000000\n"));
    remove(path);
    long long since[PD_NEW_COUNT] = {0};
    assert(pd_new_tags_at(since, t0) == ~0ull); // every tag pd_new_tags' 64 bits carry (more come by pd_new_on)
    // A tag past the 64: dated and read the same way, one at a time.
    assert(PD_NEW_COUNT > PD_NEW_FIRST_WIDE && pd_new_on(path, PD_NEW_COUNT - 1, t0));
    assert(pd_new_on(path, PD_NEW_COUNT - 1, t0 + 6 * day) && !pd_new_on(path, PD_NEW_COUNT - 1, t0 + 7 * day));
    assert(!pd_new_on(path, PD_NEW_COUNT, t0) && !pd_new_on(path, -1, t0));
    remove(path);
}

int main(void) {
    test_mgba_file();
    test_libretro_file();
    test_bare_codes();
    test_add_and_import_checked();
    test_ds();
    test_usrcheat();
    test_store();
    test_remove_all_page();
    test_builtin();
    test_new_tags();
    puts("cheats ok");
    return 0;
}

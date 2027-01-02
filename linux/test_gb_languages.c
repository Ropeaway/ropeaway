// The Game Boy carts added from PokeDaisy 1.7.0's list (pd_gb.c): the European Reds' RAM 5 bytes past English Red's,
// Japanese Green's 6-byte names in its translation's letters, Brown's species order, and the French / Italian /
// Spanish Gold, Silver and Crystal names (pd_gb_gen.c). A made-up WRAM, no cart.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <mgba/core/core.h>
#include <mgba/internal/gb/gb.h>

#include "gb_field.h"
#include "pd_gb.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "pd_tables.h"

static uint8_t wram[0x10000];

static bool rd(void* ctx, uint32_t a, void* out, size_t n) {
    (void) ctx;
    if (a + n > sizeof wram) return false;
    memcpy(out, wram + a, n);
    return true;
}

// One Gen 1 party mon: an internal species, its level and HP, at partyMons; its nickname after the OT names.
static void gen1_party(uint32_t partyCount, uint32_t partyMons, int nameLen, int internal, int level, const uint8_t* nick, int nickLen) {
    memset(wram, 0, sizeof wram);
    wram[partyCount] = 1;
    wram[partyCount + 1] = (uint8_t) internal;
    wram[partyCount + 2] = 0xFF;
    uint8_t* m = wram + partyMons;
    m[0] = (uint8_t) internal;
    m[2] = 20;  // HP 20
    m[33] = (uint8_t) level;
    m[35] = 25; // max HP 25
    uint8_t* nicks = wram + partyMons + 6 * 44 + 6 * nameLen;
    memset(nicks, 0x50, (size_t) nameLen);
    memcpy(nicks, nick, (size_t) nickLen);
}

static void read_with(const struct pd_gb_config* gb, struct pd_snapshot* s) {
    struct pd_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.gb = gb;
    memset(s, 0, sizeof *s);
    pd_gb_snapshot_read(s, &cfg, rd, NULL);
}

static enum mPlatform gb_platform(const struct mCore* core) {
    (void) core;
    return mPLATFORM_GB;
}

static uint32_t gb_read(struct mCore* core, uint32_t addr) {
    (void) core;
    return wram[addr];
}

static void gb_write(struct mCore* core, uint32_t addr, uint8_t value) {
    (void) core;
    wram[addr] = value;
}

static uint8_t cart[0x100145 + 64];
static void hex_at(size_t off, const char* hex) {
    for (size_t i = 0; hex[2 * i]; i++) {
        unsigned v = 0;
        sscanf(hex + 2 * i, "%2x", &v);
        cart[off + i] = (uint8_t) v;
    }
}

// HEAL on English Yellow: the party's records in WRAM, PP Ups kept, and the fainted starter's follower called back.
static void yellow_heal(void) {
    hex_at(0x245, "cd641ecd2a34cd6f1ecde10ffac4cfa7c2c303cd");
    hex_at(0x3E84, "f0b8f578e0b8ea0020cd983e");
    hex_at(0x3F3A, "e08c21673fcd543f2111cfcb");
    hex_at(0x626EE, "fa09c1fe04c0cd293c3e01ea0ccf3e21c33a3ff9");
    hex_at(0x710B4, "7eea19d72131d7cbde23cbfe");
    hex_at(0x710FB, "213dcd36ff23fa0ad75ffa0bd75701");
    hex_at(0xCB62, "21954bfa5dd34f060009092a666f2aea86d8");
    hex_at(0x1510, "e5212fd4cbfe21f2c136ffe1c9");
    struct GB gb = {0};
    struct mCore core = { .board = &gb, .platform = gb_platform, .busRead8 = gb_read, .busWrite8 = gb_write };
    const struct gb_field* f = gb_field_find(cart, sizeof cart, NULL);
    assert(f && !strcmp(gb_field_name(f), "Yellow"));
    memset(wram, 0, sizeof wram);
    assert(!gb_field_heals(f, cart, sizeof cart) && gb_field_heal(&core, f, cart, sizeof cart, false) == ITEM_FAILED);
    hex_at(0x38000, "01002800ff2302003200ff19");
    cart[0x38000 + 9 * 6 + 5] = 40; // move 10
    assert(gb_field_heals(f, cart, sizeof cart));

    wram[0xD162] = 2;
    wram[0xD163] = wram[0xD16A] = 0x54;
    uint8_t* m = wram + 0xD16A;
    m[4] = 8;                     // poisoned, and no HP left
    m[8] = 1; m[9] = 10;          // moves
    m[12] = 0x12; m[13] = 0x34;   // its trainer's id
    m[0x1D] = 0x40; m[0x1E] = 0xC0; // one PP Up and none left; three and none left
    m[0x22] = 1; m[0x23] = 4;     // 260 HP
    wram[0xD358] = 0x12; wram[0xD359] = 0x34;
    memset(wram + 0xD157, 0x80, 5);             // the player's name ...
    memset(wram + 0xD16A + 6 * 44, 0x80, 5);    // ... and the same one on the starter
    m[44] = 0x99; m[44 + 2] = 5; m[44 + 0x23] = 30;
    wram[0xD056] = 1;
    assert(gb_field_heal(&core, f, cart, sizeof cart, false) == ITEM_IN_BATTLE);
    wram[0xD056] = 0;
    assert(gb_field_heal(&core, f, cart, sizeof cart, true) == ITEM_NOT_NOW && m[2] == 0);
    assert(gb_field_heal(&core, f, cart, sizeof cart, false) == ITEM_USED);
    assert(m[1] == 1 && m[2] == 4 && !m[4] && m[0x1D] == (0x40 | 42) && m[0x1E] == (0xC0 | 61) && !m[0x1F]);
    assert(m[44 + 1] == 0 && m[44 + 2] == 30);
    assert(wram[0xD430] == 3);
}

static void gold_silver_field(void) {
    // The relevant symbols from pokegold.sym and pokesilver.sym.
    static const uint8_t run[] = { 0xFA, 0x83, 0xD1, 0xA7, 0xC8, 0x21, 0x85, 0xD1, 0x2A, 0x66, 0x6F, 0xFA, 0x84, 0xD1, 0xCD };
    static const uint8_t pc[] = { 0x47, 0x0F, 0x1C, 0, 0x49, 0x90, 0x84 };
    static const uint8_t fly[] = { 0x7B, 0x0E, 0, 0x0A, 0x31, 0x0F, 0x34, 0 };
    static const uint8_t cooldown[] = { 0x21, 0x79, 0xD1, 0x7E, 0xA7, 0xC8, 0x35, 0xC8, 0x37, 0xC9 };
    static const uint8_t points[] = {
        1, 14, 3, 15, 6, 16, 12, 18, 16, 20, 22, 22, 27, 21, 32, 19, 35, 23, 37, 24, 40, 25, 45, 26,
        46, 2, 48, 3, 50, 4, 54, 5, 60, 7, 65, 6, 68, 8, 70, 10, 71, 9, 80, 11, 84, 12, 89, 13, 0xFF,
    };
    static const char* sha1[] = {
        "d8b8a3600a465308c9953dfa04f0081c05bdcb94", "49b163f7e57702bc939d642a18f591de55d92dae",
    };
    static uint8_t rom[0x100145 + sizeof pc], banks[0x2000];
    struct GB gb = {0};
    gb.memory.wram = banks;
    struct mCore core = { .board = &gb, .platform = gb_platform, .busRead8 = gb_read, .busWrite8 = gb_write };
    uint8_t* bank = banks + 0x1000;
    uint8_t* queue = bank + 0x183; // wMapReentryScriptQueueFlag, wMapReentryScriptBank, wMapReentryScriptAddress
    memcpy(rom + 0x97A61, run, sizeof run);
    memcpy(rom + 0x100145, pc, sizeof pc);
    memcpy(rom + 0x967F4, cooldown, sizeof cooldown);
    memcpy(rom + 0x91BCC, points, sizeof points);
    for (int i = 0; i < 2; i++) {
        const size_t flyOff = i ? 0xCAC0 : 0xCAC2;
        memset(rom + 0xCAC0, 0, sizeof fly + 2);
        memcpy(rom + flyOff, fly, sizeof fly);
        const struct gb_field* f = gb_field_find(rom, sizeof rom, sha1[i]);
        assert(f && !strcmp(gb_field_name(f), i ? "Silver" : "Gold"));
        assert(!gb_field_find(rom, sizeof rom, sha1[1 - i]));
        assert(!gb_field_find(rom, sizeof rom, "9254195d461ea942eaaa08cc4b83de3cf82aea0d"));
        assert(!gb_field_find(rom, sizeof rom, NULL));
        const size_t offsets[] = { 0x97A61, 0x100145, flyOff, 0x967F4, 0x91BCC };
        for (size_t k = 0; k < sizeof offsets / sizeof *offsets; k++) {
            rom[offsets[k]] ^= 1;
            assert(!gb_field_find(rom, sizeof rom, sha1[i]));
            rom[offsets[k]] ^= 1;
        }

        memset(banks, 0, sizeof banks);
        assert(gb_field_pc(&core, f, false) == ITEM_NOT_NOW);
        bank[0x159] = 2; // wMapStatus
        const int blocked[] = { 0x15A, 0x15F, 0x116, 0x183 };
        for (size_t k = 0; k < sizeof blocked / sizeof *blocked; k++) {
            bank[blocked[k]] = 1;
            assert(gb_field_pc(&core, f, false) == (blocked[k] == 0x116 ? ITEM_IN_BATTLE : ITEM_NOT_NOW));
            bank[blocked[k]] = 0;
        }
        assert(gb_field_pc(&core, f, false) == ITEM_USED);
        assert(queue[0] == 1 && queue[1] == 0x40 && queue[2] == 0x45 && queue[3] == 0x41);
        assert(!gb_field_taken(&core, f) && gb_field_taken(&core, f));

        // HEAL: the second of the party is an Egg, left as it is.
        bank[0x183] = 0;
        assert(gb_field_heal(&core, f, rom, sizeof rom, false) == ITEM_FAILED); // no move table in the made-up cart
        memcpy(rom + 0x41AFE, "\x01\0\x28\0\xFF\x23\0\x02\0\x32\0\xFF\x19", 13);
        bank[0xA22] = 2; bank[0xA23] = 16; bank[0xA24] = 0xFD;
        uint8_t* hurt = bank + 0xA2A;
        hurt[2] = 1; hurt[0x17] = 0x83; hurt[0x20] = 0x40; hurt[0x23] = 1; hurt[0x25] = 50;
        hurt[48 + 0x23] = 0; hurt[48 + 0x25] = 12;
        assert(gb_field_heal(&core, f, rom, sizeof rom, false) == ITEM_USED);
        assert(hurt[0x22] == 0 && hurt[0x23] == 50 && !hurt[0x20] && hurt[0x17] == (0x80 | 49) && !hurt[48 + 0x23]);
        memset(bank + 0xA22, 0, 110);
        memset(rom + 0x41AFE, 0, 13);

        bank[0x57C] = 0x20; // wJohtoBadges
        bank[0x083] = 1;    // wEnvironment
        bank[0xA22] = 1;    // wPartyCount
        bank[0xA23] = 16;   // wPartySpecies
        bank[0xA2C] = 19;   // wPartyMon1Moves
        memset(bank + 0x9EE, 0xFF, 4); // wVisitedSpawns
        bank[0xA00] = 1; bank[0xA01] = 1; // wMapGroup / wMapNumber
        struct fly_targets targets;
        gb_field_fly_targets(&core, f, rom, sizeof rom, false, &targets);
        assert(targets.result == FLY_OK && targets.flyerSlot == 0 && targets.count == 12);
        assert(targets.towns[0] == 1 && targets.towns[1] == 3 && targets.towns[11] == 45);
        bank[0xA00] = 20; bank[0xA01] = 1; // SPECIAL, use the backup
        bank[0x9F6] = 13; bank[0x9F7] = 2; // wBackupMapGroup / wBackupMapNumber, first Kanto landmark
        gb_field_fly_targets(&core, f, rom, sizeof rom, false, &targets);
        assert(targets.result == FLY_OK && targets.count == 12);
        assert(targets.towns[0] == 46 && targets.towns[1] == 48 && targets.towns[11] == 89);
        assert(gb_field_fly(&core, f, rom, sizeof rom, 46, false) == FLY_OK);
        assert(wram[0xCEEC] == 2); // wDefaultSpawnpoint, WRAM0
        assert(queue[0] == 1 && queue[1] == 3 && queue[2] == (flyOff & 0xFF) && queue[3] == 0x4A);

        bank[0x179] = 2; // wWildEncounterCooldown
        gb_field_hold_wild(&core, f);
        assert(bank[0x179] == 5);
        assert(gb_field_release_wild(&core, f, rom, sizeof rom));
        assert(bank[0x179] == 5);
    }
}

int main(void) {
    struct pd_snapshot s;

    // German Red: the party 5 bytes past English Red's (0xD163 -> 0xD168), money too. Internal 0x99 is Dex 1.
    static const uint8_t ab[] = { 0x80, 0x81 };
    gen1_party(0xD168, 0xD170, 11, 0x99, 12, ab, 2);
    wram[0xD34C] = 0x01; wram[0xD34D] = 0x23; wram[0xD34E] = 0x45; // 12345, BCD
    read_with(&pd_gb_red_de, &s);
    assert(s.partyCount == 1 && s.party[0].species == 1 && s.party[0].level == 12);
    assert(!strcmp(s.party[0].nickname, "AB"));
    assert(s.money == 12345);
    // English Red's addresses read nothing there.
    read_with(&pd_gb_red, &s);
    assert(s.partyCount == 0);
    // Every European Red / Blue shares German Red's RAM.
    const struct pd_gb_config* eu[] = { &pd_gb_blue_de, &pd_gb_red_fr, &pd_gb_blue_fr, &pd_gb_red_it, &pd_gb_blue_it,
                                        &pd_gb_red_es, &pd_gb_blue_es };
    for (size_t i = 0; i < sizeof eu / sizeof *eu; i++) {
        assert(eu[i]->partyCount == pd_gb_red_de.partyCount && eu[i]->guideRam->curMap == pd_gb_red_de.guideRam->curMap);
        assert(eu[i]->language);
    }

    // Green (translated): 6-byte names, lower case from 0xB1.
    static const uint8_t green[] = { 0x80, 0xB2, 0xB3, 0x50 }; // "Abc" (0xB1 is a)
    gen1_party(0xD123, 0xD12B, 6, 0x99, 7, green, 4);
    read_with(&pd_gb_green_landar, &s);
    assert(s.partyCount == 1 && s.party[0].species == 1 && s.party[0].level == 7);
    assert(!strcmp(s.party[0].nickname, "Abc"));

    // Brown: its own species order (internal 0xFC is its 252nd).
    gen1_party(0xD163, 0xD16B, 11, 0xFC, 30, ab, 2);
    read_with(&pd_gb_brown, &s);
    assert(s.partyCount == 1 && s.party[0].species == 252);

    // The French / Italian / Spanish Gen 2 carts' names (Italian and Spanish keep the English creature names; French has its own).
    extern const struct pd_text pd_text_gb_crystal, pd_text_gb_crystal_fr, pd_text_gb_crystal_it, pd_text_gb_crystal_es,
        pd_text_gb_gold_silver_fr, pd_text_gb_gold_silver_it, pd_text_gb_gold_silver_es, pd_text_gb_brown;
    const struct pd_text* t[] = { &pd_text_gb_crystal_fr, &pd_text_gb_crystal_it, &pd_text_gb_crystal_es,
                                  &pd_text_gb_gold_silver_fr, &pd_text_gb_gold_silver_it, &pd_text_gb_gold_silver_es };
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) {
        assert(t[i]->speciesCount > 251 && t[i]->species[1] && t[i]->species[1][0]);
    }
    assert(strcmp(pd_text_gb_crystal_fr.species[4], pd_text_gb_crystal.species[4])); // a French name
    assert(strcmp(pd_text_gb_gold_silver_fr.items[3], pd_text_gb_crystal_es.items[3])); // each its own item names
    assert(pd_text_gb_brown.speciesCount > 252 && pd_text_gb_brown.species[252] && pd_text_gb_brown.species[252][0]);
    assert(pd_gb_crystal_fr.language == 'F' && pd_gb_gold_es.language == 'S');
    yellow_heal();
    gold_silver_field();
    puts("gb languages ok");
    return 0;
}

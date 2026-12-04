// SPDX-License-Identifier: GPL-3.0-or-later
// MISSIONS (pd_missions.c, the app's Missions.kt / ThumbEval.kt / RomMissionText.kt; the tab in pd_ui_missions.c) on
// made-up games at the real games' addresses: Unbound's Mission Log (every record kind, the story line by running a
// stand-in GetStory), the quest menu (Lazarus) and Odyssey's flag quests; the Thumb interpreter against a C model of a
// routine that uses every instruction form it knows; then the tab: under MORE, rows that open, the filter, BACK.
// PD_MIS_SHOTS=<dir> writes the tab as PNGs to look at.
#include "pd_game.h"
#include "pd_missions.h"
#include "pd_new.h"
#include "../3ds/desktop/pd_png.h"
#include "pd_settings.h"
#include "pd_snapshot.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t rom[0x2000000];
static uint8_t ewram[0x40000], iwram[0x8000];
static struct pd_game game;

static void put16(uint8_t* b, unsigned v) { b[0] = (uint8_t) v, b[1] = (uint8_t) (v >> 8); }
static void put32(uint8_t* b, uint32_t v) { for (int i = 0; i < 4; i++) b[i] = (uint8_t) (v >> (8 * i)); }
static uint8_t* at(uint32_t addr) { return rom + (addr - 0x08000000u); }
static uint8_t* ram(uint32_t addr) {
    return addr >= 0x03000000 ? iwram + (addr - 0x03000000) : ewram + (addr - 0x02000000);
}

static bool read_mem(void* ctx, uint32_t addr, void* out, size_t n) {
    (void) ctx;
    if (addr >= 0x02000000 && addr + n <= 0x02000000 + sizeof ewram) memcpy(out, ewram + (addr - 0x02000000), n);
    else if (addr >= 0x03000000 && addr + n <= 0x03000000 + sizeof iwram) memcpy(out, iwram + (addr - 0x03000000), n);
    else return false;
    return true;
}

// The game's text from ASCII: letters, digits, a few marks; "{N}" a placeholder, "|" a line break, '~' a byte the
// charset doesn't have.
static uint32_t put_text(uint32_t addr, const char* s) {
    uint8_t* b = at(addr);
    int n = 0;
    for (; *s; s++) {
        char ch = *s;
        if (ch == '{') { b[n++] = 0xFD, b[n++] = (uint8_t) (s[1] - '0'), s += 2; continue; }
        b[n++] = ch >= 'A' && ch <= 'Z' ? (uint8_t) (0xBB + ch - 'A') : ch >= 'a' && ch <= 'z' ? (uint8_t) (0xD5 + ch - 'a')
               : ch >= '0' && ch <= '9' ? (uint8_t) (0xA1 + ch - '0') : ch == ' ' ? 0x00 : ch == '.' ? 0xAD
               : ch == '!' ? 0xAB : ch == ',' ? 0xB8 : ch == ':' ? 0xF0 : ch == '\'' ? 0xB4 : ch == '|' ? 0xFE : 0x80;
    }
    b[n] = 0xFF;
    return addr;
}
// The next text in a run of them, 0x40 bytes apart.
static uint32_t textAt;
static uint32_t txt(const char* s) {
    put_text(textAt, s);
    textAt += 0x40;
    return textAt - 0x40;
}
static void put_name(uint32_t addr, const char* s) {
    memset(ram(addr), 0xFF, 8);
    for (int i = 0; s[i]; i++) ram(addr)[i] = (uint8_t) (0xBB + s[i] - 'A');
}

static void new_game(const struct pd_config* cfg, enum pd_guide_id guide, unsigned loadId) {
    memset(rom, 0, sizeof rom);
    memset(ewram, 0, sizeof ewram);
    memset(iwram, 0, sizeof iwram);
    memset(&game, 0, sizeof game);
    game.kind = PD_GAME_FIRERED;
    game.title = "Made-up game";
    game.guide = guide;
    game.cfg = cfg;
    game.rom = rom;
    game.romSize = sizeof rom;
    game.loadId = loadId;
    game.language = 'E';
}

// ---- The Thumb interpreter ----

// Mix(a, b, buf) at 0x08100000 (test_missions_asm/mix.s, built by arm-none-eabi-as and ld -Ttext=0x08100000): shifts by immediate and
// by register, add / sub / adc / sbc, eor / orr / bic / mvn / neg / mul, tst / cmp / cmn, a loop on bne, ror, str / strh
// / strb, ldrsb / ldrsh by register, ldrh / ldrb by immediate, sp-relative str / ldr, add rd, sp, stmia / ldmia, the
// hi-register mov / add, push / pop with lr and pc, a bl to a leaf that returns by bx lr.
static const uint8_t MIX[] = {
    0xF0, 0xB5, 0x84, 0xB0, 0x00, 0x23, 0x05, 0x24, 0xC5, 0x00, 0x8E, 0x08, 0x47, 0x10, 0x5B, 0x19, 0x73, 0x40, 0xDB, 0x1B,
    0xE3, 0x41, 0x01, 0x3C, 0xF6, 0xD1, 0x00, 0x93, 0x50, 0x80, 0x51, 0x71, 0x15, 0x57, 0x16, 0x5F, 0x5B, 0x19, 0x9B, 0x19,
    0x4B, 0x43, 0xDF, 0x43, 0xBB, 0x43, 0x6D, 0x42, 0x2B, 0x43, 0x04, 0x26, 0xB3, 0x40, 0x5F, 0x08, 0x7B, 0x41, 0xB3, 0x41,
    0x00, 0x9E, 0x36, 0x42, 0x01, 0xD0, 0xB1, 0x46, 0x4B, 0x44, 0x01, 0xAD, 0x03, 0xC5, 0x08, 0x3D, 0xC0, 0xCD, 0xF6, 0x1B,
    0x36, 0x11, 0x9E, 0x42, 0x01, 0xDA, 0xB0, 0x46, 0x43, 0x44, 0x56, 0x88, 0x57, 0x79, 0x3F, 0x04, 0x3E, 0x43, 0x73, 0x40,
    0xF3, 0x42, 0x00, 0xD4, 0x01, 0x33, 0x00, 0xF0, 0x05, 0xF8, 0x18, 0x1C, 0x04, 0xB0, 0xF0, 0xBC, 0x02, 0xBC, 0x08, 0x47,
    0x5B, 0x00, 0x70, 0x47,
};

static uint32_t ror32(uint32_t x, int k) { k &= 31; return k ? x >> k | x << (32 - k) : x; }

// What Mix computes, in C.
static uint32_t mix_model(uint32_t a, uint32_t b, uint8_t buf[8]) {
    uint32_t s = 0;
    for (int n = 5; n >= 1; n--) {
        s += a << 3;
        s ^= b >> 2;
        s -= (uint32_t) ((int32_t) a >> 1);
        s = ror32(s, n);
    }
    uint32_t saved = s;
    buf[2] = (uint8_t) a, buf[3] = (uint8_t) (a >> 8), buf[5] = (uint8_t) b;
    uint32_t sb = (uint32_t) (int32_t) (int8_t) buf[0], sh = (uint32_t) (int32_t) (int16_t) (buf[0] | buf[1] << 8);
    s += sb;
    s += sh;
    s *= b;
    s &= ~~s;
    s |= 0u - sb;
    s <<= 4;
    uint32_t half = s >> 1, carry = s & 1;
    uint64_t t = (uint64_t) s + half + carry;
    s = (uint32_t) t, carry = (uint32_t) (t >> 32);
    s = (uint32_t) ((uint64_t) s + (uint32_t) ~4u + carry);
    if (saved) s += saved;
    int32_t d = (int32_t) (a - b) >> 4;
    if (!(d >= (int32_t) s)) s += (uint32_t) d;
    uint32_t h = (uint32_t) (buf[2] | buf[3] << 8) | (uint32_t) buf[5] << 16;
    s ^= h;
    if ((int32_t) (s + h) >= 0) s += 1;
    return s << 1;
}

static void test_thumb(void) {
    new_game(NULL, PD_GUIDE_NONE, 1);
    memcpy(at(0x08100000), MIX, sizeof MIX);
    const uint32_t BUF = 0x02001000;
    static const uint32_t CASES[][2] = { { 3, 5 }, { 0x80001234, 0x7FFF0001 }, { 0xFFFFFFFF, 0x10 }, { 0, 0 },
                                         { 0x12345678, 0x9ABCDEF0 }, { 0x7FFFFFFF, 0xFFFFFFFF } };
    for (size_t i = 0; i < sizeof CASES / sizeof *CASES; i++) {
        ram(BUF)[0] = 0x80, ram(BUF)[1] = 0xFF; // the RAM the routine reads before it writes
        uint8_t model[8] = { 0x80, 0xFF };
        uint32_t want = mix_model(CASES[i][0], CASES[i][1], model);
        uint32_t args[4] = { CASES[i][0], CASES[i][1], BUF, 0 }, got = 0;
        uint8_t bytes[8];
        assert(pd_thumb_call(&game, read_mem, NULL, NULL, NULL, 0x08100001, args, &got, BUF, bytes, 8));
        if (got != want) printf("Mix(%08X, %08X): %08X, want %08X\n", CASES[i][0], CASES[i][1], got, want);
        assert(got == want);
        assert(!memcmp(bytes, model, 6)); // its writes, as the routine sees them ...
        assert(ram(BUF)[2] == 0 && ram(BUF)[5] == 0); // ... never in the game's RAM
    }
    // What it can't do fails: ARM code, a SWI, an address it can't read, a loop that never ends.
    uint32_t args[4] = { 0 };
    put16(at(0x08100100), 0x4700);              // bx r0, r0 = 0: ARM
    assert(!pd_thumb_call(&game, read_mem, NULL, NULL, NULL, 0x08100100, args, NULL, 0, NULL, 0));
    put16(at(0x08100110), 0xDF00);              // swi 0
    assert(!pd_thumb_call(&game, read_mem, NULL, NULL, NULL, 0x08100110, args, NULL, 0, NULL, 0));
    put16(at(0x08100120), 0x6800);              // ldr r0, [r0], r0 = 0x04000000: I/O
    put16(at(0x08100122), 0x4770);
    args[0] = 0x04000000;
    assert(!pd_thumb_call(&game, read_mem, NULL, NULL, NULL, 0x08100120, args, NULL, 0, NULL, 0));
    put16(at(0x08100130), 0xE7FE);              // b . : forever
    assert(!pd_thumb_call(&game, read_mem, NULL, NULL, NULL, 0x08100130, args, NULL, 0, NULL, 0));
}

// ---- Unbound's Mission Log ----

// A stand-in GetStory(u8* mapsec, u16* person, const u8** text) at Unbound's (test_missions_asm/story.s, linked at
// 0x09EBF830 with its symbols' addresses given by --defsym): VarGet(0x5000) picks the early or the late line, a byte of EWRAM + 88 is the map section, FlagGet(0x925) a
// third line; the calls go through bx r3, as a call from that far into the ROM must.
static const uint8_t STORY[] = {
    0x30, 0xB5, 0x04, 0x1C, 0x15, 0x1C, 0x0D, 0x48, 0x0D, 0x4B, 0x00, 0xF0, 0x15, 0xF8, 0x02, 0x28, 0x01, 0xD8, 0x0C, 0x49,
    0x00, 0xE0, 0x0C, 0x49, 0x29, 0x60, 0x0C, 0x4A, 0x11, 0x78, 0x58, 0x31, 0x21, 0x70, 0x0B, 0x48, 0x0B, 0x4B, 0x00, 0xF0,
    0x07, 0xF8, 0x00, 0x28, 0x01, 0xD0, 0x0A, 0x49, 0x29, 0x60, 0x30, 0xBC, 0x08, 0xBC, 0x18, 0x47, 0x18, 0x47, 0x00, 0x00,
    0x00, 0x50, 0x00, 0x00, 0x69, 0xE5, 0x06, 0x08, 0x00, 0x00, 0x10, 0x09, 0x40, 0x00, 0x10, 0x09, 0x00, 0xF0, 0x03, 0x02,
    0x25, 0x09, 0x00, 0x00, 0xD1, 0xE6, 0x06, 0x08, 0x80, 0x00, 0x10, 0x09,
};

static const struct pd_config UNBOUND_CFG = {
    .saveBlock1Ptr = 0x03005008, .saveBlock2Ptr = 0x0300500C, .encryptionKeyOff = 0xF20, .wildHeaders = 0x08C230D8,
};
enum { SB1 = 0x02020000, SB2 = 0x02024000, KEY = 0x12345678, FLAGS = 0x0203B174, VARS = 0x0203B374 };

static void set_flag(int n) {
    if (n >= 0x900) ram(FLAGS + (uint32_t) (n - 0x900) / 8)[0] |= (uint8_t) (1 << ((n - 0x900) % 8));
    else ram(SB1 + 0xEE0 + (uint32_t) n / 8)[0] |= (uint8_t) (1 << (n % 8));
}
static void set_var(int id, int v) {
    put16(id >= 0x5000 ? ram(VARS + (uint32_t) (id - 0x5000) * 2) : ram(SB1 + 0x1000 + (uint32_t) (id - 0x4000) * 2),
          (unsigned) v);
}

static uint32_t nextRecord = 0x09000000;
static void record(int i, uint32_t name, int var, int activeAt, int rewardAt, int doneAt, int mapsec, int kind,
                   uint32_t data) {
    uint32_t p = nextRecord;
    nextRecord += 16;
    put32(at(0x09FB41B4 + (uint32_t) i * 4), p);
    uint8_t* r = at(p);
    put32(r, name), put16(r + 4, (unsigned) var);
    r[6] = (uint8_t) activeAt, r[7] = (uint8_t) rewardAt, r[8] = (uint8_t) doneAt, r[10] = (uint8_t) mapsec;
    r[11] = (uint8_t) kind;
    put32(r + 12, data);
}

static void make_unbound(void) {
    new_game(&UNBOUND_CFG, PD_GUIDE_UNBOUND, 2);
    put32(ram(0x03005008), SB1), put32(ram(0x0300500C), SB2), put32(ram(SB2 + 0xF20), KEY);
    put_name(SB2, "ROWAN");
    put_name(SB1 + 0x3A4C, "SKYE");
    put_text(0x09F560BE, "|Remaining: ");
    put_text(0x09F560DA, "Return to {2} for your reward!");
    memcpy(at(0x09EBF830), STORY, sizeof STORY);
    put_text(0x09100000, "Head out of town.");
    put_text(0x09100040, "Meet {6} at the lake.");
    put_text(0x09100080, "Take the boat north.");
    textAt = 0x09200000;
    record(0, txt("Chapter One"), 0x5000, 1, 0, 200, 0, PD_MIS_STORY, 0);
    record(1, txt("Lost Cat"), 0x5001, 1, 2, 3, 88, PD_MIS_TEXT, txt("Find the cat for {1}."));
    uint32_t stages = 0x09300000;
    put32(at(stages), txt("Ask around.")), put32(at(stages + 4), txt("Check the barn.")), put32(at(stages + 8), txt("Bring it home."));
    record(2, txt("Barn Owl"), 0x4010, 1, 0, 3, 0, PD_MIS_STAGES, stages);
    uint32_t stat = 0x09300100;
    put32(at(stat), 5), put32(at(stat + 4), 100), put32(at(stat + 8), txt("Win {2} battles."));
    record(3, txt("Champion Road"), 0x5003, 1, 0, 2, 0, PD_MIS_STAT, stat);
    uint32_t count = 0x09300200;
    put16(at(count), 0x5010), put32(at(count + 4), 10), put32(at(count + 8), txt("Bring {2} more berries."));
    record(4, txt("Berry Picking"), 0x5004, 1, 0, 2, 0, PD_MIS_COUNT, count);
    uint32_t list = 0x09300300, items = list + 4;
    put32(at(list), txt("Find the three stones."));
    struct { const char* name; const char* text; int key; bool species; } it[] = {
        { "Red Stone", "By the lake.", 0x905, false },
        { "Blue Stone", "Under the bridge.", 0x20, false },
        { "Green Stone", "Up the hill.", 0x906, false },
        { NULL, "A rare one.", 25, true },
    };
    for (int i = 0; i < 4; i++) {
        uint8_t* e = at(items + (uint32_t) i * 16);
        put32(e, it[i].name ? txt(it[i].name) : 0), put32(e + 4, txt(it[i].text)), put16(e + 8, (unsigned) it[i].key);
        e[15] = it[i].species;
    }
    record(5, txt("Stone Collector"), 0x5005, 1, 0, 2, 0, PD_MIS_CHECKLIST, list);
    record(6, txt("Not Yet"), 0x5006, 1, 0, 2, 0, PD_MIS_TEXT, txt("Hidden."));
    record(7, txt("Old Favour"), 0x5007, 1, 0, 5, 0, PD_MIS_TEXT, txt("All done."));
    uint32_t code = textAt;
    for (int i = 0; i < 16; i++) at(code)[i] = (uint8_t) (0x80 + i); // not text: the game builds this line in code
    at(code)[16] = 0xFF;
    textAt += 0x40;
    record(8, txt("Odd Job"), 0x5008, 1, 0, 2, 0, PD_MIS_TEXT, code);
    // The save: started missions, a stat, a count, two stones found.
    set_var(0x5000, 3);
    set_var(0x5001, 2);    // REWARD
    set_var(0x4010, 1);    // a low var: the second stage
    set_var(0x5003, 1);
    put32(ram(SB1 + 0x1200 + 5 * 4), 40u ^ KEY);
    set_var(0x5004, 1);
    set_var(0x5010, 3);
    set_var(0x5005, 1);
    set_flag(0x905);
    set_flag(0x20);
    set_var(0x5007, 5);    // DONE
    set_var(0x5008, 1);
    ram(0x0203F000)[0] = 2; // where the story is: 88 + 2
}

static const struct pd_mis_entry* find(const struct pd_mis_log* log, int index) {
    for (int i = 0; i < log->count; i++)
        if (log->missions[i].index == index) return &log->missions[i];
    return NULL;
}

static void test_unbound(void) {
    make_unbound();
    assert(pd_mis_table_for(&game));
    struct pd_mis_log log;
    assert(pd_mis_read(&game, read_mem, NULL, &log));
    assert(!strcmp(log.player, "ROWAN") && !strcmp(log.rival, "SKYE"));
    // The story first, apart; the line from the game's own GetStory.
    assert(log.hasStory && log.story.index == 0 && log.story.state == PD_MIS_ACTIVE);
    char s[400];
    pd_mis_text(&game, log.storyText, &log, NULL, s, sizeof s);
    assert(!strcmp(s, "Meet SKYE at the lake."));
    assert(log.storyMapsec == 90);
    // Missions in the table's order, the one not started left out.
    assert(log.count == 7 && log.done == 1 && !find(&log, 6));
    const struct pd_mis_entry* m = find(&log, 1);
    assert(m && m->state == PD_MIS_REWARD);
    pd_mis_description(&game, &log, m, s, sizeof s);
    assert(!strcmp(s, "Find the cat for ROWAN."));
    pd_mis_name(&game, 1, s, sizeof s);
    assert(!strcmp(s, "Lost Cat"));
    char place[64];
    pd_mis_place(&game, 1, place, sizeof place);
    assert(*place);
    pd_mis_reward(&game, &log, place, s, sizeof s);
    char want[160];
    snprintf(want, sizeof want, "Return to %s for your reward!", place);
    assert(!strcmp(s, want));
    m = find(&log, 2);
    pd_mis_description(&game, &log, m, s, sizeof s);
    assert(!strcmp(s, "Check the barn."));
    m = find(&log, 3);
    pd_mis_description(&game, &log, m, s, sizeof s);
    assert(!strcmp(s, "Win 100 battles."));
    assert(pd_mis_remaining(&game, &log, m, s, sizeof s) && !strcmp(s, "Remaining: 60"));
    m = find(&log, 4);
    pd_mis_description(&game, &log, m, s, sizeof s);
    assert(!strcmp(s, "Bring 7 more berries."));
    assert(!pd_mis_remaining(&game, &log, m, s, sizeof s));
    m = find(&log, 5);
    assert(m->itemCount == 4 && m->itemsDone == 0x3 && m->remaining == 2);
    const struct pd_mis_item* items;
    assert(pd_mis_items(&game, 5, &items) == 4);
    pd_mis_item_name(&game, &items[1], s, sizeof s);
    assert(!strcmp(s, "Blue Stone"));
    assert(find(&log, 7)->state == PD_MIS_DONE);
    pd_mis_description(&game, &log, find(&log, 8), s, sizeof s);
    assert(!*s); // code, not text
    // The story's flag: the third line.
    set_flag(0x925);
    assert(pd_mis_read(&game, read_mem, NULL, &log));
    pd_mis_text(&game, log.storyText, &log, NULL, s, sizeof s);
    assert(!strcmp(s, "Take the boat north."));
    // Another build at the config's addresses without the table: no tab.
    put32(at(0x09FB41B4), 0);
    game.loadId = 3;
    assert(!pd_mis_table_for(&game) && !pd_mis_read(&game, read_mem, NULL, &log) && !log.table);
}

// ---- The quest menu (Lazarus) and Odyssey's flag quests ----

static const struct pd_config LAZARUS_CFG = {
    .saveBlock1Ptr = 0x03003664, .saveBlock2Ptr = 0x03003668, .encryptionKeyOff = 0xB0, .wildHeaders = 0x08E67010,
};

static void test_quest_menu(void) {
    new_game(&LAZARUS_CFG, PD_GUIDE_LAZARUS, 4);
    put32(ram(0x03003664), SB1), put32(ram(0x03003668), SB2);
    put_name(SB2, "ROWAN");
    put_text(0x08CE0838, "Go back to {3} for a prize!");
    textAt = 0x08D00000;
    const char* names[] = { "Lost Hat", "Fishing", "Lighthouse", "Secret", "Stargazing" };
    uint32_t subs = 0x08D10000;
    for (int k = 0; k < 2; k++) {
        uint8_t* e = at(subs + (uint32_t) k * 24);
        put32(e, k ? 9u : 3u), put32(e + 4, txt(k ? "Second Clue" : "First Clue")), put32(e + 8, txt("A clue."));
    }
    for (int q = 0; q < 5; q++) {
        uint8_t* r = at(0x08CE0B8C + (uint32_t) q * 28);
        put32(r, txt(names[q])), put32(r + 4, txt("Help out.")), put32(r + 8, txt("Thanks, {1}!"));
        put32(r + 12, txt("Old Town"));
        if (!q) put32(r + 20, subs), r[24] = 2;
    }
    // Quest q's bits from SaveBlock2 + 0xF31, five a quest: unlocked, active, reward, done.
    static const int BITS[5] = { 0x9, 0x3, 0x5, 0x0, 0x1 };
    for (int q = 0; q < 5; q++)
        for (int j = 0; j < 5; j++)
            if (BITS[q] >> j & 1) ram(SB2 + 0xF31 + (uint32_t) (q * 5 + j) / 8)[0] |= (uint8_t) (1 << ((q * 5 + j) % 8));
    ram(SB2 + 0xF5E)[0] = 1 << 3; // sub-quest 3 found
    struct pd_mis_log log;
    assert(pd_mis_read(&game, read_mem, NULL, &log));
    assert(log.count == 4 && log.done == 1 && !log.hasStory && !find(&log, 3));
    assert(find(&log, 0)->state == PD_MIS_DONE && find(&log, 1)->state == PD_MIS_ACTIVE);
    assert(find(&log, 2)->state == PD_MIS_REWARD && find(&log, 4)->state == PD_MIS_INACTIVE);
    char s[160], place[64];
    pd_mis_description(&game, &log, find(&log, 0), s, sizeof s);
    assert(!strcmp(s, "Thanks, ROWAN!")); // its text once done
    assert(find(&log, 0)->itemCount == 2 && find(&log, 0)->itemsDone == 1);
    pd_mis_place(&game, 2, place, sizeof place);
    assert(!strcmp(place, "Old Town"));
    pd_mis_reward(&game, &log, place, s, sizeof s);
    assert(!strcmp(s, "Go back to Old Town for a prize!"));
}

static const struct pd_config ODYSSEY_CFG = {
    .saveBlock1Ptr = 0x03005008, .saveBlock2Ptr = 0x0300500C, .encryptionKeyOff = 0xF20, .wildHeaders = 0x092C5540,
};

static void test_flag_quests(void) {
    new_game(&ODYSSEY_CFG, PD_GUIDE_ODYSSEY, 5);
    put32(ram(0x03005008), SB1), put32(ram(0x0300500C), SB2);
    uint32_t t = 0x09400000;
    static const int FLAGS_OF[3][2] = { { 0x901, 0x902 }, { 0x30, 0x31 }, { 0x905, 0x906 } };
    for (int i = 0; i < 3; i++) {
        uint8_t* r = at(0x09FC3E30 + (uint32_t) i * 16);
        put32(r, put_text(t, i == 0 ? "Fetch Quest" : i == 1 ? "Night Watch" : "Far Away")), t += 0x40;
        put32(r + 4, put_text(t, "Do the thing.")), t += 0x40;
        put16(r + 8, (unsigned) FLAGS_OF[i][0]), put16(r + 10, (unsigned) FLAGS_OF[i][1]);
    }
    ram(0x0202652C)[0] = 0x06; // 0x901 and 0x902
    ram(SB1 + 0xEE0 + 6)[0] = 0x01; // 0x30
    struct pd_mis_log log;
    assert(pd_mis_read(&game, read_mem, NULL, &log));
    assert(log.count == 2 && find(&log, 0)->state == PD_MIS_DONE && find(&log, 1)->state == PD_MIS_ACTIVE);
    assert(log.table->layout == PD_MIS_FLAG_QUESTS);
}

// ---- The tab ----

static uint32_t pixels[480 * 360];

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
// Scrolls MISSIONS' list until [id]'s row shows.
static void reach(struct pd_ui* ui, struct pd_canvas* c, const struct pd_snapshot* snap, const struct pd_host_info* host,
                  int id) {
    for (int scroll = 0; scroll < 3000; scroll += 20) {
        ui->misScroll = scroll;
        pd_ui_draw(ui, c, &game, snap, host);
        if (hit_id(ui, id) >= 0) return;
    }
    assert(!"row not found");
}
static void shot(const struct pd_canvas* c, const char* name, int w, int h) {
    const char* dir = getenv("PD_MIS_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/missions-%s-%dx%d.png", dir, name, w, h);
    pd_png_write(path, c->w, c->h, c->px);
}

static void test_tab(int w, int h) {
    make_unbound();
    static struct pd_mis_log log;
    assert(pd_mis_read(&game, read_mem, NULL, &log));
    struct pd_settings st;
    pd_settings_defaults(&st);
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .batteryPct = -1, .nowMs = 1700000000000LL, .fullSettings = true,
                                 .newTags = 1u << PD_NEW_MISSIONS };
    struct pd_snapshot snap = { .valid = true, .partyCount = 1, .hour = -1 };
    snap.party[0].species = 1;
    snap.party[0].level = 10;
    struct pd_canvas c;
    pd_canvas_init(&c, w, h, pixels);

    // No tab on a host without the log, nor for a game without one; with one, under MORE.
    enum pd_tab more[UI_BAR_CHOICES];
    int n = ui_more_tabs(&ui, &game, more);
    for (int i = 0; i < n; i++) assert(more[i] != PD_TAB_MISSIONS);
    static struct pd_mis_log none;
    ui.missions = &none;
    assert(!ui_tab_available(&ui, &game, PD_TAB_MISSIONS));
    ui.missions = &log;
    n = ui_more_tabs(&ui, &game, more);
    bool listed = false;
    for (int i = 0; i < n; i++) listed |= more[i] == PD_TAB_MISSIONS;
    assert(listed && ui_tab_available(&ui, &game, PD_TAB_MISSIONS));
    ui.overlay = PD_OVERLAY_MORE;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "more", w, h);
    ui.overlay = PD_OVERLAY_NONE;

    ui.tab = PD_TAB_MISSIONS;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "list", w, h);
    assert(hit_id(&ui, HIT_MIS_ROW + 1) >= 0 && hit_id(&ui, HIT_MIS_ROW + 6) < 0 && hit_id(&ui, HIT_MIS_ROW + 0) < 0);
    // A reward waiting comes first.
    assert(ui.hits[hit_id(&ui, HIT_MIS_ROW + 1)].y < ui.hits[hit_id(&ui, HIT_MIS_ROW + 2)].y);
    // A tap opens one (one at a time), and it comes up to the top.
    reach(&ui, &c, &snap, &host, HIT_MIS_ROW + 5);
    tap(&ui, HIT_MIS_ROW + 5);
    assert(ui.misOpen == 5);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "open", w, h);
    int k = hit_id(&ui, HIT_MIS_ROW + 5);
    assert(k >= 0 && ui.hits[k].h > 60 && ui.hits[k].y < h / 2);
    tap(&ui, HIT_MIS_ROW + 5);
    assert(ui.misOpen == -1);
    reach(&ui, &c, &snap, &host, HIT_MIS_ROW + 3);
    tap(&ui, HIT_MIS_ROW + 3);
    assert(ui.misOpen == 3);
    // BACK closes it first.
    assert(pd_ui_back(&ui) && ui.misOpen == -1 && ui.tab == PD_TAB_MISSIONS);
    // The filter: DONE ONLY.
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    tap(&ui, HIT_MIS_FILTER);
    assert(ui.overlay == PD_OVERLAY_MIS_FILTER);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    shot(&c, "filter", w, h);
    tap(&ui, HIT_OPTION + 3);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(ui.misFilter == 3 && hit_id(&ui, HIT_MIS_ROW + 7) >= 0 && hit_id(&ui, HIT_MIS_ROW + 1) < 0);
    shot(&c, "done", w, h);

    // Odyssey's word for them.
    test_flag_quests();
    static struct pd_mis_log quests;
    assert(pd_mis_read(&game, read_mem, NULL, &quests));
    ui.missions = &quests;
    ui.misFilter = 0;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(!strcmp(ui_tab_label(PD_TAB_MISSIONS), "QUESTS"));
    shot(&c, "quests", w, h);
}

int main(void) {
    test_thumb();
    test_unbound();
    test_quest_menu();
    test_flag_quests();
    test_tab(320, 240);
    test_tab(480, 360);
    puts("missions: ok");
    return 0;
}

// GPL-3.0, see ../NOTICE. AUTO: what PARTY and BAG need, found in an unknown FireRed / Emerald hack's own code
// (pd_autoscan.h).
//
// Every address comes from a literal pool next to code that matches the base game's byte for byte (the pool's own
// distance, the branches' targets and the pointers it holds left out), so a hack that rebuilt or moved a function only
// loses what that function gave. The party is read only where GetMonData, GetBoxMonData and GetSubstruct still match
// retail's (a CFRU-style plaintext box or retail's encryption, nothing else), and a table only where every place that
// reads it agrees on one address.
#include "pd_autoscan.h"

#include "pd_game.h"
#include "pd_rom_text.h"
#include "pd_romart.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char* pd_autoscan_dir;

static uint16_t u16at(const uint8_t* p) { return (uint16_t) (p[0] | p[1] << 8); }
static uint32_t u32at(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }

// --- patterns: hex bytes, ".." for a byte that may be anything ---

#define PAT_MAX 96
struct pat {
    uint8_t bytes[PAT_MAX];
    bool fixed[PAT_MAX];
    int len;
};

static void pat_parse(const char* s, struct pat* p) {
    p->len = 0;
    while (*s && p->len < PAT_MAX) {
        if (*s == ' ') { s++; continue; }
        if (s[0] == '.' && s[1] == '.') {
            p->fixed[p->len] = false;
            p->bytes[p->len++] = 0;
        } else {
            unsigned v = 0;
            sscanf(s, "%2x", &v);
            p->fixed[p->len] = true;
            p->bytes[p->len++] = (uint8_t) v;
        }
        s += 2;
    }
}

// Every halfword-aligned place pattern s matches: how many (the first max of them in hits).
static int find_all(const uint8_t* rom, size_t size, const char* s, size_t* hits, int max) {
    struct pat p;
    pat_parse(s, &p);
    // Look for the longest run of fixed bytes, then check the rest around it.
    int runAt = 0, runLen = 0;
    for (int i = 0; i < p.len;) {
        if (!p.fixed[i]) { i++; continue; }
        int j = i;
        while (j < p.len && p.fixed[j]) j++;
        if (j - i > runLen) { runAt = i; runLen = j - i; }
        i = j;
    }
    if (!runLen || size < (size_t) p.len) return 0;
    int n = 0;
    const uint8_t* end = rom + size - (size_t) (p.len - runAt) + 1;
    for (const uint8_t* q = rom + runAt; q < end;) {
        q = memchr(q, p.bytes[runAt], (size_t) (end - q));
        if (!q) break;
        size_t at = (size_t) (q - rom) - (size_t) runAt;
        q++;
        if (at & 1 || memcmp(rom + at + runAt, p.bytes + runAt, (size_t) runLen)) continue;
        bool ok = true;
        for (int k = 0; ok && k < p.len; k++) ok = !p.fixed[k] || rom[at + k] == p.bytes[k];
        if (!ok) continue;
        if (n < max) hits[n] = at;
        n++;
    }
    return n;
}

// --- Thumb ---

// The word an `ldr rX, [pc, #imm]` at `at` loads.
static bool pool(const uint8_t* rom, size_t size, size_t at, uint32_t* out) {
    if (at + 2 > size) return false;
    uint16_t h = u16at(rom + at);
    if (h >> 11 != 9) return false;
    size_t pa = ((at + 4) & ~(size_t) 3) + (size_t) (h & 0xFF) * 4;
    if (pa + 4 > size) return false;
    *out = u32at(rom + pa);
    return true;
}

// Where the `bl` at `at` goes (an offset in the ROM).
static bool bl_target(const uint8_t* rom, size_t size, size_t at, size_t* out) {
    if (at + 4 > size) return false;
    uint16_t hi = u16at(rom + at), lo = u16at(rom + at + 2);
    if (hi >> 11 != 0x1E || lo >> 11 != 0x1F) return false;
    long off = (long) (hi & 0x7FF) << 12 | (long) (lo & 0x7FF) << 1;
    if (off & 0x400000) off -= 0x800000;
    long t = (long) at + 4 + off;
    if (t < 0 || (size_t) t >= size) return false;
    *out = (size_t) t;
    return true;
}

static bool is_pointer(uint32_t v) {
    return (v >= 0x02000000u && v < 0x04000000u) || (v >= 0x08000000u && v < 0x0A000000u);
}

// CRC32 of n bytes of code at start with what a rebuild moves left out: each bl pair, each RAM / ROM pointer an ldr
// loads from inside it, each aligned word that is a ROM pointer (a switch's table); then the ranges in zero
// ({from, to} offsets) as well.
#define CODE_MAX 0x640
static bool code_crc(const uint8_t* rom, size_t size, size_t start, size_t n, const uint16_t (*zero)[2], int zeroCount,
                     uint32_t* crc) {
    uint8_t buf[CODE_MAX];
    bool clear[CODE_MAX] = { false };
    if (n > CODE_MAX || start + n > size) return false;
    memcpy(buf, rom + start, n);
    for (size_t o = 0; o + 1 < n;) {
        uint16_t h = u16at(buf + o);
        if (h >> 11 == 0x1E && o + 3 < n && u16at(buf + o + 2) >> 11 == 0x1F) {
            for (int k = 0; k < 4; k++) clear[o + k] = true;
            o += 4;
            continue;
        }
        if (h >> 11 == 9) {
            size_t pa = ((start + o + 4) & ~(size_t) 3) + (size_t) (h & 0xFF) * 4;
            if (pa >= start && pa - start + 4 <= n && is_pointer(u32at(buf + pa - start)))
                for (int k = 0; k < 4; k++) clear[pa - start + k] = true;
        }
        o += 2;
    }
    for (size_t w = (4 - start % 4) % 4; w + 4 <= n; w += 4) {
        uint32_t v = u32at(buf + w);
        if (v >= 0x08000000u && v < 0x0A000000u)
            for (int k = 0; k < 4; k++) clear[w + k] = true;
    }
    for (int z = 0; z < zeroCount; z++)
        for (size_t k = zero[z][0]; k < zero[z][1] && k < n; k++) clear[k] = true;
    for (size_t k = 0; k < n; k++)
        if (clear[k]) buf[k] = 0;
    *crc = pd_crc32(buf, n);
    return true;
}

// --- PARTY ---

// GiveMonToPlayer's search for a free slot (the same in FireRed, LeafGreen, Emerald, Ruby and Sapphire): gPlayerParty
// from the ldr at +6, gPlayerPartyCount at +0x22, GetMonData the bl at +0x10.
static const char PARTY_LOOP[] = "64 20 29 1C 41 43 .. 48 0C 18 20 1C 0B 21 00 22 .. .. .. .. 00 28 F0 D1 20 1C 31 1C 64 22 "
                                 ".. .. .. .. .. 49 68 1C 08 70";
// GetMonData's 0x15C bytes; GetBoxMonData (the bl at GetMonData + 0x152) 0x638 bytes but for two places hacks change:
// the decryption and checksum (0x50 to 0x7E) and the met game / ball bit fields (0x370 to 0x37C, never read here).
#define GET_MON_DATA_LEN 0x15C
#define GET_MON_DATA_CRC 0x56A82682u
#define GET_BOX_MON_DATA_LEN 0x638
#define GET_BOX_MON_DATA_FIRERED 0x5DB8C08Cu
#define GET_BOX_MON_DATA_EMERALD 0x01B177FBu
static const uint16_t GET_BOX_MON_DATA_SKIP[2][2] = { { 0x50, 0x7E }, { 0x370, 0x37C } };
// ... where the decryption sits: retail's (DecryptBoxMon, then a checksum that marks a bad egg), CFRU's (both gone:
// a plaintext box) or retail's call with the checksum's branch gone.
static const uint32_t DECRYPT_RETAIL = 0x1F3A0E9Fu, DECRYPT_NONE = 0x2F2BDF78u, DECRYPT_NO_CHECK = 0x32CA7252u;
// DecryptBoxMon (the bl at GetBoxMonData + 0x52): retail's with its two eors left out, so the hacks that took them out
// (a plaintext box) match too. GetSubstruct (the bl at + 0x4A), its modulo's call left out (CFRU's is inline).
#define DECRYPT_BOX_MON_LEN 0x24
#define DECRYPT_BOX_MON_CRC 0x836CB0E8u
static const uint16_t DECRYPT_BOX_MON_SKIP[2][2] = { { 0x0E, 0x10 }, { 0x14, 0x16 } };
#define GET_SUBSTRUCT_LEN 0x2A8
#define GET_SUBSTRUCT_CRC 0x2D42C30Fu
static const uint16_t GET_SUBSTRUCT_SKIP[1][2] = { { 0x0C, 0x12 } };

static int find_party(const uint8_t* rom, size_t size, struct pd_autoscan* a) {
    size_t at, gmd, gbmd, call;
    uint32_t crc;
    if (find_all(rom, size, PARTY_LOOP, &at, 1) != 1) return PD_AUTO_NONE;
    uint32_t party, count;
    if (!pool(rom, size, at + 6, &party) || !pool(rom, size, at + 0x22, &count) || !bl_target(rom, size, at + 0x10, &gmd))
        return PD_AUTO_NONE;
    if (party < 0x02000000u || party >= 0x02040000u || count < 0x02000000u || count >= 0x02040000u) return PD_AUTO_NONE;
    if (!code_crc(rom, size, gmd, GET_MON_DATA_LEN, NULL, 0, &crc) || crc != GET_MON_DATA_CRC) return PD_AUTO_NONE;
    if (!bl_target(rom, size, gmd + 0x152, &gbmd) || !code_crc(rom, size, gbmd, GET_BOX_MON_DATA_LEN, GET_BOX_MON_DATA_SKIP, 2, &crc))
        return PD_AUTO_NONE;
    int engine = crc == GET_BOX_MON_DATA_FIRERED ? PD_AUTO_FIRERED : crc == GET_BOX_MON_DATA_EMERALD ? PD_AUTO_EMERALD : PD_AUTO_NONE;
    if (!engine) return PD_AUTO_NONE;
    // The decryption's 0x2E bytes, as code_crc leaves them (the calls out).
    uint8_t region[0x2E];
    bool clear[0x2E] = { false };
    memcpy(region, rom + gbmd + 0x50, sizeof region);
    for (size_t o = 0; o + 3 < sizeof region; o += 2)
        if (u16at(region + o) >> 11 == 0x1E && u16at(region + o + 2) >> 11 == 0x1F) clear[o] = clear[o + 1] = clear[o + 2] = clear[o + 3] = true;
    for (size_t k = 0; k < sizeof region; k++)
        if (clear[k]) region[k] = 0;
    uint32_t dec = pd_crc32(region, sizeof region);
    if (dec != DECRYPT_RETAIL && dec != DECRYPT_NONE && dec != DECRYPT_NO_CHECK) return PD_AUTO_NONE;
    if (dec != DECRYPT_NONE && (!bl_target(rom, size, gbmd + 0x52, &call) ||
                                !code_crc(rom, size, call, DECRYPT_BOX_MON_LEN, DECRYPT_BOX_MON_SKIP, 2, &crc) || crc != DECRYPT_BOX_MON_CRC))
        return PD_AUTO_NONE;
    if (!bl_target(rom, size, gbmd + 0x4A, &call) || !code_crc(rom, size, call, GET_SUBSTRUCT_LEN, GET_SUBSTRUCT_SKIP, 1, &crc) ||
        crc != GET_SUBSTRUCT_CRC)
        return PD_AUTO_NONE;
    a->playerParty = party;
    a->playerPartyCount = count;
    return engine;
}

// --- BAG ---

// ApplyNewEncryptionKeyToBagItems (FireRed's and Emerald's alike): gBagPockets from two ldrs (+0x0E, +0x22) that must
// agree, eight bytes a pocket, five pockets (cmp r1, #4).
static const char BAG_KEYS[] = "F0 B5 4F 46 46 46 C0 B4 81 B0 80 46 00 21 .. 48 81 46 00 26 CD 00 4A 46 A8 18 4F 1C 00 79 86 42 "
                               "0E D2 .. 4A AC 18 B1 00 20 68 40 18 02 30 41 46 00 92 .. .. .. .. 01 36 00 9A 24 79 A6 42 F1 D3 "
                               "39 1C 04 29 E5 D9";
// GetMoney: gSaveBlock2Ptr from the ldr, the key's offset added (Emerald) or shifted into place (FireRed).
static const char MONEY_ADD[] = ".. 49 09 68 .. 31 00 68 09 68 48 40 70 47";
static const char MONEY_SHIFT[] = ".. 49 09 68 .. 22 .. .. 89 18 00 68 09 68 48 40 70 47";

static void find_bag(const uint8_t* rom, size_t size, struct pd_autoscan* a) {
    size_t hits[8];
    uint32_t sb2 = 0, v;
    int32_t key = 0;
    bool one = true;
    int n = find_all(rom, size, MONEY_ADD, hits, 8);
    for (int i = 0; i < n && i < 8; i++) {
        if (!pool(rom, size, hits[i], &v)) { one = false; continue; }
        int32_t k = rom[hits[i] + 4];
        if ((sb2 && (sb2 != v || key != k))) one = false;
        sb2 = v;
        key = k;
    }
    int m = find_all(rom, size, MONEY_SHIFT, hits, 8);
    for (int i = 0; i < m && i < 8; i++) {
        uint16_t lsl = u16at(rom + hits[i] + 6);
        if ((lsl & 0xF83F) != 0x0012 || !pool(rom, size, hits[i], &v)) { one = false; continue; }
        int32_t k = (int32_t) rom[hits[i] + 4] << (lsl >> 6 & 31);
        if ((sb2 && (sb2 != v || key != k))) one = false;
        sb2 = v;
        key = k;
    }
    if (n > 8 || m > 8 || !one || !sb2 || sb2 < 0x03000000u || sb2 >= 0x03008000u || key <= 0 || key >= 0x1000) return;
    uint32_t p1, p2;
    if (find_all(rom, size, BAG_KEYS, hits, 1) != 1 || !pool(rom, size, hits[0] + 0x0E, &p1) || !pool(rom, size, hits[0] + 0x22, &p2) ||
        p1 != p2 || p1 < 0x02000000u || p1 >= 0x02040000u)
        return;
    a->saveBlock2Ptr = sb2;
    a->encryptionKeyOff = key;
    a->bagPockets = p1;
}

// --- the tables: every place that reads one, by the stride it multiplies by ---

struct site { const char* pat; int ldr; };
static const struct site SPECIES_NAMES[] = {
    { "0B 21 00 22 .. .. .. .. 0B 21 41 43 .. 48 09 18 20 1C .. .. .. .. 00 20", 0x0C },
    { ".. 48 A2 89 0B 21 51 43 .. 4A 89 18 .. .. .. .. 08 B0 10 BC", 0x08 },
    { NULL, 0 },
};
static const struct site MOVE_NAMES[] = {
    { ".. 49 A4 00 64 18 22 68 0D 21 41 43 .. 48 09 18 10 1C .. .. .. .. 00 20", 0x0C },
    { "08 88 00 28 07 D0 01 1C 0D 20 41 43 .. 48 09 18 30 1C .. .. .. .. 30 1C", 0x0C },
    { NULL, 0 },
};
static const struct site ITEMS[] = {
    { ".. .. .. .. 00 04 00 0C 2C 21 48 43 .. 49 40 18 02 BC 08 47", 0x0C },
    { NULL, 0 },
};
static const struct site BASE_STATS[] = {
    { "0A 88 D0 00 80 1A 80 00 .. 4A 80 18 80 79", 0x08 },
    { "00 24 .. 48 00 78 84 42 1F DA .. 4E 64 20 60 43 .. 49 40 18 41 21", 0x0A },
    { NULL, 0 },
};
static const struct site BATTLE_MOVES[] = {
    { "10 B5 00 04 00 0C 12 06 12 0E .. 4C 43 00 1B 18 9B 00 1B 19 1C 79", 0x0A },
    { ".. 49 52 18 11 78 0D 31 .. .. .. .. .. 4A 41 00 09 18 89 00 89 18 89 79 02 20", 0x0C },
    { NULL, 0 },
};

// The one ROM address every site's ldr loads, or 0 (none found, or two that disagree).
static uint32_t find_table(const uint8_t* rom, size_t size, const struct site* sites) {
    uint32_t found = 0;
    for (const struct site* s = sites; s->pat; s++) {
        size_t hits[16];
        int n = find_all(rom, size, s->pat, hits, 16);
        if (n > 16) return 0;
        for (int i = 0; i < n; i++) {
            uint32_t v;
            if (!pool(rom, size, hits[i] + (size_t) s->ldr, &v) || v < 0x08000000u || v - 0x08000000u >= size) return 0;
            if (found && v != found) return 0;
            found = v;
        }
    }
    return found;
}

static bool name_ok(const uint8_t* rom, size_t size, uint32_t at, size_t len) {
    char buf[64];
    return at >= 0x08000000u && at - 0x08000000u + len <= size &&
           pd_rom_text_decode(rom + (at - 0x08000000u), len, buf, sizeof buf) > 0;
}

// How many fixed-width names a table holds: up to the last one that reads before 64 that don't, and never into
// another table found after it.
static int count_names(const uint8_t* rom, size_t size, uint32_t base, size_t stride, int limit) {
    int last = 0;
    for (int id = 1; id < limit && id - last <= 64; id++)
        if (name_ok(rom, size, base + (uint32_t) id * (uint32_t) stride, stride)) last = id;
    return last ? last + 1 : 0;
}

// The entries before the next table found after base (limit when none is).
static int room_before(const struct pd_autoscan* a, uint32_t base, size_t stride, int limit) {
    const uint32_t others[5] = { a->speciesNames, a->moveNames, a->items, a->baseStats, a->battleMoves };
    for (int i = 0; i < 5; i++)
        if (others[i] > base && (others[i] - base) / stride < (uint32_t) limit) limit = (int) ((others[i] - base) / stride);
    return limit;
}

static void find_tables(const uint8_t* rom, size_t size, struct pd_autoscan* a) {
    a->speciesNames = find_table(rom, size, SPECIES_NAMES);
    a->moveNames = find_table(rom, size, MOVE_NAMES);
    a->items = find_table(rom, size, ITEMS);
    a->baseStats = find_table(rom, size, BASE_STATS);
    a->battleMoves = find_table(rom, size, BATTLE_MOVES);
    if (a->speciesNames) a->speciesCount = count_names(rom, size, a->speciesNames, 11, room_before(a, a->speciesNames, 11, 2048));
    if (a->moveNames) a->moveCount = count_names(rom, size, a->moveNames, 13, room_before(a, a->moveNames, 13, 2048));
    if (a->items) {
        // struct Item: the name first, its own id at +0x0E, entry n holding id n. Up to the last that does, past
        // unused ones (id 0, as retail's "????????" after the shards) but no more than 64 of those in a row, and
        // never past one holding another id.
        int last = 0, limit = room_before(a, a->items, 44, 2048);
        for (int id = 1; id < limit && id - last <= 64; id++) {
            uint32_t at = a->items + (uint32_t) id * 44 - 0x08000000u;
            if (at + 44 > size) break;
            uint16_t own = u16at(rom + at + 0x0E);
            if (own && own != id) break;
            if (own == id && name_ok(rom, size, a->items + (uint32_t) id * 44, 14)) last = id;
        }
        a->itemCount = last ? last + 1 : 0;
    }
    // Each only when its entries are there: names that read, base stats and battle moves inside the ROM.
    if (a->speciesCount < 2) a->speciesNames = 0, a->speciesCount = 0;
    if (a->moveCount < 2) a->moveNames = 0, a->moveCount = 0;
    if (!a->itemCount) a->items = 0;
    if (a->baseStats && a->baseStats - 0x08000000u + 28u * 2u > size) a->baseStats = 0;
    if (a->battleMoves && a->battleMoves - 0x08000000u + 12u * 2u > size) a->battleMoves = 0;
}

bool pd_autoscan_run(const uint8_t* rom, size_t size, struct pd_autoscan* out) {
    memset(out, 0, sizeof *out);
    if (!rom || size < 0x200) return false;
    int engine = find_party(rom, size, out);
    if (!engine) {
        memset(out, 0, sizeof *out);
        return false;
    }
    find_tables(rom, size, out);
    // A party without names isn't shown: PARTY needs every table.
    if (!out->speciesNames || !out->moveNames || !out->items || !out->baseStats || !out->battleMoves) {
        memset(out, 0, sizeof *out);
        return false;
    }
    out->engine = engine;
    find_bag(rom, size, out);
    return true;
}

// --- the cache ---

int pd_autoscan_format(const struct pd_autoscan* a, char* out, size_t len) {
    return snprintf(out, len,
                    "version=%d\nengine=%d\nparty=%08X\npartyCount=%08X\nsaveBlock2=%08X\nkeyOff=%d\nbag=%08X\n"
                    "speciesNames=%08X\nspeciesCount=%d\nmoveNames=%08X\nmoveCount=%d\nitems=%08X\nitemCount=%d\n"
                    "baseStats=%08X\nbattleMoves=%08X\n",
                    PD_AUTOSCAN_VERSION, a->engine, (unsigned) a->playerParty, (unsigned) a->playerPartyCount,
                    (unsigned) a->saveBlock2Ptr, (int) a->encryptionKeyOff, (unsigned) a->bagPockets, (unsigned) a->speciesNames,
                    a->speciesCount, (unsigned) a->moveNames, a->moveCount, (unsigned) a->items, a->itemCount,
                    (unsigned) a->baseStats, (unsigned) a->battleMoves);
}

bool pd_autoscan_parse(const char* text, struct pd_autoscan* out) {
    memset(out, 0, sizeof *out);
    int version = -1, seen = 0;
    for (const char* line = text; line && *line;) {
        char key[32];
        unsigned v = 0;
        int iv = 0;
        if (sscanf(line, "%31[^=]=", key) == 1) {
            const char* val = strchr(line, '=') + 1;
            bool hex = !strcmp(key, "party") || !strcmp(key, "partyCount") || !strcmp(key, "saveBlock2") || !strcmp(key, "bag") ||
                       !strcmp(key, "speciesNames") || !strcmp(key, "moveNames") || !strcmp(key, "items") ||
                       !strcmp(key, "baseStats") || !strcmp(key, "battleMoves");
            bool ok = hex ? sscanf(val, "%x", &v) == 1 : sscanf(val, "%d", &iv) == 1;
            if (!ok) return false;
            seen++;
            if (!strcmp(key, "version")) version = iv;
            else if (!strcmp(key, "engine")) out->engine = iv;
            else if (!strcmp(key, "party")) out->playerParty = v;
            else if (!strcmp(key, "partyCount")) out->playerPartyCount = v;
            else if (!strcmp(key, "saveBlock2")) out->saveBlock2Ptr = v;
            else if (!strcmp(key, "keyOff")) out->encryptionKeyOff = iv;
            else if (!strcmp(key, "bag")) out->bagPockets = v;
            else if (!strcmp(key, "speciesNames")) out->speciesNames = v;
            else if (!strcmp(key, "speciesCount")) out->speciesCount = iv;
            else if (!strcmp(key, "moveNames")) out->moveNames = v;
            else if (!strcmp(key, "moveCount")) out->moveCount = iv;
            else if (!strcmp(key, "items")) out->items = v;
            else if (!strcmp(key, "itemCount")) out->itemCount = iv;
            else if (!strcmp(key, "baseStats")) out->baseStats = v;
            else if (!strcmp(key, "battleMoves")) out->battleMoves = v;
            else seen--;
        }
        line = strchr(line, '\n');
        if (line) line++;
    }
    if (version != PD_AUTOSCAN_VERSION || seen != 15 || out->engine < PD_AUTO_NONE || out->engine > PD_AUTO_EMERALD) {
        memset(out, 0, sizeof *out);
        return false;
    }
    if (out->speciesCount < 0 || out->speciesCount > 4096 || out->moveCount < 0 || out->moveCount > 4096 || out->itemCount < 0 ||
        out->itemCount > 4096) {
        memset(out, 0, sizeof *out);
        return false;
    }
    return true;
}

bool pd_autoscan_for(const struct pd_game* g, struct pd_autoscan* out) {
    memset(out, 0, sizeof *out);
    if (!g || !g->rom || !g->sha1[0] || !pd_autoscan_dir || !*pd_autoscan_dir) return false;
    char path[1200], text[1024];
    snprintf(path, sizeof path, "%s/%s.txt", pd_autoscan_dir, g->sha1);
    FILE* f = fopen(path, "rb");
    if (f) {
        size_t n = fread(text, 1, sizeof text - 1, f);
        fclose(f);
        text[n] = 0;
        // (Another version's result, or a broken file, is scanned again.)
        if (pd_autoscan_parse(text, out)) return out->engine != PD_AUTO_NONE;
    }
    pd_autoscan_run(g->rom, g->romSize, out);
    if (pd_autoscan_format(out, text, sizeof text) > 0) {
        char tmp[1210];
        snprintf(tmp, sizeof tmp, "%s.tmp", path);
        FILE* f = fopen(tmp, "wb");
        if (f) {
            bool ok = fputs(text, f) >= 0;
            ok = fclose(f) == 0 && ok;
            remove(path);
            if (!ok || rename(tmp, path)) remove(tmp);
        }
    }
    return out->engine != PD_AUTO_NONE;
}

// --- the config ---

struct built {
    char sha1[41];
    struct pd_autoscan scan;
    struct pd_text text;
    struct pd_config cfg;
};

static char* name_of(const struct pd_game* g, uint32_t at, size_t len) {
    char buf[64];
    if (at < 0x08000000u || at - 0x08000000u + len > g->romSize) return NULL;
    if (!pd_rom_text_decode(g->rom + (at - 0x08000000u), len, buf, sizeof buf)) return NULL;
    size_t l = strlen(buf) + 1;
    char* s = malloc(l);
    if (s) memcpy(s, buf, l);
    return s;
}

static bool build_text(const struct pd_game* g, const struct pd_autoscan* a, struct pd_text* t) {
    int sc = a->speciesCount, mc = a->moveCount, ic = a->itemCount;
    const char** species = calloc((size_t) sc, sizeof *species);
    uint8_t (*types)[2] = calloc((size_t) sc, sizeof *types);
    uint8_t* gender = malloc((size_t) sc);
    struct pd_move_info* moves = calloc((size_t) mc, sizeof *moves);
    const char** items = calloc((size_t) ic, sizeof *items);
    if (!species || !types || !gender || !moves || !items) {
        free(species);
        free(types);
        free(gender);
        free(moves);
        free(items);
        return false;
    }
    memset(gender, 255, (size_t) sc);
    for (int id = 1; id < sc; id++) {
        species[id] = name_of(g, a->speciesNames + (uint32_t) id * 11, 11);
        uint32_t s = a->baseStats - 0x08000000u + (uint32_t) id * 28;
        if (species[id] && s + 28 <= g->romSize) {
            types[id][0] = g->rom[s + 6];
            types[id][1] = g->rom[s + 7];
            gender[id] = g->rom[s + 0x10];
        }
    }
    for (int id = 1; id < mc; id++) {
        char* name = name_of(g, a->moveNames + (uint32_t) id * 13, 13);
        uint32_t b = a->battleMoves - 0x08000000u + (uint32_t) id * 12;
        if (name && b + 12 <= g->romSize) moves[id] = (struct pd_move_info) { name, g->rom[b + 2], g->rom[b + 1] };
        else free(name);
    }
    // An item only where its entry holds its own id (an unused one, id 0, stays unnamed).
    for (int id = 1; id < ic; id++) {
        uint32_t at = a->items - 0x08000000u + (uint32_t) id * 44;
        if (at + 44 <= g->romSize && u16at(g->rom + at + 0x0E) == id) items[id] = name_of(g, a->items + (uint32_t) id * 44, 14);
    }
    *t = (struct pd_text) {
        .species = species, .speciesCount = sc, .items = items, .itemsCount = ic, .moves = moves, .movesCount = mc,
        .speciesTypes = (const uint8_t (*)[2]) types, .speciesTypesCount = sc, .genderRatios = gender, .genderRatiosCount = sc,
    };
    return true;
}

const struct pd_config* pd_autoscan_config(const struct pd_game* g, const struct pd_autoscan* a) {
    // A few ROMs a run at most (the game grid's support scan and the game ask for the same one).
    static struct built* cache[8];
    static int next;
    if (!g || !g->rom || !a || !a->engine || !a->playerParty || a->speciesCount < 2 || a->moveCount < 2 || a->itemCount < 2) return NULL;
    for (int i = 0; i < 8; i++)
        if (cache[i] && !strcmp(cache[i]->sha1, g->sha1) && !memcmp(&cache[i]->scan, a, sizeof *a)) return &cache[i]->cfg;
    struct built* b = calloc(1, sizeof *b);
    if (!b) return NULL;
    memcpy(b->sha1, g->sha1, sizeof b->sha1);
    b->scan = *a;
    if (!build_text(g, a, &b->text)) {
        free(b);
        return NULL;
    }
    struct pd_config* c = &b->cfg;
    c->text = &b->text;
    c->partyLayout = &pd_party_layout_vanilla;
    c->playerParty = a->playerParty;
    c->playerPartyCount = a->playerPartyCount;
    c->speciesMask = 0xFFFF;
    c->moveMask = 0xFFFF;
    c->ppMask = 0xFF;
    c->heldItemMask = 0xFFFF;
    c->speciesInfo = a->baseStats;
    c->gItems = a->items;
    c->itemNameLen = 14;
    if (a->bagPockets && a->saveBlock2Ptr) {
        static const uint8_t FIRERED[5] = { PD_POCKET_ITEMS, PD_POCKET_KEY, PD_POCKET_BALLS, PD_POCKET_TMHM, PD_POCKET_BERRIES };
        static const uint8_t EMERALD[5] = { PD_POCKET_ITEMS, PD_POCKET_BALLS, PD_POCKET_TMHM, PD_POCKET_BERRIES, PD_POCKET_KEY };
        c->saveBlock2Ptr = a->saveBlock2Ptr;
        c->encryptionKeyOff = a->encryptionKeyOff;
        c->bagPockets = a->bagPockets;
        c->bagCount = 5;
        memcpy(c->bagOrder, a->engine == PD_AUTO_EMERALD ? EMERALD : FIRERED, 5);
    }
    // (A ninth ROM takes the oldest slot; the old one's tables stay allocated, as a game may still be showing them.)
    cache[next] = b;
    next = (next + 1) % 8;
    return c;
}

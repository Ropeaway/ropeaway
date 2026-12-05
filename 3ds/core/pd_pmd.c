// SPDX-License-Identifier: GPL-3.0-or-later
// Mystery Dungeon: Red Rescue Team's reader and faces (pd_pmd.h), ported from upstream's PmdReader.kt and PmdArt.kt.
//
// Gotcha (upstream's): pmd-red's offset comments in struct Dungeon run 0x800 high past `tiles` (its Tile is 0x18 bytes):
// the stairs are +0xE21C, not the +0xEA1C the comment says. Every offset here was checked against RAM upstream.
#include "pd_pmd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_tr.h"

// The US cart's EWRAM_INIT pointers (pokemon.o, items.o, rescue_team_info.o, play_time.o; run_dungeon.o's gDungeon;
// gUnknown_203B490 the mailbox, Pelipper's board and the Job List) and the European cart's, found upstream by the US
// code around their literal uses.
struct globals { uint32_t dungeon, mail, recruited, inventory, teamInfo, playTime; };
static const struct globals US = { 0x0203B418, 0x0203B490, 0x0203B45C, 0x0203B460, 0x0203B464, 0x0203B47C };
static const struct globals EU = { 0x0203D580, 0x0203E520, 0x0203D704, 0x0203E4A0, 0x0203E4AC, 0x0203E50C };

// struct Pokemon (0x58 bytes) and RecruitedMon.
#define MON_SIZE 0x58
#define TEAM_OFF 0x8F88         // RecruitedMon.team[4]: the team out of a dungeon
#define DUNGEON_TEAM_OFF 0x8DF8 // RecruitedMon.dungeonTeam[4] (DungeonMon, 0x64 bytes): names in a dungeon
#define DUNGEON_MON_SIZE 0x64
// struct Dungeon.
#define D_LOCATION 0x644 // unk644.dungeonLocation: {u8 id, u8 floor}
#define D_TILES 0x3A18   // Tile tiles[32][56], 0x18 bytes each
#define TILE_SIZE 0x18
#define D_STAIRS 0xE21C  // stairsSpawn (DungeonPos)
#define D_TEAM 0x1357C   // Entity *teamPokemon[4]
#define ENTITY_INFO 0x70 // Entity.info (EntityInfo *)
#define INFO_SIZE 0x148
// TeamInventory.
#define INVENTORY_BYTES 0x268
#define MONEY_OFF 0x260
#define SAVINGS_OFF 0x264

bool pd_pmd_known(const char* sha1, bool* europe) {
    static const struct { const char* sha1; bool europe; } BUILDS[] = {
        {"9f4cfc5b5f4859d17169a485462e977c7aac2b89", false}, // pret/pmd-red's build (its red.sha1): the US cart
        {"33b2c7518d30a2194444db0342c444d516f45068", false}, // ... as mGBA reads it with an RTC
        {"afee3b060dd5fd4a68afb1b003456aef3a2af073", true},  // the European cart (En / Fr / De / Es / It)
        {"77e101d671ac194256c0654288934e7b22010656", true},
    };
    for (size_t i = 0; sha1 && i < sizeof BUILDS / sizeof *BUILDS; i++)
        if (!strcmp(BUILDS[i].sha1, sha1)) {
            if (europe) *europe = BUILDS[i].europe;
            return true;
        }
    return false;
}

static uint32_t le(const uint8_t* b, int n) {
    uint32_t v = 0;
    for (int i = n - 1; i >= 0; i--) v = v << 8 | b[i];
    return v;
}
static int s16(const uint8_t* b) { return (int16_t) le(b, 2); }

static bool ewram(uint32_t p) { return p >= 0x02000000 && p < 0x02040000; }

static uint32_t ptr(pd_read_fn read, void* ctx, uint32_t at) {
    uint8_t b[4];
    if (!read(ctx, at, b, 4)) return 0;
    uint32_t p = le(b, 4);
    return ewram(p) ? p : 0;
}

// The game's text (Latin-1, up to the first 0) as UTF-8.
static void text(const uint8_t* b, int len, char* out, size_t size) {
    size_t n = 0;
    for (int i = 0; i < len && b[i] && n + 3 < size; i++) {
        uint8_t c = b[i];
        if (c < 0x80) out[n++] = (char) (c < 0x20 ? ' ' : c);
        else {
            out[n++] = (char) (0xC0 | c >> 6);
            out[n++] = (char) (0x80 | (c & 0x3F));
        }
    }
    out[n] = 0;
}

static void moves(const uint8_t* b, struct pd_pmd_member* m) {
    for (int k = 0; k < 4; k++) {
        const uint8_t* mv = b + k * 8;
        m->moves[k] = mv[0] & 1 ? (int) le(mv + 2, 2) : 0;
        m->pp[k] = m->moves[k] ? mv[4] : 0;
    }
}

// A struct Pokemon (the team out of a dungeon); false for an empty slot. HP is full there: the game keeps no current HP.
static bool town_member(const uint8_t* b, struct pd_pmd_member* m) {
    memset(m, 0, sizeof *m);
    if (!(le(b, 2) & 1)) return false;
    m->species = s16(b + 0x08);
    if (m->species <= 0) return false;
    m->level = b[3];
    m->hp = m->maxHp = s16(b + 0x16);
    m->iq = s16(b + 0x14);
    m->exp = le(b + 0x1C, 4);
    m->held = b[0x28];
    moves(b + 0x2C, m);
    text(b + 0x4C, 10, m->name, sizeof m->name);
    return true;
}

// An EntityInfo (a team member on the floor).
static bool floor_member(const uint8_t* info, struct pd_pmd_member* m) {
    memset(m, 0, sizeof *m);
    m->species = s16(info + 0x02);
    if (m->species <= 0) return false;
    m->level = info[0x09];
    m->iq = s16(info + 0x0C);
    m->hp = s16(info + 0x0E);
    if (m->hp < 0) m->hp = 0;
    m->maxHp = s16(info + 0x10);
    m->exp = le(info + 0x18, 4);
    m->held = info[0x60] & 1 ? info[0x62] : 0;
    moves(info + 0x118, m);
    // A FixedPoint belly: its whole part (the low halfword).
    m->hasBelly = true;
    m->belly = s16(info + 0x13C);
    m->bellyMax = s16(info + 0x140);
    return true;
}

// Red's jobs (code_80958E8.h's WonderMail, 0x14 bytes: mailType 0 = empty; missionType; its DungeonLocation at +4;
// client / target species +0xC / +0xE; targetItem +0x10; rewardType +0x11; itemReward +0x12).
static int jobs(pd_read_fn read, void* ctx, uint32_t at, struct pd_pmd_job* out) {
    uint8_t raw[8 * 0x14];
    if (!read(ctx, at, raw, sizeof raw)) return 0;
    int n = 0;
    for (int k = 0; k < 8; k++) {
        const uint8_t* r = raw + k * 0x14;
        if (!r[0]) continue;
        struct pd_pmd_job* j = &out[n++];
        j->kind = r[1] <= 4 ? r[1] : PD_PMD_SPECIAL;
        switch (r[0x11]) {
        case 0: case 5: j->reward = PD_PMD_MONEY; break;
        case 1: case 6: j->reward = PD_PMD_MONEY_EXTRA; break;
        case 2: case 7: j->reward = PD_PMD_ITEM; break;
        case 3: case 8: j->reward = PD_PMD_ITEM_EXTRA; break;
        case 9: j->reward = PD_PMD_FRIEND_AREA; break;
        default: j->reward = PD_PMD_OTHER; break;
        }
        j->client = s16(r + 0x0C);
        j->target = s16(r + 0x0E);
        j->dungeon = r[4];
        j->floor = r[5];
        j->item = j->kind == PD_PMD_FIND_ITEM || j->kind == PD_PMD_DELIVER_ITEM ? r[0x10] : 0;
        // Money + ?? keeps its item a surprise in the game: so here.
        j->rewardItem = j->reward == PD_PMD_ITEM || j->reward == PD_PMD_ITEM_EXTRA ? r[0x12] : 0;
    }
    return n;
}

// The floor's tiles as the team has seen them (a tile's visibility: VISITED 2, REVEALED 1; its terrain: NORMAL 1,
// SECONDARY 2 = water / lava).
static void floor_map(pd_read_fn read, void* ctx, uint32_t dungeon, uint8_t* map) {
    static uint8_t raw[PD_PMD_MAP_W * PD_PMD_MAP_H * TILE_SIZE];
    memset(map, PD_PMD_UNSEEN, PD_PMD_MAP_W * PD_PMD_MAP_H);
    if (!read(ctx, dungeon + D_TILES, raw, sizeof raw)) return;
    for (int i = 0; i < PD_PMD_MAP_W * PD_PMD_MAP_H; i++) {
        const uint8_t* t = raw + i * TILE_SIZE;
        int terrain = t[0] & 3, seen = t[4] & 3;
        map[i] = !terrain ? PD_PMD_UNSEEN
                 : seen & 2 ? (terrain & 1 ? PD_PMD_FLOOR : PD_PMD_LIQUID)
                 : seen & 1 ? PD_PMD_REVEALED
                            : PD_PMD_UNSEEN;
    }
}

bool pd_pmd_read(struct pd_pmd_state* s, bool europe, pd_read_fn read, void* ctx) {
    memset(s, 0, sizeof *s);
    s->dungeon = -1;
    s->leader = -1;
    const struct globals* g = europe ? &EU : &US;
    uint32_t recruited = ptr(read, ctx, g->recruited), inventory = ptr(read, ctx, g->inventory);
    uint32_t teamInfo = ptr(read, ctx, g->teamInfo), playTime = ptr(read, ctx, g->playTime);
    uint32_t dungeon = ptr(read, ctx, g->dungeon), mail = ptr(read, ctx, g->mail);
    if (!recruited || !inventory || !teamInfo) return false;

    if (dungeon) {
        uint8_t loc[2], st[4], team[PD_PMD_TEAM * 4], names[PD_PMD_TEAM * DUNGEON_MON_SIZE];
        if (read(ctx, dungeon + D_LOCATION, loc, 2)) {
            s->dungeon = loc[0];
            s->floor = loc[1];
        }
        if (read(ctx, dungeon + D_STAIRS, st, 4)) {
            s->hasStairs = true;
            s->stairsX = s16(st);
            s->stairsY = s16(st + 2);
        }
        bool named = read(ctx, recruited + DUNGEON_TEAM_OFF, names, sizeof names);
        floor_map(read, ctx, dungeon, s->map);
        if (read(ctx, dungeon + D_TEAM, team, sizeof team)) {
            for (int i = 0; i < PD_PMD_TEAM; i++) {
                uint32_t entity = le(team + i * 4, 4);
                uint8_t e[8], info[INFO_SIZE];
                if (!ewram(entity) || !read(ctx, entity, e, 8) || le(e, 4) != 1) continue; // ENTITY_MONSTER
                uint32_t infoAt = ptr(read, ctx, entity + ENTITY_INFO);
                if (!infoAt || !read(ctx, infoAt, info, sizeof info)) continue;
                struct pd_pmd_member* m = &s->team[s->count];
                if (!floor_member(info, m)) continue;
                // DungeonMon's name; its teamIndex says which.
                int idx = info[0x0A];
                if (named && idx < PD_PMD_TEAM) text(names + idx * DUNGEON_MON_SIZE + 0x58, 10, m->name, sizeof m->name);
                s->spotX[s->count] = s16(e + 4);
                s->spotY[s->count] = s16(e + 6);
                if (info[0x07]) s->leader = s->count;
                s->count++;
            }
        }
    } else {
        uint8_t raw[PD_PMD_TEAM * MON_SIZE];
        if (read(ctx, recruited + TEAM_OFF, raw, sizeof raw))
            for (int i = 0; i < PD_PMD_TEAM; i++)
                if (town_member(raw + i * MON_SIZE, &s->team[s->count])) s->count++;
    }

    uint8_t inv[INVENTORY_BYTES];
    if (read(ctx, inventory, inv, sizeof inv)) {
        for (int i = 0; i < PD_PMD_RED_ITEMS; i++) {
            const uint8_t* it = inv + i * 4;
            if (!(it[0] & 1) || !it[2]) continue;
            s->items[s->itemCount].id = it[2];
            s->items[s->itemCount].count = it[1] ? it[1] : 1;
            s->itemCount++;
        }
        s->money = le(inv + MONEY_OFF, 4);
        s->savings = le(inv + SAVINGS_OFF, 4);
    }
    uint8_t info[0x10];
    if (read(ctx, teamInfo, info, sizeof info)) {
        text(info, 10, s->teamName, sizeof s->teamName);
        s->rankPoints = (int) le(info + 0x0C, 4);
        s->hasRank = true;
    }
    s->itemCap = PD_PMD_RED_ITEMS;
    uint8_t t[6];
    if (playTime && read(ctx, playTime, t, sizeof t)) s->playSeconds = (uint32_t) s16(t) * 3600 + t[2] * 60u + t[3];
    if (mail) {
        s->jobCount = jobs(read, ctx, mail + 0xF0, s->jobs);
        s->boardCount = jobs(read, ctx, mail + 0x50, s->board);
    }
    s->valid = true;
    return true;
}

// ---- Explorers of Sky / Time / Darkness ----

// One Explorers game's addresses (main RAM) and struct offsets (struct dungeon d*, struct monster mon*), upstream's
// PmdExplorersLayout.
struct explorers {
    uint32_t dungeonPtr, teamTablePtr, bagItemsPtr, money, moneyStored, playSeconds, teamName, missionsPtr;
    int rosterOff, memberLevel, dId, dTilePtrs, dActive;
    int monIndex;
    bool monIndexWide;
    int monIq, monHp, monMaxHp, monHpBoost, monExp, monHeld, monMoves, monBelly, monBellyMax;
};
// Sky (US "C2SE"): pmdsky-debug's US symbols and structs, each checked upstream against headless dumps.
static const struct explorers SKY = {
    0x02353538, 0x020B0A48, 0x022A3BA8, 0x022A4BB8, 0x022A4BC4, 0x022AB694, 0x022AB918, 0x020B0A60 + 0x18,
    0x936C, 0x02, 0x748, 0xD2E4, 0x12B28 + 0x50,
    0x0C, true,
    0x0E, 0x10, 0x12, 0x16, 0x20, 0x62, 0x124, 0x146, 0x14A,
};
// Time ("YFTE"): Sky's engine a build earlier, found upstream in headless dumps; its jobs aren't read yet.
#define TD_OFFSETS 0xA3E8, 0x03, 0x740, 0xD06C, 0x12894 + 0x50, 0x0B, false, 0x0C, 0x0E, 0x10, 0x14, 0x1C, 0x5E, 0x11C, 0x13E, 0x142
static const struct explorers TIME = { 0x0234F8BC, 0x020A7BB8, 0x0229B148, 0x0229C120, 0x0229C128, 0x022A2BE8, 0x022A2E2C, 0, TD_OFFSETS };
// Darkness ("YFYE"): Time's code with its statics moved.
static const struct explorers DARKNESS = { 0x0234F81C, 0x020A7AF8, 0x0229B088, 0x0229C060, 0x0229C068, 0x022A2B28, 0x022A2D6C, 0, TD_OFFSETS };
// The European carts ("YFTP" / "YFYP", five languages' text): every static moved, the structs the US carts'.
static const struct explorers TIME_EU = { 0x023530BC, 0x020A92AC, 0x0229C848, 0x0229D820, 0x0229D828, 0x022A5EEC, 0x022A6130, 0, TD_OFFSETS };
static const struct explorers DARKNESS_EU = { 0x02352FFC, 0x020A91EC, 0x0229C788, 0x0229D760, 0x0229D768, 0x022A5E2C, 0x022A6070, 0, TD_OFFSETS };
#undef TD_OFFSETS

#define MEMBER_SIZE 104 // struct team_member
#define BAG_SLOT 6      // struct item: {flags, held_by, quantity u16, id u16}
#define EX_ENTITY_INFO 0xB4
#define EX_ENTITY_SIZE 184
#define EX_INFO_SIZE 0x150
#define EX_ACTIVE 20 // entity_table.header.active_monster_ptrs, null-ended

enum pd_pmd_game pd_pmd_explorers_cart(const char code[4], int revision, bool* europe) {
    static const struct { char code[5]; enum pd_pmd_game game; bool europe; } CARTS[] = {
        {"C2SE", PD_PMD_SKY, false}, {"YFTE", PD_PMD_TIME, false}, {"YFYE", PD_PMD_DARKNESS, false},
        {"YFTP", PD_PMD_TIME, true}, {"YFYP", PD_PMD_DARKNESS, true},
    };
    if (europe) *europe = false;
    if (!code || revision != 0) return PD_PMD_RED;
    for (size_t i = 0; i < sizeof CARTS / sizeof *CARTS; i++)
        if (!memcmp(code, CARTS[i].code, 4)) {
            if (europe) *europe = CARTS[i].europe;
            return CARTS[i].game;
        }
    return PD_PMD_RED;
}

static bool main_ram(uint32_t p) { return p >= 0x02000000 && p < 0x02400000; }

static uint32_t ex_ptr(pd_read_fn read, void* ctx, uint32_t at) {
    uint8_t b[4];
    if (!read(ctx, at, b, 4)) return 0;
    uint32_t p = le(b, 4);
    return main_ram(p) ? p : 0;
}

// A struct move list (8 bytes each: f_exists bit 0, the id at +4, PP at +6).
static void ex_moves(const uint8_t* b, struct pd_pmd_member* m) {
    for (int k = 0; k < 4; k++) {
        const uint8_t* mv = b + k * 8;
        m->moves[k] = mv[0] & 1 ? (int) le(mv + 4, 2) : 0;
        m->pp[k] = m->moves[k] ? mv[6] : 0;
    }
}
static int ex_item(const uint8_t* b) { return b[0] & 1 ? (int) le(b + 4, 2) : 0; }

// Eight missions from at (pmdsky-debug's struct mission, 0x20 bytes: status +0 (0 = an empty slot), type +1, dungeon /
// floor +4 / +5, client / target +0xE / +0x10, the item wanted +0x14, reward type +0x16, the reward's item +0x18).
static int ex_jobs(pd_read_fn read, void* ctx, uint32_t at, struct pd_pmd_job* out) {
    static const uint8_t KIND[13] = { PD_PMD_RESCUE_CLIENT, PD_PMD_RESCUE_TARGET, PD_PMD_ESCORT, PD_PMD_EXPLORE, PD_PMD_EXPLORE,
                                      PD_PMD_EXPLORE, PD_PMD_FIND_ITEM, PD_PMD_DELIVER_ITEM, PD_PMD_SEARCH, PD_PMD_OUTLAW_ITEM,
                                      PD_PMD_OUTLAW, PD_PMD_CHALLENGE, PD_PMD_TREASURE };
    uint8_t raw[PD_PMD_JOBS * 0x20];
    if (!read(ctx, at, raw, sizeof raw)) return 0;
    int n = 0;
    for (int k = 0; k < PD_PMD_JOBS; k++) {
        const uint8_t* r = raw + k * 0x20;
        if (!r[0]) continue;
        struct pd_pmd_job* j = &out[n++];
        j->kind = r[1] < 13 ? KIND[r[1]] : PD_PMD_SPECIAL;
        // Money / item / either + ??; the hidden ones (an exclusive item, hidden money, an egg or a recruit) read "??".
        j->reward = r[0x16] == 0 ? PD_PMD_MONEY : r[0x16] == 1 ? PD_PMD_MONEY_EXTRA : r[0x16] == 2 ? PD_PMD_ITEM
                    : r[0x16] == 3 ? PD_PMD_ITEM_EXTRA : PD_PMD_OTHER;
        j->client = s16(r + 0x0E);
        j->target = s16(r + 0x10);
        j->dungeon = r[4];
        j->floor = r[5];
        j->item = j->kind == PD_PMD_FIND_ITEM || j->kind == PD_PMD_DELIVER_ITEM || j->kind == PD_PMD_OUTLAW_ITEM ? s16(r + 0x14) : 0;
        j->rewardItem = j->reward == PD_PMD_ITEM || j->reward == PD_PMD_ITEM_EXTRA ? s16(r + 0x18) : 0;
    }
    return n;
}

// The floor's tiles as the team has seen them, through the dungeon's tile pointers (a tile: terrain flags u16, its
// visibility u16 at +2; terrain bit 0x200 = the stairs).
static void ex_floor(struct pd_pmd_state* s, pd_read_fn read, void* ctx, uint32_t ptrs) {
    static uint8_t raw[PD_PMD_MAP_W * PD_PMD_MAP_H * 4];
    memset(s->map, PD_PMD_UNSEEN, sizeof s->map);
    if (!read(ctx, ptrs, raw, sizeof raw)) return;
    for (int i = 0; i < PD_PMD_MAP_W * PD_PMD_MAP_H; i++) {
        uint32_t at = le(raw + i * 4, 4);
        uint8_t t[4];
        if (!main_ram(at) || !read(ctx, at, t, 4)) continue;
        int terrain = (int) le(t, 2), seen = (int) le(t + 2, 2) & 3;
        if (terrain & 0x200) {
            s->hasStairs = true;
            s->stairsX = i % PD_PMD_MAP_W;
            s->stairsY = i / PD_PMD_MAP_W;
        }
        s->map[i] = !(terrain & 3) ? PD_PMD_UNSEEN
                    : seen & 2      ? (terrain & 1 ? PD_PMD_FLOOR : PD_PMD_LIQUID)
                    : seen & 1      ? PD_PMD_REVEALED
                                    : PD_PMD_UNSEEN;
    }
}

bool pd_pmd_read_explorers(struct pd_pmd_state* s, enum pd_pmd_game game, bool europe, pd_read_fn read, void* ctx) {
    memset(s, 0, sizeof *s);
    s->dungeon = -1;
    s->leader = -1;
    s->itemCap = PD_PMD_ITEMS;
    const struct explorers* l = game == PD_PMD_SKY ? &SKY : game == PD_PMD_DARKNESS ? (europe ? &DARKNESS_EU : &DARKNESS)
                                : game == PD_PMD_TIME ? (europe ? &TIME_EU : &TIME) : NULL;
    if (!l) return false;
    uint32_t table = ex_ptr(read, ctx, l->teamTablePtr), bag = ex_ptr(read, ctx, l->bagItemsPtr);
    if (!table || !bag) return false;
    static uint8_t roster[PD_PMD_TEAM * MEMBER_SIZE];
    bool named = read(ctx, table + (uint32_t) l->rosterOff, roster, sizeof roster);
    uint32_t dungeon = ex_ptr(read, ctx, l->dungeonPtr);

    if (dungeon) {
        uint8_t loc[2], active[EX_ACTIVE * 4];
        if (read(ctx, dungeon + (uint32_t) l->dId, loc, 2)) {
            s->dungeon = loc[0];
            s->floor = loc[1];
        }
        ex_floor(s, read, ctx, dungeon + (uint32_t) l->dTilePtrs);
        int order[PD_PMD_TEAM];
        if (read(ctx, dungeon + (uint32_t) l->dActive, active, sizeof active))
            for (int k = 0; k < EX_ACTIVE && s->count < PD_PMD_TEAM; k++) {
                uint32_t at = le(active + k * 4, 4);
                if (!main_ram(at)) break;
                static uint8_t e[EX_ENTITY_SIZE], info[EX_INFO_SIZE];
                if (!read(ctx, at, e, sizeof e) || le(e, 4) != 1) continue; // ENTITY_MONSTER
                uint32_t infoAt = le(e + EX_ENTITY_INFO, 4);
                if (!main_ram(infoAt) || !read(ctx, infoAt, info, sizeof info)) continue;
                if (info[0x06]) continue; // is_not_team_member: a foe or an ally on loan
                struct pd_pmd_member m;
                memset(&m, 0, sizeof m);
                m.species = (int) le(info + 0x02, 2);
                if (m.species <= 0) continue;
                int index = l->monIndexWide ? s16(info + l->monIndex) : info[l->monIndex];
                if (named && index >= 0 && index < PD_PMD_TEAM) text(roster + index * MEMBER_SIZE + 0x5E, 10, m.name, sizeof m.name);
                m.level = info[0x0A];
                m.hp = s16(info + l->monHp);
                if (m.hp < 0) m.hp = 0;
                m.maxHp = s16(info + l->monMaxHp) + s16(info + l->monHpBoost);
                m.iq = s16(info + l->monIq);
                m.exp = le(info + l->monExp, 4);
                m.held = ex_item(info + l->monHeld);
                ex_moves(info + l->monMoves, &m);
                m.hasBelly = true;
                m.belly = s16(info + l->monBelly);
                m.bellyMax = s16(info + l->monBellyMax);
                // In the team's own order (its index), as the game's menus list them.
                int at_ = s->count;
                while (at_ > 0 && order[at_ - 1] > index) {
                    s->team[at_] = s->team[at_ - 1];
                    s->spotX[at_] = s->spotX[at_ - 1];
                    s->spotY[at_] = s->spotY[at_ - 1];
                    order[at_] = order[at_ - 1];
                    if (s->leader == at_ - 1) s->leader = at_;
                    at_--;
                }
                s->team[at_] = m;
                order[at_] = index;
                s->spotX[at_] = s16(e + 4);
                s->spotY[at_] = s16(e + 6);
                if (info[0x07]) s->leader = at_;
                s->count++;
            }
    } else if (named) {
        for (int i = 0; i < PD_PMD_TEAM; i++) {
            const uint8_t* b = roster + i * MEMBER_SIZE;
            struct pd_pmd_member* m = &s->team[s->count];
            memset(m, 0, sizeof *m);
            if (!(b[0] & 1)) continue;
            m->species = (int) le(b + 0x0C, 2);
            if (m->species <= 0) continue;
            m->level = b[l->memberLevel];
            m->hp = (int) le(b + 0x0E, 2);
            m->maxHp = (int) le(b + 0x10, 2);
            m->iq = (int) le(b + 0x06, 2);
            m->exp = le(b + 0x18, 4);
            m->held = ex_item(b + 0x3E);
            ex_moves(b + 0x1C, m);
            text(b + 0x5E, 10, m->name, sizeof m->name);
            s->count++;
        }
    }

    static uint8_t items[PD_PMD_ITEMS * BAG_SLOT];
    if (read(ctx, bag, items, sizeof items))
        for (int i = 0; i < PD_PMD_ITEMS; i++) {
            const uint8_t* it = items + i * BAG_SLOT;
            int id = (int) le(it + 4, 2), n = (int) le(it + 2, 2);
            if (!(it[0] & 1) || id <= 0) continue;
            s->items[s->itemCount].id = id;
            s->items[s->itemCount].count = n > 0 ? n : 1;
            s->itemCount++;
        }
    uint8_t b[10];
    if (read(ctx, l->money, b, 4)) s->money = le(b, 4);
    if (read(ctx, l->moneyStored, b, 4)) s->savings = le(b, 4);
    if (read(ctx, l->playSeconds, b, 4)) s->playSeconds = le(b, 4);
    if (read(ctx, l->teamName, b, 10)) text(b, 10, s->teamName, sizeof s->teamName);
    // Sky's missions: the Job List at +0x100, the Job Bulletin Board at +0, the Outlaw Notice Board at +0x200.
    uint32_t missions = l->missionsPtr ? ex_ptr(read, ctx, l->missionsPtr) : 0;
    if (missions) {
        s->jobCount = ex_jobs(read, ctx, missions + 0x100, s->jobs);
        s->boardCount = ex_jobs(read, ctx, missions, s->board);
        s->outlawCount = ex_jobs(read, ctx, missions + 0x200, s->outlaws);
        s->hasOutlaws = true;
    }
    s->valid = true;
    return true;
}

// ---- Names ----

static const struct pd_pmd_names* names = &pd_pmd_red_names;

void pd_pmd_set_game(enum pd_pmd_game game, bool europe) {
    names = game == PD_PMD_SKY                                ? &pd_pmd_sky_names
            : game == PD_PMD_TIME || game == PD_PMD_DARKNESS ? (europe ? &pd_pmd_td_europe_names : &pd_pmd_td_names)
                                                              : &pd_pmd_red_names;
}

const char* pd_pmd_species(int id) {
    return id > 0 && id < names->speciesCount && names->species[id] ? names->species[id] : "";
}
const char* pd_pmd_item(int id) { return id > 0 && id < names->itemCount && names->items[id] ? names->items[id] : ""; }
const char* pd_pmd_move(int id) { return id > 0 && id < names->moveCount && names->moves[id] ? names->moves[id] : ""; }
int pd_pmd_move_pp(int id) { return id > 0 && id < names->moveCount ? names->pps[id] : 0; }

void pd_pmd_floor_name(int dungeon, int floor, char* out, size_t size) {
    const char* name = dungeon >= 0 && dungeon < names->dungeonCount ? names->dungeons[dungeon] : NULL;
    if (!name) {
        snprintf(out, size, "%s", "");
        return;
    }
    bool up = false;
    for (int i = 0; i < names->upCount; i++) up |= names->up[i] == dungeon;
    snprintf(out, size, up ? "%s %dF" : "%s B%dF", name, floor);
}

void pd_pmd_job_asks(const struct pd_pmd_job* j, char* out, size_t size) {
    switch (j->kind) {
    case PD_PMD_RESCUE_CLIENT: pd_trf(out, size, "Rescue {0}", pd_pmd_species(j->client), NULL, NULL, NULL); break;
    case PD_PMD_RESCUE_TARGET: pd_trf(out, size, "Rescue {0}", pd_pmd_species(j->target), NULL, NULL, NULL); break;
    case PD_PMD_ESCORT: pd_trf(out, size, "Escort to {0}", pd_pmd_species(j->target), NULL, NULL, NULL); break;
    case PD_PMD_FIND_ITEM: pd_trf(out, size, "Find {0}", pd_pmd_item(j->item), NULL, NULL, NULL); break;
    case PD_PMD_DELIVER_ITEM: pd_trf(out, size, "Deliver {0}", pd_pmd_item(j->item), NULL, NULL, NULL); break;
    case PD_PMD_EXPLORE: pd_trf(out, size, "Explore with {0}", pd_pmd_species(j->client), NULL, NULL, NULL); break;
    case PD_PMD_SEARCH: pd_trf(out, size, "Find {0}", pd_pmd_species(j->target), NULL, NULL, NULL); break;
    case PD_PMD_OUTLAW: pd_trf(out, size, "Arrest {0}", pd_pmd_species(j->target), NULL, NULL, NULL); break;
    case PD_PMD_OUTLAW_ITEM: pd_trf(out, size, "Get {0} back", pd_pmd_item(j->item), NULL, NULL, NULL); break;
    case PD_PMD_CHALLENGE: snprintf(out, size, "%s", pd_tr("Challenge letter")); break;
    case PD_PMD_TREASURE: snprintf(out, size, "%s", pd_tr("Treasure memo")); break;
    default: snprintf(out, size, "%s", pd_tr("Special job")); break;
    }
}

void pd_pmd_job_reward(const struct pd_pmd_job* j, char* out, size_t size) {
    switch (j->reward) {
    case PD_PMD_MONEY: snprintf(out, size, "%s", pd_tr("Money")); break;
    case PD_PMD_MONEY_EXTRA: snprintf(out, size, "%s + ??", pd_tr("Money")); break;
    case PD_PMD_ITEM: snprintf(out, size, "%s", pd_pmd_item(j->rewardItem)); break;
    case PD_PMD_ITEM_EXTRA: snprintf(out, size, "%s + ??", pd_pmd_item(j->rewardItem)); break;
    case PD_PMD_FRIEND_AREA: snprintf(out, size, "%s", pd_tr("Friend area")); break;
    default: snprintf(out, size, "??"); break;
    }
}

void pd_pmd_play_time(uint32_t seconds, char* out, size_t size) {
    snprintf(out, size, "%u:%02u:%02u", (unsigned) (seconds / 3600), (unsigned) (seconds / 60 % 60), (unsigned) (seconds % 60));
}

// ---- Faces ----

#define ROM_BASE 0x08000000u
#define MAX_FACES 512
static uint32_t* faces[MAX_FACES];

static uint32_t rom_u32(const uint8_t* rom, size_t size, size_t o) { return o + 4 <= size ? le(rom + o, 4) : 0xFFFFFFFFu; }
// A ROM pointer as an offset into the file; size (out of range) when it isn't one.
static size_t rom_off(const uint8_t* rom, size_t size, size_t o) {
    uint32_t p = rom_u32(rom, size, o);
    return p >= ROM_BASE && p - ROM_BASE < size ? p - ROM_BASE : size;
}

int pd_pmd_decompress_at(const uint8_t* src, size_t size, size_t at, uint8_t* out, size_t cap) {
    if (at + 0x12 > size) return -1;
    const uint8_t* b = src + at;
    size_t avail = size - at;
    int start;
    if (!memcmp(b, "AT4P", 4)) start = 0x12;
    else if (!memcmp(b, "AT3P", 4)) start = 0x10;
    else return -1;
    size_t length = b[5] | b[6] << 8;
    if (length > avail) return -1;
    if (b[4] == 'N') {
        if (length > cap || 7 + length > avail) return -1;
        memcpy(out, b + 7, length);
        return (int) length;
    }
    int flags[9];
    for (int n = 0; n < 9; n++) flags[n] = b[7 + n] + 3;
    size_t cur = (size_t) start, n = 0;
    int bit = 8, current = 0;
    while (cur < length) {
        if (bit == 8) {
            current = b[cur++];
            bit = 0;
            if (cur >= length) break;
        }
        if (!(current & 0x80)) {
            int command = (b[cur] >> 4) + 3;
            for (int k = 0; k < 9; k++)
                if (command == flags[k]) command = 0x1F - k;
            int c = b[cur] & 0xF, p[4];
            bool pattern = true;
            switch (command) {
            case 0x1F: p[0] = c, p[1] = c, p[2] = c, p[3] = c; break;
            case 0x1E: p[0] = c, p[1] = c + 1, p[2] = c + 1, p[3] = c + 1; break;
            case 0x1D: p[0] = c, p[1] = c - 1, p[2] = c, p[3] = c; break;
            case 0x1C: p[0] = c, p[1] = c, p[2] = c - 1, p[3] = c; break;
            case 0x1B: p[0] = c, p[1] = c, p[2] = c, p[3] = c - 1; break;
            case 0x1A: p[0] = c, p[1] = c - 1, p[2] = c - 1, p[3] = c - 1; break;
            case 0x19: p[0] = c, p[1] = c + 1, p[2] = c, p[3] = c; break;
            case 0x18: p[0] = c, p[1] = c, p[2] = c + 1, p[3] = c; break;
            case 0x17: p[0] = c, p[1] = c, p[2] = c, p[3] = c + 1; break;
            default: pattern = false; break;
            }
            if (pattern) {
                if (n + 2 > cap) return -1;
                out[n++] = (uint8_t) ((p[0] & 0xF) << 4 | (p[1] & 0xF));
                out[n++] = (uint8_t) ((p[2] & 0xF) << 4 | (p[3] & 0xF));
                cur++;
            } else {
                if (cur + 1 >= length) return -1;
                long from = ((b[cur] & 0xF) << 8) + b[cur + 1] + (long) n - 0x1000;
                cur += 2;
                for (int k = 0; k < command; k++) {
                    if (from < 0 || (size_t) from >= n || n >= cap) return -1;
                    out[n++] = out[from++];
                }
            }
        } else {
            if (n >= cap) return -1;
            out[n++] = b[cur++];
        }
        bit++;
        current = current << 1 & 0xFF;
    }
    return (int) n;
}

// A SIRO block's first portrait (the plain face): its palette (16 {r, g, b, 0x80}) and AT4PX tiles, 5 x 5 of them.
static uint32_t* portrait(const uint8_t* rom, size_t size, size_t at) {
    if (at + 8 > size || memcmp(rom + at, "SIRO", 4)) return NULL;
    size_t table = rom_off(rom, size, at + 4);
    if (table >= size) return NULL;
    size_t pal = rom_off(rom, size, table), gfx = rom_off(rom, size, table + 4);
    if (pal + 64 > size || gfx >= size) return NULL;
    uint8_t px[1024];
    if (pd_pmd_decompress_at(rom, size, gfx, px, sizeof px) < 800) return NULL;
    uint32_t* img = malloc(PD_PMD_FACE * PD_PMD_FACE * sizeof *img);
    if (!img) return NULL;
    for (int t = 0; t < 25; t++)
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                int v = px[t * 32 + y * 4 + x / 2];
                v = x & 1 ? v >> 4 : v & 0xF;
                const uint8_t* c = rom + pal + 4 * v;
                img[(t / 5 * 8 + y) * PD_PMD_FACE + t % 5 * 8 + x] = (uint32_t) c[0] << 16 | c[1] << 8 | c[2];
            }
    return img;
}

// A NUL-ended name (at most 31 letters) at a ROM pointer; false when it isn't one.
static bool cname(const uint8_t* rom, size_t size, size_t o, char out[32]) {
    for (int i = 0; i < 32; i++) {
        if (o + i >= size) return false;
        out[i] = (char) rom[o + i];
        if (!out[i]) return i > 0;
    }
    return false;
}

int pd_pmd_faces_load(const uint8_t* rom, size_t size) {
    for (int i = 0; i < MAX_FACES; i++) {
        free(faces[i]);
        faces[i] = NULL;
    }
    if (!rom || size < 16) return 0;
    // The "monster" file archive (gMonsterFileArchive: "pksdir0\0", a count and a table of {name, data} pointers):
    // kaoNNN by species id, each a SIRO block.
    static const uint8_t MAGIC[8] = { 'p', 'k', 's', 'd', 'i', 'r', '0', 0 };
    int found = 0;
    for (size_t i = 0; i + 16 <= size && !found; i++) {
        const uint8_t* p = memchr(rom + i, 'p', size - 16 - i + 1);
        if (!p) break;
        i = (size_t) (p - rom);
        if (memcmp(p, MAGIC, 8)) continue;
        uint32_t count = rom_u32(rom, size, i + 8);
        size_t entries = rom_off(rom, size, i + 12);
        if (count < 1 || count > 4999 || entries >= size || count * 8ull > size - entries) continue;
        for (uint32_t k = 0; k < count; k++) {
            char name[32];
            size_t at = rom_off(rom, size, entries + 8 * k + 4);
            if (!cname(rom, size, rom_off(rom, size, entries + 8 * k), name) || strncmp(name, "kao", 3) || at >= size) continue;
            char* end;
            long species = strtol(name + 3, &end, 10);
            if (*end || end == name + 3 || species <= 0 || species >= MAX_FACES || faces[species]) continue;
            faces[species] = portrait(rom, size, at);
            found += faces[species] != NULL;
        }
    }
    return found;
}

const uint32_t* pd_pmd_face(int species) { return species > 0 && species < MAX_FACES ? faces[species] : NULL; }

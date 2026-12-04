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
        for (int i = 0; i < PD_PMD_ITEMS; i++) {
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
    }
    uint8_t t[6];
    if (playTime && read(ctx, playTime, t, sizeof t)) s->playSeconds = (uint32_t) s16(t) * 3600 + t[2] * 60u + t[3];
    if (mail) {
        s->jobCount = jobs(read, ctx, mail + 0xF0, s->jobs);
        s->boardCount = jobs(read, ctx, mail + 0x50, s->board);
    }
    s->valid = true;
    return true;
}

const char* pd_pmd_species(int id) {
    return id > 0 && id < pd_pmd_species_count && pd_pmd_species_names[id] ? pd_pmd_species_names[id] : "";
}
const char* pd_pmd_item(int id) {
    return id > 0 && id < pd_pmd_item_count && pd_pmd_item_names[id] ? pd_pmd_item_names[id] : "";
}
const char* pd_pmd_move(int id) {
    return id > 0 && id < pd_pmd_move_count && pd_pmd_move_names[id] ? pd_pmd_move_names[id] : "";
}
int pd_pmd_move_pp(int id) { return id > 0 && id < pd_pmd_move_count ? pd_pmd_move_pps[id] : 0; }

void pd_pmd_floor_name(int dungeon, int floor, char* out, size_t size) {
    const char* name = dungeon >= 0 && dungeon < pd_pmd_dungeon_count ? pd_pmd_dungeon_names[dungeon] : NULL;
    if (!name) {
        snprintf(out, size, "%s", "");
        return;
    }
    bool up = false;
    for (int i = 0; i < pd_pmd_dungeon_up_count; i++) up |= pd_pmd_dungeon_up[i] == dungeon;
    snprintf(out, size, up ? "%s %dF" : "%s B%dF", name, floor);
}

void pd_pmd_job_asks(const struct pd_pmd_job* j, char* out, size_t size) {
    switch (j->kind) {
    case PD_PMD_RESCUE_CLIENT: pd_trf(out, size, "Rescue {0}", pd_pmd_species(j->client), NULL, NULL, NULL); break;
    case PD_PMD_RESCUE_TARGET: pd_trf(out, size, "Rescue {0}", pd_pmd_species(j->target), NULL, NULL, NULL); break;
    case PD_PMD_ESCORT: pd_trf(out, size, "Escort to {0}", pd_pmd_species(j->target), NULL, NULL, NULL); break;
    case PD_PMD_FIND_ITEM: pd_trf(out, size, "Find {0}", pd_pmd_item(j->item), NULL, NULL, NULL); break;
    case PD_PMD_DELIVER_ITEM: pd_trf(out, size, "Deliver {0}", pd_pmd_item(j->item), NULL, NULL, NULL); break;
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

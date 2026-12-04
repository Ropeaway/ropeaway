// SPDX-License-Identifier: GPL-3.0-or-later
// MISSIONS: a game's own mission log (see pd_missions.h). Upstream 1.7.0's Missions.kt (the records and the save),
// ThumbEval.kt (the story line) and RomMissionText.kt (the words), ported to C.
#include "pd_missions.h"

#include <stdio.h>
#include <string.h>

#include "pd_dex.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "pd_tables.h"

// Upstream's gamedata/gen3/records/missions*.toml, by the config each is on (its guide and wild headers). Rhythm's
// table isn't here: the desktop host doesn't run Rhythm.
static const struct pd_mis_table TABLES[] = {
    // Unbound (English, and the French / Italian / Spanish builds: the same addresses).
    { .guide = PD_GUIDE_UNBOUND, .wildHeaders = 0x08C230D8, .layout = PD_MIS_UNBOUND, .table = 0x09FB41B4, .maxCount = 84,
      .flagsAddr = 0x0203B174, .flagsFirst = 0x900, .flagsCount = 0x1000, .varsAddr = 0x0203B374, .varsFirst = 0x5000,
      .varsCount = 0x200, .lowFlagsOff = 0xEE0, .lowVarsOff = 0x1000, .gameStatsOff = 0x1200, .caughtOff = 0x38D,
      .rivalNameOff = 0x3A4C, .remainingText = 0x09F560BE, .rewardText = 0x09F560DA, .storyFn = 0x09EBF831,
      .varGet = 0x0806E569, .flagGet = 0x0806E6D1 },
    // Odyssey v4.1.1's side quests.
    { .guide = PD_GUIDE_ODYSSEY, .wildHeaders = 0x092C5540, .layout = PD_MIS_FLAG_QUESTS, .table = 0x09FC3E30,
      .maxCount = 38, .flagsAddr = 0x0202652C, .flagsFirst = 0x900, .flagsCount = 0x1000, .lowFlagsOff = 0xEE0 },
    // Lazarus v2.0 and Super Mariomon's builds: the expansion quest menu.
    { .guide = PD_GUIDE_LAZARUS, .wildHeaders = 0x08E67010, .layout = PD_MIS_QUEST_MENU, .table = 0x08CE0B8C,
      .maxCount = 68, .rewardText = 0x08CE0838, .questBitsOff = 0xF31, .subBitsOff = 0xF5E },
    { .guide = PD_GUIDE_MARIOMON, .wildHeaders = 0x087CBEC4, .layout = PD_MIS_QUEST_MENU, .table = 0x08E98A4C,
      .maxCount = 30, .rewardText = 0x08E98545, .questBitsOff = 0xF44, .subBitsOff = 0xF58 }, // v1.5.2
    { .guide = PD_GUIDE_MARIOMON, .wildHeaders = 0x087CBA10, .layout = PD_MIS_QUEST_MENU, .table = 0x08E985A4,
      .maxCount = 30, .rewardText = 0x08E9809D, .questBitsOff = 0xF44, .subBitsOff = 0xF58 }, // v1.5.1
    { .guide = PD_GUIDE_MARIOMON, .wildHeaders = 0x087AF0C8, .layout = PD_MIS_QUEST_MENU, .table = 0x08E74BC8,
      .maxCount = 30, .rewardText = 0x08E745E9, .questBitsOff = 0xF44, .subBitsOff = 0xF58 }, // v1.3
    { .guide = PD_GUIDE_MARIOMON, .wildHeaders = 0x087AF0E4, .layout = PD_MIS_QUEST_MENU, .table = 0x08E74BC0,
      .maxCount = 30, .rewardText = 0x08E745E1, .questBitsOff = 0xF44, .subBitsOff = 0xF58 }, // v1.2.2
    { .guide = PD_GUIDE_MARIOMON, .wildHeaders = 0x087AF104, .layout = PD_MIS_QUEST_MENU, .table = 0x08E74BE0,
      .maxCount = 30, .rewardText = 0x08E74601, .questBitsOff = 0xF44, .subBitsOff = 0xF58 }, // v1.2.1
};

#define QUEST_RECORD 28
#define SUB_RECORD 24
#define FLAG_RECORD 16
#define LOW_FLAG_BYTES 0x120
#define LOW_VAR_COUNT 0x100
#define GAME_STAT_COUNT 64
#define CAUGHT_BYTES 125
#define NAME_BYTES 8
#define SUB_BIT_BYTES 32
#define MAX_TEXT 320
#define ITEM_POOL 1024
#define STAGE_POOL 1024

static uint16_t u16(const uint8_t* b) { return (uint16_t) (b[0] | b[1] << 8); }
static uint32_t u32(const uint8_t* b) { return (uint32_t) b[0] | (uint32_t) b[1] << 8 | (uint32_t) b[2] << 16 | (uint32_t) b[3] << 24; }
static bool in_rom(uint32_t a) { return a >= 0x08000000u && a < 0x0A000000u; }
static bool in_ram(uint32_t a) { return a >= 0x02000000u && a < 0x04000000u; }

// ---------------------------------------------------------------------------------------------------------------------
// The ROM's records, read once a ROM (upstream's MissionLogs.rom).

static struct {
    unsigned romId;
    const struct pd_mis_table* t;
    bool ok;
    int count;
    struct pd_mis_record rec[PD_MIS_MAX];
    struct pd_mis_item items[ITEM_POOL];
    int itemCount;
    uint32_t stages[STAGE_POOL];
    int stageCount;
} rom;

static void read_unbound(const struct pd_game* g, const struct pd_mis_table* t) {
    const uint8_t* head = pd_rom_at(g, t->table, (size_t) t->maxCount * 4);
    if (!head) return;
    for (int i = 0; i < t->maxCount && i < PD_MIS_MAX; i++) {
        uint32_t p = u32(head + i * 4);
        const uint8_t* b = in_rom(p) ? pd_rom_at(g, p, 16) : NULL;
        if (!b) break;
        struct pd_mis_record* r = &rom.rec[rom.count++];
        memset(r, 0, sizeof *r);
        r->name = u32(b);
        r->variable = u16(b + 4);
        r->activeAt = b[6], r->rewardAt = b[7], r->doneAt = b[8];
        r->mapsec = b[10], r->kind = b[11];
        r->data = u32(b + 12);
        r->unlockFlag = r->doneFlag = -1;
        if (r->kind == PD_MIS_CHECKLIST && in_rom(r->data)) {
            r->itemFirst = rom.itemCount;
            for (uint32_t at = r->data + 4; r->itemCount < PD_MIS_ITEMS && rom.itemCount < ITEM_POOL; at += 16) {
                const uint8_t* e = pd_rom_at(g, at, 16);
                if (!e || !in_rom(u32(e + 4))) break;
                struct pd_mis_item* it = &rom.items[rom.itemCount++];
                it->name = u32(e), it->text = u32(e + 4), it->key = u16(e + 8), it->icon = u16(e + 10);
                it->iconIsSpecies = e[14] != 0, it->keyIsSpecies = e[15] != 0;
                r->itemCount++;
            }
        } else if (r->kind == PD_MIS_STAGES && in_rom(r->data)) {
            int n = r->doneAt + 1 < PD_MIS_ITEMS ? r->doneAt + 1 : PD_MIS_ITEMS;
            const uint8_t* s = pd_rom_at(g, r->data, (size_t) n * 4);
            r->stageFirst = rom.stageCount;
            for (int k = 0; s && k < n && rom.stageCount < STAGE_POOL && in_rom(u32(s + k * 4)); k++) {
                rom.stages[rom.stageCount++] = u32(s + k * 4);
                r->stageCount++;
            }
        }
    }
}

static void read_quest_menu(const struct pd_game* g, const struct pd_mis_table* t) {
    const uint8_t* head = pd_rom_at(g, t->table, (size_t) t->maxCount * QUEST_RECORD);
    if (!head) return;
    for (int i = 0; i < t->maxCount && i < PD_MIS_MAX; i++) {
        const uint8_t* o = head + i * QUEST_RECORD;
        if (!in_rom(u32(o))) break;
        struct pd_mis_record* r = &rom.rec[rom.count++];
        memset(r, 0, sizeof *r);
        r->name = u32(o), r->data = u32(o + 4), r->doneText = u32(o + 8), r->place = u32(o + 12);
        r->variable = r->unlockFlag = r->doneFlag = -1;
        uint32_t subs = u32(o + 20);
        int subCount = o[24];
        if (subCount > PD_MIS_ITEMS) subCount = PD_MIS_ITEMS;
        const uint8_t* b = subCount && in_rom(subs) ? pd_rom_at(g, subs, (size_t) subCount * SUB_RECORD) : NULL;
        if (!b) continue;
        r->itemFirst = rom.itemCount;
        for (int k = 0; k < subCount && rom.itemCount < ITEM_POOL; k++) {
            const uint8_t* e = b + k * SUB_RECORD;
            struct pd_mis_item* it = &rom.items[rom.itemCount++];
            memset(it, 0, sizeof *it);
            it->key = (int) u32(e), it->name = u32(e + 4), it->text = u32(e + 8), it->icon = u16(e + 16);
            r->itemCount++;
        }
    }
}

// Odyssey's 16-byte records: name, text, unlock flag (u16), done flag (u16).
static void read_flag_quests(const struct pd_game* g, const struct pd_mis_table* t) {
    const uint8_t* b = pd_rom_at(g, t->table, (size_t) t->maxCount * FLAG_RECORD);
    if (!b) return;
    for (int i = 0; i < t->maxCount && i < PD_MIS_MAX; i++) {
        const uint8_t* o = b + i * FLAG_RECORD;
        if (!in_rom(u32(o))) break;
        struct pd_mis_record* r = &rom.rec[rom.count++];
        memset(r, 0, sizeof *r);
        r->name = u32(o), r->data = u32(o + 4), r->unlockFlag = u16(o + 8), r->doneFlag = u16(o + 10);
        r->variable = -1;
    }
}

static bool rom_ready(const struct pd_game* g, const struct pd_mis_table* t) {
    unsigned id = pd_rom_id(g);
    if (rom.romId == id && rom.t == t) return rom.ok;
    rom.romId = id, rom.t = t, rom.ok = false, rom.count = rom.itemCount = rom.stageCount = 0;
    if (t->layout == PD_MIS_QUEST_MENU) read_quest_menu(g, t);
    else if (t->layout == PD_MIS_FLAG_QUESTS) read_flag_quests(g, t);
    else read_unbound(g, t);
    rom.ok = rom.count > 0;
    return rom.ok;
}

const struct pd_mis_table* pd_mis_table_for(const struct pd_game* g) {
    if (!g || !g->cfg || !g->rom) return NULL;
    for (size_t i = 0; i < sizeof TABLES / sizeof *TABLES; i++) {
        const struct pd_mis_table* t = &TABLES[i];
        if ((int) g->guide == t->guide && g->cfg->wildHeaders == t->wildHeaders) return rom_ready(g, t) ? t : NULL;
    }
    return NULL;
}

const struct pd_mis_record* pd_mis_record(const struct pd_game* g, int index) {
    const struct pd_mis_table* t = pd_mis_table_for(g);
    return t && index >= 0 && index < rom.count ? &rom.rec[index] : NULL;
}

int pd_mis_items(const struct pd_game* g, int index, const struct pd_mis_item** out) {
    const struct pd_mis_record* r = pd_mis_record(g, index);
    *out = r && r->itemCount ? &rom.items[r->itemFirst] : NULL;
    return r ? r->itemCount : 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// The save (upstream's MissionSave): what the log reads, copied out of RAM.

struct save {
    const struct pd_mis_table* t;
    uint8_t lowFlags[LOW_FLAG_BYTES], lowVars[LOW_VAR_COUNT * 2], flags[0x200], vars[0x400];
    uint8_t stats[GAME_STAT_COUNT * 4], caught[CAUGHT_BYTES], questBits[(PD_MIS_MAX * 5 + 7) / 8], subBits[SUB_BIT_BYTES];
    int lowFlagBytes, lowVarBytes, flagBytes, varBytes, statBytes, caughtBytes, questBytes, subBytes;
    uint32_t key;
};

static bool bit(const uint8_t* b, int size, int i) { return i >= 0 && i / 8 < size && (b[i / 8] >> (i % 8) & 1); }

static bool save_flag(const struct save* s, int n) {
    int i = n - s->t->flagsFirst;
    if (i >= 0 && i < s->t->flagsCount) return bit(s->flags, s->flagBytes, i);
    return n >= 1 && n < s->lowFlagBytes * 8 && bit(s->lowFlags, s->lowFlagBytes, n);
}

static int save_var(const struct save* s, int id) {
    int i = id - s->t->varsFirst;
    if (i >= 0 && i < s->t->varsCount) return i * 2 + 2 <= s->varBytes ? u16(s->vars + i * 2) : 0;
    int j = id - 0x4000;
    return j >= 0 && j < s->lowVarBytes / 2 ? u16(s->lowVars + j * 2) : 0;
}

static long long save_stat(const struct save* s, int id) {
    return id >= 0 && id * 4 + 4 <= s->statBytes ? (long long) (u32(s->stats + id * 4) ^ s->key) : 0;
}

static bool grab(pd_mis_read_fn read, void* ctx, uint32_t addr, uint8_t* out, int n, int* got) {
    *got = 0;
    if (n > 0 && !read(ctx, addr, out, (size_t) n)) return false;
    *got = n;
    return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// The words (upstream's Gen3Text.decode + RomMissionText): the Western charset, {FD} placeholders filled, line breaks
// as spaces; text with a byte the charset doesn't have early on, or under two letters, is code: "".

static const uint8_t FC_ARGS[] = { 0, 1, 1, 1, 3, 1, 1, 0, 1, 0, 0, 2, 1, 1, 1, 0, 2, 1, 1, 1, 1, 0, 0, 0, 0 };
static const char* const ACCENTS[] = { // from 0x01; "" = none
    "À", "Á", "Â", "Ç", "È", "É", "Ê", "Ë", "Ì", "", "Î", "Ï", "Ò", "Ó", "Ô", "Œ", "Ù", "Ú", "Û", "Ñ", "ß", "à", "á", "",
    "ç", "è", "é", "ê", "ë", "ì", "", "î", "ï", "ò", "ó", "ô", "œ", "ù", "ú", "û", "ñ",
};

// The text a byte draws ("" = nothing, NULL = a byte the charset doesn't have); *letter when it's a letter.
static const char* glyph(uint8_t c, char lang, bool* letter) {
    static char one[2];
    *letter = false;
    if ((c >= 0xBB && c <= 0xD4) || (c >= 0xD5 && c <= 0xEE)) {
        one[0] = (char) (c <= 0xD4 ? 'A' + c - 0xBB : 'a' + c - 0xD5), one[1] = 0;
        *letter = true;
        return one;
    }
    if (c >= 0xA1 && c <= 0xAA) { one[0] = (char) ('0' + c - 0xA1), one[1] = 0; return one; }
    if (c >= 0x01 && c <= 0x29 && *ACCENTS[c - 1]) { *letter = true; return ACCENTS[c - 1]; }
    if (c >= 0xF1 && c <= 0xF6) {
        static const char* const UML[] = { "Ä", "Ö", "Ü", "ä", "ö", "ü" };
        *letter = true;
        return UML[c - 0xF1];
    }
    // POKéBLOCK's own glyphs, which each language redrew for its word (and Europe's 0x2A is the ordinal º).
    if (lang == 'F' || lang == 'S' || lang == 'I' || lang == 'D') {
        if (c == 0x2A) return "º";
        static const char* const F[] = { "BL", "O", "C" }, * const S[] = { "CU", "BO", "" }, * const D[] = { "RIE", "GE", "L" };
        static const char* const I[] = { "PO", "Ké", "ME", "LL", "A", "E" };
        if (lang == 'I' && c >= 0x5E && c <= 0x63) return I[c - 0x5E];
        if (lang != 'I' && c >= 0x57 && c <= 0x59) return (lang == 'F' ? F : lang == 'S' ? S : D)[c - 0x57];
    } else if (c >= 0x57 && c <= 0x59) {
        static const char* const E[] = { "BL", "OC", "K" };
        return E[c - 0x57];
    }
    switch (c) {
    case 0x00: return " ";
    case 0x2A: return "°";
    case 0x2B: *letter = true; return "ª";
    case 0x2C: return "er";
    case 0x2D: return "&";
    case 0x2E: return "+";
    case 0x34: return "Lv";
    case 0x35: return "=";
    case 0x36: return ";";
    case 0x51: return "¿";
    case 0x52: return "¡";
    case 0x53: return "PK";
    case 0x54: return "MN";
    case 0x55: return "PO";
    case 0x56: return "Ké";
    case 0x5A: *letter = true; return "Í";
    case 0x5B: return "%";
    case 0x5C: return "(";
    case 0x5D: return ")";
    case 0x68: *letter = true; return "â";
    case 0x6F: *letter = true; return "í";
    case 0x77: return "";
    case 0x79: return "↑";
    case 0x7A: return "↓";
    case 0x7B: return "←";
    case 0x7C: return "→";
    case 0x84: return "e";
    case 0x85: return "<";
    case 0x86: return ">";
    case 0xA0: return "re";
    case 0xAB: return "!";
    case 0xAC: return "?";
    case 0xAD: return ".";
    case 0xAE: return "-";
    case 0xAF: return "·";
    case 0xB0: return "…";
    case 0xB1: return "“";
    case 0xB2: return "”";
    case 0xB3: return "‘";
    case 0xB4: return "'"; // the game's ’, as RomItemText.clean writes it
    case 0xB5: return "♂";
    case 0xB6: return "♀";
    case 0xB7: return "¥";
    case 0xB8: return ",";
    case 0xB9: return "×";
    case 0xBA: return "/";
    case 0xF0: return ":";
    default: return NULL;
    }
}

struct out { char* s; size_t n, len; int chars, letters; bool full; };

static void put(struct out* o, const char* t) {
    for (; *t; t++) {
        bool space = *t == ' ';
        if (space && (!o->len || o->s[o->len - 1] == ' ')) continue; // one space for a run; none in front
        if (o->len + 1 >= o->n) { o->full = true; return; }
        o->s[o->len++] = *t;
        if (((unsigned char) *t & 0xC0) != 0x80) o->chars++;
    }
}

static int count_letters(const char* t) {
    int n = 0;
    for (; *t; t++) n += (*t >= 'A' && *t <= 'Z') || (*t >= 'a' && *t <= 'z') || (unsigned char) *t >= 0xC3;
    return n;
}

// Decodes [b]: [bufs] by placeholder id (NULL = none), [unknownEarly] when a byte the charset lacks comes in the first
// 24 characters. Unknown bytes are left out.
static void decode(const uint8_t* b, size_t max, char lang, const char* const bufs[8], struct out* o, bool* unknownEarly) {
    for (size_t i = 0; i < max && b[i] != 0xFF && !o->full; i++) {
        uint8_t c = b[i];
        if (c == 0xFC) {
            uint8_t code = i + 1 < max ? b[i + 1] : 0;
            i += 1 + (code < sizeof FC_ARGS ? FC_ARGS[code] : 0);
            continue;
        }
        if (c == 0xFD) {
            uint8_t id = i + 1 < max ? b[i + 1] : 0;
            if (bufs && id < 8 && bufs[id]) {
                put(o, bufs[id]);
                o->letters += count_letters(bufs[id]);
            }
            i++;
            continue;
        }
        if (c == 0xFE || c == 0xFA || c == 0xFB) { put(o, " "); continue; }
        bool letter;
        const char* t = glyph(c, lang, &letter);
        if (!t) {
            if (o->chars < 24 && unknownEarly) *unknownEarly = true;
            o->chars++;
            continue;
        }
        put(o, t);
        o->letters += letter;
    }
    while (o->len && o->s[o->len - 1] == ' ') o->len--;
    o->s[o->len] = 0;
}

static void decode_name(const uint8_t* b, char lang, char* out, size_t n) {
    struct out o = { out, n, 0, 0, 0, false };
    decode(b, NAME_BYTES, lang, NULL, &o, NULL);
}

void pd_mis_text(const struct pd_game* g, uint32_t ptr, const struct pd_mis_log* log, const char* number, char* out,
                 size_t n) {
    out[0] = 0;
    if (!g || !in_rom(ptr) || n < 2) return;
    size_t avail = g->romSize > ptr - 0x08000000u ? g->romSize - (ptr - 0x08000000u) : 0;
    const uint8_t* b = pd_rom_at(g, ptr, avail < MAX_TEXT ? avail : MAX_TEXT);
    if (!b) return;
    const char* bufs[8] = { 0 };
    if (log && *log->player) bufs[1] = log->player;
    if (log && *log->rival) bufs[6] = log->rival;
    if (number) bufs[2] = bufs[3] = number;
    struct out o = { out, n, 0, 0, 0, false };
    bool early = false;
    decode(b, avail < MAX_TEXT ? avail : MAX_TEXT, g->language, bufs, &o, &early);
    if (early || o.letters < 2) out[0] = 0;
}

void pd_mis_name(const struct pd_game* g, int index, char* out, size_t n) {
    const struct pd_mis_record* r = pd_mis_record(g, index);
    if (r) pd_mis_text(g, r->name, NULL, NULL, out, n);
    else if (n) out[0] = 0;
}

void pd_mis_description(const struct pd_game* g, const struct pd_mis_log* log, const struct pd_mis_entry* m, char* out,
                        size_t n) {
    char num[24];
    if (m->number >= 0) snprintf(num, sizeof num, "%lld", m->number);
    pd_mis_text(g, m->text, log, m->number >= 0 ? num : NULL, out, n);
}

bool pd_mis_remaining(const struct pd_game* g, const struct pd_mis_log* log, const struct pd_mis_entry* m, char* out,
                      size_t n) {
    if (m->remaining < 0 || !log->table) return false;
    char label[64];
    pd_mis_text(g, log->table->remainingText, NULL, NULL, label, sizeof label);
    if (!*label) return false;
    snprintf(out, n, "%s %lld", label, m->remaining);
    return true;
}

void pd_mis_reward(const struct pd_game* g, const struct pd_mis_log* log, const char* place, char* out, size_t n) {
    // Unbound's place is {FD}02, the quest menu's {FD}03: both take it.
    pd_mis_text(g, log && log->table ? log->table->rewardText : 0, log, place, out, n);
}

void pd_mis_place(const struct pd_game* g, int index, char* out, size_t n) {
    out[0] = 0;
    const struct pd_mis_record* r = pd_mis_record(g, index);
    if (!r) return;
    if (r->place) {
        pd_mis_text(g, r->place, NULL, NULL, out, n);
        return;
    }
    if (r->mapsec <= 0) return;
    const char* name = pd_mapsec_name(g, r->mapsec);
    if (name && *name && strcmp(name, "INDOORS") && strcmp(name, "Indoors")) snprintf(out, n, "%s", name);
}

void pd_mis_item_name(const struct pd_game* g, const struct pd_mis_item* it, char* out, size_t n) {
    out[0] = 0;
    if (it->name) pd_mis_text(g, it->name, NULL, NULL, out, n);
    else if (it->iconIsSpecies) pd_species_name(g, it->icon, out, n);
    else if (it->keyIsSpecies) pd_species_name(g, it->key, out, n);
}

// ---------------------------------------------------------------------------------------------------------------------
// The Thumb interpreter (upstream's ThumbEval): a small piece of the game's own Thumb-1 code run on the side, never in
// the game. Reads go to the ROM and the game's RAM as they are, writes land in an overlay of its own, and the calls
// [answer] knows (VarGet / FlagGet from the save we read) are answered here. Anything it can't do (ARM code, SWI, an
// address it can't read, too many steps) fails, never a guess.

#define SP 13
#define LR 14
#define PC 15
#define STACK_TOP 0x0F010000u
#define RETURN 0x0F0FFFF0u
#define SCRATCH_SIZE (STACK_TOP + 0x100 - PD_THUMB_SCRATCH)
#define MAX_STEPS 50000
#define MAX_WRITES 512

struct pd_thumb {
    const struct pd_game* g;
    pd_mis_read_fn read;
    void* ctx;
    uint32_t r[16];
    bool n, z, c, v, bad;
    int writeCount;
    struct { uint32_t addr; uint8_t b; } writes[MAX_WRITES];
};
static uint8_t scratch[SCRATCH_SIZE];

static uint32_t rd8(struct pd_thumb* t, uint32_t a) {
    for (int i = t->writeCount - 1; i >= 0; i--)
        if (t->writes[i].addr == a) return t->writes[i].b;
    if (a >= PD_THUMB_SCRATCH && a < STACK_TOP + 0x100) return scratch[a - PD_THUMB_SCRATCH];
    if (a >= 0x08000000u && a < 0x0A000000u) {
        const uint8_t* p = pd_rom_at(t->g, a, 1);
        if (p) return *p;
    } else if ((a >= 0x02000000u && a < 0x02040000u) || (a >= 0x03000000u && a < 0x03008000u)) {
        uint8_t b;
        if (t->read(t->ctx, a, &b, 1)) return b;
    }
    t->bad = true;
    return 0;
}
static uint32_t rd16(struct pd_thumb* t, uint32_t a) { return rd8(t, a) | rd8(t, a + 1) << 8; }
static uint32_t rd32(struct pd_thumb* t, uint32_t a) { return rd16(t, a) | rd16(t, a + 2) << 16; }
static void wr8(struct pd_thumb* t, uint32_t a, uint32_t x) {
    if (a >= PD_THUMB_SCRATCH && a < STACK_TOP + 0x100) {
        scratch[a - PD_THUMB_SCRATCH] = (uint8_t) x;
        return;
    }
    for (int i = t->writeCount - 1; i >= 0; i--)
        if (t->writes[i].addr == a) { t->writes[i].b = (uint8_t) x; return; }
    if (t->writeCount >= MAX_WRITES) { t->bad = true; return; }
    t->writes[t->writeCount].addr = a, t->writes[t->writeCount++].b = (uint8_t) x;
}
static void wr16(struct pd_thumb* t, uint32_t a, uint32_t x) { wr8(t, a, x), wr8(t, a + 1, x >> 8); }
static void wr32(struct pd_thumb* t, uint32_t a, uint32_t x) { wr16(t, a, x), wr16(t, a + 2, x >> 16); }

static void nz(struct pd_thumb* t, uint32_t x) { t->n = (int32_t) x < 0, t->z = x == 0; }
static uint32_t add(struct pd_thumb* t, uint32_t a, uint32_t b, uint32_t carry) {
    uint64_t res = (uint64_t) a + b + carry;
    uint32_t x = (uint32_t) res;
    t->c = res > 0xFFFFFFFFu;
    t->v = (int32_t) ((a ^ x) & (b ^ x)) < 0;
    nz(t, x);
    return x;
}
static uint32_t sub(struct pd_thumb* t, uint32_t a, uint32_t b, uint32_t carry) { return add(t, a, ~b, carry); }
static uint32_t asr(uint32_t a, int s) { return s >= 32 ? ((int32_t) a < 0 ? 0xFFFFFFFFu : 0) : (uint32_t) ((int32_t) a >> s); }
static int ones(unsigned x) { int n = 0; for (; x; x &= x - 1) n++; return n; }

static bool cond(const struct pd_thumb* t, int cc) {
    switch (cc) {
    case 0: return t->z;
    case 1: return !t->z;
    case 2: return t->c;
    case 3: return !t->c;
    case 4: return t->n;
    case 5: return !t->n;
    case 6: return t->v;
    case 7: return !t->v;
    case 8: return t->c && !t->z;
    case 9: return !t->c || t->z;
    case 10: return t->n == t->v;
    case 11: return t->n != t->v;
    case 12: return !t->z && t->n == t->v;
    case 13: return t->z || t->n != t->v;
    default: return true;
    }
}

static bool exec(struct pd_thumb* t) {
    uint32_t* r = t->r;
    uint32_t pc = r[PC];
    uint32_t op = rd16(t, pc);
    r[PC] = pc + 2;
    uint32_t pcv = pc + 4; // what an instruction reads as PC
    if (op >> 11 == 0x03) { // add / sub, register or 3-bit immediate
        int rd = op & 7, rs = op >> 3 & 7, x = op >> 6 & 7;
        uint32_t b = op & 0x400 ? (uint32_t) x : r[x];
        r[rd] = op & 0x200 ? sub(t, r[rs], b, 1) : add(t, r[rs], b, 0);
    } else if (op >> 13 == 0) { // lsl / lsr / asr #imm
        int rd = op & 7, rs = op >> 3 & 7, sh = op >> 6 & 31;
        uint32_t a = r[rs], res;
        switch (op >> 11 & 3) {
        case 0:
            if (sh) t->c = a >> (32 - sh) & 1;
            res = a << sh;
            break;
        case 1: {
            int s = sh ? sh : 32;
            t->c = a >> (s - 1) & 1;
            res = s == 32 ? 0 : a >> s;
            break;
        }
        default: {
            int s = sh ? sh : 32;
            t->c = asr(a, s - 1) & 1;
            res = asr(a, s);
            break;
        }
        }
        r[rd] = res;
        nz(t, res);
    } else if (op >> 13 == 1) { // mov / cmp / add / sub #imm8
        int rd = op >> 8 & 7;
        uint32_t imm = op & 0xFF;
        switch (op >> 11 & 3) {
        case 0: r[rd] = imm; nz(t, imm); break;
        case 1: sub(t, r[rd], imm, 1); break;
        case 2: r[rd] = add(t, r[rd], imm, 0); break;
        default: r[rd] = sub(t, r[rd], imm, 1); break;
        }
    } else if (op >> 10 == 0x10) { // ALU
        int rd = op & 7, rs = op >> 3 & 7;
        uint32_t a = r[rd], b = r[rs];
        int s = b & 0xFF;
        switch (op >> 6 & 15) {
        case 0: r[rd] = a & b; nz(t, r[rd]); break;
        case 1: r[rd] = a ^ b; nz(t, r[rd]); break;
        case 2:
            r[rd] = s >= 32 ? 0 : a << s;
            if (s >= 1 && s <= 32) t->c = a >> (32 - s) & 1;
            nz(t, r[rd]);
            break;
        case 3:
            r[rd] = s >= 32 ? 0 : a >> s;
            if (s >= 1 && s <= 32) t->c = a >> (s - 1) & 1;
            nz(t, r[rd]);
            break;
        case 4:
            r[rd] = asr(a, s);
            if (s > 0) t->c = asr(a, (s < 32 ? s : 32) - 1) & 1;
            nz(t, r[rd]);
            break;
        case 5: r[rd] = add(t, a, b, t->c); break;
        case 6: r[rd] = sub(t, a, b, t->c); break;
        case 7: {
            int k = b & 31;
            r[rd] = k ? a >> k | a << (32 - k) : a;
            nz(t, r[rd]);
            break;
        }
        case 8: nz(t, a & b); break;
        case 9: r[rd] = sub(t, 0, b, 1); break;
        case 10: sub(t, a, b, 1); break;
        case 11: add(t, a, b, 0); break;
        case 12: r[rd] = a | b; nz(t, r[rd]); break;
        case 13: r[rd] = a * b; nz(t, r[rd]); break;
        case 14: r[rd] = a & ~b; nz(t, r[rd]); break;
        default: r[rd] = ~b; nz(t, r[rd]); break;
        }
    } else if (op >> 10 == 0x11) { // hi register add / cmp / mov, bx
        int rd = (op & 7) | (op >> 4 & 8), rs = op >> 3 & 15;
        uint32_t b = rs == PC ? pcv : r[rs];
        switch (op >> 8 & 3) {
        case 0: {
            uint32_t a = rd == PC ? pcv : r[rd];
            r[rd] = a + b;
            if (rd == PC) r[PC] &= ~1u;
            break;
        }
        case 1: sub(t, rd == PC ? pcv : r[rd], b, 1); break;
        case 2:
            r[rd] = b;
            if (rd == PC) r[PC] &= ~1u;
            break;
        default:
            if (!(b & 1)) return false; // into ARM code
            r[PC] = b & ~1u;
            break;
        }
    } else if (op >> 11 == 0x09) { // ldr rd, [pc, #imm]
        r[op >> 8 & 7] = rd32(t, ((pc + 4) & ~3u) + (op & 0xFF) * 4);
    } else if (op >> 12 == 0x5) { // load / store, register offset
        int rd = op & 7;
        uint32_t a = r[op >> 3 & 7] + r[op >> 6 & 7];
        switch (op >> 9 & 7) {
        case 0: wr32(t, a, r[rd]); break;
        case 1: wr16(t, a, r[rd]); break;
        case 2: wr8(t, a, r[rd]); break;
        case 3: r[rd] = (uint32_t) (int32_t) (int8_t) rd8(t, a); break;
        case 4: r[rd] = rd32(t, a); break;
        case 5: r[rd] = rd16(t, a); break;
        case 6: r[rd] = rd8(t, a); break;
        default: r[rd] = (uint32_t) (int32_t) (int16_t) rd16(t, a); break;
        }
    } else if (op >> 13 == 0x3) { // ldr / str (b) #imm
        int rd = op & 7;
        uint32_t base = r[op >> 3 & 7], off = op >> 6 & 31;
        bool byte = op & 0x1000, load = op & 0x800;
        uint32_t a = base + (byte ? off : off * 4);
        if (load) r[rd] = byte ? rd8(t, a) : rd32(t, a);
        else if (byte) wr8(t, a, r[rd]);
        else wr32(t, a, r[rd]);
    } else if (op >> 12 == 0x8) { // ldrh / strh #imm
        int rd = op & 7;
        uint32_t a = r[op >> 3 & 7] + (op >> 6 & 31) * 2;
        if (op & 0x800) r[rd] = rd16(t, a);
        else wr16(t, a, r[rd]);
    } else if (op >> 12 == 0x9) { // sp-relative
        int rd = op >> 8 & 7;
        uint32_t a = r[SP] + (op & 0xFF) * 4;
        if (op & 0x800) r[rd] = rd32(t, a);
        else wr32(t, a, r[rd]);
    } else if (op >> 12 == 0xA) { // add rd, pc / sp, #imm
        int rd = op >> 8 & 7;
        uint32_t imm = (op & 0xFF) * 4;
        r[rd] = op & 0x800 ? r[SP] + imm : ((pc + 4) & ~3u) + imm;
    } else if (op >> 8 == 0xB0) { // add sp, #+-imm
        uint32_t imm = (op & 0x7F) * 4;
        r[SP] = op & 0x80 ? r[SP] - imm : r[SP] + imm;
    } else if (op >> 9 == 0x5A) { // push
        unsigned list = op & 0xFF;
        bool lr = op & 0x100;
        uint32_t sp = r[SP] - 4 * (uint32_t) (ones(list) + lr);
        r[SP] = sp;
        for (int i = 0; i < 8; i++)
            if (list >> i & 1) { wr32(t, sp, r[i]); sp += 4; }
        if (lr) wr32(t, sp, r[LR]);
    } else if (op >> 9 == 0x5E) { // pop
        unsigned list = op & 0xFF;
        uint32_t sp = r[SP];
        for (int i = 0; i < 8; i++)
            if (list >> i & 1) { r[i] = rd32(t, sp); sp += 4; }
        if (op & 0x100) {
            uint32_t to = rd32(t, sp);
            sp += 4;
            if (!(to & 1)) return false;
            r[PC] = to & ~1u;
        }
        r[SP] = sp;
    } else if (op >> 12 == 0xC) { // ldmia / stmia
        int rb = op >> 8 & 7;
        unsigned list = op & 0xFF;
        uint32_t a = r[rb];
        for (int i = 0; i < 8; i++)
            if (list >> i & 1) {
                if (op & 0x800) r[i] = rd32(t, a);
                else wr32(t, a, r[i]);
                a += 4;
            }
        if (!(op & 0x800) || !(list >> rb & 1)) r[rb] = a;
    } else if (op >> 12 == 0xD) { // conditional branch (0xF = swi)
        int cc = op >> 8 & 15;
        if (cc >= 14) return false;
        if (cond(t, cc)) r[PC] = pcv + (uint32_t) ((int32_t) (int8_t) (op & 0xFF) * 2);
    } else if (op >> 11 == 0x1C) { // b
        int32_t off = (int32_t) ((op & 0x7FF) << 21) >> 20;
        r[PC] = pcv + (uint32_t) off;
    } else if (op >> 11 == 0x1E) { // bl, first half
        uint32_t lo = rd16(t, pc + 2);
        if (lo >> 11 != 0x1F) return false;
        int32_t off = ((int32_t) ((op & 0x7FF) << 21) >> 9) | (int32_t) ((lo & 0x7FF) << 1);
        r[LR] = (pc + 4) | 1;
        r[PC] = pcv + (uint32_t) off;
    } else {
        return false;
    }
    return !t->bad;
}

bool pd_thumb_call(const struct pd_game* g, pd_mis_read_fn read, void* ctx, pd_thumb_answer_fn answer, void* actx,
                   uint32_t fn, const uint32_t args[4], uint32_t* r0, uint32_t outAddr, uint8_t* outBytes, size_t outLen) {
    static struct pd_thumb t;
    memset(&t, 0, sizeof t);
    memset(scratch, 0, sizeof scratch);
    t.g = g, t.read = read, t.ctx = ctx;
    for (int i = 0; i < 4; i++) t.r[i] = args ? args[i] : 0;
    t.r[SP] = STACK_TOP;
    t.r[LR] = RETURN | 1;
    t.r[PC] = fn & ~1u;
    for (int step = 0; step < MAX_STEPS; step++) {
        uint32_t pc = t.r[PC];
        if (pc == RETURN) {
            if (r0) *r0 = t.r[0];
            for (size_t i = 0; i < outLen; i++) {
                outBytes[i] = (uint8_t) rd8(&t, outAddr + (uint32_t) i);
                if (t.bad) return false;
            }
            return true;
        }
        uint32_t a[4] = { t.r[0], t.r[1], t.r[2], t.r[3] }, x;
        if (answer && answer(actx, pc, a, &x)) {
            t.r[0] = x;
            t.r[PC] = t.r[LR] & ~1u;
            continue;
        }
        if (!exec(&t)) return false;
    }
    return false;
}

// ---------------------------------------------------------------------------------------------------------------------
// The log (upstream's MissionLogs.read).

struct story_ctx { const struct pd_mis_table* t; const struct save* s; };

static bool answer_story(void* ctx, uint32_t fn, const uint32_t args[4], uint32_t* r0) {
    const struct story_ctx* sc = ctx;
    if (fn == (sc->t->varGet & ~1u)) { *r0 = (uint32_t) save_var(sc->s, (int) (args[0] & 0xFFFF)); return true; }
    if (fn == (sc->t->flagGet & ~1u)) { *r0 = save_flag(sc->s, (int) (args[0] & 0xFFFF)); return true; }
    return false;
}

static enum pd_mis_state state_at(const struct pd_mis_record* r, int value, bool* started) {
    *started = value >= r->activeAt;
    if (value >= r->doneAt) return PD_MIS_DONE;
    if (r->rewardAt && value >= r->rewardAt) return PD_MIS_REWARD;
    return PD_MIS_ACTIVE;
}

static void unbound_entry(const struct pd_game* g, const struct pd_mis_record* r, const struct save* s,
                          struct pd_mis_entry* m, int value) {
    m->number = m->remaining = -1;
    switch (r->kind) {
    case PD_MIS_STAGES:
        m->text = r->stageCount ? rom.stages[r->stageFirst + (value < r->stageCount - 1 ? value : r->stageCount - 1)] : 0;
        break;
    case PD_MIS_STAT:
    case PD_MIS_COUNT: {
        const uint8_t* b = pd_rom_at(g, r->data, 12);
        if (!b) break;
        long long goal = u32(b + 4);
        m->text = u32(b + 8);
        if (r->kind == PD_MIS_STAT) {
            m->number = goal;
            m->remaining = goal - save_stat(s, (int) u32(b));
            if (m->remaining < 0) m->remaining = 0;
        } else {
            m->number = goal - save_var(s, u16(b));
            if (m->number < 0) m->number = 0;
        }
        break;
    }
    case PD_MIS_CHECKLIST: {
        const uint8_t* b = pd_rom_at(g, r->data, 4);
        m->text = b ? u32(b) : 0;
        m->itemCount = r->itemCount;
        int left = 0;
        for (int i = 0; i < r->itemCount; i++) {
            const struct pd_mis_item* it = &rom.items[r->itemFirst + i];
            bool done;
            if (it->keyIsSpecies) {
                int national = pd_dex_national(g, it->key);
                done = national > 0 && bit(s->caught, s->caughtBytes, national - 1);
            } else {
                done = save_flag(s, it->key);
            }
            if (done) m->itemsDone |= 1ull << i;
            else left++;
        }
        m->remaining = left;
        break;
    }
    case PD_MIS_STORY: m->text = 0; break;
    default: m->text = r->data; break;
    }
}

bool pd_mis_read(const struct pd_game* g, pd_mis_read_fn read, void* ctx, struct pd_mis_log* out) {
    memset(out, 0, sizeof *out);
    out->storyMapsec = -1;
    const struct pd_mis_table* t = pd_mis_table_for(g);
    if (!t || !read) return false;
    const struct pd_config* cfg = g->cfg;
    uint8_t p[4];
    if (cfg->staticSaveBlocks || !read(ctx, cfg->saveBlock1Ptr, p, 4)) return false;
    uint32_t sb1 = u32(p);
    if (!read(ctx, cfg->saveBlock2Ptr, p, 4)) return false;
    uint32_t sb2 = u32(p);
    if (!in_ram(sb1) || !in_ram(sb2)) return false;
    static struct save s;
    memset(&s, 0, sizeof s);
    s.t = t;
    if (cfg->encryptionKeyOff >= 0 && read(ctx, sb2 + (uint32_t) cfg->encryptionKeyOff, p, 4)) s.key = u32(p);
    uint8_t name[NAME_BYTES];
    if (read(ctx, sb2, name, NAME_BYTES)) decode_name(name, g->language, out->player, sizeof out->player);
    bool ok = true;
    int flagBytes = (t->flagsCount + 7) / 8;
    if (flagBytes > (int) sizeof s.flags) flagBytes = sizeof s.flags;
    if (t->layout == PD_MIS_FLAG_QUESTS) {
        ok = grab(read, ctx, sb1 + t->lowFlagsOff, s.lowFlags, LOW_FLAG_BYTES, &s.lowFlagBytes) &&
             grab(read, ctx, t->flagsAddr, s.flags, flagBytes, &s.flagBytes);
    } else if (t->layout == PD_MIS_QUEST_MENU) {
        ok = grab(read, ctx, sb2 + t->questBitsOff, s.questBits, (t->maxCount * 5 + 7) / 8, &s.questBytes) &&
             grab(read, ctx, sb2 + t->subBitsOff, s.subBits, SUB_BIT_BYTES, &s.subBytes);
    } else {
        int varBytes = t->varsCount * 2 < (int) sizeof s.vars ? t->varsCount * 2 : (int) sizeof s.vars;
        ok = grab(read, ctx, sb1 + t->lowFlagsOff, s.lowFlags, LOW_FLAG_BYTES, &s.lowFlagBytes) &&
             grab(read, ctx, sb1 + t->lowVarsOff, s.lowVars, LOW_VAR_COUNT * 2, &s.lowVarBytes) &&
             grab(read, ctx, t->flagsAddr, s.flags, flagBytes, &s.flagBytes) &&
             grab(read, ctx, t->varsAddr, s.vars, varBytes, &s.varBytes) &&
             grab(read, ctx, sb1 + t->gameStatsOff, s.stats, GAME_STAT_COUNT * 4, &s.statBytes) &&
             grab(read, ctx, sb1 + t->caughtOff, s.caught, CAUGHT_BYTES, &s.caughtBytes);
        if (ok && read(ctx, sb1 + t->rivalNameOff, name, NAME_BYTES))
            decode_name(name, g->language, out->rival, sizeof out->rival);
    }
    if (!ok) return false;
    out->table = t;
    for (int i = 0; i < rom.count && out->count < PD_MIS_MAX; i++) {
        const struct pd_mis_record* r = &rom.rec[i];
        struct pd_mis_entry m = { .index = i, .number = -1, .remaining = -1 };
        if (t->layout == PD_MIS_FLAG_QUESTS) {
            // The game's QUESTS: open ones on its first page, done ones on SELECT's.
            if (save_flag(&s, r->doneFlag)) m.state = PD_MIS_DONE;
            else if (save_flag(&s, r->unlockFlag)) m.state = PD_MIS_ACTIVE;
            else continue;
            m.text = r->data;
        } else if (t->layout == PD_MIS_QUEST_MENU) {
            // The game's ALL: every unlocked quest.
            if (!bit(s.questBits, s.questBytes, i * 5)) continue;
            m.state = bit(s.questBits, s.questBytes, i * 5 + 3)   ? PD_MIS_DONE
                      : bit(s.questBits, s.questBytes, i * 5 + 2) ? PD_MIS_REWARD
                      : bit(s.questBits, s.questBytes, i * 5 + 1) ? PD_MIS_ACTIVE
                                                                   : PD_MIS_INACTIVE;
            m.itemCount = r->itemCount;
            for (int k = 0; k < r->itemCount; k++)
                if (bit(s.subBits, s.subBytes, rom.items[r->itemFirst + k].key)) m.itemsDone |= 1ull << k;
            m.text = m.state == PD_MIS_DONE && in_rom(r->doneText) ? r->doneText : r->data;
        } else {
            int value = save_var(&s, r->variable);
            bool started;
            m.state = state_at(r, value, &started);
            if (!started) continue;
            unbound_entry(g, r, &s, &m, value);
            if (r->kind == PD_MIS_STORY) {
                out->hasStory = true;
                out->story = m;
                continue;
            }
        }
        if (m.state == PD_MIS_DONE) out->done++;
        out->missions[out->count++] = m;
    }
    if (out->hasStory && t->storyFn) {
        // The game's own GetStory, its flags and vars from the save: a line it builds in code hands back a function
        // instead, which isn't text.
        struct story_ctx sc = { t, &s };
        const uint32_t out0 = PD_THUMB_SCRATCH;
        uint32_t args[4] = { out0, out0 + 4, out0 + 8, 0 };
        uint8_t got[12];
        if (pd_thumb_call(g, read, ctx, answer_story, &sc, t->storyFn, args, NULL, out0, got, sizeof got) &&
            in_rom(u32(got + 8))) {
            out->storyText = u32(got + 8);
            out->storyMapsec = got[0];
        }
    }
    return true;
}

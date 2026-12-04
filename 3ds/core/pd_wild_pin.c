// SPDX-License-Identifier: GPL-3.0-or-later
// WILD PIN: the app's WildPin.kt (see pd_wild_pin.h).
#include "pd_wild_pin.h"

#include <stdio.h>
#include <string.h>

#include "pd_game.h"
#include "pd_guide.h"
#include "pd_romart.h"

static const int SLOTS[PD_PIN_METHODS] = { 12, 5, 5, 10 };

int pd_wild_pin_method_slots(int method) {
    return method >= 0 && method < PD_PIN_METHODS ? SLOTS[method] : 0;
}

int pd_wild_pin_method_for_section(int section) {
    switch (section) {
    case 0: return PD_PIN_LAND;
    case 1: return PD_PIN_WATER;
    case 2: return PD_PIN_ROCK_SMASH;
    case 3: case 4: case 5: return PD_PIN_FISHING;
    default: return -1;
    }
}

bool pd_wild_pin_valid_slot(const uint8_t* b) {
    int min = b[0], max = b[1], species = b[2] | b[3] << 8;
    return species != 0 && min >= 1 && min <= 100 && max >= min && max <= 100;
}

static bool rom_range(uint32_t addr, int size) {
    return addr >= 0x08000000u && (uint64_t) addr + (uint64_t) size <= 0x0A000000u;
}

bool pd_wild_pin_make(int species, int group, int num, int method, const struct pd_pin_slots* sets, int setCount,
                      struct pd_wild_pin* out) {
    memset(out, 0, sizeof(*out));
    int slots = pd_wild_pin_method_slots(method);
    if (setCount <= 0 || species <= 0 || species > 0xFFFF || !slots) return false;
    const struct pd_pin_slots* unique[PD_PIN_MAX_SETS];
    int n = 0;
    for (int i = 0; i < setCount; i++) {
        const struct pd_pin_slots* s = &sets[i];
        int size = s->count * PD_PIN_SLOT_BYTES;
        if (s->count < 1 || s->count > slots || !rom_range(s->addr, size)) return false;
        bool same = false;
        for (int k = 0; k < n; k++) {
            int usize = unique[k]->count * PD_PIN_SLOT_BYTES;
            if (unique[k]->addr == s->addr) {
                same = true;
                break;
            }
            if (s->addr < unique[k]->addr + (uint32_t) usize && unique[k]->addr < s->addr + (uint32_t) size) return false;
        }
        if (same) continue;
        if (n == PD_PIN_MAX_SETS) return false;
        unique[n++] = s;
    }
    // The species' levels over its own slots in every table (slots that can't be real skipped, as HERE does).
    int lo = 101, hi = 0;
    for (int k = 0; k < n; k++)
        for (int i = 0; i < unique[k]->count; i++) {
            const uint8_t* b = unique[k]->bytes + i * PD_PIN_SLOT_BYTES;
            if (!pd_wild_pin_valid_slot(b) || (b[2] | b[3] << 8) != species) continue;
            if (b[0] < lo) lo = b[0];
            if (b[1] > hi) hi = b[1];
        }
    if (!hi) return false;
    out->species = species;
    out->group = group;
    out->num = num;
    out->method = method;
    out->minLevel = lo;
    out->maxLevel = hi;
    for (int k = 0; k < n; k++) {
        struct pd_pin_block* b = &out->blocks[k];
        b->addr = unique[k]->addr;
        b->size = unique[k]->count * PD_PIN_SLOT_BYTES;
        b->crc = pd_crc32(unique[k]->bytes, (size_t) b->size);
        for (int i = 0; i < unique[k]->count; i++) {
            uint8_t* d = b->data + i * PD_PIN_SLOT_BYTES;
            d[0] = (uint8_t) lo;
            d[1] = (uint8_t) hi;
            d[2] = (uint8_t) (species & 0xFF);
            d[3] = (uint8_t) (species >> 8);
        }
    }
    out->blockCount = n;
    return true;
}

bool pd_wild_pin_for(const struct pd_game* g, const struct pd_snapshot* s, int method, int species, struct pd_wild_pin* out) {
    memset(out, 0, sizeof(*out));
    if (!g || !s || !s->posOk || !pd_wild_pin_offered(g)) return false;
    struct pd_pin_slots sets[PD_PIN_MAX_SETS];
    int n = pd_wild_pin_slots(g, s, method, sets, PD_PIN_MAX_SETS);
    return pd_wild_pin_make(species, s->mapGroup, s->mapNum, method, sets, n, out);
}

bool pd_wild_pin_on_map(const struct pd_wild_pin* p, int group, int num) {
    return p && p->blockCount > 0 && p->group == group && p->num == num;
}

bool pd_wild_pin_offered(const struct pd_game* g) {
    const struct pd_config* c = g ? g->cfg : NULL;
    if (!c || c->gb || c->wildLayout || !c->wildHeaders || !g->rom) return false;
    if (c->wildSets <= 1 && !pd_game_wild_pin_base(g)) return false;
    return pd_guide_rom_ok(g);
}

const char* pd_wild_pin_blocked(bool nuzlocke, bool inBattle) {
    if (nuzlocke) return "OFF IN A NUZLOCKE RUN";
    if (inBattle) return "NOT IN A BATTLE";
    return NULL;
}

bool pd_wild_pin_ends_on_battle(uint32_t battleTypeFlags, bool readable) {
    const uint32_t BATTLE_TYPE_TRAINER = 0x0008;
    return !readable || !(battleTypeFlags & BATTLE_TYPE_TRAINER);
}

int pd_wild_pin_text(const struct pd_wild_pin* p, char* out, size_t len) {
    size_t at = 0;
    if (len) out[0] = 0;
    for (int k = 0; p && k < p->blockCount; k++) {
        const struct pd_pin_block* b = &p->blocks[k];
        int w = snprintf(at < len ? out + at : NULL, at < len ? len - at : 0, "block %08X %08X ", (unsigned) b->addr, (unsigned) b->crc);
        at += w > 0 ? (size_t) w : 0;
        for (int i = 0; i < b->size; i++) {
            w = snprintf(at < len ? out + at : NULL, at < len ? len - at : 0, "%02X", b->data[i]);
            at += w > 0 ? (size_t) w : 0;
        }
        w = snprintf(at < len ? out + at : NULL, at < len ? len - at : 0, "\n");
        at += w > 0 ? (size_t) w : 0;
    }
    return (int) at;
}

// SPDX-License-Identifier: GPL-3.0-or-later
// SPOILERS: see pd_spoilers.h.
#include "pd_spoilers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_dex.h"
#include "pd_snapshot.h"

struct pd_spoilers* pd_spoil;

static bool bit(const uint8_t* bits, int i) {
    return i > 0 && i < PD_SPOIL_SPECIES && (bits[i >> 3] >> (i & 7) & 1);
}

static bool set_bit(uint8_t* bits, int i) {
    if (i <= 0 || i >= PD_SPOIL_SPECIES || bit(bits, i)) return false;
    bits[i >> 3] |= (uint8_t) (1u << (i & 7));
    return true;
}

void pd_spoilers_load(struct pd_spoilers* sp, const char* text) {
    memset(sp, 0, sizeof *sp);
    sp->choice = PD_SPOIL_UNANSWERED;
    if (!text) return;
    const char* p = text;
    while (*p) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t) (end - p) : strlen(p);
        char* line = malloc(n + 1);
        if (!line) return;
        memcpy(line, p, n);
        line[n] = 0;
        if (n && line[n - 1] == '\r') line[n - 1] = 0;
        if (!strncmp(line, "choice\t", 7)) {
            int v = atoi(line + 7);
            if (v == PD_SPOIL_SHOW || v == PD_SPOIL_HIDE) sp->choice = v;
        } else if (!strncmp(line, "seen\t", 5) || !strncmp(line, "shown\t", 6)) {
            uint8_t* bits = line[1] == 'e' ? sp->seen : sp->shown;
            for (char* q = strchr(line, '\t') + 1; *q;) {
                char* stop;
                long v = strtol(q, &stop, 10);
                if (stop == q) break;
                set_bit(bits, (int) v);
                q = *stop == ',' ? stop + 1 : stop;
            }
        } else if (!strncmp(line, "move\t", 5) && sp->moveCount < PD_SPOIL_MOVES) {
            int species, level, move;
            if (sscanf(line + 5, "%d\t%d\t%d", &species, &level, &move) == 3 && species > 0 && level >= 0 &&
                level <= 255 && move > 0 && move < 65536 && species < PD_SPOIL_SPECIES)
                sp->moves[sp->moveCount++] = (struct pd_spoil_move) {(uint16_t) species, (uint16_t) level, (uint16_t) move};
        }
        free(line);
        if (!end) break;
        p = end + 1;
    }
}

// Appends to out as far as len allows; returns the length it would have.
static size_t put(char* out, size_t len, size_t at, const char* text) {
    size_t n = strlen(text);
    if (out && at < len) {
        size_t room = len - at - 1 < n ? len - at - 1 : n;
        memcpy(out + at, text, room);
        out[at + room] = 0;
    }
    return at + n;
}

static size_t put_bits(char* out, size_t len, size_t at, const char* name, const uint8_t* bits) {
    bool any = false;
    char num[16];
    for (int i = 1; i < PD_SPOIL_SPECIES; i++) {
        if (!bit(bits, i)) continue;
        at = put(out, len, at, any ? "," : name);
        snprintf(num, sizeof num, "%d", i);
        at = put(out, len, at, num);
        any = true;
    }
    return any ? put(out, len, at, "\n") : at;
}

size_t pd_spoilers_encode(const struct pd_spoilers* sp, char* out, size_t len) {
    if (out && len) out[0] = 0;
    char line[64];
    snprintf(line, sizeof line, "v1\nchoice\t%d\n", sp->choice);
    size_t at = put(out, len, 0, line);
    at = put_bits(out, len, at, "seen\t", sp->seen);
    at = put_bits(out, len, at, "shown\t", sp->shown);
    for (int i = 0; i < sp->moveCount; i++) {
        snprintf(line, sizeof line, "move\t%d\t%d\t%d\n", sp->moves[i].species, sp->moves[i].level, sp->moves[i].move);
        at = put(out, len, at, line);
    }
    return at;
}

bool pd_spoil_hiding(void) {
    return pd_spoil && pd_spoil->choice == PD_SPOIL_HIDE;
}

void pd_spoil_set(bool hide) {
    if (!pd_spoil) return;
    pd_spoil->choice = hide ? PD_SPOIL_HIDE : PD_SPOIL_SHOW;
    pd_spoil->asking = false;
    pd_spoil->dirty = true;
}

void pd_spoil_dismiss(void) {
    if (pd_spoil) pd_spoil->asking = false;
}

static bool in_dex(const struct pd_snapshot* s, int national) {
    return s && s->dexOk && national > 0 && pd_dex_seen(s, national);
}

static bool seen_by(const struct pd_snapshot* s, int national, int species) {
    bool dex = in_dex(s, national);
    if (!pd_spoil_hiding()) return !s || !s->dexOk || dex;
    if (species <= 0) return dex;
    return dex || bit(pd_spoil->seen, species) || bit(pd_spoil->shown, species);
}

bool pd_spoil_seen(const struct pd_game* g, const struct pd_snapshot* s, int species) {
    return seen_by(s, species > 0 ? pd_dex_national(g, species) : 0, species);
}

bool pd_spoil_seen_national(const struct pd_game* g, const struct pd_snapshot* s, int national) {
    return seen_by(s, national, national > 0 ? pd_dex_species(g, national) : 0);
}

bool pd_spoil_unseen(const struct pd_game* g, const struct pd_snapshot* s, int species) {
    return pd_spoil_hiding() && !pd_spoil_seen(g, s, species);
}

void pd_spoil_reveal_species(int species) {
    if (pd_spoil && set_bit(pd_spoil->shown, species)) pd_spoil->dirty = true;
}

int pd_spoil_known_level(int species) {
    return pd_spoil && species > 0 && species < PD_SPOIL_SPECIES ? pd_spoil->levels[species] : 0;
}

static bool move_shown(int species, int level, int move) {
    for (int i = 0; i < pd_spoil->moveCount; i++) {
        const struct pd_spoil_move* m = &pd_spoil->moves[i];
        if (m->species == species && m->level == level && m->move == move) return true;
    }
    return false;
}

bool pd_spoil_move_ahead(int species, int level, int move) {
    if (!pd_spoil_hiding() || move_shown(species, level, move)) return false;
    int known = pd_spoil_known_level(species);
    return level == 0 ? known == 0 : level > (known > 1 ? known : 1);
}

void pd_spoil_reveal_move(int species, int level, int move) {
    if (!pd_spoil || species <= 0 || species >= PD_SPOIL_SPECIES || move <= 0 || move_shown(species, level, move)) return;
    if (pd_spoil->moveCount >= PD_SPOIL_MOVES) { // the oldest goes
        memmove(pd_spoil->moves, pd_spoil->moves + 1, sizeof pd_spoil->moves - sizeof pd_spoil->moves[0]);
        pd_spoil->moveCount--;
    }
    pd_spoil->moves[pd_spoil->moveCount++] = (struct pd_spoil_move) {(uint16_t) species, (uint16_t) level, (uint16_t) move};
    pd_spoil->dirty = true;
}

static void read_one(int species, bool egg) {
    if (!egg && set_bit(pd_spoil->seen, species)) pd_spoil->dirty = true;
}

// A save just started: no more than one Pokemon to its name (a starter), the Pokedex the same.
static bool early_save(const struct pd_snapshot* s) {
    int mons = 0, caught = 0;
    for (int i = 0; i < s->partyCount; i++) mons += !s->party[i].egg && s->party[i].species > 0;
    if (!s->dexOk) caught = mons;
    for (int i = 0; s->dexOk && i < PD_DEX_BYTES; i++)
        for (uint8_t b = s->dexCaught[i]; b; b &= (uint8_t) (b - 1)) caught++;
    return mons <= 1 && caught <= 1;
}

void pd_spoil_sample(const struct pd_game* g, const struct pd_snapshot* s) {
    (void) g;
    if (!pd_spoil || !s || !s->valid) return;
    memset(pd_spoil->levels, 0, sizeof pd_spoil->levels);
    for (int i = 0; i < s->partyCount && i < PD_PARTY_SIZE; i++) {
        const struct pd_mon* m = &s->party[i];
        read_one(m->species, m->egg);
        if (!m->egg && m->species > 0 && m->species < PD_SPOIL_SPECIES && m->level > pd_spoil->levels[m->species])
            pd_spoil->levels[m->species] = (uint8_t) (m->level > 255 ? 255 : m->level);
    }
    // The battle's Pokemon out (a trainer's still in their balls aren't seen yet).
    for (int b = 0; s->inBattle && b < 4; b++) read_one(s->battlers[b].species, false);
    for (int i = 0; s->inBattle && !s->isTrainer && i < s->wildFoeCount && i < 2; i++)
        read_one(s->wildFoes[i].species, s->wildFoes[i].egg);
    if (pd_spoil->choice != PD_SPOIL_UNANSWERED || pd_spoil->asked) return;
    bool inGame = !s->inBattle && (s->partyCount > 0 || s->posOk);
    if (!inGame) {
        pd_spoil->inGameSamples = 0;
        return;
    }
    if (++pd_spoil->inGameSamples < PD_SPOIL_ASK_AFTER || !early_save(s)) return;
    pd_spoil->asked = true;
    pd_spoil->asking = true;
}

void pd_spoil_page_opened(void) {
    if (!pd_spoil || pd_spoil->choice != PD_SPOIL_UNANSWERED || pd_spoil->asked) return;
    pd_spoil->asked = true;
    pd_spoil->asking = true;
}

// SPDX-License-Identifier: GPL-3.0-or-later
// UNCAUGHT ALERT: see pd_uncaught.h. The idea is PokeDaisy's (docs/CREDITS.md); this code is the project's own.
#include "pd_uncaught.h"

#include <stdio.h>
#include <string.h>

#include "pd_dex.h"
#include "pd_game.h"
#include "pd_gb.h"
#include "pd_snapshot.h"
#include "pd_tables.h"
#include "pd_tr.h"

bool pd_uncaught_supports(const struct pd_game* g) {
    const struct pd_config* c = g ? g->cfg : NULL;
    if (!c || g->autoScan) return false; // AUTO reads no battles
    return c->gb ? c->gb->dexCount > 0 : c->dexBytes > 0;
}

static void foe_of(struct pd_uncaught_foe* f, const struct pd_game* g, const struct pd_snapshot* s,
                   const struct pd_battle_mon* b) {
    memset(f, 0, sizeof *f);
    // A foe the game's tables can't name, or at no real level, is a battle read wrong: no foe (as NUZLOCKE's).
    if (!b->species || b->level < 1 || b->level > 100) return;
    char buf[PD_UNCAUGHT_NAME];
    const char* name = pd_species_name(g, b->species, buf, sizeof buf);
    if (!name || !*name || *name == '#') return;
    int national = pd_dex_national(g, b->species);
    f->dex = national > 0 ? national : b->species;
    f->caught = pd_dex_caught(s, f->dex);
    snprintf(f->name, sizeof f->name, "%s", name);
}

void pd_uncaught_sample_of(struct pd_uncaught_sample* out, const struct pd_game* g, const struct pd_snapshot* s) {
    memset(out, 0, sizeof *out);
    if (!s || !s->valid) return;
    out->valid = true;
    out->inBattle = s->inBattle;
    out->trainer = s->isTrainer;
    out->menuUp = s->battleState == PD_BATTLE_ACTION || s->battleState == PD_BATTLE_MOVE ||
                  s->battleState == PD_BATTLE_BAG_OPEN || s->battleState == PD_BATTLE_PARTY_OPEN;
    out->dexKnown = s->dexOk;
    if (!s->inBattle) return;
    // The opponent's places: left, and right in a double battle (a single one may keep an old foe there).
    for (int p = PD_POS_OPPONENT_LEFT; p < (s->isDouble ? 4 : 2) && out->foeCount < 2; p += 2) {
        struct pd_uncaught_foe f;
        foe_of(&f, g, s, &s->battlers[p]);
        if (f.dex) out->foes[out->foeCount++] = f;
    }
}

void pd_uncaught_reset(struct pd_uncaught* u) { memset(u, 0, sizeof *u); }

bool pd_uncaught_feed(struct pd_uncaught* u, const struct pd_uncaught_sample* s, char* out, size_t len) {
    if (!s->valid) return false; // a read that failed changes nothing
    if (!s->inBattle) {
        u->judged = false;
        u->battleSamples = 0;
        return false;
    }
    u->battleSamples++;
    if (u->judged) return false;
    // A battle opens with the last one's foe still in memory: wait for its menu, or a few samples where none is read.
    if (!s->menuUp && u->battleSamples <= PD_UNCAUGHT_FOE_SAMPLES) return false;
    if (s->foeCount == 0) return false; // not read yet: the next sample may have it
    u->judged = true;
    if (s->trainer || !s->dexKnown) return false;
    const char* names[2];
    int n = 0;
    for (int i = 0; i < s->foeCount; i++) {
        if (s->foes[i].caught) continue;
        if (n == 1 && s->foes[0].dex == s->foes[i].dex) continue; // two of one kind: named once
        names[n++] = s->foes[i].name;
    }
    if (n == 0) return false;
    if (n == 1) snprintf(out, len, pd_tr("You haven't caught %s yet"), names[0]);
    else snprintf(out, len, pd_tr("You haven't caught %s or %s yet"), names[0], names[1]);
    return true;
}

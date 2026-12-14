// SPDX-License-Identifier: GPL-3.0-or-later
// SHINY HUNT: the app's HuntLog.kt and ShinyHunts.kt (see pd_hunt.h).
#include "pd_hunt.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_game.h"
#include "pd_gb.h"
#include "pd_snapshot.h"
#include "pd_tables.h"

const int PD_HUNT_ODDS[PD_HUNT_ODDS_CHOICES] = { 0, 8192, 4096, 2731, 1638, 1365, 1024, 512 };

static const char* const METHODS[PD_HUNT_METHODS] = { "ENCOUNTERS", "RESETS", "EGGS", "BY_HAND" };
static const char* const STATUSES[3] = { "ACTIVE", "ON_HOLD", "FOUND" };

const char* pd_hunt_method_name(int method) {
    static const char* const SHOWN[PD_HUNT_METHODS] = { "ENCOUNTERS", "RESETS", "EGGS", "BY HAND" };
    return method >= 0 && method < PD_HUNT_METHODS ? SHOWN[method] : "";
}

void pd_hunt_number(int n, char* out, size_t len) {
    char digits[16];
    snprintf(digits, sizeof digits, "%d", n < 0 ? -n : n);
    size_t d = strlen(digits), at = 0;
    char buf[24];
    if (n < 0) buf[at++] = '-';
    for (size_t i = 0; i < d; i++) {
        if (i && (d - i) % 3 == 0) buf[at++] = ',';
        buf[at++] = digits[i];
    }
    buf[at] = 0;
    snprintf(out, len, "%s", buf);
}

int pd_hunt_active(const struct pd_hunt_log* log) {
    for (int i = 0; log && i < log->count; i++)
        if (log->hunts[i].status == PD_HUNT_ACTIVE) return i;
    return -1;
}

int pd_hunt_index(const struct pd_hunt_log* log, int64_t id) {
    for (int i = 0; log && i < log->count; i++)
        if (log->hunts[i].id == id) return i;
    return -1;
}

static void remove_at(struct pd_hunt_log* log, int at) {
    memmove(&log->hunts[at], &log->hunts[at + 1], (size_t) (log->count - at - 1) * sizeof(log->hunts[0]));
    log->count--;
}

void pd_hunt_put(struct pd_hunt_log* log, const struct pd_hunt* h) {
    struct pd_hunt copy = *h; // h may point into the log
    for (int i = 0; i < log->count; i++)
        if (copy.status == PD_HUNT_ACTIVE && log->hunts[i].id != copy.id && log->hunts[i].status == PD_HUNT_ACTIVE)
            log->hunts[i].status = PD_HUNT_ON_HOLD;
    int at = pd_hunt_index(log, copy.id);
    if (at >= 0) {
        log->hunts[at] = copy;
        return;
    }
    // A new one goes first; with the log full, the oldest finished hunt makes room (else the oldest).
    if (log->count == PD_HUNT_MAX) {
        int drop = log->count - 1;
        for (int i = log->count - 1; i >= 0; i--)
            if (log->hunts[i].status == PD_HUNT_FOUND) {
                drop = i;
                break;
            }
        remove_at(log, drop);
    }
    memmove(&log->hunts[1], &log->hunts[0], (size_t) log->count * sizeof(log->hunts[0]));
    log->hunts[0] = copy;
    log->count++;
}

void pd_hunt_remove(struct pd_hunt_log* log, int64_t id) {
    int at = pd_hunt_index(log, id);
    if (at >= 0) remove_at(log, at);
}

bool pd_hunt_wants(const struct pd_hunt* h, int species) { return h->target == 0 || species == h->target; }

int pd_hunt_per_hour(const struct pd_hunt* h) {
    return h->playMillis < 60000 ? -1 : (int) (h->count * 3600000.0 / (double) h->playMillis);
}

// ---- The text: HuntLog.encode / decode ----

struct out {
    char* p;
    size_t len, at;
};
static void put(struct out* o, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
static void put(struct out* o, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int w = vsnprintf(o->at < o->len ? o->p + o->at : NULL, o->at < o->len ? o->len - o->at : 0, fmt, ap);
    va_end(ap);
    if (w > 0) o->at += (size_t) w;
}
// HuntLog.clean: no tab or line end inside a field.
static void clean(char* dst, size_t n, const char* src) {
    snprintf(dst, n, "%s", src ? src : "");
    for (char* p = dst; *p; p++)
        if (*p == '\t' || *p == '\n' || *p == '\r') *p = ' ';
}
static void put_shiny(struct out* o, const char* kind, const struct pd_hunt_shiny* s) {
    char name[PD_HUNT_NAME];
    clean(name, sizeof name, s->name);
    put(o, "%s\t%d\t%s\t%d\t%lld\n", kind, s->species, name, s->count, (long long) s->at);
}

size_t pd_hunt_encode(const struct pd_hunt_log* log, char* out, size_t len) {
    struct out o = { out, len, 0 };
    if (len) out[0] = 0;
    put(&o, "v1\n");
    for (int i = 0; i < log->count; i++) {
        const struct pd_hunt* h = &log->hunts[i];
        char name[PD_HUNT_NAME];
        clean(name, sizeof name, h->targetName);
        put(&o, "hunt\t%lld\t%s\t%d\t%s\t%d\t%d\t%lld\t%s\t%lld\t%d\n", (long long) h->id, METHODS[h->method], h->target, name,
            h->count, h->odds, (long long) h->playMillis, STATUSES[h->status], (long long) h->ended, h->step);
        for (int k = 0; k < h->phaseCount; k++) put_shiny(&o, "phase", &h->phases[k]);
        if (h->hasFound) put_shiny(&o, "found", &h->found);
    }
    if (len) out[o.at < len ? o.at : len - 1] = 0;
    return o.at;
}

// A field as a whole number: digits only (an optional minus), else false.
static bool num(const char* s, long long* v) {
    if (!s || !*s) return false;
    char* end;
    long long n = strtoll(s, &end, 10);
    if (*end) return false;
    *v = n;
    return true;
}
static int word(const char* s, const char* const* words, int n) {
    for (int i = 0; s && i < n; i++)
        if (!strcmp(s, words[i])) return i;
    return -1;
}
static bool shiny_of(char** f, int n, struct pd_hunt_shiny* s) {
    long long species, count, at;
    if (n < 5 || !num(f[1], &species) || !num(f[3], &count) || !num(f[4], &at)) return false;
    memset(s, 0, sizeof *s);
    s->species = (int) species;
    s->count = (int) count;
    s->at = at;
    snprintf(s->name, sizeof s->name, "%s", f[2]);
    return true;
}

void pd_hunt_decode(struct pd_hunt_log* log, const char* text) {
    memset(log, 0, sizeof *log);
    if (!text) return;
    char line[512];
    bool lastOk = false; // a phase / found line belongs to the hunt before it
    while (*text) {
        size_t n = strcspn(text, "\n");
        size_t k = n < sizeof line - 1 ? n : sizeof line - 1;
        memcpy(line, text, k);
        line[k] = 0;
        if (k && line[k - 1] == '\r') line[k - 1] = 0;
        text += n + (text[n] == '\n');
        char* f[12];
        int fc = 0;
        for (char* p = line; fc < 12;) {
            f[fc++] = p;
            char* tab = strchr(p, '\t');
            if (!tab) break;
            *tab = 0;
            p = tab + 1;
        }
        if (!strcmp(f[0], "hunt")) {
            lastOk = false;
            long long id, target, count, odds, play, ended, step = 1;
            int method = fc > 2 ? word(f[2], METHODS, PD_HUNT_METHODS) : -1, status = fc > 8 ? word(f[8], STATUSES, 3) : -1;
            if (fc < 10 || !num(f[1], &id) || method < 0 || !num(f[3], &target) || !num(f[5], &count) || !num(f[6], &odds) ||
                !num(f[7], &play) || status < 0 || !num(f[9], &ended) || log->count == PD_HUNT_MAX)
                continue;
            // A hunt kept before STEP (ten fields) counts one at a time.
            if (fc < 11 || !num(f[10], &step) || step < 1 || step > PD_HUNT_STEP_CHOICES) step = 1;
            struct pd_hunt* h = &log->hunts[log->count++];
            memset(h, 0, sizeof *h);
            h->id = id;
            h->method = method;
            h->target = (int) target;
            snprintf(h->targetName, sizeof h->targetName, "%s", f[4]);
            h->count = count < 0 ? 0 : (int) count;
            h->odds = odds < 0 ? 0 : (int) odds;
            h->playMillis = play < 0 ? 0 : play;
            h->status = status;
            h->ended = ended;
            h->step = (int) step;
            lastOk = true;
        } else if (lastOk && !strcmp(f[0], "phase")) {
            struct pd_hunt* h = &log->hunts[log->count - 1];
            struct pd_hunt_shiny s;
            if (!shiny_of(f, fc, &s)) continue;
            if (h->phaseCount == PD_HUNT_PHASES) {
                memmove(&h->phases[0], &h->phases[1], (PD_HUNT_PHASES - 1) * sizeof h->phases[0]);
                h->phaseCount--;
            }
            h->phases[h->phaseCount++] = s;
        } else if (lastOk && !strcmp(f[0], "found")) {
            struct pd_hunt* h = &log->hunts[log->count - 1];
            if (shiny_of(f, fc, &h->found)) h->hasFound = true;
        }
    }
    // One active at most: the first wins.
    bool seen = false;
    for (int i = 0; i < log->count; i++)
        if (log->hunts[i].status == PD_HUNT_ACTIVE) {
            if (seen) log->hunts[i].status = PD_HUNT_ON_HOLD;
            seen = true;
        }
}

// ---- Odds ----

double pd_hunt_chance_by(int count, int odds) {
    if (odds <= 1) return 1.0;
    return 1.0 - pow(1.0 - 1.0 / odds, count);
}

int pd_hunt_count_for(double chance, int odds) {
    if (odds <= 1) return 1;
    return (int) ceil(log(1.0 - chance) / log(1.0 - 1.0 / odds));
}

bool pd_hunt_next_milestone(int count, int odds, int* pct, int* at) {
    static const int STEPS[4] = { 50, 75, 90, 99 };
    for (int i = 0; i < 4; i++) {
        int n = pd_hunt_count_for(STEPS[i] / 100.0, odds);
        if (n > count) {
            *pct = STEPS[i];
            *at = n;
            return true;
        }
    }
    return false;
}

// ---- The counter: HuntCounter ----

void pd_hunt_counter_reset(struct pd_hunt_counter* c) {
    c->battleCounted = c->battleShinyReported = false;
    c->sinceBattle = -1; // none since: Int.MAX_VALUE
    c->partyKnown = false;
    c->partyCount = 0;
    c->armed = true;
}

void pd_hunt_counter_restart(struct pd_hunt_counter* c) {
    pd_hunt_counter_reset(c);
    c->armed = false;
    c->lastRoll = 0;
}

// RESETS: the first Pokemon read after a load is the try; the same one as last time isn't a new one.
static void rolled(struct pd_hunt_counter* c, int method, const struct pd_hunt_mon* m, struct pd_hunt_step* st) {
    if (method != PD_HUNT_RESETS || !c->armed) return;
    c->armed = false;
    if (m->personality && m->personality == c->lastRoll) {
        st->repeat = true;
        snprintf(st->repeatName, sizeof st->repeatName, "%s", m->name);
    } else {
        st->add++;
    }
    c->lastRoll = m->personality;
}

static bool since_more(const struct pd_hunt_counter* c, int n) { return c->sinceBattle < 0 || c->sinceBattle > n; }

struct pd_hunt_step pd_hunt_counter_sample(struct pd_hunt_counter* c, int method, const struct pd_hunt_sample* s) {
    struct pd_hunt_step st;
    memset(&st, 0, sizeof st);
    if (s->inBattle) {
        c->sinceBattle = 0;
        if (s->wild && s->foeCount > 0) {
            if (!c->battleCounted) {
                c->battleCounted = true;
                if (method == PD_HUNT_ENCOUNTERS) st.add += s->foeCount;
                rolled(c, method, &s->foes[0], &st);
            }
            if (!c->battleShinyReported)
                for (int i = 0; i < s->foeCount; i++)
                    if (s->foes[i].shiny) {
                        st.hasShiny = true;
                        st.shiny = s->foes[i];
                        c->battleShinyReported = true;
                        break;
                    }
        }
    } else {
        c->battleCounted = c->battleShinyReported = false;
        if (c->sinceBattle >= 0 && c->sinceBattle < 1000000) c->sinceBattle++;
    }
    // RESETS, back before the gift: no party at all is a real reading then, so the Pokemon that joins next is the try.
    if (!s->inBattle && s->partyCount == 0 && c->armed) {
        c->partyKnown = true;
        c->partyCount = 0;
    }
    // The party: hatches and new members, read only out of battle.
    bool allKnown = s->partyCount > 0;
    for (int i = 0; i < s->partyCount; i++) allKnown &= s->party[i].personality != 0;
    if (!s->inBattle && allKnown) {
        if (c->partyKnown) {
            for (int i = 0; i < s->partyCount; i++) {
                const struct pd_hunt_mon* m = &s->party[i];
                int was = -1; // -1 = new, else 0 / 1: an egg before
                for (int k = 0; k < c->partyCount; k++)
                    if (c->partyPid[k] == m->personality) was = c->partyEgg[k];
                bool hatched = was == 1 && !m->egg;
                // A gift or a starter: only a RESETS hunt looks (else a shiny taken out of the PC would count).
                bool joined = method == PD_HUNT_RESETS && was < 0 && !m->egg && since_more(c, PD_HUNT_JUST_CAUGHT);
                if (hatched && method == PD_HUNT_EGGS) st.add++;
                if (joined) rolled(c, method, m, &st);
                if ((hatched || joined) && m->shiny && !st.hasShiny) {
                    st.hasShiny = true;
                    st.shiny = *m;
                }
            }
        }
        c->partyKnown = true;
        c->partyCount = s->partyCount;
        for (int i = 0; i < s->partyCount; i++) {
            c->partyPid[i] = s->party[i].personality;
            c->partyEgg[i] = s->party[i].egg;
        }
    }
    return st;
}

bool pd_hunt_reset_between(uint32_t before, uint32_t now) { return before > 0 && now > 0 && (uint64_t) now + 120 < before; }

// ---- A sample from the snapshot ----

static void mon_of(struct pd_hunt_mon* out, const struct pd_game* g, const struct pd_mon* m) {
    memset(out, 0, sizeof *out);
    out->egg = m->egg || m->species == PD_SPECIES_EGG;
    out->species = out->egg ? 0 : m->species;
    out->personality = m->personality;
    out->shiny = m->shiny;
    if (out->species) pd_species_name(g, out->species, out->name, sizeof out->name);
}

void pd_hunt_sample_of(struct pd_hunt_sample* out, const struct pd_game* g, const struct pd_snapshot* s) {
    memset(out, 0, sizeof *out);
    if (!s || !s->valid) return;
    out->valid = true;
    out->inBattle = s->inBattle;
    out->wild = s->inBattle && !s->isTrainer;
    out->frame = s->frame;
    for (int i = 0; out->wild && i < s->wildFoeCount && i < 2; i++) {
        struct pd_hunt_mon* f = &out->foes[out->foeCount++];
        mon_of(f, g, &s->wildFoes[i]);
        // The battler's own shiny check where the party read has none.
        for (int b = 1; b < 4; b += 2)
            if (s->battlers[b].species == s->wildFoes[i].species && s->battlers[b].shiny) f->shiny = true;
    }
    for (int i = 0; i < s->partyCount && i < 6; i++) mon_of(&out->party[out->partyCount++], g, &s->party[i]);
}

// ---- The host's hunts: ShinyHunts ----

static void store(struct pd_hunts* h, const struct pd_hunt* hunt) {
    pd_hunt_put(&h->log, hunt);
    h->dirty = true;
}

void pd_hunts_load(struct pd_hunts* h, const char* text) {
    int odds = h->gameOdds;
    memset(h, 0, sizeof *h);
    h->gameOdds = odds > 0 ? odds : PD_HUNT_NORMAL_ODDS;
    pd_hunt_decode(&h->log, text);
    // A game starting is a reset too: its first Pokemon is a try.
    pd_hunt_counter_restart(&h->counter);
    pd_hunt_counter_reset(&h->counter);
}

bool pd_hunts_supports(const struct pd_game* g) {
    const struct pd_config* c = g ? g->cfg : NULL;
    if (!c || g->autoScan) return false; // AUTO reads no battles
    return !c->gb || c->gb->gen != 1;
}

bool pd_hunts_reads(const struct pd_game* g) {
    const struct pd_config* c = g ? g->cfg : NULL;
    if (!c || c->gb) return false;
    const struct pd_party_layout* l = c->partyLayout ? c->partyLayout : &pd_party_layout_vanilla;
    return g->shinyBelow > 0 || l->shinyBelow > 0 || l->shinyBitsMask;
}

const struct pd_hunt* pd_hunts_active(const struct pd_hunts* h) {
    int i = h ? pd_hunt_active(&h->log) : -1;
    return i < 0 ? NULL : &h->log.hunts[i];
}

int pd_hunts_odds(const struct pd_hunts* h, const struct pd_hunt* hunt) {
    if (hunt && hunt->odds > 0) return hunt->odds;
    return h && h->gameOdds > 0 ? h->gameOdds : PD_HUNT_NORMAL_ODDS;
}

static void add_phase(struct pd_hunt* h, const struct pd_hunt_shiny* s) {
    if (h->phaseCount == PD_HUNT_PHASES) {
        memmove(&h->phases[0], &h->phases[1], (PD_HUNT_PHASES - 1) * sizeof h->phases[0]);
        h->phaseCount--;
    }
    h->phases[h->phaseCount++] = *s;
}

bool pd_hunts_sample(struct pd_hunts* h, const struct pd_hunt_sample* s, bool reads, int64_t now, struct pd_hunt_found* out) {
    memset(out, 0, sizeof *out);
    if (!s->inBattle) h->shinyBattle = false;
    int at = pd_hunt_active(&h->log);
    if (at < 0 || !s->valid) {
        h->lastSampleAt = 0;
        return false;
    }
    struct pd_hunt next = h->log.hunts[at];
    int64_t gap = h->lastSampleAt ? now - h->lastSampleAt : 0;
    if (gap < 0) gap = 0;
    if (gap > PD_HUNT_MAX_GAP_MS) gap = PD_HUNT_MAX_GAP_MS;
    h->lastSampleAt = now;
    // The game reset itself (its own A + B + START + SELECT): its frame counter starts over, as after a state load.
    if (pd_hunt_reset_between(h->lastFrames, s->frame)) pd_hunt_counter_reset(&h->counter);
    h->lastFrames = s->frame;
    struct pd_hunt_step st;
    memset(&st, 0, sizeof st);
    if (reads) st = pd_hunt_counter_sample(&h->counter, next.method, s);
    bool changed = st.add != 0;
    next.count += st.add;
    next.playMillis += gap;
    if (st.hasShiny) {
        h->holdUntil = now + PD_HUNT_HOLD_MS;
        if (s->inBattle) h->shinyBattle = true;
        struct pd_hunt_shiny met = { .species = st.shiny.species, .count = next.count, .at = now };
        snprintf(met.name, sizeof met.name, "%s", st.shiny.name);
        out->any = true;
        out->count = next.count;
        out->species = st.shiny.species;
        snprintf(out->name, sizeof out->name, "%s", st.shiny.name);
        if (pd_hunt_wants(&next, st.shiny.species)) {
            next.hasFound = true;
            next.found = met;
            next.status = PD_HUNT_FOUND;
            next.ended = now;
        } else {
            out->phase = true;
            add_phase(&next, &met);
        }
        changed = true;
    }
    if (st.repeat && !out->any) {
        out->any = out->repeat = true;
        out->count = next.count;
        snprintf(out->name, sizeof out->name, "%s", st.repeatName);
    }
    if (changed) {
        store(h, &next);
    } else if (gap) { // time alone: kept, written now and then (timeDirty)
        h->log.hunts[at].playMillis = next.playMillis;
        h->timeDirty = true;
    }
    return out->any;
}

void pd_hunt_found_text(const struct pd_hunt_found* f, char* out, size_t len) {
    if (f->repeat) snprintf(out, len, "Same %s as last time: wait a moment longer before you go", f->name);
    else if (f->phase) snprintf(out, len, "SHINY %s! A phase after %d: the hunt goes on", f->name, f->count);
    else snprintf(out, len, "SHINY %s! Found after %d", f->name, f->count);
}

void pd_hunts_state_loaded(struct pd_hunts* h) {
    pd_hunt_counter_reset(&h->counter);
    h->lastFrames = 0;
    h->shinyBattle = false;
}

bool pd_hunts_load_held(const struct pd_hunts* h, int64_t now) { return h && (h->shinyBattle || now < h->holdUntil); }

void pd_hunts_new(struct pd_hunts* h, int method, int target, const char* targetName, int64_t now) {
    pd_hunt_counter_restart(&h->counter);
    struct pd_hunt n;
    memset(&n, 0, sizeof n);
    n.id = now;
    // Two in one millisecond (a test, a double tap): still apart.
    while (pd_hunt_index(&h->log, n.id) >= 0) n.id++;
    n.method = method >= 0 && method < PD_HUNT_METHODS ? method : PD_HUNT_ENCOUNTERS;
    n.target = target;
    snprintf(n.targetName, sizeof n.targetName, "%s", target && targetName ? targetName : "");
    n.status = PD_HUNT_ACTIVE;
    n.step = 1;
    store(h, &n);
}

void pd_hunts_update(struct pd_hunts* h, const struct pd_hunt* hunt) { store(h, hunt); }

void pd_hunts_add(struct pd_hunts* h, int n) {
    int at = pd_hunt_active(&h->log);
    if (at < 0) return;
    struct pd_hunt next = h->log.hunts[at];
    next.count = next.count + n < 0 ? 0 : next.count + n;
    store(h, &next);
}

void pd_hunts_hold(struct pd_hunts* h, int64_t id) {
    int at = pd_hunt_index(&h->log, id);
    if (at < 0) return;
    struct pd_hunt next = h->log.hunts[at];
    next.status = PD_HUNT_ON_HOLD;
    store(h, &next);
}

void pd_hunts_resume(struct pd_hunts* h, int64_t id) {
    int at = pd_hunt_index(&h->log, id);
    if (at < 0) return;
    pd_hunt_counter_restart(&h->counter);
    struct pd_hunt next = h->log.hunts[at];
    next.status = PD_HUNT_ACTIVE;
    next.hasFound = false;
    next.ended = 0;
    store(h, &next);
}

void pd_hunts_mark_found(struct pd_hunts* h, int64_t id, int64_t now) {
    int at = pd_hunt_index(&h->log, id);
    if (at < 0) return;
    struct pd_hunt next = h->log.hunts[at];
    next.status = PD_HUNT_FOUND;
    next.hasFound = true;
    memset(&next.found, 0, sizeof next.found);
    next.found.species = next.target;
    next.found.count = next.count;
    next.found.at = now;
    snprintf(next.found.name, sizeof next.found.name, "%s", next.targetName);
    next.ended = now;
    store(h, &next);
}

void pd_hunts_delete(struct pd_hunts* h, int64_t id) {
    pd_hunt_remove(&h->log, id);
    h->dirty = true;
}

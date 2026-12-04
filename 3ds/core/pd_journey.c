// JOURNEY: see pd_journey.h.
#include "pd_journey.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_dex.h"
#include "pd_fame.h"
#include "pd_guide.h"
#include "pd_nuzlocke.h"
#include "pd_tables.h"

// More new catches than this in one sample (half a second of play) is another save, not a catch.
#define BURST 6

void pd_journey_reset(struct pd_journey* j) { memset(j, 0, sizeof *j); }

static void clean(char* s) {
    for (; *s; s++)
        if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' ';
}

static void add(struct pd_journey* j, const struct pd_snapshot* s, long long now, int kind, const char* title,
                const char* detail) {
    if (j->count >= PD_JOURNEY_MAX) {
        // Full: the oldest catch goes (else the oldest line), so badges and bosses stay.
        int drop = 0;
        for (int i = 0; i < j->count; i++)
            if (j->events[i].kind == PD_J_CATCH) {
                drop = i;
                break;
            }
        if (j->events[drop].kind >= 0 && j->events[drop].kind < PD_J_KINDS) j->dropped[j->events[drop].kind]++;
        memmove(&j->events[drop], &j->events[drop + 1], (size_t) (j->count - drop - 1) * sizeof j->events[0]);
        j->count--;
    }
    struct pd_journey_event* e = &j->events[j->count++];
    memset(e, 0, sizeof *e);
    e->at = now;
    e->hours = s->playHours;
    e->minutes = s->playMinutes;
    e->kind = kind;
    snprintf(e->title, sizeof e->title, "%s", title ? title : "");
    snprintf(e->detail, sizeof e->detail, "%s", detail ? detail : "");
    clean(e->title);
    clean(e->detail);
    j->dirty = true;
}

static const char* const ORDINAL[8] = { "First", "Second", "Third", "Fourth", "Fifth", "Sixth", "Seventh", "Eighth" };

// The state this sample shows.
struct state {
    int badges;
    uint8_t bosses[PD_JOURNEY_BOSSES / 8];
    bool champion;
};

static void read_state(struct state* st, const struct pd_game* g, const struct pd_snapshot* s) {
    memset(st, 0, sizeof *st);
    if (g->cfg && g->cfg->badgeFlag > 0 && s->flagsOk)
        for (int i = 0; i < 8; i++)
            if (pd_flag(s, g->cfg->badgeFlag + i)) st->badges |= 1 << i;
    const struct pd_guide* gd = s->flagsOk ? pd_guide_for(g) : NULL;
    for (int i = 0; gd && i < gd->bossCount && i < PD_JOURNEY_BOSSES; i++)
        if (pd_boss_done(&gd->bosses[i], s)) st->bosses[i / 8] |= (uint8_t) (1u << (i % 8));
    st->champion = pd_fame_champion(g, s, NULL, NULL);
}

static int bits(int v) {
    int n = 0;
    for (; v; v &= v - 1) n++;
    return n;
}

// Notes where the save stands, with no lines for it.
static void prime(struct pd_journey* j, const struct pd_game* g, const struct pd_snapshot* s, const struct state* st,
                  const struct pd_nuz_run* nuz) {
    j->primed = true;
    j->badges = st->badges;
    memcpy(j->bosses, st->bosses, sizeof j->bosses);
    memcpy(j->caught, s->dexOk ? s->dexCaught : j->caught, sizeof j->caught);
    if (!s->dexOk) memset(j->caught, 0, sizeof j->caught);
    j->shinyCount = 0;
    for (int i = 0; i < s->partyCount && i < 6; i++)
        if (s->party[i].shiny && j->shinyCount < PD_JOURNEY_SHINIES) j->shinies[j->shinyCount++] = s->party[i].personality;
    j->fallenCount = 0;
    if (nuz)
        for (int i = 0; i < nuz->monCount; i++) j->fallenCount += nuz->mons[i].dead;
    j->champion = st->champion;
    j->dirty = true;
    (void) g;
}

int pd_journey_sample(struct pd_journey* j, const struct pd_game* g, const struct pd_snapshot* s,
                      const struct pd_nuz_run* nuz, long long now) {
    if (!j || !g || !s || !s->valid || !s->flagsOk) return 0;
    struct state st;
    read_state(&st, g, s);
    int before = j->count;
    char title[PD_JOURNEY_TEXT], detail[PD_JOURNEY_TEXT], name[32];

    // Another save: badges or bosses gone, or a pile of catches at once. Started over from here.
    int newCatches = 0;
    if (s->dexOk)
        for (int i = 0; i < PD_DEX_BYTES; i++) newCatches += bits(s->dexCaught[i] & ~j->caught[i]);
    bool lost = (j->badges & ~st.badges) != 0;
    for (int i = 0; i < (int) sizeof st.bosses && !lost; i++) lost = (j->bosses[i] & ~st.bosses[i]) != 0;
    if (!j->primed || lost || newCatches > BURST) {
        bool fresh = !j->primed && !j->count;
        prime(j, g, s, &st, nuz);
        if (fresh || lost) {
            const char* where = s->posOk ? pd_mapsec_name(g, s->mapsec) : NULL;
            add(j, s, now, PD_J_START, fresh ? "Journey log started" : "Another save",
                where && *where ? where : NULL);
        }
        return j->count - before;
    }

    // Badges, counted as they come (the fourth badge earned, whichever gym gave it).
    int had = bits(j->badges);
    for (int i = 0; i < 8; i++)
        if ((st.badges >> i & 1) && !(j->badges >> i & 1)) {
            snprintf(title, sizeof title, "%s badge", ORDINAL[had < 8 ? had : 7]);
            had++;
            const char* where = s->posOk ? pd_mapsec_name(g, s->mapsec) : NULL;
            add(j, s, now, PD_J_BADGE, title, where && *where ? where : NULL);
        }
    j->badges = st.badges;

    // Bosses beaten (a gym leader's badge already says it: a boss line for the others).
    const struct pd_guide* gd = pd_guide_for(g);
    for (int i = 0; gd && i < gd->bossCount && i < PD_JOURNEY_BOSSES; i++) {
        bool now_ = st.bosses[i / 8] >> (i % 8) & 1, was = j->bosses[i / 8] >> (i % 8) & 1;
        if (now_ && !was) {
            const struct pd_boss* b = &gd->bosses[i];
            snprintf(title, sizeof title, "Beat %s", b->title ? b->title : "a boss");
            add(j, s, now, PD_J_BOSS, title, b->where);
        }
    }
    memcpy(j->bosses, st.bosses, sizeof j->bosses);

    // New catches, by national number.
    if (s->dexOk) {
        for (int n = 1; n <= PD_DEX_BYTES * 8; n++) {
            int k = (n - 1) / 8, b = (n - 1) % 8;
            if ((s->dexCaught[k] >> b & 1) && !(j->caught[k] >> b & 1)) {
                int species = pd_dex_species(g, n);
                const char* nm = species ? pd_species_name(g, species, name, sizeof name) : NULL;
                if (nm && *nm) snprintf(title, sizeof title, "Caught %s", nm);
                else snprintf(title, sizeof title, "Caught No. %d", n);
                const char* where = s->posOk ? pd_mapsec_name(g, s->mapsec) : NULL;
                add(j, s, now, PD_J_CATCH, title, where && *where ? where : NULL);
            }
        }
        memcpy(j->caught, s->dexCaught, sizeof j->caught);
    }

    // A shiny in the party not seen before.
    for (int i = 0; i < s->partyCount && i < 6; i++) {
        const struct pd_mon* m = &s->party[i];
        if (!m->shiny || m->egg) continue;
        bool seen = false;
        for (int k = 0; k < j->shinyCount && !seen; k++) seen = j->shinies[k] == m->personality;
        if (seen) continue;
        if (j->shinyCount < PD_JOURNEY_SHINIES) j->shinies[j->shinyCount++] = m->personality;
        const char* nm = m->nickname[0] ? m->nickname : pd_species_name(g, m->species, name, sizeof name);
        snprintf(title, sizeof title, "%s %s", j->shinyCount == 1 ? "First shiny:" : "Shiny:", nm ? nm : "?");
        snprintf(detail, sizeof detail, "Lv%d", m->level);
        add(j, s, now, PD_J_SHINY, title, detail);
    }

    // NUZLOCKE: partners fallen since.
    if (nuz) {
        int dead = 0;
        for (int i = 0; i < nuz->monCount; i++) {
            const struct pd_nuz_mon* m = &nuz->mons[i];
            if (!m->dead) continue;
            if (++dead <= j->fallenCount) continue;
            snprintf(title, sizeof title, "%s fell", m->name);
            if (m->diedIn[0]) snprintf(detail, sizeof detail, "Lv%d, %s", m->diedLevel, m->diedIn);
            else snprintf(detail, sizeof detail, "Lv%d", m->diedLevel);
            add(j, s, now, PD_J_FALLEN, title, detail);
        }
        j->fallenCount = dead;
    }

    if (st.champion && !j->champion) add(j, s, now, PD_J_CHAMPION, "Became champion", "Hall of Fame");
    j->champion = st.champion;
    return j->count - before;
}

int pd_journey_count(const struct pd_journey* j, int kind) {
    int n = 0;
    for (int i = 0; i < j->count; i++) n += kind == PD_J_KINDS || j->events[i].kind == kind;
    return n;
}

int pd_journey_total(const struct pd_journey* j, int kind) {
    if (kind < 0 || kind >= PD_J_KINDS) return pd_journey_count(j, kind);
    return pd_journey_count(j, kind) + j->dropped[kind];
}

// Appends to a growing buffer, counting what it would need.
struct out {
    char* p;
    size_t n, len;
};
static void put(struct out* o, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
static void put(struct out* o, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char* at = o->p && o->len < o->n ? o->p + o->len : NULL;
    size_t room = at ? o->n - o->len : 0;
    int w = vsnprintf(at, room, fmt, ap);
    va_end(ap);
    if (w > 0) o->len += (size_t) w;
}

static void hex(struct out* o, const uint8_t* b, size_t n) {
    for (size_t i = 0; i < n; i++) put(o, "%02x", b[i]);
}

size_t pd_journey_encode(const struct pd_journey* j, char* out, size_t n) {
    struct out o = { out, n, 0 };
    if (out && n) out[0] = 0;
    put(&o, "v1\n");
    if (j->primed) {
        put(&o, "state\t%d\t%d\t%d\n", j->badges, j->fallenCount, j->champion ? 1 : 0);
        put(&o, "bosses\t");
        hex(&o, j->bosses, sizeof j->bosses);
        put(&o, "\ncaught\t");
        hex(&o, j->caught, sizeof j->caught);
        put(&o, "\nshinies");
        for (int i = 0; i < j->shinyCount; i++) put(&o, "\t%08x", (unsigned) j->shinies[i]);
        put(&o, "\n");
    }
    bool anyDropped = false;
    for (int k = 0; k < PD_J_KINDS; k++) anyDropped |= j->dropped[k] != 0;
    if (anyDropped) {
        put(&o, "dropped");
        for (int k = 0; k < PD_J_KINDS; k++) put(&o, "\t%d", j->dropped[k]);
        put(&o, "\n");
    }
    for (int i = 0; i < j->count; i++) {
        const struct pd_journey_event* e = &j->events[i];
        put(&o, "e\t%lld\t%d\t%d\t%d\t%s\t%s\n", e->at, e->hours, e->minutes, e->kind, e->title, e->detail);
    }
    if (out && n && o.len >= n) out[n - 1] = 0;
    return o.len;
}

static void unhex(const char* s, uint8_t* b, size_t n) {
    for (size_t i = 0; i < n && s[2 * i] && s[2 * i + 1]; i++) {
        char t[3] = { s[2 * i], s[2 * i + 1], 0 };
        b[i] = (uint8_t) strtoul(t, NULL, 16);
    }
}

bool pd_journey_decode(struct pd_journey* j, const char* text) {
    if (!text || strncmp(text, "v1", 2)) return false;
    pd_journey_reset(j);
    const char* p = text;
    while (*p) {
        const char* e = strchr(p, '\n');
        size_t len = e ? (size_t) (e - p) : strlen(p);
        char line[1024];
        if (len >= sizeof line) len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        if (len && line[len - 1] == '\r') line[len - 1] = 0;
        if (!strncmp(line, "shinies", 7)) {
            for (char* t = line + 7; *t == '\t' && j->shinyCount < PD_JOURNEY_SHINIES;)
                j->shinies[j->shinyCount++] = (uint32_t) strtoul(t + 1, &t, 16);
            if (!e) break;
            p = e + 1;
            continue;
        }
        char* f[8] = { line };
        int nf = 1;
        for (char* t = line; nf < 8 && (t = strchr(t, '\t'));) {
            *t++ = 0;
            f[nf++] = t;
        }
        if (!strcmp(f[0], "state") && nf >= 4) {
            j->primed = true;
            j->badges = atoi(f[1]);
            j->fallenCount = atoi(f[2]);
            j->champion = atoi(f[3]) != 0;
        } else if (!strcmp(f[0], "dropped")) {
            for (int k = 0; k < PD_J_KINDS && k + 1 < nf; k++) j->dropped[k] = atoi(f[k + 1]) > 0 ? atoi(f[k + 1]) : 0;
        } else if (!strcmp(f[0], "bosses") && nf >= 2) {
            unhex(f[1], j->bosses, sizeof j->bosses);
        } else if (!strcmp(f[0], "caught") && nf >= 2) {
            unhex(f[1], j->caught, sizeof j->caught);
        } else if (!strcmp(f[0], "e") && nf >= 6 && j->count < PD_JOURNEY_MAX) {
            struct pd_journey_event* ev = &j->events[j->count++];
            ev->at = atoll(f[1]);
            ev->hours = atoi(f[2]);
            ev->minutes = atoi(f[3]);
            ev->kind = atoi(f[4]);
            if (ev->kind < 0 || ev->kind >= PD_J_KINDS) ev->kind = PD_J_START;
            snprintf(ev->title, sizeof ev->title, "%s", f[5]);
            snprintf(ev->detail, sizeof ev->detail, "%s", nf >= 7 ? f[6] : "");
        }
        if (!e) break;
        p = e + 1;
    }
    return true;
}

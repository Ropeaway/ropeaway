// SPDX-License-Identifier: GPL-3.0-or-later
// WEEKLY CHALLENGES: the weekly file read, the progress counted from JOURNEY's lines. See pd_challenge.h.
#include "pd_challenge.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_journey.h"
#include "pd_snapshot.h"

static const char* const GOAL_KEY[PD_CH_GOALS] = { "badges", "catches", "bosses", "shinies" };
static const int GOAL_KIND[PD_CH_GOALS] = { PD_J_BADGE, PD_J_CATCH, PD_J_BOSS, PD_J_SHINY };

long long pd_challenge_day(const char* d) {
    if (!d || strlen(d) != 10 || d[4] != '-' || d[7] != '-') return -1;
    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char) d[i])) return -1;
    int y = atoi(d), m = atoi(d + 5), day = atoi(d + 8);
    if (y < 2000 || y > 2200 || m < 1 || m > 12 || day < 1 || day > 31) return -1;
    // Days from 1970-01-01 (H. Hinnant's days_from_civil).
    y -= m <= 2;
    long long era = y / 400;
    long long yoe = y - era * 400;
    long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + doe - 719468) * 86400;
}

bool pd_challenge_file_ok(const char* text, size_t len) {
    if (!text || len < 3 || len > PD_CHALLENGE_FILE_MAX) return false;
    for (size_t i = 0; i < len; i++)
        if (!text[i]) return false; // text only
    // The first line that isn't a comment or blank says v1.
    const char* p = text;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p != '#') break;
        while (*p && *p != '\n') p++;
    }
    return !strncmp(p, "v1", 2) && (p[2] == '\n' || p[2] == '\r' || !p[2]);
}

// Printable ASCII only, trimmed (it's drawn with the companion's font and kept in a text file).
static void copy_clean(char* out, size_t n, const char* s, size_t len) {
    size_t o = 0;
    for (size_t i = 0; i < len && o + 1 < n; i++) {
        unsigned char ch = (unsigned char) s[i];
        out[o++] = ch >= 32 && ch < 127 ? (char) ch : ' ';
    }
    while (o && out[o - 1] == ' ') o--;
    out[o] = 0;
}

static int number(const char* v, int lo, int hi) {
    char* end;
    long n = strtol(v, &end, 10);
    while (*end == ' ') end++;
    if (end == v || *end || n < lo || n > hi) return -1;
    return (int) n;
}

int pd_challenge_parse(const char* text, long long now, struct pd_challenge_week* w) {
    memset(w, 0, sizeof *w);
    w->startAsked = -1;
    if (!text || !pd_challenge_file_ok(text, strlen(text))) return 0;
    bool inWeek = false, done = false;
    struct pd_challenge* cur = NULL;
    for (const char* p = text; *p && !done;) {
        const char* eol = strchr(p, '\n');
        size_t len = eol ? (size_t) (eol - p) : strlen(p);
        char line[160];
        copy_clean(line, sizeof line, p, len < sizeof line ? len : sizeof line - 1);
        p = eol ? eol + 1 : p + len;
        char* sp = strchr(line, ' ');
        if (!line[0] || line[0] == '#' || !sp) continue;
        *sp = 0;
        const char* key = line;
        const char* val = sp + 1;
        while (*val == ' ') val++;
        if (!strcmp(key, "week")) {
            if (inWeek) {
                done = true; // the next week starts: this one's whole
                break;
            }
            long long from = pd_challenge_day(val);
            if (from >= 0 && now >= from && now < from + 7 * 86400LL) {
                inWeek = true;
                snprintf(w->week, sizeof w->week, "%s", val);
                w->from = from;
                w->to = from + 7 * 86400LL;
            }
            cur = NULL;
            continue;
        }
        if (!inWeek) continue;
        if (!strcmp(key, "challenge")) {
            cur = NULL;
            if (w->count >= PD_CHALLENGE_MAX || !*val) continue;
            cur = &w->list[w->count++];
            memset(cur, 0, sizeof *cur);
            cur->goal = -1;
            cur->startMinutes = -1;
            // Ids go in a tab separated file: letters, digits, - and _ only.
            size_t o = 0;
            for (const char* q = val; *q && o + 1 < sizeof cur->id; q++)
                if (isalnum((unsigned char) *q) || *q == '-' || *q == '_') cur->id[o++] = *q;
            cur->id[o] = 0;
            memcpy(cur->title, cur->id, sizeof cur->id); // a title until the file gives one
            continue;
        }
        if (!cur) continue;
        if (!strcmp(key, "title")) snprintf(cur->title, sizeof cur->title, "%s", val);
        else if (!strcmp(key, "goal")) {
            char kind[16] = {0};
            const char* n = strchr(val, ' ');
            if (!n || (size_t) (n - val) >= sizeof kind) continue;
            memcpy(kind, val, (size_t) (n - val));
            for (int g = 0; g < PD_CH_GOALS; g++)
                if (!strcmp(kind, GOAL_KEY[g])) {
                    int c = number(n + 1, 1, PD_CHALLENGE_MAX_COUNT);
                    if (c > 0) cur->goal = g, cur->count = c;
                }
        } else if (!strcmp(key, "cap")) cur->cap = number(val, 1, 100) < 0 ? 0 : number(val, 1, 100);
        else if (!strcmp(key, "party")) cur->party = number(val, 1, 6) < 0 ? 0 : number(val, 1, 6);
        else if (!strcmp(key, "hours")) cur->hours = number(val, 1, 999) < 0 ? 0 : number(val, 1, 999);
        // Anything else is a later version's: skipped.
    }
    // A challenge with no goal (or an id the file lost) isn't one.
    int kept = 0;
    for (int i = 0; i < w->count; i++)
        if (w->list[i].goal >= 0 && w->list[i].id[0]) w->list[kept++] = w->list[i];
    w->count = kept;
    if (!kept) w->week[0] = 0;
    return kept;
}

int pd_challenge_days_left(const struct pd_challenge_week* w, long long now) {
    if (!w || !w->week[0] || now >= w->to) return 0;
    return (int) ((w->to - now + 86399) / 86400);
}

int pd_challenge_rules(const struct pd_challenge* c, char lines[4][40]) {
    static const char* const ONE[PD_CH_GOALS] = { "BADGE", "NEW CATCH", "BOSS", "SHINY" };
    static const char* const MANY[PD_CH_GOALS] = { "BADGES", "NEW CATCHES", "BOSSES", "SHINIES" };
    static const char* const VERB[PD_CH_GOALS] = { "EARN", "CATCH", "BEAT", "FIND" };
    int n = 0;
    if (c->goal < 0 || c->goal >= PD_CH_GOALS) return 0;
    if (c->goal == PD_CH_CATCHES)
        snprintf(lines[n++], 40, "CATCH %d %s", c->count, c->count == 1 ? "NEW KIND" : "NEW KINDS");
    else
        snprintf(lines[n++], 40, "%s %d %s", VERB[c->goal], c->count, c->count == 1 ? ONE[c->goal] : MANY[c->goal]);
    if (c->cap) snprintf(lines[n++], 40, "NO PARTNER ABOVE LV %d", c->cap);
    if (c->party) snprintf(lines[n++], 40, c->party == 1 ? "ONE PARTNER ONLY" : "PARTY OF %d AT MOST", c->party);
    if (c->hours) snprintf(lines[n++], 40, c->hours == 1 ? "WITHIN 1 HOUR OF PLAY" : "WITHIN %d HOURS OF PLAY", c->hours);
    return n;
}

static int play_minutes(const struct pd_snapshot* s) {
    return s && s->valid && s->cardOk ? s->playHours * 60 + s->playMinutes : -1;
}

static void end(struct pd_challenge* c, int state, const char* why) {
    c->state = state;
    snprintf(c->why, sizeof c->why, "%s", why ? why : "");
}

int pd_challenge_sample(struct pd_challenge_week* w, const struct pd_journey* j, const struct pd_snapshot* s,
                        char* title, size_t titleSize) {
    if (!w || !j || !s || !s->valid || !j->primed) return 0;
    int events = 0;
    if (w->startAsked >= 0 && w->startAsked < w->count) {
        struct pd_challenge* c = &w->list[w->startAsked];
        if (c->state != PD_CH_DONE) {
            c->state = PD_CH_ACTIVE;
            c->base = pd_journey_total(j, GOAL_KIND[c->goal]);
            c->progress = 0;
            c->startMinutes = play_minutes(s);
            c->why[0] = 0;
            w->dirty = true;
        }
    }
    w->startAsked = -1;
    int top = 0, members = 0;
    for (int i = 0; i < s->partyCount && i < 6; i++)
        if (s->party[i].species && s->party[i].species != PD_SPECIES_EGG) {
            members++;
            if (s->party[i].level > top) top = s->party[i].level;
        }
    int now = play_minutes(s);
    for (int i = 0; i < w->count; i++) {
        struct pd_challenge* c = &w->list[i];
        if (c->state != PD_CH_ACTIVE) continue;
        int progress = pd_journey_total(j, GOAL_KIND[c->goal]) - c->base;
        if (progress < 0) progress = 0;
        if (progress > c->count) progress = c->count;
        if (progress != c->progress) c->progress = progress, w->dirty = true;
        char why[PD_CHALLENGE_WHY] = "";
        if (c->cap && top > c->cap) snprintf(why, sizeof why, "A partner reached Lv %d", top);
        else if (c->party && members > c->party) snprintf(why, sizeof why, "%d partners in the party", members);
        else if (c->hours && c->startMinutes >= 0 && now >= 0) {
            // A smaller play time is another save, or the clock went round: start the budget over from here.
            if (now < c->startMinutes) c->startMinutes = now, w->dirty = true;
            if (now - c->startMinutes > c->hours * 60) snprintf(why, sizeof why, "Out of play time");
        }
        if (c->progress >= c->count) {
            end(c, PD_CH_DONE, NULL);
            events |= PD_CH_EVENT_DONE;
        } else if (why[0]) {
            end(c, PD_CH_FAILED, why);
            events |= PD_CH_EVENT_FAILED;
        } else
            continue;
        w->dirty = true;
        if (title && titleSize) snprintf(title, titleSize, "%s", c->title);
    }
    return events;
}

size_t pd_challenge_encode_progress(const struct pd_challenge_week* w, char* out, size_t n) {
    size_t len = 0;
    char line[200];
    int k = snprintf(line, sizeof line, "v1\nweek\t%s\n", w->week);
    for (int step = -1; step < w->count; step++) {
        if (step >= 0) {
            const struct pd_challenge* c = &w->list[step];
            // One whose START hasn't reached a sample yet has no baseline: kept as not started.
            if (c->state == PD_CH_OPEN || step == w->startAsked) continue;
            k = snprintf(line, sizeof line, "p\t%s\t%d\t%d\t%d\t%d\t%s\n", c->id, c->state, c->base,
                         c->startMinutes, c->progress, c->why);
        }
        if (k < 0) continue;
        if (out && len + (size_t) k < n) memcpy(out + len, line, (size_t) k);
        len += (size_t) k;
    }
    if (out && n) out[len < n ? len : n - 1] = 0;
    return len;
}

void pd_challenge_decode_progress(struct pd_challenge_week* w, const char* text) {
    if (!w || !text || strncmp(text, "v1\n", 3)) return;
    const char* wk = strstr(text, "\nweek\t");
    if (!wk || !w->week[0] || strncmp(wk + 6, w->week, 10)) return; // last week's: this week starts fresh
    for (const char* p = text; p && *p; p = strchr(p, '\n'), p = p ? p + 1 : NULL) {
        if (strncmp(p, "p\t", 2)) continue;
        char line[200];
        const char* eol = strchr(p, '\n');
        size_t len = eol ? (size_t) (eol - p) : strlen(p);
        if (len >= sizeof line) continue;
        memcpy(line, p, len);
        line[len] = 0;
        char* f[7] = {0};
        int nf = 0;
        for (char* q = line; q && nf < 7; nf++) {
            f[nf] = q;
            q = strchr(q, '\t');
            if (q) *q++ = 0;
        }
        if (nf < 6) continue;
        for (int i = 0; i < w->count; i++) {
            struct pd_challenge* c = &w->list[i];
            if (strcmp(c->id, f[1])) continue;
            int st = atoi(f[2]);
            if (st < PD_CH_OPEN || st > PD_CH_FAILED) break;
            c->state = st;
            c->base = atoi(f[3]);
            c->startMinutes = atoi(f[4]);
            c->progress = atoi(f[5]);
            if (c->progress < 0) c->progress = 0;
            if (c->progress > c->count) c->progress = c->count;
            snprintf(c->why, sizeof c->why, "%s", nf > 6 && f[6] ? f[6] : "");
            break;
        }
    }
}

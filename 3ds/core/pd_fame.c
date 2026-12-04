// HALL OF FAME: see pd_fame.h.
#include "pd_fame.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pd_card.h"
#include "pd_guide.h"
#include "pd_tables.h"

void pd_fame_game_name(const char* title, char* out, size_t n) {
    static const char* const prefixes[] = {"Pok\xC3\xA9mon ", "Pokemon "};
    if (!title) title = "";
    for (size_t i = 0; i < sizeof prefixes / sizeof *prefixes; i++) {
        size_t len = strlen(prefixes[i]);
        if (!strncmp(title, prefixes[i], len) && title[len]) {
            title += len;
            break;
        }
    }
    snprintf(out, n, "%s", title);
}

// The GUIDE's champion: a boss of the champion's kind or called CHAMPION, else the list's last.
static const struct pd_boss* champion_boss(const struct pd_guide* gd) {
    if (!gd || gd->bossCount <= 0) return NULL;
    for (int i = 0; i < gd->bossCount; i++) {
        const struct pd_boss* b = &gd->bosses[i];
        if (b->kind == PD_BOSS_CHAMPION || (b->title && !strncmp(b->title, "CHAMPION", 8))) return b;
    }
    return &gd->bosses[gd->bossCount - 1];
}

bool pd_fame_champion(const struct pd_game* g, const struct pd_snapshot* s, int* hours, int* minutes) {
    if (!g || !s || !s->valid) return false;
    struct pd_card_info card;
    if (pd_card_info(g, s, &card) && card.hofDebut) {
        if (hours) *hours = card.hofDebut >> 16;
        if (minutes) *minutes = card.hofDebut >> 8 & 0xFF;
        return true;
    }
    const struct pd_guide* gd = s->flagsOk ? pd_guide_for(g) : NULL;
    const struct pd_boss* b = champion_boss(gd);
    if (b && pd_boss_done(b, s)) {
        if (hours) *hours = s->playHours;
        if (minutes) *minutes = s->playMinutes;
        return true;
    }
    return false;
}

static void read_team(struct pd_fame* rec, const struct pd_game* g, const struct pd_snapshot* s) {
    rec->teamCount = 0;
    for (int i = 0; i < s->partyCount && i < 6; i++) {
        const struct pd_mon* m = &s->party[i];
        struct pd_fame_mon* t = &rec->team[rec->teamCount++];
        if (m->nickname[0]) snprintf(t->name, sizeof t->name, "%s", m->nickname);
        else pd_species_name(g, m->species, t->name, sizeof t->name);
        t->level = m->egg ? 0 : m->level;
    }
}

int pd_fame_update(struct pd_fame* rec, const struct pd_game* g, const struct pd_snapshot* s, long long now) {
    if (!rec || !g || !s || !s->valid) return 0;
    struct pd_fame before = *rec;
    // Badges, where the game's flags are known.
    if (g->cfg && g->cfg->badgeFlag > 0 && s->flagsOk) {
        rec->badges = 0;
        for (int i = 0; i < 8; i++) rec->badges += pd_flag(s, g->cfg->badgeFlag + i);
    } else {
        rec->badges = -1;
    }
    // The GUIDE's bosses.
    const struct pd_guide* gd = s->flagsOk ? pd_guide_for(g) : NULL;
    rec->bosses = rec->bossTotal = 0;
    if (gd) {
        rec->bossTotal = gd->bossCount;
        for (int i = 0; i < gd->bossCount; i++) rec->bosses += pd_boss_done(&gd->bosses[i], s);
    }
    // The Pokedex: caught of the numbers this game's dex holds.
    rec->dexCaught = rec->dexTotal = 0;
    if (s->dexOk && s->dexCount > 0) {
        rec->dexTotal = s->dexCount;
        for (int n = 1; n <= s->dexCount; n++) rec->dexCaught += pd_dex_caught(s, n);
    }
    if (s->playHours || s->playMinutes) {
        rec->hours = s->playHours;
        rec->minutes = s->playMinutes;
    }
    int bits = 0;
    int ch = 0, cm = 0;
    bool champ = pd_fame_champion(g, s, &ch, &cm);
    if (champ && !rec->champion) {
        rec->champion = true;
        rec->championAt = now;
        rec->championHours = ch;
        rec->championMinutes = cm;
        read_team(rec, g, s);
        bits |= PD_FAME_NEW_CHAMPION;
    } else if (!rec->champion && s->partyCount > 0) {
        read_team(rec, g, s);
    }
    // Another save in the same game, started over: the record follows it.
    if (!champ && rec->champion && rec->badges == 0 && rec->bosses == 0) {
        rec->champion = false;
        rec->championAt = 0;
        rec->championHours = rec->championMinutes = 0;
        rec->hasThumb = false;
        read_team(rec, g, s);
    }
    if (memcmp(&before, rec, offsetof(struct pd_fame, thumb))) bits |= PD_FAME_CHANGED;
    // Played now: kept with the next change, not on its own every sample.
    rec->lastPlayed = now;
    if (!rec->firstSeen) rec->firstSeen = now;
    return bits;
}

int pd_fame_percent(const struct pd_fame* rec) {
    // Each part's share and how much of it is done; parts the game doesn't give hand theirs to the rest.
    double share = 0, done = 0;
    share += 30;
    done += rec->champion ? 30 : 0;
    if (rec->bossTotal > 0) {
        share += 40;
        done += 40.0 * rec->bosses / rec->bossTotal;
    } else if (rec->badges >= 0) {
        share += 40;
        done += 40.0 * rec->badges / 8;
    }
    if (rec->dexTotal > 0) {
        share += 30;
        done += 30.0 * rec->dexCaught / rec->dexTotal;
    }
    int p = (int) (100.0 * done / share + 0.5);
    return p < 0 ? 0 : p > 100 ? 100 : p;
}

// Text fields can't hold the format's tabs and line ends.
static void clean(char* s) {
    for (; *s; s++)
        if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' ';
}

size_t pd_fame_encode(const struct pd_fame* rec, char* out, size_t n) {
    char buf[2048];
    int len = 0;
    char game[sizeof rec->game];
    snprintf(game, sizeof game, "%s", rec->game);
    clean(game);
#define PUT(...) len += snprintf(buf + len, sizeof buf - (size_t) len, __VA_ARGS__)
    PUT("v1\n");
    PUT("game\t%s\n", game);
    PUT("seen\t%lld\t%lld\n", rec->firstSeen, rec->lastPlayed);
    PUT("badges\t%d\n", rec->badges);
    PUT("bosses\t%d\t%d\n", rec->bosses, rec->bossTotal);
    PUT("dex\t%d\t%d\n", rec->dexCaught, rec->dexTotal);
    PUT("time\t%d\t%d\n", rec->hours, rec->minutes);
    if (rec->champion) PUT("champion\t%lld\t%d\t%d\n", rec->championAt, rec->championHours, rec->championMinutes);
    for (int i = 0; i < rec->teamCount && i < 6; i++) {
        char name[sizeof rec->team[i].name];
        snprintf(name, sizeof name, "%s", rec->team[i].name);
        clean(name);
        PUT("mon\t%s\t%d\n", name, rec->team[i].level);
    }
    PUT("thumb\t%d\n", rec->hasThumb ? 1 : 0);
#undef PUT
    if (out && n) snprintf(out, n, "%s", buf);
    return (size_t) len;
}

bool pd_fame_decode(struct pd_fame* rec, const char* text) {
    if (!text || strncmp(text, "v1", 2)) return false;
    uint32_t crc = rec->crc;
    memset(rec, 0, offsetof(struct pd_fame, thumb));
    rec->crc = crc;
    rec->badges = -1;
    const char* p = text;
    while (*p) {
        const char* e = strchr(p, '\n');
        size_t len = e ? (size_t) (e - p) : strlen(p);
        char line[256];
        if (len >= sizeof line) len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        if (len && line[len - 1] == '\r') line[len - 1] = 0;
        char* f[5] = {line, NULL, NULL, NULL, NULL};
        for (int i = 1; i < 5; i++) {
            char* t = f[i - 1] ? strchr(f[i - 1], '\t') : NULL;
            if (!t) break;
            *t = 0;
            f[i] = t + 1;
        }
#define NUM(i) (f[i] ? atoll(f[i]) : 0)
        if (!strcmp(f[0], "game") && f[1]) snprintf(rec->game, sizeof rec->game, "%s", f[1]);
        else if (!strcmp(f[0], "seen")) { rec->firstSeen = NUM(1); rec->lastPlayed = NUM(2); }
        else if (!strcmp(f[0], "badges") && f[1]) rec->badges = (int) NUM(1);
        else if (!strcmp(f[0], "bosses")) { rec->bosses = (int) NUM(1); rec->bossTotal = (int) NUM(2); }
        else if (!strcmp(f[0], "dex")) { rec->dexCaught = (int) NUM(1); rec->dexTotal = (int) NUM(2); }
        else if (!strcmp(f[0], "time")) { rec->hours = (int) NUM(1); rec->minutes = (int) NUM(2); }
        else if (!strcmp(f[0], "champion")) {
            rec->champion = true;
            rec->championAt = NUM(1);
            rec->championHours = (int) NUM(2);
            rec->championMinutes = (int) NUM(3);
        } else if (!strcmp(f[0], "mon") && f[1] && rec->teamCount < 6) {
            snprintf(rec->team[rec->teamCount].name, sizeof rec->team[0].name, "%s", f[1]);
            rec->team[rec->teamCount++].level = (int) NUM(2);
        } else if (!strcmp(f[0], "thumb")) rec->hasThumb = NUM(1) != 0;
#undef NUM
        if (!e) break;
        p = e + 1;
    }
    return true;
}

static int by_played(const void* a, const void* b) {
    const struct pd_fame *x = a, *y = b;
    if (x->lastPlayed != y->lastPlayed) return x->lastPlayed < y->lastPlayed ? 1 : -1;
    return strcmp(x->game, y->game);
}

void pd_fame_sort(struct pd_fame_book* book) {
    uint32_t cur = book->current >= 0 && book->current < book->count ? book->recs[book->current].crc : 0;
    bool has = book->current >= 0 && book->current < book->count;
    qsort(book->recs, (size_t) book->count, sizeof book->recs[0], by_played);
    book->current = -1;
    if (has)
        for (int i = 0; i < book->count; i++)
            if (book->recs[i].crc == cur) book->current = i;
}

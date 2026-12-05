// SPDX-License-Identifier: GPL-3.0-or-later
// WEEKLY CHALLENGES (pd_challenge.c, pd_ui_challenges.c, challenges.c): the weekly file read for the week that holds
// now, progress counted from JOURNEY's lines since START, the limits that end one early, the progress kept per game,
// the WEEKLY tab with its START, the download kept whole, and the repository's own challenges/weekly.txt.
// PD_CHALLENGE_SHOTS=<dir> writes the tab as PNGs.
#include "challenges.h"
#include "pd_game.h"
#include "pd_challenge.h"
#include "pd_journey.h"
#include "pd_settings.h"
#include "pd_tables.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "../3ds/desktop/pd_png.h"

#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static struct pd_challenge_week w, back;
static struct pd_journey j;
static struct pd_snapshot s;
static uint32_t pixels[480 * 360];
static char text[1 << 14];
static uint8_t rom[0x1000000];
static struct pd_game g;

#define MON 1795996800LL // 2026-11-30, a Monday, UTC midnight

static const char* const FILE_TEXT =
    "# a comment\n"
    "v1\n"
    "\n"
    "week 2026-11-23\n"
    "challenge old-a\n"
    "title Last week\n"
    "goal badges 1\n"
    "week 2026-11-30\n"
    "challenge small-team\n"
    "title Small team\n"
    "goal badges 2\n"
    "party 3\n"
    "challenge under\n"
    "title Underdog\n"
    "goal catches 3\n"
    "cap 20\n"
    "hours 2\n"
    "future-key 5\n"
    "challenge no-goal\n"
    "title Missing its goal\n"
    "challenge shiny\r\n"
    "title Sparkle\r\n"
    "goal shinies 1\r\n"
    "week 2026-12-07\n"
    "challenge next-a\n"
    "goal bosses 1\n";

static void line(int kind) {
    struct pd_journey_event* e = &j.events[j.count++];
    memset(e, 0, sizeof *e);
    e->kind = kind;
}

static void test_dates(void) {
    assert(pd_challenge_day("2026-11-30") == MON);
    assert(pd_challenge_day("2000-03-01") == 951868800LL);
    assert(pd_challenge_day("2026-1-30") < 0 && pd_challenge_day("2026-13-01") < 0 && pd_challenge_day("x") < 0);
    assert(pd_challenge_file_ok("v1\n", 3) && pd_challenge_file_ok("# hi\n\nv1\nweek", 13));
    assert(!pd_challenge_file_ok("<html>v1", 8) && !pd_challenge_file_ok("v12\n", 4));
    assert(!pd_challenge_file_ok("v1\n\0x", 5)); // binary
}

static void test_parse(void) {
    // Thursday of the week: its block, the goalless one dropped, the unknown key skipped, CRs gone.
    assert(pd_challenge_parse(FILE_TEXT, MON + 3 * 86400 + 5, &w) == 3);
    assert(!strcmp(w.week, "2026-11-30") && w.from == MON && w.to == MON + 7 * 86400);
    assert(!strcmp(w.list[0].id, "small-team") && w.list[0].goal == PD_CH_BADGES && w.list[0].count == 2 &&
           w.list[0].party == 3 && !w.list[0].cap);
    assert(!strcmp(w.list[1].title, "Underdog") && w.list[1].goal == PD_CH_CATCHES && w.list[1].cap == 20 &&
           w.list[1].hours == 2);
    assert(!strcmp(w.list[2].id, "shiny") && !strcmp(w.list[2].title, "Sparkle") && w.list[2].goal == PD_CH_SHINIES);
    assert(w.startAsked == -1 && w.list[0].state == PD_CH_OPEN);
    assert(pd_challenge_days_left(&w, MON + 3 * 86400 + 5) == 4 && pd_challenge_days_left(&w, MON + 7 * 86400) == 0);
    // The next week: a title from its id. A week the file doesn't have: none.
    assert(pd_challenge_parse(FILE_TEXT, MON + 7 * 86400, &w) == 1 && !strcmp(w.list[0].title, "next-a"));
    assert(pd_challenge_parse(FILE_TEXT, MON + 30 * 86400, &w) == 0 && !w.week[0]);
    assert(pd_challenge_parse("not a file", MON, &w) == 0 && pd_challenge_parse(NULL, MON, &w) == 0);

    char rules[4][40];
    pd_challenge_parse(FILE_TEXT, MON, &w);
    assert(pd_challenge_rules(&w.list[0], rules) == 2 && !strcmp(rules[0], "EARN 2 BADGES") &&
           !strcmp(rules[1], "PARTY OF 3 AT MOST"));
    assert(pd_challenge_rules(&w.list[1], rules) == 3 && !strcmp(rules[0], "CATCH 3 NEW KINDS") &&
           !strcmp(rules[1], "NO PARTNER ABOVE LV 20") && !strcmp(rules[2], "WITHIN 2 HOURS OF PLAY"));
    assert(pd_challenge_rules(&w.list[2], rules) == 1 && !strcmp(rules[0], "FIND 1 SHINY"));
}

static void test_sample(void) {
    pd_challenge_parse(FILE_TEXT, MON, &w);
    pd_journey_reset(&j);
    memset(&s, 0, sizeof s);
    s.valid = s.cardOk = true;
    s.playHours = 10;
    s.partyCount = 2;
    s.party[0].species = 1, s.party[0].level = 12;
    s.party[1].species = PD_SPECIES_EGG, s.party[1].level = 99; // an egg isn't a partner
    char title[64] = "";

    // A save that already has badges: they don't count.
    line(PD_J_START), line(PD_J_BADGE), line(PD_J_BADGE), line(PD_J_CATCH);
    // Not primed yet: START waits for JOURNEY.
    w.startAsked = 0;
    assert(pd_challenge_sample(&w, &j, &s, title, sizeof title) == 0 && w.startAsked == 0);
    j.primed = true;
    assert(pd_challenge_sample(&w, &j, &s, title, sizeof title) == 0);
    assert(w.startAsked == -1 && w.list[0].state == PD_CH_ACTIVE && w.list[0].base == 2 && w.list[0].progress == 0);
    assert(w.dirty);
    line(PD_J_BADGE);
    assert(pd_challenge_sample(&w, &j, &s, title, sizeof title) == 0 && w.list[0].progress == 1);
    line(PD_J_CATCH), line(PD_J_BADGE);
    assert(pd_challenge_sample(&w, &j, &s, title, sizeof title) == PD_CH_EVENT_DONE);
    assert(w.list[0].state == PD_CH_DONE && w.list[0].progress == 2 && !strcmp(title, "Small team"));
    // Done stays done.
    w.startAsked = 0;
    pd_challenge_sample(&w, &j, &s, NULL, 0);
    assert(w.list[0].state == PD_CH_DONE);

    // Underdog: a partner past Lv 20 ends it.
    w.startAsked = 1;
    pd_challenge_sample(&w, &j, &s, NULL, 0);
    assert(w.list[1].state == PD_CH_ACTIVE && w.list[1].startMinutes == 600 && w.list[1].base == 2);
    line(PD_J_CATCH);
    assert(pd_challenge_sample(&w, &j, &s, NULL, 0) == 0 && w.list[1].progress == 1);
    s.party[0].level = 21;
    assert(pd_challenge_sample(&w, &j, &s, title, sizeof title) == PD_CH_EVENT_FAILED);
    assert(w.list[1].state == PD_CH_FAILED && !strcmp(w.list[1].why, "A partner reached Lv 21") &&
           !strcmp(title, "Underdog"));
    // TRY AGAIN, then out of play time (two hours from START).
    s.party[0].level = 15;
    w.startAsked = 1;
    pd_challenge_sample(&w, &j, &s, NULL, 0);
    assert(w.list[1].state == PD_CH_ACTIVE && w.list[1].progress == 0 && !w.list[1].why[0]);
    s.playHours = 12;
    assert(pd_challenge_sample(&w, &j, &s, NULL, 0) == 0); // 120 minutes: still in
    s.playMinutes = 1;
    assert(pd_challenge_sample(&w, &j, &s, NULL, 0) == PD_CH_EVENT_FAILED);
    assert(!strcmp(w.list[1].why, "Out of play time"));

    // Small team again: a party too big ends it.
    pd_challenge_parse(FILE_TEXT, MON, &w);
    w.startAsked = 0;
    pd_challenge_sample(&w, &j, &s, NULL, 0);
    s.partyCount = 4;
    for (int i = 0; i < 4; i++) s.party[i].species = 5 + i, s.party[i].level = 5;
    assert(pd_challenge_sample(&w, &j, &s, NULL, 0) == PD_CH_EVENT_FAILED &&
           !strcmp(w.list[0].why, "4 partners in the party"));

    // JOURNEY dropping its oldest catches when full doesn't take progress away.
    w.startAsked = 1;
    s.partyCount = 1;
    pd_challenge_sample(&w, &j, &s, NULL, 0);
    line(PD_J_CATCH);
    pd_challenge_sample(&w, &j, &s, NULL, 0);
    assert(w.list[1].progress == 1);
    for (int i = 0; i < j.count; i++)
        if (j.events[i].kind == PD_J_CATCH) {
            memmove(&j.events[i], &j.events[i + 1], (size_t) (j.count - i - 1) * sizeof j.events[0]);
            j.count--;
            j.dropped[PD_J_CATCH]++; // as pd_journey.c's add() does when full
            break;
        }
    line(PD_J_CATCH);
    pd_challenge_sample(&w, &j, &s, NULL, 0);
    assert(w.list[1].progress == 2);
}

static void test_progress(void) {
    pd_challenge_parse(FILE_TEXT, MON, &w);
    w.list[0].state = PD_CH_DONE, w.list[0].base = 2, w.list[0].progress = 2;
    w.list[1].state = PD_CH_FAILED, w.list[1].startMinutes = 600;
    snprintf(w.list[1].why, sizeof w.list[1].why, "Out of play time");
    // A START no sample has seen yet has no baseline: kept as not started.
    w.list[2].state = PD_CH_ACTIVE, w.startAsked = 2;
    size_t n = pd_challenge_encode_progress(&w, NULL, 0);
    assert(n > 0 && n < sizeof text && pd_challenge_encode_progress(&w, text, sizeof text) == n);
    assert(strstr(text, "\nweek\t2026-11-30\n") && !strstr(text, "\tshiny\t"));
    pd_challenge_parse(FILE_TEXT, MON + 86400, &back);
    pd_challenge_decode_progress(&back, text);
    assert(back.list[0].state == PD_CH_DONE && back.list[0].progress == 2 && back.list[0].base == 2);
    assert(back.list[1].state == PD_CH_FAILED && back.list[1].startMinutes == 600 &&
           !strcmp(back.list[1].why, "Out of play time"));
    assert(back.list[2].state == PD_CH_OPEN);
    // Next week's challenges start fresh; junk changes nothing.
    pd_challenge_parse(FILE_TEXT, MON + 7 * 86400, &back);
    pd_challenge_decode_progress(&back, text);
    assert(back.list[0].state == PD_CH_OPEN);
    pd_challenge_decode_progress(&back, "v1\nweek\t2026-12-07\np\tnext-a\t9\t1\t1\t1\t\n");
    assert(back.list[0].state == PD_CH_OPEN);
}

static int hit_id(const struct pd_ui* ui, int id) {
    for (int i = 0; i < ui->hitCount; i++)
        if (ui->hits[i].id == id) return i;
    return -1;
}
static void shot(const struct pd_canvas* c, const char* name) {
    const char* dir = getenv("PD_CHALLENGE_SHOTS");
    if (!dir || !*dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    pd_png_write(path, c->w, c->h, c->px);
}

static void test_tab(int width, int height) {
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.challenges);
    static struct pd_ui ui;
    pd_ui_init(&ui, &st);
    struct pd_host_info host = { .batteryPct = -1 };
    struct pd_snapshot snap = { .valid = true, .partyCount = 1, .hour = -1 };
    snap.party[0].species = 280;
    struct pd_canvas c;
    pd_canvas_init(&c, width, height, pixels);
    char tag[48];
    memcpy(rom + 0xAC, "BPEE", 4);
    pd_game_detect(&g, rom, sizeof rom);

    enum pd_tab more[UI_BAR_CHOICES];
    int n = ui_more_tabs(&ui, &g, more);
    for (int i = 0; i < n; i++) assert(more[i] != PD_TAB_CHALLENGES);

    pd_challenge_parse(FILE_TEXT, MON, &w);
    w.list[0].state = PD_CH_ACTIVE, w.list[0].progress = 1;
    w.list[1].state = PD_CH_FAILED, w.list[1].progress = 2;
    snprintf(w.list[1].why, sizeof w.list[1].why, "A partner reached Lv 21");
    ui.challenges = &w;
    n = ui_more_tabs(&ui, &g, more);
    bool found = false;
    for (int i = 0; i < n; i++) found |= more[i] == PD_TAB_CHALLENGES;
    assert(found);
    ui.tab = PD_TAB_CHALLENGES;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_CHALLENGE_LIST) >= 0 && hit_id(&ui, HIT_CHALLENGE_START + 0) < 0);
    snprintf(tag, sizeof tag, "weekly-%dx%d", width, height);
    shot(&c, tag);
    // TRY AGAIN on the failed one asks for a START at the next sample.
    int k = hit_id(&ui, HIT_CHALLENGE_START + 1);
    if (k >= 0) {
        struct pd_hit h = ui.hits[k];
        pd_ui_touch(&ui, h.x + h.w / 2, h.y + h.h / 2, true);
        pd_ui_touch(&ui, h.x + h.w / 2, h.y + h.h / 2, false);
        assert(w.startAsked == 1 && w.list[1].state == PD_CH_ACTIVE && !w.list[1].why[0]);
    }
    // No week: says so.
    w.count = 0;
    pd_ui_draw(&ui, &c, &g, &snap, &host);
    assert(hit_id(&ui, HIT_CHALLENGE_LIST) < 0);
    ui.challenges = NULL;
}

// The repository's challenges/weekly.txt: a weekly file, Mondays in order, each week with challenges, ids unique.
static void test_repo_file(void) {
    char path[1024];
    snprintf(path, sizeof path, "%s", __FILE__);
    char* slash = strrchr(path, '/');
    assert(slash);
    *slash = 0;
    slash = strrchr(path, '/');
    assert(slash);
    snprintf(slash, sizeof path - (size_t) (slash - path), "/challenges/weekly.txt");
    FILE* f = fopen(path, "rb");
    assert(f);
    static char file[PD_CHALLENGE_FILE_MAX + 1];
    size_t got = fread(file, 1, PD_CHALLENGE_FILE_MAX, f);
    fclose(f);
    file[got] = 0;
    assert(pd_challenge_file_ok(file, got));
    static char ids[512][PD_CHALLENGE_ID];
    int nids = 0, weeks = 0;
    long long last = 0;
    for (const char* p = strstr(file, "\nweek "); p; p = strstr(p + 1, "\nweek ")) {
        char date[11];
        memcpy(date, p + 6, 10);
        date[10] = 0;
        long long from = pd_challenge_day(date);
        assert(from > last && (from / 86400) % 7 == 4); // a Monday (1970-01-01 was a Thursday)
        last = from;
        int count = pd_challenge_parse(file, from + 3600, &w);
        assert(count >= 1 && !strcmp(w.week, date));
        for (int i = 0; i < count; i++) {
            char rules[4][40];
            assert(pd_challenge_rules(&w.list[i], rules) >= 1 && strcmp(w.list[i].title, w.list[i].id));
            for (int k = 0; k < nids; k++) assert(strcmp(ids[k], w.list[i].id));
            assert(nids < 512);
            snprintf(ids[nids++], PD_CHALLENGE_ID, "%s", w.list[i].id);
        }
        weeks++;
    }
    assert(weeks >= 4);
    printf("challenges/weekly.txt: %d weeks, %d challenges\n", weeks, nids);
}

static void test_keep(void) {
    char dir[160];
    snprintf(dir, sizeof dir, "%s/pd-challenges-XXXXXX", pocket_temp_root());
    if (!pocket_mkdtemp(dir)) abort();
    assert(!challenges_read(dir) && !challenges_fresh(dir, 3600));
    assert(!challenges_keep(dir, "<html>", 6));
    assert(challenges_keep(dir, FILE_TEXT, strlen(FILE_TEXT)));
    char* t = challenges_read(dir);
    assert(t && !strcmp(t, FILE_TEXT) && challenges_fresh(dir, 3600));
    free(t);
    // A bad download leaves the kept copy alone.
    assert(!challenges_keep(dir, "oops", 4));
    t = challenges_read(dir);
    assert(t && !strcmp(t, FILE_TEXT));
    free(t);
    char path[256];
    snprintf(path, sizeof path, "%s/challenges/weekly.txt", dir);
    remove(path);
    snprintf(path, sizeof path, "%s/challenges", dir);
    rmdir(path);
    rmdir(dir);
    pocket_setenv("POCKET_CHALLENGES_URL", "https://example.invalid/weekly.txt");
    assert(!strcmp(challenges_url(), "https://example.invalid/weekly.txt"));
    pocket_setenv("POCKET_CHALLENGES_URL", ""); // empty means unset to challenges_url()
    assert(!strncmp(challenges_url(), "https://", 8));
}

int main(void) {
    test_dates();
    test_parse();
    test_sample();
    test_progress();
    test_tab(320, 240);
    test_tab(480, 360);
    test_repo_file();
    test_keep();
    puts("challenges: ok");
    return 0;
}

// WEEKLY CHALLENGES (the desktop's CHALLENGES tab): a few goals a week, read from a plain text file the host
// downloads (challenges/weekly.txt in the repository), and checked against the save on this computer. A goal counts
// JOURNEY lines (badges, bosses, new catches, shinies) from the moment the player picks START, so a save that's
// already far along can't clear it at once, and it can carry limits (no partner above a level, a small party, a
// play time budget). Nothing is sent anywhere.
#ifndef PD_CHALLENGE_INCLUDED
#define PD_CHALLENGE_INCLUDED

#include <stdbool.h>
#include <stddef.h>

struct pd_journey;
struct pd_snapshot;

#define PD_CHALLENGE_MAX 6  // a week's challenges
#define PD_CHALLENGE_ID 32
#define PD_CHALLENGE_TITLE 40
#define PD_CHALLENGE_WHY 40
#define PD_CHALLENGE_MAX_COUNT 99
#define PD_CHALLENGE_FILE_MAX (256 * 1024) // the weekly file is refused past this

// What a goal counts (each one JOURNEY's lines of that kind).
enum pd_ch_goal { PD_CH_BADGES, PD_CH_CATCHES, PD_CH_BOSSES, PD_CH_SHINIES, PD_CH_GOALS };
enum pd_ch_state { PD_CH_OPEN, PD_CH_ACTIVE, PD_CH_DONE, PD_CH_FAILED };

struct pd_challenge {
    // From the weekly file.
    char id[PD_CHALLENGE_ID];
    char title[PD_CHALLENGE_TITLE];
    int goal, count;  // enum pd_ch_goal, how many (1..99)
    int cap;          // the highest level a partner may reach while it runs (0 = no limit)
    int party;        // the most partners in the party while it runs (0 = no limit)
    int hours;        // play hours it may take from START (0 = no limit; needs the save's play time)
    // This save's go at it (pd_challenge_encode_progress).
    int state;        // enum pd_ch_state
    int base;         // JOURNEY's lines of the goal's kind ever written (pd_journey_total), at START
    int startMinutes; // the save's play time at START (-1 = the game doesn't show it)
    int progress;
    char why[PD_CHALLENGE_WHY]; // why it ended early
};

struct pd_challenge_week {
    char week[11];       // its Monday, YYYY-MM-DD ("" = no week found)
    long long from, to;  // unix seconds (UTC midnight Monday, 7 days on)
    int count;
    struct pd_challenge list[PD_CHALLENGE_MAX];
    int startAsked;      // the tab's START, done at the next sample (-1 = none)
    bool dirty;          // progress changed since the host stored it
};

// The week of text (the weekly file) that holds now. Returns the challenges found (0: the file has no block for
// this week, or isn't a weekly file; w then has none). Progress starts fresh.
int pd_challenge_parse(const char* text, long long now, struct pd_challenge_week* w);
// Whether text looks like a weekly file at all (its "v1" line), before the host keeps a download.
bool pd_challenge_file_ok(const char* text, size_t len);
// UTC midnight of a YYYY-MM-DD date in unix seconds, or -1.
long long pd_challenge_day(const char* ymd);

enum { PD_CH_EVENT_DONE = 1, PD_CH_EVENT_FAILED = 2 };
// One sample: START if asked, then each running challenge's progress and limits. title, if set, gets the title of
// the challenge that finished or failed. Returns PD_CH_EVENT_* bits.
int pd_challenge_sample(struct pd_challenge_week* w, const struct pd_journey* j, const struct pd_snapshot* s,
                        char* title, size_t titleSize);
// The rules of one as short lines for the tab ("EARN 1 BADGE", "PARTY OF 3 AT MOST" ...). Returns the lines.
int pd_challenge_rules(const struct pd_challenge* c, char lines[4][40]);
// Days left in the week (rounded up), 0 when it's over.
int pd_challenge_days_left(const struct pd_challenge_week* w, long long now);

// A save's progress on this week, as text ("v1", "week\t<date>", one "p\t<id>\t..." line each). Decode reads it
// into the week's matching challenges (other weeks' lines are skipped).
size_t pd_challenge_encode_progress(const struct pd_challenge_week* w, char* out, size_t n);
void pd_challenge_decode_progress(struct pd_challenge_week* w, const char* text);

#endif

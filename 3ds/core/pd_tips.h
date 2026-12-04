// Feature tips (SETTINGS > APP > TIPS, ON): a TIP card now and then about a feature the player hasn't found, shown at a
// moment it would help. The app's FeatureTips.kt (TipId, TipScheduler), GameTips.kt (GameTipMoments) and the card of
// FeatureTip.kt, in C for the desktop host. Time is field play time: menus, battles and the library don't count.
//
// The scheduler's rules (the app's, the user's): none before PD_TIP_FIRST_AFTER of play nor in a session's first
// PD_TIP_SESSION_SETTLE; PD_TIP_GAP between one card going away and the next (never one after the other); only once
// the field has been calm for PD_TIP_CALM_MS, never while another card is up; a moment's tip first (while fresh), then
// the generic ones in enum order; a tip is offered only where the host says the game has it and it isn't on already;
// TRY IT, NO THANKS or the player finding the feature ends a tip for good; one that ran out unanswered comes back once,
// PD_TIP_AGAIN_AFTER later. An early tip's moment skips the half hour and the gap (PD_TIP_EARLY_SETTLE into a session).
#ifndef PD_TIPS_H
#define PD_TIPS_H

#include <stdbool.h>
#include <stdint.h>

enum pd_tip {
    PD_TIP_ZOOM,         // generic: ZOOM in and out, LOOK AROUND, with EXPAND on
    PD_TIP_EXPAND,       // generic: ASPECT EXPAND
    PD_TIP_QUICK_MENU,   // generic: the QUICK MENU's hotkey
    PD_TIP_HUD,          // generic: click the HUD
    PD_TIP_PC,           // generic: the PC from the QUICK MENU
    PD_TIP_AUTO_RUN,     // moment: B held while walking most of a minute
    PD_TIP_WILD,         // moment: three wild battles in three minutes
    PD_TIP_REUSABLE_TMS, // moment: a TM used up
    PD_TIP_FLY,          // moment: the game's own region map closed
    PD_TIP_DS_TRIGGERS,  // early moment: a DS game on one screen
    PD_TIPS
};

#define PD_TIP_MINUTE 60000LL
#define PD_TIP_FIRST_AFTER (30 * PD_TIP_MINUTE)
#define PD_TIP_GAP (5 * PD_TIP_MINUTE)
#define PD_TIP_SESSION_SETTLE PD_TIP_MINUTE
#define PD_TIP_EARLY_SETTLE 5000LL
#define PD_TIP_CALM_MS 3000LL
#define PD_TIP_MOMENT_TTL (10 * PD_TIP_MINUTE)
#define PD_TIP_MAX_SHOWS 2
#define PD_TIP_AGAIN_AFTER (60 * PD_TIP_MINUTE)
// How long a card stays up unanswered (its bar runs out: that's the "later").
#define PD_TIP_SHOW_MS 15000LL

// The tip's key in the tips file ("auto_run"), and back (-1 = none).
const char* pd_tip_key(int tip);
int pd_tip_of_key(const char* key);
bool pd_tip_generic(int tip);
bool pd_tip_early(int tip);

// One tip's history: how often shown, when last (field play time), and whether it's done with.
struct pd_tip_record {
    int shows;
    long long lastShownAt; // -1 = never
    bool done;
};

// Whether a tip's feature is there to try in the running game and not on already (the host's answer).
typedef bool (*pd_tip_available_fn)(int tip, void* ctx);

struct pd_tips {
    struct pd_tip_record records[PD_TIPS];
    long long fieldMs;      // field play time, every game together
    long long lastClosedAt; // fieldMs when the last card went away (-1 = none yet)
    long long sessionMs, calmMs;
    long long moments[PD_TIPS]; // fieldMs when each tip's moment happened (-1 = none)
    int current;                // the tip on screen, -1 = none
    long long shownAt;          // wall-clock ms the current card came up (the host's clock)
    bool enabled;               // TIPS: off, nothing shows (and a card up goes away)
    bool dirty;                 // something to write to the tips file
    pd_tip_available_fn available;
    void* ctx;
};

// A fresh scheduler, nothing played; [available] / [ctx] answer which tips the running game has.
void pd_tips_init(struct pd_tips* t, pd_tip_available_fn available, void* ctx);
// The tips file (DATA/tips.ini): what the scheduler remembers across launches. Load keeps defaults for a missing file.
bool pd_tips_load(struct pd_tips* t, const char* path);
bool pd_tips_save(struct pd_tips* t, const char* path);

void pd_tips_set_enabled(struct pd_tips* t, bool on);
// [dtMs] of play went by; [onField]: on the field (no battle, menu or text box); [calm]: stricter, also no HUD panel,
// QUICK MENU or companion open. Returns the tip that just came up, or -1.
int pd_tips_tick(struct pd_tips* t, long long dtMs, bool onField, bool calm);
// The moment [tip] would help just happened (it shows at the next calm stretch, if still fresh then).
void pd_tips_moment(struct pd_tips* t, int tip);
// The player found the feature by themselves: its tip never shows (a card up for it goes away).
void pd_tips_used(struct pd_tips* t, int tip);
// TRY IT or NO THANKS: either way the tip is done with.
void pd_tips_answered(struct pd_tips* t, int tip);
// The card ran out with no answer (or the field went away under it): maybe later.
void pd_tips_timed_out(struct pd_tips* t, int tip);
// The tip that would show now, ignoring calm-ness (tests and the scheduler itself).
int pd_tips_next(struct pd_tips* t);

// The moments: what the player does that makes a tip worth showing (GameTipMoments).
struct pd_tip_moments {
    int walkFrames, runFrames;
    bool inBattle, trainer;
    long long wildEnds[3];
    int wildCount;
    bool haveTms;
    int tmCount;
    uint16_t tmIds[128];
    uint16_t tmQty[128];
    bool mapWasOpen;
};
void pd_tip_moments_init(struct pd_tip_moments* m);
// A frame of the player's own keys while walking the field ([walking]: on the field, a direction held, not on a bike;
// [autoRun] on means nothing to suggest). A minute of walking with B held most of it is AUTO-RUN's moment.
void pd_tip_moments_walk(struct pd_tip_moments* m, struct pd_tips* t, bool walking, bool bHeld, bool autoRun);
// Each sample: in a battle, and whether it's a trainer's (the foe's party known). Three wild battles over in three
// minutes is WILD ENCOUNTERS' moment.
void pd_tip_moments_battle(struct pd_tip_moments* m, struct pd_tips* t, bool inBattle, bool trainer);
// Each sample on the field: the TM pocket's items and counts. One TM one fewer, nothing else changed, is REUSABLE TMS'.
void pd_tip_moments_tms(struct pd_tip_moments* m, struct pd_tips* t, const uint16_t* ids, const uint16_t* qty, int n);
// The game's own region map open or not: closing it is FLY's moment.
void pd_tip_moments_map(struct pd_tip_moments* m, struct pd_tips* t, bool open);

// A tip's words (English; the menus' pieces translate them): the feature's name, a line or two, TRY IT's label.
struct pd_tip_text {
    const char* title;
    const char* body;
    const char* tryLabel;
};
const struct pd_tip_text* pd_tip_text(int tip);

// The card (the flower, TIP and the name, the words, the keys, NO THANKS / TRY IT, the bar running out) at the top
// centre of [c], at most [maxW] wide. [left]: the share of its time still to go. [keys]: [keyCount] pairs of a key cap
// and what it does ("RT", "ZOOM"). [pressed]: 1 NO THANKS / 2 TRY IT held down, else 0. Returns the card's height and
// fills the buttons' and the card's rectangles (canvas pixels).
struct pd_tip_card_hits {
    int x, y, w, h;
    int noX, noY, noW, noH;
    int tryX, tryY, tryW, tryH;
};
struct pd_canvas;
int pd_tip_card_draw(struct pd_canvas* c, const struct pd_tip_text* text, const char* badge, const char* noLabel,
                     float left, const char* const* keys, int keyCount, int maxW, int pressed,
                     struct pd_tip_card_hits* hits);
// Which of the card's buttons (x, y) is on: 1 NO THANKS, 2 TRY IT, 3 the card elsewhere, 0 outside it.
int pd_tip_card_hit(const struct pd_tip_card_hits* hits, int x, int y);

#endif

// HALL OF FAME (the desktop's FAME tab): every game played, in one place - how far each save got (badges, bosses
// beaten, the Pokedex, play time), a completion figure, and the day it became champion with its team then and a
// picture taken by itself at that moment. One record a game, kept by the host as text (pd_fame_encode) beside a
// small picture (PD_FAME_THUMB_W x PD_FAME_THUMB_H); the core reads the running save into it (pd_fame_update).
#ifndef PD_FAME_INCLUDED
#define PD_FAME_INCLUDED

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pd_game.h"
#include "pd_snapshot.h"

#define PD_FAME_MAX 48
#define PD_FAME_THUMB_W 120
#define PD_FAME_THUMB_H 80

struct pd_fame_mon {
    char name[24]; // the nickname, UTF-8
    int level;
};

struct pd_fame {
    uint32_t crc;          // the game's key (its file's CRC32, as the host's other per-game files)
    char game[40];         // the game's name without its series prefix
    long long firstSeen, lastPlayed; // unix seconds
    int badges;            // of 8; -1 = the game's badges aren't known here
    int bosses, bossTotal; // the GUIDE's bosses beaten, of how many; total 0 = no GUIDE
    int dexCaught, dexTotal; // total 0 = no Pokedex read
    int hours, minutes;
    long long championAt;  // when it became champion; 0 = not yet (or not seen happening: championKnown)
    bool champion;
    int championHours, championMinutes; // the play time then (the game's own Hall of Fame time where it keeps one)
    int teamCount;         // the party: as it is, until the champion's (then kept)
    struct pd_fame_mon team[6];
    bool hasThumb;         // the host has a picture of the moment (it loads it into thumb)
    uint32_t thumb[PD_FAME_THUMB_W * PD_FAME_THUMB_H]; // 0xRRGGBB
};

struct pd_fame_book {
    int count;
    int current;           // the running game's record (-1 = none)
    struct pd_fame recs[PD_FAME_MAX];
};

// What pd_fame_update saw change.
enum { PD_FAME_CHANGED = 1, PD_FAME_NEW_CHAMPION = 2 };

// Reads the save in s into rec (crc, game and firstSeen already set): its progress, its party, and the champion's
// moment the first time the save is seen to have one. now = unix seconds. Returns PD_FAME_* bits.
int pd_fame_update(struct pd_fame* rec, const struct pd_game* g, const struct pd_snapshot* s, long long now);

// Whether the save has beaten the game: its card's Hall of Fame entry, else the GUIDE's champion (or last boss).
bool pd_fame_champion(const struct pd_game* g, const struct pd_snapshot* s, int* hours, int* minutes);

// 0-100: champion 30, the bosses (else the badges) 40, the Pokedex 30. What's unknown counts its share from the rest.
int pd_fame_percent(const struct pd_fame* rec);

// "Pokémon FireRed" -> "FireRed"; a hack's own title stays.
void pd_fame_game_name(const char* title, char* out, size_t n);

// The text kept per game ("v1" then a "key\tvalue" line each); decode leaves rec's crc and thumb alone. Encode returns
// the length it needs (writing at most n - 1 and a 0).
size_t pd_fame_encode(const struct pd_fame* rec, char* out, size_t n);
bool pd_fame_decode(struct pd_fame* rec, const char* text);

// The book's records newest-played first; current follows its record.
void pd_fame_sort(struct pd_fame_book* book);

#endif

// CHEATS: one game's list of codes, its file, the files it imports and the BUILT IN cheats (the app's Cheats.kt,
// CheatStore, DsCheats, UsrCheat and BuiltInCheats.kt). Plain C with no emulator in it: the host checks a GBA code's
// lines with mGBA's parser (pk_cheats_check) through a pd_cheat_check_fn and hands the core the enabled ones.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pd_snapshot.h"

struct pd_config;

#define PD_CHEAT_NAME 64
#define PD_CHEAT_DIRECTIVE 16
// A cheat file's limit (GameCheats.MAX_FILE_BYTES) and a cheat database's (MAX_DB_BYTES).
#define PD_CHEAT_FILE_MAX (1 << 20)
#define PD_CHEAT_DB_MAX (96u << 20)

// One cheat: its code lines as mGBA reads them ("82025838 FFFF"), joined by '\n'; the directive mGBA settled on for
// them ("GSAv1", "PARv3", ... or "" for CodeBreaker / VBA codes and every DS code); on or off.
struct pd_cheat {
    char name[PD_CHEAT_NAME];
    char directive[PD_CHEAT_DIRECTIVE];
    char* lines;
    bool enabled;
};

// ADD CODE's TYPE: mGBA's enum GBACheatType.
enum pd_cheat_type { PD_CHEAT_AUTO = 0, PD_CHEAT_CODEBREAKER = 1, PD_CHEAT_GAMESHARK = 2, PD_CHEAT_ACTION_REPLAY = 3 };

// BUILT IN (BuiltInCheats.Kind), as bits.
enum { PD_BUILTIN_HP = 1, PD_BUILTIN_PP = 2, PD_BUILTIN_MONEY = 4, PD_BUILTIN_KINDS = 3 };

struct pd_cheats {
    struct pd_cheat* list;
    int count, cap;
    bool ds;          // Action Replay DS codes (two 8-digit words a line), for melonDS's own engine
    unsigned builtIn; // the BUILT IN cheats turned on (PD_BUILTIN_*), kept in <file>.builtin
    unsigned builtInOffered; // what this game can run (pd_builtin_supported)
    char path[1024];  // the game's .cheats file ("" = not kept)
    char dsCode[5];   // a DS cart's game code ("IPKE"): what a cheat database gives this game
};

// mGBA's own parser over a code's lines ('\n'-joined): the directive it settled on, a newline, then '1' / '0' a line
// (read / not), malloc'd; NULL = no parser. pk_cheats_check has this shape.
typedef char* (*pd_cheat_check_fn)(const char* code, int type, const char* directive);

void pd_cheats_init(struct pd_cheats* c, bool ds);
void pd_cheats_free(struct pd_cheats* c);
void pd_cheats_clear(struct pd_cheats* c);
bool pd_cheats_push(struct pd_cheats* c, const char* name, const char* lines, const char* directive, bool enabled);
void pd_cheats_remove(struct pd_cheats* c, int i);
// REMOVE ALL: every code gone, from the list and its file; the BUILT IN picks stay. Returns how many there were, or -1
// when the file couldn't be changed (the codes are all still there).
int pd_cheats_remove_all(struct pd_cheats* c);
int pd_cheats_enabled_count(const struct pd_cheats* c);
// Something reaches the game: a code or a BUILT IN on, with the master switch [master] on.
bool pd_cheats_active(const struct pd_cheats* c, bool master);

// A file's cheats appended, whichever format it's in (RetroArch's .cht or mGBA's .cheats); bare codes are one cheat
// named [fallback]. Returns how many came in.
int pd_cheats_parse(struct pd_cheats* out, const char* text, const char* fallback);
// The list as mGBA's .cheats ([enabledOnly]: what the core gets), malloc'd.
char* pd_cheats_write(const struct pd_cheats* c, bool enabledOnly);
// Typed or pasted code into one code a line (CheatCodes.normalize), malloc'd.
char* pd_cheats_normalize(const char* raw);

// The game's file: <dir>/<CRC32 in hex>.cheats, its BUILT IN picks beside it. Load leaves an empty list for no file.
void pd_cheats_path(char* out, size_t n, const char* dir, uint32_t crc);
bool pd_cheats_load(struct pd_cheats* c, const char* path);
bool pd_cheats_save(const struct pd_cheats* c);

// Checks [lines] (normalized) the way CheatCheck does: every line read or the cheat isn't kept. On success [directive]
// holds what mGBA settled on; [bad] (if given) the first line it couldn't read.
bool pd_cheats_check(const struct pd_cheats* c, const char* lines, int type, pd_cheat_check_fn check, char* directive,
                     size_t directiveLen, char* bad, size_t badLen);
// ADD CODE: [code] normalized, checked, added ON. False with [bad] set when a line couldn't be read.
bool pd_cheats_add(struct pd_cheats* c, const char* name, const char* code, int type, pd_cheat_check_fn check, char* bad,
                   size_t badLen);

// IMPORT FILE: what came in (all OFF), what was left out.
struct pd_cheat_import { int added, badCheats, badLines, duplicates; bool database; };
// [data] is a .cht / .cheats file, or for a DS game a cheat database (usrcheat.dat): only this game's codes come in.
struct pd_cheat_import pd_cheats_import(struct pd_cheats* c, const uint8_t* data, size_t len, const char* fallback,
                                        pd_cheat_check_fn check);

// A DS game's enabled cheats as words for melonDS's AREngine: [words] two a line, [lengths] the words each cheat has.
// Both malloc'd; returns the number of cheats.
int pd_cheats_ds_words(const struct pd_cheats* c, uint32_t** words, int** lengths);

// An R4-style cheat database (usrcheat.dat): this game's cheats appended (all OFF), "Folder: name". Returns how many.
bool pd_usrcheat_looks_like(const uint8_t* data, size_t len);
int pd_usrcheat_cheats_for(struct pd_cheats* out, const uint8_t* db, size_t len, const char code[4]);

// BUILT IN: what [cfg] can run, and its labels.
unsigned pd_builtin_supported(const struct pd_config* cfg);
const char* pd_builtin_name(int kind);
const char* pd_builtin_note(int kind);

// One game's BUILT IN state: each of your battlers' PP as it came out (by who it is: species and moves).
struct pd_builtin_session {
    struct { bool known; uint8_t who[10]; uint8_t pp[4]; } out[2];
};
typedef bool (*pd_write_fn)(void* ctx, uint32_t addr, const void* data, size_t len);
// Between frames: [on]'s cheats applied through the game's memory, writing only what differs. Returns the writes made.
int pd_builtin_step(struct pd_builtin_session* s, const struct pd_config* cfg, unsigned on, bool inBattle,
                    pd_read_fn read, pd_write_fn write, void* ctx);

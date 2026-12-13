/* GPL-3.0, see ../NOTICE. PLAYER: FULLDEX (the game list's OPTIONS): a game played in the player's own copy of FullDex
 * (github.com/mamesj/fulldex by mamesj, GPL-3.0-or-later) instead of here. Ropeaway starts FullDex with --rom and waits
 * for it, the way it waits for a PC fan game's player, and hands the game's save over before and takes it back after,
 * with a backup each way. FullDex is never bundled or downloaded: the player points Ropeaway at the folder they
 * unzipped it into.
 *
 * What FullDex plays (its own lists, frontend/launcher.h KnownGames, regional_profiles.h and n3ds.h kTitles): DS games
 * by header code (their hacks share the code), every GBA game (widescreen only for some), and six 3DS games by title id
 * from a decrypted .3ds / .cci dump. Its saves are in <its folder>/saves (the AppImage's in its data folder), named
 * black2.sav, heartgold.sav, ultramoon.sav ...; a hack's or a GBA game's name is learned the first time FullDex writes
 * it (fulldex_snap_changed) and kept in DATA/fulldex/saves.ini. */
#ifndef POCKET_FULLDEX_H
#define POCKET_FULLDEX_H
#include <stdbool.h>
#include <stddef.h>

enum fulldex_kind { FULLDEX_NONE, FULLDEX_DS, FULLDEX_GBA, FULLDEX_3DS };
/* What FullDex would play ROM as, from its header (FULLDEX_NONE for anything it doesn't play). */
int fulldex_kind(const char *rom);
/* The 3DS title id of a .3ds / .cci dump (0 when it isn't one). */
unsigned long long fulldex_title_id(const char *rom);

/* FullDex's program in DIR: "Pokemon Fulldex.exe" (Windows), pokemon-ds-wide or an .AppImage (Linux). */
bool fulldex_exe(const char *dir, char *out, size_t size);
/* Where the FullDex in DIR (its program EXE) keeps its saves. */
void fulldex_saves_dir(const char *dir, const char *exe, char *out, size_t size);
/* Whether DIR's FullDex has its 3DS program (3ds/program beside it). */
bool fulldex_has_3ds(const char *dir);

enum { FULLDEX_DUMP_OK, FULLDEX_DUMP_ENCRYPTED, FULLDEX_DUMP_UNMARKED, FULLDEX_DUMP_BAD };
/* A 3DS dump as FullDex sees it (its n3ds.h DumpCrypt): ENCRYPTED it refuses; UNMARKED is plaintext without the NCCH
 * "no encryption" flag, which FullDex sets in the dump itself (one byte) before it plays it; BAD is no cart dump. */
int fulldex_dump_check(const char *rom);

/* FullDex's own save name for ROM (DS games by code, the 3DS games), false when it isn't fixed (hacks, GBA): then
 * fulldex_map_get may know it from an earlier play. */
bool fulldex_save_name(const char *rom, char *out, size_t size);
/* ROM ends with EXT, any case. */
bool fulldex_ends_with(const char *rom, const char *ext);
/* A .3ds hard link to DUMP in ROOT/fulldex/links (FullDex won't open a .cci with --rom): its path in OUT. False when
 * it can't be made (another drive). Nothing is made beside the dump. */
bool fulldex_link_3ds(const char *dump, const char *root, char *out, size_t size);
/* DATA/fulldex/saves.ini: ROM's file name -> the save FullDex was seen writing for it. */
bool fulldex_map_get(const char *root, const char *rom, char *out, size_t size);
bool fulldex_map_set(const char *root, const char *rom, const char *save);

/* The .sav files of FullDex's saves folder, to see which one a play wrote. */
struct fulldex_file {
  char name[128];
  long long size, time;
  unsigned long long hash;
};
struct fulldex_snap {
  int n;
  struct fulldex_file f[160];
};
void fulldex_snap(const char *dir, struct fulldex_snap *s);
/* Which save a play changed, BEFORE vs AFTER: PREFER when it changed (1), else the one other that changed alone (2,
 * its name in OUT), 0 when none changed, -1 when several did and PREFER wasn't one. */
int fulldex_snap_changed(const struct fulldex_snap *before, const struct fulldex_snap *after, const char *prefer,
                         char *out, size_t size);

/* FNV-1a 64 of a file's bytes; *ok false when it can't be read (0 then). */
unsigned long long fulldex_hash(const char *path, bool *ok);
/* FROM over TO: written to TO.new first, then put in place in one step (parent folders made). */
bool fulldex_copy(const char *from, const char *to);
/* A copy of FILE in DIR as <tag>-YYYYMMDD-HHMMSS.sav (the newest 10 of a tag kept). */
bool fulldex_backup(const char *file, const char *dir, const char *tag);

/* The save hand-off. OURS is the save Ropeaway plays (beside the ROM, DATA/saves, a 3DS game's main); THEIRS the one
 * in FullDex's saves folder ("" when its name isn't known yet); ALT for a 3DS game, the main in FullDex's own game
 * folder ("" for none). */
struct fulldex_handoff {
  char ours[1100], theirs[1100], alt[1100], savesDir[1100], backups[1100], tag[128];
  bool oursHad, theirsHad, altHad;
  unsigned long long oursHash, theirsHash, altHash;
  long long minSize; // a smaller file coming back is refused (a damaged or blank save)
  struct fulldex_snap before;
};
enum { FULLDEX_IN_NONE, FULLDEX_IN_COPIED, FULLDEX_IN_SAME, FULLDEX_IN_THEIRS_NEWER, FULLDEX_IN_FAILED };
/* Before FullDex starts: both backed up, ours copied over theirs when ours is newer (or theirs missing). */
int fulldex_save_in(struct fulldex_handoff *h);
enum { FULLDEX_OUT_NONE, FULLDEX_OUT_COPIED, FULLDEX_OUT_BOTH_CHANGED, FULLDEX_OUT_TOO_SMALL, FULLDEX_OUT_FAILED,
       FULLDEX_OUT_SEVERAL, FULLDEX_OUT_NEW_SAVE };
/* After FullDex ends: the save it wrote (TOOK gets its name) copied back over ours, ours backed up first; nothing
 * written when ours changed meanwhile too (BOTH_CHANGED: FullDex's is kept in the backups). */
int fulldex_save_out(struct fulldex_handoff *h, char *took, size_t tookSize);

/* Starts EXE --rom ROM in EXE's folder and waits for it, calling PUMP(USER) about ten times a second. Its exit code, or
 * -1 when it couldn't start. */
int fulldex_run(const char *exe, const char *rom, void (*pump)(void *), void *user);
#endif

/* GPL-3.0, see ../NOTICE. PLAYER: NATIVE 3DS (the game list's OPTIONS): the 3DS Pokemon games played as native code
 * instead of on Azahar. 3dsrecomp (github.com/fearkov/3dsrecomp, MIT) turns the game's ARM code into C once, a C
 * compiler makes that a library, and Zakuro (github.com/fearkov/zakuro, MIT), a 3DS runtime, runs it: the way FullDex's
 * 3DS side works (its "omega-nx" is a Pocket Native build, a Zakuro fork). Both programs are built from source with
 * POCKET_ZAKURO and ship beside the host's program.
 *
 * The library a game was built into is DATA/native3ds/recompiled/<title id>.dll (.so on Linux). Zakuro's own data
 * (its saves, settings) is DATA/native3ds/zakuro; a game's save is handed over from Azahar's and taken back after, with
 * a backup each way, so the game can move between the two. */
#ifndef POCKET_NATIVE3DS_H
#define POCKET_NATIVE3DS_H
#include <stdbool.h>
#include <stddef.h>

/* The 3DS games NATIVE 3DS plays (Zakuro's compatibility list has them in game): X, Y, Omega Ruby, Alpha Sapphire,
 * Sun, Moon, Ultra Sun, Ultra Moon. Their hacks keep the title id. */
bool native3ds_title(unsigned long long id);
/* The ones that play inside the window (the bridge, native3ds_bridge.h, and the 3DS layouts and companion), added one
 * at a time as each is checked: X, Alpha Sapphire and Ultra Moon so far. The others keep Zakuro's own window. */
bool native3ds_inside_title(unsigned long long id);
/* ROM is a 3DS dump of one of them (its title id in *ID when ID isn't NULL). */
bool native3ds_game(const char *rom, unsigned long long *id);

/* zakuro and 3dsrecomp in DIR (the host's own folder): false when either is missing. */
bool native3ds_programs(const char *dir, char *zakuro, size_t zakuroSize, char *recomp, size_t recompSize);
/* Where a game's pieces are under DATA (ROOT): the built library, the folder its build works in (deleted after), and
 * Zakuro's data folder. */
void native3ds_library(const char *root, unsigned long long id, char *out, size_t size);
void native3ds_work(const char *root, unsigned long long id, char *out, size_t size);
void native3ds_data(const char *root, char *out, size_t size);
/* The save Zakuro plays for ID under its data folder DATA: <data>/user/savedata/<id>/main. */
void native3ds_save_path(const char *data, unsigned long long id, char *out, size_t size);

/* The C compiler the build uses. 3dsrecomp takes $CC, else gcc, clang or cc on PATH: true when one of those is
 * there. */
bool native3ds_compiler_found(void);
/* Zig (ziglang.org, MIT), fetched once into ROOT/native3ds/zig when there's no compiler (Windows): its pinned
 * download, the SHA-256 it must have, and where zig.exe lands once unzipped. */
#define NATIVE3DS_ZIG_VERSION "0.17.1"
#define NATIVE3DS_ZIG_URL "https://ziglang.org/download/" NATIVE3DS_ZIG_VERSION "/zig-x86_64-windows-" NATIVE3DS_ZIG_VERSION ".zip"
#define NATIVE3DS_ZIG_SHA256 "b03f477a1943673e02aca0f570e8030dffd536ce1f45cbc4d3326ec31159562e"
#define NATIVE3DS_ZIG_MB 90
void native3ds_zig_dir(const char *root, char *out, size_t size);
/* ROOT's Zig: true with its folder in DIR when zig(.exe) is there. */
bool native3ds_zig_found(const char *root, char *dir, size_t size);
/* The build's programs (3dsrecomp, and the compiler it starts) use the Zig in DIR: it goes first on PATH and CC is
 * "zig cc" (3dsrecomp splits CC at spaces, so the path itself can't go in it). */
bool native3ds_use_zig(const char *dir);

/* A line of 3dsrecomp's output, "compiled 287 of 574": true with the counts. */
bool native3ds_progress(const char *line, int *done, int *total);

/* A program run and waited on. OUTPUT true: its stdout and stderr are read line by line (native3ds_poll), and no
 * console window opens for it. */
struct native3ds_proc;
struct native3ds_proc *native3ds_start(const char *const *argv, const char *cwd, bool output);
enum { NATIVE3DS_RUNNING, NATIVE3DS_LINE, NATIVE3DS_EXITED };
/* RUNNING: nothing new; LINE: a line of its output in LINE; EXITED: it ended, its code in *CODE (-1 when it was
 * stopped or crashed). Never waits. */
int native3ds_poll(struct native3ds_proc *p, char *line, size_t size, int *code);
/* Stops it (the build's CANCEL). */
void native3ds_kill(struct native3ds_proc *p);
void native3ds_free(struct native3ds_proc *p);

/* Deletes DIR and everything in it (the build's 800 MB of C). */
bool native3ds_remove_tree(const char *dir);

/* The save hand-off. OURS is the save Ropeaway plays (Azahar's main, "" without the 3DS build), THEIRS Zakuro's. */
struct native3ds_handoff {
  char ours[1100], theirs[1100], backups[1100], tag[128];
  bool oursHad, theirsHad;
  unsigned long long oursHash, theirsHash;
};
enum { NATIVE3DS_IN_NONE, NATIVE3DS_IN_COPIED, NATIVE3DS_IN_SAME, NATIVE3DS_IN_FAILED };
/* Before Zakuro starts: both backed up, ours copied over Zakuro's (Ropeaway's save is the one in play), with the save
 * archive's format beside it (<savedata>/<id>.format, from Azahar's <folder>.metadata), without which the game calls
 * the save corrupted. */
int native3ds_save_in(struct native3ds_handoff *h);
enum { NATIVE3DS_OUT_NONE, NATIVE3DS_OUT_COPIED, NATIVE3DS_OUT_BOTH_CHANGED, NATIVE3DS_OUT_TOO_SMALL,
       NATIVE3DS_OUT_FAILED };
/* After Zakuro ends: its save copied back over ours when it changed (ours backed up first). Nothing written when ours
 * changed meanwhile too, or Zakuro's is smaller than 64 KiB or blank (kept in the backups then). */
int native3ds_save_out(struct native3ds_handoff *h);
#endif

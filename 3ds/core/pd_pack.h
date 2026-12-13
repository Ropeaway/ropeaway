// DATA PACKS: a signed text file of game data the apps download (datapacks/README.md has the format), so a hack that
// only needs data, not code, works without a new app release. This part reads a pack and checks its signature; the
// host fetches and keeps it (linux/datapack.c) and pd_game.c asks it about a ROM nothing built in knows.
#ifndef PD_PACK_H
#define PD_PACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PD_PACK_FILE_MAX (256 * 1024)
#define PD_PACK_FORMAT 1
#define PD_PACK_ROMS_MAX 512
#define PD_PACK_SETS_MAX 48
#define PD_PACK_INFOS_MAX 256
#define PD_PACK_INFO_NAMES 12
#define PD_PACK_INFO_TAGS 6

struct pd_pack_set {
    char field[40];
    int64_t value;
};

struct pd_pack_rom {
    char sha1[41];
    char title[96];
    int engine; // enum pd_game_kind: PD_GAME_FIRERED or PD_GAME_EMERALD
    char config[48]; // a gamedata config's name (gamedata/gen3/), e.g. "emerald_retail"
    struct pd_pack_set sets[PD_PACK_SETS_MAX];
    int setCount;
    char needs[16]; // the oldest app version that reads it ("" = any)
    bool verified;  // its battle cursors were checked, so the one-press picks may use them
};

// GAME INFO for one game (gamedata/info/games.toml's fields): a new game's entry, or a fix to a built-in one with
// the same id. linux/game_info.c and the app's RopeGameInfo ask the pack before their built-in list.
struct pd_pack_info {
    char id[48], title[96], kind[16], system[16], base[64], region[96], author[64], version[32], status[16],
        difficulty[16], creatures[16], starters[96], synopsis[448];
    char names[PD_PACK_INFO_NAMES][48]; // plain names (lower-case letters and digits)
    int nameCount;
    char tags[PD_PACK_INFO_TAGS][24];
    int tagCount;
};

struct pd_pack {
    int format;
    long long serial; // bigger is newer: an older pack never replaces a newer one
    char needs[16];
    struct pd_pack_rom* roms;
    int romCount;
    struct pd_pack_info* infos;
    int infoCount;
    int skipped; // entries this app can't read (an unknown engine, a bad line): left out, never half applied
    unsigned id; // new for every parse, so caches keyed on it never mistake one pack for another at the same address
};

// Parses text (len bytes, need not end in NUL) into *out; false when it isn't a pack of a format this app reads.
// pd_pack_free releases it (also after a failed parse).
bool pd_pack_parse(const char* text, size_t len, struct pd_pack* out);
void pd_pack_free(struct pd_pack* p);

// Whether sigHex (128 hex digits, whitespace around it allowed) is pk's Ed25519 signature of text.
bool pd_pack_signed(const char* text, size_t len, const char* sigHex, size_t sigLen, const uint8_t pk[32]);

// The entry for a ROM's SHA-1 (lower-case hex) that this app version reads, or NULL.
const struct pd_pack_rom* pd_pack_find(const struct pd_pack* p, const char* sha1, const char* appVersion);

// The info entry for a plain name (game_info_plain's) that this app version reads, or NULL.
const struct pd_pack_info* pd_pack_find_info(const struct pd_pack* p, const char* plainName, const char* appVersion);

// a < b: -1, equal 0, a > b: 1, comparing "x.y.z" numerically. An empty or non-numeric version ("dev") is the newest.
int pd_pack_version_cmp(const char* a, const char* b);

// The pack the companion reads (set by the host; NULL: none) and the app's version, for pd_game.c.
extern const struct pd_pack* pd_pack_active;
extern const char* pd_pack_app_version;

#endif

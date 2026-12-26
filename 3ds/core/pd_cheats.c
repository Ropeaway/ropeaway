// CHEATS (pd_cheats.h): the app's Cheats.kt (CheatFiles, CheatCodes, CheatCheck, CheatStore, DsCheats), UsrCheat.kt and
// BuiltInCheats.kt in C - keep them in step.
#include "pd_cheats.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "pd_game.h"

static char* dup_n(const char* s, size_t n) {
    char* out = malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n);
    out[n] = 0;
    return out;
}

static char* dup(const char* s) { return dup_n(s, strlen(s)); }

static void copy_text(char* dst, size_t n, const char* src) {
    if (!n) return;
    size_t i = 0;
    for (; src && src[i] && i + 1 < n; i++) dst[i] = src[i] == '\n' || src[i] == '\r' ? ' ' : src[i];
    dst[i] = 0;
    // Trimmed both ends.
    while (i && dst[i - 1] == ' ') dst[--i] = 0;
    size_t lead = 0;
    while (dst[lead] == ' ') lead++;
    if (lead) memmove(dst, dst + lead, i - lead + 1);
}

void pd_cheats_init(struct pd_cheats* c, bool ds) {
    memset(c, 0, sizeof *c);
    c->ds = ds;
}

void pd_cheats_clear(struct pd_cheats* c) {
    for (int i = 0; i < c->count; i++) free(c->list[i].lines);
    c->count = 0;
}

void pd_cheats_free(struct pd_cheats* c) {
    pd_cheats_clear(c);
    free(c->list);
    c->list = NULL;
    c->cap = 0;
}

bool pd_cheats_push(struct pd_cheats* c, const char* name, const char* lines, const char* directive, bool enabled) {
    if (c->count == c->cap) {
        int cap = c->cap ? c->cap * 2 : 16;
        struct pd_cheat* grown = realloc(c->list, (size_t) cap * sizeof *grown);
        if (!grown) return false;
        c->list = grown;
        c->cap = cap;
    }
    struct pd_cheat* ch = &c->list[c->count];
    memset(ch, 0, sizeof *ch);
    copy_text(ch->name, sizeof ch->name, name && *name ? name : "CHEAT");
    if (!ch->name[0]) snprintf(ch->name, sizeof ch->name, "CHEAT");
    copy_text(ch->directive, sizeof ch->directive, directive ? directive : "");
    ch->lines = dup(lines ? lines : "");
    if (!ch->lines) return false;
    ch->enabled = enabled;
    c->count++;
    return true;
}

void pd_cheats_remove(struct pd_cheats* c, int i) {
    if (i < 0 || i >= c->count) return;
    free(c->list[i].lines);
    memmove(&c->list[i], &c->list[i + 1], (size_t) (c->count - i - 1) * sizeof *c->list);
    c->count--;
}

int pd_cheats_enabled_count(const struct pd_cheats* c) {
    int n = 0;
    for (int i = 0; i < c->count; i++) n += c->list[i].enabled;
    return n;
}

bool pd_cheats_active(const struct pd_cheats* c, bool master) {
    return master && (pd_cheats_enabled_count(c) > 0 || (c->builtIn & c->builtInOffered));
}

// --- text helpers ---

static bool is_hex(const char* s, size_t n) {
    if (!n) return false;
    for (size_t i = 0; i < n; i++)
        if (!isxdigit((unsigned char) s[i])) return false;
    return true;
}

// A growing string.
struct buf { char* p; size_t n, cap; bool bad; };

static void put_n(struct buf* b, const char* s, size_t n) {
    if (b->bad) return;
    if (b->n + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap : 256;
        while (b->n + n + 1 > cap) cap *= 2;
        char* grown = realloc(b->p, cap);
        if (!grown) { b->bad = true; return; }
        b->p = grown;
        b->cap = cap;
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}

static void put(struct buf* b, const char* s) { put_n(b, s, strlen(s)); }

static char* take(struct buf* b) {
    if (b->bad) { free(b->p); return NULL; }
    if (!b->p) return dup("");
    return b->p;
}

static void put_upper(struct buf* b, const char* s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        char ch = (char) toupper((unsigned char) s[i]);
        put_n(b, &ch, 1);
    }
}

// Next line of [*cur] (no line end) into [line], trimmed. False at the end.
static bool next_line(const char** cur, char* line, size_t cap) {
    const char* s = *cur;
    if (!*s) return false;
    const char* nl = strchr(s, '\n');
    size_t n = nl ? (size_t) (nl - s) : strlen(s);
    *cur = nl ? nl + 1 : s + n;
    while (n && isspace((unsigned char) *s)) { s++; n--; }
    while (n && isspace((unsigned char) s[n - 1])) n--;
    if (n >= cap) n = cap - 1;
    memcpy(line, s, n);
    line[n] = 0;
    return true;
}

// One raw line into the code-line form (CheatCodes.normalize / pair): spaces and '+' separate the parts, an 8-digit
// part takes the 4- or 8-digit part after it, a 12 / 16 digit run is cut the same way, VBA's ADDRESS:VALUE stays.
// A line with anything else in it is kept whole, for the checker to turn down.
static void normalize_line(struct buf* out, const char* line) {
    const char* toks[64];
    size_t lens[64];
    int n = 0;
    bool plain = true;
    for (const char* s = line; *s && n < 64;) {
        while (*s && (isspace((unsigned char) *s) || *s == '+')) s++;
        if (!*s) break;
        const char* t = s;
        while (*s && !isspace((unsigned char) *s) && *s != '+') s++;
        toks[n] = t;
        lens[n] = (size_t) (s - t);
        if (!memchr(t, ':', lens[n]) && !is_hex(t, lens[n])) plain = false;
        n++;
    }
    if (!n) return;
    if (!plain) {
        size_t len = strlen(line);
        while (len && isspace((unsigned char) line[len - 1])) len--;
        const char* s = line;
        while (isspace((unsigned char) *s)) { s++; len--; }
        put_n(out, s, len);
        put(out, "\n");
        return;
    }
    for (int i = 0; i < n;) {
        const char* t = toks[i];
        size_t l = lens[i];
        if (memchr(t, ':', l)) {
            put_upper(out, t, l);
            i++;
        } else if (l == 12 || l == 16) {
            put_upper(out, t, 8);
            put(out, " ");
            put_upper(out, t + 8, l - 8);
            i++;
        } else if (l == 8 && i + 1 < n && is_hex(toks[i + 1], lens[i + 1]) && (lens[i + 1] == 4 || lens[i + 1] == 8)) {
            put_upper(out, t, 8);
            put(out, " ");
            put_upper(out, toks[i + 1], lens[i + 1]);
            i += 2;
        } else {
            put_upper(out, t, l);
            i++;
        }
        put(out, "\n");
    }
}

char* pd_cheats_normalize(const char* raw) {
    struct buf out = {0};
    char line[512];
    const char* cur = raw ? raw : "";
    while (next_line(&cur, line, sizeof line)) normalize_line(&out, line);
    // No trailing newline: lines are joined by '\n'.
    if (out.p && out.n && out.p[out.n - 1] == '\n') out.p[--out.n] = 0;
    return take(&out);
}

static bool starts_ci(const char* s, const char* prefix) {
    for (; *prefix; s++, prefix++)
        if (tolower((unsigned char) *s) != tolower((unsigned char) *prefix)) return false;
    return true;
}

static const char* const DIRECTIVES[] = { "GSAv1", "GSAv1 raw", "PARv3", "PARv3 raw" };

// mGBA's .cheats (CheatFiles.parseMgba): `# NAME` starts a cheat, the code lines follow; `!disabled` before it turns it
// off, other `!` lines are directives that hold until `!reset`.
static int parse_mgba(struct pd_cheats* out, const char* text, const char* fallback) {
    int added = 0;
    char name[PD_CHEAT_NAME] = "", directive[PD_CHEAT_DIRECTIVE] = "", setDirective[PD_CHEAT_DIRECTIVE] = "";
    bool enabled = true, nextDisabled = false, open = false, named = false;
    struct buf code = {0};
    char line[512];
    const char* cur = text;
#define CLOSE()                                                                                                    \
    do {                                                                                                           \
        if (open && code.n) {                                                                                      \
            if (code.p[code.n - 1] == '\n') code.p[--code.n] = 0;                                                  \
            if (pd_cheats_push(out, named && name[0] ? name : fallback, code.p, setDirective, enabled)) added++;   \
        }                                                                                                          \
        code.n = 0;                                                                                                \
        if (code.p) code.p[0] = 0;                                                                                 \
    } while (0)
    while (next_line(&cur, line, sizeof line)) {
        if (!line[0]) continue;
        if (line[0] == '#') {
            CLOSE();
            copy_text(name, sizeof name, line + 1);
            named = true;
            enabled = !nextDisabled;
            nextDisabled = false;
            snprintf(setDirective, sizeof setDirective, "%s", directive);
            open = true;
        } else if (line[0] == '!') {
            char d[64];
            copy_text(d, sizeof d, line + 1);
            if (!strcmp(d, "disabled")) nextDisabled = true;
            else if (!strcmp(d, "reset")) directive[0] = 0;
            else
                for (size_t i = 0; i < sizeof DIRECTIVES / sizeof *DIRECTIVES; i++)
                    if (!strcmp(d, DIRECTIVES[i])) snprintf(directive, sizeof directive, "%s", DIRECTIVES[i]);
        } else {
            if (!open) {
                // Codes before any name: one unnamed cheat, as mGBA does.
                named = false;
                enabled = !nextDisabled;
                nextDisabled = false;
                snprintf(setDirective, sizeof setDirective, "%s", directive);
                open = true;
            }
            normalize_line(&code, line);
        }
    }
    CLOSE();
#undef CLOSE
    free(code.p);
    return added;
}

static void unquote(char* v) {
    size_t n = strlen(v);
    if (n >= 2 && v[0] == '"' && v[n - 1] == '"') {
        memmove(v, v + 1, n - 2);
        v[n - 2] = 0;
    }
}

// RetroArch's .cht (CheatFiles.parseLibretro): cheatN_desc / cheatN_code / cheatN_enable; a code's parts joined by '+'.
#define CHT_MAX 1024
static int parse_libretro(struct pd_cheats* out, const char* text) {
    struct entry { char* desc; char* code; bool on; bool has; } * e = calloc(CHT_MAX, sizeof *e);
    if (!e) return 0;
    char line[2048];
    const char* cur = text;
    int top = -1;
    while (next_line(&cur, line, sizeof line)) {
        if (!starts_ci(line, "cheat")) continue;
        char* p = line + 5;
        if (!isdigit((unsigned char) *p)) continue;
        long i = strtol(p, &p, 10);
        if (*p != '_' || i < 0 || i >= CHT_MAX) continue;
        char* key = ++p;
        char* eq = strchr(key, '=');
        if (!eq) continue;
        char* keyEnd = eq;
        while (keyEnd > key && isspace((unsigned char) keyEnd[-1])) keyEnd--;
        *keyEnd = 0;
        char* value = eq + 1;
        while (isspace((unsigned char) *value)) value++;
        unquote(value);
        if (!strcasecmp(key, "desc")) { free(e[i].desc); e[i].desc = dup(value); }
        else if (!strcasecmp(key, "code")) { free(e[i].code); e[i].code = dup(value); e[i].has = true; }
        else if (!strcasecmp(key, "enable")) e[i].on = !strcasecmp(value, "true");
        if (i > top) top = (int) i;
    }
    int added = 0;
    for (int i = 0; i <= top; i++) {
        if (e[i].has && e[i].code) {
            struct buf code = {0};
            normalize_line(&code, e[i].code);
            if (code.p && code.n && code.p[code.n - 1] == '\n') code.p[--code.n] = 0;
            if (code.p && code.n) {
                char fallbackName[PD_CHEAT_NAME];
                snprintf(fallbackName, sizeof fallbackName, "CHEAT %d", i + 1);
                const char* nm = e[i].desc && e[i].desc[0] ? e[i].desc : fallbackName;
                if (pd_cheats_push(out, nm, code.p, "", e[i].on)) added++;
            }
            free(code.p);
        }
        free(e[i].desc);
        free(e[i].code);
    }
    free(e);
    return added;
}

int pd_cheats_parse(struct pd_cheats* out, const char* text, const char* fallback) {
    if (!text) return 0;
    if (!strncmp(text, "\xEF\xBB\xBF", 3)) text += 3;
    // A `cheats = N` line anywhere: RetroArch's.
    char line[256];
    const char* cur = text;
    while (next_line(&cur, line, sizeof line)) {
        if (starts_ci(line, "cheats")) {
            const char* p = line + 6;
            while (isspace((unsigned char) *p)) p++;
            if (*p == '=') return parse_libretro(out, text);
        }
    }
    return parse_mgba(out, text, fallback && *fallback ? fallback : "CHEAT");
}

char* pd_cheats_write(const struct pd_cheats* c, bool enabledOnly) {
    struct buf b = {0};
    put(&b, "");
    for (int i = 0; i < c->count; i++) {
        const struct pd_cheat* ch = &c->list[i];
        if (enabledOnly && !ch->enabled) continue;
        put(&b, "!reset\n");
        if (!ch->enabled) put(&b, "!disabled\n");
        if (ch->directive[0]) { put(&b, "!"); put(&b, ch->directive); put(&b, "\n"); }
        put(&b, "# ");
        put(&b, ch->name);
        put(&b, "\n");
        if (ch->lines[0]) { put(&b, ch->lines); put(&b, "\n"); }
    }
    return take(&b);
}

// --- the file ---

void pd_cheats_path(char* out, size_t n, const char* dir, uint32_t crc) {
    snprintf(out, n, "%s/%08X.cheats", dir, (unsigned) crc);
}

static char* read_file(const char* path, size_t max, size_t* len) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    char* data = NULL;
    size_t n = 0, cap = 0;
    for (;;) {
        if (n + 65536 + 1 > cap) {
            cap = cap ? cap * 2 : 65536 * 2;
            char* grown = realloc(data, cap);
            if (!grown) { free(data); fclose(f); return NULL; }
            data = grown;
        }
        size_t got = fread(data + n, 1, 65536, f);
        n += got;
        if (n > max) { free(data); fclose(f); return NULL; }
        if (got < 65536) break;
    }
    fclose(f);
    data[n] = 0;
    if (len) *len = n;
    return data;
}

static void builtin_path(char* out, size_t n, const char* path) { snprintf(out, n, "%s.builtin", path); }

bool pd_cheats_load(struct pd_cheats* c, const char* path) {
    pd_cheats_clear(c);
    c->builtIn = 0;
    snprintf(c->path, sizeof c->path, "%s", path ? path : "");
    if (!c->path[0]) return false;
    char* text = read_file(c->path, PD_CHEAT_FILE_MAX * 4u, NULL);
    if (text) {
        parse_mgba(c, text, "CHEAT");
        free(text);
    }
    char bp[1100];
    builtin_path(bp, sizeof bp, c->path);
    char* picks = read_file(bp, 4096, NULL);
    if (picks) {
        char line[64];
        const char* cur = picks;
        while (next_line(&cur, line, sizeof line))
            for (int k = 0; k < PD_BUILTIN_KINDS; k++)
                if (!strcmp(line, pd_builtin_name(k))) c->builtIn |= 1u << k;
        free(picks);
    }
    return text != NULL;
}

// To a .tmp beside it, then moved over the old file in one step.
static bool write_atomic(const char* path, const char* text) {
    char tmp[1200];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE* f = fopen(tmp, "wb");
    if (!f) return false;
    size_t n = strlen(text);
    bool ok = fwrite(text, 1, n, f) == n;
    ok = fclose(f) == 0 && ok;
    if (!ok) { remove(tmp); return false; }
#ifdef _WIN32
    remove(path); // rename doesn't replace on Windows
#endif
    if (rename(tmp, path) != 0) { remove(tmp); return false; }
    return true;
}

bool pd_cheats_save(const struct pd_cheats* c) {
    if (!c->path[0]) return false;
    char bp[1100];
    builtin_path(bp, sizeof bp, c->path);
    bool ok = true;
    if (c->builtIn) {
        struct buf b = {0};
        for (int k = 0; k < PD_BUILTIN_KINDS; k++)
            if (c->builtIn & (1u << k)) { put(&b, pd_builtin_name(k)); put(&b, "\n"); }
        char* text = take(&b);
        ok = text && write_atomic(bp, text);
        free(text);
    } else {
        remove(bp);
    }
    if (!c->count) {
        return (remove(c->path) == 0 || errno == ENOENT) && ok;
    }
    char* text = pd_cheats_write(c, false);
    ok = text && write_atomic(c->path, text) && ok;
    free(text);
    return ok;
}

int pd_cheats_remove_all(struct pd_cheats* c) {
    struct pd_cheats none = *c;
    none.list = NULL;
    none.count = none.cap = 0;
    if (!pd_cheats_save(&none)) return -1;
    int n = c->count;
    pd_cheats_clear(c);
    return n;
}

// --- checks ---

// An Action Replay DS line: two 8-digit hex words.
static bool ds_line(const char* s, size_t n) {
    return n == 17 && is_hex(s, 8) && s[8] == ' ' && is_hex(s + 9, 8);
}

bool pd_cheats_check(const struct pd_cheats* c, const char* lines, int type, pd_cheat_check_fn check, char* directive,
                     size_t directiveLen, char* bad, size_t badLen) {
    if (directive && directiveLen) directive[0] = 0;
    if (bad && badLen) bad[0] = 0;
    if (!lines || !lines[0]) return false;
    if (c->ds) {
        for (const char* s = lines; *s;) {
            const char* nl = strchr(s, '\n');
            size_t n = nl ? (size_t) (nl - s) : strlen(s);
            if (!ds_line(s, n)) {
                if (bad && badLen) snprintf(bad, badLen, "%.*s", (int) n, s);
                return false;
            }
            s += n + (nl ? 1 : 0);
        }
        return true;
    }
    char* answer = check ? check(lines, type, directive ? directive : "") : NULL;
    if (!answer) {
        if (bad && badLen) {
            const char* nl = strchr(lines, '\n');
            snprintf(bad, badLen, "%.*s", (int) (nl ? (size_t) (nl - lines) : strlen(lines)), lines);
        }
        return false;
    }
    const char* flags = strchr(answer, '\n');
    char found[PD_CHEAT_DIRECTIVE] = "";
    if (flags) snprintf(found, sizeof found, "%.*s", (int) (flags - answer), answer);
    flags = flags ? flags + 1 : "";
    // A good line after a bad one may have been read in the wrong context (multi-line codes): only a cheat whose every
    // line was read is kept.
    bool ok = true;
    int i = 0;
    for (const char* s = lines; *s; i++) {
        const char* nl = strchr(s, '\n');
        size_t n = nl ? (size_t) (nl - s) : strlen(s);
        if ((int) strlen(flags) <= i || flags[i] != '1') {
            if (ok && bad && badLen) snprintf(bad, badLen, "%.*s", (int) n, s);
            ok = false;
        }
        s += n + (nl ? 1 : 0);
    }
    free(answer);
    if (ok && directive && directiveLen) snprintf(directive, directiveLen, "%s", found);
    return ok;
}

bool pd_cheats_add(struct pd_cheats* c, const char* name, const char* code, int type, pd_cheat_check_fn check, char* bad,
                   size_t badLen) {
    char* lines = pd_cheats_normalize(code);
    if (!lines) return false;
    char directive[PD_CHEAT_DIRECTIVE];
    bool ok = pd_cheats_check(c, lines, c->ds ? 0 : type, check, directive, sizeof directive, bad, badLen);
    // A typed code starts switched on.
    if (ok) ok = pd_cheats_push(c, name, lines, directive, true);
    free(lines);
    return ok;
}

static bool same_cheat(const struct pd_cheat* a, const struct pd_cheat* b) {
    return !strcmp(a->name, b->name) && !strcmp(a->lines, b->lines);
}

struct pd_cheat_import pd_cheats_import(struct pd_cheats* c, const uint8_t* data, size_t len, const char* fallback,
                                        pd_cheat_check_fn check) {
    struct pd_cheat_import r = {0};
    struct pd_cheats found;
    pd_cheats_init(&found, c->ds);
    if (c->ds && c->dsCode[0] && pd_usrcheat_looks_like(data, len)) {
        r.database = true;
        pd_usrcheat_cheats_for(&found, data, len, c->dsCode);
    } else if (len <= PD_CHEAT_FILE_MAX) {
        char* text = dup_n((const char*) data, len);
        if (text) pd_cheats_parse(&found, text, fallback);
        free(text);
    }
    for (int i = 0; i < found.count; i++) {
        struct pd_cheat* f = &found.list[i];
        char directive[PD_CHEAT_DIRECTIVE];
        snprintf(directive, sizeof directive, "%s", f->directive);
        int lines = 1;
        for (const char* s = f->lines; *s; s++) lines += *s == '\n';
        if (!pd_cheats_check(c, f->lines, PD_CHEAT_AUTO, check, directive, sizeof directive, NULL, 0)) {
            r.badCheats++;
            r.badLines += lines;
            continue;
        }
        bool dupe = false;
        for (int k = 0; k < c->count && !dupe; k++) dupe = same_cheat(&c->list[k], f);
        if (dupe) { r.duplicates++; continue; }
        // Imported cheats start off: the player picks which to turn on.
        if (pd_cheats_push(c, f->name, f->lines, directive, false)) r.added++;
    }
    pd_cheats_free(&found);
    return r;
}

int pd_cheats_ds_words(const struct pd_cheats* c, uint32_t** words, int** lengths) {
    *words = NULL;
    *lengths = NULL;
    int nWords = 0, nCheats = 0;
    for (int i = 0; i < c->count; i++)
        if (c->list[i].enabled) {
            nCheats++;
            for (const char* s = c->list[i].lines; *s; s++) nWords += *s == '\n';
            nWords = nWords + 1;
        }
    if (!nCheats) return 0;
    uint32_t* w = malloc((size_t) nWords * 2 * sizeof *w);
    int* l = malloc((size_t) nCheats * sizeof *l);
    if (!w || !l) { free(w); free(l); return 0; }
    int at = 0, k = 0;
    for (int i = 0; i < c->count; i++) {
        if (!c->list[i].enabled) continue;
        int start = at;
        for (const char* s = c->list[i].lines; *s;) {
            const char* nl = strchr(s, '\n');
            size_t n = nl ? (size_t) (nl - s) : strlen(s);
            // Whole lines only (pd_cheats_check never lets less in).
            if (ds_line(s, n)) {
                w[at++] = (uint32_t) strtoul(s, NULL, 16);
                w[at++] = (uint32_t) strtoul(s + 9, NULL, 16);
            }
            s += n + (nl ? 1 : 0);
        }
        if (at > start) l[k++] = at - start;
    }
    *words = w;
    *lengths = l;
    return k;
}

// --- usrcheat.dat (UsrCheat.kt) ---

#define USR_MAGIC "R4 CheatCode"
#define USR_INDEX 0x100

bool pd_usrcheat_looks_like(const uint8_t* data, size_t len) {
    return len >= sizeof USR_MAGIC - 1 && !memcmp(data, USR_MAGIC, sizeof USR_MAGIC - 1);
}

static uint32_t u32(const uint8_t* b, size_t i) { return b[i] | b[i + 1] << 8 | b[i + 2] << 16 | (uint32_t) b[i + 3] << 24; }
static size_t align4(size_t n) { return (n + 3) & ~(size_t) 3; }
static size_t cstr_len(const uint8_t* b, size_t len, size_t at) {
    size_t n = 0;
    while (at + n < len && b[at + n]) n++;
    return n;
}

static int usr_game(struct pd_cheats* out, const uint8_t* db, size_t len, size_t start) {
    int added = 0;
    size_t at = align4(start + cstr_len(db, len, start) + 1);
    if (at + 4 > len) return 0;
    uint32_t count = u32(db, at) & 0x0FFFFFFF;
    at += 4 * 9;
    uint32_t seen = 0;
    while (seen < count && at + 4 <= len) {
        char folder[PD_CHEAT_NAME] = "";
        bool inFolderName = false;
        uint32_t inFolder = 1;
        uint32_t head = u32(db, at);
        if ((head & 0xF0000000u) == 0x10000000u) {
            inFolder = head & 0x00FFFFFF;
            size_t name = at + 4;
            size_t nl = cstr_len(db, len, name);
            snprintf(folder, sizeof folder, "%.*s", (int) nl, (const char*) db + name);
            inFolderName = true;
            size_t note = name + nl + 1;
            at = align4(note + cstr_len(db, len, note) + 1);
            seen++;
        }
        for (uint32_t k = 0; k < inFolder; k++) {
            if (at + 4 > len) return added;
            uint32_t size = u32(db, at) & 0x00FFFFFF;
            size_t nameAt = at + 4;
            size_t nameLen = cstr_len(db, len, nameAt);
            size_t noteAt = nameAt + nameLen + 1;
            size_t data = align4(noteAt + cstr_len(db, len, noteAt) + 1);
            if (data + 4 <= len) {
                uint32_t words = u32(db, data);
                data += 4;
                struct buf lines = {0};
                for (uint32_t i = 0; i + 1 < words && data + (size_t) (i + 2) * 4 <= len; i += 2) {
                    char pair[20];
                    snprintf(pair, sizeof pair, "%08X %08X", (unsigned) u32(db, data + (size_t) i * 4),
                             (unsigned) u32(db, data + (size_t) (i + 1) * 4));
                    if (lines.n) put(&lines, "\n");
                    put(&lines, pair);
                }
                char shown[PD_CHEAT_NAME * 2];
                if (inFolderName) snprintf(shown, sizeof shown, "%s: %.*s", folder, (int) nameLen, (const char*) db + nameAt);
                else snprintf(shown, sizeof shown, "%.*s", (int) nameLen, (const char*) db + nameAt);
                if (lines.p && lines.n && pd_cheats_push(out, shown, lines.p, "", false)) added++;
                free(lines.p);
            }
            seen++;
            at += ((size_t) size + 1) * 4;
        }
    }
    return added;
}

int pd_usrcheat_cheats_for(struct pd_cheats* out, const uint8_t* db, size_t len, const char code[4]) {
    if (!pd_usrcheat_looks_like(db, len) || !code) return 0;
    for (size_t at = USR_INDEX; at + 16 <= len; at += 16) {
        uint32_t offset = u32(db, at + 8);
        if (!offset) break;
        if (!memcmp(db + at, code, 4) && offset < len) return usr_game(out, db, len, offset);
    }
    return 0;
}

// --- BUILT IN (BuiltInCheats.kt) ---

static const char* const BUILTIN_NAMES[PD_BUILTIN_KINDS] = { "INFINITE HP", "INFINITE PP", "MAX MONEY" };
static const char* const BUILTIN_NOTES[PD_BUILTIN_KINDS] = { "Your POKéMON's HP stays full in battle",
                                                              "Moves never run out of PP in battle",
                                                              "Your money stays at the most the game allows" };

const char* pd_builtin_name(int kind) { return kind >= 0 && kind < PD_BUILTIN_KINDS ? BUILTIN_NAMES[kind] : ""; }
const char* pd_builtin_note(int kind) { return kind >= 0 && kind < PD_BUILTIN_KINDS ? BUILTIN_NOTES[kind] : ""; }

unsigned pd_builtin_supported(const struct pd_config* cfg) {
    if (!cfg || cfg->gb) return 0;
    unsigned k = 0;
    if (cfg->battleMons) k |= PD_BUILTIN_HP | PD_BUILTIN_PP;
    if (cfg->moneyOff && cfg->maxMoney && cfg->saveBlock1Ptr) k |= PD_BUILTIN_MONEY;
    return k;
}

static unsigned u16le(const uint8_t* p) { return p[0] | p[1] << 8; }

static bool in_ewram(uint32_t a) { return a >= 0x02000000u && a < 0x04000000u; }

static int max_money(const struct pd_config* cfg, pd_read_fn read, pd_write_fn write, void* ctx) {
    uint32_t sb1 = cfg->saveBlock1Ptr, sb2 = cfg->saveBlock2Ptr, key = 0;
    if (!cfg->staticSaveBlocks) {
        if (!read(ctx, cfg->saveBlock1Ptr, &sb1, 4)) return 0;
        if (cfg->encryptionKeyOff >= 0 && !read(ctx, cfg->saveBlock2Ptr, &sb2, 4)) return 0;
    }
    if (!in_ewram(sb1)) return 0;
    if (cfg->encryptionKeyOff >= 0) {
        if (!in_ewram(sb2) || !read(ctx, sb2 + (uint32_t) cfg->encryptionKeyOff, &key, 4)) return 0;
    }
    uint32_t stored = cfg->maxMoney ^ key, now = 0;
    if (!read(ctx, sb1 + cfg->moneyOff, &now, 4) || now == stored) return 0;
    return write(ctx, sb1 + cfg->moneyOff, &stored, 4) ? 1 : 0;
}

int pd_builtin_step(struct pd_builtin_session* s, const struct pd_config* cfg, unsigned on, bool inBattle,
                    pd_read_fn read, pd_write_fn write, void* ctx) {
    if (!cfg || !on) return 0;
    int writes = 0;
    if (!inBattle) memset(s, 0, sizeof *s);
    const struct pd_battle_layout* l = cfg->battleLayout ? cfg->battleLayout : &pd_battle_layout_vanilla;
    if (inBattle && cfg->battleMons && (on & (PD_BUILTIN_HP | PD_BUILTIN_PP)) && l->size > 0 && l->size <= 256) {
        for (int side = 0; side < 2; side++) {
            const uint32_t base = cfg->battleMons + (uint32_t) (side * 2) * (uint32_t) l->size;
            uint8_t mon[256];
            if (!read(ctx, base, mon, (size_t) l->size)) continue;
            if (!(u16le(mon + l->species) & l->speciesMask)) continue;
            if (on & PD_BUILTIN_HP) {
                unsigned hp = u16le(mon + l->hp), max = u16le(mon + l->maxHp);
                uint8_t full[2] = { (uint8_t) max, (uint8_t) (max >> 8) };
                if (hp >= 1 && hp < max && write(ctx, base + (uint32_t) l->hp, full, 2)) writes++;
            }
            // A Pokémon switched in is another one: its PP as it came out is what's kept.
            uint8_t who[10];
            memcpy(who, mon + l->species, 2);
            memcpy(who + 2, mon + l->moves, 8);
            const uint8_t* pp = mon + l->pp;
            if (!s->out[side].known || memcmp(s->out[side].who, who, sizeof who)) {
                s->out[side].known = true;
                memcpy(s->out[side].who, who, sizeof who);
                memcpy(s->out[side].pp, pp, 4);
            }
            if (on & PD_BUILTIN_PP) {
                bool low = false;
                uint8_t fixed[4];
                for (int m = 0; m < 4; m++) {
                    fixed[m] = pp[m] > s->out[side].pp[m] ? pp[m] : s->out[side].pp[m];
                    low |= pp[m] < s->out[side].pp[m];
                }
                if (low && write(ctx, base + (uint32_t) l->pp, fixed, 4)) writes++;
            }
        }
    }
    if ((on & PD_BUILTIN_MONEY) && cfg->moneyOff) writes += max_money(cfg, read, write, ctx);
    return writes;
}
